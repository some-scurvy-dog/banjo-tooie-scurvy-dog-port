#!/usr/bin/env python3
"""Build and qualify the Windows player's raw archive from this checkout.

--graph is the build-owned mode: one ordinary Ninja edge on the actual archive
runs it, and it never starts cmake, ninja or a compiler. Its first run over a
manual record keeps that record once as history. The manual mode refuses on a
graph-owned configure. Manual: run after configure, before the first player
build; --recompile explicitly rebuilds only the selected raw objects/archive and
preserves prior proof files.
This records local construction evidence, not independent review of a fork.
The existing archive/native/prelaunch validators remain authoritative.
"""
import argparse
import ctypes
import json
import os
from pathlib import Path
import re
import shutil
import shlex
import stat
import subprocess
import sys
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/baseline'))
import verify_baseline_binding as binding

TARGET = 'BaselineRecompiledFuncs'


def need(value, reason):
    if not value:
        raise ValueError(reason)


def owned_path(build, path):
    """Validate a single build-owned path before reading/writing/removing it."""
    path = Path(path)
    need(path.is_absolute() and '..' not in path.parts, 'Build path is not an absolute owned path')
    need(path != build and path.is_relative_to(build), 'Path is outside the selected build directory')
    current = build
    for part in path.relative_to(build).parts:
        current = current / part
        if os.path.lexists(current):
            details = current.lstat()
            need(not current.is_symlink() and not (
                getattr(details, 'st_file_attributes', 0)
                & getattr(stat, 'FILE_ATTRIBUTE_REPARSE_POINT', 0x400)), 'Aliased build path is refused')
    need(path.resolve().is_relative_to(build), 'Resolved path escapes the build directory')
    return path


def cache_values(build):
    values = {}
    for line in (build / 'CMakeCache.txt').read_text(encoding='utf-8-sig').splitlines():
        match = re.fullmatch(r'([^#/:][^:]*):[A-Z]+=(.*)', line)
        if match:
            values[match[1]] = match[2]
    return values


def save_json(path, value):
    path.write_text(json.dumps(value, indent=2, sort_keys=True) + '\n', encoding='utf-8')


def preserve(path):
    if not path.exists():
        return
    need(path.is_file(), 'Proof path is not a regular file')
    previous = path.with_name(path.name + '.previous-' + binding.sha(path))
    owned_path(path.parent, previous)
    if previous.exists():
        need(previous.is_file() and binding.sha(previous) == binding.sha(path), 'Previous proof collision')
    else:
        shutil.copyfile(path, previous)


