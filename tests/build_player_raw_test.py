"""Synthetic first-build/qualification regressions; no compiler or game is run."""
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch


HERE = Path(__file__).resolve()
for parent in HERE.parents:
    if (parent / 'tools/baseline/verify_baseline_binding.py').is_file():
        sys.path.insert(0, str(parent / 'tools/baseline'))
        break
DRIVER = HERE.parents[1] / 'tools/build_player_raw.py'
driver = None
if DRIVER.is_file():
    spec = importlib.util.spec_from_file_location('build_player_raw', DRIVER)
    driver = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(driver)


def archive_bytes(rows, bodies):
    names = b''
    entries = []
    for row, body in zip(rows, bodies):
        name = row['output'].replace('\\', '/')
        offset = len(names)
        names += name.encode() + b'\x00'
        entries.append((f'/{offset}', body))
    entries.insert(0, ('//', names))
    result = bytearray(b'!<arch>\n')
    for name, body in entries:
        header = (f'{name:<16}{0:<12}{0:<6}{0:<6}{0:<8}{len(body):<10}`\n').encode()
        result.extend(header + body)
        if len(body) % 2:
            result.extend(b'\n')
    return bytes(result)


class BuildRawTests(unittest.TestCase):
    def setUp(self):
        self.assertIsNotNone(driver, 'the first-archive build driver is missing')
        self.temp = tempfile.TemporaryDirectory(prefix='fork raw proof ')
        self.addCleanup(self.temp.cleanup)
        environment = patch.dict(os.environ, {'INCLUDE': '', 'CPATH': '', 'C_INCLUDE_PATH': ''})
        environment.start()
        self.addCleanup(environment.stop)
        self.root = Path(self.temp.name)
        self.build = self.root / 'build/windows-dev'
        self.raw = self.build / 'baseline/image/raw'
        self.raw.mkdir(parents=True)
        self.header = self.root / 'src/game/adapters.h'
        self.header.parent.mkdir(parents=True)
        self.header.write_text('/* forced include */\n')
        self.sdk_header = self.root / 'sdk/include/stdint.h'
        self.sdk_header.parent.mkdir(parents=True)
        self.sdk_header.write_text('/* compiler system include */\n')
        os.environ['INCLUDE'] = str(self.sdk_header.parent)
        self.keep = self.build / 'unrelated-cache.bin'
        self.keep.write_bytes(b'preserve')
        tools = self.root / 'deps/LLVM-19.1.3-Windows-X64/bin'
        tools.mkdir(parents=True)
        for name in ('llvm-objdump.exe', 'clang-cl.exe'):
            (tools / name).write_bytes(b'synthetic; never executed')
        self.cmake = self.root / 'cmake.exe'
        self.ninja = self.root / 'ninja.exe'
        self.cmake.touch()
        self.ninja.touch()
        (self.build / 'CMakeCache.txt').write_text(
            f'CMAKE_HOME_DIRECTORY:INTERNAL={self.root}\n'
            f'CMAKE_GENERATOR:INTERNAL=Ninja\n'
            f'CMAKE_COMMAND:INTERNAL={self.cmake}\n'
            f'CMAKE_MAKE_PROGRAM:FILEPATH={self.ninja}\n'
            f'TOOIE_DEPS_ROOT:PATH={self.root / "deps"}\n')
        (self.root / 'release').mkdir()
        (self.root / 'release/player-windows-files.json').write_text(json.dumps({'rawFunctionCount': 2}))
        self.rows = []
        for index in range(2):
            source = self.raw / f'funcs_{index}.c'
            source.write_text(f'RECOMP_FUNC void function_{index}(void) {{}}\n')
            self.rows.append(dict(directory=str(self.build), file=str(source),
                                  command=f'clang-cl -c "{source}"',
                                  output=f'CMakeFiles/BaselineRecompiledFuncs.dir/raw/funcs_{index}.c.obj'))
        (self.build / 'compile_commands.json').write_text(json.dumps(self.rows))
        (self.raw.parent / 'RAW_BINDING.json').write_text(json.dumps(
            {'outputs': {Path(row['file']).name: driver.binding.sha(row['file']) for row in self.rows}}))
        self.lib = self.build / 'BaselineRecompiledFuncs.lib'
        self.snapshot = self.build / 'baseline/raw-qualification/qualified.json'
        self.fault = None
        self.build_calls = 0

    def process(self, command, **kwargs):
        if Path(command[0]) == self.cmake:
            self.build_calls += 1
            self.assertEqual(command[1:], ['--build', str(self.build), '--target', 'BaselineRecompiledFuncs'])
            bodies = [f'compiled object {index}'.encode() for index in range(2)]
            for row, body in zip(self.rows, bodies):
                obj = self.build / row['output']
                obj.parent.mkdir(parents=True, exist_ok=True)
                obj.write_bytes(body)
            library_bodies = bodies if self.fault != 'archive_mismatch' else [b'wrong object', bodies[1]]
            self.lib.write_bytes(archive_bytes(self.rows, library_bodies))
            logged = self.rows if self.fault != 'partial_log' else self.rows[:1]
            output = '\n'.join('Building C object ' + row['output'] for row in logged)
            if self.fault == 'source_changed':
                Path(self.rows[0]['file']).write_text('changed during the build')
            if self.fault == 'system_header_changed':
                self.sdk_header.write_text('changed after a compiler read it')
            return subprocess.CompletedProcess(command, 1 if self.fault == 'build_failed' else 0, output)
        self.assertEqual(Path(command[0]), self.ninja)
        self.assertEqual(command[1:], ['-C', str(self.build), '-t', 'deps'])
        rows = self.rows if self.fault != 'missing_deps' else self.rows[:1]
        text = ''
        for row in rows:
            state = 'STALE' if self.fault == 'invalid_deps' else 'VALID'
            text += f'{row["output"]}: #deps 2, deps mtime 123 ({state})\n'
            if self.fault != "header_only":
                text += f'    {row["file"]}\n'
            text += f'    {self.header}\n    {self.sdk_header}\n\n'
        if self.fault == 'unseen_dependency':
            unexpected = self.root / 'new-header-without-extension'
            unexpected.write_text('created during the build')
            text = text.replace(str(self.sdk_header), str(unexpected))
        if self.fault == 'duplicate_deps':
            text += text
        return subprocess.CompletedProcess(command, 0, text)

    def run_driver(self, **kwargs):
        with patch.object(driver.subprocess, 'run', side_effect=self.process):
            return driver.build_raw(self.root, self.build, **kwargs)

    def graph_owned(self):
        with (self.build / 'CMakeCache.txt').open('a', encoding='utf-8') as cache:
            cache.write('TOOIE_BASELINE_RAW_QUALIFICATION_OWNER:INTERNAL=graph\n')

    def ninja_built(self, bodies=None):
        bodies = bodies or [f'compiled object {index}'.encode() for index in range(2)]
        for row, body in zip(self.rows, bodies):
            obj = self.build / row['output']
            obj.parent.mkdir(parents=True, exist_ok=True)
            obj.write_bytes(body)
        self.lib.write_bytes(archive_bytes(self.rows, bodies))

    def run_graph(self):
        def no_process(command, *args, **kwargs):
            raise AssertionError('graph mode started a process: ' + str(command))
        with patch.object(driver.subprocess, 'run', side_effect=no_process), \
                patch.object(driver.subprocess, 'Popen', side_effect=no_process):
            return driver.build_raw(self.root, self.build, graph=True)

    def gate_args(self):
        build = self.build.resolve()
        return SimpleNamespace(format='pe', build=build, raw=self.raw.resolve(),
                               archive=build / 'BaselineRecompiledFuncs.lib', expected_count=2)

    def test_graph_mode_qualifies_the_built_archive_without_any_process(self):
        self.graph_owned()
        self.ninja_built()
        result = self.run_graph()
        self.assertEqual((result['objects'], result['mode']), (2, 'graph'))
        proof = json.loads(self.snapshot.read_text())
        included = {row['path'] for row in proof['files']}
        self.assertTrue({str(Path(row['file']).resolve()) for row in self.rows} <= included)
        self.assertIn(str(self.header.resolve()), included)
        self.assertNotIn(str(self.sdk_header.resolve()), included)  # no include-root scan in graph mode
        self.assertEqual(proof['authority']['compile_evidence_sha256'], driver.binding.commands_sha(proof['commands']))
        self.assertIsNone(proof['authority']['previous_snapshot_sha256'])
        self.assertEqual(self.build_calls, 0)
        for name in ('initial-build.log', 'qualified.next.json'):
            self.assertFalse((self.snapshot.parent / name).exists())
        driver.binding.check_archive(self.gate_args(), proof)

    def test_graph_rerun_and_missing_record_regenerate_identical_bytes_without_history(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        first = self.snapshot.read_bytes()
        stamp = self.snapshot.stat().st_mtime_ns
        self.run_graph()
        self.assertEqual(self.snapshot.read_bytes(), first)
        self.assertEqual(self.snapshot.stat().st_mtime_ns, stamp)  # same bytes: the record is not replaced
        self.snapshot.unlink()
        self.run_graph()
        self.assertEqual(self.snapshot.read_bytes(), first)
        self.assertEqual(list(self.snapshot.parent.glob('*.previous-*')), [])
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())

    def test_graph_input_edit_refreshes_the_record_without_history(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        self.header.write_text('/* forced include, edited */\n')
        self.ninja_built([b'recompiled object 0', b'recompiled object 1'])
        self.run_graph()
        proof = json.loads(self.snapshot.read_text())
        digests = {row['path']: row['sha256'] for row in proof['files']}
        self.assertEqual(digests[str(self.header.resolve())], driver.binding.sha(self.header))
        driver.binding.check_archive(self.gate_args(), proof)
        self.assertEqual(list(self.snapshot.parent.glob('*.previous-*')), [])

    def test_graph_takeover_preserves_the_manual_record_once(self):
        self.run_driver()  # manual qualification on a configure without the graph marker
        proof_dir = self.snapshot.parent
        manual = self.snapshot.read_bytes()
        manual_inputs = (proof_dir / 'initial-inputs.json').read_bytes()
        manual_summary = (proof_dir / 'initial-build.json').read_bytes()
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        self.assertNotEqual(self.snapshot.read_bytes(), manual)
        kept = {path.name.split('.previous-')[0]: path.read_bytes() for path in proof_dir.glob('*.previous-*')}
        self.assertEqual(kept, {'qualified.json': manual, 'initial-inputs.json': manual_inputs,
                                'initial-build.json': manual_summary})
        self.assertTrue((proof_dir / 'initial-build.log').exists())  # stale manual log stays; not an edge output
        self.run_graph()
        self.assertEqual(len(list(proof_dir.glob('*.previous-*'))), 3)  # graph-written record: no further history
        driver.binding.check_archive(self.gate_args(), json.loads(self.snapshot.read_text()))

    def test_graph_input_edited_during_qualification_refuses_and_leaves_no_record(self):
        self.graph_owned()
        self.ninja_built()
        qualify = driver.binding.qualify

        def tamper_then_qualify(args):
            self.header.write_text('changed during graph qualification')
            return qualify(args)

        with patch.object(driver.binding, 'qualify', side_effect=tamper_then_qualify):
            with self.assertRaisesRegex(ValueError, 'Accepted input changed'):
                self.run_graph()
        self.assertFalse(self.snapshot.exists())
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())

    def test_gate_refuses_an_edited_recorded_input_after_graph_qualification(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        prior = self.snapshot.read_bytes()
        self.header.write_text('/* edited after graph qualification */\n')
        with self.assertRaisesRegex(ValueError, 'Qualified source/dependency changed'):
            driver.binding.check_archive(self.gate_args(), json.loads(prior))
        self.assertEqual(self.snapshot.read_bytes(), prior)

    def test_graph_refuses_archive_membership_that_differs_from_the_roster(self):
        self.graph_owned()
        self.ninja_built()
        stray = [dict(self.rows[0], output='CMakeFiles/BaselineRecompiledFuncs.dir/raw/stray.c.obj'), self.rows[1]]
        self.lib.write_bytes(archive_bytes(stray, [b'compiled object 0', b'compiled object 1']))
        with self.assertRaisesRegex(ValueError, 'Accepted archive membership differs'):
            self.run_graph()
        self.assertFalse(self.snapshot.exists())
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())

    def test_graph_archive_changed_during_qualification_refuses_and_keeps_the_prior_record(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        prior = self.snapshot.read_bytes()
        self.ninja_built([b'recompiled object 0', b'recompiled object 1'])
        check_archive = driver.binding.check_archive
        raced = []

        def check_then_race(args, snapshot):
            result = check_archive(args, snapshot)
            if args.snapshot.exists():
                self.lib.write_bytes(archive_bytes(self.rows, [b'raced member 0', b'raced member 1']))
                raced.append(args.snapshot.name)
            return result

        with patch.object(driver.binding, 'check_archive', side_effect=check_then_race):
            with self.assertRaisesRegex(ValueError, 'Archive changed while qualification was being written'):
                self.run_graph()
        self.assertEqual(raced, ['qualified.next.json'])
        self.assertEqual(self.snapshot.read_bytes(), prior)
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())
        self.assertEqual(list(self.snapshot.parent.glob('*.previous-*')), [])

    def test_manual_driver_refuses_a_graph_owned_build(self):
        self.graph_owned()
        self.ninja_built()
        before = self.lib.read_bytes()
        for recompile in (False, True):
            with self.assertRaisesRegex(ValueError, 'Ninja graph'):
                self.run_driver(recompile=recompile)
        self.assertEqual(self.build_calls, 0)
        self.assertEqual(self.lib.read_bytes(), before)
        self.assertFalse(self.snapshot.parent.exists())

    def test_graph_mode_refuses_a_manual_cache_recompile_or_missing_objects(self):
        self.ninja_built()
        with self.assertRaisesRegex(ValueError, 'graph-owned'):
            self.run_graph()
        self.graph_owned()
        with self.assertRaisesRegex(ValueError, 'never recompiles'):
            driver.build_raw(self.root, self.build, recompile=True, graph=True)
        (self.build / self.rows[0]['output']).unlink()
        with self.assertRaisesRegex(ValueError, 'built raw objects'):
            self.run_graph()
        self.assertFalse(self.snapshot.exists())

    def test_graph_tampered_object_refuses_and_leaves_no_record(self):
        self.graph_owned()
        self.ninja_built()
        (self.build / self.rows[0]['output']).write_bytes(b'tampered after the archive link')
        with self.assertRaisesRegex(ValueError, 'Qualified object changed'):
            self.run_graph()
        self.assertFalse(self.snapshot.exists())
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())

    def test_gate_refuses_tampered_object_or_archive_after_graph_qualification(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        proof = json.loads(self.snapshot.read_text())
        obj = self.build / self.rows[1]['output']
        good = obj.read_bytes()
        obj.write_bytes(b'tampered')
        with self.assertRaisesRegex(ValueError, 'Qualified object changed'):
            driver.binding.check_archive(self.gate_args(), proof)
        obj.write_bytes(good)
        self.lib.write_bytes(archive_bytes(self.rows, [b'wrong member', good]))
        with self.assertRaisesRegex(ValueError, 'Archive member'):
            driver.binding.check_archive(self.gate_args(), proof)

    def test_graph_roster_drift_refuses_and_keeps_the_prior_record(self):
        self.graph_owned()
        self.ninja_built()
        self.run_graph()
        prior = self.snapshot.read_bytes()
        qualify = driver.binding.qualify

        def drift_then_qualify(args):
            self.rows[0]['command'] += ' /DDRIFT'
            (self.build / 'compile_commands.json').write_text(json.dumps(self.rows))
            return qualify(args)

        with patch.object(driver.binding, 'qualify', side_effect=drift_then_qualify):
            with self.assertRaisesRegex(ValueError, 'commands'):
                self.run_graph()
        self.assertEqual(self.snapshot.read_bytes(), prior)
        self.assertFalse((self.snapshot.parent / 'qualified.next.json').exists())

    def test_graph_refuses_a_raw_source_that_differs_from_raw_binding(self):
        self.graph_owned()
        self.ninja_built()
        Path(self.rows[0]['file']).write_text('edited after generation')
        with self.assertRaisesRegex(ValueError, 'Canonical raw output mismatch'):
            self.run_graph()
        self.assertFalse(self.snapshot.exists())

    def test_graph_records_a_consistent_hand_edit_declared_loss(self):
        # Declared loss 1, driver half only: an object equal to its archive member is recorded. Ninja recompiles an
        # object whose deps record is stale, so only a backdated object plus a matching archive reaches this state.
        self.graph_owned()
        self.ninja_built([b'hand edited object 0', b'compiled object 1'])
        self.run_graph()
        proof = json.loads(self.snapshot.read_text())
        self.assertEqual(proof['objects'][0]['sha256'], driver.binding.sha(self.build / self.rows[0]['output']))

    def test_cli_refuses_pe_qualify_so_the_edge_is_the_one_writer(self):
        argv = ['verify_baseline_binding.py', 'qualify', '--build', str(self.build), '--raw', str(self.raw),
                '--archive', str(self.lib), '--tools', str(self.root), '--snapshot', str(self.snapshot), '--expected-count', '2']
        with patch.object(sys, 'argv', argv), self.assertRaisesRegex(ValueError, 'written only by'):
            driver.binding.main()
        self.assertFalse(self.snapshot.exists())

    def test_cold_build_qualifies_real_archive_and_forced_header(self):
        result = self.run_driver()
        self.assertEqual(result['objects'], 2)
        proof = json.loads(self.snapshot.read_text())
        self.assertIn(str(self.header), {row['path'] for row in proof['files']})
        self.assertEqual(len(proof['objects']), 2)
        self.assertEqual(self.keep.read_bytes(), b'preserve')

    def test_header_only_ninja_records_keep_primary_source_evidence(self):
        self.fault = 'header_only'
        self.run_driver()
        proof = json.loads(self.snapshot.read_text())
        included = {row['path'] for row in proof['files']}
        self.assertTrue({row['file'] for row in self.rows}.issubset(included))
        self.assertIn(str(self.header), included)

    def test_warm_objects_require_explicit_recompile(self):
        obj = self.build / self.rows[0]['output']
        obj.parent.mkdir(parents=True)
        obj.write_bytes(b'existing object')
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertEqual(obj.read_bytes(), b'existing object')
        self.assertEqual(self.build_calls, 0)

    def test_explicit_recompile_preserves_old_receipt_and_unrelated_data(self):
        self.snapshot.parent.mkdir(parents=True)
        self.snapshot.write_bytes(b'old receipt preserved as history')
        obj = self.build / self.rows[0]['output']
        obj.parent.mkdir(parents=True)
        obj.write_bytes(b'old object')
        self.run_driver(recompile=True)
        history = list(self.snapshot.parent.glob('qualified.json.previous-*'))
        self.assertEqual(len(history), 1)
        self.assertEqual(history[0].read_bytes(), b'old receipt preserved as history')
        self.assertEqual(self.keep.read_bytes(), b'preserve')

    def test_escaping_object_is_rejected_without_touching_it(self):
        outside = self.root / 'sentinel.obj'
        outside.write_bytes(b'keep this')
        self.rows[0]['output'] = '../../sentinel.obj'
        (self.build / 'compile_commands.json').write_text(json.dumps(self.rows))
        with self.assertRaises(ValueError):
            self.run_driver(recompile=True)
        self.assertEqual(outside.read_bytes(), b'keep this')
        self.assertEqual(self.build_calls, 0)

    def test_failed_build_does_not_write_a_qualification(self):
        self.fault = 'build_failed'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_partial_compile_log_is_not_fabricated_into_complete_evidence(self):
        self.fault = 'partial_log'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_missing_compiler_dependency_record_refuses(self):
        self.fault = 'missing_deps'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_stale_compiler_dependency_record_refuses(self):
        self.fault = 'invalid_deps'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_duplicate_compiler_dependency_record_refuses(self):
        self.fault = 'duplicate_deps'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_different_archive_object_is_rejected_by_existing_gate(self):
        self.fault = 'archive_mismatch'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_raw_source_changed_during_build_refuses(self):
        self.fault = 'source_changed'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_failed_refresh_keeps_the_prior_snapshot(self):
        self.snapshot.parent.mkdir(parents=True)
        self.snapshot.write_bytes(b'prior snapshot')
        self.fault = 'build_failed'
        with self.assertRaises(ValueError):
            self.run_driver(recompile=True)
        self.assertEqual(self.snapshot.read_bytes(), b'prior snapshot')

    def test_duplicate_selected_output_refuses_before_recompile(self):
        self.rows[1]['output'] = self.rows[0]['output']
        (self.build / 'compile_commands.json').write_text(json.dumps(self.rows))
        with self.assertRaises(ValueError):
            self.run_driver(recompile=True)
        self.assertEqual(self.build_calls, 0)

    def test_header_tampering_after_collection_is_rejected_by_qualifier(self):
        qualify = driver.binding.qualify

        def tamper_then_qualify(args):
            self.header.write_text('changed after dependency collection')
            return qualify(args)

        with patch.object(driver.binding, 'qualify', side_effect=tamper_then_qualify):
            with self.assertRaises(ValueError):
                self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_foreign_source_cache_refuses_before_build(self):
        cache = self.build / 'CMakeCache.txt'
        text = cache.read_text().replace(f'CMAKE_HOME_DIRECTORY:INTERNAL={self.root}',
                                         f'CMAKE_HOME_DIRECTORY:INTERNAL={self.root / "other"}')
        cache.write_text(text)
        with self.assertRaises(ValueError):
            self.run_driver(recompile=True)
        self.assertEqual(self.build_calls, 0)

    def test_non_forced_system_header_change_during_build_refuses(self):
        self.fault = 'system_header_changed'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_post_build_dependency_without_prebuild_hash_refuses(self):
        self.fault = 'unseen_dependency'
        with self.assertRaises(ValueError):
            self.run_driver()
        self.assertFalse(self.snapshot.exists())

    def test_reparse_build_root_is_rejected_before_resolution(self):
        alias = self.root / 'aliased-build'
        alias.mkdir()
        (alias / 'CMakeCache.txt').write_bytes((self.build / 'CMakeCache.txt').read_bytes())
        (alias / 'compile_commands.json').write_bytes((self.build / 'compile_commands.json').read_bytes())
        original = Path.lstat

        def aliased_lstat(path):
            result = original(path)
            if path == alias:
                from types import SimpleNamespace
                return SimpleNamespace(st_mode=result.st_mode, st_file_attributes=0x400)
            return result

        with patch.object(Path, 'lstat', aliased_lstat):
            with self.assertRaisesRegex(ValueError, 'Aliased'):
                driver.build_raw(self.root, alias, recompile=True)
        self.assertEqual(self.build_calls, 0)


if __name__ == '__main__':
    unittest.main()
