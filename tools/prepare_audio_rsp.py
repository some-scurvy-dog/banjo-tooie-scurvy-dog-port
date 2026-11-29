"""Generate local Tooie audio RSP code and ROM identity data."""
from pathlib import Path
import argparse,hashlib,json,subprocess,toml,zlib
ROM_SHA256='9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583'
DECOMP_SHA256='8c9d316b2edca686ec8393ddf95d480a7dfd9879ef434dbcfc4ea3000f2ffe89'
def sha(data):return hashlib.sha256(data).hexdigest()
def validate_pinned_hashes():
    for label,value in [('ROM_SHA256',ROM_SHA256),('DECOMP_SHA256',DECOMP_SHA256)]:
        if len(value)!=64 or any(character not in '0123456789abcdef' for character in value):raise RuntimeError(f'invalid pinned SHA-256 literal {label}: {value!r}')
def publish(path, data):
    """Replace an output only when its bytes change, so an identical rerun leaves it (and its build) untouched."""
    if path.is_file() and path.read_bytes() == data:
        return
    temporary = path.with_name(path.name + '.part')
    temporary.write_bytes(data)
    temporary.replace(path)
def checked(path,expected):
    data=path.read_bytes()
    if sha(data)!=expected:raise RuntimeError(f'identity mismatch: {path}')
    return data
