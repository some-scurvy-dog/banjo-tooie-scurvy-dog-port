"""BK shadow producer retired hook inventory: no active row and no install or strip API.

Each record below is a former native transport row of the BK shadow producer scope, kept only as proof of its
retirement; none is a callback. The selected BK route installs none of the sixteen. The first twelve (BK-only
producer/light rows) are installed on no route. The last four stay the non-BK route's own compositor transports (see
the last paragraph). The guest patches/shadow_producer.c owners (nested in prepare_bk_model.py, automatic with the
model) replace func_800A5DB0, func_800A5EC4, func_800A6250, func_800A69F0, func_800A6B24, func_800C8A98,
func_800C90AC, func_800C90D0 and func_800C90F4 whole and call the BK shadow scope and compositor helpers lexically.
Their original raw rows stay ordinary, present and unignored; prepare_bk_model.shadow_raw_evidence proves them clean
against this inventory (its SHADOW_RETIRED_HOOKS, same order).

RETIRED_HOOKS, in order (each former call sat before the instruction at its PC; none is a delay slot):
- twelve BK producer/light rows (execution-facts53 2-3, execution-facts54, execution-facts55):
  A6B24 A6CF0/A6D60  local-light (handle in s0) and fallback routes, before the A69F0 JAL
  A6250 A6664/A666C  body DE448 bracket (A6668 delay stores the model; A666C the return continuation)
  A6250 A66BC/A66C4  attachment DE448 bracket (A66C0 delay stores the model); A66C4 is both the return continuation
                     and the A6674 skip target, so the former end followed the one L_800A66C4 join label (two
                     predecessors)
  A5DB0 A5EA8/A5EB0  blob DE448 bracket (A5EAC delay stores the model), receiver s0
  C8A98 C8B78        the allocator's single return epilogue (reuse and append): the returned handle in r2, loaded at
                     C8B74, original sp not yet restored; a positive returned handle is the light event
  C90AC/C90D0/C90F4  at function entry: light vector init, free, and the loader's free+init (overlay entry2) that
                     bypasses the two wrappers
- then four shadow compositor transports, retired in the BK selection only: A6250 A69D4 full frame, A6250 A69DC
  completion, A5EC4 A5F84/A6180 mode scope. Non-BK keeps them among its eight shadow-fix rows (prepare_camera_bridge.py).
"""
RETIRED_HOOKS = [
    ('func_800A6B24', 0x800A6CF0, 'baseline_bk_shadow_route_local'),
    ('func_800A6B24', 0x800A6D60, 'baseline_bk_shadow_route_fallback'),
    ('func_800A6250', 0x800A6664, 'baseline_bk_shadow_body_begin'),
    ('func_800A6250', 0x800A666C, 'baseline_bk_shadow_body_end'),
    ('func_800A6250', 0x800A66BC, 'baseline_bk_shadow_attachment_begin'),
    ('func_800A6250', 0x800A66C4, 'baseline_bk_shadow_attachment_end'),
    ('func_800A5DB0', 0x800A5EA8, 'baseline_bk_shadow_blob_begin'),
    ('func_800A5DB0', 0x800A5EB0, 'baseline_bk_shadow_blob_end'),
    ('func_800C8A98', 0x800C8B78, 'baseline_bk_shadow_light_born'),
    ('func_800C90AC', 0x800C90AC, 'baseline_bk_shadow_light_reset'),
    ('func_800C90D0', 0x800C90D0, 'baseline_bk_shadow_light_reset'),
    ('func_800C90F4', 0x800C90F4, 'baseline_bk_shadow_light_reset'),
    ('func_800A6250', 0x800A69D4, 'baseline_shadow_fullframe'),
    ('func_800A6250', 0x800A69DC, 'baseline_shadow_complete'),
    ('func_800A5EC4', 0x800A5F84, 'baseline_shadow_mode_begin'),
    ('func_800A5EC4', 0x800A6180, 'baseline_shadow_mode_end'),
]
