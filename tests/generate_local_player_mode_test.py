#!/usr/bin/env python3
"""L12 focused test: generate_local.py --player's two stages and the unchanged full route.

`--stage decomp` (Linux/WSL) builds only the decomp ROM/ELF inputs; `--stage inputs` runs the selected-symbol,
data-name and audio preparation from supplied references using native RSPRecomp. The optional ELF path also uses
native N64Recomp.

Loads tools/generate_local.py and replaces each subprocess, hash and toolchain step with a
recorder. It needs no ROM, dependency, network or WSL, and writes only below a temporary folder.
It proves command construction and refusal order, not that either mode generates correct source.

    python -I tests/generate_local_player_mode_test.py <repo>
"""
import argparse
import contextlib
import hashlib
import importlib.util
import io
import json
import os
import sys
import tempfile
import types
from pathlib import Path
from unittest.mock import patch


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


@contextlib.contextmanager
def patched(module, **values):
    saved = {name: getattr(module, name) for name in values}
    module.__dict__.update(values)
    try:
        yield
    finally:
        module.__dict__.update(saved)


def forbidden(*args, **kwargs):
    raise AssertionError('called before the expected refusal')


def refused(module, argv):
    """main(argv) with hashing and every command forbidden; return (exception, stderr)."""
    stderr = io.StringIO()
    with patched(module, run=forbidden, validate_pinned_hashes=forbidden), contextlib.redirect_stderr(stderr):
        try:
            module.main(argv)
        except (SystemExit, RuntimeError) as error:
            return error, stderr.getvalue()
    raise SystemExit('FAIL: main() did not refuse ' + ' '.join(argv))


def native_rom_cases(module, tmp, host, suffix):
    decomp = tmp / f'decomp with spaces {host}'
    decomp.mkdir()
    rom = tmp / 'original input.z64'
    rom.write_bytes(b'test input')
    output = decomp / 'decompressed.us.z64'
    expected = b'verified output'
    result = b'wrong output'
    build = module.ROOT / 'build/native-rom'
    configure = ['cmake', '-S', module.ROOT / 'tools/rom_decompressor', '-B', build, '-G', 'Ninja',
                 '-DCMAKE_BUILD_TYPE=Release']
    if host == 'nt':
        compiler = tmp / 'LLVM-19.1.3-Windows-X64/bin/clang-cl.exe'
        configure.extend([f'-DCMAKE_CXX_COMPILER={compiler}', '-DCMAKE_MT:STRING=mt.exe'])
    configure.append(f'-DTOOIE_DEPS_ROOT={tmp}')
    calls = []

    def tool(command, *, cwd=None):
        calls.append(command)
        if command[0] == 'cmake':
            return
        need(command[0] == build / ('rom_decompressor' + suffix), 'native decompressor name')
        need(Path(command[1]).name == command[1] and Path(command[2]).name == command[2],
             'pinned narrow-argv tool receives relative names')
        need((cwd / command[1]).read_bytes() == rom.read_bytes(), 'tool receives the original input')
        (cwd / command[2]).write_bytes(result)

    with patched(module, run=tool, DECOMP_SHA256=hashlib.sha256(expected).hexdigest(),
                 os=types.SimpleNamespace(name=host, link=os.link)):
        try:
            module.prepare_player_rom(rom, decomp, tmp)
        except RuntimeError:
            pass
        else:
            need(False, 'wrong native decompression was accepted')
        need(not output.exists(), 'wrong decompressed output was left in place')
        need(calls[:2] == [configure, ['cmake', '--build', build, '--target', 'rom_decompressor']],
             f'{host} native decompressor uses only its host compiler options')
        result = expected
        need(module.prepare_player_rom(rom, decomp, tmp) == output and output.read_bytes() == expected,
             'verified decompression was published')
        with patched(module, run=forbidden):
            need(module.prepare_player_rom(rom, decomp, tmp) == output, 'matching output reused')
            output.write_bytes(b'unrelated contents')
            try:
                module.prepare_player_rom(rom, decomp, tmp)
            except RuntimeError:
                pass
            else:
                need(False, 'existing incorrect input was accepted')
            need(output.read_bytes() == b'unrelated contents', 'unrelated output was changed')


