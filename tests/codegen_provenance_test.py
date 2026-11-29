"""Disposable checks for generation and SDL provenance gates."""
import json
from pathlib import Path
import sys
import tempfile
import types
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import codegen_provenance as provenance
from render_wrapper_contract import ORDINARY_ACTOR_BUNDLE


class InjectedVerifierFailure(Exception):
    """Sentinel raised by the spy; deliberately not a ValueError."""


class ImageVerifierSpy:
    """Records calls to the ELF/image verifier, only inside an explicit with-block."""

    def __init__(self, failure=None):
        self.calls = []
        self.failure = failure

    def verify(self, *args, **kwargs):
        self.calls.append((args, kwargs))
        if self.failure is not None:
            raise self.failure

    def installed(self):
        module = types.ModuleType('verify_render_wrapper_image')
        module.verify = self.verify
        return mock.patch.dict(sys.modules, {'verify_render_wrapper_image': module})


def write_synthetic_required_outputs(directory):
    """Write dummy stand-ins for every provenance.REQUIRED_OUTPUTS member under directory.

    These are synthetic receipt-service fixtures only: not an accepted render layout, restoration include, module
    semantic record or ELF/image product. ImageVerifierSpy replaces the real strict verifier in these isolated
    tests, so nothing here qualifies an image."""
    for name in provenance.REQUIRED_OUTPUTS:
        path = Path(directory) / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(f'synthetic {name}\n')


