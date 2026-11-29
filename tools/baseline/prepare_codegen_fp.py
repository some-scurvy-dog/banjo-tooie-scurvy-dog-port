#!/usr/bin/env python3
"""Source-owned Linux build of the corrected N64Recomp (condition bits, reference call names) for the selected BK camera codegen.

This finite owner materializes a seven-file corrected source view from the clean pinned checkout named by the
existing dependencies.lock.json n64recomp_codegen entry and the accepted canonical patch
patches/codegen/fp-condition-bit.patch. It builds the tools/baseline/codegen-fp CMake driver into its own build root
and returns the small record of the executable that build produced. The dependency checkout, its lock entry and
the original deps/N64Recomp-codegen/build/N64Recomp stay untouched. There is no Windows executable, no executable
override, no copy into deps and no fallback to the original generator.

Two separate modes:

* build(root, cmake=None) runs only on Linux. It verifies the pinned revision, the tracked-clean checkout and its
  locked submodules, the canonical patch and the focused test. It patches a temporary seven-file view with GNU
  patch (--batch --fuzz=0 -p1) and publishes the verified postimages, writing only files that changed. It then
  configures the driver with Unix Makefiles/RelWithDebInfo and builds only N64RecompCLI. CMake owns configure/build
  freshness: there is no success cache, and an existing executable is never freshness proof. Any mismatch or
  failure raises.
* validate_record(), require_same(), provenance() and dependencies() are read-only and also run under native
  Windows Python (Baseline.cmake). They read and hash files only. They never run CMake, Git, patch or the Linux
  tool, materialize sources or write.

Scope: the accepted MIPS c.cond.fmt condition bits plus canonical names for regular original function reference C
calls; it still does not implement FCSR flags, traps or full FP emulation. The record is provenance/freshness, not
an acceptance token.

Importing this module reads, writes and runs nothing.
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

LOCK = 'dependencies.lock.json'
LOCK_NAME = 'n64recomp_codegen'
DEPS = 'deps'
PATCH = 'patches/codegen/fp-condition-bit.patch'
PATCH_SHA256 = '94aae7fef79c0f49f2c688d8e43c128202121f2045b51f21a2b68f0432d32278'
TEST = 'tests/codegen_fp_condition_test.cpp'
TEST_SHA256 = '1bc29d78edd986a640115869b4179940841c1753aad48f5acd5969a796cbb91a'
OWNER = 'tools/baseline/prepare_codegen_fp.py'
DRIVER = 'tools/baseline/codegen-fp/CMakeLists.txt'
OWNED = 'build/windows-dev/baseline/codegen-fp'
SOURCE_VIEW = OWNED + '/source'
BUILD = OWNED + '/build'
EXECUTABLE = BUILD + '/upstream/N64Recomp'
SCOPE = ('accepted MIPS c.cond.fmt condition bits plus canonical names for regular original function reference C calls; '
         'not FCSR flags, traps or full FP emulation')
# The seven-file view: (path, pinned original SHA-256, approved postimage SHA-256). The canonical patch changes the
# first four files. The three headers are unchanged but travel with them because generator.h includes the local
# operations.h. The original public recomp.h and SLJIT stay in the pinned base.
SOURCES = (
    ('include/recompiler/operations.h',
     'a75968d9493f97f8c72681bf225edb9b97a5bb2ea807e580ee829bc996ddfe90',
     '3f3e39e564d0a07d8d00dcdbdbe376243814fc3b5b8c50dc2aa26e9422569046'),
    ('src/operations.cpp',
     '523c7e8c6666ae3bc67cfd2f2ddc095fc21be244dc14ba13be18fa05d4f8967b',
     'f50c5e1a03bacace7cd672ccadaf7aea766de281606bc6734c8b3e299bec78a9'),
    ('src/cgenerator.cpp',
     'e64cfa0fb6f660c311a8e8f4bd2a5b67554abfd72cd83fa10f9e7ee62e484176',
     '24fc33f7a825662395c96d418952daa1c25da71145fab6cf644e7535ecca3bbb'),
    ('LiveRecomp/live_generator.cpp',
     '3baca6b7a1fef908891a7af556837b611df231a5998e3ac0a32f6db4de306be0',
     'a1f4dd59bd6bfef9baf7e9dd9f5b1ffe02a68b2e2d9e94af7d4c1ef3bd26c181'),
    ('include/recompiler/context.h',
     '0177a7af0833cf5eb7fc156fc5562468d0e66a9964d0b5d38482e6aa79a14404',
     '0177a7af0833cf5eb7fc156fc5562468d0e66a9964d0b5d38482e6aa79a14404'),
    ('include/recompiler/generator.h',
     '43b0f60b0d4b5b1f0179e2ba53045cedc58dbc188c6aebb29ddc9c939f7303c7',
     '43b0f60b0d4b5b1f0179e2ba53045cedc58dbc188c6aebb29ddc9c939f7303c7'),
    ('include/recompiler/live_recompiler.h',
     'd234d31e63a54d94b9eeabaeda32c0a377ef06b37e3232615a1a1ed0cb161847',
     'd234d31e63a54d94b9eeabaeda32c0a377ef06b37e3232615a1a1ed0cb161847'),
)
CMAKE_HINT = ('pass the Linux CMake host prerequisite as --codegen-cmake PATH, for example --codegen-cmake '
              'ROOT/build/windows-dev/codegen-fp-conditions/portable-tools/cmake-3.28.3-linux-x86_64/bin/cmake; '
              'it is never fetched or installed here')


def sha_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha_file(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as stream:
        block = stream.read(1 << 20)
        while block:
            digest.update(block)
            block = stream.read(1 << 20)
    return digest.hexdigest()


def require(condition, message):
    if not condition:
        raise RuntimeError(f'prepare_codegen_fp: {message}')


def is_inside(path, parent):
    return path == parent or parent in path.parents


def read_verified(path, expected, label):
    """Bytes of one input whose exact SHA-256 is accepted."""
    require(path.is_file(), f'missing {label}: {path}')
    data = path.read_bytes()
    actual = sha_bytes(data)
    require(actual == expected, f'{label} identity mismatch at {path}: expected {expected}, found {actual}')
    return data


def lock_entry(root):
    """The existing n64recomp_codegen lock entry; it alone owns the base directory and revision."""
    lock = json.loads((root / LOCK).read_text(encoding='utf-8'))
    require(isinstance(lock, dict), f'{LOCK} is not a JSON object')
    found = []
    if LOCK_NAME in lock:
        found.append(lock[LOCK_NAME])
    for value in lock.values():
        if isinstance(value, dict) and LOCK_NAME in value:
            found.append(value[LOCK_NAME])
    require(len(found) == 1, f'{LOCK} must hold exactly one {LOCK_NAME} entry; found {len(found)}')
    entry = found[0]
    require(isinstance(entry, dict) and entry.get('kind') == 'git', f'{LOCK_NAME} must be a git lock entry')
    directory = entry.get('directory')
    plain = isinstance(directory, str) and directory not in ('', '.', '..') and Path(directory).name == directory
    require(plain, f'{LOCK_NAME} directory must be one plain name: {directory!r}')
    commit = entry.get('commit')
    revision = isinstance(commit, str) and len(commit) == 40 and all(c in '0123456789abcdef' for c in commit)
    require(revision, f'{LOCK_NAME} commit must be a full lowercase hex revision: {commit!r}')
    return entry


def base_directory(entry):
    return DEPS + '/' + entry['directory']


def run_git(base, arguments):
    command = ['git', '-C', str(base)] + list(arguments)
    completed = subprocess.run(command, capture_output=True, text=True)
    shown = ' '.join(arguments)
    require(completed.returncode == 0, f'git {shown} failed in {base}: {completed.stderr.strip()}')
    return completed.stdout


def verify_submodules(base, entry):
    expected = dict(entry.get('submodules', {}))
    if not expected:
        return
    actual = {}
    output = run_git(base, ['submodule', 'status', '--recursive'])
    for line in output.splitlines():
        if not line:
            continue
        fields = line[1:].strip().split()
        require(line[0] == ' ' and len(fields) >= 2, f'{LOCK_NAME}: uninitialized or divergent submodule: {line}')
        actual[fields[1]] = fields[0]
    require(actual == expected, f'{LOCK_NAME}: submodule lock mismatch: expected {expected}, found {actual}')


def verify_base(root, entry):
    """Linux build mode: the pinned checkout is at the lock revision, tracked-clean, with its locked submodules."""
    base = (root / base_directory(entry)).resolve()
    require(shutil.which('git') is not None, 'git is required to verify the pinned codegen checkout')
    require((base / '.git').exists(), f'no Git checkout at {base}; run tools/bootstrap_dependencies.py')
    expected = entry['commit']
    head = run_git(base, ['rev-parse', 'HEAD']).strip()
    require(head == expected, f'{LOCK_NAME}: expected {expected}, found {head}')
    dirty = run_git(base, ['status', '--porcelain=v1', '--untracked-files=no']).strip()
    require(not dirty, f'{LOCK_NAME}: dependency checkout is modified: {dirty}')
    verify_submodules(base, entry)
    return base


def verify_generator(root):
    """The original generator the baseline raw, boot, Silo and render stages run.

    It must be the executable of the pinned checkout's own build tree: the checkout is at the lock revision, tracked-clean
    with its locked submodules (verify_base), and build/CMakeCache.txt names that checkout as its source. Host compilers
    differ, so its bytes are recorded provenance, never a pin; each stage's product pins bind what it generates. This is
    clean source and build-cache identity plus product pins, not a cryptographic proof of the binary's origin. Linux
    build mode only (git). Returns the executable path, digest and source revision."""
    root = Path(root).resolve()
    entry = lock_entry(root)
    base = verify_base(root, entry)
    executable = base / 'build' / 'N64Recomp'
    require(executable.is_file() and not executable.is_symlink() and os.access(executable, os.X_OK),
            f'missing original generator {executable}; build the pinned checkout (tools/generate_local.py)')
    cache = base / 'build' / 'CMakeCache.txt'
    require(cache.is_file(), f'{executable} has no CMake build tree record {cache}')
    homes = [line.split('=', 1)[1] for line in cache.read_text(encoding='utf-8', errors='replace').splitlines()
             if line.startswith('CMAKE_HOME_DIRECTORY:')]
    require(len(homes) == 1 and Path(homes[0]).resolve() == base,
            f'{executable} was not configured from the pinned checkout {base}: {homes}')
    return dict(executable=str(executable), sha256=sha_file(executable), base_revision=entry['commit'])


def check_owned_paths(root, base):
    """Before any write: the owned root lies inside build/ and is disjoint from the pinned source."""
    build_root = (root / 'build').resolve()
    owned = (root / OWNED).resolve()
    require(is_inside(owned, build_root) and owned != build_root, f'owned root escapes build/: {owned}')
    require(not is_inside(owned, base), f'owned root lies inside the pinned source: {owned}')
    require(not is_inside(base, owned), f'pinned source lies inside the owned root: {base}')
    for relative in (SOURCE_VIEW, BUILD, EXECUTABLE):
        path = (root / relative).resolve()
        require(is_inside(path, owned) and path != owned, f'{relative} resolves outside {OWNED}: {path}')
    return owned


def select_cmake(cmake):
    """The host CMake: --codegen-cmake PATH, else the normal cmake command. Never fetched or installed."""
    if cmake is None:
        found = shutil.which('cmake')
        require(found is not None, 'no Linux cmake on PATH; ' + CMAKE_HINT)
        cmake = found
    path = Path(cmake)
    require(path.is_file() and os.access(path, os.X_OK), f'{path} is not an executable file; {CMAKE_HINT}')
    return path


def apply_patch(view, patch_input):
    """Ordinary GNU patch, exact context only, applied outside the dependency."""
    command = ['patch', '--batch', '--fuzz=0', '-p1', '-d', str(view), '-i', str(patch_input)]
    completed = subprocess.run(command, capture_output=True, text=True)
    output = completed.stdout + completed.stderr
    require(completed.returncode == 0, f'GNU patch failed with exit {completed.returncode}: {output}')


def verified_postimages(view):
    """The patched view holds exactly the seven files, each with its approved postimage bytes."""
    expected = {relative for relative, _, _ in SOURCES}
    present = {path.relative_to(view).as_posix() for path in view.rglob('*') if path.is_file()}
    extra = sorted(present - expected)
    missing = sorted(expected - present)
    require(not extra and not missing, f'patched view files differ: extra={extra}, missing={missing}')
    postimages = {}
    for relative, _, after in SOURCES:
        postimages[relative] = read_verified(view / relative, after, f'approved postimage {relative}')
    return postimages


def write_if_changed(destination, data, work):
    if destination.is_file() and destination.read_bytes() == data:
        return
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = work / 'publish.tmp'
    temporary.write_bytes(data)
    os.replace(temporary, destination)


def publish(root, postimages, work):
    """Write only changed files; unchanged published files keep their bytes and timestamps."""
    source_view = (root / SOURCE_VIEW).resolve()
    if source_view.exists():
        present = {path.relative_to(source_view).as_posix() for path in source_view.rglob('*') if path.is_file()}
        extra = sorted(present - set(postimages))
        require(not extra, f'unexpected files in {SOURCE_VIEW} could shadow pinned sources: {extra}')
    for relative, data in postimages.items():
        destination = (source_view / relative).resolve()
        require(is_inside(destination, source_view) and destination != source_view, f'{relative} escapes {SOURCE_VIEW}')
        write_if_changed(destination, data, work)


def materialize(root, base, owned):
    """Patch a temporary seven-file view of the pinned originals and publish the verified postimages."""
    patch_bytes = read_verified(root / PATCH, PATCH_SHA256, 'canonical patch')
    require(shutil.which('patch') is not None, 'GNU patch is required on PATH to apply the canonical patch')
    owned.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix='patch-work-', dir=owned))
    try:
        view = work / 'view'
        for relative, before, _ in SOURCES:
            original = read_verified(base / relative, before, f'pinned original {relative}')
            target = view / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(original)
        patch_input = work / 'fp-condition-bit.patch'
        patch_input.write_bytes(patch_bytes)
        apply_patch(view, patch_input)
        postimages = verified_postimages(view)
        publish(root, postimages, work)
    finally:
        shutil.rmtree(work)


def run_logged(command, log_path, label):
    arguments = [str(part) for part in command]
    with open(log_path, 'w') as log:
        completed = subprocess.run(arguments, stdout=log, stderr=subprocess.STDOUT)
    require(completed.returncode == 0, f'{label} failed with exit {completed.returncode}; see {log_path}')


def build_tool(root, base, owned, cmake):
    """Configure the driver and build only N64RecompCLI; CMake decides what is out of date."""
    build_dir = (root / BUILD).resolve()
    configure = [cmake, '-S', (root / DRIVER).resolve().parent, '-B', build_dir,
                 '-G', 'Unix Makefiles', '-DCMAKE_BUILD_TYPE=RelWithDebInfo',
                 '-DCODEGEN_ROOT=' + str(base),
                 '-DCODEGEN_FP_OVERLAY=' + str((root / SOURCE_VIEW).resolve()),
                 '-DCODEGEN_FP_CONDITION_TEST=' + str((root / TEST).resolve())]
    run_logged(configure, owned / 'configure.log', 'CMake configure of ' + DRIVER)
    jobs = os.cpu_count() or 1
    compile_cli = [cmake, '--build', build_dir, '--target', 'N64RecompCLI', '--parallel', str(jobs)]
    run_logged(compile_cli, owned / 'build.log', 'CMake build of N64RecompCLI')
    require((root / EXECUTABLE).is_file(), f'the build did not produce {EXECUTABLE}')


def checked_executable(root):
    """The canonical corrected executable, resolved inside the owned build directory."""
    build_root = (root / 'build').resolve()
    build_dir = (root / BUILD).resolve()
    executable = (root / EXECUTABLE).resolve()
    require(is_inside(build_dir, build_root), f'{BUILD} resolves outside build/: {build_dir}')
    require(is_inside(executable, build_dir), f'{EXECUTABLE} resolves outside {BUILD}: {executable}')
    require(executable.is_file(), f'missing corrected codegen {EXECUTABLE}; build it with prepare_codegen_fp.py build')
    return executable


def make_record(root, entry):
    """The consumed tool's identity. validate_record() recomputes it with this same function."""
    require(os.path.samefile(__file__, root / OWNER), f'the running owner is not {OWNER} under {root}')
    patch_bytes = read_verified(root / PATCH, PATCH_SHA256, 'canonical patch')
    return {
        'scope': SCOPE,
        'executable': EXECUTABLE,
        'executable_sha256': sha_file(checked_executable(root)),
        'base_lock_entry': LOCK_NAME,
        'base_directory': base_directory(entry),
        'base_revision': entry['commit'],
        'patch': PATCH,
        'patch_sha256': sha_bytes(patch_bytes),
        'owner': OWNER,
        'owner_sha256': sha_file(root / OWNER),
        'driver': DRIVER,
        'driver_sha256': sha_file(root / DRIVER),
    }


