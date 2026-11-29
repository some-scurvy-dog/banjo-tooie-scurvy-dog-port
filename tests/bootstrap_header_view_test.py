"""Locked header-view acquisition; synthetic inputs only, no network/Git/compiler."""
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve()
CANDIDATE = HERE.parents[1] / 'tools/bootstrap_dependencies.py'
BOOTSTRAP = CANDIDATE
if not BOOTSTRAP.is_file():
    BOOTSTRAP = next(parent / 'tools/bootstrap_dependencies.py' for parent in HERE.parents
                     if (parent / 'tools/bootstrap_dependencies.py').is_file())
spec = importlib.util.spec_from_file_location('bootstrap_headers_under_test', BOOTSTRAP)
owner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(owner)


def sha(data):
    return hashlib.sha256(data).hexdigest()


class HeaderViewTests(unittest.TestCase):
    def setUp(self):
        self.assertTrue(hasattr(owner, 'install_header_view'), 'locked header-view materialization is missing')
        self.temp = tempfile.TemporaryDirectory(prefix='header view ')
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.target = self.root / 'deps/headers'
        self.payload = {'include/a.h': b'header a\r\n', 'src/type.h': b'header b\n',
                        'lib/ultralib/include/ultra.h': b'ultralib'}
        self.manifest = dict(schema=1, materialization='content-verified-header-view',
                             upstream=dict(url='https://example.invalid/upstream.git', commit='a' * 40),
                             submodules={'lib/ultralib': 'b' * 40},
                             files=[dict(path=name, bytes=len(data), sha256=sha(data)) for name, data in self.payload.items()])
        self.spec = dict(kind='git', directory='headers', url=self.manifest['upstream']['url'],
                         commit=self.manifest['upstream']['commit'], submodules=self.manifest['submodules'],
                         header_view=dict(materialization='content-verified-header-view', manifest='tools/header-view.json'))
        self.manifest_path = self.root / 'tools/header-view.json'
        self.manifest_path.parent.mkdir()
        self.write_manifest()
        root_patch = patch.object(owner, 'ROOT', self.root)
        root_patch.start()
        self.addCleanup(root_patch.stop)

    def write_manifest(self):
        data = (json.dumps(self.manifest) + '\n').encode()
        self.manifest_path.write_bytes(data)
        self.spec['header_view']['sha256'] = sha(data)

    def install(self, payload=None):
        with patch.object(owner, 'header_source_files', return_value=self.payload if payload is None else payload):
            owner.install_header_view('headers', self.spec, self.target)

    def test_materializes_only_exact_locked_bytes(self):
        self.install()
        actual = {p.relative_to(self.target).as_posix(): p.read_bytes() for p in self.target.rglob('*') if p.is_file()}
        self.assertEqual(actual, self.payload)
        owner.verify_header_view('headers', self.spec, self.target)

    def test_existing_valid_view_does_not_fetch_or_write(self):
        self.install()
        before = {p: p.stat().st_mtime_ns for p in self.target.rglob('*') if p.is_file()}
        with patch.object(owner, 'header_source_files', side_effect=AssertionError('network not allowed')):
            owner.install_header_view('headers', self.spec, self.target)
            owner.verify_header_view('headers', self.spec, self.target)
        self.assertEqual(before, {p: p.stat().st_mtime_ns for p in before})

    def test_full_checkout_is_refused_without_pruning(self):
        self.install()
        extra = self.target / 'src/old_engine.c'
        extra.write_bytes(b'preserve this')
        with self.assertRaises(RuntimeError):
            self.install()
        self.assertEqual(extra.read_bytes(), b'preserve this')

    def test_modified_header_is_never_overwritten(self):
        self.install()
        changed = self.target / 'include/a.h'
        changed.write_bytes(b'local changes')
        with self.assertRaises(RuntimeError):
            self.install()
        self.assertEqual(changed.read_bytes(), b'local changes')

    def test_bad_download_does_not_publish_partial_view(self):
        broken = dict(self.payload, **{'src/type.h': b'wrong bytes'})
        with self.assertRaises(RuntimeError):
            self.install(broken)
        self.assertFalse(self.target.exists())

    def test_missing_download_does_not_publish_partial_view(self):
        broken = dict(self.payload)
        broken.pop('src/type.h')
        with self.assertRaises(RuntimeError):
            self.install(broken)
        self.assertFalse(self.target.exists())

    def test_changed_manifest_digest_refuses_before_fetch(self):
        self.manifest_path.write_bytes(b'{}')
        with patch.object(owner, 'header_source_files', side_effect=AssertionError('must not fetch')):
            with self.assertRaises(RuntimeError):
                owner.install_header_view('headers', self.spec, self.target)
        self.assertFalse(self.target.exists())

    def test_manifest_upstream_must_match_lock(self):
        self.manifest['upstream']['commit'] = 'c' * 40
        self.write_manifest()
        with self.assertRaises(RuntimeError):
            self.install()

    def test_manifest_path_escape_is_refused(self):
        self.manifest['files'][0]['path'] = '../outside.h'
        self.write_manifest()
        with self.assertRaises(RuntimeError):
            self.install()
        self.assertFalse((self.root / 'outside.h').exists())

    def test_case_colliding_paths_are_refused(self):
        self.manifest['files'].append(dict(self.manifest['files'][0], path='include/A.h'))
        self.write_manifest()
        with self.assertRaises(RuntimeError):
            self.install()

    def test_symlink_tar_member_is_refused(self):
        buffer = io.BytesIO()
        with tarfile.open(fileobj=buffer, mode='w') as bundle:
            member = tarfile.TarInfo('include/a.h')
            member.type = tarfile.SYMTYPE
            member.linkname = '/outside'
            bundle.addfile(member)
        with self.assertRaises(RuntimeError):
            owner.header_archive_files(buffer.getvalue(), {'include/a.h'})

    def test_main_dispatches_header_view_instead_of_git_checkout(self):
        lock = self.root / 'dependencies.lock.json'
        lock.write_text(json.dumps({'dependencies': {'headers': self.spec}}))
        with patch.object(owner, 'LOCK', lock), patch.object(sys, 'argv', ['bootstrap', '--only', 'headers', '--deps-dir', str(self.root / 'deps')]), \
                patch.object(owner, 'install_header_view') as install, \
                patch.object(owner, 'install_git', side_effect=AssertionError('must not install full Git tree')):
            self.assertEqual(owner.main(), 0)
        install.assert_called_once_with('headers', self.spec, self.target)


if __name__ == '__main__':
    unittest.main()
