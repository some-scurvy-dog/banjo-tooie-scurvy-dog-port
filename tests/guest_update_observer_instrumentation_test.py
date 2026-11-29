from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
import instrument_continuous as instrument

anchor = 'RECOMP_FUNC void func_800A73F4('
source = next(text for path in (root / 'generated').glob('*.c')
              if anchor in (text := path.read_text(encoding='utf-8')))
call = '    tooie_guest_update_observed(MEM_H(0, (gpr)(int32_t)0x80127634U) != 0);\n'
assert instrument.verify_guest_update_observer(source) == 1
for changed in (source.replace(call, ''), source + call,
                source + '    tooie_guest_update_observed(0);\n',
                source.replace('func_800A73F4(', 'wrong_owner('),
                source.replace('// 0x800A73F4:', '// 0x800A73F8:'),
                source.replace(call, '').replace('    int c1cs = 0;\n', call + '    int c1cs = 0;\n'),
                source.replace('tooie_continuous_poll(rdram, ctx, 0x800A73F4u);', 'missing_poll();'),
                'extern void tooie_guest_update_observed(int wait_bypassed);\n' + source):
    try:
        instrument.verify_guest_update_observer(changed)
    except ValueError:
        continue
    raise AssertionError('Invalid guest-update hook accepted')