def main():
    validate_pinned_hashes()
    app = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom', required=True, type=Path)
    parser.add_argument('--decompressed-rom', required=True, type=Path)
    parser.add_argument('--rsp-recomp', required=True, type=Path)
    parser.add_argument('--n64recomp-source', required=True, type=Path)
    parser.add_argument('--output', type=Path, default=app / 'generated/audio_mission01')
    parser.add_argument('--evidence', required=True, type=Path)
    parser.add_argument('--reference-generated', type=Path)
    args = parser.parse_args()
    out = args.output.resolve()
    evidence = args.evidence.resolve()

    source = args.n64recomp_source.resolve()
    # The generator checkout is the locked dependency: its pin plus the local commit of its maintained patches.
    codegen = json.loads((app / 'dependencies.lock.json').read_text(encoding='utf-8'))['dependencies']['n64recomp_codegen']
    wanted = codegen.get('patches', {}).get('commit') or codegen['commit']
    pin = subprocess.check_output(['git', '-C', str(source), 'rev-parse', 'HEAD'], text=True).strip()
    if pin != wanted:
        raise RuntimeError(f'N64Recomp checkout is at {pin}, not the locked {wanted}; run tools/bootstrap_dependencies.py')

    original = checked(args.rom.resolve(), ROM_SHA256)
    decomp = checked(args.decompressed_rom.resolve(), DECOMP_SHA256)

    core = b''
    for start, end in [(0x1E29B60, 0x1E3F718), (0x1E3F718, 0x1E42550)]:
        block = zlib.decompress(original[start + 2:end], -15)
        if len(block) != int.from_bytes(original[start:start + 2], 'big') * 16:
            raise RuntimeError('core1 stream mismatch')
        core += block
    if core != decomp[0x1E29B60:0x1E29B60 + len(core)]:
        raise RuntimeError('original/decompressed core1 mismatch')

    out.mkdir(parents=True, exist_ok=True)
    evidence.mkdir(parents=True, exist_ok=True)

    config = {
        'text_offset': 0x1E4F3B0,
        'text_size': 0xF80,
        'text_address': 0x04001080,
        'rom_file_path': str(args.decompressed_rom.resolve()),
        'output_file_path': str(out / 'tooie_audio_rsp_generated.cpp'),
        'output_function_name': 'tooie_n_aspMain_mission',
        'extra_indirect_branch_targets': [
            0x1AE8, 0x143C, 0x1240, 0x1D84,
            0x126C, 0x1B20, 0x12A8, 0x1214,
            0x141C, 0x1310, 0x13CC, 0x12E4,
            0x1FB0, 0x1358, 0x16EC, 0x1408,
        ],
        'overlay_slots': [
            {
                'text_address': 0x04001238,
                'overlays': [
                    {'offset': 0x1B8, 'size': 0xDC8},
                    {'offset': 0xF80, 'size': 0x848},
                ],
            },
        ],
    }
    # Select the instructions RSPRecomp actually translates. The runtime loads
    # task data independently and never executes the guest boot program.
    slot = config['overlay_slots'][0]
    overlay0, overlay1 = slot['overlays']
    start = config['text_offset']
    initial_size = config['text_size']
    def instruction_identity(offset, size):
        image = decomp[start + offset:start + offset + size]
        if len(image) != size or (offset | size) & 3:
            raise RuntimeError('invalid RSP instruction image extent')
        return sha(image)
    initial_sha = instruction_identity(0, initial_size)
    overlay1_sha = instruction_identity(overlay1['offset'], overlay1['size'])
    # Overlay 0 is a slice of the initial program and uses that verified image.
    if overlay0['offset'] + overlay0['size'] > initial_size:
        raise RuntimeError('first audio overlay lies outside the initial translated image')
    header = [
        '// Generated with the translated audio program. Original instruction bytes stay in the local ROM.',
        '#pragma once',
        '#include <cstdint>',
        'namespace tooie::audio_rsp::identity {',
        f'inline constexpr uint32_t rom_offset = {start:#x};',
        f'inline constexpr uint32_t initial_size = {initial_size:#x};',
        f'inline constexpr uint32_t overlay_imem = {slot["text_address"] & 0x1fff:#x};',
        f'inline constexpr uint32_t overlay0_offset = {overlay0["offset"]:#x};',
        f'inline constexpr uint32_t overlay0_size = {overlay0["size"]:#x};',
        f'inline constexpr uint32_t overlay1_offset = {overlay1["offset"]:#x};',
        f'inline constexpr uint32_t overlay1_size = {overlay1["size"]:#x};',
        f'inline constexpr char initial_sha256[] = "{initial_sha}";',
        f'inline constexpr char overlay1_sha256[] = "{overlay1_sha}";',
        '}',
    ]
    identities = {
        'initial': {'offset': 0, 'size': initial_size, 'sha256': initial_sha},
        'overlay0': dict(overlay0),
        'overlay1': {**overlay1, 'sha256': overlay1_sha},
    }
    # RSPRecomp writes into this run's evidence directory; the published config names the published output.
    staged = evidence / 'rsp-output'
    staged.mkdir()
    staged_config = staged / 'audio_mission01.toml'
    staged_config.write_text(toml.dumps(dict(config, output_file_path=str(staged / 'tooie_audio_rsp_generated.cpp'))),
                             newline='\n')

    command = [str(args.rsp_recomp.resolve()), str(staged_config)]
    result = subprocess.run(command, capture_output=True, text=True)
    (evidence / 'generation.log').write_text(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(f'RSPRecomp failed ({result.returncode})')

    reference = None
    if args.reference_generated:
        expected = (args.reference_generated.resolve() / 'tooie_audio_rsp_generated.cpp').read_bytes()
        actual = (staged / 'tooie_audio_rsp_generated.cpp').read_bytes()
        reference = dict(expected_sha256=sha(expected), actual_sha256=sha(actual), matches=expected == actual)
        if expected != actual:
            raise RuntimeError(f'audio RSP output differs: {reference}')

    publish(out / 'tooie_audio_rsp_generated.cpp', (staged / 'tooie_audio_rsp_generated.cpp').read_bytes())
    publish(out / 'audio_mission01.toml', toml.dumps(config).encode('utf-8'))
    publish(out / 'audio_identity.hpp', ('\n'.join(header) + '\n').encode('utf-8'))
    publish(out / 'N64Recomp-LICENSE.txt', (source / 'LICENSE').read_bytes())

    receipt = dict(
        generator_source_pin=pin,
        generator_binary_sha256=sha(args.rsp_recomp.resolve().read_bytes()),
        command=command,
        original_sha256=sha(original),
        decompressed_sha256=sha(decomp),
        identities=identities,
        reference_comparison=reference,
        artifacts={
            str(artifact.name): sha(artifact.read_bytes())
            for artifact in sorted(out.iterdir())
            if artifact.is_file()
        },
    )
    (evidence / 'generation-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n')
if __name__=='__main__':main()
