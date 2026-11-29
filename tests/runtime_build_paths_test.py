#!/usr/bin/env python3
"""Wait/save fixture build-folder and current-source checks using authored temporary files only."""
import argparse
import contextlib
import importlib.util
import io
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / 'tools/baseline/prepare_wait_save_composition_fixture.py'


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class CurrentFixture(unittest.TestCase):
    WAIT = b'        while (!external_messages.wait_dequeue_timed(to_send, std::chrono::milliseconds{10})) {\n'
    QUIET = b'bool wait_for_shutdown_quiescence(std::chrono::milliseconds timeout) {\n    std::unique_lock lock(owner_mutex);\n'

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='tooie-current-fixture-')
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name).resolve()
        self.root = self.base / 'source'
        self.build = self.base / 'separate build'
        self.message = self.build / 'baseline/lifecycle/mesgqueue.cpp'
        self.lifecycle = self.root / 'src/main/runtime_lifecycle.cpp'
        self.output = self.build / 'baseline/wait-save-composition'
        self.message.parent.mkdir(parents=True)
        self.lifecycle.parent.mkdir(parents=True)
        self.message.write_bytes(b'// authored message source\n' + self.WAIT + b'        }\n')
        self.lifecycle.write_bytes(b'// authored lifecycle source\n' + self.QUIET + b'}\n')
        self.fixture = load(FIXTURE, 'current_fixture')

    def run_fixture(self):
        args = ['fixture', '--source-root', str(self.root), '--binary-root', str(self.build),
                '--mesgqueue', str(self.message), '--output-directory', str(self.output)]
        with patch.object(sys, 'argv', args), contextlib.redirect_stdout(io.StringIO()):
            self.fixture.main()

    def assert_current(self):
        manifest = json.loads((self.output / 'manifest.json').read_text())
        self.assertEqual(len(manifest['files']), 2)
        for item in manifest['files']:
            original = Path(item['source']).read_bytes()
            child = Path(item['observed']).read_bytes()
            prefix = bytes.fromhex(item['prefix_hex'])
            anchor = bytes.fromhex(item['anchor_hex'])
            call = bytes.fromhex(item['insert_after_anchor_hex'])
            self.assertEqual(item['source_sha256'], self.fixture.sha(original))
            self.assertEqual(child[len(prefix):].replace(anchor + call, anchor, 1), original)
            self.assertTrue(child.startswith(prefix))
            self.assertTrue(item['inverse_exact'])

    def test_external_build_uses_current_source(self):
        self.run_fixture()
        self.assert_current()

    def test_in_tree_fixture_does_not_require_historical_source_hash(self):
        content = self.message.read_bytes()
        self.build = self.root / 'build/windows-dev'
        self.message = self.build / 'baseline/lifecycle/mesgqueue.cpp'
        self.message.parent.mkdir(parents=True)
        self.message.write_bytes(content)
        self.output = self.build / 'baseline/wait-save-composition'
        self.run_fixture()
        self.assert_current()

    def test_relevant_source_change_refreshes_observation(self):
        self.run_fixture()
        before = (self.output / 'mesgqueue.cpp').read_bytes()
        self.message.write_bytes(self.message.read_bytes() + b'// relevant current-source change\n')
        self.run_fixture()
        self.assertNotEqual((self.output / 'mesgqueue.cpp').read_bytes(), before)
        self.assert_current()

    def test_ambiguous_anchor_rejected_without_output(self):
        self.message.write_bytes(self.message.read_bytes() + self.WAIT)
        with self.assertRaisesRegex(ValueError, 'anchor is not unique/clean'):
            self.run_fixture()
        self.assertFalse(self.output.exists())

    def test_changed_input_before_publication_rejected(self):
        self.run_fixture()
        records = json.loads((self.output / 'manifest.json').read_text())['files']
        self.message.write_bytes(self.message.read_bytes() + b'// changed after capture\n')
        with self.assertRaisesRegex(ValueError, 'changed during materialization'):
            self.fixture.check_source_hashes(records)

    def test_hardlinked_output_rejected(self):
        self.output.mkdir(parents=True)
        os.link(self.message, self.output / 'mesgqueue.cpp')
        with self.assertRaisesRegex(ValueError, 'alias'):
            self.run_fixture()
        self.assertFalse((self.output / 'manifest.json').exists())

    def test_output_symlink_to_source_rejected(self):
        self.output.parent.mkdir(parents=True, exist_ok=True)
        try:
            self.output.symlink_to(self.lifecycle.parent, target_is_directory=True)
        except OSError as error:
            self.skipTest(f'directory symlink unavailable: {error.winerror if hasattr(error, "winerror") else error.errno}')
        with self.assertRaisesRegex(ValueError, 'nominated build subtree'):
            self.run_fixture()
        self.assertFalse((self.lifecycle.parent / 'manifest.json').exists())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fixture', type=Path, default=FIXTURE)
    args, remaining = parser.parse_known_args()
    FIXTURE = args.fixture.resolve()
    unittest.main(argv=[sys.argv[0], *remaining])