def dependencies(build, ninja, selected):
    result = subprocess.run([str(ninja), '-C', str(build), '-t', 'deps'], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
    need(result.returncode == 0, 'Ninja compiler-dependency extraction failed')
    expected = {row['output'].replace('\\', '/'): row for row in selected}
    records = {}
    current = None
    for line in result.stdout.splitlines():
        if line and not line[0].isspace():
            current = None
            if ': #deps' not in line:
                continue
            name, detail = line.rsplit(': #deps', 1)
            name = name.replace('\\', '/')
            if name not in expected:
                continue
            need('(VALID)' in detail, 'A selected compiler dependency record is stale')
            need(name not in records, 'Duplicate selected compiler dependency record')
            records[name] = set()
            current = name
        elif current is not None and line.strip():
            path = Path(line.strip())
            path = (path if path.is_absolute() else build / path).resolve()
            need(path.is_file(), 'A recorded compiler dependency is missing')
            records[current].add(path)
    need(set(records) == set(expected), 'Compiler dependencies do not cover the exact selected object roster')
    for name, paths in records.items():
        # MSVC-style Ninja records list includes; the compile command owns the primary source.
        source = Path(expected[name]['file']).resolve()
        need(source.is_file(), 'Configured raw source is missing')
        paths.add(source)
    return set().union(*records.values())


def compile_arguments(row):
    if 'arguments' in row:
        return row['arguments']
    if os.name != 'nt':
        return shlex.split(row['command'])
    count = ctypes.c_int()
    parse = ctypes.windll.shell32.CommandLineToArgvW
    parse.argtypes = (ctypes.c_wchar_p, ctypes.POINTER(ctypes.c_int))
    parse.restype = ctypes.POINTER(ctypes.c_wchar_p)
    values = parse(row['command'], ctypes.byref(count))
    need(bool(values), 'Cannot parse the configured Windows compiler command')
    try:
        return [values[index] for index in range(count.value)]
    finally:
        free = ctypes.windll.kernel32.LocalFree
        free.argtypes = (ctypes.c_void_p,)
        free.restype = ctypes.c_void_p
        free(ctypes.cast(values, ctypes.c_void_p))


def prebuild_files(root, build, raw, selected, cache, ninja, objects):
    """Freeze potential include inputs, then require the actual closure to be a subset."""
    files = {Path(row['file']).resolve() for row in selected}
    binding_path = raw.parent / 'RAW_BINDING.json'
    outputs = json.loads(binding_path.read_text())['outputs']
    for name, digest in outputs.items():
        path = owned_path(build, raw / name)
        need(path.parent == raw and binding.sha(path) == digest, 'Generated raw output differs from RAW_BINDING')
        files.add(path)
    include_roots = {raw, raw.parent}
    for row in selected:
        arguments = [arg.removeprefix('/clang:') for arg in compile_arguments(row)]
        index = 0
        while index < len(arguments):
            argument = arguments[index]
            for option in ('/external:I', '-isystem', '-imsvc', '-include', '-I', '/I', '/FI'):
                if argument == option:
                    need(index + 1 < len(arguments), 'Compiler include option lacks its path')
                    index += 1
                    name = arguments[index]
                elif argument.startswith(option) and len(argument) > len(option):
                    name = argument[len(option):]
                else:
                    continue
                path = Path(name)
                path = (path if path.is_absolute() else Path(row['directory']) / path).resolve()
                if option in ('/FI', '-include'):
                    need(path.is_file(), 'Configured forced include is missing')
                    files.add(path)
                else:
                    include_roots.add(path)
                break
            index += 1
    for variable in ('INCLUDE', 'CPATH', 'C_INCLUDE_PATH'):
        for name in os.environ.get(variable, '').split(os.pathsep):
            if name.strip():
                include_roots.add(Path(name.strip().strip('"')).resolve())
    compiler = Path(cache.get('CMAKE_C_COMPILER', ''))
    if compiler.is_file():
        include_roots.update((compiler.parent.parent / 'lib/clang').glob('*/include'))
    forced = root / 'src/game/adapters.h'
    if forced.is_file():
        files.add(forced)
    header_suffixes = {'', '.h', '.hpp', '.hh', '.hxx', '.inc', '.inl', '.ipp', '.tcc', '.def'}
    for directory in include_roots:
        if directory.is_dir():
            files.update(path.resolve() for path in directory.rglob('*')
                         if path.is_file() and path.suffix.lower() in header_suffixes)
    if all(path.is_file() for path in objects):
        files.update(dependencies(build, ninja, selected))
    return files


def prior_manual_record(snapshot):
    """The existing record when --graph did not write it (manual-shaped or unreadable), else None."""
    if not snapshot.is_file():
        return None
    try:
        existing = json.loads(snapshot.read_text())
        graph_written = existing['authority']['compile_evidence_sha256'] == binding.commands_sha(existing['commands'])
    except (ValueError, KeyError, TypeError):
        return {}
    return None if graph_written else existing


def graph_qualify(root, raw, selected, args, outputs, snapshot, temporary, evidence, summary):
    """Ninja-edge mode: qualify the archive Ninja just built. No cmake/ninja/compiler, one atomic record."""
    need(all(path.is_file() for path in outputs), 'Graph qualification requires the built raw objects and archive')
    forced = root / 'src/game/adapters.h'
    need(forced.is_file(), 'Configured forced include is missing')
    files = {Path(row['file']).resolve() for row in selected} | {raw.parent / 'RAW_BINDING.json', forced}
    prior = prior_manual_record(snapshot)
    if prior is not None:
        # One-time takeover: keep the manual record and its own byproducts as history before anything is written.
        authority = prior.get('authority', {})
        preserve(snapshot)
        if evidence.is_file() and binding.sha(evidence) == authority.get('source_evidence_sha256'):
            preserve(evidence)
        if summary.is_file() and binding.sha(snapshot) in summary.read_text(encoding='utf-8'):
            preserve(summary)
    if temporary.exists():
        temporary.unlink()  # A prior refused run's temporary only; never the record.
    try:
        save_json(evidence, dict(commands=selected, files=[dict(path=str(path), sha256=binding.sha(path))
                                                            for path in sorted(files)]))
        archive_sha = binding.sha(args.archive)
        args.snapshot, args.evidence, args.compile_log, args.accepted_archive_sha = temporary, evidence, None, archive_sha
        args.graph = True
        binding.qualify(args)  # RAW_BINDING, exact membership, relocation and object/member checks; no compile-log roster.
        qualified = json.loads(temporary.read_text())
        binding.check_archive(args, qualified)
        need(binding.sha(args.archive) == archive_sha, 'Archive changed while qualification was being written')
        need(all(binding.sha(row['path']) == row['sha256'] for row in qualified['files']), 'Qualified input changed')
        need(binding.commands(args) == selected, 'Raw compile commands changed during qualification; configure and rebuild')
        if snapshot.is_file() and snapshot.read_bytes() == temporary.read_bytes():
            temporary.unlink()  # Same bytes: keep the record's mtime so a restat edge does not relink TooieBaseline.
        else:
            os.replace(temporary, snapshot)
    finally:
        if temporary.exists():
            temporary.unlink()
    result = dict(status='PASS', mode='graph', objects=len(selected), archive_sha256=archive_sha,
                  snapshot_sha256=binding.sha(snapshot),
                  scope='Ninja-built archive qualification; not independent source review or gameplay acceptance')
    save_json(summary, result)
    return result


def build_raw(source_root, build, recompile=False, graph=False):
    root = Path(source_root).resolve()
    build = Path(build)
    build = build if build.is_absolute() else root / build
    owned_path(root, build)  # Inspect lexical root-to-build components before resolving any junction.
    build = build.resolve()
    need(build != root and build.is_relative_to(root), 'Build directory must be inside this source checkout')
    cache = cache_values(build)
    need(Path(cache.get('CMAKE_HOME_DIRECTORY', '')).resolve() == root, 'CMake cache belongs to another source root')
    need(cache.get('CMAKE_GENERATOR') == 'Ninja', 'Initial raw qualification supports the Ninja Windows player')
    owner = cache.get('TOOIE_BASELINE_RAW_QUALIFICATION_OWNER', '')
    need(not (graph and recompile), '--graph never recompiles; Ninja owns the raw objects and archive')
    if graph:
        need(owner == 'graph', 'Graph qualification requires a configure that declares the graph-owned raw qualification edge')
    else:
        need(owner != 'graph', 'This build owns raw qualification in its Ninja graph; run a normal build instead of the manual driver')
    cmake, ninja = (Path(cache[name]) for name in ('CMAKE_COMMAND', 'CMAKE_MAKE_PROGRAM'))
    need(cmake.is_file() and ninja.is_file(), 'Configured CMake/Ninja tools are missing')
    tools = Path(cache['TOOIE_DEPS_ROOT']) / 'LLVM-19.1.3-Windows-X64/bin'
    need((tools / 'llvm-objdump.exe').is_file(), 'Pinned Windows LLVM tools are missing')
    count = json.loads((root / 'release/player-windows-files.json').read_text())['rawFunctionCount']
    need(type(count) is int and count > 0, 'Invalid selected raw function count')
    rows = json.loads((build / 'compile_commands.json').read_text())
    selected = [row for row in rows if row.get('output', '').replace('\\', '/').startswith(
        'CMakeFiles/' + TARGET + '.dir/')]
    need(len(selected) == count, 'Configured raw target count differs from the maintained roster')
    parents = {Path(row['file']).resolve().parent for row in selected}
    need(len(parents) == 1, 'Raw target must have one generated source directory')
    raw = owned_path(build, parents.pop())
    args = SimpleNamespace(format='pe', build=build, raw=raw, archive=build / (TARGET + '.lib'),
                           tools=tools, expected_count=count, replace=False)
    selected = binding.commands(args)
    need(all(re.fullmatch(r'funcs_[0-9]+\.c', Path(row['file']).name) for row in selected), 'Unexpected raw source name')
    objects = [owned_path(build, build / row['output']) for row in selected]
    need(len(set(objects)) == count, 'Duplicate selected object output')
    owned_path(build, args.archive)
    proof = owned_path(build, build / 'baseline/raw-qualification')
    snapshot = owned_path(build, proof / 'qualified.json')
    temporary = owned_path(build, proof / 'qualified.next.json')
    evidence = owned_path(build, proof / 'initial-inputs.json')
    log = owned_path(build, proof / 'initial-build.log')
    summary = owned_path(build, proof / 'initial-build.json')
    proof.mkdir(parents=True, exist_ok=True)
    outputs = [*objects, args.archive]
    for path in outputs:
        need(not path.exists() or path.is_file(), 'A selected output is not a regular file')
    if graph:
        return graph_qualify(root, raw, selected, args, outputs, snapshot, temporary, evidence, summary)
    if not recompile:
        need(not any(path.exists() for path in [*outputs, snapshot, temporary, evidence, log, summary]),
             'Raw outputs/proof already exist; use normal player builds or explicitly --recompile')
    before_files = prebuild_files(root, build, raw, selected, cache, ninja, objects)
    before = {path: binding.sha(path) for path in before_files}
    if recompile:
        for path in (snapshot, temporary, evidence, log, summary):
            preserve(path)
        for path in [*outputs, temporary]:
            if path.exists():
                path.unlink()  # Only the exact checked raw-object/archive and temporary-proof roster.
    result = subprocess.run([str(cmake), '--build', str(build), '--target', TARGET], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
    log.write_text(result.stdout, encoding='utf-8')
    need(result.returncode == 0, 'Raw archive build failed; the UTF-8 log is in ' + str(log))
    need(binding.commands(args) == selected, 'Raw compile commands changed during the build; configure and retry explicitly')
    used = dependencies(build, ninja, selected)
    need(used.issubset(before), 'A compiler dependency was not snapshotted before the build')
    need(all(binding.sha(path) == before[path] for path in used | {Path(row['file']).resolve() for row in selected}),
         'Compiler input changed during the raw build')
    files = used | {raw.parent / 'RAW_BINDING.json'}
    record = dict(commands=selected, files=[dict(path=str(path), sha256=binding.sha(path)) for path in sorted(files)])
    save_json(evidence, record)
    archive_sha = binding.sha(args.archive)
    args.snapshot, args.evidence, args.compile_log, args.accepted_archive_sha = temporary, evidence, log, archive_sha
    binding.qualify(args)  # Reuses complete compile-log, RAW_BINDING, member and relocation checks.
    qualified = json.loads(temporary.read_text())
    if snapshot.exists():
        qualified['authority']['previous_snapshot_sha256'] = binding.sha(snapshot)
        save_json(temporary, qualified)
    binding.check_archive(args, qualified)
    need(binding.sha(args.archive) == archive_sha, 'Archive changed while qualification was being written')
    need(all(binding.sha(row['path']) == row['sha256'] for row in qualified['files']), 'Qualified input changed')
    os.replace(temporary, snapshot)
    result = dict(status='PASS', objects=count, archive_sha256=archive_sha, snapshot_sha256=binding.sha(snapshot),
                  scope='Local build construction evidence; not independent source review or gameplay acceptance')
    save_json(summary, result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=ROOT / 'build/windows-dev')
    parser.add_argument('--recompile', action='store_true', help='Explicitly rebuild the exact raw object/archive roster; preserve prior proof')
    parser.add_argument('--graph', action='store_true', help='Ninja-edge mode: qualify the archive Ninja just built; never starts cmake/ninja')
    args = parser.parse_args()
    try:
        print(json.dumps(build_raw(ROOT, args.build, args.recompile, args.graph), sort_keys=True))
    except (OSError, ValueError, KeyError) as error:
        print('build_player_raw: refused: ' + str(error), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