class ProvenanceTests(unittest.TestCase):
    def test_receipt_rejects_input_output_and_file_set_drift(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'tools').mkdir()
            (root / 'generated').mkdir()
            source = root / 'tools/instrument_continuous.py'
            source.write_text('original')
            output = root / 'generated/funcs_0.c'
            output.write_text('generated')
            write_synthetic_required_outputs(root / 'generated')
            restorations = root / 'generated/original_replacements.inc'
            synthetic_restorations = restorations.read_text()
            written = provenance.write_receipt(root, [source], {'generation': 'fixture'})
            spy = ImageVerifierSpy()
            with spy.installed():
                returned = provenance.validate(root, required_inputs=['tools/instrument_continuous.py'])
                self.assertEqual(spy.calls, [((root.resolve() / 'generated',),
                                              {'receipt': written, 'bundle': ORDINARY_ACTOR_BUNDLE})])
                self.assertIs(spy.calls[0][1]['receipt'], returned)
                source.write_text('changed')
                with self.assertRaisesRegex(ValueError, 'input'):
                    provenance.validate(root, required_inputs=['tools/instrument_continuous.py'])
                source.write_text('original')
                output.write_text('changed')
                with self.assertRaisesRegex(ValueError, 'output'):
                    provenance.validate(root, required_inputs=['tools/instrument_continuous.py'])
                output.write_text('generated')
                restorations.write_text('changed synthetic restorations')
                with self.assertRaisesRegex(ValueError, 'output'):
                    provenance.validate(root, required_inputs=['tools/instrument_continuous.py'])
                restorations.write_text(synthetic_restorations)
                (root / 'generated/extra.c').write_text('extra')
                with self.assertRaisesRegex(ValueError, 'output'):
                    provenance.validate(root, required_inputs=['tools/instrument_continuous.py'])
            self.assertEqual(len(spy.calls), 1)

    def test_missing_receipt_required_output_and_required_input_fail(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            spy = ImageVerifierSpy()
            with spy.installed():
                with self.assertRaises(ValueError):
                    provenance.validate(root)
                (root / 'generated').mkdir()
                with self.assertRaisesRegex(ValueError, 'required outputs'):
                    provenance.write_receipt(root, [], {'generation': 'fixture'})
                write_synthetic_required_outputs(root / 'generated')
                (root / 'generated/original_replacements.inc').unlink()
                with self.assertRaisesRegex(ValueError, r'required outputs.*original_replacements\.inc'):
                    provenance.write_receipt(root, [], {'generation': 'fixture'})
                self.assertFalse((root / 'generated' / provenance.RECEIPT).exists())
                write_synthetic_required_outputs(root / 'generated')
                provenance.write_receipt(root, [], {'generation': 'fixture'})
                with self.assertRaisesRegex(ValueError, 'required input'):
                    provenance.validate(root)
            self.assertEqual(spy.calls, [])

    def test_full_validation_binds_ordinary_image_verifier_to_directory_and_fresh_receipt(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            required = ['tools/instrument_continuous.py']
            source = root / required[0]
            source.parent.mkdir()
            source.write_text('original')
            directory = root / '.codegen' / 'candidate' / 'generated'
            directory.mkdir(parents=True)
            output = directory / 'funcs_0.c'
            output.write_text('code')
            receipt_path = directory / provenance.RECEIPT
            spy = ImageVerifierSpy()
            with spy.installed():
                with self.assertRaisesRegex(ValueError, 'required outputs'):
                    provenance.write_receipt(root, [source], {'generation': 'no outputs'}, generated_dir=directory)
                self.assertFalse(receipt_path.exists())
                write_synthetic_required_outputs(directory)
                for name in provenance.REQUIRED_OUTPUTS:
                    refusal = 'rendering layout' if name == 'render_layout.h' else 'required generated outputs'
                    provenance.write_receipt(root, [source], {'generation': 'unauthenticated'}, generated_dir=directory)
                    unauthenticated = json.loads(receipt_path.read_text())
                    del unauthenticated['outputs'][name]
                    receipt_path.write_text(json.dumps(unauthenticated))
                    for replay in (False, True):
                        with self.subTest(output=name, replay=replay):
                            with self.assertRaisesRegex(ValueError, refusal):
                                provenance.validate(root, required_inputs=required, replay=replay,
                                                    generated_dir=directory)
                            self.assertEqual(spy.calls, [])
                first = provenance.write_receipt(root, [source], {'generation': 'first'}, generated_dir=directory)
                returned = provenance.validate(root, required_inputs=required, generated_dir=directory)
                self.assertEqual(spy.calls, [((directory,), {'receipt': first, 'bundle': ORDINARY_ACTOR_BUNDLE})])
                self.assertIs(spy.calls[0][1]['receipt'], returned)
                output.write_text('regenerated code')
                second = provenance.write_receipt(root, [source], {'generation': 'second'}, generated_dir=directory)
                self.assertNotEqual(first, second)
                returned = provenance.validate(root, required_inputs=required, generated_dir=directory)
                self.assertEqual(spy.calls[1], ((directory,), {'receipt': second, 'bundle': ORDINARY_ACTOR_BUNDLE}))
                self.assertIs(spy.calls[1][1]['receipt'], returned)
                self.assertEqual(returned, json.loads(receipt_path.read_text()))
                sentinel = InjectedVerifierFailure('injected image verifier failure')
                spy.failure = sentinel
                with self.assertRaises(InjectedVerifierFailure) as raised:
                    provenance.validate(root, required_inputs=required, generated_dir=directory)
                self.assertIs(raised.exception, sentinel)
                self.assertEqual(spy.calls[2], ((directory,), {'receipt': second, 'bundle': ORDINARY_ACTOR_BUNDLE}))
            self.assertEqual(len(spy.calls), 3)

    def test_sdl_pin_and_explicit_exact_override(self):
        with tempfile.TemporaryDirectory() as temp:
            dll = Path(temp) / 'SDL2.dll'
            dll.write_bytes(b'pinned')
            pinned = provenance.sha(dll)
            provenance.validate_sdl(dll, pinned)
            dll.write_bytes(b'observer')
            with self.assertRaises(ValueError):
                provenance.validate_sdl(dll, pinned)
            provenance.validate_sdl(dll, pinned, provenance.sha(dll))
            with self.assertRaises(ValueError):
                provenance.validate_sdl(dll, pinned, '0' * 64)

    def test_build_receipt_binds_executable_and_generation(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'generated').mkdir()
            inputs = []
            for name in provenance.REQUIRED_INPUTS:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(name)
                inputs.append(path)
            (root / 'generated/funcs_0.c').write_text('code')
            write_synthetic_required_outputs(root / 'generated')
            written = provenance.write_receipt(root, inputs, {'generation': 'fixture'})
            executable = root / 'game.exe'
            executable.write_bytes(b'executable')
            receipt = {'schema': 1, 'executable_sha256': provenance.sha(executable),
                       'codegen_receipt_sha256': provenance.sha(root / 'generated' / provenance.RECEIPT)}
            (root / 'codegen-build-receipt.json').write_text(json.dumps(receipt))
            spy = ImageVerifierSpy()
            with spy.installed():
                provenance.validate_build(root, executable)
                executable.write_bytes(b'other executable')
                with self.assertRaisesRegex(ValueError, 'mismatch'):
                    provenance.validate_build(root, executable)
            expected_call = ((root.resolve() / 'generated',), {'receipt': written, 'bundle': ORDINARY_ACTOR_BUNDLE})
            self.assertEqual(spy.calls, [expected_call, expected_call])

    def test_replay_allows_hook_change_but_not_preparation_or_metadata_change(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'generated').mkdir()
            inputs = []
            for name in provenance.REQUIRED_INPUTS:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(name)
                inputs.append(path)
            metadata = root / 'generated/core1_metadata.hpp'
            metadata.write_text('metadata')
            write_synthetic_required_outputs(root / 'generated')
            restorations = root / 'generated/original_replacements.inc'
            synthetic_restorations = restorations.read_text()
            provenance.write_receipt(root, inputs, {'generation': 'fixture'})
            spy = ImageVerifierSpy()
            with spy.installed():
                (root / 'tools/instrument_continuous.py').write_text('new hooks')
                provenance.validate(root, replay=True)
                metadata.write_text('changed metadata')
                with self.assertRaisesRegex(ValueError, 'output'):
                    provenance.validate(root, replay=True)
                metadata.write_text('metadata')
                restorations.write_text('changed synthetic restorations')
                with self.assertRaisesRegex(ValueError, 'output'):
                    provenance.validate(root, replay=True)
                restorations.write_text(synthetic_restorations)
                (root / 'config/selected.syms.toml').write_text('changed config')
                with self.assertRaisesRegex(ValueError, 'input'):
                    provenance.validate(root, replay=True)
            self.assertEqual(spy.calls, [])


if __name__ == '__main__':
    unittest.main()
