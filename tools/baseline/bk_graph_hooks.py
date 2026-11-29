"""BK pipeline graph hooks: retired history only.

The guest model operation owns DE498, and the guest model_geometry.c unit (nested in prepare_bk_model.py, automatic
with the BK pipeline) owns the sibling dispatcher DE2A4, the three billboards and the type-12 selector. Those owners
call their BK helpers lexically, so no graph row is installed: the four former DE498 rows and the thirteen
billboard/selector rows are recorded verbatim in RETIRED_HOOKS so their absence stays exact on every route. The
former bbox/sphere predicate and graph-LOD seams are retired bk_pipeline_hooks history (RETIRED_CULL_HOOKS): the guest
model_cull_lod.c owners call their BK helpers lexically.
"""
import re

HOOKS = []
assert not any(f == 'func_800DE498' for f, _, _ in HOOKS)
# Retired DE498 rows (never installed): segment publication, executed dbanim capture and bit40 root join.
RETIRED_HOOKS = [
    ('func_800DE498', 0x800DE8C8, 'baseline_bk_skin_segment'),
    ('func_800DE498', 0x800DEEE4, 'baseline_bk_skin_capture_a'),
    ('func_800DE498', 0x800DEEF8, 'baseline_bk_skin_capture_b'),
    ('func_800DE498', 0x800DF238, 'baseline_bk_root_join'),
]
# Retired graph rows (model geometry), verbatim from the former active list.
RETIRED_HOOKS += [
    # Billboard table0/1/2: entry (BK func_803384A8 offset++), after push+Mtx advance, after pop.
    ('func_800DC634', 0x800DC634, 'baseline_bk_billboard_entry'),
    ('func_800DC634', 0x800DC6F8, 'baseline_bk_billboard_begin'),
    ('func_800DC634', 0x800DC72C, 'baseline_bk_billboard_end'),
    ('func_800DC740', 0x800DC740, 'baseline_bk_billboard_entry'),
    ('func_800DC740', 0x800DC804, 'baseline_bk_billboard_begin'),
    ('func_800DC740', 0x800DC838, 'baseline_bk_billboard_end'),
    ('func_800DC84C', 0x800DC84C, 'baseline_bk_billboard_entry'),
    ('func_800DC84C', 0x800DC910, 'baseline_bk_billboard_begin'),
    ('func_800DC84C', 0x800DC944, 'baseline_bk_billboard_end'),
    # Type-12 selector: after the prologue saves, before each executed child DE2A4 JAL (single DD5DC,
    # bitmask DD614; their delay-slot ADDUs have not run) and the universal join DD63C of every path.
    ('func_800DD56C', 0x800DD58C, 'baseline_bk_selector_begin'),
    ('func_800DD56C', 0x800DD5DC, 'baseline_bk_selector_single'),
    ('func_800DD56C', 0x800DD614, 'baseline_bk_selector_mask'),
    ('func_800DD56C', 0x800DD63C, 'baseline_bk_selector_end'),
]


def add_hooks(hooks, selected):
    assert type(selected) is bool
    if not selected:
        return
    for func, pc, name in HOOKS:
        assert not any(h['func'] == func and h.get('before_vram') == pc for h in hooks), (func, hex(pc))
        hooks.append(dict(func=func, before_vram=pc, text=name + '(rdram, ctx);'))


def strip_and_verify(after, selected):
    """Every retired row stays absent on both routes; any active row (none now) is the exact inverse at its PC."""
    assert type(selected) is bool
    for func, pc, name in RETIRED_HOOKS:
        assert ('    ' + name + '(rdram, ctx);\n') not in after.get(func, ''), ('retired graph row revived', func, hex(pc))
    for func, pc, name in HOOKS:
        call = '    ' + name + '(rdram, ctx);\n'
        assert after[func].count(call) == int(selected), (func, name)
        if selected:
            assert re.search(re.escape(call) + r'(?:    \w+\(rdram, ctx\);\n)*' + re.escape('    // 0x%08X:' % pc), after[func]), (func, hex(pc))
            after[func] = after[func].replace(call, '')
    return after
