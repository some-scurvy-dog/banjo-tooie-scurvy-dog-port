"""BK pipeline retired hook inventory: no active row and no install or strip API.

Each record below is a former native BK hook row, kept only as proof of its retirement; none is a callback or is
installed on any route. The original rows of these functions stay ordinary in the separate raw checks.

- RETIRED_HOOKS: A7840 belongs to the guest frame operation (E) and DE498 to the guest model operation, which makes its
  root/graph/skin/projection calls itself. The optional native per-root CPU/provenance collector, its DE498 caller
  witness and the six diagnostic world-producer origin witnesses retired with that frame (a real loss of that
  collection). PRE keeps BFE6C/BFE78 and the original DE448 calls at the origin sites run unchanged.
- RETIRED_CULL_HOOKS: the guest model_cull_lod.c owners (nested in prepare_bk_model.py, automatic with the model) keep
  every original transform, distance and predicate call and call their BK helpers lexically.
- RETIRED_PLAYER_HOOKS and RETIRED_ATTACHMENT_HOOKS: the guest player_model_patches.c owners (nested with the model)
  replace func_80093F30, func_800941C8, func_80093FD4, func_800942D0, func_80094070 and func_80092444 whole and call
  the player-tier helpers and the sequential backpack attachment bracket lexically, so these six rows and their native
  caller-scope token and clones retired together.

PCs are execution-facts47 bindings; the attachment PCs are execution-facts24 Q-C1.
"""
# Retired diagnostic witness rows, recorded only so their absence stays exact; never installed. The six origin
# witnesses had no consumer once the native root collector retired; the DE498 entry and DF0B0/DF234 rows read
# the original frame the guest model operation replaces.
RETIRED_HOOKS = [
    ('func_800BE7F8', 0x800BE90C, 'baseline_bk_origin_slot_begin'),
    ('func_800BE7F8', 0x800BE914, 'baseline_bk_origin_slot_end'),
    ('func_800BFAD0', 0x800BFB40, 'baseline_bk_origin_resolved_begin'),
    ('func_800BFAD0', 0x800BFB48, 'baseline_bk_origin_resolved_end'),
    ('func_800BFD6C', 0x800BFE70, 'baseline_bk_origin_background_begin'),
    ('func_800BFD6C', 0x800BFE78, 'baseline_bk_origin_background_end'),
    ('func_800DE498', 0x800DE498, 'baseline_bk_de498_entry'),
    ('func_800DE498', 0x800DF0B0, 'baseline_bk_root_begin'),
    ('func_800DE498', 0x800DF234, 'baseline_bk_root_end'),
]
# Retired graph LOD and box/sphere cull rows (E37), verbatim from the former active list and never installed: recorded only
# so their absence stays exact on every route. The eight complete guest owners in patches/model_cull_lod.c keep every
# original transform, distance and predicate call and then call tooie_bk_lod_distance / tooie_bk_bbox_visible themselves.
# The six predicate rows are five source/object helper sites there (func_800DDDC4's two equivalent routes share one tail);
# each runtime path still runs exactly one helper after its original predicate. The installed-seam verifier retired too.
RETIRED_CULL_HOOKS = [
    # BK GeoCmdD bbox and the geo-wide sphere predicate seams (after the original JAL and its delay slot).
    ('func_800DDC28', 0x800DDCEC, 'baseline_bk_bbox_visible'),
    ('func_800DDD14', 0x800DDD98, 'baseline_bk_bbox_visible'),
    ('func_800DDDC4', 0x800DDE38, 'baseline_bk_bbox_visible'),
    ('func_800DDDC4', 0x800DDEE0, 'baseline_bk_bbox_visible'),
    ('func_800DDF14', 0x800DDF6C, 'baseline_bk_bbox_visible'),
    ('func_800DDFA0', 0x800DE008, 'baseline_bk_bbox_visible'),
    # BK lod_patches GeoCmd8 post-distance-return seams.
    ('func_800DD214', 0x800DD294, 'baseline_bk_lod_distance'),
    ('func_800DD2E8', 0x800DD328, 'baseline_bk_lod_distance'),
    ('func_800DD37C', 0x800DD3BC, 'baseline_bk_lod_distance'),
]
# Retired whole-player resource-tier rows (the former active HOOKS), verbatim and never installed. The guest
# func_80094070 applies tooie_bk_player_lod_distance to EEAD4's exact result bits after the original resource/timer
# gate; the guest func_80093FD4 applies tooie_bk_player_lod_tier only at its map-tier func_80093F30 call.
RETIRED_PLAYER_HOOKS = [
    ('func_80094070', 0x800940B8, 'baseline_bk_player_lod_distance'),
    ('func_80093FD4', 0x80094038, 'baseline_bk_player_lod_initial_begin'),
    ('func_80093F30', 0x80093F30, 'baseline_bk_player_lod_initial'),
    ('func_80093FD4', 0x80094040, 'baseline_bk_player_lod_initial_end'),
]
# Retired func_80092444 backpack attachment rows (the former bk_attach_hooks.HOOKS: JAL 92710 to ckpack entry3, return
# 92718), verbatim and never installed. The guest func_80092444 brackets _babackpack_entrypoint_3 with
# tooie_bk_attachment_begin/end itself.
RETIRED_ATTACHMENT_HOOKS = [
    ('func_80092444', 0x80092710, 'baseline_bk_attachment_begin'),
    ('func_80092444', 0x80092718, 'baseline_bk_attachment_end'),
]
