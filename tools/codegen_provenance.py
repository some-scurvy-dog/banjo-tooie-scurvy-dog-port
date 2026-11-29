"""Fail-closed local codegen provenance. Receipts are emitted only by generators."""
from pathlib import Path
import argparse
import hashlib
import json
import re

RECEIPT = 'codegen-receipt.json'
REQUIRED_INPUTS = tuple('tools/' + name + '.py' for name in (
    'prepare_codegen', 'compile_current_codegen', 'codegen_provenance', 'codegen_io',
    'instrument_continuous', 'instrument_audio_pacing', 'prepare_core1_metadata',
    'prepare_main_metadata', 'prepare_core2_reference', 'prepare_overlay_validation',
    'prepare_boot_reference', 'prepare_native_fixture', 'prepare_ipl3_shape', 'prepare_heap_patch',
    'render_wrapper_contract', 'render_wrapper_validator', 'verify_render_wrapper_image',
    'lift_persistent_continuations')) + (
    'config/startup_coverage.json', 'config/boundary_adjustments.json',
    'config/runtime_exclusions.json', 'config/tooie.us.toml',
    'config/selected.syms.toml', 'config/overlay-ids.txt', 'config/symbol_renames.json',
    'patches/game/heap.c', 'patches/initialize.c', 'patches/game/heap.ld',
    'patches/render_wrapper/guest/production/graphics_buffers.c',
    'patches/render_wrapper/guest/production/family.c',
    'patches/render_wrapper/guest/production/model_nodes.c',
    'patches/render_wrapper/guest/production/player_release.c',
    'patches/game/hud_projection.c', 'patches/game/hud_policy.h',
    'patches/game/native_aspect_projection.c', 'patches/game/widescreen_settings_abi.h',
    'patches/game/actor_distance.c', 'patches/game/hud_counters.c', 'patches/game/egg_cursor.c',
    'src/boot_hooks.h',
    'deps/LLVM-19.1.3-Windows-X64/bin/clang.exe',
    'deps/LLVM-19.1.3-Windows-X64/bin/ld.lld.exe')
# Configuration the generator writes into its prepared configuration root. Every other required input is a
# maintained source, header, tool or pinned compiler that generation consumes and must not change under it.
PREPARED_CONFIGURATION = ('config/tooie.us.toml', 'config/selected.syms.toml', 'config/overlay-ids.txt',
                          'config/symbol_renames.json')
MAINTAINED_INPUTS = tuple(name for name in REQUIRED_INPUTS if name not in PREPARED_CONFIGURATION)
# Outputs every receipt must itself enumerate. An absent one is refused, never authenticated by its absence from a
# self-enumerated output set; module-semantic.json is the patch image's semantic subrecord, not a second receipt.
REQUIRED_OUTPUTS = ('render_layout.h', 'original_replacements.inc', 'heap-patch-products/module-semantic.json')
# RSP and dependency overlays have separate generators/receipts; CPU regeneration must not bless outputs it did
# not reproduce. Only files directly in the generated root and these product directories belong to a receipt.
CPU_OUTPUT_DIRECTORIES = ('test-fixtures', 'heap-patch-products')
# Replay regenerates these scripts' outputs, but cannot re-attest changed preparation tools, prepared config,
# generator binary or metadata outputs.
REPLAY_REGENERATED_INPUTS = frozenset({'tools/instrument_continuous.py', 'tools/instrument_audio_pacing.py',
                                       'tools/compile_current_codegen.py'})
# The CPU translation replay rewrites; patch products, metadata and headers are inherited unchanged.
REPLAY_REGENERATED_OUTPUTS = frozenset({'funcs.h', 'lookup.cpp', 'recomp_overlays.inl',
                                        'test-fixtures/audio_pacing_functions.inc'})


