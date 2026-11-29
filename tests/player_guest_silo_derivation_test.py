#!/usr/bin/env python3
"""Focused ROM-free test: the selected guest recipe needs no preserved Silo input or host-built generator pin.

Checks:
- prepare_player_guest.py, cmake/SelectedGuest.cmake and prepare_camera_bridge.py carry no preserved-reference
  plumbing, and the fresh recipe keeps its step order and final selected-image gate;
- the Silo data reference is the boot owner's constant data symbols plus the authored SILO_DATA_SYMBOLS, and the fixture frame
  facts are measured from generated text in the supported prologue/restore form; SELECTED_TRANSLATED_FRAMES_RECORDED is
  the roster plus historical provenance, never a gate (synthetic text);
- the original generator is accepted only as the pinned checkout's own clean build (synthetic Git checkout), and no
  stage pins its host-built bytes.

It needs no ROM, toolchain, WSL or build folder (Git only for the generator case) and writes only below a temporary
folder. It proves the recipe's shape and the helpers' behaviour, not that a real preparation passes.

    python -I tests/player_guest_silo_derivation_test.py <repo>
"""
import argparse
import ast
import contextlib
import importlib.util
import io
import json
import re
import shutil
import subprocess
import sys
import tempfile
import types
from pathlib import Path

HOST_BUILT_GENERATOR = '34958d6ae8c047adb772090c75fdcc051036646a1db58595694f814c3a4a09b6'
STAGES = ('prepare_baseline_raw.py', 'prepare_boot_heap.py', 'prepare_render_bridge.py', 'prepare_silo_bridge.py')


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def assignments(path):
    """Top-level literal assignments and function sources of one module, without importing it."""
    text = path.read_text(encoding='utf-8')
    tree = ast.parse(text)
    values, functions = {}, {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name):
            try:
                values[node.targets[0].id] = ast.literal_eval(node.value)
            except ValueError:
                pass
        elif isinstance(node, ast.FunctionDef):
            functions[node.name] = ast.get_source_segment(text, node)
    return text, values, functions


@contextlib.contextmanager
def patched(module, **values):
    saved = {name: getattr(module, name) for name in values}
    module.__dict__.update(values)
    try:
        yield
    finally:
        module.__dict__.update(saved)


def run_main(module, argv, **values):
    """main() with sys.platform 'linux' and the given replacements; return (exception, stderr)."""
    fake_sys = types.SimpleNamespace(platform='linux', executable=sys.executable, path=[])
    saved_argv, sys.argv = sys.argv, ['prepare_player_guest.py', *argv]
    stderr = io.StringIO()
    try:
        with patched(module, sys=fake_sys, **values), contextlib.redirect_stderr(stderr), \
                contextlib.redirect_stdout(io.StringIO()):
            try:
                module.main()
            except (SystemExit, ValueError) as error:
                return error, stderr.getvalue()
        return None, stderr.getvalue()
    finally:
        sys.argv = saved_argv


def body(name, frame):
    prologue = f'    ctx->r29 = ADD32(ctx->r29, -0X{frame:X});\n' if frame else ''
    restore = f'    ctx->r29 = ADD32(ctx->r29, 0X{frame:X});\n' if frame else ''
    return f'RECOMP_FUNC void {name}(uint8_t* rdram, recomp_context* ctx) {{\n{prologue}    ;\n{restore}}}\n'


