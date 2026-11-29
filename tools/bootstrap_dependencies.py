#!/usr/bin/env python3
"""Materialize the exact dependency graph recorded in dependencies.lock.json.

A git dependency with a `patches` series is an ordinary local source fork: its pinned commit plus one local commit that
applies the project's maintained patches (made at acquisition with `git apply --index`; ordinary conflicts fail). The
lock names that commit as `patches.commit`; its fixed metadata gives it the same id everywhere. A checkout with local
changes is never moved. The build compiles the checkouts directly."""

from __future__ import annotations

import argparse
import configparser
import hashlib
import io
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile


ROOT = pathlib.Path(__file__).resolve().parents[1]
LOCK = ROOT / "dependencies.lock.json"


def run(command: list[str], cwd: pathlib.Path | None = None) -> str:
    completed = subprocess.run(command, cwd=cwd, text=True, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT)
    if completed.returncode:
        raise RuntimeError(f"Command failed ({completed.returncode}): {' '.join(command)}\n{completed.stdout}")
    return completed.stdout.rstrip()


def sha256(path: pathlib.Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def git_head(path: pathlib.Path) -> str:
    return run(["git", "rev-parse", "HEAD"], path)


def git_command(*arguments: str) -> list[str]:
    return ["git", "-c", "core.autocrlf=false", "-c", "core.longpaths=true", *arguments]


# Maintained patches make a pinned commit an ordinary local source fork. At acquisition, setup applies a dependency's
# series to its clean pinned checkout with `git apply --index` (ordinary conflicts fail) and records the result as one
# local commit on top of the pin. A patched submodule is committed first, so the dependency's commit records that
# submodule's gitlink. The commit's author, committer, date and message are fixed, so git gives it the same id on every
# machine. dependencies.lock.json names that id as `patches.commit`, as a BK submodule names its fork commit. The commit
# is not published anywhere: setup recreates it from the public pin and the patches in this repository. Developer edits
# are then ordinary `git status` changes, and setup never moves a checkout that has them.
PATCH_ENV = {
    "GIT_AUTHOR_NAME": "Banjo-Tooie dependency setup", "GIT_AUTHOR_EMAIL": "dependency-setup@invalid",
    "GIT_AUTHOR_DATE": "946684800 +0000", "GIT_COMMITTER_NAME": "Banjo-Tooie dependency setup",
    "GIT_COMMITTER_EMAIL": "dependency-setup@invalid", "GIT_COMMITTER_DATE": "946684800 +0000",
}


def patch_groups(spec: dict[str, object]) -> dict[str, list[pathlib.Path]]:
    """The maintained patches in order, grouped by the checkout they apply to ('' = the dependency, else a submodule)."""
    groups: dict[str, list[pathlib.Path]] = {}
    for item in dict(spec.get("patches", {})).get("series", []):
        patch, directory = (item, "") if isinstance(item, str) else (item["file"], item.get("directory", ""))
        groups.setdefault(directory, []).append((ROOT / patch).resolve())
    return groups


def wanted_commit(spec: dict[str, object]) -> str:
    """The commit a checkout must be at: the lock's local patch commit for a patched dependency, else its pin."""
    patches = dict(spec.get("patches", {}))
    if patches.get("series") and not patches.get("commit"):
        raise RuntimeError("dependencies.lock.json: a dependency with patches.series needs patches.commit")
    return str(patches.get("commit") or spec["commit"])


def tracked_changes(target: pathlib.Path) -> str:
    return run(["git", "status", "--porcelain=v1", "--untracked-files=no", "--ignore-submodules=none"], target)


def commit_index(repo: pathlib.Path, patches: list[pathlib.Path]) -> None:
    """Record the index as one commit on HEAD with the fixed identity (plumbing, so no hooks or signing apply)."""
    tree = run(["git", "write-tree"], repo)
    message = "Apply Banjo-Tooie maintained patches\n\n" + "\n".join(p.relative_to(ROOT).as_posix() for p in patches)
    completed = subprocess.run(["git", "-c", "i18n.commitEncoding=UTF-8", "commit-tree", "--no-gpg-sign", tree,
                                "-p", "HEAD", "-m", message], cwd=repo, env=dict(os.environ, **PATCH_ENV),
                               text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if completed.returncode:
        raise RuntimeError(f"Could not commit the maintained patches in {repo}:\n{completed.stdout}")
    run(["git", "update-ref", "--no-deref", "HEAD", completed.stdout.strip()], repo)


def apply_patches(spec: dict[str, object], target: pathlib.Path) -> None:
    """Apply the series in order to the clean pinned checkout and commit it, patched submodules first. The checkout had
    no tracked changes, so if a patch no longer applies (an ordinary conflict), resetting the tracked files undoes only
    this application and leaves the dependency at its clean pin; untracked files are never touched."""
    groups = patch_groups(spec)
    submodules = [directory for directory in groups if directory]
    order = submodules + [""]
    touched: list[pathlib.Path] = []
    try:
        for directory in order:
            repo = target / directory if directory else target
            touched.append(repo)
            for patch in groups.get(directory, []):
                run(git_command("apply", "--index", "--whitespace=nowarn", str(patch)), repo)
    except RuntimeError:
        for repo in reversed(touched):
            run(["git", "reset", "--quiet", "--hard", "HEAD"], repo)
        raise
    for directory in order:
        repo = target / directory if directory else target
        if not directory and submodules:
            run(["git", "add", "--", *submodules], repo)
        commit_index(repo, groups.get(directory, []))


def verify_git(name: str, spec: dict[str, object], target: pathlib.Path) -> None:
    if not (target / ".git").exists():
        raise RuntimeError(f"{name}: no Git checkout at {target}")
    actual = git_head(target)
    expected = wanted_commit(spec)
    if actual != expected:
        patched = f" (its pin {spec['commit']} with the maintained patches)" if expected != spec["commit"] else ""
        raise RuntimeError(f"{name}: expected {expected}{patched}, found {actual}; run tools/bootstrap_dependencies.py")
    changes = tracked_changes(target)
    if changes:
        raise RuntimeError(f"{name}: dependency checkout is modified:\n{changes}")
    expected_submodules = dict(spec.get("submodules", {}))
    if expected_submodules:
        output = run(["git", "submodule", "status", "--recursive"], target)
        actual_submodules: dict[str, str] = {}
        for line in output.splitlines():
            if not line:
                continue
            state = line[0]
            fields = line[1:].strip().split()
            if len(fields) < 2 or state != " ":
                raise RuntimeError(f"{name}: uninitialized or divergent submodule: {line}")
            actual_submodules[fields[1]] = fields[0]
        # A patched submodule is at its own local patch commit, which the dependency's commit records.
        patched = set(patch_groups(spec)) - {""}
        missing = sorted(set(expected_submodules) - set(actual_submodules))
        extra = sorted(set(actual_submodules) - set(expected_submodules))
        wrong = sorted(path for path, commit in expected_submodules.items()
                       if path not in patched and actual_submodules.get(path) != commit)
        if missing or extra or wrong:
            raise RuntimeError(
                f"{name}: submodule lock mismatch; missing={missing}, extra={extra}, wrong={wrong}")


def install_git(name: str, spec: dict[str, object], target: pathlib.Path) -> None:
    if not target.exists():
        target.parent.mkdir(parents=True, exist_ok=True)
        run(git_command("init", str(target)))
    if not (target / ".git").exists():
        raise RuntimeError(f"{name}: existing target is not a Git checkout: {target}")
    run(["git", "config", "core.autocrlf", "false"], target)
    run(["git", "config", "core.longpaths", "true"], target)
    remotes = run(["git", "remote"], target).splitlines()
    if "origin" not in remotes:
        run(["git", "remote", "add", "origin", str(spec["url"])], target)
    elif run(["git", "remote", "get-url", "origin"], target) != spec["url"]:
        raise RuntimeError(f"{name}: existing origin does not match {spec['url']}")
    pin = str(spec["commit"])
    wanted = wanted_commit(spec)
    has_head = not subprocess.run(["git", "rev-parse", "--verify", "HEAD"], cwd=target, stdout=subprocess.DEVNULL,
                                  stderr=subprocess.DEVNULL).returncode
    head = git_head(target) if has_head else None
    # Before anything moves (the checkout or its submodules), refuse a checkout with tracked edits, including new commits
    # or edits inside a submodule; the developer's files stay exactly as they are.
    changes = tracked_changes(target) if has_head else ""
    if changes:
        raise RuntimeError(f"{name}: {target} has local changes; setup leaves it unchanged (wanted {wanted}):\n"
                           f"{changes}\nCommit, stash or remove them yourself, then rerun.")
    if head != wanted:
        if head != pin:
            if subprocess.run(["git", "cat-file", "-e", pin + "^{commit}"], cwd=target, stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL).returncode:
                run(git_command("-c", "protocol.version=2", "fetch", "--depth", "1",
                                "--filter=blob:none", "origin", pin), target)
            run(git_command("checkout", "--detach", pin), target)
    if spec.get("recursive_submodules"):
        run(git_command("-c", "protocol.version=2", "submodule", "update", "--init",
                        "--recursive", "--depth", "1", "--filter=blob:none"), target)
        run(git_command("submodule", "foreach", "--recursive",
                        "git config core.autocrlf false && git config core.longpaths true"), target)
    if head != wanted and patch_groups(spec):
        apply_patches(spec, target)
        actual = git_head(target)
        if actual != wanted:
            raise RuntimeError(f"{name}: the maintained patches on {pin} give local commit {actual}, but "
                               f"dependencies.lock.json patches.commit is {wanted}. The checkout now holds the patched "
                               f"source; if the series or pin changed on purpose, set patches.commit to {actual}.")
        print(f"patched {name}: {len(spec['patches']['series'])} maintained patches, local commit {actual}")
    verify_git(name, spec, target)
    print(f"installed {name}: {wanted}")


def header_manifest(spec: dict) -> tuple[dict, dict]:
    view = spec['header_view']
    if view.get('materialization') != 'content-verified-header-view':
        raise RuntimeError('Unsupported header-view materialization')
    relative = pathlib.PurePosixPath(view['manifest'])
    if relative.is_absolute() or '..' in relative.parts or '\\' in str(relative) or ':' in str(relative):
        raise RuntimeError('Unsafe header-view manifest path')
    path = ROOT / relative
    if sha256(path) != view['sha256']:
        raise RuntimeError('Header-view manifest digest differs from dependency lock')
    manifest = json.loads(path.read_text(encoding='utf-8'))
    if (manifest.get('schema') != 1 or manifest.get('materialization') != view['materialization']
            or manifest.get('upstream') != dict(url=spec['url'], commit=spec['commit'])
            or any(spec.get('submodules', {}).get(name) != commit
                   for name, commit in manifest.get('submodules', {}).items())):
        raise RuntimeError('Header-view source pins differ from dependency lock')
    rows = {}
    folded = set()
    for row in manifest['files']:
        name = row['path']
        if (not isinstance(name, str) or '\\' in name or ':' in name
                or not name.startswith(('include/', 'src/', 'lib/ultralib/include/'))
                or any(part in ('', '.', '..') for part in name.split('/'))
                or name.casefold() in folded or type(row['bytes']) is not int or row['bytes'] < 0
                or not re.fullmatch('[0-9a-f]{64}', row['sha256'])):
            raise RuntimeError('Invalid or duplicate header-view manifest row')
        rows[name] = row
        folded.add(name.casefold())
    if not rows:
        raise RuntimeError('Header-view manifest is empty')
    return manifest, rows


def verify_header_files(target: pathlib.Path, rows: dict) -> None:
    if target.is_symlink() or not target.is_dir():
        raise RuntimeError(f'Header view is not a regular directory: {target}')
    actual = set()
    for path in target.rglob('*'):
        if path.is_symlink():
            raise RuntimeError(f'Links are not header-view inputs: {path}')
        if path.is_file():
            actual.add(path.relative_to(target).as_posix())
    if actual != set(rows):
        raise RuntimeError(f'Header view differs from manifest; missing={sorted(set(rows)-actual)}, extra={sorted(actual-set(rows))}')
    for name, row in rows.items():
        path = target / name
        if path.stat().st_size != row['bytes'] or sha256(path) != row['sha256']:
            raise RuntimeError(f'Header-view bytes differ: {name}')


def verify_header_view(name: str, spec: dict, target: pathlib.Path) -> None:
    _, rows = header_manifest(spec)
    verify_header_files(target, rows)


def header_archive_files(data: bytes, expected: set[str]) -> dict[str, bytes]:
    files = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:') as bundle:
        for member in bundle.getmembers():
            if member.isdir():
                continue
            if not member.isfile() or member.name not in expected or member.name in files:
                raise RuntimeError('Header Git archive has an unexpected member or link')
            source = bundle.extractfile(member)
            if source is None:
                raise RuntimeError('Header Git archive has no file bytes')
            files[member.name] = source.read()
    if set(files) != expected:
        raise RuntimeError('Header Git archive omits requested files')
    return files


def header_source_files(spec: dict, manifest: dict, rows: dict, workspace: pathlib.Path) -> dict[str, bytes]:
    """Fetch pinned public objects only; never check out a full source/submodule tree."""
    def fetch(url, commit, name):
        if not url.startswith('https://') or not re.fullmatch('[0-9a-f]{40}', commit):
            raise RuntimeError('Header source needs HTTPS and an exact revision')
        repository = workspace / name
        run(git_command('init', '--bare', str(repository)))
        run(git_command('fetch', '--depth', '1', url, commit), repository)
        if run(['git', 'rev-parse', 'FETCH_HEAD'], repository) != commit:
            raise RuntimeError('Fetched header source differs from its revision')
        return repository

    def archive(repository, commit, names):
        completed = subprocess.run(git_command('archive', '--format=tar', commit, '--', *sorted(names)),
                                   cwd=repository, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if completed.returncode:
            raise RuntimeError('Could not read the pinned header Git archive')
        return header_archive_files(completed.stdout, set(names))

    upstream = fetch(spec['url'], spec['commit'], 'upstream.git')
    submodules = manifest.get('submodules', {})
    plain = {name for name in rows if not any(name.startswith(prefix + '/') for prefix in submodules)}
    result = archive(upstream, spec['commit'], plain) if plain else {}
    if submodules:
        modules = configparser.ConfigParser(interpolation=None)
        modules.read_string(run(['git', 'show', spec['commit'] + ':.gitmodules'], upstream))
        for index, (prefix, commit) in enumerate(submodules.items()):
            entry = run(['git', 'ls-tree', spec['commit'], '--', prefix], upstream).split()
            if entry != ['160000', 'commit', commit, prefix]:
                raise RuntimeError('Header submodule gitlink differs from manifest')
            urls = [modules[section]['url'] for section in modules.sections()
                    if modules[section].get('path') == prefix]
            if len(urls) != 1:
                raise RuntimeError('Header submodule URL is absent or ambiguous')
            repository = fetch(urls[0], commit, f'submodule-{index}.git')
            names = {name[len(prefix) + 1:] for name in rows if name.startswith(prefix + '/')}
            for name, data in archive(repository, commit, names).items():
                result[prefix + '/' + name] = data
    return result


def install_header_view(name: str, spec: dict, target: pathlib.Path) -> None:
    manifest, rows = header_manifest(spec)
    if target.exists() or target.is_symlink():
        verify_header_files(target, rows)
        print(f'verified {name}: content-verified header view')
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.tooie-headers-', dir=target.parent) as directory:
        workspace = pathlib.Path(directory)
        if not workspace.resolve().is_relative_to(target.parent.resolve()):
            raise RuntimeError('Header preparation escaped the dependency directory')
        files = header_source_files(spec, manifest, rows, workspace)
        if set(files) != set(rows):
            raise RuntimeError('Fetched header set differs from manifest')
        prepared = workspace / 'view'
        prepared.mkdir()
        for relative, data in files.items():
            path = prepared / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        verify_header_files(prepared, rows)
        if target.exists() or target.is_symlink():
            raise RuntimeError('Header target appeared during preparation; leaving it unchanged')
        prepared.rename(target)
    print(f'installed {name}: content-verified header view')


def download(url: str, destination: pathlib.Path) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_suffix(destination.suffix + ".part")
    request = urllib.request.Request(url, headers={"User-Agent": "BanjoTooieRecompiled-bootstrap/1"})
    with urllib.request.urlopen(request) as response, temporary.open("wb") as output:
        shutil.copyfileobj(response, output, length=1024 * 1024)
    temporary.replace(destination)


def safe_archive_members(names: list[str]) -> None:
    for name in names:
        normalized = pathlib.PurePosixPath(name.replace("\\", "/"))
        if normalized.is_absolute() or ".." in normalized.parts:
            raise RuntimeError(f"Unsafe archive member: {name}")


def unpack_archive(archive: pathlib.Path, destination: pathlib.Path, strip_components: int) -> None:
    with tempfile.TemporaryDirectory(prefix="tooie-dependency-", dir=destination.parent) as temp_name:
        temp = pathlib.Path(temp_name)
        if zipfile.is_zipfile(archive):
            with zipfile.ZipFile(archive) as bundle:
                safe_archive_members(bundle.namelist())
                bundle.extractall(temp)
        else:
            with tarfile.open(archive, "r:*") as bundle:
                members = bundle.getmembers()
                safe_archive_members([member.name for member in members])
                if any(member.issym() or member.islnk() for member in members):
                    raise RuntimeError(f"Archive contains links and is not accepted: {archive}")
                bundle.extractall(temp)
        source = temp
        for _ in range(strip_components):
            entries = [entry for entry in source.iterdir()]
            if len(entries) != 1 or not entries[0].is_dir():
                raise RuntimeError(f"Cannot strip archive component from {archive}")
            source = entries[0]
        source.replace(destination)


def archive_marker(target: pathlib.Path) -> pathlib.Path:
    return target / ".tooie-dependency.json"


def verify_archive(name: str, spec: dict[str, object], target: pathlib.Path) -> None:
    marker = archive_marker(target)
    if not marker.is_file():
        raise RuntimeError(f"{name}: missing bootstrap marker at {marker}")
    state = json.loads(marker.read_text(encoding="utf-8"))
    if state.get("sha256") != spec["sha256"] or state.get("url") != spec["url"]:
        raise RuntimeError(f"{name}: bootstrap marker does not match dependencies.lock.json")
    for relative, expected in dict(spec.get("files", {})).items():
        installed = target / relative
        if not installed.is_file():
            raise RuntimeError(f"{name}: required installed file is missing: {relative}")
        actual = sha256(installed)
        if actual != expected:
            raise RuntimeError(
                f"{name}: installed file {relative} expected SHA-256 {expected}, found {actual}")


def install_archive(name: str, spec: dict[str, object], deps: pathlib.Path,
                    downloads: pathlib.Path) -> None:
    target = deps / str(spec["directory"])
    if target.exists():
        verify_archive(name, spec, target)
        print(f"verified {name}: {spec['sha256']}")
        return
    filename = pathlib.PurePosixPath(str(spec["url"])).name
    archive = downloads / filename
    if not archive.exists() or sha256(archive) != spec["sha256"]:
        if archive.exists():
            archive.unlink()
        print(f"downloading {name}: {spec['url']}")
        download(str(spec["url"]), archive)
    actual = sha256(archive)
    if actual != spec["sha256"]:
        raise RuntimeError(f"{name}: expected archive SHA-256 {spec['sha256']}, found {actual}")
    target.parent.mkdir(parents=True, exist_ok=True)
    unpack_archive(archive, target, int(spec.get("strip_components", 0)))
    archive_marker(target).write_text(json.dumps({
        "name": name, "url": spec["url"], "sha256": spec["sha256"]
    }, indent=2) + "\n", encoding="utf-8")
    verify_archive(name, spec, target)
    print(f"installed {name}: {spec['sha256']}")


def platform_matches(spec: dict[str, object]) -> bool:
    wanted = spec.get("platform")
    return wanted is None or (wanted == "windows" and os.name == "nt") or (
        wanted == "linux" and sys.platform.startswith("linux"))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deps-dir", type=pathlib.Path, default=ROOT / "deps")
    parser.add_argument("--downloads-dir", type=pathlib.Path, default=ROOT / "downloads")
    parser.add_argument("--only", action="append", default=[], metavar="NAME")
    parser.add_argument("--with-windows-toolchain", action="store_true",
                        help="also download the optional pinned LLVM 19.1.3 Windows archive")
    parser.add_argument("--verify", action="store_true", help="perform no network or filesystem writes")
    args = parser.parse_args()
    lock = json.loads(LOCK.read_text(encoding="utf-8"))
    dependencies: dict[str, dict[str, object]] = lock["dependencies"]
    selected = set(args.only) if args.only else set(dependencies)
    unknown = selected - set(dependencies)
    if unknown:
        parser.error(f"unknown dependencies: {', '.join(sorted(unknown))}")
    for name, spec in dependencies.items():
        if spec.get("reference_only") and not args.only:
            continue
        if name not in selected or not platform_matches(spec):
            continue
        if spec.get("optional_group") == "windows-toolchain" and not args.with_windows_toolchain:
            continue
        target = args.deps_dir.resolve() / str(spec["directory"])
        if spec.get('header_view'):
            if args.verify:
                verify_header_view(name, spec, target)
                print(f'verified {name}: content-verified header view')
            else:
                install_header_view(name, spec, target)
        elif spec["kind"] == "git":
            if args.verify:
                verify_git(name, spec, target)
                print(f"verified {name}: {wanted_commit(spec)}")
            else:
                install_git(name, spec, target)
        elif spec["kind"] == "archive":
            if args.verify:
                verify_archive(name, spec, target)
                print(f"verified {name}: {spec['sha256']}")
            else:
                install_archive(name, spec, args.deps_dir.resolve(), args.downloads_dir.resolve())
        else:
            raise RuntimeError(f"{name}: unsupported dependency kind {spec['kind']}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        print(f"bootstrap error: {error}", file=sys.stderr)
        raise SystemExit(1)
