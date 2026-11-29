"""Model operation (BK only): the owned model_patches unit, its nested geometry, sort and cull/LOD components and their
finite checks.

patches/model_patches.c and patches/model_layout.h (accepted bytes, installed unchanged) define the complete
replacement func_800DE498 in .recomp_force_patch and its measured noinline source statics in .text
(the bit40 projection decision and its predicates). The unit adds no state. A bounded compiler literal
pool (.rodata*) is placed in .tooie_model_literals.

patches/model_geometry.c and patches/model_geometry.h (accepted bytes, installed unchanged) are the nested geometry
component: five complete replacements in .recomp_force_patch (the sibling-list dispatcher func_800DE2A4, the three
billboards and the type-12 selector) that call the existing guest BK helpers directly. They add no helper, literal or
state, and retire the thirteen native graph hooks (bk_graph_hooks.RETIRED_HOOKS). DE2A4 becomes the same-image provider
of the model's existing call; its original selected reference row stays.

patches/model_sort.c and patches/model_sort.h (accepted E31 bytes, installed unchanged) are the nested sort component:
the three complete sorted-branch handlers func_800DC958, func_800DCB58 and func_800DCD10 in .recomp_force_patch. They
keep the original scalar work and call the same-image dispatcher DE2A4 and the two existing guest BK helpers
(tooie_bk_sort_onesided, tooie_bk_sort_children) directly. They add no helper, literal or state, and retire the nine
native sort hooks and the twelve both-child NOP edits (SORT_RETIRED, the frozen former inventory).

patches/model_cull_lod.c and patches/model_cull_lod.h (accepted E37 bytes, installed unchanged) are the nested cull/LOD
component: the three graph LOD handlers func_800DD214, func_800DD2E8 and func_800DD37C and the five box/sphere cull handlers
func_800DDC28, func_800DDD14, func_800DDDC4, func_800DDF14 and func_800DDFA0 in .recomp_force_patch. Every original
transform, distance and predicate call still runs; each owner then calls the existing guest helper tooie_bk_lod_distance or
tooie_bk_bbox_visible and the same-image dispatcher DE2A4 directly. They add no helper, literal or state, and retire the six
native predicate rows and three native graph-LOD rows (bk_pipeline_hooks.RETIRED_CULL_HOOKS).

patches/player_model_patches.c and patches/player_model_layout.h (immutable reviewed source42 bytes, installed unchanged)
are the nested player component: the six complete whole-player draw and resource-tier owners func_80093F30,
func_800941C8, func_80093FD4, func_800942D0, func_80094070 and func_80092444 in .recomp_force_patch, in that measured
object order. Every original resource, camera, heap, animation, alternate-draw and backpack call still runs; the owners
call the existing same-image DE448 owner and the four existing guest BK helpers (player tier/distance and the attachment
bracket) directly and pass the original func_80092234 as an address. They add no helper, literal or state, and retire the
four native player resource-tier rows and the two native attachment rows (PLAYER_RETIRED_HOOKS).

patches/shadow_producer.c and patches/shadow_producer.h (the reviewed guarded-divisor source53 C is recorded, not a pin; the
unchanged49 header keeps its fixture digest slot) are the nested shadow component: the nine complete projected-shadow producer
and light lifetime owners
func_800A5DB0, func_800A5EC4, func_800A6250, func_800A69F0, func_800A6B24, func_800C8A98, func_800C90AC, func_800C90D0
and func_800C90F4 in .recomp_force_patch, in that measured object order. Every original resource, math, draw, iterator
and light-vector call still runs; the owners call the existing same-image DE448 owner, the four existing guest BK shadow
helpers and the four existing compositor helpers directly. They add no helper or state. Their 40-byte .rodata.cst4 pool
is the second contribution to the one existing .tooie_model_literals owner. They lexically own the twelve native BK
producer/light rows and the four compositor transports (frozen SHADOW_RETIRED_HOOKS) that the later connected hook
packet retires.

compile_owner compiles each unit once through its guest_build_inputs row: the image's selected MIPS flags, BK fixed 1
and the explicit numeric ACTOR_PALETTE/PRE_BACKGROUND selection, then checks each object. linked checks the link: the
model replacement follows G's segment in the one shared force section, then the geometry, sort, cull/LOD, player and
shadow segments and the explicit following force tail (the HOST cutscene providers; none without HOST). Every segment's
position, count and order is measured from the object and the link; membership is each unit's guest_build_inputs
force_definitions. The model's helper section and its one literal section (the model and shadow pool contributions)
follow G's helper section and close the image.

Every name, size, address and literal word is measured from the actual object, link and codegen outputs. The root
MODEL_OBJECT_MEASUREMENT_01 (current H14 inline-header remeasurement MODEL_HEADER_OBJECT_MEASUREMENT_63),
GRAPH_OBJECT_MEASUREMENT_01, SORT_OBJECT_MEASUREMENT_01, CULL_LOD_COMPILE_37,
PLAYER_MODEL_COMPILE_42 and SHADOW_DIVISOR_COMPILE_53 (frames/calls as SHADOW_PRODUCER_COMPILE_49) facts are
historical compiler shape: under their ACTOR1/PRE1 profile each is compared and recorded (measured_facts_equal), never
asserted, and the accepted source digests are recorded custody (source_custody), never admission pins. Every profile
is structurally checked; none is claimed identical. The four dynamic callback sites
of DE498 and the two dispatcher sites of DE2A4 are site facts only: their targets are original function-table data and
stay unqualified here, as do the typed original data views, the full transitive header closure and DE498/graph
behavior. The image stays MODEL_UNQUALIFIED until root binds reviewed digests.
"""
import re

import toml
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

import guest_build_inputs
import prepare_render_bridge as accepted

sha = accepted.sha

UNIT = guest_build_inputs.MODEL_PATCHES_UNIT
ORIGIN = 0x80801000
CEILING = 0x81000000
FORCE_SECTION = '.recomp_force_patch'
HELPERS = '.text'  # MODEL-text: the model's statics are owner-filtered .text members
LITERALS = '.tooie_model_literals'
LAYOUT_VERSION = 1
# The model's replacements and each nested component's are their guest_build_inputs force_definitions (the one intent
# declaration). Position, count, order and extent in the shared force section are measured from each object and the
# link; prepare_camera_bridge.force_groups partitions that section by owner.
REPLACEMENTS = guest_build_inputs.UNITS[UNIT].force_definitions
# Generated private-name keys (model_selection_layout.h) and their stable source bases.
PRIVATE_NAMES = (('TOOIE_MODEL_BIT40_PROJECTION', 'tooie_model_bit40_projection'),
                 ('TOOIE_MODEL_PROJECTION_ALLOWED', 'tooie_model_projection_allowed'),
                 ('TOOIE_MODEL_SHADOW_OWNED', 'tooie_model_shadow_owned'),
                 ('TOOIE_MODEL_MENU_PROJECTION_ID', 'tooie_model_menu_projection_id'))
ROLE = 'tooie_model_bit40_projection'  # the one required private role; the other aliases are optional projections

# History only (SA1b): IMAGE_SHA256 is the chain-23 accepted whole-image digest and PREVIOUS_IMAGE_SHA256 its
# predecessor. Neither is an admission pin in this module; selected admission takes image identity from the same-run
# link (SA1a readers). Never a hash computed from the image being checked.
UNQUALIFIED = 'MODEL_UNQUALIFIED'
# The F/O13 player update and E/O21 PRE whole bodies (P1+P2, measured 2026-11-08) reflow this image by 0x650 bytes;
# the prior accepted image pin is history and never a prefix (IMAGE_DELTA_05.json).
# O11 (O11-boundary): the ready policy joins .tooie_overlay_helpers, so the image reflows after it. The accepted pin
# 8683cf86... is now history; the next link is measured through the MODEL_UNQUALIFIED gate and root binds the reviewed
# digest here (VALIDATION step C).
PREVIOUS_IMAGE_SHA256 = 'a25d6ef986da81dc97f0ac7b295e7e14bd1b4b761fc9c6003a96604580c91bed'
IMAGE_SHA256 = 'ad3946cd05437b711a75f761317b5b842d1d2fa44adbd46a0c56e9f9c91e69ee'

ACCEPTED_INPUTS = (('patches/model_patches.c', '3acabc5b8291001723d15371ce7a55910577f92b6302823de8dbf93e480d6929'),
                   ('patches/model_layout.h', 'db84aaf1957d3e886c31f49375f30d50fa2e9b7036ad1fc0fdd9676ed4dc7e57'))
SELECTION = ('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND')

# The model pool has no byte cap: its words and bytes are measured from the actual object (the source owns their
# values); linked() holds the linked pool to exactly those words inside the image.

# Exact conditional import closure (the source call/read closure; MODEL_BUILD_FACTS_SOL_01 routes).
DATA_ALWAYS = tuple('''D_80122DB0 D_80122DC8 D_80122DF0 D_80122EB0 D_80122F70 D_80123030 D_8012C820 D_8012C824
    D_8012C828 D_8012C82C D_8012C830 D_8012C834 D_8012C838 D_8012C83C D_8012C840 D_8012C848 D_8012C940 D_8012C948
    D_8012C988 D_8012C9A4 D_8012C9A8 D_8012C9AC D_8012C9B0 D_8012C9B4 D_8012C9B8 D_8012CA08 D_8012CA0C D_8012CA11
    D_8012CA18 D_8012CA1C D_8012CA20 D_8012CA28 D_8012CA40 D_8012CE58 D_8012CE98 D_8012CEA8 D_8012CEB8 D_8012CEC4
    D_8012D508'''.split())
ACTOR_DATA = ('D_80127674', 'D_8012D500', 'D_8012D558')
GUEST_DATA_ALWAYS = ('tooie_bk_shadow', 'tooie_bk_state', 'tooie_camera_state')
GUEST_FUNCTIONS_ALWAYS = ('tooie_bk_root_begin', 'tooie_bk_root_end', 'tooie_bk_root_join', 'tooie_bk_shadow_project',
                          'tooie_bk_skin_capture', 'tooie_bk_skin_segment')
ACTOR_FUNCTION = 'tooie_actor_palette_begin'
# E4640 is the existing camera_emitters.c CAM_PATCH: one same-image .recomp_patch provider, never an external original.
# DE2A4 is the nested geometry component's dispatcher: one same-image .recomp_force_patch provider. The model object's
# call to it stays an undefined import with its one R_MIPS_26; both keep their original selected reference rows.
SELECTED_ORIGINALS = ('func_800E4640', 'func_800DE2A4')
KNOWN_SECTIONS = {'func_800E4640': '.recomp_patch', 'func_800DE2A4': FORCE_SECTION}
EXTERNAL_CALLS = tuple('''_dbanim_entrypoint_0 _dbanim_entrypoint_1 _dbzone_entrypoint_1 _glzone_entrypoint_2
    func_80013C80 func_80018C50 func_80019750 func_80019CD4 func_800A9CAC func_800ADCD0 func_800AE160 func_800AE598 func_800B27E0
    func_800D2C54 func_800D674C func_800DB9FC func_800DE318 func_800E39A8 func_800E3E8C func_800E42C0
    func_800EE7F8 func_800EEF94 func_800EFB24 func_800EFD24 func_8010EF70 func_8010F270 mlAbsF mlMtxApply mlMtxGet
    mlMtxRotatePYR mlMtxScale_xyz'''.split())
OS_CALLS = ('osVirtualToPhysical', 'osWritebackDCache')
# Existing runtime adapters (deps/N64ModernRuntime/librecomp/src/ultra_translation.cpp); no new OS slot or body.
OS_DISPOSITION = {
    'osVirtualToPhysical': 'existing runtime osVirtualToPhysical_recomp (a0 in, v0 out); a plain generated call binds '
                           'through the existing BaselineBootPatch osVirtualToPhysical=osVirtualToPhysical_recomp alias',
    'osWritebackDCache': 'existing runtime osWritebackDCache_recomp (no payload); a plain generated call binds '
                         'through the existing BaselineBootPatch osWritebackDCache=osWritebackDCache_recomp alias'}
REFERENCE_FUNCTIONS = EXTERNAL_CALLS + OS_CALLS + SELECTED_ORIGINALS + ('func_800DE448', 'func_800DE498')
# The four source-backed dynamic calls of DE498, in source order. Targets are original function-table data.
CALLBACK_ROLES = (('D_8012C9A8', 'pre'), ('D_80123030[selector].begin', 'appearance begin'),
                  ('D_80123030[selector].end', 'appearance end'), ('D_8012C9B0', 'post'))
# Typed base views of model_layout.h that need root's actual original-data/alias qualification.
UNQUALIFIED_DATA_VIEWS = ('D_8012CA40 look-at ring entries/current/end/eye', 'D_80122DC8 render-mode opaque/translucent columns',
                          'D_80123030 appearance begin/geometry/end records', 'D_8012C9B8 extra-transform mode/vector/matrix',
                          'D_8012C988 primitive/environment colors', 'D_8012C948 render context prefix')

# Root MODEL_HEADER_OBJECT_MEASUREMENT_63: the H14 inline camera_actor_admission.h remeasurement (ACTOR1/PRE1 only).
MEASURED_PROFILE = {'TOOIE_ACTOR_PALETTE': 1, 'TOOIE_PRE_BACKGROUND': 1}
MEASURED = dict(
    object_sha256='dc1adad2172fccc862ca866826675afb23c94d98e6d7c7da66420c0880a57557',
    sizes={'func_800DE498': 3584, 'tooie_model_bit40_projection': 1916, 'tooie_model_projection_allowed': 272,
           'tooie_model_shadow_owned': 96, 'tooie_model_menu_projection_id': 196},
    frames={'func_800DE498': 168, 'tooie_model_bit40_projection': 40, 'tooie_model_projection_allowed': 8,
            'tooie_model_shadow_owned': 8, 'tooie_model_menu_projection_id': 8},
    offsets={'tooie_model_bit40_projection': 0, 'tooie_model_projection_allowed': 1916,
             'tooie_model_shadow_owned': 2188, 'tooie_model_menu_projection_id': 2284},
    callback_sites=(592, 3172, 3436, 3496), helper_bytes=2480, literal_bytes=28,
    calls={k: int(v) for k, v in (row.split(':') for row in '''_dbanim_entrypoint_0:1 _dbanim_entrypoint_1:1
        _dbzone_entrypoint_1:1 _glzone_entrypoint_2:1 func_80013C80:1 func_80018C50:1 func_80019750:1 func_80019CD4:1
        func_800ADCD0:1 func_800AE160:1 func_800AE598:1 func_800B27E0:1 func_800D2C54:1 func_800D674C:1 func_800DB9FC:1
        func_800DE2A4:1 func_800DE318:1 func_800E39A8:1 func_800E3E8C:1 func_800E42C0:1 func_800E4640:1 func_800EE7F8:2
        func_800EEF94:1 func_800EFB24:1 func_800EFD24:2 func_8010EF70:1 func_8010F270:1 mlAbsF:3 mlMtxApply:1 mlMtxGet:1
        mlMtxRotatePYR:1 mlMtxScale_xyz:1 osVirtualToPhysical:6 osWritebackDCache:1 tooie_actor_palette_begin:1
        tooie_bk_root_begin:1 tooie_bk_root_end:1 tooie_bk_root_join:1 tooie_bk_shadow_project:1
        tooie_bk_skin_capture:1 tooie_bk_skin_segment:1'''.split())})

RELOCATION_NAMES = {4: 'R_MIPS_26', 5: 'R_MIPS_HI16', 6: 'R_MIPS_LO16'}


def _custody(root, inputs, accepted, label):
    """Same-run source custody of authored inputs. Each path must be a declared input of its compile row, hashed by this
    run (row.input_hashes); the reviewed digest is a recorded measurement (reviewed_equal), never an admission pin, so a
    maintained source edit regenerates."""
    rows = {}
    for path, reviewed in accepted:
        actual = inputs.get(str(root / path))
        assert actual is not None, (label + ' declared input custody', path)
        rows[path] = dict(sha256=actual, reviewed_sha256=reviewed, reviewed_equal=actual == reviewed)
    return rows


def _measured_equal(actual, measured):
    """Per-key equality of the current ACTOR1/PRE1 compile with one past root measurement: recorded, never asserted."""
    return {key: actual[key] == measured[key] for key in actual}


# ---- Nested geometry component: the model_geometry unit (BK only, automatic with the model) ----
GEOMETRY_UNIT = guest_build_inputs.MODEL_GEOMETRY_UNIT
# The geometry replacements (membership; the measured object order is the order). The dispatcher is a semantic identity,
# never a position in the declaration.
GEOMETRY_REPLACEMENTS = guest_build_inputs.UNITS[GEOMETRY_UNIT].force_definitions
GEOMETRY_DISPATCHER = 'func_800DE2A4'
assert GEOMETRY_DISPATCHER in GEOMETRY_REPLACEMENTS, 'the graph dispatcher is a declared geometry replacement'
GEOMETRY_ACCEPTED_INPUTS = (
    ('patches/model_geometry.c', '0f95245d07f286ad3c88c1d8dca0ce1a25ab2942ffdd84569de504253be3b647'),
    ('patches/model_geometry.h', '5106c4529c594828860ff2e56705de329baf69d672bff65818945a9412c2b256'),
    ('patches/model_layout.h', 'db84aaf1957d3e886c31f49375f30d50fa2e9b7036ad1fc0fdd9676ed4dc7e57'))
GEOMETRY_DATA = ('D_8012CF8C', 'D_8012C850', 'D_8012C948', 'D_8012CEA8', 'D_8012CEAC')
GEOMETRY_ORIGINAL_CALLS = ('func_800193C4', 'func_800DC580', 'func_800DC5BC', 'mlMtx_push_translation', 'mlMtxRotYaw',
                           'mlMtxRotPitch', 'mlMtxScale', 'mlMtxTranslate', 'mlMtxApply', 'mlMtxPop')
GEOMETRY_GUEST_FUNCTIONS = ('tooie_bk_billboard_entry', 'tooie_bk_handler_begin', 'tooie_bk_handler_end',
                            'tooie_bk_selector_begin', 'tooie_bk_selector_child', 'tooie_bk_selector_end')
GEOMETRY_IMPORTS = GEOMETRY_DATA + GEOMETRY_ORIGINAL_CALLS + GEOMETRY_GUEST_FUNCTIONS
assert len(set(GEOMETRY_IMPORTS)) == 21, 'geometry imports: 5 data, 10 original math functions, 6 guest BK helpers'
# Dynamic (JALR) call sites per function: only the dispatcher's initial-node and loop calls.
GEOMETRY_INDIRECT_CALLS = {'func_800DE2A4': 2, 'func_800DC634': 0, 'func_800DC740': 0, 'func_800DC84C': 0,
                           'func_800DD56C': 0}
# selected.syms identities (section, VRAM, bytes): the five replaced originals and the ten original math imports.
GEOMETRY_REFERENCES = {
    'func_800DE2A4': ('.core2', 0x800DE2A4, 116), 'func_800DC634': ('.core2', 0x800DC634, 268),
    'func_800DC740': ('.core2', 0x800DC740, 268), 'func_800DC84C': ('.core2', 0x800DC84C, 268),
    'func_800DD56C': ('.core2', 0x800DD56C, 240), 'func_800193C4': ('.core1', 0x800193C4, 188),
    'func_800DC580': ('.core2', 0x800DC580, 60), 'func_800DC5BC': ('.core2', 0x800DC5BC, 96),
    'mlMtx_push_translation': ('.core1', 0x80018E1C, 112), 'mlMtxRotYaw': ('.core1', 0x80018FE8, 148),
    'mlMtxRotPitch': ('.core1', 0x80018F50, 152), 'mlMtxScale': ('.core1', 0x80019148, 176),
    'mlMtxTranslate': ('.core1', 0x80019C84, 80), 'mlMtxApply': ('.core1', 0x80018C28, 40),
    'mlMtxPop': ('.core1', 0x80018DAC, 24)}
# Typed original data views (root's bounded BSS views, never allocation maxima); D_8012CEAC is D_8012CEA8 + 4.
GEOMETRY_DATA_VIEWS = {
    'D_8012CF8C': dict(view='current graph handler table pointer', bytes=4),
    'D_8012C850': dict(view='type-12 selector control words (s32)', bytes=240),
    'D_8012C948': dict(view='render context; f32 scale at offset 0', bytes=4),
    'D_8012CEA8': dict(view='camera pitch f32', bytes=4),
    'D_8012CEAC': dict(view='camera yaw f32 (alias D_8012CEA8 + 4)', bytes=4)}
GEOMETRY_ALIASES = (('D_8012CEA8', 'D_8012CEAC', 4),)
# Root-normalized table routes (review required). The three original handler tables stay live original storage; their
# observed 100-byte spans and the named index 0/12 routes are facts only, never a whitelist, clamp, copy or filter.
GEOMETRY_TABLES = (('D_8012306C', 'func_800DC634'), ('D_801230D0', 'func_800DC740'), ('D_80123134', 'func_800DC84C'))
GEOMETRY_SELECTOR_ROUTE = (12, 'func_800DD56C')
GEOMETRY_TABLE_OBSERVED_BYTES = 100
GEOMETRY_TABLE_ROUTES_SHA256 = '8589e126b4b8693019f5ccb1c536bd742ed7039c4d33a5f2c41cca8a8f15963b'
# Raw receipt keys of the automatic selection and its retired graph rows.
GEOMETRY_RAW_RECEIPT_KEYS = ('model_geometry', 'model_geometry_replacements', 'bk_graph_hook_pcs', 'bk_retired_graph_hooks')

# ---- Nested sort component: the model_sort unit (BK only, automatic with the model) ----
SORT_UNIT = guest_build_inputs.MODEL_SORT_UNIT
# The sorted-branch replacements: their declared membership. The force extent, linked order and generated table order
# are the measured object order.
SORT_REPLACEMENTS = guest_build_inputs.UNITS[SORT_UNIT].force_definitions
SORT_ACCEPTED_INPUTS = (
    ('patches/model_sort.c', '8467d2daa43f86b1a11dd0b8a590d509b54a10c3058dfe1995ddf19955de6add'),
    ('patches/model_sort.h', 'aa82c324ae65209d5688327bced0968d9cf79fe2addc19f8a4a4ff6a73f3a15a'),
    ('patches/model_geometry.h', '5106c4529c594828860ff2e56705de329baf69d672bff65818945a9412c2b256'),
    ('patches/model_layout.h', 'db84aaf1957d3e886c31f49375f30d50fa2e9b7036ad1fc0fdd9676ed4dc7e57'))
# Original scratch storage of the three bodies as source-backed views (root SORT_OBJECT_MEASUREMENT_01): ten f32[3] vectors
# and three f32 scalars in original core2 BSS, each with symbol_size 0. These are view extents only: never allocation
# maxima, copies or new storage.
SORT_SCRATCH_SECTION = '.core2_bss'
SORT_SCRATCH_VIEWS = {
    'D_8012CE98': ('reference point subtracted from every first endpoint, f32[3]', 12),
    'D_8012CEC8': ('func_800DC958 published distance, f32', 4),
    'D_8012CED0': ('func_800DC958 delta, f32[3]', 12),
    'D_8012CEE0': ('func_800DC958 first endpoint, f32[3]', 12),
    'D_8012CEF0': ('func_800DC958 second endpoint, f32[3]', 12),
    'D_8012CEFC': ('func_800DCB58 published distance, f32', 4),
    'D_8012CF00': ('func_800DCB58 delta, f32[3]', 12),
    'D_8012CF10': ('func_800DCB58 first endpoint, f32[3]', 12),
    'D_8012CF20': ('func_800DCB58 second endpoint, f32[3]', 12),
    'D_8012CF2C': ('func_800DCD10 published distance, f32', 4),
    'D_8012CF30': ('func_800DCD10 delta, f32[3]', 12),
    'D_8012CF40': ('func_800DCD10 first endpoint, f32[3]', 12),
    'D_8012CF50': ('func_800DCD10 second endpoint, f32[3]', 12)}
assert sorted(size for _, size in SORT_SCRATCH_VIEWS.values()) == [4] * 3 + [12] * 10, 'sort views: ten vectors, three scalars'
# Existing original data of func_800DC958's optional bone preparation (name/address binding only; no view claim here).
SORT_EXISTING_DATA = {'D_8012C968': 'existing animation data, read for func_800ADE2C',
                      'D_8012CE58': 'existing matrix data, first argument of func_80019AA0'}
SORT_DATA = tuple(SORT_EXISTING_DATA) + tuple(SORT_SCRATCH_VIEWS)
SORT_ORIGINAL_CALLS = ('func_800193C4', 'func_80019AA0', 'func_800ADE2C', 'func_800DC580', 'func_800DC5BC',
                       'func_800EF3DC', 'func_800EFB24', 'mlMtxPop')
SORT_GUEST_FUNCTIONS = ('tooie_bk_sort_onesided', 'tooie_bk_sort_children')
# Same-image providers of actual direct JALs: the geometry dispatcher and the two existing shared guest BK helpers.
# None is a native import, alias or copied body.
SORT_SAME_IMAGE = (GEOMETRY_DISPATCHER,) + SORT_GUEST_FUNCTIONS
SORT_IMPORTS = SORT_DATA + SORT_ORIGINAL_CALLS + SORT_SAME_IMAGE
assert len(set(SORT_IMPORTS)) == len(SORT_IMPORTS) == 26, 'sort imports: 15 data, 8 original functions, 3 same-image providers'
# selected.syms identities (section, VRAM, bytes) that are already normalized: the three replaced originals and the four
# callees shared with the geometry. The other four callees are bound by their name's VRAM.
SORT_REFERENCES = {'func_800DC958': ('.core2', 0x800DC958, 512), 'func_800DCB58': ('.core2', 0x800DCB58, 440),
                   'func_800DCD10': ('.core2', 0x800DCD10, 440),
                   **{name: GEOMETRY_REFERENCES[name] for name in ('func_800193C4', 'func_800DC580', 'func_800DC5BC',
                                                                    'mlMtxPop')}}
assert all(name in SORT_REFERENCES or name.startswith('func_') for name in SORT_ORIGINAL_CALLS)
# Root-normalized route facts: row 1 of each original handler table's observed 100-byte prefix names the matching original.
SORT_TABLES = (('D_8012306C', 'func_800DC958'), ('D_801230D0', 'func_800DCB58'), ('D_80123134', 'func_800DCD10'))
SORT_TABLE_ROUTE_INDEX = 1
assert [table for table, _ in SORT_TABLES] == [table for table, _ in GEOMETRY_TABLES], 'sort routes share the handler tables'
# Root SORT_COMPILE_02 / SORT_OBJECT_MEASUREMENT_01 (ACTOR1/PRE1 only): (offset, bytes, frame, JALR sites) per function
# and its direct JAL targets. A frame is per invocation only, never a recursive stack bound.
SORT_MEASURED = dict(
    object_sha256='4e46ffa7948f2b792dcbcf507c981f5c5b731a878e92b51cb0ee564ee5efd262',
    compile_receipt_sha256='eb52107d66718f5701bd311ea1c9ab1b7251c34d8f28471cf9fa87445f18d8b1',
    object_measurement_sha256='99be0f93317d91e5d010ee66df34bf294e33647d97b9c92779d69c598bb49fbe',
    dependency_count=55,
    force_bytes=1464,
    layout={'func_800DC958': (0, 536, 104, 0), 'func_800DCB58': (536, 464, 104, 0), 'func_800DCD10': (1000, 464, 104, 0)},
    direct_calls={
        'func_800DC958': {'func_800ADE2C': 1, 'func_80019AA0': 1, 'func_800193C4': 2, 'mlMtxPop': 1, 'func_800EFB24': 1,
                          'func_800EF3DC': 1, 'tooie_bk_sort_onesided': 1, 'func_800DE2A4': 2,
                          'tooie_bk_sort_children': 1},
        'func_800DCB58': {'func_800DC580': 2, 'func_800EFB24': 1, 'func_800EF3DC': 1, 'tooie_bk_sort_onesided': 1,
                          'func_800DE2A4': 2, 'tooie_bk_sort_children': 1},
        'func_800DCD10': {'func_800DC5BC': 2, 'func_800EFB24': 1, 'func_800EF3DC': 1, 'tooie_bk_sort_onesided': 1,
                          'func_800DE2A4': 2, 'tooie_bk_sort_children': 1}})
# Frozen retired native transport, formerly the deleted bk_sort_hooks.py SORTS/HOOKS/NOPS. For each original: its
# one-sided branch-point, reversed-path and common-epilogue hooks, then the four both-child DE2A4 JALs that were NOP-edited.
SORT_RETIRED_SOURCE = 'tools/baseline/bk_sort_hooks.py SORTS/HOOKS/NOPS (deleted; frozen here as SORT_RETIRED)'
SORT_RETIRED = (
    ('func_800DC958', 0x800DCA48, 0x800DCB18, 0x800DCB48, (0x800DCAEC, 0x800DCB04, 0x800DCB24, 0x800DCB3C)),
    ('func_800DCB58', 0x800DCC00, 0x800DCCD0, 0x800DCD00, (0x800DCCA4, 0x800DCCBC, 0x800DCCDC, 0x800DCCF4)),
    ('func_800DCD10', 0x800DCDB8, 0x800DCE88, 0x800DCEB8, (0x800DCE5C, 0x800DCE74, 0x800DCE94, 0x800DCEAC)))