class Pipeline:
    """main() through the audio step, with every external effect recorded."""

    def __init__(self, module, tmp):
        self.module, self.deps = module, tmp / 'deps'
        self.decomp = self.deps / 'banjo-tooie'
        for name in ('baserom.us.z64', 'decompressed.us.z64', 'build/us/banjotooie_decompressed.z64',
                     'build/us/banjotooie_decompressed.elf', 'tools/requirements.txt',
                     'tools/splat/requirements.txt'):
            (self.decomp / name).parent.mkdir(parents=True, exist_ok=True)
            (self.decomp / name).write_bytes(b'stub')
        self.rom = tmp / 'rom.z64'
        self.rom.write_bytes(b'stub')

    def __call__(self, *extra, stage=None, host='posix'):
        m, commands = self.module, []
        self.commands = commands
        is_file = Path.is_file
        venv_python = m.ROOT / '.venv-codegen/bin/python'

        def record(command, *, cwd=None):
            command = [str(value) for value in command]
            commands.append(command)
            if '--evidence' in command:  # both preparers create their evidence folder
                Path(command[command.index('--evidence') + 1]).mkdir(parents=True, exist_ok=True)

        with patched(m, run=record, require_hash=lambda path, expected, label: expected,
                     sha256=lambda path: m.DECOMP_SHA256,
                     materialize_codegen_tools=lambda deps, decomp: None,
                     executable=lambda build, name: build / name,
                     os=types.SimpleNamespace(name=host, cpu_count=lambda: 1)), \
                patch.object(Path, 'is_file', lambda path: True if path == venv_python else is_file(path)), \
                contextlib.redirect_stdout(io.StringIO()):
            code = m.main(['--rom', str(self.rom), '--deps-dir', str(self.deps), '--jobs', '1', *extra])
        need(code == 0, 'recorded pipeline completes')
        if stage == 'decomp':
            return commands
        cpu = [c for c in commands if c[1].endswith(('prepare_codegen.py', 'select_player_symbols.py'))]
        audio = [c for c in commands if c[1].endswith('prepare_audio_rsp.py')]
        need(len(cpu) == 1 and len(audio) == 1, 'one CPU and one audio command')
        need(commands.index(cpu[0]) < commands.index(audio[0]), 'audio runs after CPU')
        return cpu[0], audio[0], [c for c in commands if c not in (cpu[0], audio[0])]

    def python_command(self, script, *tail):
        m = self.module
        return [str(v) for v in (m.ROOT / '.venv-codegen/bin/python', m.ROOT / 'tools' / script,
                                 '--rom', self.decomp / 'baserom.us.z64', *tail)]

    def expected_cpu(self, cpu_evidence, *tail):
        return self.python_command('prepare_codegen.py', '--decomp-root', self.decomp,
                                   '--n64recomp', self.deps / 'N64Recomp-codegen/build/N64Recomp',
                                   '--evidence', cpu_evidence, *tail)

    def expected_audio(self, evidence, *tail):
        return self.python_command('prepare_audio_rsp.py', '--decompressed-rom', self.decomp / 'decompressed.us.z64',
                                   '--rsp-recomp', self.deps / 'N64Recomp-codegen/build/RSPRecomp',
                                   '--n64recomp-source', self.deps / 'N64Recomp-codegen',
                                   '--evidence', evidence / 'audio', *tail)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    repo = parser.parse_args().repo.resolve()
    need((repo / 'tools/requirements-codegen.txt').is_file(), 'run against the checkout root')
    sys.dont_write_bytecode = True  # no __pycache__ in the checkout
    spec = importlib.util.spec_from_file_location('generate_local_under_test', repo / 'tools/generate_local.py')
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)

    with tempfile.TemporaryDirectory() as name:
        tmp = Path(name).resolve()
        hosts = [('nt', '.exe'), ('posix', '')]
        for host, suffix in hosts:
            native_rom_cases(m, tmp, host, suffix)
        ref = tmp / 'reference-generated'
        absent_rom = str(tmp / 'absent.z64')

        # 1. The exact CLI conflict is refused by argparse, before hashing, the platform check or any write.
        for order in (['--player', '--reference-generated', str(ref)], ['--reference-generated', str(ref), '--player']):
            error, text = refused(m, ['--rom', absent_rom, '--evidence', str(tmp / 'conflict'), *order])
            need(isinstance(error, SystemExit) and error.code == 2 and '--reference-generated' in text,
                 '--player with --reference-generated refused: ' + text)
        need(not (tmp / 'conflict').exists(), 'conflict refusal wrote nothing')
        for argv in (['--player'], ['--stage', 'inputs'], ['--stage', 'decomp']):
            error, text = refused(m, ['--rom', absent_rom, '--evidence', str(tmp / 'pairing'), *argv])
            need(isinstance(error, SystemExit) and error.code == 2 and '--stage' in text,
                 'stage pairing refused: ' + text)
        need(not (tmp / 'pairing').exists(), 'pairing refusal wrote nothing')

        # 3. The ROM is checked before any command on every route.
        for extra in ([], ['--player', '--stage', 'decomp'], ['--player', '--stage', 'inputs']):
            caught = None
            with patched(m, run=forbidden):
                try:
                    m.main(['--rom', absent_rom, '--evidence', str(tmp / 'platform'), *extra])
                except (RuntimeError, FileNotFoundError) as error:
                    caught = error
            need(isinstance(caught, FileNotFoundError), 'ROM checked before any command ' + str(extra))
        need(not (tmp / 'platform').exists(), 'platform/ROM refusals wrote nothing')

        # 4. Recorded pipeline: the player also needs the pinned patch-header view.
        pipe = Pipeline(m, tmp)
        evidence = tmp / 'evidence'
        legacy_cpu, legacy_audio, legacy_rest = pipe('--evidence', str(evidence))
        need(legacy_cpu == pipe.expected_cpu(evidence / 'codegen'), 'legacy CPU command unchanged')
        need(legacy_audio == pipe.expected_audio(evidence), 'legacy audio command unchanged')
        legacy_receipt = (evidence / 'generate-local.json').read_bytes()
        need('cpu_mode' not in json.loads(legacy_receipt), 'legacy receipt fields unchanged')
        ref_evidence = tmp / 'evidence-ref'
        ref_cpu, ref_audio, _ = pipe('--evidence', str(ref_evidence), '--reference-generated', str(ref))
        need(ref_cpu == pipe.expected_cpu(ref_evidence / 'codegen', '--reference-generated', ref),
             'legacy CPU reference comparison unchanged')
        need(ref_audio == pipe.expected_audio(ref_evidence, '--reference-generated', ref / 'audio_mission01'),
             'legacy audio reference comparison unchanged')

        # 4a. The decomp stage: only the decomp/Linux-toolchain bootstrap and the decomp build; no generator.
        decomp_commands = pipe('--evidence', str(tmp / 'evidence-decomp'), '--player', '--stage', 'decomp',
                               stage='decomp')
        need(not any(c[1].endswith(('prepare_codegen.py', 'prepare_audio_rsp.py', 'export_guest_data_syms.py'))
                     for c in decomp_commands), 'decomp stage runs no generator step')
        boot = legacy_rest[0]
        need(boot[1].endswith('bootstrap_dependencies.py'), 'bootstrap runs first')
        at = boot.index('n64recomp_codegen')
        expected_boot = boot[:at - 1] + boot[at + 1:]
        need(decomp_commands[0] == expected_boot, 'decomp stage bootstraps the decomp and its Linux tools only')
        legacy_build = [c for c in legacy_rest[1:] if c[0] != 'cmake']
        need(len(legacy_build) == len(legacy_rest) - 3, 'the full route builds its Linux N64Recomp with two cmake steps')
        need(decomp_commands[1:] == legacy_build, 'decomp stage keeps the venv and decomp build steps')
        need(not any('N64Recomp' in part for c in decomp_commands for part in c), 'decomp stage uses no N64Recomp')

        # The native player route uses supplied references and a separate log directory on every run.
        python = sys.executable
        m.ROOT = tmp / 'native checkout'
        native = m.ROOT / 'build/native-codegen'
        refs = tmp / 'original-symbols'
        refs.mkdir()
        ref_elf = pipe.decomp / 'build/us/banjotooie_decompressed.elf'
        # Only the supplied symbol files and the user's ROM should be needed on this route.
        ref_elf.unlink()
        (pipe.decomp / 'baserom.us.z64').unlink()
        (pipe.decomp / 'build/us/banjotooie_decompressed.z64').unlink()
        real_is_file = Path.is_file
        args = ('--evidence', str(evidence), '--player', '--stage', 'inputs', '--reference-dir', str(refs))
        for host, suffix in hosts:
            previous = None
            rsp = native / ('RSPRecomp' + suffix)
            n64recomp = native / ('N64Recomp' + suffix)
            for _ in range(2):
                with patch.object(Path, 'is_file', lambda path: path == rsp or real_is_file(path)):
                    cpu, audio, other = pipe(*args, host=host)
                run_dir = Path(cpu[cpu.index('--evidence') + 1])
                need(run_dir.parent == evidence and run_dir.name.startswith('player-'), 'per-run log directory')
                need(cpu == [str(v) for v in (python, m.ROOT / 'tools/select_player_symbols.py',
                     '--overlays', pipe.decomp / 'overlays.us.toml', '--reference-dir', refs,
                     '--reference-elf', ref_elf, '--n64recomp', n64recomp, '--evidence', run_dir)],
                     'one standalone selector handles functions, overlay IDs and data names')
                need(audio == [str(v) for v in (python, m.ROOT / 'tools/prepare_audio_rsp.py',
                     '--rom', pipe.rom, '--decompressed-rom', pipe.decomp / 'decompressed.us.z64',
                     '--rsp-recomp', rsp, '--n64recomp-source', pipe.deps / 'N64Recomp-codegen',
                     '--evidence', run_dir / 'audio')], 'audio uses the same run directory')
                need(other == [[str(v) for v in (python, m.ROOT / 'tools/bootstrap_dependencies.py', '--deps-dir',
                     pipe.deps, '--only', 'banjo_tooie_decomp', '--only', 'n64recomp_codegen',
                     '--only', 'banjo_tooie_patch_headers')]], 'only required dependency setup runs')
                receipt = (run_dir / 'generate-local.json').read_bytes()
                details = json.loads(receipt)
                need(details['cpu_mode'] == 'player-inputs' and details['n64recomp_sha256'] is None,
                     'the supplied references need no dump executable')
                if previous is None:
                    previous = run_dir, receipt
                    (run_dir / 'audio' / 'test-log').write_bytes(b'first run')
                else:
                    first, first_receipt = previous
                    need(first != run_dir and (first / 'generate-local.json').read_bytes() == first_receipt and
                         (first / 'audio' / 'test-log').read_bytes() == b'first run', 'first run retained')
            # An executable from the other host must not be used as an implicit fallback.
            foreign_rsp = native / ('RSPRecomp' if suffix else 'RSPRecomp.exe')
            with patch.object(Path, 'is_file', lambda path: path == foreign_rsp or real_is_file(path)):
                try:
                    pipe(*args, host=host)
                except FileNotFoundError as error:
                    need(str(rsp) in str(error), 'missing native RSP tool identified')
                    need(len(pipe.commands) == 1 and pipe.commands[0][1].endswith('bootstrap_dependencies.py'),
                         'missing tool refused before symbol and audio generation')
                else:
                    need(False, 'a foreign executable satisfied native tool selection')

            # Without supplied references the same host also needs the native CPU generator.
            elf_args = ('--evidence', str(evidence), '--player', '--stage', 'inputs',
                        '--reference-elf', str(ref_elf))
            with patch.object(Path, 'is_file', lambda path: path in (ref_elf, rsp, n64recomp) or real_is_file(path)):
                cpu, audio, _ = pipe(*elf_args, host=host)
            need(cpu[cpu.index('--n64recomp') + 1] == str(n64recomp) and
                 audio[audio.index('--rsp-recomp') + 1] == str(rsp), 'native pair used for ELF inputs')
            run_dir = Path(cpu[cpu.index('--evidence') + 1])
            need(json.loads((run_dir / 'generate-local.json').read_bytes())['n64recomp_sha256'] == m.DECOMP_SHA256,
                 'ELF input records the CPU generator digest')
        need((evidence / 'generate-local.json').read_bytes() == legacy_receipt, 'prior full receipt retained')

    print('generate_local_player_mode: ok (recorded commands and refusals; no generation executed)'
          )


if __name__ == '__main__':
    main()