def build(root, cmake=None):
    """Linux only: verify, materialize, build N64RecompCLI and return the record of the executable built."""
    require(sys.platform.startswith('linux'), 'the corrected codegen is built only on Linux (WSL); native Windows uses the read-only validate mode')
    root = Path(root).resolve()
    entry = lock_entry(root)
    base = verify_base(root, entry)
    owned = check_owned_paths(root, base)
    selected_cmake = select_cmake(cmake)
    read_verified(root / TEST, TEST_SHA256, 'focused condition test')
    require((root / DRIVER).is_file(), f'missing build driver {DRIVER}')
    materialize(root, base, owned)
    build_tool(root, base, owned, selected_cmake)
    record = make_record(root, entry)
    validate_record(root, record)
    return record


def validate_record(root, record):
    """Read-only: the record names the current canonical tool bytes and maintained inputs. Returns the executable."""
    root = Path(root).resolve()
    require(isinstance(record, dict), 'the corrected codegen record must be a JSON object')
    expected = make_record(root, lock_entry(root))
    keys = sorted(set(record) | set(expected))
    differing = [key for key in keys if record.get(key) != expected.get(key)]
    require(not differing, f'recorded corrected codegen differs from the current tool or maintained inputs in {differing}; rebuild with prepare_codegen_fp.py and regenerate camera raw and image')
    return checked_executable(root)