def sha(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def generated_directory(root, directory=None):
    root = Path(root).resolve()
    result = (Path(directory) if directory is not None else root / 'generated').resolve()
    if result != root / 'generated':
        allowed = any(result.is_relative_to(root / area) for area in ('.codegen', 'local'))
        if not allowed or result.name != 'generated':
            raise ValueError('Temporary CPU output must be a generated directory under .codegen or local')
    return result



def configuration_directory(root, generated_dir=None):
    root = Path(root).resolve()
    generated = generated_directory(root, generated_dir)
    intended = root / 'config' if generated == root / 'generated' else generated.parent / 'config'
    resolved = intended.resolve()
    if resolved != intended:
        raise ValueError('Prepared configuration root must not alias or escape its intended sibling')
    return resolved


def outputs(root, generated_dir=None):
    directory = generated_directory(root, generated_dir)
    manifest = {}
    for path in sorted(directory.rglob('*')):
        if not path.is_file() or path.name == RECEIPT:
            continue
        name = path.relative_to(directory)
        if path.parent == directory or name.parts[0] in CPU_OUTPUT_DIRECTORIES:
            manifest[name.as_posix()] = sha(path)
    return manifest


def replay_inherited(name):
    """Whether replay keeps this output from the receipt-bearing generation instead of rewriting it."""
    if name.startswith('heap-patch-products/'):
        return True
    return not (name.endswith('.c') or name in REPLAY_REGENERATED_OUTPUTS)


def write_receipt(root, inputs, evidence, generated_dir=None, required_inputs=REQUIRED_INPUTS):
    root = Path(root).resolve()
    # A required input reached through a junction (shared pinned deps checkout)
    # keeps its logical name. Any other actual enumerated input physically beneath the exact resolved deps
    # target keeps its logical deps-relative name once root/deps/<relative> is proven to be that same file with
    # the same digest; every other outside input stays absolute.
    aliases = {}
    for name in required_inputs:
        physical = (root / name).resolve()
        if not physical.is_relative_to(root) and aliases.setdefault(physical, name) != name:
            raise ValueError(f'Ambiguous required input alias: {physical}')
    deps = (root / 'deps').resolve()
    junctioned_deps = deps.is_dir() and not deps.is_relative_to(root) and not root.is_relative_to(deps)
    manifest = {}
    for path in inputs:
        path = Path(path).resolve()
        digest = sha(path)
        if path in aliases:
            name = aliases[path]
            if sha(root / name) != digest:
                raise ValueError(f'Aliased required input differs from its logical path: {name}')
        elif path.is_relative_to(root):
            name = path.relative_to(root).as_posix()
        elif junctioned_deps and path.is_relative_to(deps):
            name = Path('deps', path.relative_to(deps)).as_posix()
            logical = root / name
            if not logical.is_file() or logical.resolve() != path or sha(logical) != digest:
                raise ValueError(f'Junctioned deps input differs from its logical path: {name}')
        else:
            name = str(path)
        if manifest.setdefault(name, digest) != digest:
            raise ValueError(f'Conflicting codegen receipt input: {name}')
    directory = generated_directory(root, generated_dir)
    produced = outputs(root, directory)
    absent = [name for name in REQUIRED_OUTPUTS if name not in produced]
    if absent:
        raise ValueError(f'Generation did not produce required outputs: {absent}; no receipt written')
    receipt = dict(schema=1, inputs=manifest, outputs=produced, evidence=evidence)
    destination = directory / RECEIPT
    temporary = destination.with_suffix('.tmp')
    temporary.write_text(json.dumps(receipt, indent=2, sort_keys=True) + '\n')
    temporary.replace(destination)
    return receipt


def validate(root, required_inputs=REQUIRED_INPUTS, replay=False, generated_dir=None):
    root = Path(root).resolve()
    directory = generated_directory(root, generated_dir)
    path = directory / RECEIPT
    try:
        receipt = json.loads(path.read_text())
    except (OSError, ValueError) as error:
        raise ValueError('Missing/invalid codegen receipt; run full prepare_codegen.py') from error
    if receipt.get('schema') != 1 or not isinstance(receipt.get('inputs'), dict):
        raise ValueError('Unsupported codegen receipt')
    missing = set(required_inputs) - receipt['inputs'].keys()
    if missing:
        raise ValueError(f'Codegen receipt missing required input: {sorted(missing)}')
    replay_inputs = REPLAY_REGENERATED_INPUTS if replay else frozenset()
    for name, digest in receipt['inputs'].items():
        if name in replay_inputs:
            continue
        source = root / name
        if not source.is_file() or sha(source) != digest:
            raise ValueError(f'Codegen input changed: {name}; regenerate before building')
    actual = outputs(root, directory)
    expected = receipt.get('outputs', {})
    if not isinstance(expected, dict):
        raise ValueError('Unsupported codegen receipt')
    if 'render_layout.h' not in expected:
        raise ValueError('Codegen receipt lacks authenticated rendering layout')
    unauthenticated = [name for name in REQUIRED_OUTPUTS if name not in expected]
    if unauthenticated:
        raise ValueError(f'Codegen receipt lacks required generated outputs: {unauthenticated}')
    if replay:
        actual = {name: digest for name, digest in actual.items() if replay_inherited(name)}
        expected = {name: digest for name, digest in expected.items() if replay_inherited(name)}
    if not expected or actual != expected:
        raise ValueError('Codegen output set/content differs from receipt; regenerate before building')
    if not replay:
        # Receipt-bearing outputs are full ordinary generation or its replay;
        # the canonical --player-inputs image never writes a receipt.
        from render_wrapper_contract import ORDINARY_ACTOR_BUNDLE
        from verify_render_wrapper_image import verify
        verify(directory, receipt=receipt, bundle=ORDINARY_ACTOR_BUNDLE)
    return receipt


def validate_sdl(path, pinned, observer=''):
    if observer and not re.fullmatch('[0-9a-fA-F]{64}', observer):
        raise ValueError('SDL observer override must be exactly 64 hexadecimal characters')
    actual = sha(path)
    expected = observer.lower() if observer else pinned.lower()
    if actual != expected:
        raise ValueError(f'SDL DLL hash mismatch: expected {expected}, found {actual}')
    return actual


def validate_build(root, executable):
    validate(root)
    executable = Path(executable)
    try:
        receipt = json.loads(executable.with_name('codegen-build-receipt.json').read_text())
    except (OSError, ValueError) as error:
        raise ValueError('Missing codegen build receipt; rebuild executable') from error
    expected = {'schema': 1, 'executable_sha256': sha(executable),
                'codegen_receipt_sha256': sha(Path(root) / 'generated' / RECEIPT)}
    if receipt != expected:
        raise ValueError('Executable/codegen build receipt mismatch; rebuild executable')
    return expected


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--attest-build', type=Path)
    parser.add_argument('--generated-dir', type=Path)
    args = parser.parse_args()
    validate(args.root, generated_dir=args.generated_dir)
    if args.attest_build:
        receipt = {'schema': 1, 'executable_sha256': sha(args.attest_build),
                   'codegen_receipt_sha256': sha(generated_directory(args.root, args.generated_dir) / RECEIPT)}
        destination = args.attest_build.with_name('codegen-build-receipt.json')
        destination.write_text(json.dumps(receipt, indent=2) + '\n')
    print('Codegen provenance verified')


if __name__ == '__main__':
    main()