def git(cwd, *args):
    return subprocess.run(['git', '-c', 'user.name=fixture', '-c', 'user.email=fixture@example.invalid', *args],
                          cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()


def check_recipe(repo, notes):
    guest = repo / 'tools/baseline/prepare_player_guest.py'
    for path in (guest, repo / 'cmake/SelectedGuest.cmake'):
        text = path.read_text(encoding='utf-8')
        for token in ('standalone-reference', 'STANDALONE_REFERENCE', 'standalone_reference'):
            need(token not in text, f'{path.name} still names {token}')
    # The camera keeps the retired image's facts (receipt legacy_standalone_reference) but reads no copy of it.
    camera = (repo / 'tools/baseline/prepare_camera_bridge.py').read_text(encoding='utf-8')
    for token in ("prior/'boot.bin'", "prior/'data.syms.toml'", "prior/'receipt.json'"):
        need(token not in camera, f'prepare_camera_bridge.py still reads {token}')
    m = load(guest, 'prepare_player_guest_under_test')
    need(not any(name.endswith('/render-bridge-silo-candidate') for name in m.OUTPUTS) and not hasattr(m, 'SILO'),
         'the retired Honey comparison stage owns no Silo output folder')
    need('--cpu625' in m.SELECTION and '--flap-flip-landing' in m.SELECTION, 'the player selection is the BK pipeline')
    with tempfile.TemporaryDirectory() as name:
        root = Path(name).resolve() / 'recorded'
        events, carrier_selection = [], {}

        def record_step(command, **kwargs):
            script = Path(command[1]).name
            events.append([script, *[str(a) for a in command[4:]]])
            if script == 'prepare_render_bridge.py':
                camera_dir = root / m.CAMERA
                (camera_dir / 'boot.bin').write_bytes(b'not the selected image')
                (camera_dir / 'render_bridge_layout.h').write_text('')
                (camera_dir / 'receipt.json').write_text('{}')

        def carrier(*args, **kwargs):
            events.append(['carrier'])
            carrier_selection.update(kwargs)

        sys.modules['prepare_camera_bridge'] = types.SimpleNamespace(compile_backpack621_carrier=carrier)
        try:
            error, _ = run_main(m, ['--root', str(root), '--rom', str(root / 'absent.z64')],
                                prepare_native_references=lambda root_, rom_: events.append(['native']),
                                subprocess=types.SimpleNamespace(run=record_step))
        finally:
            del sys.modules['prepare_camera_bridge']
        need(isinstance(error, ValueError) and 'selected player guest image' in str(error),
             'final selected-image gate still applies')
        need(events == [['native'], ['prepare_baseline_raw.py'], ['prepare_boot_heap.py'], ['carrier'],
                        ['prepare_render_bridge.py', '--camera', '--raw', '--image', *m.SELECTION]],
             'step order: ' + json.dumps(events))
        need(carrier_selection.get('ckpack_copy_storage') is False and carrier_selection.get('bk_pipeline') is True,
             'carrier selection equals the BK image selection')
        need(not (root / m.CAMERA / 'PLAYER_GUEST.json').exists(), 'no player record after a failed image gate')
    error, text = run_main(m, ['--rom', 'x', '--standalone-reference', 'y'])
    need(isinstance(error, SystemExit) and error.code == 2 and 'standalone-reference' in text,
         'the retired reference argument is refused')


def check_derivation(repo):
    camera_text, camera, functions = assignments(repo / 'tools/baseline/prepare_camera_bridge.py')
    _, silo, _ = assignments(repo / 'tools/baseline/prepare_silo_bridge.py')
    names = camera['SILO_DATA_SYMBOLS']
    need(len(names) == 24 and list(names) == sorted(set(names)), 'SILO_DATA_SYMBOLS: 24 sorted unique names')
    need(all(re.fullmatch('D_[0-9A-F]{8}', n) for n in names), 'SILO_DATA_SYMBOLS are address names')
    need(set(names) <= set(silo['RENDER_DATA']), 'SILO_DATA_SYMBOLS is a reviewed RENDER_DATA subset')
    frames = camera['SELECTED_TRANSLATED_FRAMES_RECORDED']
    # The actor-palette helpers are measured against their actor.o frames, never bound (P2).
    roster = {'func_800DCF48', 'func_800DD998', *silo['PAIR'], *silo['PLAYER_HELPERS']}
    need(set(frames) == roster and not set(frames) & set(silo['ACTOR_HELPERS']), 'frame table covers exactly the bound fixture roster')
    need(all(type(v) is int and v >= 0 and v % 8 == 0 for v in frames.values()), 'frames are 8-aligned byte counts')
    need("data=silo_data_symbols(boot_owner.data_symbols())" in camera_text,
         'the camera data reference derives from the fresh heap symbols')
    need("frame_facts=selected_frame_facts(root,out,selected_shared['actor']['frames'])" in camera_text, 'the receipt frames are measured')
    held = types.SimpleNamespace(RENDER_DATA=set(silo['RENDER_DATA']))
    space = dict(re=re, held=held, SILO_DATA_SYMBOLS=names)
    exec(functions['silo_data_symbols'] + '\n' + functions['translated_frames'], space)
    heap = {'section': [{'name': '.absolute_boot_data', 'vram': 0, 'size': 0,
                         'symbols': [{'name': 'boot_osClockRate', 'vram': 0x80007000},
                                     {'name': 'D_8003F750', 'vram': 0x8003F750}]}]}
    derived = space['silo_data_symbols'](json.loads(json.dumps(heap)))
    need(derived['section'][0]['symbols'] == heap['section'][0]['symbols'] +
         [{'name': n, 'vram': int(n[2:], 16)} for n in names], 'heap symbols first, then the authored names in order')
    for clash in ({'name': names[3], 'vram': 1}, {'name': 'D_other', 'vram': int(names[5][2:], 16)}):
        collided = json.loads(json.dumps(heap))
        collided['section'][0]['symbols'].append(clash)
        try:
            space['silo_data_symbols'](collided)
        except AssertionError:
            continue
        need(False, f'a heap name or address collision is refused: {clash}')
    extract = load(repo / 'tests/extract_heap_realloc.py', 'extract_under_test').extract
    text = ''.join(body(n, v) for n, v in frames.items())
    need(space['translated_frames'](extract, text, frames) == frames, 'measured frames equal the generated prologues')
    changed = text.replace(body('func_800DCF48', frames['func_800DCF48']), body('func_800DCF48', 48))
    need(space['translated_frames'](extract, changed, frames)['func_800DCF48'] == 48, 'a different prologue is seen')
    need(space['translated_frames'](extract, body('tooie_player_end', 0), ['tooie_player_end']) == {'tooie_player_end': 0},
         'a frameless body measures zero')
    odd = body('func_800DCF48', 40).replace('ADD32(ctx->r29, 0X28)', 'ADD32(ctx->r29, 0X30)')
    try:
        space['translated_frames'](extract, odd, ['func_800DCF48'])
    except AssertionError:
        pass
    else:
        need(False, 'a restore that does not match the prologue is refused')


def check_generator(repo, notes):
    for name in STAGES:
        text = (repo / 'tools/baseline' / name).read_text(encoding='utf-8')
        pinned = [line for line in text.splitlines() if HOST_BUILT_GENERATOR in line]
        need(all(line.startswith('LEGACY_GENERATOR_SHA256 = ') for line in pinned),
             f'{name} pins the host-built generator bytes')
        need('verify_generator(root)' in text, f'{name} checks the generator source contract')
    if shutil.which('git') is None:
        notes.append('generator source cases skipped: no git')
        return
    codegen = load(repo / 'tools/baseline/prepare_codegen_fp.py', 'prepare_codegen_fp_under_test')
    with tempfile.TemporaryDirectory() as name:
        root = Path(name).resolve()
        base = root / 'deps/N64Recomp-codegen'
        base.mkdir(parents=True)
        git(base, 'init', '-q')
        (base / 'CMakeLists.txt').write_text('project(N64Recomp)\n')
        git(base, 'add', 'CMakeLists.txt')
        git(base, 'commit', '-q', '-m', 'pinned')
        head = git(base, 'rev-parse', 'HEAD')
        lock = {'n64recomp_codegen': {'kind': 'git', 'directory': 'N64Recomp-codegen', 'commit': head}}
        (root / 'dependencies.lock.json').write_text(json.dumps(lock))
        build = base / 'build'
        build.mkdir()
        executable = build / 'N64Recomp'
        executable.write_bytes(b'any host build')
        executable.chmod(0o755)
        cache = build / 'CMakeCache.txt'
        cache.write_text(f'CMAKE_BUILD_TYPE:STRING=Release\nCMAKE_HOME_DIRECTORY:INTERNAL={base.as_posix()}\n')
        record = codegen.verify_generator(root)
        need(record['base_revision'] == head and Path(record['executable']) == executable.resolve(),
             'a clean pinned source build is accepted')
        executable.write_bytes(b'another host compiler')
        need(codegen.verify_generator(root)['sha256'] != record['sha256'], 'other host bytes are accepted and recorded')

        def refused(label, mutate, restore):
            mutate()
            try:
                codegen.verify_generator(root)
            except RuntimeError:
                pass
            else:
                need(False, label + ' refused')
            finally:
                restore()

        refused('another source tree', lambda: cache.write_text(f'CMAKE_HOME_DIRECTORY:INTERNAL={root.as_posix()}\n'),
                lambda: cache.write_text(f'CMAKE_HOME_DIRECTORY:INTERNAL={base.as_posix()}\n'))
        refused('a missing build record', cache.unlink,
                lambda: cache.write_text(f'CMAKE_HOME_DIRECTORY:INTERNAL={base.as_posix()}\n'))
        refused('a missing executable', executable.unlink, lambda: executable.write_bytes(b'any host build'))
        refused('a modified checkout', lambda: (base / 'CMakeLists.txt').write_text('changed\n'),
                lambda: (base / 'CMakeLists.txt').write_text('project(N64Recomp)\n'))
        refused('another lock revision',
                lambda: (root / 'dependencies.lock.json').write_text(json.dumps(
                    {'n64recomp_codegen': dict(lock['n64recomp_codegen'], commit='0' * 40)})),
                lambda: (root / 'dependencies.lock.json').write_text(json.dumps(lock)))
        need(codegen.verify_generator(root)['base_revision'] == head, 'restored checkout accepted again')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    repo = parser.parse_args().repo.resolve()
    sys.dont_write_bytecode = True  # no __pycache__ in the checkout
    notes = []
    check_recipe(repo, notes)
    check_derivation(repo)
    check_generator(repo, notes)
    print('player_guest_silo_derivation: ok (synthetic text, recorded steps and a synthetic checkout; '
          'no preparation executed)' + ''.join('; ' + note for note in notes))


if __name__ == '__main__':
    main()
