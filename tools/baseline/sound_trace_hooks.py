"""Retired F4 audio-trace hooks (E-C6): history only; no route installs them.

RETIRED_HOOKS, in order: (original function, PC the former call sat before, retired native thunk). The thunks, the
native sound_trace ring and the report audio domain are deleted. verify_absent keeps their absence exact on every
selected raw body; the changed-owner audit proves each former owner's raw row equal to its reference.
"""
import re

RETIRED_HOOKS = (
    ('bsbflip_init', 0x808003D4, 'baseline_trace_flip_init'),
    ('func_80800064_bsbflip', 0x80800064, 'baseline_trace_flip_substate'),
    ('func_8009FE58', 0x8009FE58, 'baseline_trace_landing'),
    ('func_800C301C', 0x800C301C, 'baseline_trace_sound_id'),
    ('func_800C3BDC', 0x800C3BDC, 'baseline_trace_sound_start'),
    ('func_800C1D80', 0x800C1D80, 'baseline_trace_sound_submit'),
    ('func_800C3CE8', 0x800C3CE8, 'baseline_trace_sound_stop'),
)


def verify_absent(rows, bodies):
    """rows: the selected raw rows the audit compares; bodies: every emitted selected raw body. Explicit raises, so
    python -O cannot disable the check."""
    if len(RETIRED_HOOKS) != 7 or len({name for _, _, name in RETIRED_HOOKS}) != 7:
        raise ValueError('E-C6: frozen retired audio-trace inventory')
    for function, pc, _ in RETIRED_HOOKS:
        if function not in rows:
            raise ValueError(f'E-C6: retired audio-trace owner has no raw row: {function}')
        if '    // 0x%08X:' % pc not in rows[function]:
            raise ValueError(f'E-C6: original instruction at the retired seam is missing: {function} 0x{pc:08X}')
    for function, body in bodies.items():
        for _, _, name in RETIRED_HOOKS:
            if re.search(r'\b' + name + r'\s*\(', body):
                raise ValueError(f'E-C6: retired audio-trace thunk {name} emitted in {function}')
