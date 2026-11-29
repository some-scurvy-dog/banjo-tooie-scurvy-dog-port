"""One game-side Flap Flip replacement; no native imports or mutable storage."""
import hashlib
import json
from elftools.elf.elffile import ELFFile
from prepare_cpu625 import facts
import guest_build_inputs

BODY = 'bsbflip_update'
IMPORTS = set('baanim_getAnimCtrlPtr anctrl_isAt anctrl_getPlaybackType anctrl_getIndex '
    'func_8009DF94 func_80800064_bsbflip func_80800000_bsbflip anctrl_isStopped '
    'bainput_should_beak_bust func_8008DA24 func_8008E260 bakey_released '
    'player_isStable func_800A01F8 player_inWater bs_setState'.split())
FRAME_RECORDED = 40  # Historical frame of the reviewed object: provenance only (frame_equal_recorded), never a gate.
IMAGE_SHA256 = '290755f1ecd95da325877c5dab99ed807c8bc373db04ec1c8a3a85fc633f6aaf'


def compile_owner(root, out, run, flags, win):
    # B2: guest_build_inputs owns this role's source, object, log, -fno-jump-tables and declared A7 src root.
    row = guest_build_inputs.camera_row(root, out, guest_build_inputs.FLAP_FLIP_LANDING_ROLE, flags, win)
    obj = row.object
    command = list(row.argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    record = facts(obj)
    (out / 'FLAP_FLIP_OBJECT_UNQUALIFIED.json').write_text(json.dumps(record, indent=2)+'\n')
    with obj.open('rb') as stream:
        elf = ELFFile(stream)
        assert elf.elfclass == 32 and not elf.little_endian and elf['e_machine'] == 'EM_MIPS'
        assert elf['e_flags'] & 0xF000F020 == 0x10001000, 'MIPS-II o32 ABI'
    assert record['definitions'] == [BODY]
    assert set(record['imports']) == IMPORTS
    assert set(record['allocated_sections']) == {'.recomp_patch', '.reginfo', '.MIPS.abiflags'}
    # The current object's measured frame in the supported positive 8-aligned o32 form.
    assert set(record['frames']) == {BODY} and record['frames'][BODY] > 0 and record['frames'][BODY] % 8 == 0, record['frames']
    record['frame_equal_recorded'] = record['frames'][BODY] == FRAME_RECORDED
    assert all(r['kind'] in ((2,) if r['section'] == '.pdr' else (4,5,6)) for r in record['relocations'])
    record['compile_argv'] = [str(x) for x in command]
    record['inputs'] = row.input_hashes()
    recipe = root/'tools/baseline/prepare_flap_flip.py'
    record['inputs'][str(recipe)] = hashlib.sha256(recipe.read_bytes()).hexdigest()
    record['compiled'] = result['compiled']
    record['dependencies'] = [str(path) for path in result['dependencies']]
    return record