SORT_RETIRED_WRAPPERS = ('baseline_bk_sort_onesided', 'baseline_bk_sort_reversed', 'baseline_bk_sort_children')
SORT_RETIRED_HOOKS = tuple((func, pc, name) for func, branch, reverse, join, _ in SORT_RETIRED
                           for pc, name in zip((branch, reverse, join), SORT_RETIRED_WRAPPERS))
SORT_RETIRED_NOPS = tuple((func, pc) for func, _, _, _, jals in SORT_RETIRED for pc in jals)
SORT_ORIGINAL_DE2A4_SITES = 6
assert ([row[0] for row in SORT_RETIRED] == list(SORT_REPLACEMENTS) and len(SORT_RETIRED_HOOKS) == 9
        and len(SORT_RETIRED_NOPS) == 12), 'frozen sort retirement inventory: nine hooks, twelve NOP edits'
# Raw receipt keys of the automatic selection and its retired sort rows.
SORT_RAW_RECEIPT_KEYS = ('model_sort', 'model_sort_replacements', 'bk_sort_hook_pcs', 'bk_sort_nop_pcs',
                         'bk_retired_sort_hooks', 'bk_retired_sort_nops', 'sort_original_raw')

# ---- Nested cull/LOD component: the model_cull_lod unit (BK only, automatic with the model) ----
CULL_UNIT = guest_build_inputs.MODEL_CULL_LOD_UNIT
# The cull/LOD replacements (membership; the measured object order is the order). The three graph LOD handlers are a
# semantic identity of their routes, never a position in the declaration.
CULL_REPLACEMENTS = guest_build_inputs.UNITS[CULL_UNIT].force_definitions
CULL_LOD_OWNERS = ('func_800DD214', 'func_800DD2E8', 'func_800DD37C')
assert set(CULL_LOD_OWNERS) <= set(CULL_REPLACEMENTS), 'the graph LOD handlers are declared cull/LOD replacements'
CULL_ACCEPTED_INPUTS = (
    ('patches/model_cull_lod.c', '7a49f491127cf7b5db3a3a8d27e6761e2119a84ff2aa8984775688b0b58f3e22'),
    ('patches/model_cull_lod.h', '0214e1787193eefa01858d8ab732af680c072082562ca8ff8f7b020398024017'),
    ('patches/model_geometry.h', '5106c4529c594828860ff2e56705de329baf69d672bff65818945a9412c2b256'),
    ('patches/model_layout.h', 'db84aaf1957d3e886c31f49375f30d50fa2e9b7036ad1fc0fdd9676ed4dc7e57'))
# Original data of the eight bodies: five source-backed views in original core2 BSS (symbol_size 0; view extents only,
# never allocation maxima, copies or new storage) and the existing render context and matrix scratch identities.
CULL_SCRATCH_VIEWS = {
    'D_8012CA38': ('LOD ordinal override: requested then running s16 words', 4),
    'D_8012CE98': ('distance reference point, f32[3]', 12),
    'D_8012CF60': ('func_800DD214 transformed LOD point, f32[3]', 12),
    'D_8012CF70': ('func_800DD2E8 transformed LOD point, f32[3]', 12),
    'D_8012CF80': ('func_800DD37C transformed LOD point, f32[3]', 12)}
CULL_EXISTING_DATA = {'D_8012C948': 'existing render context (scale, position, animation list)',
                      'D_8012CE58': 'existing matrix scratch, first argument of func_80019AA0'}
CULL_DATA = ('D_8012C948', 'D_8012CA38', 'D_8012CE58', 'D_8012CE98', 'D_8012CF60', 'D_8012CF70', 'D_8012CF80')
assert set(CULL_DATA) == set(CULL_SCRATCH_VIEWS) | set(CULL_EXISTING_DATA), 'cull data: five views, two existing names'
CULL_ORIGINAL_CALLS = ('func_80019224', 'func_800193C4', 'func_80019AA0', 'func_800ADE2C', 'func_800DC580', 'func_800DC5BC',
                       'func_800E3D0C', 'func_800E3E8C', 'func_800EE88C', 'func_800EEB40', 'func_800EF04C', 'func_800EF334',
                       'mlMtxPop')
CULL_GUEST_FUNCTIONS = ('tooie_bk_lod_distance', 'tooie_bk_bbox_visible')
# Same-image providers of actual direct JALs: the geometry dispatcher and the two existing shared guest BK helpers. None is
# a native import, alias or copied body.
CULL_SAME_IMAGE = (GEOMETRY_DISPATCHER,) + CULL_GUEST_FUNCTIONS
CULL_IMPORTS = CULL_DATA + CULL_ORIGINAL_CALLS + CULL_SAME_IMAGE
assert len(set(CULL_IMPORTS)) == len(CULL_IMPORTS) == 23, 'cull imports: 7 data, 13 original functions, 3 same-image providers'
# The one guest helper each owner calls at exactly one source/object site: the LOD owners the fixed distance, the cull
# owners the selected visibility. func_800DDDC4's two equivalent predicate routes share one helper tail, so five bbox sites
# stand for six retired predicate seams; site counts are not runtime invocation counts.
CULL_HELPER = {name: CULL_GUEST_FUNCTIONS[0] if name in CULL_LOD_OWNERS else CULL_GUEST_FUNCTIONS[1]
               for name in CULL_REPLACEMENTS}
# selected.syms identities (section, VRAM, bytes): the eight replaced resident .core2 originals with their source-original
# sizes (MODEL_GRAPH_ORIGINALS_01) and the four callees already normalized for the geometry (mlMtxPop by its named
# identity). The other callees are bound by their name's VRAM.
CULL_ORIGINAL_BYTES = {'func_800DD214': 212, 'func_800DD2E8': 148, 'func_800DD37C': 148, 'func_800DDC28': 236,
                       'func_800DDD14': 176, 'func_800DDDC4': 336, 'func_800DDF14': 140, 'func_800DDFA0': 156}
assert set(CULL_ORIGINAL_BYTES) == set(CULL_REPLACEMENTS), 'every declared cull/LOD replacement has its original row'
CULL_REFERENCES = {name: ('.core2', int(name[len('func_'):], 16), size) for name, size in CULL_ORIGINAL_BYTES.items()}
CULL_REFERENCES.update({name: GEOMETRY_REFERENCES[name] for name in ('func_800193C4', 'func_800DC580', 'func_800DC5BC',
                                                                     'mlMtxPop')})
assert all(name in CULL_REFERENCES or name.startswith('func_') for name in CULL_ORIGINAL_CALLS)
# Root-normalized route facts (CULL_LOD_COMPILE_37): nine observed rows of the three original handler tables' 100-byte
# prefixes name eight distinct originals (func_800DDC28 is row 13 of two tables). Facts only: never a dispatch map,
# whitelist, clamp, copy or allocation maximum; the tables keep their original guest VRAM words.
CULL_TABLE_ROUTES = (('D_8012306C', 8, 'func_800DD214'), ('D_801230D0', 8, 'func_800DD2E8'), ('D_80123134', 8, 'func_800DD37C'),
                     ('D_8012306C', 13, 'func_800DDC28'), ('D_801230D0', 13, 'func_800DDC28'), ('D_80123134', 13, 'func_800DDD14'),
                     ('D_8012306C', 14, 'func_800DDDC4'), ('D_801230D0', 14, 'func_800DDF14'), ('D_80123134', 14, 'func_800DDFA0'))
assert (len(CULL_TABLE_ROUTES) == 9 and sorted({target for _, _, target in CULL_TABLE_ROUTES}) == sorted(CULL_REPLACEMENTS)
        and {table for table, _, _ in CULL_TABLE_ROUTES} == {table for table, _ in GEOMETRY_TABLES}
        and all(4 * index + 4 <= GEOMETRY_TABLE_OBSERVED_BYTES for _, index, _ in CULL_TABLE_ROUTES)), (
    'cull routes: nine observations of eight functions inside the observed table prefixes')
