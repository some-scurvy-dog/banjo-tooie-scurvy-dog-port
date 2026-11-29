import importlib.util
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    'instrument_continuous', ROOT / 'tools' / 'instrument_continuous.py')
INSTRUMENT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(INSTRUMENT)


def body(name, extra=''):
    return (f'RECOMP_FUNC void {name}(uint8_t* rdram, recomp_context* ctx) {{\n'
            '    uint64_t hi = 0, lo = 0, result = 0;\n' + extra +
            '    return;\n;}\n')


OWNERS = body('func_80017404') + body('func_800FB968')


class MusicVolumeCompositionTest(unittest.TestCase):
    """Synthetic source-admission coverage only. Guest music behaviour is proven by the separate actual
    compiled-owner fixture, never by these strings."""

    def compose(self, files):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        for name, text in files.items():
            (Path(directory.name) / name).write_text('#include "funcs.h"\n' + text)
        return directory.name

    def test_admits_both_whole_owners_in_heap_patch(self):
        directory = self.compose({'heap_patch.c': OWNERS, 'funcs_0.c': body('func_80017330')})
        self.assertEqual(INSTRUMENT.verify_ordinary_music_composition(directory), 2)

    def test_refuses_duplicate_owner(self):
        directory = self.compose({'heap_patch.c': OWNERS + body('func_80017404')})
        with self.assertRaisesRegex(ValueError, 'owner closure changed'):
            INSTRUMENT.verify_ordinary_music_composition(directory)

    def test_refuses_missing_owner(self):
        directory = self.compose({'heap_patch.c': body('func_80017404')})
        with self.assertRaisesRegex(ValueError, 'owner closure changed'):
            INSTRUMENT.verify_ordinary_music_composition(directory)

    def test_refuses_owner_in_wrong_source(self):
        moved = self.compose({'heap_patch.c': body('func_80017404'), 'funcs_3.c': body('func_800FB968')})
        with self.assertRaisesRegex(ValueError, 'owner closure changed'):
            INSTRUMENT.verify_ordinary_music_composition(moved)
        surviving = self.compose({'heap_patch.c': OWNERS, 'funcs_3.c': body('func_800FB968')})
        with self.assertRaisesRegex(ValueError, 'owner closure changed'):
            INSTRUMENT.verify_ordinary_music_composition(surviving)

    def test_refuses_stale_native_hook(self):
        for token in ('    tooie_music_volume_tick(rdram, ctx);\n', '    tooie_music_volume_apply(rdram, ctx);\n'):
            directory = self.compose({'heap_patch.c': OWNERS, 'funcs_1.c': body('func_80017330', token)})
            with self.assertRaisesRegex(ValueError, 'retired native music-volume hook'):
                INSTRUMENT.verify_ordinary_music_composition(directory)
        self.assertIsNone(INSTRUMENT.RETIRED_MUSIC_VOLUME_HOOKS.search('tooie_music_volume_applied'))

    def test_retired_writer_refuses(self):
        for source in ('#include "funcs.h"\n' + OWNERS, '#include "funcs.h"\n' + body('func_80017330')):
            with self.assertRaisesRegex(ValueError, 'retired'):
                INSTRUMENT.apply_music_volume_hooks(source, 'fixture')


if __name__ == '__main__':
    unittest.main()
