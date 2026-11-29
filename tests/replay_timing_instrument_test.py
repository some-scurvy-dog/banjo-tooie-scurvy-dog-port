"""Pinned source seams for replay-local scheduler pacing."""
import importlib.util
import ast
import re
import unittest
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('instrument', APP / 'tools/instrument_continuous.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


def function(name):
    for path in (APP / 'generated').glob('*.c'):
        match = re.search(rf'RECOMP_FUNC void {name}\([^\n]*\n.*?^;}}\n', path.read_text(), re.S | re.M)
        if match:
            return match[0]
    raise AssertionError(f'missing generated function {name}')


class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = '#include "funcs.h"\n' + function('func_8001608C') + function('func_800151BC')

    def test_canonical_tuples(self):
        source = (APP / 'tools/prepare_codegen.py').read_text()
        declarations = next(ast.literal_eval(node.value) for node in ast.walk(ast.parse(source))
                            if isinstance(node, ast.AugAssign) and isinstance(node.value, ast.List)
                            and 'tooie_replay_timing_begin_record' in ast.get_source_segment(source, node))
        self.assertEqual(tuple(declarations), m._REPLAY_TIMING_HOOKS)

    def test_emitted_sites_and_order(self):
        self.assertEqual(m.verify_replay_timing_hooks(self.source), 4)
        body = function('func_8001608C')
        self.assertLess(body.index('tooie_continuous_poll'), body.index('tooie_replay_timing_begin_record'))
        self.assertLess(body.index('uint64_t hi'), body.index('tooie_replay_timing_begin_record'))
        self.assertIn('    after_3:\n    tooie_replay_timing_record_divisor', body)
        self.assertLess(body.index('tooie_overlay_callsite_pop();'), body.index('tooie_replay_timing_record_divisor'))

    def test_duplicate_and_wrong_owner_or_pc_refuse(self):
        self.assertEqual(m.verify_replay_timing_hooks(self.source), 4)
        hook = '    tooie_replay_timing_begin_record();\n'
        for changed in (self.source + hook, self.source.replace(hook, ''),
                        self.source.replace('0x800160F8:', '0x800160FC:'),
                        self.source.replace('after_3:', 'after_other:'),
                        self.source.replace('func_8001608C(', 'wrong_owner(')):
            with self.subTest(changed=changed[-80:]), self.assertRaises(ValueError):
                m.verify_replay_timing_hooks(changed)

    def test_game_delta_samples_after_replay_controller(self):
        source = '#include "funcs.h"\n' + function('func_800123F4')
        call = '    tooie_game_delta_observed((uint32_t)MEM_W(0, (gpr)(int32_t)0x8012C760U));\n'
        self.assertEqual(m.verify_game_delta_observer(source), 1)
        self.assertIn('func_8001608C(rdram, ctx);\n        goto after_4;\n    // 0x8001245C: nop\n\n    after_4:\n    tooie_game_delta_observed', source)
        self.assertNotIn('after_3:\n    tooie_game_delta_observed', source)
        self.assertIn('    after_4:\n' + call + '    // 0x80012460:', source)
        preparation = (APP / 'tools/prepare_codegen.py').read_text()
        declaration = next(ast.literal_eval(node.args[0]) for node in ast.walk(ast.parse(preparation))
                           if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute)
                           and node.func.attr == 'append' and 'tooie_game_delta_observed' in ast.get_source_segment(preparation, node))
        self.assertEqual(declaration, ('func_800123F4', 0x80012460, call.strip()))
        for changed in (source.replace(call, ''), source + call,
                        source + '    tooie_game_delta_observed(0);\n',
                        source.replace('func_800123F4(', 'wrong_owner('),
                        source.replace('0x80012460:', '0x80012464:'),
                        source.replace('goto after_4;', 'goto after_other;'),
                        source.replace('after_4:', 'after_other:'),
                        'extern void tooie_game_delta_observed(uint32_t);\n' + source):
            with self.subTest(changed=changed[-80:]), self.assertRaises(ValueError):
                m.verify_game_delta_observer(changed)


if __name__ == '__main__':
    unittest.main(verbosity=2)