# Root CULL_LOD_COMPILE_37 (ACTOR1/PRE1 only): (offset, bytes, frame, JALR sites) per function and its direct JAL targets.
# A frame is per invocation only, never a recursive stack bound.
CULL_MEASURED = dict(
    object_sha256='8c0e835a61389672a1cdb15ad9db0febe183b8be0ed66d9ea4d7002c5775a0fa',
    force_bytes=1856,
    layout={'func_800DD214': (0, 256, 40, 0), 'func_800DD2E8': (256, 196, 40, 0), 'func_800DD37C': (452, 196, 40, 0),
            'func_800DDC28': (648, 272, 56, 0), 'func_800DDD14': (920, 232, 72, 0), 'func_800DDDC4': (1152, 312, 56, 0),
            'func_800DDF14': (1464, 188, 56, 0), 'func_800DDFA0': (1652, 204, 56, 0)},
    direct_calls={
        'func_800DD214': {'func_800DE2A4': 2, 'func_800193C4': 1, 'func_800EEB40': 1, 'tooie_bk_lod_distance': 1},
        'func_800DD2E8': {'func_800DC580': 1, 'func_800EEB40': 1, 'tooie_bk_lod_distance': 1, 'func_800DE2A4': 1},
        'func_800DD37C': {'func_800DC5BC': 1, 'func_800EEB40': 1, 'tooie_bk_lod_distance': 1, 'func_800DE2A4': 1},
        'func_800DDC28': {'func_800E3D0C': 1, 'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1},
        'func_800DDD14': {'func_800EE88C': 2, 'func_800EF334': 2, 'func_800EF04C': 2, 'func_800E3D0C': 1,
                          'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1},
        'func_800DDDC4': {'func_800EE88C': 1, 'func_800ADE2C': 1, 'func_80019AA0': 1, 'func_80019224': 2, 'mlMtxPop': 1,
                          'func_800EF334': 1, 'func_800E3E8C': 1, 'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1},
        'func_800DDF14': {'func_800EE88C': 1, 'func_800EF334': 1, 'func_800E3E8C': 1, 'tooie_bk_bbox_visible': 1,
                          'func_800DE2A4': 1},
        'func_800DDFA0': {'func_800EE88C': 1, 'func_800EF334': 1, 'func_800EF04C': 1, 'func_800E3E8C': 1,
                          'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}})
# Original predicate/distance callee of each replaced original: every retired seam followed one of its calls, which the
# clean selected raw rows keep (raw evidence only).
CULL_RAW_CALLEES = {'func_800DD214': 'func_800EEB40', 'func_800DD2E8': 'func_800EEB40', 'func_800DD37C': 'func_800EEB40',
                    'func_800DDC28': 'func_800E3D0C', 'func_800DDD14': 'func_800E3D0C', 'func_800DDDC4': 'func_800E3E8C',
                    'func_800DDF14': 'func_800E3E8C', 'func_800DDFA0': 'func_800E3E8C'}
# The two retired native wrappers (the deleted bk_graph_thunks.hpp bbox wrapper and the former bk_pipeline_thunks.hpp LOD
# wrapper).
CULL_RETIRED_WRAPPERS = ('baseline_bk_bbox_visible', 'baseline_bk_lod_distance')
# Raw receipt keys of the automatic selection, the remaining active pipeline rows and the retired cull/LOD rows.
CULL_RAW_RECEIPT_KEYS = ('model_cull_lod', 'model_cull_lod_replacements', 'bk_pipeline_hook_pcs', 'bk_retired_cull_hooks',
                         'cull_original_raw')

# ---- Nested player component: the player_model_patches unit (BK only, automatic with the model) ----
PLAYER_UNIT = guest_build_inputs.PLAYER_MODEL_PATCHES_UNIT
PLAYER_OUTPUT = 'player_model_patches.o'
# The player draw and resource-tier owners of public A7 src/core2/1E6B900.c (membership; the measured object order is the
# order). The owners add force code only, so the model helper/literal tail still closes the image.
PLAYER_REPLACEMENTS = guest_build_inputs.UNITS[PLAYER_UNIT].force_definitions
# Immutable reviewed source42 bytes (REVIEW_PLAYER_MODEL_SOURCE_SOL_01); root installs them unchanged.
PLAYER_ACCEPTED_INPUTS = (
    ('patches/player_model_patches.c', 'aab5f4b7090ed0a9aa3afa8cff599161ccd5c166b6f1d14ebbfd05a75a6afe61'),
    ('patches/player_model_layout.h', 'caffc0c42719baa6d0d79a48f629b99c4b9ba77ef26fff21a508b8d49e6f8d87'))
# The source includes only its private layout and the public A7 scalar header (header-view relative).
PLAYER_LOCAL_HEADERS = ('patches/player_model_layout.h',)
PLAYER_PUBLIC_HEADERS = ('lib/ultralib/include/PR/ultratypes.h',)
# Five original core2 table identities (original ELF section index 16, STT_NOTYPE, symbol_size 0): identity only, never a
# table length, allocation bound, clamp or copy. Each is addressed by exactly one source owner.
PLAYER_DATA = ('D_80117DD0', 'D_80117DD4', 'D_80117DD8', 'D_80117DDC', 'D_80117DF0')
PLAYER_DATA_OWNERS = {'D_80117DD0': 'func_80094070', 'D_80117DD4': 'func_800942D0', 'D_80117DD8': 'func_80093F30',
                      'D_80117DDC': 'func_80093F30', 'D_80117DF0': 'func_80093FD4'}
# The four existing guest BK helpers, unchanged: each keeps its registered identity and the shared helper set stays 45.
PLAYER_GUEST_FUNCTIONS = ('tooie_bk_player_lod_tier', 'tooie_bk_player_lod_distance', 'tooie_bk_attachment_begin',
                          'tooie_bk_attachment_end')
# The one source site of each helper: the initial tier on 93FD4's map-tier path, the distance after EEAD4 in 94070 and the
# attachment bracket around backpack entry3 in 92444.
PLAYER_HELPER_SITES = {'func_80093FD4': ('tooie_bk_player_lod_tier',),
                       'func_80094070': ('tooie_bk_player_lod_distance',),
                       'func_80092444': ('tooie_bk_attachment_begin', 'tooie_bk_attachment_end')}
# The body draw calls its existing same-image draw_boundaries.c DE448 owner; never a new provider or alias.
PLAYER_BODY_OWNER = 'func_80092444'
PLAYER_DRAW_OWNER = 'func_800DE448'
PLAYER_DRAW_OWNER_SECTION = '.recomp_patch'
PLAYER_SAME_IMAGE = (PLAYER_DRAW_OWNER,) + PLAYER_GUEST_FUNCTIONS
# func_80092444 passes the original func_80092234 to func_800DF47C as an address (HI16/LO16), never a call, copied shim or
# guest provider; its final value must stay the original 0x80092234.
PLAYER_CALLBACK = 'func_80092234'
# The 44 original functions the owners call directly. Each stays an external original with no guest body.
PLAYER_ORIGINAL_CALLS = tuple('''_babackpack_entrypoint_3 baanim_getAnimCtrlPtr func_8001BDAC func_8008AEDC func_8008C200
    func_8008CA98 func_8009216C func_800923A8 func_80092B04 func_80093AB8 func_80093F7C func_8009EA2C func_800A06E8
    func_800A25D0 func_800A4C68 func_800A7108 func_800A7130 func_800A89F8 func_800A9CAC func_800AE080 func_800B26F0 func_800B27E0
    func_800D6CEC func_800D70F8 func_800D90A4 func_800DF440 func_800DF47C func_800DF4CC func_800DF720 func_800DF72C
    func_800DF818 func_800E3980 func_800E3E8C func_800E488C func_800E4BB8 func_800EA05C func_800EE7F8 func_800EEAD4
    func_800EF04C func_800EFA4C func_80100A74 func_80100AC4 func_80100D24 func_80100E18'''.split())
PLAYER_ORIGINAL_FUNCTIONS = PLAYER_ORIGINAL_CALLS + (PLAYER_CALLBACK,)
PLAYER_IMPORTS = PLAYER_DATA + PLAYER_SAME_IMAGE + PLAYER_ORIGINAL_FUNCTIONS
assert len(PLAYER_ORIGINAL_CALLS) == 44 and len(set(PLAYER_IMPORTS)) == len(PLAYER_IMPORTS) == 55, (
    'player imports: 5 data, 5 same-image services, 44 original callees and the original callback address')
# selected.syms identities (reference section index, section, VRAM, bytes), PLAYER_MODEL_REFERENCE_BINDINGS_SOL_01. The six
# replaced originals keep ordinary resident .core2 rows; reference index 2 is not the original ELF section index 16.
_PLAYER_CORE2_BYTES = (
    ('func_80093F30', 76), ('func_800941C8', 264), ('func_80093FD4', 156), ('func_800942D0', 112),
    ('func_80094070', 344), ('func_80092444', 744), ('func_8008AEDC', 8), ('func_8008C200', 56), ('func_8008CA98', 36),
    ('func_8009216C', 116), ('func_80092234', 24), ('func_800923A8', 156), ('func_80092B04', 124), ('func_80093AB8', 828),
    ('func_80093F7C', 88), ('func_8009EA2C', 32), ('func_800A06E8', 44), ('func_800A25D0', 12), ('func_800A4C68', 32),
    ('func_800A7108', 40), ('func_800A7130', 56), ('func_800A89F8', 12), ('func_800A9CAC', 36), ('func_800AE080', 56), ('func_800B26F0', 28),
    ('func_800B27E0', 28), ('func_800D6CEC', 124), ('func_800D70F8', 64), ('func_800D90A4', 84), ('func_800DE448', 80),
    ('func_800DF440', 36), ('func_800DF47C', 20), ('func_800DF4CC', 52), ('func_800DF720', 12), ('func_800DF72C', 12),
    ('func_800DF818', 12), ('func_800E3980', 40), ('func_800E3E8C', 112), ('func_800E488C', 612), ('func_800E4BB8', 60),
    ('func_800EA05C', 12), ('func_800EE7F8', 28), ('func_800EEAD4', 108), ('func_800EF04C', 52), ('func_800EFA4C', 32),
    ('func_80100A74', 80), ('func_80100AC4', 120), ('func_80100D24', 244), ('func_80100E18', 60))
PLAYER_REFERENCES = {name: (2, '.core2', int(name[len('func_'):], 16), size) for name, size in _PLAYER_CORE2_BYTES}
PLAYER_REFERENCES.update({'_babackpack_entrypoint_3': (2, '.core2', 0x80084500, 8),
                          'baanim_getAnimCtrlPtr': (2, '.core2', 0x8008CABC, 12),
                          'func_8001BDAC': (1, '.core1', 0x8001BDAC, 232)})
assert (len(PLAYER_REFERENCES) == 52
        and set(PLAYER_REFERENCES) == set(PLAYER_REPLACEMENTS + PLAYER_ORIGINAL_FUNCTIONS + (PLAYER_DRAW_OWNER,))), (
    'player references: six replaced originals, DE448 and 45 original functions')
# Root PLAYER_MODEL_COMPILE_42 / PLAYER_MODEL_ABI_42 (ACTOR1/PRE1 only): (offset, bytes, frame, JALR sites) per owner and
# its direct JAL targets, including JALs to other owners in the object. A frame is per invocation only. The OFF object
# digest is a recorded fact of the empty BK-OFF owner, which this module never builds.
PLAYER_MEASURED = dict(
    object_sha256='81a74cd426929a2557843388ee09c8e8f77e208e1e4df6a2b3f9300385800ae2',
    compile_record_sha256='7e31f4614f7adff2e48b20ab9f7ca1d1a4bf8c5baf0544184df910be0b65ea44',
    abi_record_sha256='06ad55abe0897c3d6246c8608866f4d26a23420bf530ef57414cac5ad5fcd200',
    depfile_sha256='235e36232c113d49396068b668dd6816726b736c22bfa79c6ab1777776c0f28f',
    off_object_sha256='f96341063c6add71ba3a8845be00ad86c29d3dee32f3ae50abaf9f10e3df7cdf',
    force_bytes=1824,
    layout={'func_80093F30': (0, 96, 32, 0), 'func_800941C8': (96, 244, 48, 0), 'func_80093FD4': (340, 196, 32, 0),
            'func_800942D0': (536, 124, 40, 0), 'func_80094070': (660, 380, 48, 0), 'func_80092444': (1040, 784, 104, 0)},
    direct_calls={
        'func_80093F30': {'func_8009EA2C': 1},
        'func_800941C8': {'func_800D70F8': 2, 'func_800D6CEC': 1, 'func_80100E18': 1, 'func_80093F7C': 1,
                          'func_800B26F0': 1, 'func_800A25D0': 1, 'func_80100D24': 1},
        'func_80093FD4': {'func_800EA05C': 1, 'tooie_bk_player_lod_tier': 1, 'func_80093F30': 1, 'func_800941C8': 1},
        'func_800942D0': {'func_8001BDAC': 1},
        'func_80094070': {'func_800D90A4': 1, 'func_800E3980': 1, 'func_800EEAD4': 1, 'tooie_bk_player_lod_distance': 1,
                          'func_80093F30': 1, 'func_800E4BB8': 3, 'func_800942D0': 1, 'func_800E488C': 1,
                          'func_800941C8': 1},
        'func_80092444': {'func_80093AB8': 1, 'func_800A89F8': 1, 'func_800A4C68': 1, 'func_800A7108': 1,
                          'func_800A7130': 1, 'func_8009216C': 1, 'func_80094070': 1, 'func_800EE7F8': 1,
                          'func_800EF04C': 2, 'func_800E3E8C': 1, 'func_800A9CAC': 1, 'func_80092B04': 1, 'func_8008CA98': 1,
                          'func_800B27E0': 1, 'baanim_getAnimCtrlPtr': 1, 'func_8008AEDC': 1, 'func_8008C200': 1,
                          'func_800A06E8': 1, 'func_800EFA4C': 1, 'func_800DF4CC': 1, 'func_80100A74': 1,
                          'func_800DF818': 1, 'func_800AE080': 1, 'func_800DF72C': 1, 'func_800DF47C': 1,
                          'func_800923A8': 2, 'func_80100AC4': 1, 'func_800DF720': 1, 'func_800DF440': 1,
                          'func_800DE448': 1, 'tooie_bk_attachment_begin': 1, '_babackpack_entrypoint_3': 1,
                          'tooie_bk_attachment_end': 1}})
assert sum(row[1] for row in PLAYER_MEASURED['layout'].values()) == PLAYER_MEASURED['force_bytes'] == 1824, (
    'player measured owners tile the 1824-byte force section')
# Frozen retired native transport: the four former bk_pipeline_hooks.py player resource-tier rows, then the two rows of the
# deleted bk_attach_hooks.py. The six owners make these calls lexically; a revived row would double-apply a helper.
PLAYER_RETIRED_SOURCE = ('tools/baseline/bk_pipeline_hooks.py former HOOKS (player resource tier) and the deleted '
                         'tools/baseline/bk_attach_hooks.py HOOKS (sequential attachment)')
PLAYER_RETIRED_HOOKS = (
    ('func_80094070', 0x800940B8, 'baseline_bk_player_lod_distance'),
    ('func_80093FD4', 0x80094038, 'baseline_bk_player_lod_initial_begin'),
    ('func_80093F30', 0x80093F30, 'baseline_bk_player_lod_initial'),
    ('func_80093FD4', 0x80094040, 'baseline_bk_player_lod_initial_end'),
    ('func_80092444', 0x80092710, 'baseline_bk_attachment_begin'),
    ('func_80092444', 0x80092718, 'baseline_bk_attachment_end'))
PLAYER_RETIRED_FAMILIES = ('player_lod',) * 4 + ('attachment',) * 2
PLAYER_RETIRED_WRAPPERS = tuple(name for _, _, name in PLAYER_RETIRED_HOOKS)
assert (len(PLAYER_RETIRED_HOOKS) == 6 and len(set(PLAYER_RETIRED_WRAPPERS)) == 6
        and {func for func, _, _ in PLAYER_RETIRED_HOOKS} <= set(PLAYER_REPLACEMENTS)), 'frozen player retirement inventory'
# The original JAL each retired seam sat on or directly after, kept by the clean raw row: EEAD4 (JAL 940B0; the seam 940B8
# follows its delay slot), 93F30 (JAL 94038) and backpack entry3 at 0x80084500 (JAL 92710).
PLAYER_RAW_SEAM_CALLS = {0x800940B8: (0x800940B0, 0x800EEAD4), 0x80094038: (0x80094038, 0x80093F30),
                         0x80092710: (0x80092710, 0x80084500)}
# Raw receipt keys of the automatic selection, the literal-empty active player/attachment rows and the retired history.
PLAYER_RAW_RECEIPT_KEYS = ('player_model', 'player_model_replacements', 'bk_pipeline_hook_pcs', 'bk_attach_hook_pcs',
                           'bk_retired_player_hooks', 'player_original_raw')

# ---- Nested shadow component: the shadow_producer unit (BK only, automatic with the model) ----
SHADOW_UNIT = guest_build_inputs.SHADOW_PRODUCER_UNIT
SHADOW_OUTPUT = 'shadow_producer.o'
# The projected-shadow producer and light lifetime owners of public A7 src/core2/1E7F6A0.c and src/core2/1EA1DA0.c
# (membership; the measured object order is the order). The owners add force code and one literal contribution only, so
# the model helper/literal tail still closes the image.
SHADOW_REPLACEMENTS = guest_build_inputs.UNITS[SHADOW_UNIT].force_definitions
# Reviewed guarded-divisor source53 (SHADOW_DIVISOR_COMPILE_53) and the unchanged49 header; root installs the header
# unchanged. The superseded shadow49 and corrected source49a bytes are recorded history, not admission inputs.
SHADOW_ACCEPTED_INPUTS = (
    ('patches/shadow_producer.c', '7f0273a1c55c13ccfbd8b59fe435556f428276e51137111e02759556bf02d0a7'),
    ('patches/shadow_producer.h', '8296e7d104c45837874c3bcf038fc6603a54a4569a15d2554012b907f8971efc'))
# The source includes only its private header; that header includes the two canonical direct A7 declarations of the one
# patch header view (view-relative). These are what the catalog row declares, never the compiler's full transitive
# closure, which root qualifies.
SHADOW_LOCAL_HEADERS = ('patches/shadow_producer.h',)
SHADOW_PUBLIC_HEADERS = ('lib/ultralib/include/ultra64.h', 'include/vector.h', 'include/core2/1EA1DA0.h',
                         'include/core2/1EC8070.h', 'include/core2/1ECA640.h', 'include/core2/1ECB9F0.h')
# Seven original data identities (identity only, symbol_size 0): never a table length, allocation bound, copy or new patch
# storage. Each address belongs to its source owners.
SHADOW_DATA = ('D_8011A2F8', 'D_8011A350', 'D_8011A9CC', 'D_8011A9D8', 'D_8011A9E0', 'D_80127658', 'D_8012AB00')
SHADOW_DATA_OWNERS = {'D_8011A2F8': ('func_800A5EC4',), 'D_8011A350': ('func_800A5EC4',),
                      'D_8011A9CC': ('func_800C8A98',), 'D_8011A9D8': ('func_800C8A98',),
                      'D_8011A9E0': ('func_800C8A98',), 'D_80127658': ('func_800A6250',),
                      'D_8012AB00': ('func_800C8A98', 'func_800C90AC', 'func_800C90D0', 'func_800C90F4')}
# Normalized original provenance (original ELF section index, section). Provenance only: never a newly emitted ELF section
# or a runtime relocation map.
SHADOW_DATA_ORIGINS = {'D_8011A2F8': (16, '.core2'), 'D_8011A350': (16, '.core2'), 'D_8011A9CC': (16, '.core2'),
                       'D_8011A9D8': (16, '.core2'), 'D_8011A9E0': (16, '.core2'), 'D_80127658': (18, '.core2_bss'),
                       'D_8012AB00': (18, '.core2_bss')}
# D_80127658 already has its one absolute row (.absolute_boot_data); the later connected packet adds each other name once
# through the existing absolute-original binding loop.
SHADOW_DATA_BOUND = ('D_80127658',)
# Source-backed views (bytes; 0 means address only, no list extent): view extents, never allocation maxima.
SHADOW_DATA_VIEWS = {
    'D_8011A2F8': ('display list called before the compositor strips; command word = address - 0x80000000', 0),
    'D_8011A350': ('display list called after the compositor strips; command word = address - 0x80000000', 0),
    'D_8011A9CC': ('func_800C8CB8 initial-value prefix', 12),
    'D_8011A9D8': ('func_800C8D4C initial-value prefix', 8),
    'D_8011A9E0': ('func_800C8E84 initial-value prefix', 12),
    'D_80127658': ('original Gfx cursor word', 4),
    'D_8012AB00': ('light record Vector pointer word', 4)}
_shadow_data_tables_agree = set(SHADOW_DATA_OWNERS) == set(SHADOW_DATA_ORIGINS) == set(SHADOW_DATA_VIEWS) == set(SHADOW_DATA)
assert _shadow_data_tables_agree, 'shadow data: seven original identities'
# The eight existing same-image services (four guest BK shadow helpers, four compositor helpers) and the existing
# draw_boundaries.c DE448 owner: actual direct JAL targets, never new helpers, native imports or aliases.
SHADOW_BK_SERVICES = ('tooie_bk_shadow_route', 'tooie_bk_shadow_light_event', 'tooie_bk_shadow_begin',
                      'tooie_bk_shadow_end')
SHADOW_COMPOSITOR_SERVICES = ('tooie_shadow_rectangle_args', 'tooie_shadow_mode_begin', 'tooie_shadow_mode_end',
                              'tooie_shadow_complete')
SHADOW_SAME_IMAGE = (PLAYER_DRAW_OWNER,) + SHADOW_BK_SERVICES + SHADOW_COMPOSITOR_SERVICES
# The one public OS callee keeps the existing measured runtime route (OS_DISPOSITION); no new native stub.
SHADOW_OS_CALLS = ('osVirtualToPhysical',)
assert set(SHADOW_OS_CALLS) <= set(OS_CALLS), 'shadow OS callee uses the existing route'
# selected.syms identities (reference section index, section, VRAM, bytes), SHADOW_REFERENCE_AND_LITERAL_FACTS_49: the nine
# replaced originals, DE448's original row and the 74 original callees. func_* rows are bound by their name's VRAM; every
# aliased name carries its normalized address.
_SHADOW_CORE2_FUNCTION_BYTES = (
    ('func_800A5DB0', 276), ('func_800A5EC4', 784), ('func_800A6250', 1952), ('func_800A69F0', 308),
    ('func_800A6B24', 648), ('func_800C8A98', 236), ('func_800C90AC', 36), ('func_800C90D0', 36), ('func_800C90F4', 40),
    ('func_8008CA74', 36), ('func_80092738', 12), ('func_80092B04', 124), ('func_80092BDC', 12), ('func_80092BE8', 12),
    ('func_80092E80', 36), ('func_8009BFCC', 12), ('func_800A06E8', 44), ('func_800A61D4', 124), ('func_800A7180', 12),
    ('func_800AE708', 280), ('func_800B2354', 40), ('func_800B27E0', 28), ('func_800B2840', 12), ('func_800C6A7C', 252),
    ('func_800C8760', 44), ('func_800C878C', 44), ('func_800C8800', 60), ('func_800C8898', 104), ('func_800C89A8', 48),
    ('func_800C8CB8', 148), ('func_800C8D4C', 264), ('func_800C8E84', 132), ('func_800D674C', 960),
    ('func_800DE448', 80), ('func_800DF330', 12), ('func_800DF41C', 12), ('func_800DF540', 52), ('func_800DF72C', 12),
    ('func_800DF830', 12), ('func_800E4190', 60), ('func_800E7CF4', 88), ('func_800EE780', 52), ('func_800EE7F8', 28),
    ('func_800EE97C', 112), ('func_800EEAA4', 48), ('func_800EF04C', 52), ('func_800EF174', 68), ('func_800EF334', 52),
    ('func_800EFA4C', 32), ('func_800EFB24', 52), ('func_800EFD24', 24), ('func_800F10B4', 228), ('func_800F1988', 256),
    ('func_800F23D0', 132), ('func_800F254C', 356), ('func_800F274C', 136), ('func_800F27D4', 360), ('func_800F53D0', 20),
    ('func_800F5410', 44), ('func_800F554C', 44), ('func_800F5680', 44), ('func_800F5BC4', 44))
_SHADOW_CORE1_FUNCTION_BYTES = (('func_80013A7C', 36), ('func_8001575C', 12), ('func_80019CD4', 92))
SHADOW_REFERENCES = {name: (2, '.core2', int(name[len('func_'):], 16), size) for name, size in _SHADOW_CORE2_FUNCTION_BYTES}
SHADOW_REFERENCES.update({name: (1, '.core1', int(name[len('func_'):], 16), size)
                          for name, size in _SHADOW_CORE1_FUNCTION_BYTES})
SHADOW_REFERENCES.update({
    '_babackpack_entrypoint_1': (2, '.core2', 0x800844F0, 8),
    '_babackpack_entrypoint_2': (2, '.core2', 0x800844F8, 8),
    '_babackpack_get_scale': (2, '.core2', 0x80084520, 8),
    '_bapreload_entrypoint_1': (2, '.core2', 0x80084F40, 8),
    '_gclightsDll_entrypoint_0': (2, '.core2', 0x80087E88, 8),
    '_gclightsDll_entrypoint_1': (2, '.core2', 0x80087E90, 8),
    '_gclightsDll_entrypoint_2': (2, '.core2', 0x80087E98, 8),
    'baroll_get': (2, '.core2', 0x8009C53C, 12),
    'mlAbsF': (2, '.core2', 0x800F2100, 8),
    'mlMtxGet': (1, '.core1', 0x80018AD0, 216),
    'mlMtxRotPitch': (1, '.core1', 0x80018F50, 152),
    'mlMtxRotRoll': (1, '.core1', 0x8001907C, 148),
    'mlMtxRotYaw': (1, '.core1', 0x80018FE8, 148),
    'osVirtualToPhysical': (1, '.core1', 0x8002E330, 124),
    'sqrtf': (1, '.core1', 0x8002DCA0, 8),
    'vector_begin': (2, '.core2', 0x800B28C4, 8),
    'vector_end': (2, '.core2', 0x800B296C, 8),
    'vector_index_of': (2, '.core2', 0x800B28E8, 64),
    'vector_push_back': (2, '.core2', 0x800B2974, 228)})
SHADOW_ORIGINAL_CALLS = tuple(name for name in SHADOW_REFERENCES
                              if name not in SHADOW_REPLACEMENTS and name != PLAYER_DRAW_OWNER)
SHADOW_IMPORTS = SHADOW_DATA + SHADOW_SAME_IMAGE + SHADOW_ORIGINAL_CALLS
assert len(SHADOW_REFERENCES) == 84 and len(SHADOW_ORIGINAL_CALLS) == 74, (
    'shadow references: nine replaced originals, DE448 and 74 original callees')
assert len(set(SHADOW_IMPORTS)) == len(SHADOW_IMPORTS) == 90, (
    'shadow imports: 7 data, DE448, 8 existing services and 74 original callees')
_shadow_reference_fact_rows = len(SHADOW_REFERENCES) + len(SHADOW_DATA) + len(SHADOW_BK_SERVICES + SHADOW_COMPOSITOR_SERVICES)
assert _shadow_reference_fact_rows == 99, 'shadow normalized reference facts: 90 imports and 9 replaced originals'
assert set(SHADOW_OS_CALLS) <= set(SHADOW_ORIGINAL_CALLS), 'the OS callee keeps its original reference row'
# The one source literal pool (.rodata.cst4, alignment 4; its bytes are measured, never capped). Source f32 constants as compiled: 0.01, 0.4,
# 1.0, 304, 228, 0.1, 0.99, 2000 and 255. It is the second contribution to the existing .tooie_model_literals owner; the
# model's own 28-byte pool stays separate. Both pools' words are measured; the constants above are history.
SHADOW_LITERAL_SECTION = '.rodata.cst4'
SHADOW_LITERAL_ALIGNMENT = 4
# Root SHADOW_DIVISOR_COMPILE_53 (compile/layout record) object identity, layout, frame and call facts: func_800A5EC4
# grows 668 -> 676 bytes, every later owner offset is +8 from49, and all frames, JALR counts and call sequences equal
# SHADOW_PRODUCER_COMPILE_49; the eight other bodies match49 except 19 verified local R_MIPS_26 jump relocations (not
# raw-byte equality). The verified historical SHADOW_REFERENCE_AND_LITERAL_FACTS_49 record (reference_record_sha256)
# owns the original identities, pool words and owner-relative literal routes only; its old global force offsets are not
# the current layout. ACTOR1/PRE1 only: (offset, bytes, frame, JALR sites) per owner, its
# direct JAL targets in object order (including calls to other owners), the pool words and the literal routes (owner,
# owner offset, kind, pool offset). A frame is per invocation only. The OFF object digest is a recorded fact of the empty
# BK-OFF object, which this module never builds.
SHADOW_MEASURED = dict(
    object_sha256='f11e7f7f0e2b8e95fa1e11fd9380133e2082c08dd147d0554508ec16dd184df4',
    off_object_sha256='f7019846f9e990534faa1d718b8297a42003a81cb1d15f7660715dbeb58c529f',
    compile_record_sha256='e2c3c88d6030b2919c7fb473a0b0d2a836d08e1bec1561e0184eeef0cd45ecc1',
    depfile_sha256='b9670214a45fe73514a036a7d683ecc129ebb8664c97606cfcbecfd2baabd12f',
    layout_record_sha256='e2c3c88d6030b2919c7fb473a0b0d2a836d08e1bec1561e0184eeef0cd45ecc1',
    reference_record_sha256='9b756240088e052f0c9cbae9ad50d8b0b596be373e329f7e09eb2a2c215fc2f2',
    force_bytes=5376,
    literal_bytes=40,
    literal_alignment=4,
    literal_words=(0x3C23D70A, 0x3ECCCCCD, 0x3F800000, 0x43980000, 0x43640000, 0x3DCCCCCD, 0x3F7D70A4, 0x44FA0000,
                   0x3F800000, 0x437F0000),
    layout={'func_800A5DB0': (0, 360, 120, 0), 'func_800A5EC4': (360, 676, 64, 0), 'func_800A6250': (1036, 2912, 488, 0),
            'func_800A69F0': (3948, 340, 88, 0), 'func_800A6B24': (4288, 648, 160, 0),
            'func_800C8A98': (4936, 256, 32, 0), 'func_800C90AC': (5192, 56, 24, 0), 'func_800C90D0': (5248, 56, 24, 0),
            'func_800C90F4': (5304, 72, 32, 0)},
    calls={
        'func_800A5DB0': ('func_800EE7F8', 'func_800F10B4', 'func_800F554C', 'func_800F5680', 'func_800F1988',
                          'func_800EF334', 'func_800EE780', 'func_800DF830', 'func_800D674C', 'tooie_bk_shadow_begin',
                          'func_800DE448', 'tooie_bk_shadow_end'),
        'func_800A5EC4': ('tooie_shadow_mode_begin', 'osVirtualToPhysical', 'tooie_shadow_mode_end'),
        'func_800A6250': (
            'func_800F53D0', 'func_800F5410', '_bapreload_entrypoint_1', 'func_800D674C', 'func_80092B04',
            'func_800F274C', 'func_800EEAA4', 'func_80013A7C', 'func_800EE97C', 'func_800F254C', 'func_800F23D0',
            'func_800EEAA4', 'func_80019CD4', 'func_80092BE8', 'mlMtxRotYaw', 'func_8009BFCC', 'mlMtxRotPitch',
            'baroll_get', 'mlMtxRotRoll', 'mlMtxGet', 'func_800F27D4', 'func_8008CA74', 'func_800DF41C',
            'func_80092E80', 'func_800DF72C', 'func_800DF330', 'func_800B27E0', 'func_800B27E0', 'func_80092E80',
            'func_800AE708', 'func_800DF72C', 'func_800A06E8', 'func_800DF540', 'func_800A61D4', 'func_800A7180',
            'func_8001575C', 'func_80092BDC', 'tooie_bk_shadow_begin', 'func_800DE448', 'tooie_bk_shadow_end',
            'func_80092738', '_babackpack_entrypoint_2', 'func_800DF540', 'func_800A61D4', '_babackpack_get_scale',
            '_babackpack_entrypoint_1', 'tooie_bk_shadow_begin', 'func_800DE448', 'tooie_bk_shadow_end',
            'func_800A7180', 'func_800E7CF4', 'func_800B2840', 'func_800B2354', 'func_80092BDC')
            + ('func_800F23D0', 'func_800EF04C') * 8 + ('func_800E4190',) * 8
            + ('func_8001575C', 'tooie_shadow_rectangle_args', 'func_800A5EC4', 'tooie_shadow_complete'),
        'func_800A69F0': ('func_800EE7F8', 'mlAbsF', 'func_800F5680', 'func_800A6250', 'func_800EE7F8', 'func_800EF174',
                          'func_800C6A7C', 'func_800A6250'),
        'func_800A6B24': ('func_800F5BC4', 'func_800EF04C', 'func_800C8760', 'func_800C89A8', 'func_800C8800',
                          'func_800C8898', 'func_800EFB24', 'sqrtf', 'tooie_bk_shadow_route', 'func_800A69F0',
                          'func_800C878C', 'func_800EFD24', 'func_800EFA4C', 'tooie_bk_shadow_route', 'func_800A69F0'),
        'func_800C8A98': ('vector_begin', 'vector_end', 'vector_push_back', 'vector_index_of', 'func_800C8CB8',
                          'func_800C8D4C', 'func_800C8E84', 'tooie_bk_shadow_light_event'),
        'func_800C90AC': ('tooie_bk_shadow_light_event', '_gclightsDll_entrypoint_0'),
        'func_800C90D0': ('tooie_bk_shadow_light_event', '_gclightsDll_entrypoint_1'),
        'func_800C90F4': ('tooie_bk_shadow_light_event', '_gclightsDll_entrypoint_2')},
    internal_calls={'func_800A6250': {'func_800A5EC4': 1}, 'func_800A69F0': {'func_800A6250': 2},
                    'func_800A6B24': {'func_800A69F0': 2}},
    literal_routes=(
        ('func_800A6250', 164, 'R_MIPS_HI16', 0), ('func_800A6250', 168, 'R_MIPS_LO16', 0),
        ('func_800A6250', 188, 'R_MIPS_HI16', 4), ('func_800A6250', 192, 'R_MIPS_LO16', 4),
        ('func_800A6250', 304, 'R_MIPS_HI16', 8), ('func_800A6250', 308, 'R_MIPS_LO16', 8),
        ('func_800A6250', 2544, 'R_MIPS_HI16', 12), ('func_800A6250', 2548, 'R_MIPS_LO16', 12),
        ('func_800A6250', 2592, 'R_MIPS_HI16', 16), ('func_800A6250', 2596, 'R_MIPS_LO16', 16),
        ('func_800A69F0', 84, 'R_MIPS_HI16', 20), ('func_800A69F0', 88, 'R_MIPS_LO16', 20),
        ('func_800A69F0', 108, 'R_MIPS_HI16', 24), ('func_800A69F0', 112, 'R_MIPS_LO16', 24),
        ('func_800A6B24', 72, 'R_MIPS_HI16', 28), ('func_800A6B24', 80, 'R_MIPS_LO16', 28),
        ('func_800A6B24', 188, 'R_MIPS_HI16', 32), ('func_800A6B24', 192, 'R_MIPS_LO16', 32),
        ('func_800A6B24', 196, 'R_MIPS_HI16', 36), ('func_800A6B24', 200, 'R_MIPS_LO16', 36)))
SHADOW_MEASUREMENT_RECORDS = ('compile_record_sha256', 'layout_record_sha256', 'reference_record_sha256', 'depfile_sha256',
                              'off_object_sha256')
_shadow_layout_bytes = sum(row[1] for row in SHADOW_MEASURED['layout'].values())
assert _shadow_layout_bytes == SHADOW_MEASURED['force_bytes'] == 5376, 'shadow measured owners tile the 5376-byte force section'
_shadow_pool_words = SHADOW_MEASURED['literal_words']
_shadow_pool_is_bounded = len(_shadow_pool_words) * 4 == SHADOW_MEASURED['literal_bytes']
assert _shadow_pool_is_bounded, 'shadow measured pool: ten source words in 40 bytes'
_shadow_routes_in_pool = all(pool_offset % 4 == 0 and pool_offset < SHADOW_MEASURED['literal_bytes']
                             for _, _, _, pool_offset in SHADOW_MEASURED['literal_routes'])
assert len(SHADOW_MEASURED['literal_routes']) == 20 and _shadow_routes_in_pool, 'shadow measured literal routes'
_shadow_called = {callee for sequence in SHADOW_MEASURED['calls'].values() for callee in sequence}
_shadow_expected_called = (set(SHADOW_IMPORTS) - set(SHADOW_DATA)) | {'func_800A5EC4', 'func_800A6250', 'func_800A69F0'}
assert _shadow_called == _shadow_expected_called, (
    'shadow measured calls reach every call import and the three internal owner entries',
    sorted(_shadow_called ^ _shadow_expected_called))
# Frozen retired native transport: the twelve BK producer/light rows of tools/baseline/bk_shadow_attach_hooks.py HOOKS, in
# that order, then the four compositor transports. All sixteen sit in these nine owners, which now make the calls
# lexically; a revived row would double-apply a helper. A66C4 is one join with two predecessors, the allocator event is
# positive-return only and the three lifetime resets are at function entry.
SHADOW_RETIRED_SOURCE = ('tools/baseline/bk_shadow_attach_hooks.py HOOKS (twelve BK producer/light rows) and the four '
                         'shadow compositor transports (A69D4 full frame, A69DC completion, A5F84/A6180 mode scope)')
SHADOW_RETIRED_HOOKS = (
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
    ('func_800A5EC4', 0x800A6180, 'baseline_shadow_mode_end'))
SHADOW_RETIRED_FAMILIES = ('producer',) * 8 + ('light',) * 4 + ('compositor',) * 4
SHADOW_RETIRED_WRAPPERS = tuple(dict.fromkeys(name for _, _, name in SHADOW_RETIRED_HOOKS))
_shadow_retired_owners = {func for func, _, _ in SHADOW_RETIRED_HOOKS}
_shadow_inventory_complete = (len(SHADOW_RETIRED_HOOKS) == len(SHADOW_RETIRED_FAMILIES) == 16
                              and len(SHADOW_RETIRED_WRAPPERS) == 14
                              and _shadow_retired_owners <= set(SHADOW_REPLACEMENTS))
assert _shadow_inventory_complete, 'frozen shadow retirement inventory: sixteen transports in the nine owners'
# Named occupants that may share a retired seam's PC (bk_shadow_attach_hooks.COMPOSABLE): the diagnostic observer's route
# markers coexist with BK; the P04b/N3 attachment hooks are never selected with BK. Inventory and placement only.
SHADOW_COLOCATED_OBSERVERS = (
    ('func_800A6B24', 0x800A6CF0, 'baseline_shadow_local', True),
    ('func_800A6B24', 0x800A6D60, 'baseline_shadow_fallback', True),
    ('func_800A6250', 0x800A66BC, 'baseline_cpu625_attach_begin', False),
    ('func_800A6250', 0x800A66C4, 'baseline_cpu625_attach_end', False))
SHADOW_JOIN_OWNER = 'func_800A6250'
SHADOW_JOIN_LABEL = 'L_800A66C4'
SHADOW_ALLOCATOR = 'func_800C8A98'
SHADOW_ALLOCATOR_RETURN_SEAM = (0x800C8B74, 0x800C8B78)
SHADOW_LIFETIME_ENTRIES = ('func_800C90AC', 'func_800C90D0', 'func_800C90F4')


def _billboard_relocations(pivot):
    calls = ('tooie_bk_billboard_entry', pivot, 'mlMtx_push_translation', 'mlMtxRotYaw', 'mlMtxRotPitch', 'mlMtxScale',
             'mlMtxTranslate', 'mlMtxApply', 'tooie_bk_handler_begin', 'mlMtxPop', 'tooie_bk_handler_end')
    rows = {name: {'R_MIPS_26': 1} for name in calls}
    rows.update({name: {'R_MIPS_HI16': 1, 'R_MIPS_LO16': 1} for name in ('D_8012CEAC', 'D_8012CEA8', 'D_8012C948')})
    return rows


# Root GRAPH_OBJECT_MEASUREMENT_01 (ACTOR1/PRE1 only): (offset, bytes, frame, JALR sites) per function, per-function
# import relocations, handler JALs to the defined dispatcher and same-function section J sites.
GEOMETRY_MEASURED = dict(
    object_sha256='9dc325247bc96fddad64106e1d41ca0e6ce8c70dc73fbd313b9f212138ea73a0',
    force_bytes=1532,
    layout={'func_800DE2A4': (0, 156, 40, 2), 'func_800DC634': (156, 340, 56, 0), 'func_800DC740': (496, 340, 56, 0),
            'func_800DC84C': (836, 340, 56, 0), 'func_800DD56C': (1176, 356, 56, 0)},
    relocations={'func_800DE2A4': {'D_8012CF8C': {'R_MIPS_HI16': 1, 'R_MIPS_LO16': 2}},
                 'func_800DC634': _billboard_relocations('func_800193C4'),
                 'func_800DC740': _billboard_relocations('func_800DC580'),
                 'func_800DC84C': _billboard_relocations('func_800DC5BC'),
                 'func_800DD56C': {'tooie_bk_selector_begin': {'R_MIPS_26': 1},
                                   'D_8012C850': {'R_MIPS_HI16': 1, 'R_MIPS_LO16': 1},
                                   'tooie_bk_selector_child': {'R_MIPS_26': 2},
                                   'tooie_bk_selector_end': {'R_MIPS_26': 1}}},
    internal_calls={'func_800DC634': 1, 'func_800DC740': 1, 'func_800DC84C': 1, 'func_800DD56C': 2},
    local_jumps={'func_800DC634': 1, 'func_800DC740': 1, 'func_800DC84C': 1, 'func_800DD56C': 3})


def data_names(actor_palette):
    """Original data imports under the ACTOR selection; each stays its one external identity."""
    return DATA_ALWAYS + (ACTOR_DATA if actor_palette else ())


def guest_data(actor_palette, pre_background):
    return (GUEST_DATA_ALWAYS + (('tooie_render_bridge_state',) if actor_palette else ())
            + (('tooie_pre_background',) if actor_palette and pre_background else ()))


def guest_functions(actor_palette):
    return GUEST_FUNCTIONS_ALWAYS + ((ACTOR_FUNCTION,) if actor_palette else ())


def expected_imports(actor_palette, pre_background):
    """The exact undefined-symbol closure of the object under the explicit profile."""
    return (set(data_names(actor_palette)) | set(guest_data(actor_palette, pre_background))
            | set(guest_functions(actor_palette)) | set(SELECTED_ORIGINALS) | set(EXTERNAL_CALLS) | set(OS_CALLS))


def _words(elf, symbol):
    code = elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value'] + symbol['st_size']]
    assert symbol['st_size'] > 0 and symbol['st_size'] % 4 == 0 and len(code) == symbol['st_size'], symbol.name
    return [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]


def _frame(elf, symbol):
    """Frame facts of one function. Records its indirect call (JALR) offsets; refuses any indirect jump (jr other
    than $ra, so no jump table) and any GP use."""
    words = _words(elf, symbol)
    jalr = [4 * i for i, w in enumerate(words) if w >> 26 == 0 and w & 63 == 9]
    assert not any(w >> 26 == 0 and w & 63 == 8 and (w >> 21 & 31) != 31 for w in words), (
        'model has no indirect jump or jump table (only jr $ra)', symbol.name)
    assert not any((w >> 26 in (15, 32, 33, 35, 36, 37, 40, 41, 43, 49, 53, 57, 61)) and
                   ((w >> 16 & 31) == 28 if w >> 26 == 15 else (w >> 21 & 31) == 28) for w in words), (
        'model GP dependency', symbol.name)
    frame = max((0x10000 - (w & 0xFFFF) for w in words if w >> 16 == 0x27BD and w & 0x8000), default=0)
    saves_ra = any(w >> 26 == 43 and (w >> 21 & 31) == 29 and (w >> 16 & 31) == 31 for w in words)
    return dict(frame=frame, saves_ra=saves_ra, bytes=symbol['st_size'], indirect_call_sites=jalr)


def _object_relocations(elf, functions):
    """Relocations of the allocated code. A named target is an undefined import, tallied by kind; a named R_MIPS_26
    is a direct JAL. A local (section or STB_LOCAL) R_MIPS_26 is either same-function J control flow or a JAL to one
    of the object's own source statics; a local HI16/LO16 addresses only the object literal pool."""
    tally, calls, local = {}, {}, dict(jumps=0, literal_addresses=0)
    members = {}
    for symbol in functions:
        members.setdefault(symbol['st_shndx'], []).append(symbol)
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        assert applied.name in (FORCE_SECTION, HELPERS), ('model relocation section', applied.name)
        table, code = elf.get_section(section['sh_link']), applied.data()
        for item in section.iter_relocations():
            kind, offset = item['r_info_type'], item['r_offset']
            target = table.get_symbol(item['r_info_sym'])
            assert kind in RELOCATION_NAMES, ('model relocation kind', target.name, kind)
            owner = [s for s in members.get(section['sh_info'], ())
                     if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owner) == 1, ('model relocation inside one function', applied.name, offset)
            owner = owner[0]
            word = int.from_bytes(code[offset:offset + 4], 'big')
            if target['st_info']['type'] != 'STT_SECTION' and target['st_info']['bind'] != 'STB_LOCAL':
                assert target.name and target['st_shndx'] == 'SHN_UNDEF', ('model named relocation is an import', target.name)
                assert kind != 4 or word >> 26 == 3, ('model named R_MIPS_26 is a direct JAL', owner.name, target.name)
                row = tally.setdefault(target.name, {})
                row[RELOCATION_NAMES[kind]] = row.get(RELOCATION_NAMES[kind], 0) + 1
                continue
            index = target['st_shndx']
            assert isinstance(index, int), ('model local relocation target', target.name)
            if kind == 4:
                destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
                if word >> 26 == 2:
                    assert (index == section['sh_info']
                            and owner['st_value'] <= destination < owner['st_value'] + owner['st_size']), (
                        'Only same-function local J control flow', owner.name)
                    local['jumps'] += 1
                else:
                    callee = [s for s in members.get(index, ()) if s['st_value'] == destination and s['st_info']['bind'] == 'STB_LOCAL']
                    assert word >> 26 == 3 and len(callee) == 1, (
                        'model local JAL calls one source static', owner.name, hex(destination))
                    key = owner.name + '->' + callee[0].name
                    calls[key] = calls.get(key, 0) + 1
            else:
                assert elf.get_section(index).name.startswith('.rodata'), (
                    'model local HI16/LO16 addresses only its literal pool', owner.name)
                local['literal_addresses'] += 1
    return tally, dict(local, calls=calls)


def _object_facts(elf, actor_palette, pre_background):
    unit = guest_build_inputs.UNITS[UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    binding = {s.name: s['st_info']['bind'] for s in functions}
    assert len(binding) == len(functions) and set(binding.values()) <= {'STB_GLOBAL', 'STB_LOCAL'}, binding
    definitions = sorted(name for name, bind in binding.items() if bind == 'STB_GLOBAL')
    private = sorted(name for name, bind in binding.items() if bind == 'STB_LOCAL')
    assert definitions == sorted(unit.public_definitions) == sorted(REPLACEMENTS), ('model public definition', definitions)
    assert unit.local_definitions is None and ROLE in private, (
        'model private helpers are the object\'s own statics, the bit40 role among them', private)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert (all(placed[name] == FORCE_SECTION for name in definitions)
            and all(placed[name] == HELPERS for name in private)), ('model placement', placed)
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    expected = expected_imports(actor_palette, pre_background)
    assert set(imports) == expected, ('model import closure', sorted(set(imports) ^ expected))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('model adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    literal = sorted(name for name in sections if name.startswith('.rodata'))
    required = {FORCE_SECTION, HELPERS}
    assert required <= set(sections) <= required | set(literal) | {'.reginfo', '.MIPS.abiflags'}, (
        'model sections (no stray .text, data, BSS, GOT or small data)', sections)
    assert not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values()), (
        'model has no BSS, common or TLS')
    for name in required:
        assert sections[name]['type'] == 'SHT_PROGBITS' and sections[name]['flags'] & 6 == 6, ('model code section', name)
    pool = []
    for name in literal:
        content = elf.get_section_by_name(name).data()
        assert (sections[name]['type'] == 'SHT_PROGBITS' and not sections[name]['flags'] & 4
                and len(content) % 4 == 0), ('model literals are not code', name)
        pool.append(dict(section=name, alignment=sections[name]['alignment'],
                         words=['0x%08X' % int.from_bytes(content[i:i + 4], 'big') for i in range(0, len(content), 4)]))
    literal_bytes = sum(sections[name]['bytes'] for name in literal)
    relocations, local = _object_relocations(elf, functions)
    data = data_names(actor_palette) + guest_data(actor_palette, pre_background)
    for name in data:
        assert relocations.get(name) and set(relocations[name]) <= {'R_MIPS_HI16', 'R_MIPS_LO16'}, (
            'model data reference is an absolute HI16/LO16 address', name, relocations.get(name))
    for name in expected - set(data):
        assert relocations.get(name) and set(relocations[name]) == {'R_MIPS_26'}, (
            'model call import is a direct R_MIPS_26 call', name, relocations.get(name))
    frames = {s.name: _frame(elf, s) for s in functions}
    main = frames[REPLACEMENTS[0]]
    sites = main['indirect_call_sites']
    assert main['frame'] > 0 and main['saves_ra'], ('model replacement keeps its ordinary frame and $ra restoration', main)
    assert len(sites) == len(CALLBACK_ROLES), ('DE498 has exactly its four source-backed dynamic callback calls', sites)
    assert not any(frames[name]['indirect_call_sites'] for name in private), ('model helpers add no indirect call', frames)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    calls = {name: row['R_MIPS_26'] for name, row in relocations.items() if 'R_MIPS_26' in row}
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions if s.name in private}
    measured = profile == MEASURED_PROFILE
    measured_facts = None
    if measured:
        actual = dict(sizes=sizes, frames={n: f['frame'] for n, f in frames.items()}, offsets=offsets,
                      callback_sites=tuple(sites), helper_bytes=sections[HELPERS]['bytes'], literal_bytes=literal_bytes,
                      calls=calls)
        # Historical compiler shape (MODEL_HEADER_OBJECT_MEASUREMENT_63): recorded, never asserted. The genuine contracts
        # (closure, relocation forms, sections, the four callback sites, ordinary frame, literal bound) are checked above.
        measured_facts = _measured_equal(actual, MEASURED)
    force_order = [s.name for s in sorted((s for s in functions if s.name in definitions), key=lambda s: s['st_value'])]
    return dict(definitions=definitions, private=private, imports=imports, placement=placed,
                allocated_sections=sections, force_order=force_order, frames=frames, sizes=sizes, offsets=offsets,
                literal_bytes=literal_bytes, literal_pool=pool, relocations=relocations, local_relocations=local,
                calls=calls, callback_sites=list(sites),
                callbacks=[dict(source_word=w, role=r, offset=o) for (w, r), o in zip(CALLBACK_ROLES, sites)],
                measured_profile=measured, measured_facts_equal=measured_facts)


def reference_rows(root):
    """The 37 selected.syms rows: 35 original direct functions (with the E4640/DE2A4 same-image providers and the two OS
    names) plus DE448/DE498. DE2A4 keeps its exact original 116-byte row although its provider is now selected."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name in REFERENCE_FUNCTIONS:
        found = [(s, f) for s in sections for f in s.get('functions', []) if f['name'] == name]
        assert len(found) == 1, ('model original reference row exactly once', name, len(found))
        section, function = found[0]
        rows[name] = dict(section=section['name'], vram=hex(function['vram']), bytes=function['size'])
    assert len(rows) == 37, 'model reference rows'
    return rows


def _compile_unit(root, out, run, unit, kept, win, actor_palette, pre_background):
    """Produce one unit from its guest_build_inputs row under the explicit ACTOR/PRE selection and check its actual
    command first: exactly one explicit define of each selection, BK fixed 1, no jump tables and no FP contraction.
    guest_build_inputs.produce_compiles then compiles the row only when its object and depfile are not the producer's
    current success. Returns the row, its argv and that producer result; each caller's object checks run on a hit as
    well as a miss."""
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    row = guest_build_inputs.compile_row(root, out, unit, kept, win,
                                         selection={'TOOIE_ACTOR_PALETTE': actor_palette, 'TOOIE_PRE_BACKGROUND': pre_background})
    argv = [str(x) for x in row.argv]
    for name, value in profile.items():
        assert [a for a in argv if a.split('=')[0] in ('-D' + name, '-U' + name)] == ['-D%s=%d' % (name, value)], (
            'model compile profile: exactly one explicit selection', unit, name, argv)
    assert ('-DTOOIE_BK_PIPELINE=1' in argv and '-fno-jump-tables' in argv and '-ffp-contract=off' in argv
            and not any(a.startswith(('-DTOOIE_BK_PIPELINE=0', '-UTOOIE_BK_PIPELINE')) for a in argv)), (
        'model compile profile', unit, argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    return row, argv, result


def compile_owner(root, out, run, flags, win, actor_palette, pre_background):
    """Produce and check the model object, then its nested geometry, sort, cull/LOD, player and shadow objects, each
    from its guest_build_inputs row (compiled only on a producer miss; every object check runs on a hit as well).

    Inherited -D/-U ACTOR_PALETTE/PRE_BACKGROUND entries must agree with the explicit booleans; only those matching
    copies are removed for this unit, and the row's selection defines then supply exactly one of each. The global
    image flags and every other unit's flags are unchanged."""
    assert type(actor_palette) is bool and type(pre_background) is bool, 'model explicit ACTOR_PALETTE/PRE_BACKGROUND booleans'
    reviewed_inputs = (ACCEPTED_INPUTS + GEOMETRY_ACCEPTED_INPUTS + SORT_ACCEPTED_INPUTS + CULL_ACCEPTED_INPUTS
                       + PLAYER_ACCEPTED_INPUTS + SHADOW_ACCEPTED_INPUTS)
    for path, _ in reviewed_inputs:
        assert (root / path).is_file(), ('model authored input exists (bytes recorded per unit, never pinned)', path)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    kept = []
    for flag in flags:
        text = str(flag)
        name = next((n for n in profile if text.split('=')[0] in ('-D' + n, '-U' + n)), None)
        if name is None:
            kept.append(flag)
            continue
        allowed = ('-D%s=%d' % (name, profile[name]),) + (('-D' + name,) if profile[name] else ())
        assert text in allowed, ('model profile conflicts with an inherited image flag', name, text)
    assert not any(str(f).startswith(('-fomit-frame-pointer', '-fno-omit-frame-pointer', '-momit-leaf-frame-pointer',
                                      '-mno-omit-leaf-frame-pointer')) for f in kept), 'model keeps ordinary frame compilation'
    row, argv, result = _compile_unit(root, out, run, UNIT, kept, win, actor_palette, pre_background)
    with row.object.open('rb') as stream:
        record = _object_facts(ELFFile(stream), actor_palette, pre_background)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, ACCEPTED_INPUTS, 'model')
    digest = sha(row.object)
    record.update(sha256=digest, measured_object_sha256=MEASURED['object_sha256'], source_custody=custody,
                  measured_object_equal=digest == MEASURED['object_sha256'], compile_argv=argv, inputs=inputs,
                  compiled=result['compiled'], dependencies=[str(path) for path in result['dependencies']],
                  profile=profile, actor_palette=actor_palette, pre_background=pre_background,
                  header_closure='inputs: direct declared inputs only; dependencies: actual producer compile '
                                 'prerequisites, object freshness only; root authenticates the full transitive header '
                                 'closure',
                  original_references=reference_rows(root))
    # Link order: the model object, then its nested geometry, sort, cull/LOD, player and shadow objects (all before F's).
    geometry = _geometry_compile(root, out, run, kept, win, actor_palette, pre_background)
    sort = _sort_compile(root, out, run, kept, win, actor_palette, pre_background)
    cull = _cull_compile(root, out, run, kept, win, actor_palette, pre_background)
    player = _player_compile(root, out, run, kept, win, actor_palette, pre_background)
    shadow = _shadow_compile(root, out, run, kept, win, actor_palette, pre_background)
    # The one model literal owner validates both actual pool contributions at the link; linked reads them from here.
    model_literals = _literal_contribution(UNIT, record, 'model object pool: words and bytes measured from this object')
    shadow_literals = _literal_contribution(SHADOW_UNIT, shadow,
                                            'shadow object pool: words and bytes measured from this object')
    record['literal_contributions'] = (model_literals, shadow_literals)
    return {UNIT: record, GEOMETRY_UNIT: geometry, SORT_UNIT: sort, CULL_UNIT: cull, PLAYER_UNIT: player,
            SHADOW_UNIT: shadow}


def force_order(record):
    """The model's one replacement, at its measured same-link force contribution span (no successor order is assumed)."""
    return list(record['force_order'])


def private_names(model):
    """Generated private-name key -> authenticated codegen name of each source static."""
    local = model['helpers']['local_names']
    return {key: g for key, base in PRIVATE_NAMES for g, n in local.items() if n == base}


def linked(elf, prior_end, record, shared_force, *, owned):
    """Model appended layout after G's own tail (prior_end); the model closes the image.

    Order: the helper section, then the one bounded literal section holding the model's and the nested shadow's actual
    pool contributions (record['literal_contributions'], attached by compile_owner). shared_force is the same-link
    attribution of the shared force section (prepare_camera_bridge.prepare_image): the model's one replacement is its own
    attributed member and span, wherever the link order places it. Force code adds no appended section, so the model
    still closes the image."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = force_order(record)
    measured, span = list(shared_force['members'].get(UNIT, ())), shared_force['spans'].get(UNIT)
    assert sorted(force) == sorted(REPLACEMENTS) and measured == force and span, (
        'model replacement is its own same-link force contribution', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    ranges = []
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] == force_index
                and symbol['st_size'] == record['sizes'][name]), ('model linked force replacement', name)
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
    assert ranges[0][0] == span[0] and ranges[-1][1] <= span[0] + span[1], 'model force extent is its contribution span'
    # MODEL-text: the source statics are owner-filtered members of the shared ordinary .text output, one block in
    # their object layout; no address is derived from a neighbour, and the literals follow the G tail directly.
    index = elf.get_section_index(HELPERS)
    assert index is not None, ('model linked section', HELPERS)
    section = elf.get_section(index)
    assert (section['sh_type'] == 'SHT_PROGBITS' and (section['sh_flags'] & 6) == 6 and section['sh_size'] > 0
            and section['sh_addr'] % 4 == 0 and section['sh_addr'] + section['sh_size'] <= prior_end), (
        'model helpers are in the executable .text output before the G tail', HELPERS)
    # Owner filter by object contribution (owned: the same-link map), never by a local name alone.
    members = sorted(owned[UNIT]['functions'], key=lambda s: s['st_value'])
    names, local, addresses = [], {}, {}
    for symbol in members:
        assert (symbol['st_info']['bind'] == 'STB_LOCAL' and symbol['st_value'] % 4 == 0
                and section['sh_addr'] <= symbol['st_value']
                and symbol['st_value'] + symbol['st_size'] <= section['sh_addr'] + section['sh_size']), (
            'model helper is a local word-aligned .text symbol', symbol.name)
        # Codegen names a local function name + '_' + uppercase 8-hex ROM (linked address - origin).
        generated = '%s_%08X' % (symbol.name, symbol['st_value'] - ORIGIN)
        assert symbol['st_size'] == record['sizes'].get(symbol.name) and symbol.name not in local.values(), generated
        names.append(generated)
        local[generated] = symbol.name
        addresses[generated] = symbol['st_value']
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
    assert len(names) == len(record['private']) and sorted(local.values()) == sorted(record['private']), ('model helper membership', local)
    start, end_text = members[0]['st_value'], members[-1]['st_value'] + members[-1]['st_size']
    base = min(record['offsets'][n] for n in record['private'])
    assert all(s['st_value'] - start == record['offsets'][s.name] - base for s in members), (
        'model helpers keep their object layout as one block', {s.name: hex(s['st_value']) for s in members})
    own = {(s.name, s['st_value']) for s in members}
    assert not any(s['st_shndx'] == index and s['st_info']['type'] == 'STT_FUNC' and (s.name, s['st_value']) not in own
                   and start <= s['st_value'] < end_text for s in table), 'no foreign .text function inside the model block'
    helpers = dict(names=names, local_names=local, addresses=addresses, start=start, end=end_text)
    cursor = prior_end
    literals = elf.get_section_by_name(LITERALS)
    literal_record = None
    # The one model literal owner has two concrete contributions, attached by compile_owner from the actual objects: the
    # model's own pool and the nested shadow pool, each measured. The linker may merge equal constants, so the linked
    # extent is bounded by their summed input bytes and must hold exactly their words.
    contributions = list(record['literal_contributions'])
    contributor_units = [entry['unit'] for entry in contributions]
    assert contributor_units == [UNIT, SHADOW_UNIT], ('model literal contributions: the model, then the shadow', contributor_units)
    model_contribution = contributions[0]
    assert model_contribution['bytes'] == record['literal_bytes'], (
        'model literal contribution is its own object pool', model_contribution['bytes'], record['literal_bytes'])
    contributed_bytes = 0
    contributed_alignment = 1
    contributed_words = set()
    for entry in contributions:
        entry_words = {int(word, 16) for word in entry['words']}
        contributed_bytes += entry['bytes']
        contributed_alignment = max(contributed_alignment, entry['alignment'])
        contributed_words |= entry_words
    if contributed_bytes:
        assert literals is not None, ('model literal section is linked', LITERALS)
        content = literals.data()
        address = literals['sh_addr']
        size = literals['sh_size']
        is_data = literals['sh_type'] == 'SHT_PROGBITS' and not literals['sh_flags'] & 4
        follows_helpers = cursor <= address < cursor + 8  # MODEL-text: cursor is the G tail (prior_end), never the .text member end
        aligned = literals['sh_addralign'] >= contributed_alignment and address % contributed_alignment == 0
        bounded = 0 < size <= contributed_bytes and len(content) == size and size % 4 == 0
        assert is_data and follows_helpers and aligned and bounded, (
            'model bounded literals follow the helpers inside the summed contribution bound', hex(address), size,
            contributed_bytes)
        values = [int.from_bytes(content[i:i + 4], 'big') for i in range(0, len(content), 4)]
        words = ['0x%08X' % value for value in values]
        assert set(values) == contributed_words, (
            'model linked literals hold exactly the words of the two contributed source pools', words)
        contributors = [dict(unit=entry['unit'], sections=list(entry['sections']), bytes=entry['bytes'],
                             alignment=entry['alignment'], words=list(entry['words']), provenance=entry['provenance'])
                        for entry in contributions]
        literal_record = dict(ram=address, size=size, alignment=literals['sh_addralign'], padding=address - cursor,
                              words=words, object_bytes=record['literal_bytes'], contributors=contributors,
                              contributed_bytes=contributed_bytes, merged_bytes=contributed_bytes - size,
                              distinct_words=len(contributed_words),
                              contributor_ranges='not separately measured: root measures where each object pool lands '
                                                 'after any constant merge')
        cursor = address + size
    else:
        assert literals is None or not literals['sh_size'], 'model has no literal pool'
    # The model's component end is the final image end: the literal end, or the G tail with no pool.
    end = cursor
    assert end <= CEILING, 'model exceeds the reserved range'
    assert elf.get_section_by_name('.got') is None, 'no GOT'
    for other in elf.iter_sections():
        if other['sh_flags'] & 2 and other['sh_size']:
            assert other['sh_addr'] + other['sh_size'] <= end, ('the model closes the image', other.name)
    actor, pre = record['actor_palette'], record['pre_background']
    same_image = {}
    for name in guest_functions(actor) + SELECTED_ORIGINALS + guest_data(actor, pre):
        symbol = defined.get(name)
        function = name not in guest_data(actor, pre)
        assert symbol is not None and isinstance(symbol['st_shndx'], int), ('model same-image owner resolves', name)
        owner = elf.get_section(symbol['st_shndx'])
        assert (symbol['st_info']['type'] == ('STT_FUNC' if function else 'STT_OBJECT')
                and owner['sh_flags'] & 2 and bool(owner['sh_flags'] & 4) == function
                and ORIGIN <= symbol['st_value'] < end and KNOWN_SECTIONS.get(name, owner.name) == owner.name), (
            'model same-image owner kind/section', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    # E4640 keeps its one CAM_PATCH provider; DE2A4 has its one geometry provider.
    for name in SELECTED_ORIGINALS:
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        assert len(providers) == 1, ('selected original keeps exactly one same-image provider', name, len(providers))
    for name in EXTERNAL_CALLS + OS_CALLS + data_names(actor):
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'model original reference stays external', name)
    assert not any(s.name in record['imports'] and s['st_shndx'] == 'SHN_ABS' for s in table), 'the model adds no native import'
    tally = {}
    for section_name in (FORCE_SECTION, HELPERS):
        rel = elf.get_section_by_name('.rel' + section_name)
        if rel is None:
            continue
        symtab = elf.get_section(rel['sh_link'])
        for item in rel.iter_relocations():
            if not any(low <= item['r_offset'] < high for low, high in ranges):
                continue
            target = symtab.get_symbol(item['r_info_sym'])
            if target.name in record['imports']:
                kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
                row = tally.setdefault(target.name, {})
                row[kind] = row.get(kind, 0) + 1
    for name in record['imports']:
        assert tally.get(name) == record['relocations'][name], (
            'model linked relocation route equals the object', name, tally.get(name), record['relocations'][name])
    result = dict(force=force, force_total=len(shared_force['names']), helpers=helpers,
                  literals=literal_record, prior_end=prior_end, image_end=end, profile=dict(record['profile']),
                  actor_palette=actor, pre_background=pre,
                  frames={name: facts['frame'] for name, facts in record['frames'].items()}, frame_facts=record['frames'],
                  callback_sites=record['callback_sites'], callbacks=record['callbacks'], calls=record['calls'],
                  local_relocations=record['local_relocations'], same_image=same_image,
                  external=sorted(EXTERNAL_CALLS + OS_CALLS + data_names(actor)), relocations=tally,
                  unqualified=dict(data_views=list(UNQUALIFIED_DATA_VIEWS),
                                   callbacks='site facts only; dynamic targets are original function-table data',
                                   header_closure=record['header_closure'], behavior='no full DE498 operation claim',
                                   dispatcher='func_800DE2A4 is the same-image model_geometry provider in this image; '
                                              'the model-only fixture keeps it an ordinary declared boundary double, '
                                              'outside that fixture\'s model-only stack bound'))
    result['private_names'] = private_names(result)
    return result


def tables(model, text, text_table):
    """MODEL-text: the model's source statics are rows of the one authenticated shared .text table (prepare_camera_bridge
    text_table), each exactly once at its linked offset under its ROM-suffixed codegen name. The model emits no table of
    its own and filters the .text locals to its own."""
    part = model['helpers']
    members = {row['name']: row for row in text_table['members']}
    assert text_table['section'] == HELPERS and text_table['index'] == text['index'], ('model helper table is .text', text_table['section'])
    for name in part['names']:
        row = members.get(name)
        assert row is not None and part['addresses'][name] - text['ram'] == row['offset'], (
            'model helper is a .text table member at its linked offset', name, row)
    own = {name: source for name, source in text_table.get('local_names', {}).items() if name in part['local_names']}
    assert own == part['local_names'], ('model: its source statics are .text locals by their ROM-suffixed names', own)
    return dict(helpers=dict(section=HELPERS, names=list(part['names'])))


def _providers(text, name):
    return len(re.findall(r'^RECOMP_FUNC void %s\(' % re.escape(name), text, re.M))


def _body(text, name):
    assert _providers(text, name) == 1, ('model generated provider exactly once', name)
    match = re.search(r'^RECOMP_FUNC void %s\([^)]*\)\s*\{\n(.*?)^;?\}' % re.escape(name), text, re.M | re.S)
    assert match, ('model generated body', name)
    return match[1]


def generated(out, text, model):
    """Generated routes of the model functions: one provider per same-image owner and private helper, no copied
    original body, the measured OS call spellings and the four dynamic callback routes (sites, not targets)."""
    calls, lookups = {}, {}
    for name in model['force'] + model['helpers']['names']:
        body = _body(text, name)
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            calls[callee] = calls.get(callee, 0) + 1
        lookups[name] = re.findall(r'LOOKUP_FUNC\((.*?)\)\(rdram, ctx\);', body)
    main = REPLACEMENTS[0]
    assert (len(lookups[main]) == len(model['callback_sites'])
            and not any(lookups[name] for name in model['helpers']['names'])), (
        'model generated dynamic callback routes: exactly the four DE498 sites', lookups)
    for name in model['helpers']['names']:
        assert calls.get(name, 0) >= 1, ('model private helper is called by its codegen name', name)
    for name in guest_functions(model['actor_palette']) + SELECTED_ORIGINALS:
        assert calls.get(name, 0) >= 1 and _providers(text, name) == 1, ('model same-image call and provider', name)
    assert model['actor_palette'] or not calls.get(ACTOR_FUNCTION), 'ACTOR OFF has no palette call'
    for name in EXTERNAL_CALLS:
        assert _providers(text, name) == 0, ('model original stays external; no copied body', name)
    routes = {}
    for name in OS_CALLS:
        plain, suffixed = calls.get(name, 0), calls.get(name + '_recomp', 0)
        assert plain + suffixed == model['calls'][name] and not (plain and suffixed), (
            'model public OS call route', name, plain, suffixed)
        # Only a RECOMP_FUNC definition is an implementation. funcs.h legitimately declares the established external
        # name_recomp prototype (a declaration, not a definition) that the BaselineBootPatch alias binds to.
        assert _providers(text, name) == 0 and _providers(text, name + '_recomp') == 0, (
            'no duplicate OS implementation in the image', name)
        routes[name] = dict(generated_call=name if plain else name + '_recomp', sites=plain + suffixed,
                            disposition=OS_DISPOSITION[name])
    return dict(calls=dict(sorted(calls.items())), os_routes=routes,
                callback_routes=dict(function=main, object_sites=model['callback_sites'], generated=lookups[main],
                                     roles=[role for _, role in CALLBACK_ROLES],
                                     boundary='codegen dynamic LOOKUP routes only; targets are original function-table '
                                              'data, qualified by root operation/provider evidence'))


def registry_rows(out, model):
    """The model's generated registry rows: each name exactly once, in its section slot, no alias/restoration row."""
    hpp = (out / 'camera_registry_data.hpp').read_text()
    force = re.search(r'^#define TOOIE_TRANSITION_FORCE_SECTION (\d+)u$', (out / 'transition_selection_layout.h').read_text(), re.M)
    helper = re.search(r'^#define TOOIE_MODEL_TEXT_SECTION (\d+)u$', (out / 'model_selection_layout.h').read_text(), re.M)
    assert force and helper, 'model registry slots are generated'
    rows = {}
    for name, slot in ([(n, int(force[1])) for n in model['force']]
                       + [(n, int(helper[1])) for n in model['helpers']['names']]):
        found = re.findall(r'baseline_boot_patch_registry::%s,([^}]*)\}' % re.escape(name), hpp)
        assert found == [str(slot)], ('model registry row: once in its slot, no alias or restoration row', name, found)
        rows[name] = slot
    return dict(force_section=int(force[1]), text_section=int(helper[1]), rows=rows)


def data_identity(data, actor_palette):
    """Each original model data name keeps exactly its one absolute owner in the data reference syms. This binds
    names only; no table, size or content is materialized or claimed."""
    rows = {}
    for name in data_names(actor_palette):
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('model original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


# ---- Nested geometry component: object checks, references, compile, link, generated routes, registry and data ----


def _geometry_relocations(elf, functions):
    """Relocations of the geometry code, tallied per owning function. A named undefined target is an import: a data
    HI16/LO16 address or a direct R_MIPS_26 JAL. The only named defined target is this object's own dispatcher DE2A4,
    reached by a direct JAL from a handler (the legitimate dispatcher -> handler -> dispatcher recursion). A section
    symbol R_MIPS_26 is a J that stays inside its originating function. Nothing else is admitted."""
    dispatcher = [s for s in functions if s.name == GEOMETRY_DISPATCHER]
    assert len(dispatcher) == 1, 'model geometry defines its dispatcher once'
    dispatcher = dispatcher[0]
    imports, internal, jumps = {}, {}, {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        assert applied.name == FORCE_SECTION, ('model geometry relocation section', applied.name)
        table, code = elf.get_section(section['sh_link']), applied.data()
        for item in section.iter_relocations():
            kind, offset = item['r_info_type'], item['r_offset']
            target = table.get_symbol(item['r_info_sym'])
            assert kind in RELOCATION_NAMES, ('model geometry relocation kind', target.name, kind)
            owner = [s for s in functions if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owner) == 1, ('model geometry relocation inside one function', offset)
            owner = owner[0]
            word = int.from_bytes(code[offset:offset + 4], 'big')
            destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
            if target['st_info']['type'] == 'STT_SECTION':
                assert (kind == 4 and word >> 26 == 2 and target['st_shndx'] == section['sh_info']
                        and owner['st_value'] <= destination < owner['st_value'] + owner['st_size']), (
                    'model geometry section relocation is only a same-function J', owner.name, hex(destination))
                jumps[owner.name] = jumps.get(owner.name, 0) + 1
            elif target['st_shndx'] == 'SHN_UNDEF':
                assert target.name and (kind != 4 or word >> 26 == 3), (
                    'model geometry import relocation is a data address or a direct JAL', owner.name, target.name)
                row = imports.setdefault(owner.name, {}).setdefault(target.name, {})
                row[RELOCATION_NAMES[kind]] = row.get(RELOCATION_NAMES[kind], 0) + 1
            else:
                assert (target.name == GEOMETRY_DISPATCHER and target['st_info']['bind'] == 'STB_GLOBAL'
                        and kind == 4 and word >> 26 == 3 and owner.name != GEOMETRY_DISPATCHER
                        and target['st_shndx'] == section['sh_info'] and destination == dispatcher['st_value']), (
                    'model geometry defined target is only a handler JAL to its own dispatcher', owner.name, target.name)
                internal[owner.name] = internal.get(owner.name, 0) + 1
    return imports, internal, jumps


def _geometry_object_facts(elf, profile):
    """The geometry object's finite checks: exactly its five global replacements in .recomp_force_patch in source
    order, no private helper, data, literal pool or BSS, the 21-name import closure, the function-specific dynamic call
    counts and the bounded relocation forms. Exact measured facts are asserted only under their ACTOR1/PRE1 profile."""
    unit = guest_build_inputs.UNITS[GEOMETRY_UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    names = [s.name for s in functions]
    assert (len(set(names)) == len(names) and not unit.local_definitions
            and all(s['st_info']['bind'] == 'STB_GLOBAL' for s in functions)), (
        'model geometry defines only global functions (no private helper)', names)
    assert (sorted(names) == sorted(unit.public_definitions) == sorted(unit.force_definitions)
            == sorted(GEOMETRY_REPLACEMENTS)), ('model geometry public definitions', names)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert set(placed.values()) == {FORCE_SECTION}, ('model geometry placement', placed)
    order = [s.name for s in sorted(functions, key=lambda s: s['st_value'])]
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    assert set(imports) == set(GEOMETRY_IMPORTS), (
        'model geometry import closure', sorted(set(imports) ^ set(GEOMETRY_IMPORTS)))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('model geometry adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    assert FORCE_SECTION in sections and set(sections) <= {FORCE_SECTION, '.reginfo', '.MIPS.abiflags'}, (
        'model geometry sections: force code only (no literal pool, text, data, BSS, GOT or small data)', sections)
    assert (sections[FORCE_SECTION]['type'] == 'SHT_PROGBITS' and sections[FORCE_SECTION]['flags'] & 6 == 6
            and not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values())), (
        'model geometry code section', sections)
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, facts in frames.items():
        assert facts['frame'] > 0 and facts['saves_ra'], ('model geometry function keeps its ordinary frame', name, facts)
        assert len(facts['indirect_call_sites']) == GEOMETRY_INDIRECT_CALLS[name], (
            'model geometry dynamic call sites: only the dispatcher two', name, facts['indirect_call_sites'])
    relocations, internal, jumps = _geometry_relocations(elf, functions)
    totals = {}
    for rows in relocations.values():
        for name, row in rows.items():
            entry = totals.setdefault(name, {})
            for kind, count in row.items():
                entry[kind] = entry.get(kind, 0) + count
    assert set(totals) == set(GEOMETRY_IMPORTS), (
        'model geometry relocates every import', sorted(set(totals) ^ set(GEOMETRY_IMPORTS)))
    for name, row in totals.items():
        kinds = {'R_MIPS_HI16', 'R_MIPS_LO16'} if name in GEOMETRY_DATA else {'R_MIPS_26'}
        assert set(row) <= kinds, ('model geometry import relocation kind', name, row)
    assert set(internal) == set(GEOMETRY_REPLACEMENTS) - {GEOMETRY_DISPATCHER}, (
        'model geometry: each handler, never the dispatcher itself, calls DE2A4 directly', internal)
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions}
    direct_calls = {}
    for name in order:
        calls = {target: row['R_MIPS_26'] for target, row in relocations.get(name, {}).items() if 'R_MIPS_26' in row}
        if internal.get(name):
            calls[GEOMETRY_DISPATCHER] = internal[name]
        direct_calls[name] = calls
    measured = profile == MEASURED_PROFILE
    if measured:
        actual = dict(force_bytes=sections[FORCE_SECTION]['bytes'],
                      layout={n: (offsets[n], sizes[n], frames[n]['frame'], len(frames[n]['indirect_call_sites']))
                              for n in order},
                      relocations=relocations, internal_calls=internal, local_jumps=jumps)
        measured_facts = _measured_equal(actual, GEOMETRY_MEASURED)
    else:
        measured_facts = None
    return dict(definitions=sorted(names), force_order=order, imports=imports, placement=placed,
                allocated_sections=sections, frames=frames, sizes=sizes, offsets=offsets, relocations=relocations,
                import_totals=totals, internal_calls=internal, local_jumps=jumps, direct_calls=direct_calls,
                indirect_call_sites={n: frames[n]['indirect_call_sites'] for n in order}, measured_profile=measured,
                measured_facts_equal=measured_facts)


def geometry_reference_rows(root):
    """The fifteen selected.syms identities of the geometry component, each exactly once with its measured section,
    VRAM and size: the five replaced originals (ordinary raw rows, never omitted, ignored, aliased or camera-defined) and
    the ten original math imports (external originals with no guest body)."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name, expected in GEOMETRY_REFERENCES.items():
        found = [(s, f) for s in sections for f in s.get('functions', []) if f['name'] == name]
        assert len(found) == 1, ('model geometry original reference row exactly once', name, len(found))
        section, function = found[0]
        assert (section['name'], function['vram'], function['size']) == expected, (
            'model geometry original reference identity', name, section['name'], hex(function['vram']), function['size'])
        rows[name] = dict(section=section['name'], vram=hex(function['vram']), bytes=function['size'],
                          role='replaced original' if name in GEOMETRY_REPLACEMENTS else 'original import')
    return rows


def _geometry_compile(root, out, run, kept, win, actor_palette, pre_background):
    """Compile and check the geometry object once with the model's flags and explicit ACTOR/PRE selection. The measured
    object digest is compared only under its own ACTOR1/PRE1 profile; any other profile is structurally checked."""
    row, argv, result = _compile_unit(root, out, run, GEOMETRY_UNIT, kept, win, actor_palette, pre_background)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    with row.object.open('rb') as stream:
        record = _geometry_object_facts(ELFFile(stream), profile)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, GEOMETRY_ACCEPTED_INPUTS, 'model geometry')
    digest = sha(row.object)
    measured = record['measured_profile']
    record.update(sha256=digest, source_custody=custody,
                  measured_object_sha256=GEOMETRY_MEASURED['object_sha256'] if measured else None,
                  measured_object_equal=(digest == GEOMETRY_MEASURED['object_sha256']) if measured else None,
                  compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile,
                  actor_palette=actor_palette, pre_background=pre_background,
                  header_closure='inputs: declared authored inputs only (model_geometry.c/.h, model_layout.h, '
                                 'silo_bridge.h, render_bridge.h, npc665_owner.h); dependencies: actual producer '
                                 'compile prerequisites, object freshness only; root authenticates the full 54-path '
                                 'depfile closure (1 source + 53 headers)',
                  original_references=geometry_reference_rows(root))
    return record


def geometry_force_order(record):
    """The geometry five in measured object order, inside their measured same-link force contribution span."""
    return list(record['force_order'])


def geometry_linked(elf, record, shared_force, image_end):
    """The geometry five are the geometry unit's own same-link contribution to the shared force section (shared_force,
    prepare_camera_bridge.prepare_image), in measured object order at their object offsets, wherever the link order
    places it. They add no private section, so the model's helper/literal tail still closes the image. The six guest
    helpers are same-image owners; the ten original math callees and five data names stay external originals."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = geometry_force_order(record)
    measured, span = list(shared_force['members'].get(GEOMETRY_UNIT, ())), shared_force['spans'].get(GEOMETRY_UNIT)
    assert sorted(force) == sorted(GEOMETRY_REPLACEMENTS) and measured == force and span, (
        'model geometry replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    addresses = {}
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_info']['bind'] == 'STB_GLOBAL'
                and symbol['st_shndx'] == force_index and symbol['st_size'] == record['sizes'][name]), (
            'model geometry linked force provider', name)
        assert len([s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']) == 1, (
            'model geometry provider exactly once', name)
        addresses[name] = symbol['st_value']
    base = addresses[force[0]]
    end = base + record['allocated_sections'][FORCE_SECTION]['bytes']
    assert base % 4 == 0 and base == span[0] and end - base == span[1], (
        'model geometry force extent is its contribution span', hex(base), span)
    assert all(addresses[name] - base == record['offsets'][name] for name in force), (
        'model geometry keeps its measured object order and offsets', {n: hex(a) for n, a in addresses.items()})
    assert end <= force_section['sh_addr'] + force_section['sh_size'] and end <= image_end, 'model geometry force extent'
    same_image = {}
    for name in GEOMETRY_GUEST_FUNCTIONS:
        symbol = defined.get(name)
        assert symbol is not None and isinstance(symbol['st_shndx'], int), ('model geometry guest helper resolves', name)
        owner = elf.get_section(symbol['st_shndx'])
        assert (symbol['st_info']['type'] == 'STT_FUNC' and owner['sh_flags'] & 6 == 6
                and ORIGIN <= symbol['st_value'] < image_end), ('model geometry same-image guest helper', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in GEOMETRY_ORIGINAL_CALLS + GEOMETRY_DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'model geometry original reference stays external', name)
    ranges = [(addresses[name], addresses[name] + record['sizes'][name]) for name in force]
    rel = elf.get_section_by_name('.rel' + FORCE_SECTION)
    assert rel is not None, 'model geometry linked relocations'
    symtab = elf.get_section(rel['sh_link'])
    tally, internal = {}, 0
    for item in rel.iter_relocations():
        if not any(low <= item['r_offset'] < high for low, high in ranges):
            continue
        target = symtab.get_symbol(item['r_info_sym'])
        kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
        if target.name in GEOMETRY_IMPORTS:
            row = tally.setdefault(target.name, {})
            row[kind] = row.get(kind, 0) + 1
        elif target.name == GEOMETRY_DISPATCHER:
            assert kind == 'R_MIPS_26', ('model geometry linked dispatcher call', kind)
            internal += 1
    assert tally == record['import_totals'], ('model geometry linked relocation routes equal the object', tally)
    assert internal == sum(record['internal_calls'].values()), ('model geometry linked handler calls to DE2A4', internal)
    return dict(force=force, force_total=len(shared_force['names']),
                section=FORCE_SECTION, ram=base, bytes=end - base, base=hex(base), end=hex(end),
                addresses={name: hex(address) for name, address in addresses.items()},
                extents={name: dict(start=hex(addresses[name]), bytes=record['sizes'][name]) for name in force},
                profile=dict(record['profile']), actor_palette=record['actor_palette'],
                pre_background=record['pre_background'], object_sha256=record['sha256'],
                measured_profile=record['measured_profile'], measured_object_equal=record['measured_object_equal'],
                frames={name: record['frames'][name]['frame'] for name in force}, frame_facts=record['frames'],
                indirect_call_sites=record['indirect_call_sites'], direct_calls=record['direct_calls'],
                internal_calls=record['internal_calls'], local_jumps=record['local_jumps'], relocations=tally,
                same_image=same_image, external=sorted(GEOMETRY_ORIGINAL_CALLS + GEOMETRY_DATA),
                data_views=geometry_data_views(), tables=geometry_table_facts(),
                helper_tail='none: no helper, literal or state section; the model helper/literal tail and its four '
                            'private helpers are unchanged',
                unqualified=geometry_unresolved())


def geometry_generated(out, text, geometry):
    """Generated routes of the five geometry providers: each provider exactly once, the dispatcher's two dynamic LOOKUP
    routes and none elsewhere, each body's direct calls equal to its object JALs (the handlers reach the same-image
    dispatcher), one same-image provider per guest helper and no copied original math body. LOOKUP targets are original
    function-table data; their routing to the selected providers stays root qualification."""
    calls, lookups = {}, {}
    for name in geometry['force']:
        body = _body(text, name)
        found = {}
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            found[callee] = found.get(callee, 0) + 1
        calls[name] = found
        lookups[name] = re.findall(r'LOOKUP_FUNC\((.*?)\)\(rdram, ctx\);', body)
        assert len(lookups[name]) == len(geometry['indirect_call_sites'][name]), (
            'model geometry generated dynamic routes equal the object JALR sites', name, lookups[name])
        assert found == geometry['direct_calls'][name], ('model geometry generated direct calls equal the object', name, found)
    for name in GEOMETRY_GUEST_FUNCTIONS:
        assert _providers(text, name) == 1, ('model geometry same-image guest helper provider', name)
    for name in GEOMETRY_ORIGINAL_CALLS:
        assert _providers(text, name) == 0, ('model geometry original stays external; no copied body', name)
    return dict(calls=calls,
                dynamic_routes=dict(function=GEOMETRY_DISPATCHER,
                                    object_sites=geometry['indirect_call_sites'][GEOMETRY_DISPATCHER],
                                    generated=lookups[GEOMETRY_DISPATCHER],
                                    boundary='codegen dynamic LOOKUP routes only; targets are current handler table '
                                             'D_8012CF8C entries (original table data), qualified by root '
                                             'generation/native routing evidence'))


def geometry_registry_rows(out, geometry):
    """Each geometry provider's generated registry row: once in the shared force slot, no alias or restoration row."""
    hpp = (out / 'camera_registry_data.hpp').read_text()
    force = re.search(r'^#define TOOIE_TRANSITION_FORCE_SECTION (\d+)u$', (out / 'transition_selection_layout.h').read_text(), re.M)
    assert force, 'model geometry registry slot is generated'
    rows = {}
    for name in geometry['force']:
        found = re.findall(r'baseline_boot_patch_registry::%s,([^}]*)\}' % re.escape(name), hpp)
        assert found == [force[1]], ('model geometry registry row: once in the force slot, no alias or restoration row', name, found)
        rows[name] = int(force[1])
    return dict(force_section=int(force[1]), rows=rows)


def geometry_data_identity(data):
    """Each geometry data name keeps exactly its one absolute original identity in the data reference syms (existing
    model assignments reused; the caller adds missing names once). D_8012CEAC is D_8012CEA8 + 4. Names only."""
    rows = {}
    for name in GEOMETRY_DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('model geometry original data keeps one identity', name, owners)
        rows[name] = hex(address)
    for base, alias, offset in GEOMETRY_ALIASES:
        assert int(rows[alias], 16) == int(rows[base], 16) + offset, ('model geometry data alias', base, alias, offset)
    return rows


def geometry_data_views():
    """Typed original data views of the geometry bodies; root's bounded BSS view sizes, never allocation maxima."""
    return dict(views={name: dict(GEOMETRY_DATA_VIEWS[name], address=hex(int(name[2:], 16))) for name in GEOMETRY_DATA},
                aliases=[dict(base=base, alias=alias, offset=offset) for base, alias, offset in GEOMETRY_ALIASES],
                allocation_claim=False)


def geometry_table_facts():
    """Root-normalized original handler-table route facts. Not a dispatch map or whitelist: both dynamic calls and every
    original table entry stay live, and root authenticates the selected routing at qualification."""
    index, selector = GEOMETRY_SELECTOR_ROUTE
    return dict(routes_sha256=GEOMETRY_TABLE_ROUTES_SHA256, current_table_pointer='D_8012CF8C', authenticated=False,
                tables=[dict(symbol=symbol, address=hex(int(symbol[2:], 16)), observed_bytes=GEOMETRY_TABLE_OBSERVED_BYTES,
                             whole_allocation_claim=False,
                             named_routes=[dict(index=0, target=handler), dict(index=index, target=selector)])
                        for symbol, handler in GEOMETRY_TABLES])


def geometry_unresolved():
    """Factual open component measurements, emitted before the existing MODEL_UNQUALIFIED gate for root review."""
    return [
        'patch lookup/routing from each original handler table (D_8012306C, D_801230D0, D_80123134) through the current '
        'table pointer D_8012CF8C to the five selected providers: root authenticates it at generation and native '
        'qualification; table span and symbol presence are not provider acceptance',
        'the two DE2A4 dispatcher JALR sites: dynamic targets beyond the root-normalized index 0/12 routes are original '
        'table data, never whitelisted, clamped or filtered here',
        'recursive dispatcher -> handler -> dispatcher operation, per-invocation frames and the BK helper ordinal, group '
        'and selector behavior: the later full graph actual-operation fixture',
        'any ACTOR/PRE profile other than the measured ACTOR1/PRE1: structurally checked here, never claimed byte-identical',
        'the full 54-path depfile/command closure (1 source + 53 headers)',
        'typed original data views beyond name/address binding (D_8012CF8C, D_8012C850, D_8012C948, D_8012CEA8/D_8012CEAC)']


# ---- Nested sort component: object checks, references, compile, link, generated routes, registry, data and raw ----


def sort_retired_hooks():
    """The nine retired native sort hook rows (function, PC, former wrapper) of the frozen inventory."""
    return [dict(func=func, pc=hex(pc), name=name) for func, pc, name in SORT_RETIRED_HOOKS]


def sort_retired_nops():
    """The twelve retired both-child DE2A4 NOP instruction edits (function, PC) of the frozen inventory."""
    return [dict(func=func, pc=hex(pc)) for func, pc in SORT_RETIRED_NOPS]


def sort_raw_evidence(before, actual):
    """Selected raw evidence of the three sorted-branch originals on any route. Each emitted row equals its clean parent
    row and issues all six original DE2A4 calls. Each of the twelve formerly NOP-edited both-child sites is its original
    JAL again. No emitted raw body calls a retired native sort wrapper. This proves the clean selected rows only; the
    delta from the previous admitted corpus (nine hook removals plus the twelve reversed NOP edits) is root's proof."""
    rows = {}
    for func, _, _, _, jals in SORT_RETIRED:
        assert func in before and func in actual and actual[func] == before[func], (
            'model sort original raw row is present and equals its clean parent', func)
        sites = len(re.findall(r'\bfunc_800DE2A4\(rdram, ctx\);', before[func]))
        assert sites == SORT_ORIGINAL_DE2A4_SITES, ('model sort original issues all six DE2A4 calls', func, sites)
        for pc in jals:
            assert (re.search(r'// 0x%08X: jal\b' % pc, before[func])
                    and not re.search(r'// 0x%08X: nop\b' % pc, before[func])), (
                'model sort both-child site is its original JAL, not a NOP edit', func, hex(pc))
        rows[func] = dict(de2a4_sites=sites, original_jal_pcs=[hex(pc) for pc in jals])
    emitted = sorted({name for name in SORT_RETIRED_WRAPPERS for body in actual.values()
                      if re.search(r'\b' + name + r'\s*\(', body)})
    assert not emitted, ('model sort: retired native sort wrapper emitted in a selected raw body', emitted)
    return rows


def _import_relocations(elf, functions, label):
    """Relocations of a nested sort or cull/LOD component's code, tallied per owning function. Every named target is an
    undefined import: an original data HI16/LO16 address or a direct R_MIPS_26 JAL (an original callee, the same-image
    dispatcher or a shared guest helper). A section-symbol R_MIPS_26 is a J that stays inside its function. No defined,
    local or literal target. label names the component in every refusal."""
    imports, jumps = {}, {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        assert applied.name == FORCE_SECTION, (label + ' relocation section', applied.name)
        table, code = elf.get_section(section['sh_link']), applied.data()
        for item in section.iter_relocations():
            kind, offset = item['r_info_type'], item['r_offset']
            target = table.get_symbol(item['r_info_sym'])
            assert kind in RELOCATION_NAMES, (label + ' relocation kind', target.name, kind)
            owner = [s for s in functions if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owner) == 1, (label + ' relocation inside one function', offset)
            owner = owner[0]
            word = int.from_bytes(code[offset:offset + 4], 'big')
            if target['st_info']['type'] == 'STT_SECTION':
                destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
                assert (kind == 4 and word >> 26 == 2 and target['st_shndx'] == section['sh_info']
                        and owner['st_value'] <= destination < owner['st_value'] + owner['st_size']), (
                    label + ' section relocation is only a same-function J', owner.name, hex(destination))
                jumps[owner.name] = jumps.get(owner.name, 0) + 1
            else:
                assert target.name and target['st_shndx'] == 'SHN_UNDEF' and (kind != 4 or word >> 26 == 3), (
                    label + ' relocation is an import data address or a direct JAL', owner.name, target.name)
                row = imports.setdefault(owner.name, {}).setdefault(target.name, {})
                row[RELOCATION_NAMES[kind]] = row.get(RELOCATION_NAMES[kind], 0) + 1
    return imports, jumps


def _sort_object_facts(elf, profile):
    """The sort object's finite checks: exactly its three global replacements in .recomp_force_patch; no private helper,
    data, literal pool or BSS; the 26-name import closure; no dynamic call; and the bounded relocation forms. Every source
    call is a real direct JAL: original callees, the same-image dispatcher and the two shared guest helpers. Exact
    measured facts are asserted only under their ACTOR1/PRE1 profile."""
    unit = guest_build_inputs.UNITS[SORT_UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    names = [s.name for s in functions]
    assert (len(set(names)) == len(names) and not unit.local_definitions
            and all(s['st_info']['bind'] == 'STB_GLOBAL' for s in functions)), (
        'model sort defines only global functions (no private helper)', names)
    assert (sorted(names) == sorted(unit.public_definitions) == sorted(unit.force_definitions)
            == sorted(SORT_REPLACEMENTS)), ('model sort public definitions', names)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert set(placed.values()) == {FORCE_SECTION}, ('model sort placement', placed)
    order = [s.name for s in sorted(functions, key=lambda s: s['st_value'])]
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    assert set(imports) == set(SORT_IMPORTS), ('model sort import closure', sorted(set(imports) ^ set(SORT_IMPORTS)))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('model sort adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    assert FORCE_SECTION in sections and set(sections) <= {FORCE_SECTION, '.reginfo', '.MIPS.abiflags'}, (
        'model sort sections: force code only (no literal pool, text, data, BSS, GOT or small data)', sections)
    assert (sections[FORCE_SECTION]['type'] == 'SHT_PROGBITS' and sections[FORCE_SECTION]['flags'] & 6 == 6
            and not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values())), (
        'model sort code section', sections)
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, facts in frames.items():
        assert facts['frame'] > 0 and facts['saves_ra'] and not facts['indirect_call_sites'], (
            'model sort function keeps its ordinary frame and makes no dynamic call', name, facts)
    relocations, jumps = _import_relocations(elf, functions, 'model sort')
    totals = {}
    for rows in relocations.values():
        for name, row in rows.items():
            entry = totals.setdefault(name, {})
            for kind, count in row.items():
                entry[kind] = entry.get(kind, 0) + count
    assert set(totals) == set(SORT_IMPORTS), ('model sort relocates every import', sorted(set(totals) ^ set(SORT_IMPORTS)))
    for name, row in totals.items():
        kinds = {'R_MIPS_HI16', 'R_MIPS_LO16'} if name in SORT_DATA else {'R_MIPS_26'}
        assert set(row) <= kinds, ('model sort import relocation kind', name, row)
    direct_calls = {name: {target: row['R_MIPS_26'] for target, row in relocations.get(name, {}).items()
                           if 'R_MIPS_26' in row} for name in order}
    for name in order:
        assert all(direct_calls[name].get(callee, 0) >= 1 for callee in SORT_SAME_IMAGE), (
            'model sort owner calls the dispatcher and both shared helpers directly', name, direct_calls[name])
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions}
    measured = profile == MEASURED_PROFILE
    if measured:
        actual = dict(force_bytes=sections[FORCE_SECTION]['bytes'],
                      layout={n: (offsets[n], sizes[n], frames[n]['frame'], len(frames[n]['indirect_call_sites']))
                              for n in order},
                      direct_calls=direct_calls)
        measured_facts = _measured_equal(actual, SORT_MEASURED)
    else:
        measured_facts = None
    return dict(definitions=sorted(names), force_order=order, imports=imports, placement=placed,
                allocated_sections=sections, frames=frames, sizes=sizes, offsets=offsets, relocations=relocations,
                import_totals=totals, local_jumps=jumps, direct_calls=direct_calls,
                indirect_call_sites={n: frames[n]['indirect_call_sites'] for n in order}, measured_profile=measured,
                measured_facts_equal=measured_facts)


def sort_reference_rows(root):
    """The eleven selected.syms identities of the sort component, each exactly once. The three replaced originals keep
    ordinary raw rows with their exact section, VRAM and size (never omitted, ignored, aliased or camera-defined). The
    eight original callees are external originals with no guest body. Callee rows without an earlier normalized identity
    are bound by their name's VRAM and recorded as found."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name in SORT_REPLACEMENTS + SORT_ORIGINAL_CALLS:
        found = [(s, f) for s in sections for f in s.get('functions', []) if f['name'] == name]
        assert len(found) == 1, ('model sort original reference row exactly once', name, len(found))
        section, function = found[0]
        actual = (section['name'], function['vram'], function['size'])
        expected = SORT_REFERENCES.get(name)
        assert (actual == expected if expected else function['vram'] == int(name[len('func_'):], 16)), (
            'model sort original reference identity', name, section['name'], hex(function['vram']), function['size'])
        rows[name] = dict(section=section['name'], vram=hex(function['vram']), bytes=function['size'],
                          role='replaced original' if name in SORT_REPLACEMENTS else 'original import')
    return rows


def _sort_compile(root, out, run, kept, win, actor_palette, pre_background):
    """Compile and check the sort object once with the model's flags and explicit ACTOR/PRE selection. The measured
    object digest and root's compile/measurement receipts are recorded only under their ACTOR1/PRE1 profile."""
    row, argv, result = _compile_unit(root, out, run, SORT_UNIT, kept, win, actor_palette, pre_background)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    with row.object.open('rb') as stream:
        record = _sort_object_facts(ELFFile(stream), profile)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, SORT_ACCEPTED_INPUTS, 'model sort')
    digest = sha(row.object)
    measured = record['measured_profile']
    record.update(sha256=digest, source_custody=custody,
                  measured_object_sha256=SORT_MEASURED['object_sha256'] if measured else None,
                  measured_object_equal=(digest == SORT_MEASURED['object_sha256']) if measured else None,
                  measurement={key: SORT_MEASURED[key] for key in ('compile_receipt_sha256', 'object_measurement_sha256',
                                                                     'dependency_count')} if measured else None,
                  compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile,
                  actor_palette=actor_palette, pre_background=pre_background,
                  header_closure='inputs: declared authored inputs only (model_sort.c/.h, model_geometry.h, '
                                 'model_layout.h, silo_bridge.h, render_bridge.h, npc665_owner.h); dependencies: actual '
                                 'producer compile prerequisites, object freshness only; root measured the full 55-path '
                                 'compiler dependency closure (1 source + 54 headers) and rechecks it after installation',
                  original_references=sort_reference_rows(root))
    return record


def sort_force_order(record):
    """The sort three in measured object order, inside their measured same-link force contribution span."""
    return list(record['force_order'])


def sort_linked(elf, record, shared_force, image_end):
    """The sort three are the sort unit's own same-link contribution to the shared force section (shared_force), contiguous
    in measured object order at their object offsets, wherever the link order places it. They add no
    private section, so the model helper/literal tail still closes the image. The dispatcher and both shared guest helpers
    are exactly-once same-image providers (actual JAL targets, never native aliases). The original callees and data stay
    external originals."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = sort_force_order(record)
    measured, span = list(shared_force['members'].get(SORT_UNIT, ())), shared_force['spans'].get(SORT_UNIT)
    assert sorted(force) == sorted(SORT_REPLACEMENTS) and measured == force and span, (
        'model sort replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    addresses = {}
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_info']['bind'] == 'STB_GLOBAL'
                and symbol['st_shndx'] == force_index and symbol['st_size'] == record['sizes'][name]), (
            'model sort linked force provider', name)
        assert len([s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']) == 1, (
            'model sort provider exactly once', name)
        addresses[name] = symbol['st_value']
    base = addresses[force[0]]
    end = base + record['allocated_sections'][FORCE_SECTION]['bytes']
    assert base % 4 == 0 and base == span[0] and end - base == span[1], (
        'model sort force extent is its contribution span', hex(base), span)
    assert all(addresses[name] - base == record['offsets'][name] for name in force), (
        'model sort keeps its measured object order and offsets', {n: hex(a) for n, a in addresses.items()})
    assert end <= force_section['sh_addr'] + force_section['sh_size'] and end <= image_end, 'model sort force extent'
    same_image = {}
    for name in SORT_SAME_IMAGE:
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        assert (len(providers) == 1 and providers[0]['st_info']['type'] == 'STT_FUNC'
                and isinstance(providers[0]['st_shndx'], int)), ('model sort same-image provider exactly once', name)
        symbol = providers[0]
        owner = elf.get_section(symbol['st_shndx'])
        assert (owner['sh_flags'] & 6 == 6 and ORIGIN <= symbol['st_value'] < image_end
                and (name != GEOMETRY_DISPATCHER or symbol['st_shndx'] == force_index)), (
            'model sort same-image guest provider', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in SORT_ORIGINAL_CALLS + SORT_DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'model sort original reference stays external', name)
    assert not any(s.name in SORT_IMPORTS and s['st_shndx'] == 'SHN_ABS' for s in table), (
        'the sort adds no native import or alias')
    ranges = [(addresses[name], addresses[name] + record['sizes'][name]) for name in force]
    rel = elf.get_section_by_name('.rel' + FORCE_SECTION)
    assert rel is not None, 'model sort linked relocations'
    symtab = elf.get_section(rel['sh_link'])
    tally = {}
    for item in rel.iter_relocations():
        if not any(low <= item['r_offset'] < high for low, high in ranges):
            continue
        target = symtab.get_symbol(item['r_info_sym'])
        if target.name in SORT_IMPORTS:
            kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
            row = tally.setdefault(target.name, {})
            row[kind] = row.get(kind, 0) + 1
    assert tally == record['import_totals'], ('model sort linked relocation routes equal the object', tally)
    return dict(force=force, force_total=len(shared_force['names']),
                section=FORCE_SECTION, ram=base, bytes=end - base, base=hex(base), end=hex(end),
                addresses={name: hex(address) for name, address in addresses.items()},
                extents={name: dict(start=hex(addresses[name]), bytes=record['sizes'][name]) for name in force},
                profile=dict(record['profile']), actor_palette=record['actor_palette'],
                pre_background=record['pre_background'], object_sha256=record['sha256'],
                measured_profile=record['measured_profile'], measured_object_equal=record['measured_object_equal'],
                measurement=record['measurement'],
                frames={name: record['frames'][name]['frame'] for name in force}, frame_facts=record['frames'],
                frame_scope='per invocation only; no complete recursive stack bound',
                indirect_call_sites=record['indirect_call_sites'], direct_calls=record['direct_calls'],
                local_jumps=record['local_jumps'], relocations=tally, same_image=same_image,
                external=sorted(SORT_ORIGINAL_CALLS + SORT_DATA), data_views=sort_data_views(), tables=sort_table_facts(),
                retired_source=SORT_RETIRED_SOURCE,
                helper_tail='none: no helper, literal or state section; the model helper/literal tail is unchanged',
                unqualified=sort_unresolved())


def sort_generated(out, text, sort):
    """Generated routes of the three sort providers. Each provider appears exactly once, with no dynamic LOOKUP route,
    and each body's direct calls equal its object JALs. There is one same-image provider for the dispatcher and each
    shared guest helper, no copied original body and no retired native sort wrapper."""
    calls = {}
    for name in sort['force']:
        body = _body(text, name)
        found = {}
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            found[callee] = found.get(callee, 0) + 1
        assert not re.search(r'LOOKUP_FUNC\(', body), ('model sort generated provider has no dynamic route', name)
        assert found == sort['direct_calls'][name], ('model sort generated direct calls equal the object', name, found)
        calls[name] = found
    for name in SORT_SAME_IMAGE:
        assert _providers(text, name) == 1, ('model sort same-image provider', name)
    for name in SORT_ORIGINAL_CALLS:
        assert _providers(text, name) == 0, ('model sort original stays external; no copied body', name)
    assert not any(re.search(r'\b' + name + r'\s*\(', text) for name in SORT_RETIRED_WRAPPERS), (
        'model sort: retired native sort wrapper in the generated image')
    return dict(calls=calls, dynamic_routes='none: the sort providers make only direct calls; their original table '
                                            'routes are reached through the dispatcher LOOKUP sites')


def sort_registry_rows(out, sort):
    """Each sort provider's generated registry row: once in the shared force slot, no alias or restoration row."""
    return geometry_registry_rows(out, sort)


def sort_data_identity(data):
    """Each sort data name keeps exactly its one absolute original identity in the data reference syms. Existing model
    and BK assignments are reused; the caller adds missing names once. Names only."""
    rows = {}
    for name in SORT_DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('model sort original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def sort_data_views():
    """Source-backed original scratch views of the sort bodies (root-measured in original core2 BSS, symbol_size 0).
    These are view extents only, never allocation maxima. The views do not overlap one another."""
    spans = sorted((int(name[2:], 16), size) for name, (_, size) in SORT_SCRATCH_VIEWS.items())
    assert all(low + size <= high for (low, size), (high, _) in zip(spans, spans[1:])), 'model sort source views overlap'
    return dict(views={name: dict(view=view, address=hex(int(name[2:], 16)), source_view_bytes=size,
                                  section=SORT_SCRATCH_SECTION, symbol_size=0, whole_allocation_claim=False)
                       for name, (view, size) in SORT_SCRATCH_VIEWS.items()},
                existing={name: dict(view=view, address=hex(int(name[2:], 16))) for name, view in SORT_EXISTING_DATA.items()},
                allocation_claim=False)


def sort_table_facts():
    """Root-normalized index-1 rows of the three original handler tables' observed 100-byte prefixes. These are facts
    only, not a dispatch map, whitelist, clamp or allocation maximum. Root authenticates the selected routing at
    qualification."""
    return dict(current_table_pointer='D_8012CF8C', authenticated=False,
                tables=[dict(symbol=symbol, address=hex(int(symbol[2:], 16)), observed_bytes=GEOMETRY_TABLE_OBSERVED_BYTES,
                             whole_allocation_claim=False,
                             named_routes=[dict(index=SORT_TABLE_ROUTE_INDEX, target=handler,
                                                original_address=hex(int(handler[len('func_'):], 16)))])
                        for symbol, handler in SORT_TABLES])


def sort_unresolved():
    """Factual open sort measurements and proofs, emitted before the existing MODEL_UNQUALIFIED gate for root review."""
    return [
        'patch lookup/routing of index 1 of each original handler table (D_8012306C, D_801230D0, D_80123134) through the '
        'current table pointer D_8012CF8C and the two DE2A4 LOOKUP sites to the three selected providers: root '
        'authenticates it at generation and native qualification; the observed 100-byte prefixes and their index-1 rows '
        'are facts, never a whitelist, clamp or allocation maximum',
        'the selected raw delta against the previous admitted corpus: exactly nine hook removals plus reversal of the twelve '
        'reviewed NOP instruction edits (frozen SORT_RETIRED); the raw checks here prove only the clean selected rows',
        'final native interposition of the three providers and absence of hidden compiler or native providers',
        'recursive sorted-branch operation: 104-byte frames are per invocation only, with no complete recursive stack bound; '
        'nested ordering, mutable nodes, NaN/signed-zero, branch-list and display-list behavior belong to the later '
        'whole-sort actual-operation fixture',
        'any ACTOR/PRE profile other than the measured ACTOR1/PRE1: structurally checked here, never claimed byte-identical',
        'the installed 55-path compiler dependency closure (1 source + 54 headers) and object identity: root rechecks both '
        'after installation',
        'original data beyond name/address binding: thirteen source views (ten 12-byte vectors, three 4-byte scalars) in '
        'original core2 BSS with symbol_size 0, plus the existing animation/matrix data; no whole-allocation claim']


# ---- Nested cull/LOD component: object checks, references, compile, link, generated routes, data and raw ----


def _cull_object_facts(elf, profile):
    """The cull/LOD object's finite checks: exactly its eight global replacements in its one .recomp_force_patch section,
    each its own nonoverlapping extent at its measured offset (alignment gaps are legal; no tiling); no private or
    outlined helper, data, literal pool or BSS; the 23-name import closure; no dynamic
    call; and the bounded relocation forms. Every owner calls the same-image dispatcher and its one shared guest helper
    directly. Exact measured facts are asserted only under their ACTOR1/PRE1 profile."""
    unit = guest_build_inputs.UNITS[CULL_UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    names = [s.name for s in functions]
    assert (len(set(names)) == len(names) and not unit.local_definitions
            and all(s['st_info']['bind'] == 'STB_GLOBAL' for s in functions)), (
        'model cull defines only global functions (no private or outlined helper)', names)
    assert (sorted(names) == sorted(unit.public_definitions) == sorted(unit.force_definitions)
            == sorted(CULL_REPLACEMENTS)), ('model cull public definitions', names)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert set(placed.values()) == {FORCE_SECTION}, ('model cull placement', placed)
    ordered = sorted(functions, key=lambda s: s['st_value'])
    order = [s.name for s in ordered]
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    assert set(imports) == set(CULL_IMPORTS), ('model cull import closure', sorted(set(imports) ^ set(CULL_IMPORTS)))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('model cull adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    assert FORCE_SECTION in sections and set(sections) <= {FORCE_SECTION, '.reginfo', '.MIPS.abiflags'}, (
        'model cull sections: force code only (no literal pool, text, data, BSS, GOT or small data)', sections)
    assert len([s for s in elf.iter_sections() if s.name == FORCE_SECTION]) == 1, (
        'model cull has one force input section: its one same-link contribution')
    assert (sections[FORCE_SECTION]['type'] == 'SHT_PROGBITS' and sections[FORCE_SECTION]['flags'] & 6 == 6
            and not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values())), (
        'model cull code section', sections)
    # Each owner is its own extent at its section-relative offset. Compiler alignment may leave gaps, so there is no
    # tiling or summed-size rule; cull_linked places each at its same-link contribution start + this offset.
    cursor = 0
    for symbol in ordered:
        assert (symbol['st_size'] > 0 and symbol['st_value'] % 4 == 0 and symbol['st_size'] % 4 == 0
                and cursor <= symbol['st_value']
                and symbol['st_value'] + symbol['st_size'] <= sections[FORCE_SECTION]['bytes']), (
            'model cull function is a nonoverlapping extent inside its force section', symbol.name,
            symbol['st_value'], symbol['st_size'], cursor)
        cursor = symbol['st_value'] + symbol['st_size']
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, facts in frames.items():
        assert facts['frame'] > 0 and facts['saves_ra'] and not facts['indirect_call_sites'], (
            'model cull function keeps its ordinary frame and makes no dynamic call', name, facts)
    relocations, jumps = _import_relocations(elf, functions, 'model cull')
    totals = {}
    for rows in relocations.values():
        for name, row in rows.items():
            entry = totals.setdefault(name, {})
            for kind, count in row.items():
                entry[kind] = entry.get(kind, 0) + count
    assert set(totals) == set(CULL_IMPORTS), ('model cull relocates every import', sorted(set(totals) ^ set(CULL_IMPORTS)))
    for name, row in totals.items():
        kinds = {'R_MIPS_HI16', 'R_MIPS_LO16'} if name in CULL_DATA else {'R_MIPS_26'}
        assert set(row) <= kinds, ('model cull import relocation kind', name, row)
    direct_calls = {name: {target: row['R_MIPS_26'] for target, row in relocations.get(name, {}).items()
                           if 'R_MIPS_26' in row} for name in order}
    for name in order:
        calls = direct_calls[name]
        helper = CULL_HELPER[name]
        assert (calls.get(helper) == 1 and calls.get(GEOMETRY_DISPATCHER, 0) >= 1
                and not any(calls.get(other) for other in CULL_GUEST_FUNCTIONS if other != helper)), (
            'model cull owner calls the dispatcher and exactly its one shared helper site directly', name, calls)
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions}
    measured = profile == MEASURED_PROFILE
    if measured:
        actual = dict(force_bytes=sections[FORCE_SECTION]['bytes'],
                      layout={n: (offsets[n], sizes[n], frames[n]['frame'], len(frames[n]['indirect_call_sites']))
                              for n in order},
                      direct_calls=direct_calls)
        measured_facts = _measured_equal(actual, CULL_MEASURED)
    else:
        measured_facts = None
    return dict(definitions=sorted(names), force_order=order, imports=imports, placement=placed,
                allocated_sections=sections, frames=frames, sizes=sizes, offsets=offsets, relocations=relocations,
                import_totals=totals, local_jumps=jumps, direct_calls=direct_calls,
                helper_sites={name: CULL_HELPER[name] for name in order},
                indirect_call_sites={n: frames[n]['indirect_call_sites'] for n in order}, measured_profile=measured,
                measured_facts_equal=measured_facts)


def cull_reference_rows(root):
    """The 21 selected.syms identities of the cull/LOD component, each exactly once. The eight replaced originals keep
    ordinary resident .core2 raw rows with their exact VRAM and source-original size (never omitted, ignored, aliased,
    restored or redefined as absolute import stubs). The thirteen original callees are external originals with no guest
    body; callees without an earlier normalized identity are bound by their name's VRAM and recorded as found."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name in CULL_REPLACEMENTS + CULL_ORIGINAL_CALLS:
        found = [(s, f) for s in sections for f in s.get('functions', []) if f['name'] == name]
        assert len(found) == 1, ('model cull original reference row exactly once', name, len(found))
        section, function = found[0]
        actual = (section['name'], function['vram'], function['size'])
        expected = CULL_REFERENCES.get(name)
        assert (actual == expected if expected else function['vram'] == int(name[len('func_'):], 16)), (
            'model cull original reference identity', name, section['name'], hex(function['vram']), function['size'])
        rows[name] = dict(section=section['name'], vram=hex(function['vram']), bytes=function['size'],
                          role='replaced original' if name in CULL_REPLACEMENTS else 'original import')
    return rows


def _cull_compile(root, out, run, kept, win, actor_palette, pre_background):
    """Compile and check the cull/LOD object once with the model's flags and explicit ACTOR/PRE selection. The measured
    CULL_LOD_COMPILE_37 object digest is compared only under its own ACTOR1/PRE1 profile; any other profile is
    structurally checked and never claimed byte-identical."""
    row, argv, result = _compile_unit(root, out, run, CULL_UNIT, kept, win, actor_palette, pre_background)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    with row.object.open('rb') as stream:
        record = _cull_object_facts(ELFFile(stream), profile)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, CULL_ACCEPTED_INPUTS, 'model cull')
    digest = sha(row.object)
    measured = record['measured_profile']
    record.update(sha256=digest, source_custody=custody,
                  measured_object_sha256=CULL_MEASURED['object_sha256'] if measured else None,
                  measured_object_equal=(digest == CULL_MEASURED['object_sha256']) if measured else None,
                  compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile,
                  actor_palette=actor_palette, pre_background=pre_background,
                  header_closure='inputs: declared authored inputs only (model_cull_lod.c/.h, model_geometry.h, '
                                 'model_layout.h, silo_bridge.h, render_bridge.h, npc665_owner.h); dependencies: actual '
                                 'producer compile prerequisites, object freshness only; root rechecks the installed '
                                 'compiler dependency closure and object identity after installation',
                  original_references=cull_reference_rows(root))
    return record


def cull_force_order(record):
    """The cull/LOD eight at contribution start + object offset, inside their measured same-link force contribution span."""
    return list(record['force_order'])


def cull_linked(elf, record, shared_force, image_end):
    """The cull/LOD eight are the cull unit's own same-link contribution to the shared force section (shared_force),
    wherever the link order places it: each is linked at that contribution's map start plus its own section-relative
    object offset, with its object size, inside the map extent (padding included), overlapping no other. Transfer limit:
    the eight must stay in the one declaring CULL_UNIT object; a declared split of a replacement into another owner's
    object is refused here, by the cull object roster and by the cull fixture's receipt reader. They add no private
    section, so the model helper/literal tail still closes the image. The dispatcher and both shared guest helpers are
    exactly-once same-image providers (actual JAL targets, never native aliases); the original callees and data stay
    external originals."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = cull_force_order(record)
    measured, span = list(shared_force['members'].get(CULL_UNIT, ())), shared_force['spans'].get(CULL_UNIT)
    assert sorted(force) == sorted(CULL_REPLACEMENTS) and measured == force and span, (
        'model cull replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    addresses = {}
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_info']['bind'] == 'STB_GLOBAL'
                and symbol['st_shndx'] == force_index and symbol['st_size'] == record['sizes'][name]), (
            'model cull linked force provider', name)
        assert len([s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']) == 1, (
            'model cull provider exactly once', name)
        addresses[name] = symbol['st_value']
    # Placement from the link map (prepare_camera_bridge attribute: the CULL_UNIT force row's start and size, padding
    # included), never from the first subject's address.
    base, extent = span
    end = base + extent
    assert base % 4 == 0 and extent == record['allocated_sections'][FORCE_SECTION]['bytes'], (
        'model cull contribution span is its one object force section', hex(base), span)
    for name in force:
        offset, size = record['offsets'][name], record['sizes'][name]
        assert addresses[name] == base + offset and offset + size <= extent, (
            'model cull provider is its contribution start plus its object offset', name, hex(addresses[name]), offset)
    placed = sorted((addresses[name], addresses[name] + record['sizes'][name], name) for name in force)
    assert all(left[1] <= right[0] for left, right in zip(placed, placed[1:])), ('model cull providers overlap', placed)
    assert (force_section['sh_addr'] <= base and end <= force_section['sh_addr'] + force_section['sh_size']
            and end <= image_end), 'model cull force extent'
    same_image = {}
    for name in CULL_SAME_IMAGE:
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        assert (len(providers) == 1 and providers[0]['st_info']['type'] == 'STT_FUNC'
                and isinstance(providers[0]['st_shndx'], int)), ('model cull same-image provider exactly once', name)
        symbol = providers[0]
        owner = elf.get_section(symbol['st_shndx'])
        assert (owner['sh_flags'] & 6 == 6 and ORIGIN <= symbol['st_value'] < image_end
                and (name != GEOMETRY_DISPATCHER or symbol['st_shndx'] == force_index)), (
            'model cull same-image guest provider', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in CULL_ORIGINAL_CALLS + CULL_DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'model cull original reference stays external', name)
    assert not any(s.name in CULL_IMPORTS and s['st_shndx'] == 'SHN_ABS' for s in table), (
        'the cull adds no native import or alias')
    ranges = [(addresses[name], addresses[name] + record['sizes'][name]) for name in force]
    rel = elf.get_section_by_name('.rel' + FORCE_SECTION)
    assert rel is not None, 'model cull linked relocations'
    symtab = elf.get_section(rel['sh_link'])
    tally = {}
    for item in rel.iter_relocations():
        if not any(low <= item['r_offset'] < high for low, high in ranges):
            continue
        target = symtab.get_symbol(item['r_info_sym'])
        if target.name in CULL_IMPORTS:
            kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
            row = tally.setdefault(target.name, {})
            row[kind] = row.get(kind, 0) + 1
    assert tally == record['import_totals'], ('model cull linked relocation routes equal the object', tally)
    return dict(force=force, force_total=len(shared_force['names']),
                section=FORCE_SECTION, ram=base, bytes=end - base, base=hex(base), end=hex(end),
                addresses={name: hex(address) for name, address in addresses.items()},
                extents={name: dict(start=hex(addresses[name]), bytes=record['sizes'][name]) for name in force},
                profile=dict(record['profile']), actor_palette=record['actor_palette'],
                pre_background=record['pre_background'], object_sha256=record['sha256'],
                measured_profile=record['measured_profile'], measured_object_sha256=record['measured_object_sha256'],
                measured_object_equal=record['measured_object_equal'],
                frames={name: record['frames'][name]['frame'] for name in force}, frame_facts=record['frames'],
                frame_scope='per invocation only; no complete recursive stack bound',
                indirect_call_sites=record['indirect_call_sites'], direct_calls=record['direct_calls'],
                helper_sites=record['helper_sites'], local_jumps=record['local_jumps'], relocations=tally,
                same_image=same_image, external=sorted(CULL_ORIGINAL_CALLS + CULL_DATA), data_views=cull_data_views(),
                tables=cull_table_facts(),
                helper_tail='none: no helper, literal or state section; the model helper/literal tail is unchanged',
                unqualified=cull_unresolved())


def cull_generated(out, text, cull):
    """Generated routes of the eight cull/LOD providers. Each provider appears exactly once, with no dynamic LOOKUP route,
    and each body's direct calls equal its object JALs. There is one same-image provider for the dispatcher and each shared
    guest helper, no copied original body and no retired native bbox/LOD wrapper in a cull body or the image."""
    calls = {}
    for name in cull['force']:
        body = _body(text, name)
        found = {}
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            found[callee] = found.get(callee, 0) + 1
        assert not re.search(r'LOOKUP_FUNC\(', body), ('model cull generated provider has no dynamic route', name)
        assert found == cull['direct_calls'][name], ('model cull generated direct calls equal the object', name, found)
        assert not any(re.search(r'\b' + wrapper + r'\s*\(', body) for wrapper in CULL_RETIRED_WRAPPERS), (
            'model cull generated body calls a retired native wrapper', name)
        calls[name] = found
    for name in CULL_SAME_IMAGE:
        assert _providers(text, name) == 1, ('model cull same-image provider', name)
    for name in CULL_ORIGINAL_CALLS:
        assert _providers(text, name) == 0, ('model cull original stays external; no copied body', name)
    assert not any(re.search(r'\b' + name + r'\s*\(', text) for name in CULL_RETIRED_WRAPPERS), (
        'model cull: retired native bbox/LOD wrapper in the generated image')
    return dict(calls=calls, dynamic_routes='none: the cull/LOD providers make only direct calls; their original table '
                                            'routes are reached through the dispatcher LOOKUP sites')


def cull_data_identity(data):
    """Each cull/LOD data name keeps exactly its one absolute original identity in the data reference syms. Existing model,
    geometry and sort assignments are reused; the caller adds missing names once. Names only."""
    rows = {}
    for name in CULL_DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('model cull original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def cull_data_views():
    """Source-backed original views of the cull/LOD bodies (root-measured in original core2 BSS, symbol_size 0) and the
    existing render context and matrix scratch identities. View extents only, never allocation maxima; no overlap."""
    spans = sorted((int(name[2:], 16), size) for name, (_, size) in CULL_SCRATCH_VIEWS.items())
    assert all(low + size <= high for (low, size), (high, _) in zip(spans, spans[1:])), 'model cull source views overlap'
    return dict(views={name: dict(view=view, address=hex(int(name[2:], 16)), source_view_bytes=size,
                                  section=SORT_SCRATCH_SECTION, symbol_size=0, whole_allocation_claim=False)
                       for name, (view, size) in CULL_SCRATCH_VIEWS.items()},
                existing={name: dict(view=view, address=hex(int(name[2:], 16))) for name, view in CULL_EXISTING_DATA.items()},
                allocation_claim=False)


def cull_table_facts():
    """Root-normalized observed rows 8, 13 and 14 of the three original handler tables' 100-byte prefixes: nine route
    observations of eight functions. Facts only, not a dispatch map, whitelist, clamp or allocation maximum; the tables keep
    original guest VRAM words and root authenticates real-runtime lookup at qualification."""
    tables = {}
    for symbol, index, handler in CULL_TABLE_ROUTES:
        tables.setdefault(symbol, []).append(dict(index=index, target=handler,
                                                  original_address=hex(int(handler[len('func_'):], 16))))
    return dict(current_table_pointer='D_8012CF8C', authenticated=False, route_observations=len(CULL_TABLE_ROUTES),
                distinct_functions=len({handler for _, _, handler in CULL_TABLE_ROUTES}),
                tables=[dict(symbol=symbol, address=hex(int(symbol[2:], 16)), observed_bytes=GEOMETRY_TABLE_OBSERVED_BYTES,
                             whole_allocation_claim=False, named_routes=routes)
                        for symbol, routes in tables.items()])


def cull_raw_evidence(before, actual, retired):
    """Selected raw evidence of the eight replaced originals on any route. Each emitted raw row is present and equals its
    clean parent row (no hook or instruction edit). The parent keeps every original predicate/distance call of the retired
    seams: each function's original callee sites equal its retired seams and each bbox seam follows its predicate JAL at
    PC-8. No selected raw body calls a retired native wrapper. retired is bk_pipeline_hooks.RETIRED_CULL_HOOKS. This proves
    the clean selected rows only; the delta from the previous admitted corpus is root's proof."""
    assert (len(retired) == 9 and sorted({func for func, _, _ in retired}) == sorted(CULL_REPLACEMENTS)
            and {name for _, _, name in retired} == set(CULL_RETIRED_WRAPPERS)), ('model cull frozen retired rows', retired)
    rows = {}
    for func in CULL_REPLACEMENTS:
        assert func in before and func in actual and actual[func] == before[func], (
            'model cull original raw row is present and equals its clean parent', func)
        callee = CULL_RAW_CALLEES[func]
        seams = [(pc, name) for owner, pc, name in retired if owner == func]
        sites = len(re.findall(r'\b%s\(rdram, ctx\);' % callee, before[func]))
        assert sites == len(seams), ('model cull original keeps every predicate/distance call of its retired seams', func, sites)
        for pc, name in seams:
            assert name != 'baseline_bk_bbox_visible' or re.search(
                r'// 0x%08X: jal\s+0x%s\b' % (pc - 8, callee[len('func_'):]), before[func]), (
                'model cull predicate call is the original JAL before its retired branch seam', func, hex(pc))
        rows[func] = dict(original_callee=callee, original_call_sites=sites, retired_seam_pcs=[hex(pc) for pc, _ in seams])
    emitted = sorted({name for name in CULL_RETIRED_WRAPPERS for body in actual.values()
                      if re.search(r'\b' + name + r'\s*\(', body)})
    assert not emitted, ('model cull: retired native wrapper emitted in a selected raw body', emitted)
    return rows


def cull_unresolved():
    """Factual open cull/LOD measurements and proofs, emitted before the existing MODEL_UNQUALIFIED gate for root review."""
    return [
        'patch lookup/routing of the nine observed route words (rows 8, 13 and 14 of D_8012306C, D_801230D0 and D_80123134; '
        'eight distinct functions) through the current table pointer D_8012CF8C and the two DE2A4 LOOKUP sites to the eight '
        'selected providers: root authenticates it at generation, native and real-runtime qualification; the tables keep '
        'original guest VRAM words and the observed prefixes are never a whitelist, clamp, copy or allocation maximum',
        'the selected raw delta against the previous admitted corpus: exactly the six predicate and three graph-LOD hook '
        'removals (bk_pipeline_hooks.RETIRED_CULL_HOOKS); the raw checks here prove only the clean selected rows',
        'final native interposition of the eight providers and absence of hidden compiler or native providers',
        'recursive LOD/cull operation: frames are per invocation only, with no complete recursive stack bound; ordinal '
        'override, NaN/zero bounds, bone transforms, child timing and helper sites (five bbox sites for six retired '
        'predicate seams, three LOD sites) against runtime invocations belong to the later whole-operation fixture',
        'any ACTOR/PRE profile other than the measured ACTOR1/PRE1: structurally checked here, never claimed byte-identical',
        'the installed compiler dependency closure and object identity: root rechecks both after installation; the four '
        'copied A7 core2/1EC8070.h math declarations stay until a root-qualified include-only header edit',
        'original data beyond name/address binding: the ordinal word pair and four f32[3] views in original core2 BSS with '
        'symbol_size 0, plus the existing render context and matrix scratch; no whole-allocation claim']


def _player_relocations(elf, functions):
    """Relocations of the player owners' force code, tallied per owning function. An undefined target is an import: an
    original table or callback address (HI16/LO16) or a direct R_MIPS_26 JAL. A defined target in the force section is
    either a JAL to the entry of another player owner (an internal call) or a J that stays inside its function. No other
    defined, local or literal target exists."""
    starts = {symbol['st_value']: symbol.name for symbol in functions}
    imports = {}
    internal = {}
    jumps = {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        assert applied.name == FORCE_SECTION, ('player model relocation section', applied.name)
        table = elf.get_section(section['sh_link'])
        code = applied.data()
        for item in section.iter_relocations():
            kind = item['r_info_type']
            offset = item['r_offset']
            target = table.get_symbol(item['r_info_sym'])
            assert kind in RELOCATION_NAMES, ('player model relocation kind', target.name, kind)
            owners = [s for s in functions if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owners) == 1, ('player model relocation inside one function', offset)
            owner = owners[0]
            word = int.from_bytes(code[offset:offset + 4], 'big')
            opcode = word >> 26
            if target['st_shndx'] == 'SHN_UNDEF':
                assert target.name and (kind != 4 or opcode == 3), (
                    'player model import is a data/callback address or a direct JAL', owner.name, target.name)
                kind_name = RELOCATION_NAMES[kind]
                row = imports.setdefault(owner.name, {}).setdefault(target.name, {})
                row[kind_name] = row.get(kind_name, 0) + 1
                continue
            defined_in_force = (
                kind == 4
                and target['st_shndx'] == section['sh_info']
                and (target['st_info']['type'] == 'STT_SECTION' or target.name in PLAYER_REPLACEMENTS))
            assert defined_in_force, ('player model defined relocation target', owner.name, target.name, kind)
            destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
            if opcode == 2:
                inside = owner['st_value'] <= destination < owner['st_value'] + owner['st_size']
                assert inside, ('player model J stays inside its function', owner.name, hex(destination))
                jumps[owner.name] = jumps.get(owner.name, 0) + 1
                continue
            callee = starts.get(destination)
            assert opcode == 3 and callee is not None and callee != owner.name, (
                'player model internal JAL targets another owner entry', owner.name, hex(destination))
            row = internal.setdefault(owner.name, {})
            row[callee] = row.get(callee, 0) + 1
    return imports, internal, jumps


def _player_object_facts(elf, profile):
    """The player object's finite checks: exactly its six global owners, contiguous in .recomp_force_patch in their exact
    order; no private or outlined helper, data, literal pool or BSS; the 55-name import closure; no dynamic call; and the
    bounded relocation forms. Each table and the callback address belong to their one source owner, each helper to its one
    source site and DE448 to the body draw. Callee sets are source facts on every profile; exact layout and call counts
    are asserted only under the measured ACTOR1/PRE1 profile."""
    unit = guest_build_inputs.UNITS[PLAYER_UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    names = [s.name for s in functions]
    only_globals = (len(set(names)) == len(names)
                    and not unit.local_definitions
                    and all(s['st_info']['bind'] == 'STB_GLOBAL' for s in functions))
    assert only_globals, ('player model defines only global functions (no private or outlined helper)', names)
    definitions_match = (sorted(names) == sorted(unit.public_definitions) == sorted(unit.force_definitions)
                         == sorted(PLAYER_REPLACEMENTS))
    assert definitions_match, ('player model public definitions', names)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert set(placed.values()) == {FORCE_SECTION}, ('player model placement', placed)
    ordered = sorted(functions, key=lambda s: s['st_value'])
    order = [s.name for s in ordered]
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    assert set(imports) == set(PLAYER_IMPORTS), (
        'player model import closure', sorted(set(imports) ^ set(PLAYER_IMPORTS)))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('player model adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    allowed = {FORCE_SECTION, '.reginfo', '.MIPS.abiflags'}
    assert FORCE_SECTION in sections and set(sections) <= allowed, (
        'player model sections: force code only (no literal pool, text, data, BSS, GOT or small data)', sections)
    force = sections[FORCE_SECTION]
    no_storage = not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values())
    assert force['type'] == 'SHT_PROGBITS' and force['flags'] & 6 == 6 and no_storage, (
        'player model code section', sections)
    cursor = 0
    for symbol in ordered:
        assert symbol['st_value'] == cursor and symbol['st_size'] > 0, (
            'player model owners tile the force section', symbol.name, symbol['st_value'], cursor)
        cursor += symbol['st_size']
    assert cursor == force['bytes'], ('player model force section tiling', cursor, force)
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, facts in frames.items():
        ordinary = facts['frame'] > 0 and facts['saves_ra'] and not facts['indirect_call_sites']
        assert ordinary, ('player model owner keeps its ordinary frame and makes no dynamic call', name, facts)
    relocations, internal, jumps = _player_relocations(elf, ordered)
    totals = {}
    for rows in relocations.values():
        for name, row in rows.items():
            entry = totals.setdefault(name, {})
            for kind, count in row.items():
                entry[kind] = entry.get(kind, 0) + count
    assert set(totals) == set(PLAYER_IMPORTS), (
        'player model relocates every import', sorted(set(totals) ^ set(PLAYER_IMPORTS)))
    address_imports = set(PLAYER_DATA) | {PLAYER_CALLBACK}
    for name, row in totals.items():
        kinds = {'R_MIPS_HI16', 'R_MIPS_LO16'} if name in address_imports else {'R_MIPS_26'}
        assert set(row) <= kinds, ('player model import relocation kind', name, row)
    for name in sorted(address_imports):
        expected_owner = PLAYER_DATA_OWNERS.get(name, PLAYER_BODY_OWNER)
        users = sorted(owner for owner, rows in relocations.items() if name in rows)
        assert users == [expected_owner], ('player model address reference belongs to its one source owner', name, users)
    direct_calls = {}
    for name in order:
        calls = {target: row['R_MIPS_26'] for target, row in relocations.get(name, {}).items() if 'R_MIPS_26' in row}
        for callee, count in internal.get(name, {}).items():
            calls[callee] = calls.get(callee, 0) + count
        direct_calls[name] = calls
    for name in order:
        calls = direct_calls[name]
        expected_callees = set(PLAYER_MEASURED['direct_calls'][name])
        assert set(calls) == expected_callees, (
            'player model owner callee set', name, sorted(set(calls) ^ expected_callees))
        helpers = sorted(helper for helper in PLAYER_GUEST_FUNCTIONS if calls.get(helper))
        expected_helpers = sorted(PLAYER_HELPER_SITES.get(name, ()))
        one_site_each = helpers == expected_helpers and all(calls[helper] == 1 for helper in expected_helpers)
        assert one_site_each, ('player model helper sites', name, helpers)
        draw_calls = calls.get(PLAYER_DRAW_OWNER, 0)
        assert draw_calls == int(name == PLAYER_BODY_OWNER), ('player model DE448 call belongs to the body draw', name)
        assert PLAYER_CALLBACK not in calls, ('player model callback is an address, never a call', name)
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions}
    measured = profile == MEASURED_PROFILE
    if measured:
        actual = dict(force_bytes=force['bytes'],
                      layout={n: (offsets[n], sizes[n], frames[n]['frame'], len(frames[n]['indirect_call_sites']))
                              for n in order},
                      direct_calls=direct_calls)
        measured_facts = _measured_equal(actual, PLAYER_MEASURED)
    else:
        measured_facts = None
    callback = dict(name=PLAYER_CALLBACK, owner=PLAYER_BODY_OWNER, relocations=totals[PLAYER_CALLBACK],
                    role='original function address argument of func_800DF47C')
    return dict(definitions=sorted(names), force_order=order, imports=imports, placement=placed,
                allocated_sections=sections, frames=frames, sizes=sizes, offsets=offsets, relocations=relocations,
                import_totals=totals, internal_calls=internal, local_jumps=jumps, direct_calls=direct_calls,
                helper_sites={name: list(PLAYER_HELPER_SITES.get(name, ())) for name in order},
                indirect_call_sites={n: frames[n]['indirect_call_sites'] for n in order}, callback=callback,
                measured_profile=measured, measured_facts_equal=measured_facts)


def player_reference_rows(root):
    """The 52 selected.syms identities of the player component, each exactly once at its exact reference section index,
    section, VRAM and bytes: the six replaced originals (ordinary resident .core2 rows, never omitted, ignored, aliased or
    restored), the existing same-image DE448 owner, the 44 original callees and the original callback address."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name, expected in PLAYER_REFERENCES.items():
        found = [(index, section, function) for index, section in enumerate(sections)
                 for function in section.get('functions', []) if function['name'] == name]
        assert len(found) == 1, ('player model original reference row exactly once', name, len(found))
        index, section, function = found[0]
        actual = (index, section['name'], function['vram'], function['size'])
        assert actual == expected, ('player model original reference identity', name, actual)
        if name in PLAYER_REPLACEMENTS:
            role = 'replaced original'
        elif name == PLAYER_DRAW_OWNER:
            role = 'existing same-image draw_boundaries.c owner'
        elif name == PLAYER_CALLBACK:
            role = 'original function address'
        else:
            role = 'original import'
        rows[name] = dict(reference_section_index=index, section=section['name'], vram=hex(function['vram']),
                          bytes=function['size'], role=role)
    return rows


def _player_compile(root, out, run, kept, win, actor_palette, pre_background):
    """Compile and check the player object once with the model's flags and explicit ACTOR/PRE selection. Its catalog row
    must be the model profile with only the private layout and PR/ultratypes.h. The source has no ACTOR/PRE conditional,
    so those defines are selection plumbing, not player behavior. The measured object digest is compared only under its
    own ACTOR1/PRE1 profile and never becomes an admission pin."""
    unit = guest_build_inputs.UNITS[PLAYER_UNIT]
    model_unit = guest_build_inputs.UNITS[UNIT]
    catalog_row_is_owned = (
        unit.source == PLAYER_ACCEPTED_INPUTS[0][0]
        and unit.output == PLAYER_OUTPUT
        and tuple(unit.selection_defines) == SELECTION
        and tuple(unit.fixed_flags) == tuple(model_unit.fixed_flags)
        and tuple(unit.includes) == tuple(model_unit.includes)
        and tuple(unit.local_headers) == PLAYER_LOCAL_HEADERS
        and tuple(unit.public_headers) == PLAYER_PUBLIC_HEADERS
        and tuple(unit.public_definitions) == PLAYER_REPLACEMENTS
        and tuple(unit.force_definitions) == PLAYER_REPLACEMENTS
        and not unit.local_definitions
        and not unit.definitions_selected_by
        and not unit.runtime_headers)
    assert catalog_row_is_owned, ('player model catalog row is the model profile with its private layout only', unit.id)
    row, argv, result = _compile_unit(root, out, run, PLAYER_UNIT, kept, win, actor_palette, pre_background)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    with row.object.open('rb') as stream:
        record = _player_object_facts(ELFFile(stream), profile)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, PLAYER_ACCEPTED_INPUTS, 'player model')
    digest = sha(row.object)
    measured = record['measured_profile']
    record.update(sha256=digest, source_custody=custody,
                  measured_object_sha256=PLAYER_MEASURED['object_sha256'] if measured else None,
                  measured_object_equal=(digest == PLAYER_MEASURED['object_sha256']) if measured else None,
                  compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile,
                  actor_palette=actor_palette, pre_background=pre_background,
                  source_sha256=custody[PLAYER_ACCEPTED_INPUTS[0][0]]['sha256'],
                  layout_header_sha256=custody[PLAYER_ACCEPTED_INPUTS[1][0]]['sha256'],
                  profile_scope='ACTOR_PALETTE/PRE_BACKGROUND are the model selection plumbing; the player source has no '
                                'conditional on either, so they select no player body behavior',
                  header_closure='inputs: declared inputs only (player_model_patches.c, player_model_layout.h and A7 '
                                 'PR/ultratypes.h); dependencies: actual producer compile prerequisites, object '
                                 'freshness only; root rechecks the installed compiler dependency closure and object '
                                 'identity after installation',
                  original_references=player_reference_rows(root))
    return record


def player_force_order(record):
    """The player six in their exact object order, inside their measured same-link force contribution span."""
    return list(record['force_order'])


def player_linked(elf, record, shared_force, image_end):
    """The player six are the player unit's own same-link contribution to the shared force section (shared_force),
    contiguous in their exact object order at their object offsets, wherever the link order places it. They add no private
    section, so the model helper/literal tail still closes the image. DE448 keeps its one .recomp_patch owner and the four
    guest helpers their one existing provider each; original callees, the callback and the tables stay external."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = player_force_order(record)
    measured, span = list(shared_force['members'].get(PLAYER_UNIT, ())), shared_force['spans'].get(PLAYER_UNIT)
    assert sorted(force) == sorted(PLAYER_REPLACEMENTS) and measured == force and span, (
        'player model replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    addresses = {}
    for name in force:
        symbol = defined.get(name)
        provider = (symbol is not None
                    and symbol['st_info']['type'] == 'STT_FUNC'
                    and symbol['st_info']['bind'] == 'STB_GLOBAL'
                    and symbol['st_shndx'] == force_index
                    and symbol['st_size'] == record['sizes'][name])
        assert provider, ('player model linked force provider', name)
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        assert len(providers) == 1, ('player model provider exactly once', name, len(providers))
        addresses[name] = symbol['st_value']
    base = addresses[force[0]]
    end = base + record['allocated_sections'][FORCE_SECTION]['bytes']
    assert base % 4 == 0 and base == span[0] and end - base == span[1], (
        'player model force extent is its contribution span', hex(base), span)
    offsets_kept = all(addresses[name] - base == record['offsets'][name] for name in force)
    assert offsets_kept, ('player model keeps its exact object order and offsets', {n: hex(a) for n, a in addresses.items()})
    inside_force = end <= force_section['sh_addr'] + force_section['sh_size']
    assert inside_force and end <= image_end, 'player model force extent'
    same_image = {}
    for name in PLAYER_SAME_IMAGE:
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        single = (len(providers) == 1
                  and providers[0]['st_info']['type'] == 'STT_FUNC'
                  and isinstance(providers[0]['st_shndx'], int))
        assert single, ('player model same-image provider exactly once', name)
        symbol = providers[0]
        owner = elf.get_section(symbol['st_shndx'])
        if name == PLAYER_DRAW_OWNER:
            section_ok = owner.name == PLAYER_DRAW_OWNER_SECTION
        else:
            section_ok = owner.name != FORCE_SECTION
        provider_ok = owner['sh_flags'] & 6 == 6 and ORIGIN <= symbol['st_value'] < image_end and section_ok
        assert provider_ok, ('player model same-image guest provider', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in PLAYER_ORIGINAL_FUNCTIONS + PLAYER_DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'player model original reference stays external', name)
    assert not any(s.name in PLAYER_IMPORTS and s['st_shndx'] == 'SHN_ABS' for s in table), (
        'the player owners add no native import or alias')
    ranges = [(addresses[name], addresses[name] + record['sizes'][name]) for name in force]
    rel = elf.get_section_by_name('.rel' + FORCE_SECTION)
    assert rel is not None, 'player model linked relocations'
    symtab = elf.get_section(rel['sh_link'])
    tally = {}
    for item in rel.iter_relocations():
        inside = any(low <= item['r_offset'] < high for low, high in ranges)
        if not inside:
            continue
        target = symtab.get_symbol(item['r_info_sym'])
        if target.name not in PLAYER_IMPORTS:
            continue
        kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
        row = tally.setdefault(target.name, {})
        row[kind] = row.get(kind, 0) + 1
    assert tally == record['import_totals'], ('player model linked relocation routes equal the object', tally)
    callback = dict(record['callback'], linked_relocations=tally.get(PLAYER_CALLBACK),
                    final_value='original 0x80092234; the boot.elf immediate is not the final encoding, root qualifies '
                                'the generated/image encoding')
    return dict(force=force, force_total=len(shared_force['names']),
                section=FORCE_SECTION, ram=base, bytes=end - base, base=hex(base), end=hex(end),
                addresses={name: hex(address) for name, address in addresses.items()},
                extents={name: dict(start=hex(addresses[name]), bytes=record['sizes'][name]) for name in force},
                profile=dict(record['profile']), actor_palette=record['actor_palette'],
                pre_background=record['pre_background'], object_sha256=record['sha256'],
                source_sha256=record['source_sha256'], measured_profile=record['measured_profile'],
                measured_object_sha256=record['measured_object_sha256'],
                measured_object_equal=record['measured_object_equal'],
                frames={name: record['frames'][name]['frame'] for name in force}, frame_facts=record['frames'],
                frame_scope='per invocation only; no complete recursive stack bound',
                indirect_call_sites=record['indirect_call_sites'], direct_calls=record['direct_calls'],
                internal_calls=record['internal_calls'], helper_sites=record['helper_sites'],
                local_jumps=record['local_jumps'], relocations=tally, callback=callback, same_image=same_image,
                external=sorted(PLAYER_ORIGINAL_FUNCTIONS + PLAYER_DATA), data_views=player_data_views(),
                helper_tail='none: no helper, literal or state section; the model helper/literal tail is unchanged',
                unqualified=player_unresolved())


def player_generated(out, text, player):
    """Generated routes of the six player providers. Each provider appears exactly once with no dynamic LOOKUP route, and
    each body's direct calls (other owners, same-image services and original callees) equal its object JALs. DE448 and
    the four guest helpers keep one same-image provider each, no original body is copied, the callback is never called and
    no retired native player/attachment wrapper is emitted anywhere in the image."""
    calls = {}
    for name in player['force']:
        body = _body(text, name)
        found = {}
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            found[callee] = found.get(callee, 0) + 1
        assert not re.search(r'LOOKUP_FUNC\(', body), ('player model generated provider has no dynamic route', name)
        assert found == player['direct_calls'][name], ('player model generated direct calls equal the object', name, found)
        assert PLAYER_CALLBACK not in found, ('player model callback stays an address, never a call', name)
        calls[name] = found
    for name in PLAYER_REPLACEMENTS + PLAYER_SAME_IMAGE:
        assert _providers(text, name) == 1, ('player model same-image provider exactly once', name)
    for name in PLAYER_ORIGINAL_FUNCTIONS:
        assert _providers(text, name) == 0, ('player model original stays external; no copied body', name)
    emitted = sorted(name for name in PLAYER_RETIRED_WRAPPERS if re.search(r'\b' + name + r'\s*\(', text))
    assert not emitted, ('player model: retired native wrapper in the generated image', emitted)
    return dict(calls=calls,
                dynamic_routes='none: the six providers make only direct calls',
                callback=dict(name=PLAYER_CALLBACK, original_address='0x80092234',
                              final_encoding='root local qualification of the generated immediate'))


def player_data_identity(data):
    """Each player table name keeps exactly its one absolute original identity in the data reference syms. The caller adds
    missing names once through the existing binding loop. Names only: no table bytes, length or definition."""
    rows = {}
    for name in PLAYER_DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('player model original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def player_data_views():
    """The checked private partial views (player_model_layout.h) of the five original tables: 16-byte tier rows interleaved
    from D_80117DD0 and the 4-byte map/tier rows of D_80117DF0, terminated by map -1. Row strides only, from the reviewed
    public source: no table length, allocation bound, clamp, copy or content claim."""
    views = {
        'D_80117DD0': ('PlayerModelDistanceRow: f32 distance threshold per tier', 0x10),
        'D_80117DD4': ('PlayerModelTierWordRow: s32 heap credit per tier (D_80117DD0 + 4)', 0x10),
        'D_80117DD8': ('PlayerModelTierWordRow: s32 form resource per tier when func_8009EA2C returns zero '
                       '(D_80117DD0 + 8)', 0x10),
        'D_80117DDC': ('PlayerModelTierWordRow: s32 form resource per tier when func_8009EA2C returns nonzero '
                       '(D_80117DD0 + 0xC)', 0x10),
        'D_80117DF0': ('PlayerModelMapTierRow: s16 map, s16 tier; terminated by map -1', 4)}
    aliases = [dict(base='D_80117DD0', alias=name, offset=int(name[2:], 16) - 0x80117DD0)
               for name in ('D_80117DD4', 'D_80117DD8', 'D_80117DDC')]
    return dict(views={name: dict(view=view, address=hex(int(name[2:], 16)), row_stride=stride, section='.core2',
                                  original_elf_section_index=16, symbol_size=0, whole_allocation_claim=False)
                       for name, (view, stride) in views.items()},
                aliases=aliases,
                table_lengths='none claimed; signed tier -1 and the map sentinel stay original source behavior',
                allocation_claim=False)


def player_retired_hooks():
    """The frozen four player resource-tier and two attachment retirement records, with their family and source."""
    return [dict(func=func, pc=hex(pc), name=name, family=family, source=PLAYER_RETIRED_SOURCE)
            for (func, pc, name), family in zip(PLAYER_RETIRED_HOOKS, PLAYER_RETIRED_FAMILIES)]


def player_raw_evidence(before, actual, retired, selected):
    """Raw evidence of the six replaced originals on any route. retired is the four player and two attachment retirement
    records of bk_pipeline_hooks, in this exact frozen order. The baseline parent never carried those BK-only rows: each
    retired seam PC is an original instruction of its clean parent row with no wrapper call, and the original JAL the
    selected owner now follows lexically is still there. On every route, OFF included, each emitted raw row equals its clean
    parent (no hook or instruction edit) and no raw body calls a retired wrapper. This proves the clean rows only; the delta
    from the previous admitted corpus is root's proof."""
    assert type(selected) is bool, 'player model raw evidence takes the explicit BK selection'
    retired_rows = [tuple(row) for row in retired]
    assert retired_rows == list(PLAYER_RETIRED_HOOKS), ('player model frozen retired rows', retired_rows)
    rows = {}
    for func in PLAYER_REPLACEMENTS:
        assert func in before and func in actual, ('player model original raw row is present', func)
        parent = before[func]
        assert actual[func] == parent, ('player model original raw row equals its clean baseline parent', func)
        seams = [(pc, name) for owner, pc, name in PLAYER_RETIRED_HOOKS if owner == func]
        for pc, name in seams:
            injected = re.search(r'\b%s\s*\(' % name, parent)
            assert not injected, ('player model baseline parent carries no BK-only row', func, name)
            assert '    // 0x%08X:' % pc in parent, ('player model retired seam PC is an original instruction', func, hex(pc))
            original_call = PLAYER_RAW_SEAM_CALLS.get(pc)
            if original_call is not None:
                jal_pc, target = original_call
                kept = re.search(r'// 0x%08X: jal\s+0x%08X\b' % (jal_pc, target), parent)
                assert kept, ('player model original JAL of the retired seam stays', func, hex(jal_pc), hex(target))
        rows[func] = dict(raw_equal=actual[func] == parent, retired_seam_pcs=[hex(pc) for pc, _ in seams],
                          retired_wrappers=[name for _, name in seams])
    emitted = sorted({name for name in PLAYER_RETIRED_WRAPPERS for body in actual.values()
                      if re.search(r'\b' + name + r'\s*\(', body)})
    assert not emitted, ('player model: retired native wrapper emitted in a raw body', emitted)
    return rows


def player_unresolved():
    """Factual open player measurements and proofs, emitted before the existing MODEL_UNQUALIFIED gate for root review."""
    return [
        'final value of the func_80092234 callback address in the generated code and image (must be the original '
        '0x80092234); boot.elf undefined-reference immediates are not final encodings',
        'external ABI obligations: the source spelling of func_8009EA2C(void), six-word func_80100D24, float/word draw and '
        'backpack argument classes, the explicit resource word into func_800D6CEC and ordinary argument forwarding into '
        'nested old-style callees; prototypes are not proof of a complete callee ABI',
        'func_80093FD4 keeps its inherited s32 spelling with no defined result (recorded return-type warning); its only '
        'qualified direct caller func_80092EC8 discards v0; no value is invented',
        'func_800942D0 signed heap word addition relies on the selected ordinary word add and no fast-math profile',
        'import accounting (count correction; P1 CF=true adds the demo predicate): 55 imports = 5 data + 4 existing helpers + '
        'DE448 + 45 original functions (44 direct callees plus the callback address); this owner asserts the exact name lists',
        'any ACTOR/PRE profile other than the measured ACTOR1/PRE1: structurally checked here, never claimed '
        'byte-identical; the OFF object fact is recorded only',
        'the installed compiler dependency closure and object identity: root rechecks both after installation',
        'the selected raw delta against the previous admitted corpus: exactly the four player and two attachment hook '
        'removals; final native interposition of the six providers and absence of hidden providers',
        'whole six-owner operation (resource tier, pending/install, heap gate, body draw, callback and attachment bracket) '
        'belongs to root\'s separate actual operation fixture']


def _literal_contribution(unit, object_record, provenance):
    """One concrete contribution to the existing .tooie_model_literals owner: an object's actual literal pool, word-sized
    and measured. The object's measured words are the one authority. compile_owner attaches both contributions to the
    model record for linked."""
    sections = []
    words = []
    alignment = 1
    for row in object_record['literal_pool']:
        sections.append(row['section'])
        alignment = max(alignment, row['alignment'])
        words.extend(row['words'])
    byte_count = object_record['literal_bytes']
    word_sized = len(words) * 4 == byte_count
    assert word_sized, ('model literal contribution is exactly its measured words', unit, byte_count, sections)
    return dict(unit=unit, sections=sections, bytes=byte_count, alignment=alignment, words=words,
                provenance=provenance)


# ---- Nested shadow component: object checks, references, compile, link, generated routes, registry, data and raw ----


def _shadow_relocations(elf, functions, literal_index):
    """Relocations of the shadow owners' force code, recorded per owning function. An undefined target is an import: an
    original data HI16/LO16 address (its immediate, such as a physical display-list addend, is kept as found) or a direct
    R_MIPS_26 JAL. A defined R_MIPS_26 target in the force section is a JAL to the entry of another of the nine owners or
    a J that stays inside its function. A local HI16/LO16 addresses only the object's own .rodata.cst4 pool. Nothing
    else is admitted."""
    starts = {symbol['st_value']: symbol.name for symbol in functions}
    imports = {}
    calls = {}
    internal = {}
    jumps = {}
    literal_routes = []
    data_immediates = {}
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        assert applied.name == FORCE_SECTION, ('shadow relocation section', applied.name)
        table = elf.get_section(section['sh_link'])
        code = applied.data()
        for item in section.iter_relocations():
            kind = item['r_info_type']
            offset = item['r_offset']
            target = table.get_symbol(item['r_info_sym'])
            assert kind in RELOCATION_NAMES, ('shadow relocation kind', target.name, kind)
            owners = [s for s in functions if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owners) == 1, ('shadow relocation inside one owner', offset)
            owner = owners[0]
            owner_offset = offset - owner['st_value']
            word = int.from_bytes(code[offset:offset + 4], 'big')
            opcode = word >> 26
            kind_name = RELOCATION_NAMES[kind]
            if target['st_shndx'] == 'SHN_UNDEF':
                assert target.name, ('shadow import relocation names its target', owner.name, offset)
                if kind == 4:
                    assert opcode == 3, ('shadow call import is a direct JAL', owner.name, target.name)
                    calls.setdefault(owner.name, []).append((owner_offset, target.name))
                else:
                    sites = data_immediates.setdefault(target.name, [])
                    sites.append(dict(owner=owner.name, owner_offset=owner_offset, kind=kind_name,
                                      immediate='0x%04X' % (word & 0xFFFF)))
                row = imports.setdefault(owner.name, {}).setdefault(target.name, {})
                row[kind_name] = row.get(kind_name, 0) + 1
                continue
            index = target['st_shndx']
            assert isinstance(index, int), ('shadow defined relocation target', owner.name, target.name)
            is_section_symbol = target['st_info']['type'] == 'STT_SECTION'
            if kind == 4:
                in_force = index == section['sh_info'] and (is_section_symbol or target.name in SHADOW_REPLACEMENTS)
                assert in_force, ('shadow defined jump target lies in the force section', owner.name, target.name)
                destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
                if opcode == 2:
                    inside = owner['st_value'] <= destination < owner['st_value'] + owner['st_size']
                    assert inside, ('shadow J stays inside its owner', owner.name, hex(destination))
                    jumps[owner.name] = jumps.get(owner.name, 0) + 1
                    continue
                callee = starts.get(destination)
                internal_entry = opcode == 3 and callee is not None and callee != owner.name
                assert internal_entry, ('shadow internal JAL targets another owner entry', owner.name, hex(destination))
                calls.setdefault(owner.name, []).append((owner_offset, callee))
                row = internal.setdefault(owner.name, {})
                row[callee] = row.get(callee, 0) + 1
                continue
            is_local = is_section_symbol or target['st_info']['bind'] == 'STB_LOCAL'
            addresses_pool = index == literal_index and is_local
            assert addresses_pool, ('shadow local HI16/LO16 addresses only its source literal pool', owner.name, target.name)
            literal_routes.append(dict(owner=owner.name, owner_offset=owner_offset, force_offset=offset, kind=kind_name,
                                       symbol=target.name, pool_offset=target['st_value'], immediate=word & 0xFFFF))
    literal_routes.sort(key=lambda route: route['force_offset'])
    for owner_calls in calls.values():
        owner_calls.sort()
    return dict(imports=imports, calls=calls, internal=internal, jumps=jumps, literal_routes=literal_routes,
                data_immediates=data_immediates)


def _shadow_object_facts(elf, profile):
    """The shadow object's finite checks: exactly its nine global owners, contiguous in .recomp_force_patch in their exact
    order; no emitted local or outlined helper, data, BSS, common, TLS or GOT; one source .rodata.cst4 pool inside its
    40-byte bound; the 90-name import closure; no dynamic call; and the bounded relocation forms. Data addresses belong to
    their source owners and callee sets are source facts on every profile; exact layout, frames, call sequences, internal
    calls, pool words and literal routes are compared and recorded, never asserted, under the measured ACTOR1/PRE1
    profile."""
    unit = guest_build_inputs.UNITS[SHADOW_UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    names = [s.name for s in functions]
    only_globals = (len(set(names)) == len(names)
                    and not unit.local_definitions
                    and all(s['st_info']['bind'] == 'STB_GLOBAL' for s in functions))
    assert only_globals, ('shadow defines only global owners (no emitted local or outlined helper)', names)
    definitions_match = (sorted(names) == sorted(unit.public_definitions) == sorted(unit.force_definitions)
                         == sorted(SHADOW_REPLACEMENTS))
    assert definitions_match, ('shadow public definitions', names)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert set(placed.values()) == {FORCE_SECTION}, ('shadow placement', placed)
    ordered = sorted(functions, key=lambda s: s['st_value'])
    order = [s.name for s in ordered]
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    assert set(imports) == set(SHADOW_IMPORTS), ('shadow import closure', sorted(set(imports) ^ set(SHADOW_IMPORTS)))
    owned = [s.name for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
             and s['st_shndx'] != 'SHN_UNDEF']
    assert not owned, ('shadow adds no data, BSS, common or TLS', owned)
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    required = {FORCE_SECTION, SHADOW_LITERAL_SECTION}
    allowed = required | {'.reginfo', '.MIPS.abiflags'}
    assert required <= set(sections) <= allowed, (
        'shadow sections: force code and its source literal pool only (no text, data, BSS, GOT or small data)', sections)
    force = sections[FORCE_SECTION]
    pool = sections[SHADOW_LITERAL_SECTION]
    no_storage = not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values())
    force_is_code = force['type'] == 'SHT_PROGBITS' and force['flags'] & 6 == 6
    assert force_is_code and no_storage, ('shadow code section', sections)
    pool_is_constant = (pool['type'] == 'SHT_PROGBITS'
                        and not pool['flags'] & 4
                        and not pool['flags'] & 1
                        and pool['alignment'] == SHADOW_LITERAL_ALIGNMENT
                        and 0 < pool['bytes']
                        and pool['bytes'] % 4 == 0)
    assert pool_is_constant, ('shadow literal pool is bounded read-only source data', pool)
    cursor = 0
    for symbol in ordered:
        assert symbol['st_value'] == cursor and symbol['st_size'] > 0, (
            'shadow owners tile the force section', symbol.name, symbol['st_value'], cursor)
        cursor += symbol['st_size']
    assert cursor == force['bytes'], ('shadow force section tiling', cursor, force)
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, facts in frames.items():
        ordinary = facts['frame'] > 0 and facts['saves_ra'] and not facts['indirect_call_sites']
        assert ordinary, ('shadow owner keeps its ordinary frame and makes no dynamic call', name, facts)
    literal_index = elf.get_section_index(SHADOW_LITERAL_SECTION)
    routes = _shadow_relocations(elf, ordered, literal_index)
    relocations = routes['imports']
    totals = {}
    for rows in relocations.values():
        for name, row in rows.items():
            entry = totals.setdefault(name, {})
            for kind, count in row.items():
                entry[kind] = entry.get(kind, 0) + count
    assert set(totals) == set(SHADOW_IMPORTS), (
        'shadow relocates every import', sorted(set(totals) ^ set(SHADOW_IMPORTS)))
    for name, row in totals.items():
        if name in SHADOW_DATA:
            kinds = {'R_MIPS_HI16', 'R_MIPS_LO16'}
        else:
            kinds = {'R_MIPS_26'}
        assert set(row) <= kinds, ('shadow import relocation kind', name, row)
    for name in SHADOW_DATA:
        users = sorted(owner for owner, rows in relocations.items() if name in rows)
        expected_users = sorted(SHADOW_DATA_OWNERS[name])
        assert users == expected_users, ('shadow original data address belongs to its source owners', name, users)
    sequences = {}
    direct_calls = {}
    for name in order:
        sequence = [callee for _, callee in routes['calls'].get(name, [])]
        counts = {}
        for callee in sequence:
            counts[callee] = counts.get(callee, 0) + 1
        expected_callees = set(SHADOW_MEASURED['calls'][name])
        assert set(sequence) == expected_callees, (
            'shadow owner callee set', name, sorted(set(sequence) ^ expected_callees))
        sequences[name] = sequence
        direct_calls[name] = counts
    content = elf.get_section(literal_index).data()
    values = [int.from_bytes(content[i:i + 4], 'big') for i in range(0, len(content), 4)]
    literal_bytes = pool['bytes']
    for route in routes['literal_routes']:
        in_pool = (route['pool_offset'] % 4 == 0
                   and 0 <= route['pool_offset'] < literal_bytes
                   and route['immediate'] == 0)
        assert in_pool, ('shadow literal route addresses its own pool', route)
    sizes = {s.name: s['st_size'] for s in functions}
    offsets = {s.name: s['st_value'] for s in functions}
    measured = profile == MEASURED_PROFILE
    if measured:
        layout = {n: (offsets[n], sizes[n], frames[n]['frame'], len(frames[n]['indirect_call_sites'])) for n in order}
        literal_routes = tuple((route['owner'], route['owner_offset'], route['kind'], route['pool_offset'])
                               for route in routes['literal_routes'])
        actual = dict(force_bytes=force['bytes'], literal_bytes=literal_bytes, literal_alignment=pool['alignment'],
                      literal_words=tuple(values), layout=layout,
                      calls={n: tuple(sequences[n]) for n in order}, internal_calls=routes['internal'],
                      literal_routes=literal_routes)
        measured_facts = _measured_equal(actual, SHADOW_MEASURED)
    else:
        measured_facts = None
    pool_record = [dict(section=SHADOW_LITERAL_SECTION, alignment=pool['alignment'],
                        words=['0x%08X' % value for value in values])]
    return dict(definitions=sorted(names), force_order=order, imports=imports, placement=placed,
                allocated_sections=sections, frames=frames, sizes=sizes, offsets=offsets, relocations=relocations,
                import_totals=totals, internal_calls=routes['internal'], local_jumps=routes['jumps'],
                direct_calls=direct_calls, call_sequences=sequences, data_immediates=routes['data_immediates'],
                literal_bytes=literal_bytes, literal_pool=pool_record, literal_routes=routes['literal_routes'],
                indirect_call_sites={n: frames[n]['indirect_call_sites'] for n in order}, measured_profile=measured,
                measured_facts_equal=measured_facts)


def shadow_reference_rows(root):
    """The 84 selected.syms function identities of the shadow component, each exactly once at its exact reference section
    index, section, VRAM and bytes (SHADOW_REFERENCE_AND_LITERAL_FACTS_49): the nine replaced originals (ordinary resident
    .core2 rows, never omitted, ignored, aliased or restored), the DE448 original row whose provider is the existing
    same-image .recomp_patch owner, and the 74 original callees including the aliased names. The eight existing guest
    services have no original row; the seven data identities are checked by shadow_data_identity."""
    sections = toml.loads((root / 'config/selected.syms.toml').read_text())['section']
    rows = {}
    for name, expected in SHADOW_REFERENCES.items():
        found = [(index, section, function) for index, section in enumerate(sections)
                 for function in section.get('functions', []) if function['name'] == name]
        assert len(found) == 1, ('shadow original reference row exactly once', name, len(found))
        index, section, function = found[0]
        actual = (index, section['name'], function['vram'], function['size'])
        assert actual == expected, ('shadow original reference identity', name, actual)
        if name in SHADOW_REPLACEMENTS:
            role = 'replaced original'
        elif name == PLAYER_DRAW_OWNER:
            role = 'original row; existing same-image draw_boundaries.c provider'
        else:
            role = 'original import'
        rows[name] = dict(reference_section_index=index, section=section['name'], vram=hex(function['vram']),
                          bytes=function['size'], role=role)
    for name in SHADOW_BK_SERVICES + SHADOW_COMPOSITOR_SERVICES:
        found = [function for section in sections for function in section.get('functions', [])
                 if function['name'] == name]
        assert not found, ('shadow same-image service has no original reference row', name, len(found))
    return rows


def _shadow_compile(root, out, run, kept, win, actor_palette, pre_background):
    """Compile and check the shadow object once with the model's flags plus its local divide option and explicit
    ACTOR/PRE selection. Its catalog row must be the model profile with only its private header and the two declared
    direct A7 headers, its fixed flags exactly the model's then '-mllvm', '-mno-check-zero-division' (dropping only the
    redundant implicit check after the source's explicit width == 0 trap; never a blanket omission). The source has no
    ACTOR/PRE conditional, so those defines are selection plumbing, not shadow behavior. The measured object digest is
    compared only under its own ACTOR1/PRE1 profile and never becomes an admission pin."""
    unit = guest_build_inputs.UNITS[SHADOW_UNIT]
    model_unit = guest_build_inputs.UNITS[UNIT]
    catalog_row_is_owned = (
        unit.source == SHADOW_ACCEPTED_INPUTS[0][0]
        and unit.output == SHADOW_OUTPUT
        and tuple(unit.selection_defines) == SELECTION
        and tuple(unit.fixed_flags) == tuple(model_unit.fixed_flags) + ('-mllvm', '-mno-check-zero-division')
        and tuple(unit.includes) == tuple(model_unit.includes)
        and tuple(unit.local_headers) == SHADOW_LOCAL_HEADERS
        and tuple(unit.public_headers) == SHADOW_PUBLIC_HEADERS
        and tuple(unit.public_definitions) == SHADOW_REPLACEMENTS
        and tuple(unit.force_definitions) == SHADOW_REPLACEMENTS
        and not unit.local_definitions
        and not unit.definitions_selected_by
        and not unit.runtime_headers)
    assert catalog_row_is_owned, ('shadow catalog row is the model profile plus the local divide option, with its '
                                  'private header only', unit.id)
    row, argv, result = _compile_unit(root, out, run, SHADOW_UNIT, kept, win, actor_palette, pre_background)
    profile = {'TOOIE_ACTOR_PALETTE': int(actor_palette), 'TOOIE_PRE_BACKGROUND': int(pre_background)}
    with row.object.open('rb') as stream:
        record = _shadow_object_facts(ELFFile(stream), profile)
    inputs = row.input_hashes()
    custody = _custody(root, inputs, SHADOW_ACCEPTED_INPUTS, 'shadow')
    digest = sha(row.object)
    measured = record['measured_profile']
    measured_object_sha256 = None
    measured_object_equal = None
    measurement = None
    if measured:
        measured_object_sha256 = SHADOW_MEASURED['object_sha256']
        measured_object_equal = digest == measured_object_sha256
        measurement = {key: SHADOW_MEASURED[key] for key in SHADOW_MEASUREMENT_RECORDS}
    record.update(sha256=digest, measured_object_sha256=measured_object_sha256, source_custody=custody,
                  measured_object_equal=measured_object_equal, measurement=measurement, compile_argv=argv,
                  inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile,
                  actor_palette=actor_palette, pre_background=pre_background,
                  source_sha256=custody[SHADOW_ACCEPTED_INPUTS[0][0]]['sha256'],
                  header_sha256=custody[SHADOW_ACCEPTED_INPUTS[1][0]]['sha256'],
                  public_headers=list(SHADOW_PUBLIC_HEADERS),
                  profile_scope='ACTOR_PALETTE/PRE_BACKGROUND are the model selection plumbing; the shadow source has no '
                                'conditional on either, so they select no shadow body behavior',
                  header_closure='inputs: declared inputs only (shadow_producer.c, shadow_producer.h and the declared '
                                 'direct A7 headers ultra64.h, vector.h, core2/1EA1DA0.h, 1EC8070.h, 1ECA640.h and 1ECB9F0.h); '
                                 'dependencies: actual producer compile prerequisites, '
                                 'object freshness only; the compiler full transitive closure is not claimed here and '
                                 'root rechecks it and the object identity after installation',
                  original_references=shadow_reference_rows(root))
    return record


def shadow_force_order(record):
    """The shadow nine in their exact object order, inside their measured same-link force contribution span."""
    return list(record['force_order'])


def shadow_linked(elf, record, shared_force, image_end):
    """The shadow nine are the shadow unit's own same-link contribution to the shared force section (shared_force),
    contiguous in their exact object order at their object offsets, wherever the link order places it. They add
    no private section; their literal addresses resolve into the existing model literal section, so the model
    helper/literal tail still closes the image. DE448 keeps its one .recomp_patch owner and the eight existing services
    one executable provider each; original callees and data stay external with no native alias."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = shadow_force_order(record)
    measured, span = list(shared_force['members'].get(SHADOW_UNIT, ())), shared_force['spans'].get(SHADOW_UNIT)
    assert sorted(force) == sorted(SHADOW_REPLACEMENTS) and measured == force and span, (
        'shadow replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    addresses = {}
    for name in force:
        symbol = defined.get(name)
        provider = (symbol is not None
                    and symbol['st_info']['type'] == 'STT_FUNC'
                    and symbol['st_info']['bind'] == 'STB_GLOBAL'
                    and symbol['st_shndx'] == force_index
                    and symbol['st_size'] == record['sizes'][name])
        assert provider, ('shadow linked force provider', name)
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        assert len(providers) == 1, ('shadow provider exactly once', name, len(providers))
        addresses[name] = symbol['st_value']
    base = addresses[force[0]]
    end = base + record['allocated_sections'][FORCE_SECTION]['bytes']
    assert base % 4 == 0 and base == span[0] and end - base == span[1], ('shadow force extent is its contribution span', hex(base), span)
    offsets_kept = all(addresses[name] - base == record['offsets'][name] for name in force)
    assert offsets_kept, ('shadow keeps its exact object order and offsets', {n: hex(a) for n, a in addresses.items()})
    inside_force = end <= force_section['sh_addr'] + force_section['sh_size']
    assert inside_force and end <= image_end, 'shadow force extent'
    same_image = {}
    for name in SHADOW_SAME_IMAGE:
        providers = [s for s in table if s.name == name and s['st_shndx'] != 'SHN_UNDEF']
        single = (len(providers) == 1
                  and providers[0]['st_info']['type'] == 'STT_FUNC'
                  and isinstance(providers[0]['st_shndx'], int))
        assert single, ('shadow same-image provider exactly once', name)
        symbol = providers[0]
        owner = elf.get_section(symbol['st_shndx'])
        if name == PLAYER_DRAW_OWNER:
            section_ok = owner.name == PLAYER_DRAW_OWNER_SECTION
        else:
            section_ok = owner.name != FORCE_SECTION
        provider_ok = owner['sh_flags'] & 6 == 6 and ORIGIN <= symbol['st_value'] < image_end and section_ok
        assert provider_ok, ('shadow same-image provider in its actual executable section', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in SHADOW_ORIGINAL_CALLS + SHADOW_DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'shadow original reference stays external', name)
    assert not any(s.name in SHADOW_IMPORTS and s['st_shndx'] == 'SHN_ABS' for s in table), (
        'the shadow owners add no native import or alias')
    literal_index = elf.get_section_index(LITERALS)
    ranges = [(addresses[name], addresses[name] + record['sizes'][name]) for name in force]
    rel = elf.get_section_by_name('.rel' + FORCE_SECTION)
    assert rel is not None, 'shadow linked relocations'
    symtab = elf.get_section(rel['sh_link'])
    tally = {}
    literal_relocations = 0
    for item in rel.iter_relocations():
        inside = any(low <= item['r_offset'] < high for low, high in ranges)
        if not inside:
            continue
        target = symtab.get_symbol(item['r_info_sym'])
        kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
        if target.name in SHADOW_IMPORTS:
            row = tally.setdefault(target.name, {})
            row[kind] = row.get(kind, 0) + 1
            continue
        if kind not in ('R_MIPS_HI16', 'R_MIPS_LO16'):
            continue
        addresses_model_literals = literal_index is not None and target['st_shndx'] == literal_index
        assert addresses_model_literals, ('shadow literal address resolves into the model literal section', target.name)
        literal_relocations += 1
    assert tally == record['import_totals'], ('shadow linked relocation routes equal the object', tally)
    assert literal_relocations == len(record['literal_routes']), (
        'shadow linked literal relocations equal the object literal routes', literal_relocations)
    return dict(force=force, force_total=len(shared_force['names']),
                section=FORCE_SECTION, ram=base, bytes=end - base, base=hex(base), end=hex(end),
                addresses={name: hex(address) for name, address in addresses.items()},
                extents={name: dict(start=hex(addresses[name]), bytes=record['sizes'][name]) for name in force},
                profile=dict(record['profile']), actor_palette=record['actor_palette'],
                pre_background=record['pre_background'], object_sha256=record['sha256'],
                source_sha256=record['source_sha256'], header_sha256=record['header_sha256'],
                measured_profile=record['measured_profile'], measured_object_sha256=record['measured_object_sha256'],
                measured_object_equal=record['measured_object_equal'], measurement=record['measurement'],
                frames={name: record['frames'][name]['frame'] for name in force}, frame_facts=record['frames'],
                frame_scope='per invocation only; no whole-game or recursive stack bound',
                indirect_call_sites=record['indirect_call_sites'], direct_calls=record['direct_calls'],
                call_sequences=record['call_sequences'], internal_calls=record['internal_calls'],
                local_jumps=record['local_jumps'], relocations=tally, data_immediates=record['data_immediates'],
                literal_routes=record['literal_routes'], literal_section=LITERALS,
                literal_relocations=literal_relocations, same_image=same_image,
                external=sorted(SHADOW_ORIGINAL_CALLS + SHADOW_DATA), data_views=shadow_data_views(),
                retired_source=SHADOW_RETIRED_SOURCE,
                helper_tail='none: no helper or state section; the shadow pool is the second contribution to the '
                            'existing model literal tail, which still closes the image',
                unqualified=shadow_unresolved())


def shadow_generated(out, text, shadow):
    """Generated routes of the nine shadow providers. Each provider appears exactly once with no dynamic LOOKUP route, and
    each body's direct calls equal its object JALs, classified as same-unit owner calls, existing same-image services
    (DE448 and the eight helpers), the public OS call in its existing spelling and original callees. Original sqrtf is generated only in its one
    public renamed spelling sqrtf_recomp (N64Recomp renamed_funcs), compared as sqrtf and never an OS/native import.
    Each same-image service keeps one provider, no original body is copied and no retired shadow transport is emitted in
    the image. Any other generated spelling fails here and stays root's measurement."""
    sqrtf_route = dict(original='sqrtf', generated_call='sqrtf_recomp', sites={},
                       disposition='original service with its original reference row; not OS, same-image or native')
    calls = {}
    call_routes = {}
    os_routes = {}
    for name in shadow['force']:
        body = _body(text, name)
        found = {}
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', body):
            found[callee] = found.get(callee, 0) + 1
        assert not re.search(r'LOOKUP_FUNC\(', body), ('shadow generated provider has no dynamic route', name)
        # Public codegen renames original sqrtf (renamed_funcs): admit only that exact spelling, never the raw one, and
        # compare it as the original identity; the whole-map object equality below fixes its exact owner/site count.
        assert 'sqrtf' not in found, ('shadow generated original sqrtf has only its renamed spelling', name)
        renamed_sqrtf = found.pop('sqrtf_recomp', 0)
        if renamed_sqrtf:
            found['sqrtf'] = renamed_sqrtf
            sqrtf_route['sites'][name] = renamed_sqrtf
        for os_name in SHADOW_OS_CALLS:
            plain = found.pop(os_name, 0)
            suffixed = found.pop(os_name + '_recomp', 0)
            if plain == 0 and suffixed == 0:
                continue
            assert not (plain and suffixed), ('shadow public OS call has one generated spelling', name, os_name)
            if plain:
                spelling = os_name
            else:
                spelling = os_name + '_recomp'
            found[os_name] = plain + suffixed
            os_routes[os_name] = dict(owner=name, generated_call=spelling, sites=plain + suffixed,
                                      disposition=OS_DISPOSITION[os_name])
        assert found == shadow['direct_calls'][name], ('shadow generated direct calls equal the object', name, found)
        retired_in_body = sorted(wrapper for wrapper in SHADOW_RETIRED_WRAPPERS
                                 if re.search(r'\b' + wrapper + r'\s*\(', body))
        assert not retired_in_body, ('shadow generated body calls a retired transport', name, retired_in_body)
        routes = dict(internal={}, same_image={}, os={}, original={})
        for callee, count in found.items():
            if callee in SHADOW_REPLACEMENTS:
                category = 'internal'
            elif callee in SHADOW_SAME_IMAGE:
                category = 'same_image'
            elif callee in SHADOW_OS_CALLS:
                category = 'os'
            else:
                assert callee in SHADOW_ORIGINAL_CALLS, ('shadow generated callee is an original reference', name, callee)
                category = 'original'
            routes[category][callee] = count
        calls[name] = found
        call_routes[name] = routes
    for name in SHADOW_REPLACEMENTS + SHADOW_SAME_IMAGE:
        assert _providers(text, name) == 1, ('shadow same-image provider exactly once', name)
    for name in SHADOW_ORIGINAL_CALLS:
        assert _providers(text, name) == 0, ('shadow original stays external; no copied body', name)
    assert _providers(text, 'sqrtf_recomp') == 0, ('shadow original sqrtf stays external in its renamed spelling; '
                                                   'no copied body', 'sqrtf_recomp')
    for name in SHADOW_OS_CALLS:
        assert _providers(text, name + '_recomp') == 0, ('no duplicate OS implementation in the image', name)
    emitted = sorted(wrapper for wrapper in SHADOW_RETIRED_WRAPPERS if re.search(r'\b' + wrapper + r'\s*\(', text))
    assert not emitted, ('shadow: retired transport in the generated image', emitted)
    return dict(calls=calls, call_routes=call_routes, os_routes=os_routes, sqrtf_route=sqrtf_route,
                dynamic_routes='none: the nine providers make only direct calls; no shadow callback table or dispatch')


def shadow_registry_rows(out, shadow):
    """Each shadow provider's generated registry row: once in the shared force slot, no alias or restoration row."""
    return geometry_registry_rows(out, shadow)


def shadow_data_identity(data):
    """Each shadow data name keeps exactly its one absolute original identity in the data reference syms (D_80127658 keeps
    its existing row; the caller adds the six missing names once through the existing binding loop). Names and addresses
    only: no duplicate row, new patch storage, table bytes or length."""
    rows = {}
    for name in SHADOW_DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('shadow original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def shadow_data_views():
    """Source-backed views of the seven original data identities: the two display lists are addresses only (no list
    extent), the three initial-value prefixes are 12, 8 and 12 bytes, and the cursor and light vector pointer are one word
    each. The original symbol_size 0 bounds nothing; these are view extents, never allocation maxima; no overlap."""
    spans = sorted((int(name[2:], 16), size) for name, (_, size) in SHADOW_DATA_VIEWS.items() if size)
    no_overlap = all(low + size <= high for (low, size), (high, _) in zip(spans, spans[1:]))
    assert no_overlap, 'shadow source views overlap'
    views = {}
    for name in SHADOW_DATA:
        view, size = SHADOW_DATA_VIEWS[name]
        original_index, section = SHADOW_DATA_ORIGINS[name]
        views[name] = dict(view=view, address=hex(int(name[2:], 16)), source_view_bytes=size, section=section,
                           original_elf_section_index=original_index, symbol_size=0, whole_allocation_claim=False)
    missing = [name for name in SHADOW_DATA if name not in SHADOW_DATA_BOUND]
    return dict(views=views, bound_names=list(SHADOW_DATA_BOUND), names_added_by_binding_loop=missing,
                provenance='original section/index facts only; no newly emitted section or runtime relocation map',
                allocation_claim=False)


def shadow_retired_hooks():
    """The frozen sixteen retired shadow transport records (function, PC, former wrapper, family and source)."""
    return [dict(func=func, pc=hex(pc), name=name, family=family, source=SHADOW_RETIRED_SOURCE)
            for (func, pc, name), family in zip(SHADOW_RETIRED_HOOKS, SHADOW_RETIRED_FAMILIES)]


def _strip_shadow_observers(func, text, selected):
    """Remove each co-located observer call of func at its exact PC placement and return the remaining text and the
    observers found. An observer that never coexists with BK is refused on the BK route."""
    observed = []
    for owner, pc, name, coexists_with_bk in SHADOW_COLOCATED_OBSERVERS:
        if owner != func:
            continue
        call = '    %s(rdram, ctx);\n' % name
        count = text.count(call)
        assert count <= 1, ('shadow co-located observer at most once', func, name, count)
        if count == 0:
            continue
        refused_with_bk = selected and not coexists_with_bk
        assert not refused_with_bk, ('shadow observer is never selected with BK', func, name)
        marker = '    // 0x%08X:' % pc
        tail = r'(?:    \w+\(rdram, ctx\);\n)*' + re.escape(marker)
        placed = re.search(re.escape(call) + tail, text)
        assert placed, ('shadow co-located observer keeps its PC placement', func, name, hex(pc))
        text = text.replace(call, '')
        observed.append(dict(pc=hex(pc), name=name))
    return text, observed


def shadow_raw_evidence(before, actual, retired, selected):
    """Raw evidence of the nine replaced originals. retired is the frozen sixteen shadow transport records in this exact
    order (bk_shadow_attach_hooks.RETIRED_HOOKS: the twelve producer/light rows, then the four compositor transports).
    Each retired seam PC is an original instruction of its clean parent row with no transport call; the A66C4 join label,
    the single allocator return epilogue and the lifetime entries are present in the parent. On the BK route each emitted
    raw row, after removing only any co-located observer at its exact PC placement, equals its clean parent and no raw
    body calls any of the sixteen transports. The selected BK configuration retires the A69D4/A6CF0/A6D60 optional
    observations and installs no co-located observer, so nothing is removed there; one found on the BK route would keep
    its raw placement but observe nothing, because the selected provider body runs instead. On a route without BK no body
    calls a BK-only producer/light transport; the compositor transports, those observers and other non-BK shadow hooks
    stay that route's own inventory. This proves the clean rows only; the delta from the previous admitted corpus is
    root's proof."""
    assert type(selected) is bool, 'shadow raw evidence takes the explicit BK selection'
    retired_rows = [tuple(row) for row in retired]
    assert retired_rows == list(SHADOW_RETIRED_HOOKS), ('shadow frozen retired rows', retired_rows)
    bk_only = set()
    for (_, _, name), family in zip(SHADOW_RETIRED_HOOKS, SHADOW_RETIRED_FAMILIES):
        if family != 'compositor':
            bk_only.add(name)
    rows = {}
    for func in SHADOW_REPLACEMENTS:
        assert func in before and func in actual, ('shadow original raw row is present', func)
        parent = before[func]
        seams = [(pc, name) for owner, pc, name in SHADOW_RETIRED_HOOKS if owner == func]
        for pc, name in seams:
            carried = re.search(r'\b%s\s*\(' % name, parent)
            assert not carried, ('shadow clean parent carries no transport row', func, name)
            marker = '    // 0x%08X:' % pc
            assert marker in parent, ('shadow retired seam PC is an original instruction', func, hex(pc))
        if func == SHADOW_JOIN_OWNER:
            joins = re.findall(r'^[ \t]*%s:$' % SHADOW_JOIN_LABEL, parent, re.M)
            assert len(joins) == 1, ('shadow A66C4 is one join label for its two predecessors', func, len(joins))
        if func == SHADOW_ALLOCATOR:
            for pc in SHADOW_ALLOCATOR_RETURN_SEAM:
                count = parent.count('    // 0x%08X:' % pc)
                assert count == 1, ('shadow allocator has a single return epilogue', func, hex(pc), count)
        if func in SHADOW_LIFETIME_ENTRIES:
            entry = '    // 0x%08X:' % int(func[len('func_'):], 16)
            at_entry = parent.index(entry) == parent.index('    // 0x')
            assert at_entry, ('shadow lifetime reset seam is the function entry', func)
        stripped, observed = _strip_shadow_observers(func, actual[func], selected)
        raw_equal = stripped == parent
        if selected:
            assert raw_equal, ('shadow raw row equals its clean parent apart from co-located observers', func)
        rows[func] = dict(raw_equal=raw_equal, retired_seam_pcs=[hex(pc) for pc, _ in seams],
                          retired_wrappers=[name for _, name in seams], observers=observed)
        if selected and observed:
            rows[func]['observation'] = ('unavailable: the selected provider body runs instead of this raw row, so these '
                                         'observers see no BK-route execution')
    if selected:
        forbidden = set(SHADOW_RETIRED_WRAPPERS)
    else:
        forbidden = bk_only
    emitted = sorted({name for name in forbidden for body in actual.values()
                      if re.search(r'\b' + name + r'\s*\(', body)})
    assert not emitted, ('shadow: retired transport emitted in a raw body', emitted)
    return rows


def shadow_unresolved():
    """Factual open shadow measurements and proofs, emitted before the existing MODEL_UNQUALIFIED gate for root review."""
    return [
        'linked literal placement: the later connected linker adds the shadow .rodata.cst4 pool to the existing '
        '.tooie_model_literals output section; root measures where each contribution lands after any constant merge (the '
        'shadow pool repeats 1.0 and shares 1.0 with the model). Only the union of the two source pools, the summed '
        'input-byte bound and the literal-section target of the shadow literal relocations are checked here',
        'catalog wiring: guest_build_inputs.SHADOW_PRODUCER_UNIT (value shadow_producer) and its row, including the '
        'view-relative spelling of its declared direct A7 headers (ultra64.h, vector.h), belong to the later connected '
        'packet; this module fails visibly until they exist',
        'data binding: the later connected packet adds D_8011A2F8, D_8011A350, D_8011A9CC, D_8011A9D8, D_8011A9E0 and '
        'D_8012AB00 once each through the existing absolute-original binding loop; D_80127658 keeps its one row',
        'retirement: no route installs the twelve BK producer/light rows (bk_shadow_attach_hooks.RETIRED_HOOKS is history '
        'only) and the BK selection installs none of the four compositor transports; the raw checks here prove the clean '
        'selected rows only. The BK selection also retires the three optional observations of the replaced frames (A69D4 '
        'rectangle, A6CF0 local, A6D60 fallback) with no replacement observer, so no co-located observer is installed '
        'there; one found on the BK route would keep its raw placement but observe nothing. Routes without BK keep those '
        'observers and the compositor transports as that route inventory',
        'generated spellings and final encodings: osVirtualToPhysical, sqrtf and the vector_* callees in the shadow bodies '
        'and the physical display-list address words (original address - 0x80000000) in the generated code and image are '
        'root codegen/image measurements; no undefined-symbol allowance or native alias is added',
        'external ABI obligations (SHADOW_ORIGINAL_CALL_ABI_01): the supplied C8760/C878C iterator words, the C89A8 flags '
        'byte, f32 bits travelling in integer argument words, the C90F4 result word and the func_800EF174 third word; '
        'caller prototypes are not proof of a complete callee ABI',
        'whole operation: per-invocation activation keys, the A66C4 join with two predecessors, the A69DC completion on '
        'every exit, the full-frame correction and mode scope, the positive-return allocator event and the entry lifetime '
        'resets belong to the separate root actual operation fixture; frames (A6250 488 bytes) are per invocation only, '
        'never a whole-game or recursive stack bound',
        'any ACTOR/PRE profile other than the measured ACTOR1/PRE1: structurally checked here, never claimed '
        'byte-identical; the OFF object (no authored code or state) is a recorded fact only',
        'the installed compiler dependency closure and object identity: root rechecks both after installation; final '
        'native interposition of the nine providers and absence of hidden providers are root image/provider proofs']


def layout_header(model, registry_section, force_section=0):
    """model_selection_layout.h: generated metadata, never guest fields. Zero ranges/counts when unselected; the
    private-name macros exist only when selected. The nested geometry five, sort three, cull/LOD eight, player six
    and shadow nine bind to the existing shared force slot (force_section) with their counts, first addresses and
    extents; they add no section, helper, state or name macro."""
    selected = bool(model)
    geometry = model['geometry'] if selected else dict(force=[], ram=0, bytes=0)
    sort = model['sort'] if selected else dict(force=[], ram=0, bytes=0)
    cull = model['cull'] if selected else dict(force=[], ram=0, bytes=0)
    player = model['player'] if selected else dict(force=[], ram=0, bytes=0)
    if selected:
        shadow = model['shadow']
    else:
        shadow = dict(force=[], ram=0, bytes=0)
    nested_slots_measured = (
        force_section > 0
        and len(geometry['force']) == len(GEOMETRY_REPLACEMENTS)
        and len(sort['force']) == len(SORT_REPLACEMENTS)
        and len(cull['force']) == len(CULL_REPLACEMENTS)
        and len(player['force']) == len(PLAYER_REPLACEMENTS)
        and len(shadow['force']) == len(SHADOW_REPLACEMENTS))
    assert not selected or nested_slots_measured, (
        'model geometry, sort, cull/LOD, player and shadow bind to the measured shared force slot')
    shadow_membership = sorted(shadow['force']) == sorted(SHADOW_REPLACEMENTS)
    assert not selected or shadow_membership, ('model shadow layout membership in measured order', shadow['force'])
    # MODEL-text: the helpers are .text rows; HELPERS_ROM/RAM/SIZE are the owner's member extent, not a section tuple.
    part = model['helpers'] if selected else dict(start=ORIGIN, end=ORIGIN, names=[], local_names={})
    literals = (model['literals'] if selected else None) or dict(ram=0, size=0)
    lines = ['#pragma once',
             '#define TOOIE_MODEL_SELECTED %du' % int(selected),
             '#define TOOIE_MODEL_LAYOUT_VERSION %du' % LAYOUT_VERSION,
             '#define TOOIE_MODEL_ACTOR_PALETTE %du' % (model['profile']['TOOIE_ACTOR_PALETTE'] if selected else 0),
             '#define TOOIE_MODEL_PRE_BACKGROUND %du' % (model['profile']['TOOIE_PRE_BACKGROUND'] if selected else 0),
             '#define TOOIE_MODEL_FORCE_FUNCS %du' % (len(model['force']) if selected else 0),
             '#define TOOIE_MODEL_HELPERS_FUNCS %du' % len(part['names']),
             '#define TOOIE_MODEL_HELPERS_LOCALS %du' % len(part['local_names'])]
    lines += ['#define TOOIE_MODEL_HELPERS_ROM 0x%Xu' % ((part['start'] - ORIGIN) if selected else 0),
              '#define TOOIE_MODEL_HELPERS_RAM 0x%Xu' % (part['start'] if selected else 0),
              '#define TOOIE_MODEL_HELPERS_SIZE 0x%Xu' % (part['end'] - part['start'])]
    lines += ['#define TOOIE_MODEL_TEXT_SECTION %du' % (registry_section if selected else 0),
              '#define TOOIE_MODEL_LITERALS 0x%08Xu' % literals['ram'],
              '#define TOOIE_MODEL_LITERALS_BYTES %du' % literals['size'],
              '#define TOOIE_MODEL_PRIOR_END 0x%08Xu' % (model['prior_end'] if selected else 0),
              '#define TOOIE_MODEL_IMAGE_END 0x%08Xu' % (model['image_end'] if selected else 0)]
    # The nested geometry five share the existing force slot: count, slot, first address and extent only.
    lines += ['#define TOOIE_MODEL_GEOMETRY_FORCE_FUNCS %du' % len(geometry['force']),
              '#define TOOIE_MODEL_GEOMETRY_FORCE_SECTION %du' % (force_section if selected else 0),
              '#define TOOIE_MODEL_GEOMETRY_FORCE_RAM 0x%08Xu' % geometry['ram'],
              '#define TOOIE_MODEL_GEOMETRY_FORCE_BYTES %du' % geometry['bytes']]
    # The nested sort three follow the geometry in that same slot: count, slot, first address and extent only.
    lines += ['#define TOOIE_MODEL_SORT_FORCE_FUNCS %du' % len(sort['force']),
              '#define TOOIE_MODEL_SORT_FORCE_SECTION %du' % (force_section if selected else 0),
              '#define TOOIE_MODEL_SORT_FORCE_RAM 0x%08Xu' % sort['ram'],
              '#define TOOIE_MODEL_SORT_FORCE_BYTES %du' % sort['bytes']]
    # The nested cull/LOD eight follow the sort in that same slot: count, slot, first address and extent only.
    lines += ['#define TOOIE_MODEL_CULL_FORCE_FUNCS %du' % len(cull['force']),
              '#define TOOIE_MODEL_CULL_FORCE_SECTION %du' % (force_section if selected else 0),
              '#define TOOIE_MODEL_CULL_FORCE_RAM 0x%08Xu' % cull['ram'],
              '#define TOOIE_MODEL_CULL_FORCE_BYTES %du' % cull['bytes']]
    # The nested player six follow the cull/LOD in that same slot: count, slot, first address and extent only.
    lines += ['#define TOOIE_MODEL_PLAYER_FORCE_FUNCS %du' % len(player['force']),
              '#define TOOIE_MODEL_PLAYER_FORCE_SECTION %du' % (force_section if selected else 0),
              '#define TOOIE_MODEL_PLAYER_FORCE_RAM 0x%08Xu' % player['ram'],
              '#define TOOIE_MODEL_PLAYER_FORCE_BYTES %du' % player['bytes']]
    # The nested shadow nine follow the player in that same slot: count, slot, first address and extent only. Their pool
    # shares the existing model literal macros; there is no shadow helper, name, state or section macro.
    if selected:
        shadow_force_section = force_section
    else:
        shadow_force_section = 0
    lines += ['#define TOOIE_MODEL_SHADOW_FORCE_FUNCS %du' % len(shadow['force']),
              '#define TOOIE_MODEL_SHADOW_FORCE_SECTION %du' % shadow_force_section,
              '#define TOOIE_MODEL_SHADOW_FORCE_RAM 0x%08Xu' % shadow['ram'],
              '#define TOOIE_MODEL_SHADOW_FORCE_BYTES %du' % shadow['bytes']]
    if selected:
        for key, name in private_names(model).items():
            lines.append('#define %s %s' % (key, name))
    return '\n'.join(lines) + '\n'