def require_same(root, raw_record, image_record):
    """Read-only: RAW_BINDING and the image name the same current corrected tool. Returns a copy of the record."""
    validate_record(root, raw_record)
    validate_record(root, image_record)
    require(raw_record == image_record, 'RAW_BINDING and the image record different corrected codegen tools')
    return dict(image_record)


def provenance(root, record):
    """Existing image-provenance rows: the maintained patch, owner and driver and the consumed executable."""
    validate_record(root, record)
    rows = {}
    for name in ('patch', 'owner', 'driver', 'executable'):
        rows[str(Path(root) / record[name])] = record[name + '_sha256']
    return rows


def dependencies():
    """Root-relative files whose change must rerun the native configure validation."""
    return [OWNER, DRIVER, PATCH, LOCK, EXECUTABLE]


def validate_cli(root, raw_path, image_path):
    """Read-only Baseline.cmake mode: check both records and print the configure dependencies as one CMake list."""
    raw_record = json.loads(raw_path.read_text(encoding='utf-8'))
    image_record = json.loads(image_path.read_text(encoding='utf-8'))
    require_same(root, raw_record, image_record)
    print(';'.join(dependencies()))


def main(argv=None):
    parser = argparse.ArgumentParser(description='Source-owned corrected N64Recomp: Linux build and read-only record validation')
    modes = parser.add_subparsers(dest='mode', required=True)
    build_mode = modes.add_parser('build', help='Linux only: verify, materialize and build N64RecompCLI; print its record')
    build_mode.add_argument('--root', type=Path, default=Path.cwd())
    build_mode.add_argument('--codegen-cmake', type=Path, default=None, help='Linux CMake executable (host prerequisite)')
    validate_mode = modes.add_parser('validate', help='Read-only: check raw/image records against the current tool and inputs')
    validate_mode.add_argument('--root', type=Path, required=True)
    validate_mode.add_argument('--raw-record', type=Path, required=True)
    validate_mode.add_argument('--image-record', type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        if args.mode == 'build':
            record = build(args.root, cmake=args.codegen_cmake)
            print(json.dumps(record, indent=2))
        else:
            validate_cli(args.root, args.raw_record, args.image_record)
    except (RuntimeError, OSError, ValueError) as error:
        raise SystemExit(str(error))


if __name__ == '__main__':
    main()
