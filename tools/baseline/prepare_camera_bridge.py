"""Explicit default-OFF camera image preparation; accepted OFF outputs stay separate."""
import hashlib
import json
import importlib.util
import io
import os
import re
from pathlib import Path
import toml
import prepare_baseline_raw
import prepare_render_bridge as accepted
import prepare_silo_bridge as held
import prepare_boot_heap as boot_owner
import prepare_cpu625 as cpu_owner
import prepare_minimum_host as host_owner
import minimum_host_hooks as host_hooks
import prepare_npc665 as npc_owner
import prepare_backpack621 as backpack_owner
import prepare_graphics_rate as rate_owner
import prepare_quiet_talon_trot as quiet_owner
import prepare_talon_trot_toggle as trot_owner
import prepare_modern_fps as modern_owner
import sound_trace_hooks
import prepare_flap_flip as flip_owner
import bk_pipeline_hooks
import bk_graph_hooks
import bk_shadow_attach_hooks
import guest_build_inputs
import prepare_codegen_fp as codegen_fp_owner
import prepare_bk_menu as menu_owner
import prepare_bk_graphics as graphics_owner
import prepare_overlay_callers as overlay_owner
import prepare_bk_model as model_owner
sha,win=accepted.sha,accepted.win
SOURCE='patches/camera'
OUTPUT='build/windows-dev/baseline/render-bridge-camera-candidate/composition-v2'
# Typed-import slot values, read from the render_bridge.ld ledger (guest_build_inputs.ledger_slots); never restated here.
SLOTS=guest_build_inputs.source_ledger_slots()


def codegen_fp_generator(root,codegen_fp):
    """The N64Recomp executable for both camera codegen calls (raw and image).

    The validated source-owned condition-bit tool selected once by prepare() through prepare_codegen_fp.build().
    A caller without that selection is refused; it is never given the original generator. P4c: the BK-off arm
    that returned the original pinned executable is retired with the non-BK camera composition."""
    assert codegen_fp is not None, 'BK camera codegen requires the source-owned corrected tool selected by prepare(); the original generator is no fallback'
    return codegen_fp_owner.validate_record(root,codegen_fp)


# CMake owns these test extractions, including legacy copies in the composition folder.
CMAKE_TEST_FIXTURES = frozenset({
    'candidate_draw_boundaries_fixture.inc',
    'dcf48_fixture.inc',
    'dd998_candidate_fixture.inc',
    'dd998_original_fixture.inc',
    'original_101808_fixture.inc',
    'original_de448_fixture.inc',
    'player_free_original_fixture.inc',
    'player_init_original_fixture.inc',
    'player_leaf_helpers_fixture.inc',
    'player_lifecycle_candidate_fixture.inc',
})
DEMO_HELPERS=['tooie_demo_begin','tooie_demo_record','tooie_demo_wait']
# O22: the two original replay owners are whole guest bodies in patches/demo_timing.c (.recomp_patch): the frame-end
# wait and the controller update that reads the recorded divisor. They call DEMO_HELPERS and the two typed first-sync
# entry/promotion imports; the camera raw omits both originals whenever demo is selected.
DEMO_BODIES=['func_800151BC','func_8001608C']
# History only: the four retired demo rows (original, before_vram, native thunk). No route installs them.
DEMO_RETIRED_HOOKS=(('func_8001608C',0x8001608C,'baseline_demo_begin'),('func_8001608C',0x800160F8,'baseline_demo_record'),
                    ('func_800151BC',0x8001520C,'baseline_demo_first'),('func_800151BC',0x8001524C,'baseline_demo_loop'))
# The three base-raw rows the parent raw carries on the original func_800151BC (before_vram, text; None is the entry
# row). Demo proves them exactly and removes them; only entry/promotion retain typed services in the whole body.
DEMO_INHERITED_SYNC_ROWS=((None,'baseline_first_sync_enter(rdram, ctx);'),
                          (0x800151E4,'baseline_first_sync_promotion(rdram, ctx);'),
                          (0x800153CC,'baseline_overlay_boundary_refusal(rdram, ctx, 0x800153CC);'))
DEMO_SYNC_IMPORTS=('tooie_first_sync_enter_recomp','tooie_first_sync_promotion_recomp')
# Each body's direct call targets: its A7 callees plus the helpers and typed imports it calls. A set; the generated call
# counts are measured from the object.
DEMO_BODY_CALLS={
    'func_800151BC':frozenset('''osSetThreadPri func_80013500 func_80013488 osRecvMesg func_80015184 osViBlack func_80014F38
        osViSwapBuffer osDpGetStatus osViGetCurrentFramebuffer osViGetNextFramebuffer func_800134C4 func_80013474 func_80081D28
        osYieldThread tooie_demo_wait tooie_first_sync_enter_recomp tooie_first_sync_promotion_recomp'''.split()),
    'func_8001608C':frozenset('''osGetThreadPri osSetThreadPri func_800A9CAC _glrecord_entrypoint_0 func_800A9CDC func_800D8FA0
        func_800DC0C0 func_80015D60 tooie_demo_begin tooie_demo_record'''.split()),
}
# The original core1 data words the two bodies read and write, each bound once to its absolute original address.
DEMO_BODY_DATA=frozenset('''D_80079010 D_80079030 D_80079138 D_80079704 D_80078F62 D_80078F60 D_80078F80 D_80079700 D_80078F64
    D_80079BA8 D_80079B40 D_80079B58 D_80079D6C D_800799C0 D_800799E0 D_80079AC0 D_80079AF8 D_80079D69'''.split())
# Historical provenance only (O22 staging, 2026-11-08): the frames the two whole bodies had then. The current demo_timing.o
# frames are measured (object_frame) and transported; the receipt object records frames_recorded, never a gate.
DEMO_BODY_FRAMES_RECORDED={'func_800151BC':40,'func_8001608C':64}
PRE_HELPERS=['tooie_pre_background_reset','tooie_pre_background_begin','tooie_pre_background_end']
# E/O21: the three original PRE functions are whole guest bodies in camera_pre_background_slots.c (.recomp_patch): the
# BFD6C background layer draw and the two gcsky DLL notifications. They call PRE_HELPERS directly where the retired
# raw hooks ran, and the camera raw omits their originals whenever PRE is selected.
PRE_BODIES=['func_800BFD6C','func_800BFF28','func_800BFF4C']
# History only: the four retired raw rows (original, before_vram, native thunk). No route installs them.
PRE_RETIRED_HOOKS=(('func_800BFD6C',0x800BFE6C,'baseline_pre_background_begin'),('func_800BFD6C',0x800BFE78,'baseline_pre_background_end'),
                   ('func_800BFF28',0x800BFF28,'baseline_pre_background_reset'),('func_800BFF4C',0x800BFF4C,'baseline_pre_background_reset'))
# Each body's direct call targets: its A7 callees plus the scope helpers and the stop. A set, so a compiler tail call
# or an unrolled copy of the two-slot loop keeps it; the generated call counts are measured from the object.
PRE_BODY_CALLS={
    'func_800BFD6C':frozenset('''func_800E3CB8 func_800E3C8C func_800E3980 func_800E44FC func_800BFD00 func_800DF738
        func_800DF7DC func_800DF818 func_800DF4B0 tooie_pre_background_begin func_800DE448 tooie_pre_background_end
        tooie_bridge_required_stop func_800EA340 _glid_entrypoint_6 _glid_entrypoint_5'''.split()),
    'func_800BFF28':frozenset(('tooie_pre_background_reset','_gcskyDll_entrypoint_0')),
    'func_800BFF4C':frozenset(('tooie_pre_background_reset','_gcskyDll_entrypoint_1')),
}
PRE_HELPER_IMPORTS=frozenset('tooie_camera_state tooie_pre_background D_80127658 D_80128780 D_8012D508'.split())
PRE_BODY_DATA=frozenset(('D_80128770',))
# Historical provenance only (2026-11-07): the three whole PRE bodies' frames then. CMake takes the current measured
# receipt frames for the PRE fixture; the receipt object records frames_recorded, never a gate.
PRE_BODY_FRAMES_RECORDED={'func_800BFD6C':104,'func_800BFF28':24,'func_800BFF4C':24}
SHADOW_HELPERS=['tooie_shadow_reset','tooie_shadow_source','tooie_shadow_prepare','tooie_shadow_de498','tooie_shadow_rectangle_args','tooie_shadow_mode_begin','tooie_shadow_mode_end','tooie_shadow_complete']
# The former BK-off TOOIE_SHADOW_COEFFICIENTS=1 silhouette MODELVIEW close (no BK image builds it).
SHADOW_MV_HELPER='tooie_shadow_mv_end'
# BK selection: the guest shadow_producer.c owners (nested in prepare_bk_model.py) replace the nine shadow originals and
# call the BK shadow scope and these camera helpers lexically (compositor full frame, texture-LUT mode scope, completion
# check); the model owner keeps the bit40 projection policy. These helpers remain.
SHADOW_BK_HELPERS=['tooie_shadow_reset','tooie_shadow_rectangle_args','tooie_shadow_mode_begin','tooie_shadow_mode_end','tooie_shadow_complete']
# L06b-1a: BK always selects the shadow owner, which owns DEFB0, so the DEFB0 ignore leaf is not built there.
BK_RETIRED_CAMERA_HELPERS={'tooie_camera_de498_ignore'}
# L08b: under BK the selected raw keeps the original Honey body, so this hook-contract provider is raw-only
# there: the image builds no replacement and registers no provider row for it.
BK_RAW_ONLY_PROVIDERS={'func_80800380_chhoneycarrier'}
# Shadow-fix hooks retired in the BK selection: the guest shadow_producer.c owners replace all nine shadow originals whole,
# so no shadow-fix transport row remains there (the former source/prepare/MODELVIEW-close seams, and the compositor full
# frame, completion and mode scope the owners now call lexically). The eight rows are history of the retired non-BK
# composition.
SHADOW_BK_RETIRED_HOOKS={'baseline_shadow_source_local','baseline_shadow_source_fallback','baseline_shadow_prepare','baseline_shadow_mv_end',
                         'baseline_shadow_fullframe','baseline_shadow_complete','baseline_shadow_mode_begin','baseline_shadow_mode_end'}
# The three optional internal observations of the replaced A6250/A6B24 frames, retired with no replacement observer
# (only the retired non-BK composition installed them); the A6DAC branch/end and the other optional observations
# are unchanged.
SHADOW_BK_RETIRED_OBSERVATIONS=(('func_800A6250',0x800A69D4,'baseline_shadow_rectangle'),
                                ('func_800A6B24',0x800A6CF0,'baseline_shadow_local'),
                                ('func_800A6B24',0x800A6D60,'baseline_shadow_fallback'))
SHADOW_BK_OBSERVATION_REASON='selected full provider replaces the original observation frame'
# Raw receipt keys of the shadow producer component.
SHADOW_RAW_RECEIPT_KEYS=('shadow_producer','shadow_producer_replacements','bk_shadow_attach_hook_pcs','bk_retired_shadow_hooks','shadow_original_raw','bk_retired_shadow_observations')
CPU_ROOT_HELPERS=['tooie_actor_cpu_root_begin','tooie_camera_cpu_root_begin']
FEATHER_LEAF_HELPER='tooie_actor_feather_leaf_id'
FEATHER_LEAF_PATCH='func_800DD024'
# L06c-3: the five shared output sections whose measured tuples the registry checks (ELF indices 1,2,3,4,8).
SHARED_ELF_SECTIONS=['.recomp_patch','.silo_helper','.player_helper','.tooie_camera_helpers','.actor_helper']
# Batch06 standalone-reference migration (reviewed option B): the current bridge-state ABI, and the facts of the
# retired layout-3 standalone image it migrated from (recorded in the receipt; no copy of that image is read).
BRIDGE_STATE_BYTES=23036
BRIDGE_LAYOUT=5
LEGACY_STANDALONE_IMAGE_SHA256='f4a5f108e0f342ed4512fab7e014d5f10b03ec1a2c26882eccc2c281b9c308ed'
LEGACY_STANDALONE_IMAGE_BYTES=54156
LEGACY_STANDALONE_STATE_BYTES=18844
LEGACY_STANDALONE_LAYOUT=3
# The Silo renderer data imports appended after the boot owner's constant data symbols, in this sorted order: the reviewed subset of
# prepare_silo_bridge.RENDER_DATA that the retired standalone image recorded. Each name is its own address.
SILO_DATA_SYMBOLS=('D_8007BCD0','D_8007BCD8','D_8007BCE8','D_8007BCF0','D_8007BEDA','D_80124740','D_8012C820',
                   'D_8012C838','D_8012C850','D_8012C948','D_8012C960','D_8012C968','D_8012CA11','D_8012CA18',
                   'D_8012CE58','D_8012CEC4','D_8012CF8C','D_80132ED0','D_80135450','D_80135490','D_801354B0',
                   'D_801354DC','D_80136E70','D_80136EE0')
# The fixture-extracted bodies whose translated stack frames this selected image's boot.c supplies to the Baseline.cmake
# bone/leaf/draw-boundary fixtures (the roster is these keys). The values are historical provenance only: the current
# frames are measured from boot.c in a supported form and transported (receipt frames_equal_recorded), never a gate.
SELECTED_TRANSLATED_FRAMES_RECORDED={'func_800DCF48':40,'func_800DD998':80,'func_80101808':64,'func_800DE448':72,
                            'tooie_player_begin':72,'tooie_player_bone_push':8,'tooie_player_bone_pop':8,
                            'tooie_player_leaf_begin':8,'tooie_player_leaf_end':8,'tooie_player_end':8}
# The two actor-palette helpers are measured, not bound: each translated frame must equal the frame measured from its
# actor.o (prepare_silo_bridge.compile_objects, the receipt's actor_frames that CMake gives the draw-boundaries
# fixture), so the fixture's stack guard describes the real body after a palette change.
def silo_data_symbols(heap_data):
    """The Silo data reference: the boot owner's constant data symbols with SILO_DATA_SYMBOLS appended to the first section."""
    assert list(SILO_DATA_SYMBOLS)==sorted(set(SILO_DATA_SYMBOLS)) and set(SILO_DATA_SYMBOLS)<=held.RENDER_DATA
    assert all(re.fullmatch('D_[0-9A-F]{8}',name) for name in SILO_DATA_SYMBOLS)
    existing=[s for sec in heap_data['section'] for s in sec.get('symbols',[])]
    for name in SILO_DATA_SYMBOLS:
        address=int(name[2:],16)
        assert not any(s['name']==name or s['vram']==address for s in existing), ('data owner collision',name)
        heap_data['section'][0]['symbols'].append(dict(name=name,vram=address))
    return heap_data
def translated_frames(extract,text,names):
    """Each named generated body's translated frame (its ctx->r29 decrement; 0 when none), as prepare_silo_bridge measures,
    in the supported form (the player/graph extractors' rule): every r29 write is either one 8-aligned decrement with only
    matching restores, or the canonical frame pointer (r30 captures r29 once; epilogues copy r30 back)."""
    write=re.compile(r'ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)')
    adjust=re.compile(r'(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$')
    capture=re.compile(r'(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$')
    restore=re.compile(r'(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$')
    frames={}
    for name in names:
        body=extract(text,name)
        adjusts=[(-1 if sign else 1)*int(digits,16) for sign,digits in adjust.findall(body)]
        restores=len(restore.findall(body));captures=len(capture.findall(body))
        assert len(write.findall(body))==len(adjusts)+restores, ('Unsupported translated r29 write form',name)
        assert adjusts or not (restores or captures), ('Frame pointer form without an r29 frame',name)
        assert captures<=1 and (captures or not restores), ('Unsupported frame pointer form',name)
        frame=-adjusts[0] if adjusts else 0
        assert not adjusts or (frame>0 and frame%8==0 and adjusts.count(-frame)==1 and frame in adjusts[1:]
                               and all(a in (-frame,frame) for a in adjusts)), ('Unsupported translated r29 frame form',name,adjusts)
        frames[name]=frame
    return frames
def object_frame(name,words):
    """One compiled o32 body's frame from its words: no sp adjustment (0), or exactly one 8-aligned addiu sp,sp,-N
    prologue with only matching addiu sp,sp,+N restores. Any other sp form is refused."""
    adjusts=[(w&0xffff)-0x10000 if w&0x8000 else w&0xffff for w in words if w>>16==0x27bd]
    captured=False
    for w in words:
        op=w>>26
        if w in (0x03A0F021,0x03A0F025):        # move s8, sp: the canonical frame-pointer capture
            captured=True;continue
        if w in (0x03C0E821,0x03C0E825):        # move sp, s8: its restore
            assert captured, ('Frame-pointer restore without capture',name);continue
        if w>>16==0x27bd:
            continue
        assert not ((op==0 and (w>>11)&31==29 and w&63 not in (8,9,24,25,26,27))
                    or (op in (8,9,10,11,12,13,14,15,32,33,34,35,36,37,38) and (w>>16)&31==29)), ('Unsupported compiled sp write',name,'%08X'%w)
    frame=-adjusts[0] if adjusts else 0
    assert not adjusts or (frame>0 and frame%8==0 and adjusts.count(-frame)==1 and frame in adjusts[1:]
                           and all(a in (-frame,frame) for a in adjusts)), ('Unsupported compiled sp frame form',name,adjusts)
    return frame
def whole_body_frame_join(root,out,objects):
    """The PRE/demo whole guest bodies' object frames must equal their strict translated frames in this image's boot.c
    (translated_frames counts every r29 assignment, so a write the object opcode filter does not list still refuses)."""
    measured={}
    for owner,bodies in (('camera_pre_background_slots',PRE_BODIES),('demo_timing',DEMO_BODIES)):
        if owner in objects:
            measured.update({name:objects[owner]['frames'][name] for name in bodies})
    if not measured:
        return {}
    spec=importlib.util.spec_from_file_location('extract_whole_body',root/'tests/extract_heap_realloc.py')
    extractor=importlib.util.module_from_spec(spec);spec.loader.exec_module(extractor)
    translated=translated_frames(lambda text,name:extractor.extract(text,name,allowed=tuple(measured)),
                                (out/'boot.c').read_text(),list(measured))
    assert translated==measured, ('Whole-body object frames differ from the same-run translated frames',measured,translated)
    return translated
def selected_frame_facts(root,out,actor_frames):
    """The receipt's fixture frame fields, measured from this image's boot.c: the bound table's bodies against the table,
    the two actor-palette helpers against actor_frames (their same-run actor.o frames)."""
    spec=importlib.util.spec_from_file_location('extract_frame_body',root/'tests/extract_heap_realloc.py')
    extractor=importlib.util.module_from_spec(spec);spec.loader.exec_module(extractor)
    frames=translated_frames(extractor.extract,(out/'boot.c').read_text(),list(SELECTED_TRANSLATED_FRAMES_RECORDED)+held.ACTOR_HELPERS)
    current={n:frames[n] for n in SELECTED_TRANSLATED_FRAMES_RECORDED}
    # The bone and leaf bodies keep a real frame (their fixtures guard a stack); the pair/player helpers may be frameless.
    assert frames['func_800DCF48']>0 and frames['func_800DD998']>0, ('Selected bone/leaf bodies need a translated frame',current)
    actor={n:frames[n] for n in held.ACTOR_HELPERS}
    assert actor=={n:actor_frames[n] for n in held.ACTOR_HELPERS} and all(v>0 and v%8==0 for v in actor.values()), (
        'Translated actor-palette frames are their actor.o frames',actor,actor_frames)
    return dict(bone_frame_bytes=frames['func_800DCF48'],leaf_frame_bytes=frames['func_800DD998'],
                pair_frames={n:frames[n] for n in held.PAIR},player_frames={n:frames[n] for n in held.PLAYER_HELPERS},
                actor_frames={n:frames[n] for n in held.ACTOR_HELPERS},
                frames_equal_recorded=current==SELECTED_TRANSLATED_FRAMES_RECORDED)
# Core2 originals that register_boot_patch restores when omitted; every current member is link-interposed.
CORE2_BRIDGE_RESTORED=['func_800EBED4','func_800DCF48','func_80101808','func_800DE448']
CORE2_TROT_RESTORED=['bs_setState','bainput_update','func_800F86D8']
# Native ROM-PIO provider (adapters.cpp rom_read_word; raw-condition ignored), restored at its selected.syms row.
ROM_PIO_PROVIDER='rom_read_word'
# Link-interposed originals (guest_build_inputs owns the declaration): kept in raw, never omitted, ignored or restored.
CONVERGED=guest_build_inputs.CONVERGED_ORIGINALS


def interposed_alias_rows(rows):
    """The camera alias family (camera_aliases) has no installer: every original it would name is link-interposed and
    keeps its raw row. A row for an original outside CONVERGED is refused with an explicit raise (python -O cannot disable
    it), never emitted, so the generated camera_aliases table is always empty."""
    restored=sorted({row['name'] for row in rows if row['name'] not in CONVERGED})
    if restored:
        raise ValueError(('retired camera alias family has a restored original',restored))
    return []
# Transition C (BK only): the final reviewed pilot sources installed at root/patches. The four replacements live in
# .recomp_force_patch and keep their ordinary original raw rows: never omitted, ignored, aliased or restored.
# The BootPatch archive interposes them by name (B1). Private statics stay STB_LOCAL. Codegen names each one
# name + '_' + uppercase 8-hex ROM address, where ROM = linked address - 0x80801000 in this image.
# B2 first cut: guest_build_inputs owns the three maintained C units (camera_state, transition_patches,
# transition_state): source, object, unit flags, declared inputs and public-definition membership. The names
# below are derived views of that owner for the validators in this module, not a second list.
# B2 second cut: it also owns the camera image/carrier flags and the camera-loop, Silo/BK, minimum-host, gameplay-leaf,
# companion and Honey compile roles (guest_build_inputs.CAMERA_ROLES); this module selects and validates them.
CAMERA_STATE_UNIT=guest_build_inputs.CAMERA_STATE_UNIT
TRANSITION_OBJECTS=guest_build_inputs.TRANSITION_UNITS
TRANSITION_REPLACEMENTS=list(guest_build_inputs.UNITS[guest_build_inputs.TRANSITION_PATCHES_UNIT].force_definitions)
(TRANSITION_SUBMIT,)=[n for n in guest_build_inputs.UNITS[guest_build_inputs.TRANSITION_PATCHES_UNIT].public_definitions if n not in TRANSITION_REPLACEMENTS]
TRANSITION_STATE_FUNCTIONS=list(guest_build_inputs.UNITS[guest_build_inputs.TRANSITION_STATE_UNIT].public_definitions)
(CAMERA_ELIGIBILITY,)=guest_build_inputs.UNITS[CAMERA_STATE_UNIT].public_definitions
TRANSITION_DATA={'D_808010CC_gctransitionDll':0x808010CC,'D_808010D8_gctransitionDll':0x808010D8,'D_808010E4_gctransitionDll':0x808010E4,'D_808010E8_gctransitionDll':0x808010E8}
# Original selected reference section 666. The four data names inherit its ROM qualification (HI16/LO16 offsets).
TRANSITION_DATA_SECTION=dict(name='.gctransitionDll',index=666,rom=0x02111830,vram=0x80800000,size=0x10F0)
# The compile04 actual draw undefined-function closure, plus original/BK data and same-image guest calls.
# tooie_transition_* state calls are checked separately against TRANSITION_STATE_FUNCTIONS.
TRANSITION_PATCH_IMPORTS=frozenset('''_gcaudiolist_entrypoint_0 aligned4_memcpy heap_free osViBlack
anctrl_reset anctrl_setDuration anctrl_setIndex anctrl_setPlaybackType anctrl_start
func_8008AD80 func_8008ADBC func_8008B10C func_8008B188 func_8008B304 func_8008B4D4
func_80090684 func_800B99CC func_800D674C func_800DE318 func_800DE448 func_800DF41C func_800DF830
func_800E3BAC func_800E3C30 func_800E3C8C func_800E3CE8 func_800E41CC func_800E4208 func_800E44FC
func_800EA334 func_800EFA4C func_800EFD24 func_800F1480
func_800FC6B0 func_800FC8EC func_800FCA90 func_800FCB54 func_80800098_gctransitionDll
D_8012AB40 tooie_bk_state tooie_bk_menu_model_begin tooie_bk_menu_model_end
tooie_bk_transition_role_begin tooie_bk_transition_role_end'''.split()+[CAMERA_ELIGIBILITY]+list(TRANSITION_DATA))
# Transition text: the helpers are symbols in the shared ordinary .text output (transition_linked derives them by owner
# filter); only the force replacements and the camera eligibility predicate stay appended sections.
TRANSITION_SECTIONS=(('force','.recomp_force_patch'),('eligibility','.tooie_camera_eligibility'))
# Ordinary .text/.data members are attributed by their selected object contribution in the same-link map (text_linked,
# selected_state_tail), never by a local name alone: two owners may each define a static of one name. A duplicate global in
# the one link stays an error (ld.lld refuses it; image_symbols refuses a duplicate global row).
# The transition state's layout and initial values belong to patches/transition_state.c; baseline_transition_operation
# checks the linked initializer it consumes. The producer measures the state's extent from the linked ELF.
TRANSITION_STATE_SYMBOL='tooie_transition_state'
def transition_state_symbol(elf,contributions):
    """The linked transition C state: the one STB_LOCAL object of that name inside transition_state's named
    .tooie_transition_state contribution to the shared .data output (object + input section, not name alone)."""
    rows=[row for row in contributions if row['output']=='.data' and row['input']=='.tooie_transition_state']
    assert len(rows)==1 and rows[0]['label']==guest_build_inputs.TRANSITION_STATE_UNIT, ('Transition C state contribution',rows)
    row=rows[0];index=elf.get_section_index('.data')
    owners=[s for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name==TRANSITION_STATE_SYMBOL and s['st_shndx']==index
            and s['st_info']['type']=='STT_OBJECT' and s['st_info']['bind']=='STB_LOCAL'
            and row['address']<=s['st_value'] and s['st_value']+s['st_size']<=row['address']+row['size']]
    assert len(owners)==1 and owners[0]['st_size']>0 and owners[0]['st_value']%4==0, ('Transition C state symbol in its contribution',[s.name for s in owners])
    assert elf.get_section_by_name('.tooie_transition_state') is None, 'Transition C state has no output section of its own'
    return owners[0]
# The last C-only BK image pin, before D. Historical identity only: D reflows the linked image, so no prefix relation
# to it is claimed. The selected BK image is gated by prepare_bk_menu.IMAGE_SHA256 (MENU_UNQUALIFIED).
TRANSITION_IMAGE_SHA256='01f1a6e1d0d2cdaf860f966966776a1271aba2ff73ba48c9aa0c11dbde2af127'

def compile_transition(root,out,run,flags):
    """Transition C (BK only): compile and close the two explicit owner objects.

    Uses the image's selected MIPS o32 compiler flags. guest_build_inputs owns each unit's source, object,
    transition-specific GBI, jump-table and FP-contraction flags, its authored patches/silo and declared A7 src
    include roots and its declared inputs; each unit is compiled once from that row. This function keeps the
    object validation and records definitions, private helpers, imports, placement, allocated sections, frames
    and the owner's declared source/header hashes."""
    from elftools.elf.elffile import ELFFile
    records={}
    # B2: one producer call for both owner units in their existing order. Every validator below runs on each aligned
    # result, hit or miss. On a failed group a later compiler object may exist before an earlier validator rejects.
    rows=[(name,guest_build_inputs.compile_row(root,out,name,flags,win)) for name in TRANSITION_OBJECTS]
    results=guest_build_inputs.produce_compiles(root,[unit_row for _,unit_row in rows],run)
    assert len(results)==len(rows), ('Transition C producer results',len(rows),len(results))
    for (name,unit_row),result in zip(rows,results):
        target,command=unit_row.object,list(unit_row.argv)
        with target.open('rb') as stream:
            elf=ELFFile(stream);syms=list(elf.get_section_by_name('.symtab').iter_symbols())
            functions=[s for s in syms if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
            binding={s.name:s['st_info']['bind'] for s in functions}
            assert len(binding)==len(functions) and set(binding.values())<={'STB_GLOBAL','STB_LOCAL'}, ('Transition C function binding',name,binding)
            definitions=[s.name for s in functions if binding[s.name]=='STB_GLOBAL']
            private=[s.name for s in functions if binding[s.name]=='STB_LOCAL']
            imports={s.name for s in syms if s.name and s['st_shndx']=='SHN_UNDEF'}
            placed={s.name:elf.get_section(s['st_shndx']).name for s in functions}
            sections={s.name:{'type':s['sh_type'],'bytes':s['sh_size'],'alignment':s['sh_addralign']} for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
            literal={n for n in sections if n.startswith('.rodata')}
            if name=='transition_patches':
                assert sorted(definitions)==sorted(TRANSITION_REPLACEMENTS+[TRANSITION_SUBMIT]), definitions
                assert all(placed[n]==('.recomp_force_patch' if n in TRANSITION_REPLACEMENTS else '.text') for n in placed), placed
                assert imports-set(TRANSITION_STATE_FUNCTIONS)==TRANSITION_PATCH_IMPORTS, sorted((imports-set(TRANSITION_STATE_FUNCTIONS))^TRANSITION_PATCH_IMPORTS)
                assert {'.recomp_force_patch','.text'}<=set(sections)<={'.recomp_force_patch','.text','.data','.reginfo','.MIPS.abiflags'}|literal, sections
            else:
                assert sorted(definitions)==sorted(TRANSITION_STATE_FUNCTIONS), definitions
                assert all(section=='.text' for section in placed.values()), placed
                assert not imports, ('Transition C state owner imports nothing',sorted(imports))
                assert {'.text','.tooie_transition_state'}<=set(sections)<={'.text','.tooie_transition_state','.data','.reginfo','.MIPS.abiflags'}|literal, sections
                state=elf.get_section_by_name('.tooie_transition_state')
                assert state['sh_type']=='SHT_PROGBITS' and state['sh_flags']&7==3 and state['sh_size']>0 and state['sh_addralign']<=4, 'Transition C initialized (PROGBITS, writable) state'
            frames={}
            for symbol in functions:
                assert symbol['st_size']>0 and symbol['st_size']%4==0, symbol.name
                code=elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value']+symbol['st_size']]
                words=[int.from_bytes(code[i:i+4],'big') for i in range(0,len(code),4)]
                assert not any(w>>26==0 and w&63==9 for w in words), ('Transition C adds no indirect JALR',symbol.name)
                assert not any(w>>26==0 and w&63==8 and (w>>21&31)!=31 for w in words), ('Transition C has no jump table (only jr $ra)',symbol.name)
                assert not any((w>>26 in [15,32,33,35,36,37,40,41,43]) and ((w>>16&31)==28 if w>>26==15 else (w>>21&31)==28) for w in words), ('Transition C GP dependency',symbol.name)
                frames[symbol.name]=max((0x10000-(w&0xffff) for w in words if w>>16==0x27bd and w&0x8000),default=0)
        records[name]=dict(sha256=sha(target),definitions=definitions,private=private,imports=sorted(imports),placement=placed,allocated_sections=sections,compile_argv=[str(x) for x in command],frames=frames,inputs=unit_row.input_hashes(),compiled=result['compiled'],dependencies=[str(path) for path in result['dependencies']])
    return records

def compile_generic_units(root,out,run,flags,selection):
    """New-owner path (PLAN 5.3): compile and check every selected generic catalogue unit (guest_build_inputs.GENERIC_UNITS,
    a UNITS row with no owner module) from its own row, in catalogue order, with one producer call. selection is the
    image's boolean for each selection define the image owns; a unit may declare only those, and a unit whose
    definitions_selected_by define is 0 in this image is not selected. Each object defines exactly its declared public
    functions as globals: its declared force_definitions in .recomp_force_patch (existing originals; strict patch mode
    proves each original identity) and every other one in ordinary .text. It may keep measured source statics in .text
    and ordinary initialized .data, and holds nothing else: no .recomp_patch body, literal pool, BSS/COMMON/TLS,
    undeclared global data or other section, no jump table or GP-relative access, only J26/HI16/LO16 code and absolute
    data relocations. Its imports are recorded, not listed: the link refuses a second provider of a global and strict
    codegen an unknown callee or an unmarked original. Link input, .text/.data/.recomp_force_patch selectors, same-link
    attribution (the force owner partition included) and registry rows follow from objects alone. Returns
    ({unit: record}, [compile rows])."""
    from elftools.elf.elffile import ELFFile
    from elftools.elf.relocation import RelocationSection
    chosen=[]
    for unit_id in guest_build_inputs.GENERIC_UNITS:
        unit=guest_build_inputs.UNITS[unit_id]
        unsupported=[name for name in unit.selection_defines if name not in selection]
        assert not unsupported, ('Generic owner selection define is not an image selection',unit_id,unsupported)
        values={name:selection[name] for name in unit.selection_defines}
        if guest_build_inputs.definitions(unit_id,values):
            chosen.append((values,guest_build_inputs.compile_row(root,out,unit_id,flags,win,selection=values)))
    rows=[row for _,row in chosen]
    results=guest_build_inputs.produce_compiles(root,rows,run) if rows else []
    assert len(results)==len(rows), ('Generic owner producer results',len(rows),len(results))
    records={}
    for (values,row),result in zip(chosen,results):
        unit_id=row.unit.id
        force=set(row.unit.force_definitions)
        declared=sorted(guest_build_inputs.definitions(unit_id,values))
        with row.object.open('rb') as stream:
            elf=ELFFile(stream);table=list(elf.get_section_by_name('.symtab').iter_symbols())
            sections={s.name:{'type':s['sh_type'],'flags':s['sh_flags'],'bytes':s['sh_size'],'alignment':s['sh_addralign']} for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
            functions=[s for s in table if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
            definitions=sorted(s.name for s in functions if s['st_info']['bind']!='STB_LOCAL')
            private=sorted(s.name for s in functions if s['st_info']['bind']=='STB_LOCAL')
            placed={s.name:elf.get_section(s['st_shndx']).name for s in functions}
            other_globals=sorted(s.name for s in table if s.name and s['st_info']['bind']!='STB_LOCAL' and s['st_shndx']!='SHN_UNDEF' and s['st_info']['type']!='STT_FUNC')
            imports=sorted({s.name for s in table if s.name and s['st_shndx']=='SHN_UNDEF'})
            relocations=sorted({(elf.get_section(rel['sh_info']).name,item['r_info_type']) for rel in elf.iter_sections()
                                if isinstance(rel,RelocationSection) and elf.get_section(rel['sh_info'])['sh_flags']&2 for item in rel.iter_relocations()})
            words={}
            for symbol in functions:
                code=elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value']+symbol['st_size']]
                words[symbol.name]=[int.from_bytes(code[i:i+4],'big') for i in range(0,len(code),4)]
        assert definitions==declared, ('Generic owner: its globals are exactly its declared public definitions',unit_id,sorted(set(definitions)^set(declared)))
        assert not other_globals, ('Generic owner: a global data or other provider its row does not declare',unit_id,other_globals)
        executable={'.text','.recomp_force_patch'} if force else {'.text'}
        assert all(section==('.recomp_force_patch' if name in force else '.text') for name,section in placed.items()), ('Generic owner: its declared force replacements exactly in .recomp_force_patch, every other function in ordinary .text (no .recomp_patch body)',unit_id,placed)
        assert set(sections)&executable and set(sections)<=executable|{'.data','.reginfo','.MIPS.abiflags'}, ('Generic owner: unsupported allocated section kind',unit_id,sorted(sections))
        assert all(sections[name]['flags']&6==6 for name in executable if name in sections) and ('.data' not in sections or (sections['.data']['type']=='SHT_PROGBITS' and sections['.data']['flags']&7==3)), ('Generic owner: executable code sections, loaded writable .data',unit_id,sections)
        assert all(kind in ((4,5,6) if section in executable else (2,)) for section,kind in relocations), ('Generic owner: relocation kinds (code J26/HI16/LO16, data absolute)',unit_id,relocations)
        for name,code in words.items():
            assert code and not any(w>>26==0 and w&63==8 and (w>>21&31)!=31 for w in code), ('Generic owner: no jump table (only jr $ra)',unit_id,name)
            assert not any((w>>26 in [15,32,33,35,36,37,40,41,43]) and ((w>>16&31)==28 if w>>26==15 else (w>>21&31)==28) for w in code), ('Generic owner GP dependency',unit_id,name)
        records[unit_id]=dict(sha256=sha(row.object),definitions=definitions,private=private,imports=imports,placement=placed,
                              allocated_sections=sections,relocation_kinds=[list(item) for item in relocations],
                              force_order=[s.name for s in sorted((s for s in functions if s.name in force),key=lambda s:s['st_value'])],
                              profile={name:int(value) for name,value in values.items()},compile_argv=[str(x) for x in row.argv],
                              inputs=row.input_hashes(),compiled=result['compiled'],dependencies=[str(path) for path in result['dependencies']])
    return records,rows

# Output kinds whose inputs are the selected link inputs' own sections, in link order (accepted source inventory: .text,
# .data, and the shared .recomp_force_patch replacement output, whose contributors are every selected input; same-link
# attribution then partitions it by catalogue owner). Every other allocatable kind keeps its explicit template row or
# falls into .forbidden. An owner's declared helper input section (prepare_bk_menu.HELPER_SECTION) joins that object's
# .text selector in its own section order.
SELECTED_INPUT_MARKERS=(('.text','/*@TOOIE_SELECTED_INPUTS .text@*/'),('.data','/*@TOOIE_SELECTED_INPUTS .data@*/'),
                        ('.recomp_force_patch','/*@TOOIE_SELECTED_INPUTS .recomp_force_patch@*/'))
SELECTED_SCRIPT='render_bridge.selected.ld'
LINK_MAP='boot.map'
def linker_path(path):
    """The one external spelling of a link path: the existing Windows conversion with forward slashes, used identically for
    the ld.lld.exe argument and its quoted script selector (LLD matches a double-quoted file name exactly)."""
    value=str(win(Path(path).resolve())).replace('\\','/')
    if any(character in value for character in ('"','\n','\r')):
        raise ValueError(f'Unsupported linker path: {value}')
    return value
def selected_linker_script(template,spelled):
    """The effective link script: the maintained template with each ordinary marker replaced by one quoted full-object-path
    selector per selected link input, in link order. spelled is [(link label, linker_path)] of exactly the link inputs."""
    assert len({label for label,_ in spelled})==len(spelled) and len({path for _,path in spelled})==len(spelled), 'Each selected link input is linked once'
    for output_name,marker in SELECTED_INPUT_MARKERS:
        assert template.count(marker)==1, ('Selected linker marker',output_name)
        rows=[]
        for label,path in spelled:
            names=([menu_owner.HELPER_SECTION[label]] if output_name=='.text' and label in menu_owner.HELPER_SECTION else [])+[output_name]
            assert all(re.fullmatch(r'\.[A-Za-z0-9_]+',name) for name in names), ('Supported input section name',label,names)
            rows.append('"%s"(%s)'%(path,' '.join(names)))
        template=template.replace(marker,' '.join(rows))
    return template
def link_contributions(path,spelled):
    """The same-link LLD map's input-section rows: link label (None for any object that is not a selected input: an extra
    object, an archive member or a linker-internal merge), object spelling, input section, output section, linked address,
    size and alignment."""
    labels={spelling:label for label,spelling in spelled}
    rows=[];output_name=None
    for line in Path(path).read_text().splitlines()[1:]:
        if not line.strip():
            continue
        match=re.fullmatch(r'\s*([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+(\d+) ( *)(.*)',line)
        assert match, ('Unparsed same-link map row',line)
        depth,text=len(match[4]),match[5]
        if not text.strip():
            # LLD prints a top-level script command without a name (each ASSERT) as an empty depth-0 row (O1).
            assert depth==0, ('Same-link map row without text inside an output',line)
            continue
        if depth==0:
            output_name=text
        elif depth==8 and text.endswith(')') and ':(' in text:
            spelling,section=text[:-1].rsplit(':(',1)
            rows.append(dict(label=labels.get(spelling),object=spelling,input=section,output=output_name,
                             address=int(match[1],16),size=int(match[2],16),align=max(1,int(match[3]))))
    return rows
def attribute(symbols,rows,section,label):
    """Each sized symbol inside exactly one sized same-link contribution (object + input section + linked extent) of
    section's output. rows are EVERY contribution row of that output in map (placement) order, zero-size rows included:
    the linker aligns its location counter for those too (O1), so each row must start at the location counter aligned to
    its own alignment, the first at the output start and the last ending at the output end; every row comes from a
    selected input. Returns {link label: [symbols]}."""
    low,high=section['sh_addr'],section['sh_addr']+section['sh_size']
    ordered=list(rows)
    assert ordered, (label,'contributions')
    assert all(row['label'] is not None for row in ordered), (label,'contribution from an unselected object',[row['object'] for row in ordered if row['label'] is None])
    location=low
    for row in ordered:
        location=-(-location//row['align'])*row['align']
        assert row['address']==location, (label,'contribution at the aligned location counter',row['label'],row['input'])
        location+=row['size']
    assert location==high, (label,'contributions span the output')
    result={}
    for symbol in symbols:
        if not symbol['st_size']:
            continue
        homes=[row for row in ordered if row['size'] and row['address']<=symbol['st_value'] and symbol['st_value']+symbol['st_size']<=row['address']+row['size']]
        assert len(homes)==1, (label,'symbol inside one selected contribution',symbol.name,hex(symbol['st_value']))
        result.setdefault(homes[0]['label'],[]).append(symbol)
    return result
def camera_state_contract(root):
    """The camera state's shared typed contract from patches/camera/camera_identity.h (the header the guest owner and native
    readers compile): extent, protocol magic/layout, id space and the control block's ABI offset. Values only; the
    initializer itself is the linked C object's (camera_state.c), never rebuilt here."""
    text=(root/'patches/camera/camera_identity.h').read_text()
    names=('TOOIE_CAMERA_MAGIC','TOOIE_CAMERA_LAYOUT','TOOIE_CAMERA_STATE_BYTES','TOOIE_CAMERA_ID_FIRST','TOOIE_CAMERA_ID_END')
    contract={}
    for name in names:
        (value,)=re.findall(r'^[ \t]*#[ \t]*define[ \t]+%s[ \t]+\(?(0[xX][0-9A-Fa-f]+|[0-9]+)[uU]?\)?[ \t]*(?:/[*/].*)?$'%name,text,re.M)
        contract[name]=int(value,0)
    (control,)=re.findall(r'offsetof\s*\(\s*TooieCameraState\s*,\s*control\s*\)\s*==\s*([0-9]+)',text)
    contract['control_offset']=int(control)
    # The control block's word fields, in declaration order, from the header's struct TooieCameraControl.
    (body,)=re.findall(r'struct\s+TooieCameraControl\s*\{(.*?)\};',text,re.S)
    body=re.sub(r'/\*.*?\*/|//[^\n]*','',body,flags=re.S)
    fields=[name.strip() for decl in body.split(';') if decl.strip()
            for name in re.sub(r'^\s*TooieCameraWord\s+','',decl).split(',')]
    assert all(re.fullmatch(r'[a-z_][a-z0-9_]*',name) for name in fields), ('control block is plain TooieCameraWord fields',fields)
    contract['control_fields']={name:index for index,name in enumerate(fields)}
    assert contract['control_offset']%4==0 and contract['control_offset']+4*len(fields)<=contract['TOOIE_CAMERA_STATE_BYTES']
    return contract
def image_symbols(elf):
    """Name lookup for the linked image: every global (a duplicate global row refuses: one provider per name in a link) and
    each local whose name is unique in the image. A local name defined by two owners is absent, so a name lookup of it fails
    explicitly instead of silently choosing one owner; ordinary members are attributed by contribution instead."""
    table=[s for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name]
    seen=set();duplicate=set();locals_={}
    for s in table:
        if s['st_info']['bind']=='STB_LOCAL':
            locals_.setdefault(s.name,[]).append(s)
        else:
            (duplicate if s.name in seen else seen).add(s.name)
    assert not duplicate, ('One provider per global name in the selected link',sorted(duplicate))
    result={s.name:s for s in table if s['st_info']['bind']!='STB_LOCAL'}
    result.update({name:rows[0] for name,rows in locals_.items() if len(rows)==1 and name not in result})
    return result

def selected_state_tail(elf,contributions,host,trot,modern_fps):
    """A6-L1: the one shared .data output holds exactly the selected inputs' ordinary .data contributions and transition's
    named .tooie_transition_state input, in link order (same-link map), each object inside one contribution, separated
    only by zero alignment padding, loaded, writable and inside the reserved range. The CURRENT LINKED ELF bytes are the
    initialization authority: (start, end, bytes) return to the plain boot.bin slice comparison, whose whole image is the
    PE embedded-payload gate's payload. The .rel.data sites return only to diagnose a mismatch; no word is masked. Also
    returns the highest measured extent of these owners and HOST: the tail transition C follows."""
    data=elf.get_section_by_name('.data')
    rows=[row for row in contributions if row['output']=='.data' and row['size']]
    if not rows:
        assert not data or not data['sh_size'], 'A6-L1 .data holds only selected input contributions'
        return None,None
    assert data and data['sh_type']=='SHT_PROGBITS' and data['sh_flags']&7==3, 'A6-L1 .data loaded, writable, not executable'
    assert all(row['input']=='.data' or (row['input']=='.tooie_transition_state' and row['label']==guest_build_inputs.TRANSITION_STATE_UNIT) for row in rows), ('A6-L1 .data input kinds',rows)
    index=elf.get_section_index('.data');low,high=data['sh_addr'],data['sh_addr']+data['sh_size']
    objects=[s for s in elf.get_section_by_name('.symtab').iter_symbols() if s['st_shndx']==index and s['st_info']['type']=='STT_OBJECT']
    attribute(objects,[row for row in contributions if row['output']=='.data'],data,'A6-L1 .data')
    content=data.data();ordered=sorted(rows,key=lambda row:row['address'])
    assert not any(any(content[a['address']+a['size']-low:b['address']-low]) for a,b in zip(ordered,ordered[1:])), 'A6-L1 alignment padding is zero'
    assert high<=0x81000000, 'A6-L1 .data inside the reserved range'
    rel=elf.get_section_by_name('.rel.data')
    sites=sorted(item['r_offset'] for item in rel.iter_relocations()) if rel else []
    assert all(low<=site and site+4<=high for site in sites), 'A6-L1 relocation site inside .data'
    ends=[high]+([host['image_end']] if host else [])+([trot['helpers_end']] if trot else [])
    ends+=[modern_fps['helpers_end'],modern_fps['literals_end']] if modern_fps else []
    return (low,high,content,sites),max(ends)

def text_linked(elf,contributions,owners):
    """L1-CODE: the one ordinary .text output holds exactly the selected inputs' .text contributions (with an owner's
    declared helper input section), in link order. Every function is attributed to the one contribution containing it;
    each contributing owner's globals equal its declared globals and its locals equal its object's measured statics, so
    two owners may each define a static of one name. owners maps link label -> dict(globals=..., locals=...). Returns the
    measured (rom, ram, size, index) that the registry's generic manifest loop proves, the output's codegen names in
    address order (statics ROM-suffixed) with their local_names, and per owner its contribution ranges and attributed
    members [name, address, local, size] (JSON-safe: the receipt records it); None when no selected input contributes."""
    rows=[row for row in contributions if row['output']=='.text' and row['size']]
    code=elf.get_section_by_name('.text')
    if not rows:
        assert not code or not code['sh_size'], 'L1-CODE .text holds only selected input contributions'
        return None
    index=elf.get_section_index('.text')
    assert code and code['sh_flags']&6==6 and code['sh_addr']%4==0, 'L1-CODE .text is executable and word aligned'
    unowned=sorted({str(row['label']) for row in rows if row['label'] not in owners})
    assert not unowned, ('L1-CODE: a .text contribution from an owner with no declared/measured membership',unowned)
    functions=sorted((s for s in elf.get_section_by_name('.symtab').iter_symbols() if s['st_shndx']==index and s['st_info']['type']=='STT_FUNC'),key=lambda s:s['st_value'])
    assert all(s['st_size']>0 for s in functions), 'L1-CODE functions are sized'
    attributed=attribute(functions,[row for row in contributions if row['output']=='.text'],code,'L1-CODE .text')
    result=dict(rom=code['sh_addr']-0x80801000,ram=code['sh_addr'],size=code['sh_size'],index=index,owners={},names=[],local_names={})
    for label,expected in owners.items():
        held=sorted(attributed.get(label,[]),key=lambda s:s['st_value'])
        found={(s.name,s['st_info']['bind']=='STB_LOCAL') for s in held}
        want={(n,False) for n in expected['globals']}|{(n,True) for n in expected['locals']}
        assert len(found)==len(held) and found==want, ('L1-CODE owner .text membership',label,sorted(found^want))
        result['owners'][label]=dict(ranges=[[row['address'],row['address']+row['size']] for row in rows if row['label']==label],
                                     members=[[s.name,s['st_value'],s['st_info']['bind']=='STB_LOCAL',s['st_size']] for s in held])
    for s in functions:
        generated=s.name
        if s['st_info']['bind']=='STB_LOCAL':
            # Codegen names a local function name + '_' + uppercase 8-hex ROM (linked address - origin).
            generated='%s_%08X'%(s.name,s['st_value']-0x80801000);result['local_names'][generated]=s.name
        assert generated not in result['names'], generated
        result['names'].append(generated)
    return result

def owned_functions(elf,text_layout):
    """Per link label, the attributed .text symbols and contribution ranges (text_linked owners) that the owner preparers'
    linked() filters consume; derived from the same-link attribution, never serialized."""
    if not text_layout:
        return {}
    table={(s.name,s['st_value']):s for s in elf.get_section_by_name('.symtab').iter_symbols()
           if s['st_info']['type']=='STT_FUNC' and s['st_shndx']==text_layout['index']}
    return {label:dict(functions=[table[(name,address)] for name,address,_,_ in part['members']],
                       ranges=[tuple(extent) for extent in part['ranges']]) for label,part in text_layout['owners'].items()}

def transition_linked(elf,prior_end,records,shared_force,owned,contributions):
    """Transition C appended layout after the selected tail, in this order: its executable sections, then the bounded
    literals. The initialized state is a symbol in the shared .data output. The one exact .recomp_force_patch output
    section holds every selected input's force contribution in link order; shared_force is its same-link attribution
    (prepare_image: names in address order, each catalogue owner's measured members and span), so C's four are its own
    attributed members wherever the link places them. D's, E's and G's sections follow the C literals
    (prepare_bk_menu.linked, prepare_bk_graphics.linked, prepare_overlay_callers.linked).
    Addresses are measured from this link, never carried over."""
    table=list(elf.get_section_by_name('.symtab').iter_symbols())
    linked={s.name:s for s in table if s.name and s['st_info']['bind']!='STB_LOCAL'}
    result={};cursor=prior_end
    for key,section_name in TRANSITION_SECTIONS:
        index=elf.get_section_index(section_name);section=elf.get_section(index)
        assert section['sh_type']=='SHT_PROGBITS' and section['sh_flags']&6==6 and section['sh_size']>0, section_name
        assert section['sh_addr']%4==0 and cursor<=section['sh_addr']<cursor+8, ('Transition C appended order',section_name)
        names=[];local={}
        for symbol in sorted((s for s in table if s['st_info']['type']=='STT_FUNC' and s['st_shndx']==index),key=lambda s:s['st_value']):
            generated=symbol.name
            if symbol['st_info']['bind']=='STB_LOCAL':
                generated='%s_%08X'%(symbol.name,symbol['st_value']-0x80801000);local[generated]=symbol.name
            assert symbol['st_size']>0 and generated not in names, generated
            names.append(generated)
        result[key]=dict(rom=section['sh_addr']-0x80801000,ram=section['sh_addr'],size=section['sh_size'],index=index,names=names,local_names=local)
        cursor=section['sh_addr']+section['sh_size']
    patches,state=records['transition_patches'],records['transition_state']
    # Transition text: the helpers are the shared .text output's members attributed (same-link map, text_linked) to the two
    # transition objects' contributions: not an appended section and not a position in .text. No address is derived from a
    # neighbour, and another owner's static of the same name is never a member.
    text_index=elf.get_section_index('.text')
    assert text_index is not None, 'Transition helpers need the shared .text output'
    code=elf.get_section(text_index)
    assert code['sh_type']=='SHT_PROGBITS' and code['sh_flags']&6==6, 'Transition helpers are in the executable .text output'
    members=sorted((s for unit in TRANSITION_OBJECTS for s in owned[unit]['functions']),key=lambda s:s['st_value'])
    assert members, 'Transition helpers are attributed .text members'
    names=[];local={};addresses={}
    for symbol in members:
        assert (symbol['st_size']>0 and symbol['st_value']%4==0 and code['sh_addr']<=symbol['st_value']
                and symbol['st_value']+symbol['st_size']<=code['sh_addr']+code['sh_size']), ('Transition helper inside .text',symbol.name)
        generated=symbol.name
        if symbol['st_info']['bind']=='STB_LOCAL':
            # Codegen names a local function name + '_' + uppercase 8-hex ROM (linked address - origin).
            generated='%s_%08X'%(symbol.name,symbol['st_value']-0x80801000);local[generated]=symbol.name
        assert generated not in names, generated
        names.append(generated);addresses[generated]=symbol['st_value']
    assert all(a['st_value']+a['st_size']<=b['st_value'] for a,b in zip(members,members[1:])), 'Transition helpers pairwise disjoint'
    result['helpers']=dict(names=names,local_names=local,addresses=addresses,text_index=text_index,
                           start=members[0]['st_value'],end=members[-1]['st_value']+members[-1]['st_size'],
                           ranges=[extent for unit in TRANSITION_OBJECTS for extent in owned[unit]['ranges']])
    helpers=result['helpers']
    # Strict codegen classification compares the whole section name, so every force owner shares this one output section.
    # Its names are the same-link attribution's (no local: codegen names = names); C's four are its own attributed
    # members (force_groups proved them equal to its catalogue declaration), at whatever position the link gives them.
    force=result['force']['names']
    assert (not result['force']['local_names'] and force==list(shared_force['names'])
            and sorted(shared_force['members'].get(guest_build_inputs.TRANSITION_PATCHES_UNIT,()))==sorted(TRANSITION_REPLACEMENTS)), ('Transition C force membership in the attributed shared section',result['force'])
    assert sorted(set(helpers['names'])-set(helpers['local_names']))==sorted([TRANSITION_SUBMIT]+TRANSITION_STATE_FUNCTIONS), helpers['names']
    assert sorted(helpers['local_names'].values())==sorted(patches['private']+state['private']), helpers['local_names']
    assert result['eligibility']['names']==[CAMERA_ELIGIBILITY], result['eligibility']
    literals=elf.get_section_by_name('.tooie_transition_literals')
    result['literals']=None
    if literals and literals['sh_size']:
        # Measured owned data: read-only and no larger than the two objects' own .rodata inputs (equal constants may
        # merge); no historical byte cap. The image ceiling below bounds its end.
        literal_inputs=sum(row['bytes'] for unit in TRANSITION_OBJECTS for section_name,row in records[unit]['allocated_sections'].items() if section_name.startswith('.rodata'))
        assert literals['sh_type']=='SHT_PROGBITS' and not (literals['sh_flags']&4) and literals['sh_size']<=literal_inputs and cursor<=literals['sh_addr']<cursor+8, 'Transition C literals hold only the objects\' own pools'
        result['literals']=dict(ram=literals['sh_addr'],size=literals['sh_size'])
        cursor=literals['sh_addr']+literals['sh_size']
    # The linked initializer is selected_state_tail's .data bytes (the boot.bin slice); baseline_transition_operation checks
    # the values it consumes. Here: owner contribution, writable linked data and placement before the appended tail.
    owner=transition_state_symbol(elf,contributions);storage=elf.get_section(owner['st_shndx'])
    assert storage['sh_type']=='SHT_PROGBITS' and storage['sh_flags']&7==3, 'Transition C initialized state'
    end=cursor  # the last appended literal (eligibility without literals): D's predecessor never depends on the state
    assert owner['st_value']+owner['st_size']<=prior_end, 'Transition C state precedes the appended tail'
    assert end<=0x81000000, 'Transition C exceeds the reserved range'
    for name in patches['imports']+state['imports']:
        if name.startswith('tooie_'):
            assert name in linked and isinstance(linked[name]['st_shndx'],int), ('Transition C same-image guest name resolves',name)
    rom_data=0;rom_data_text=0
    for section_name in [name for _,name in TRANSITION_SECTIONS]+['.text']:
        rel=elf.get_section_by_name('.rel'+section_name)
        if not rel:
            continue
        symtab=elf.get_section(rel['sh_link'])
        for item in rel.iter_relocations():
            # .text is shared: only relocation sites inside the transition helper extent are this owner's.
            if section_name=='.text' and not any(low<=item['r_offset']<high for low,high in helpers['ranges']):
                continue
            target=symtab.get_symbol(item['r_info_sym'])
            if target.name in TRANSITION_DATA:
                assert item['r_info_type'] in (5,6) and target['st_shndx']=='SHN_UNDEF', ('ROM-qualified original data reference',target.name)
                rom_data+=1;rom_data_text+=int(section_name=='.text')
    assert rom_data>0, 'gctransitionDll data references stay original imports'
    result.update(state=owner['st_value'],state_bytes=owner['st_size'],state_symbols=[owner.name],prior_end=prior_end,image_end=end,rom_data_relocations=rom_data,rom_data_text=rom_data_text)
    return result

def write_if_changed(path,text):
    data=text.encode('utf-8')
    if not path.exists() or path.read_bytes()!=data:path.write_bytes(data)


# B2-19: private link/codegen freshness of the selected camera image, reusing the finite Boot13 success pattern. Its fixed
# child directory of the image output stays outside the flat receipt output scan and separate from the raw state and the
# Carrier14a child. A success is never acceptance, admission or a receipt input; every check still runs on a hit.
IMAGE_FRESHNESS_DIR='image-freshness'
IMAGE_SUCCESS='image-stage.success.json'
IMAGE_SUCCESS_TEMP=IMAGE_SUCCESS+'.tmp'
IMAGE_SUCCESS_SCHEMA='camera-image-success/1'
# The only owning route: the actual full selected BK profile with a verified Carrier14a binding.
IMAGE_FRESHNESS_PROFILE=dict(actor_palette=True,demo_timing=True,shadow_fix=True,pre_background=True,cpu625=True,
                             minimum_host=True,npc665=True,backpack621=True,shadow_coefficients=True,quiet_talon_trot=True,
                             talon_trot_toggle=True,first_person_aim=True,flap_flip_landing=True,bk_pipeline=True,
                             ckpack_copy_storage=False,player_secondary=False,player_boundary=False,shadow_observer=False)
# Bound products: the seven link/codegen/data/config outputs, this operation's named layout/slice products and the registry
# helper's write_if_changed products. CMake fixtures and the downstream PLAYER_GUEST receipt stay outside.
# The effective linker script and the same-link map are products of this operation too: a reused success supplies both.
IMAGE_PRODUCTS=('boot.elf','boot.c','boot.bin','funcs.h','recomp_overlays.inl','data.syms.toml','boot.toml',
                SELECTED_SCRIPT,LINK_MAP,
                'camera_identity_layout.h','render_bridge_layout.h','candidate_camera_lifecycle_ncpod_slice.inc',
                'demo_timing_layout.h','shadow_projection_layout.h','pre_background_layout.h','cpu625_selection_layout.h',
                'minimum_host_selection_layout.h','npc665_selection_layout.h','backpack621_selection_layout.h',
                'trot_toggle_selection_layout.h','modern_fps_selection_layout.h','ckcopy_selection_layout.h',
                'transition_selection_layout.h','menu_selection_layout.h','graphics_selection_layout.h',
                'overlay_callers_selection_layout.h','model_selection_layout.h','flap_flip_selection_layout.h',
                'secondary_selection_layout.h','bk_pipeline_selection_layout.h','camera_registry_data.hpp',
                'interposed_names.txt')
# This operation's own logs and records: never a dependency.
IMAGE_OWN_RECORDS=('link.log','codegen.log','receipt.json','HONEY_CONTAINMENT_BINDING.json')
# RAW_BINDING execution telemetry (producer compiled flags): never an image freshness prerequisite.
IMAGE_RAW_TELEMETRY=frozenset({'compiled'})


def _emitted_text(text):
    # The exact bytes Path.write_text(text) emits here: its default encoding, error mode and newline translation.
    buffer=io.BytesIO()
    stream=io.TextIOWrapper(buffer,encoding=io.text_encoding(None) if hasattr(io,'text_encoding') else None)
    stream.write(text)
    stream.flush()
    data=buffer.getvalue()
    stream.detach()
    return data


def _write_bytes_if_changed(path,data,fresh=None):
    # Byte-stable write: unchanged bytes keep the file and its mtime. The selected image retires its success first.
    if path.is_file() and path.read_bytes()==data:
        return
    if fresh is not None:
        _image_success_retire(fresh)
    path.write_bytes(data)


def _write_text_if_changed(path,text,fresh=None):
    # Byte-stable Path.write_text: the same emitted bytes, written only when they differ.
    _write_bytes_if_changed(path,_emitted_text(text),fresh)


def _image_linklike(path):
    return path.is_symlink() or getattr(path,'is_junction',lambda:False)()


def _image_plain_file(path,label):
    if os.path.lexists(path) and (_image_linklike(path) or not path.is_file()):
        raise ValueError(f'camera image {label} is not a plain file; preserve it and resolve its custody: {path}')


def _image_state_custody(fresh):
    # Rederives the fixed state children from the image output each time; a record path never chooses custody.
    output=fresh['output']
    if _image_linklike(output) or not output.is_dir():
        raise ValueError(f'camera image output is not a plain directory: {output}')
    state=_camera_anchored(output,Path(IMAGE_FRESHNESS_DIR))
    if state!=fresh['state'] or (os.path.lexists(state) and (_image_linklike(state) or not state.is_dir())):
        raise ValueError(f'camera image freshness state is not its plain fixed directory: {state}')
    for path in (fresh['success'],fresh['temporary']):
        _image_plain_file(path,'freshness state')
        # The fixed state files must have exactly one link. A hardlinked success or temporary aliases foreign custody
        # (B18 refuses the same), so it is refused before any read, retire or write and kept with its bytes.
        if os.path.lexists(path) and os.lstat(path).st_nlink!=1:
            raise ValueError(f'camera image freshness state has multiple links; preserve it and resolve its custody: {path}')
    return state


def _image_success_retire(fresh):
    # Retires this image's success and its own fixed temporary; foreign files and residue are never touched.
    _image_state_custody(fresh)
    for path in (fresh['success'],fresh['temporary']):
        if os.path.lexists(path):
            path.unlink()


def _image_raw_evidence(value):
    # RAW_BINDING's stable selection/codegen/retirement/output evidence: the whole record without execution telemetry.
    if isinstance(value,dict):
        return {key:_image_raw_evidence(item) for key,item in value.items() if key not in IMAGE_RAW_TELEMETRY}
    if isinstance(value,list):
        return [_image_raw_evidence(item) for item in value]
    return value


def _image_semantic_files(root):
    # The selected image's actual semantic reads: the executed module and its semantic owner modules, the selected
    # reference, original ELF, linker script, camera roster/contract/admission sources, registry, extractor, Honey and
    # bridge sources, the boot owner (its constant data symbols), and the
    # guest/corrected-codegen provenance.
    source=root/SOURCE
    modules=(accepted,held,cpu_owner,host_owner,host_hooks,npc_owner,backpack_owner,rate_owner,quiet_owner,trot_owner,
             modern_owner,flip_owner,bk_pipeline_hooks,bk_graph_hooks,bk_shadow_attach_hooks,
             guest_build_inputs,codegen_fp_owner,menu_owner,graphics_owner,overlay_owner,model_owner)
    paths=[Path(__file__),*(Path(module.__file__) for module in modules),
           root/'config/selected.syms.toml',root/'config/overlay-ids.txt',
           root/'deps/banjo-tooie/build/us/banjotooie_decompressed.elf',
           source/'render_bridge.ld',source/'shadow_projection.c',
           *sorted(path for path in source.glob('camera*') if path.is_file()),
           root/'src/game/camera_registry.hpp',root/'tests/extract_heap_realloc.py',
           root/'patches/silo/render_bridge.c',
           Path(boot_owner.__file__),
           *guest_build_inputs.provenance_paths(root),
           *(root/name for name in codegen_fp_owner.dependencies())]
    return list(dict.fromkeys(Path(path).resolve() for path in paths))


def _image_freshness_open(root,output,carrier,raw_binding,selection,codegen_fp):
    # The selected image's freshness custody, or None for every other route (which keeps its fresh operation). Checks
    # root, output, fixed state and product custody before any mutation and snapshots the actual semantic inputs.
    profile=set(selection)==set(IMAGE_FRESHNESS_PROFILE) and all(
        type(selection[name]) is bool and selection[name] is value for name,value in IMAGE_FRESHNESS_PROFILE.items())
    if carrier is None or not profile:
        return None
    assert isinstance(codegen_fp,dict), 'The selected image binds its validated corrected codegen record'
    carrier_child=Path(carrier_paths(root,output)[2]).resolve()
    root=Path(root).resolve();anchor=Path(output)
    if not root.is_dir() or _image_linklike(anchor) or not anchor.is_dir():
        raise ValueError(f'camera image root/output custody refused: {root} {anchor}')
    output=anchor.resolve()
    state=_camera_anchored(anchor,Path(IMAGE_FRESHNESS_DIR))
    assert state not in ((output/RAW_STATE_DIR).resolve(),carrier_child), 'Image freshness state stays separate from the raw state and the carrier child'
    fresh=dict(root=root,output=output,state=state,
               success=_camera_anchored(anchor,Path(IMAGE_FRESHNESS_DIR,IMAGE_SUCCESS)),
               temporary=_camera_anchored(anchor,Path(IMAGE_FRESHNESS_DIR,IMAGE_SUCCESS_TEMP)),
               products={name:_camera_anchored(anchor,Path(name)) for name in IMAGE_PRODUCTS})
    _image_state_custody(fresh)
    for name,path in fresh['products'].items():
        _image_plain_file(path,'product '+name)
    semantic=_image_semantic_files(root)
    missing=[str(path) for path in semantic if not path.is_file()]
    assert not missing, ('Selected camera image true inputs are missing',missing)
    fresh.update(semantic={str(path):sha(path) for path in semantic},raw=_image_raw_evidence(raw_binding),codegen_fp=codegen_fp)
    state.mkdir(exist_ok=True)
    return fresh


def _image_shared_records(shared):
    # The selected shared/lifecycle compiler records actually returned by the Silo producer.
    records=[record for record in shared.values() if isinstance(record,dict) and 'dependencies' in record]
    assert isinstance(shared.get('lifecycle'),dict) and shared['lifecycle'] in records, 'Selected shared compiler records lack their closure'
    return records


def _image_link_fields(fresh,link_command,codegen_command,link_objects,records,extra,header_domain,rows,script):
    # The key at the link site: stage identity and profile, the entry semantic snapshot plus the actual compiler-returned
    # closure and verified carrier/semantic extras (own products excluded), RAW_BINDING's stable evidence, the corrected
    # codegen record, the declared header domain, linker/generator bytes, the effective linker script's bytes and the exact
    # ordered objects and argv. Logs, success/temp state, receipts and compiled flags are never part of it.
    output=fresh['output']
    own={*fresh['products'].values(),fresh['success'],fresh['temporary'],*((output/name).resolve() for name in IMAGE_OWN_RECORDS)}
    for path in link_objects:
        path=Path(path).resolve()
        if output in path.parents:
            own.add(path)
    for row in rows:
        own.update((Path(row.object).resolve(),Path(row.depfile).resolve(),(output/row.log).resolve()))
    closure=[]
    for record in records:
        dependencies=record.get('dependencies') if isinstance(record,dict) else None
        inputs=record.get('inputs',{}) if isinstance(record,dict) else None
        assert isinstance(dependencies,(list,tuple)) and isinstance(inputs,dict), 'Selected camera image compiler record lacks its actual dependency closure'
        closure+=[*dependencies,*inputs]
    closure+=list(extra)
    key_paths=[path for path in dict.fromkeys([*(Path(name) for name in fresh['semantic']),*(Path(item).resolve() for item in closure)]) if path not in own]
    missing=[str(path) for path in key_paths if not path.is_file()]
    assert not missing, ('Selected camera image true inputs are missing',missing)
    tools=[Path(link_command[0]),Path(codegen_command[0])]
    absent=[str(path) for path in [*tools,*map(Path,link_objects)] if not path.is_file()]
    assert not absent, ('Selected camera image linker, generator or link object is missing',absent)
    fields=dict(schema=IMAGE_SUCCESS_SCHEMA,root=str(fresh['root']),output=str(output),profile=IMAGE_FRESHNESS_PROFILE,
                raw_binding=fresh['raw'],codegen_fp=fresh['codegen_fp'],guest_header_domain=header_domain,
                inputs={str(path):fresh['semantic'].get(str(path)) or sha(path) for path in key_paths},
                tools=[[str(path),sha(path)] for path in tools],
                link_argv=[str(arg) for arg in link_command],codegen_argv=[str(arg) for arg in codegen_command],
                objects=[[str(path),sha(path)] for path in link_objects],script=[str(script),sha(script)])
    fresh.update(own=own,key_paths=key_paths)
    return json.loads(json.dumps(fields))


def _image_products_hold(fresh,record):
    for name,path in fresh['products'].items():
        digest=record['products'].get(name)
        if _image_linklike(path) or not path.is_file() or not isinstance(digest,str) or sha(path)!=digest:
            return False
    return True


def _image_success_holds(fresh,fields):
    # The recorded success when it is a well-formed record of exactly fields whose named products still hold their bytes;
    # None (a real miss) when it is absent, malformed or stale or a named product is missing or changed.
    _image_state_custody(fresh)
    try:
        record=json.loads(fresh['success'].read_text(encoding='utf-8'))
    except (OSError,ValueError):
        return None
    if not isinstance(record,dict) or set(record)!={*fields,'data_sha256','config_sha256','products'}:
        return None
    if any(record[name]!=value for name,value in fields.items()):
        return None
    products=record['products']
    if not isinstance(products,dict) or set(products)!=set(IMAGE_PRODUCTS):
        return None
    if record['data_sha256']!=products['data.syms.toml'] or record['config_sha256']!=products['boot.toml']:
        return None
    return record if _image_products_hold(fresh,record) else None


def _image_bound(fresh,record,key,name,data):
    # The derived bytes' digest. On a claimed hit they must equal the recorded and current bound bytes; otherwise the
    # success is retired and the image refuses rather than skip codegen on an old record.
    digest=hashlib.sha256(data).hexdigest()
    if record is not None and (record[key]!=digest or record['products'][name]!=digest or sha(fresh['products'][name])!=digest):
        _image_success_retire(fresh)
        raise ValueError(f'camera image {name} differs from its recorded freshness binding; success retired, rerun the image')
    return digest


def _image_recheck(fresh,fields,data_digest,config_digest):
    # Before receipt and success publication: every bound input, object and tool, the raw evidence and the written
    # data/config still hold. Any change retires the success and refuses.
    def holds(rows):
        return all(Path(path).is_file() and sha(path)==digest for path,digest in rows)
    raw=fresh['output']/'RAW_BINDING.json'
    checks=dict(inputs=holds(fields['inputs'].items()),objects=holds(fields['objects']),tools=holds(fields['tools']),
                script=holds([fields['script']]),
                raw_binding=raw.is_file() and _image_raw_evidence(json.loads(raw.read_text()))==fields['raw_binding'],
                data=holds([(fresh['products']['data.syms.toml'],data_digest)]),
                config=holds([(fresh['products']['boot.toml'],config_digest)]))
    changed=[name for name,ok in checks.items() if not ok]
    if changed:
        _image_success_retire(fresh)
        raise ValueError(('camera image freshness evidence changed during preparation; success retired',changed))


def _image_publish(fresh,fields,data_digest,config_digest):
    # After every original check and the current receipt: bind the current products and publish the success through its
    # fixed temporary and os.replace, unless it already holds those bytes. A missing product publishes no success.
    state=_image_state_custody(fresh)
    products={}
    for name,path in fresh['products'].items():
        if _image_linklike(path) or not path.is_file():
            _image_success_retire(fresh)
            return
        products[name]=sha(path)
    if products['data.syms.toml']!=data_digest or products['boot.toml']!=config_digest:
        _image_success_retire(fresh)
        raise ValueError('camera image data/config changed before success publication; success retired')
    data=(json.dumps(dict(fields,data_sha256=data_digest,config_sha256=config_digest,products=products),indent=2)+'\n').encode('utf-8')
    try:
        current=fresh['success'].read_bytes()
    except FileNotFoundError:
        current=None
    if current!=data:
        state.mkdir(exist_ok=True)
        fresh['temporary'].write_bytes(data)
        os.replace(fresh['temporary'],fresh['success'])


def _image_dependencies(fresh,extra):
    # Ordered, deduplicated true dependencies for the later selected ensure. Only this operation's exact own products,
    # objects, depfiles, logs and state are excluded; upstream heap/boot/raw/import products stay. A missing one refuses.
    paths=[path for path in dict.fromkeys([*fresh['key_paths'],*(Path(item).resolve() for item in extra)]) if path not in fresh['own']]
    missing=[str(path) for path in paths if not path.is_file()]
    assert not missing, ('Selected camera image dependencies are missing',missing)
    return [str(path) for path in paths]

def prepare_honey_containment(root, output, run, npc665=False, backpack621=False, talon_trot_toggle=False, required_stop=False, return_record=False):
    """Compile maintained Honey C with camera containment enabled; other bridge builds leave it off.

    BK only (L08b): the object's one public definition is EBED4 and it builds no Honey replacement. P4c retired the BK-off
    arm that added the Honey body with the camera imports. The current object alone is checked (EBED4 its only public
    definition in .recomp_patch, measured .text statics, no retired Honey import, one global owner of its bridge state) and
    its own depfile proves it consumed the Silo layout-5 render_bridge.h; no comparison object is compiled or read. The
    bridge state's size/field contract is render_bridge.h and its native readers, never a Python image."""
    from elftools.elf.elffile import ELFFile
    # B2: guest_build_inputs owns Honey's maintained template, its staged byte-identical copy, object, log and command.
    honey_row=guest_build_inputs.honey_row(root,output,win,npc665=npc665,backpack621=backpack621,talon_trot_toggle=talon_trot_toggle,required_stop=required_stop,bk_pipeline=True)
    source=honey_row.template
    # Source authority: the Honey template is the one maintained bridge source (patches/silo/render_bridge.c); its
    # current bytes are a declared compile input of honey_row, never compared with a historical digest or a mirror.
    # Stage the unchanged maintained source under the established object source name.
    # The copy is never an independently maintained source.
    staged=honey_row.source
    template_bytes=source.read_bytes()
    # Byte-stable staging: an unchanged byte-identical copy keeps its file and mtime.
    if not staged.is_file() or staged.read_bytes()!=template_bytes:
        staged.write_bytes(template_bytes)
    assert sha(staged)==sha(source), 'Honey staged source must be a byte-identical copy of its template'
    object_path=honey_row.object
    # B2: one-row producer call after the staged copy equals its template. The containment validators below run on hits too.
    (honey_result,)=guest_build_inputs.produce_compiles(root,[honey_row],run)
    # The staged compile's own depfile prerequisites (its current success record) contain the declared Silo layout-5
    # render_bridge.h and never the root layout-1 header of the same name.
    consumed=guest_build_inputs.compiled_prerequisites(root,honey_row)
    (bridge_header,)=[(root/name).resolve() for name in honey_row.unit.local_headers if Path(name).name=='render_bridge.h']
    assert bridge_header in consumed and (root/'patches/render_bridge.h').resolve() not in consumed, (
        'Honey consumes the Silo layout-5 render_bridge.h, not the root header',str(bridge_header))
    with object_path.open('rb') as stream:
        elf=ELFFile(stream);table=list(elf.get_section_by_name('.symtab').iter_symbols())
        functions=[s for s in table if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
        definitions=[s.name for s in functions if s['st_info']['bind']!='STB_LOCAL']
        private=sorted(s.name for s in functions if s['st_info']['bind']=='STB_LOCAL')
        placed={s.name:elf.get_section(s['st_shndx']).name for s in functions}
        imports={s.name for s in table if s.name and s['st_shndx']=='SHN_UNDEF'}
        sections={s.name for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
        owners=[s for s in table if s.name=='tooie_render_bridge_state' and s['st_shndx']!='SHN_UNDEF']
        state=elf.get_section_by_name('.tooie_render_bridge_state')
        state_facts=(state['sh_type'],state['sh_flags']&7,state['sh_size']) if state else None
    # L08b: the shipped Honey object's one public definition is EBED4 (guest_build_inputs.BRIDGE_ORIGINALS[:1]) in
    # .recomp_patch; it never defines the carrier.
    assert (definitions==list(guest_build_inputs.camera_role(guest_build_inputs.CAMERA_HONEY_BRIDGE_ROLE).public_definitions)
            and placed[definitions[0]]=='.recomp_patch'), ('Honey public definitions',definitions)
    # Its source statics are measured, never declared: STB_LOCAL functions in ordinary .text, a selected .text owner.
    assert (all(placed[name]=='.text' for name in private)
            and {'.recomp_patch','.tooie_render_bridge_state'}<=sections<={'.recomp_patch','.text','.tooie_render_bridge_state','.reginfo','.MIPS.abiflags'}), (
        'Honey statics and allocated sections',private,sorted(sections))
    # EBED4 alone: no Honey-only import (envelope reads, draw, show) survives.
    honey_only={'D_8007BCD0','D_8007BCE8','D_8007BEDA','func_800A7180','func_800A89F8','func_800EB854','func_80101870','func_80103110'}
    assert not honey_only&imports, ('BK EBED4-only bridge imports',sorted(honey_only&imports))
    # Ownership: one global object owns the whole loaded, writable bridge state section. Its size and fields are the
    # render_bridge.h contract compiled here (TOOIE_BRIDGE_ASSERT) and the native validate_bridge_image/verify_guest_binding.
    assert (len(owners)==1 and owners[0]['st_info']['bind']=='STB_GLOBAL' and owners[0]['st_info']['type']=='STT_OBJECT'
            and owners[0]['st_value']==0 and state_facts==('SHT_PROGBITS',3,owners[0]['st_size'])), 'Honey bridge state owner'
    record=dict(source=str(source.relative_to(root)),source_sha256=sha(source),staged_source_sha256=sha(staged),compile_define='TOOIE_CAMERA_HONEY=1',bk_pipeline_define='TOOIE_BK_PIPELINE=1',required_stop=required_stop,object_sha256=sha(object_path),definitions=definitions,private=private,imports=sorted(imports),bridge_header=str(bridge_header),state_bytes=state_facts[2])
    record['compile_argv']=[str(x) for x in honey_row.argv]
    record['inputs']=honey_row.input_hashes()
    record['compiled']=honey_result['compiled']
    # The producer's consumed closure. It represents the staged copy by its maintained template.
    record['dependencies']=[str(path) for path in honey_result['dependencies']]
    (output/'HONEY_CONTAINMENT_BINDING.json').write_text(json.dumps(record,indent=2)+'\n')
    if return_record:
        # B2-19: the selected image consumes this actual producer record directly; existing callers keep the Path return.
        return object_path,record
    return object_path

def roster(root):
    rows=json.loads((root/SOURCE/'camera_roster.json').read_text())['owners']
    assert len(rows)==26 and len({r['name'] for r in rows})==26
    assert {'func_8001A3A0','func_8001A324','func_800DE498','ncpod_entrypoint_12','ncpod_entrypoint_14'} <= {r['name'] for r in rows}
    return rows

# B2-17 bounded camera raw freshness and failed-partial recovery. prepare_raw keeps its complete operation and every
# validator in order. Only its exact N64Recomp raw command is skipped, and only on an exact current hit. Custody follows
# the installed Raw15 precedent: one private success receipt and one dirty journal, with fixed temporary siblings, in the
# fixed raw-freshness child of the camera output (outside raw/ and the flat output files). It also follows the established
# root build-anchor mapping and mirrors Raw15's grouped-entrypoint namespace rules here (no unit count, no generic framework).
# The success receipt binds true inputs only and is never an acceptance token. The dirty journal never admits a hit.
RAW_STATE_DIR='raw-freshness'
RAW_STATE_FILES={'receipt':'raw-receipt.json','receipt_temp':'raw-receipt.json.tmp',
                 'journal':'raw-generation-dirty.json','journal_temp':'raw-generation-dirty.json.tmp'}
RAW_RECEIPT_SCHEMA='tooie-camera-raw-receipt/1'
RAW_JOURNAL_SCHEMA='tooie-camera-raw-dirty/1'
RAW_STAGE='camera-raw'
RAW_PROFILE='n64recomp-grouped-entrypoint'
RAW_FIXED=('funcs.h','recomp_overlays.inl','lookup.cpp')
RAW_UNIT=re.compile(r'funcs_(?:0|[1-9][0-9]*)\.c')
RAW_DIGEST=re.compile(r'[0-9a-f]{64}')
RAW_LOG='raw-codegen.log'
# Raw15 PATHS: the config inputs N64Recomp reads, relative to the config directory. Any other path-like input refuses.
RAW_CONFIG_INPUTS=('symbols_file_path','rom_file_path','relocatable_sections_path')
BASE_RAW='build/windows-dev/baseline/raw'
# Raw15's fixed dirty journal beside baseline raw. An active upstream claim is a failed partial and is never an input.
BASE_RAW_JOURNAL='build/windows-dev/baseline/raw-generation-dirty.json'
# P4b: frozen history of the retired BK-off CPU625 and NPC665 raw transports (formerly cpu625_hooks.CPU625_HOOKS and
# npc665_hooks.HOOKS). No route installs them; RAW_BINDING keeps recording their PCs and owners with the unchanged
# selection fields. The BK-off secondary and ckcopy rows record nothing and are gone.
RETIRED_CPU625_HOOKS=(('babackpack_entrypoint_3',0x808003FC,'baseline_cpu625_begin'),
                      ('babackpack_entrypoint_3',0x80800404,'baseline_cpu625_end'),
                      ('babackpack_set_state',0x8080053C,'baseline_cpu625_set_state'),
                      ('babackpack_entrypoint_9',0x808004D4,'baseline_cpu625_init'),
                      ('func_800DE498',0x800DEFA0,'baseline_cpu625_admit'))
RETIRED_NPC665_HOOKS=(('func_8010108C',0x801010E8,'baseline_npc665_capture'),
                      ('func_8010381C',0x801038A0,'baseline_npc665_retire'),
                      ('func_800DE498',0x800DEFA0,'baseline_npc665_admit'))
# The semantic modules prepare_raw actually references, bound by their loaded source files.
RAW_SEMANTIC_MODULES=(('tools/baseline/prepare_render_bridge.py',accepted),('tools/baseline/prepare_silo_bridge.py',held),
                      ('tools/baseline/prepare_minimum_host.py',host_owner),('tools/baseline/minimum_host_hooks.py',host_hooks),
                      ('tools/baseline/prepare_graphics_rate.py',rate_owner),('tools/baseline/prepare_quiet_talon_trot.py',quiet_owner),
                      ('tools/baseline/prepare_talon_trot_toggle.py',trot_owner),('tools/baseline/prepare_modern_fps.py',modern_owner),
                      ('tools/baseline/sound_trace_hooks.py',sound_trace_hooks),
                      ('tools/baseline/prepare_flap_flip.py',flip_owner),
                      ('tools/baseline/bk_pipeline_hooks.py',bk_pipeline_hooks),('tools/baseline/bk_graph_hooks.py',bk_graph_hooks),
                      ('tools/baseline/bk_shadow_attach_hooks.py',bk_shadow_attach_hooks),('tools/baseline/prepare_codegen_fp.py',codegen_fp_owner),
                      ('tools/baseline/prepare_bk_menu.py',menu_owner),('tools/baseline/prepare_overlay_callers.py',overlay_owner),
                      ('tools/baseline/prepare_bk_model.py',model_owner),('tools/baseline/guest_build_inputs.py',guest_build_inputs))
RAW_SELECTION_KEYS=('shadow_observer','demo_timing','shadow_fix','pre_background','actor_palette','cpu625','minimum_host','npc665',
                    'backpack621','quiet_talon_trot','talon_trot_toggle','first_person_aim','flap_flip_landing',
                    'ckpack_copy_storage','bk_pipeline','player_secondary','cutscene_providers')
# The exact RAW_BINDING field set the pre-B2-17 owner wrote (plus music_gain on HOST and codegen_fp on BK). It may
# establish that owner's previous raw roster only. It is never a freshness hit and never selects a path.
LEGACY_RAW_CONDITION='BASELINE-CAMERA-DEFAULT-OFF-CANDIDATE'
LEGACY_RAW_FIELDS=frozenset('''flap_flip_landing first_person_aim modern_fps_bodies modern_fps_hook_pcs talon_trot_toggle
quiet_talon_trot backpack621 condition parent_sha256 definitions omitted changed changed_scope actual_changed
actual_unchanged_body_count original_body_count child_body_count unchanged_body_count npc665 npc665_hook_pcs npc665_changed
minimum_host host_hook_functions host_hook_pcs cpu625 cpu625_hook_pcs cpu625_changed actor_palette demo_timing demo_hook_pcs
shadow_observer shadow_hook_pcs pre_background pre_hook_pcs shadow_fix shadow_fix_hook_pcs hook_pcs helper_lookup_contract
contract_sha256 allocation_instruction_edits roster_sha256 original_raw outputs cutscene_providers cutscene_provider_functions
cutscene_retired_hook_pcs ckpack_copy_storage ckcopy_hook_pcs player_secondary secondary_hook_pcs bk_pipeline bk_pipeline_hook_pcs
bk_graph_hook_pcs bk_sort_hook_pcs bk_sort_nop_pcs model_sort model_sort_replacements bk_retired_sort_hooks bk_retired_sort_nops
sort_original_raw model_cull_lod model_cull_lod_replacements bk_retired_cull_hooks cull_original_raw player_model
player_model_replacements bk_attach_hook_pcs bk_retired_player_hooks player_original_raw bk_retired_row_transports shadow_producer
shadow_producer_replacements bk_shadow_attach_hook_pcs bk_retired_shadow_hooks shadow_original_raw bk_retired_shadow_observations
transition_replacements menu_replacements overlay_callers
overlay_replacements bk_retired_defrag_hook_pcs defrag_reference_inverse_pcs bk_retired_unload_hook_pcs
unload_reference_inverse_pcs overlay_retained_unload_hook_pcs
bk_retired_de498_hook_pcs bk_retired_origin_witness_hook_pcs model_geometry model_geometry_replacements bk_retired_graph_hooks'''.split())


def _camera_raw_is_digest(value):
    return type(value) is str and RAW_DIGEST.fullmatch(value) is not None


def _camera_raw_generated_name(name):
    """True for a name N64Recomp writes in the grouped-entrypoint namespace."""
    return type(name) is str and (name in RAW_FIXED or RAW_UNIT.fullmatch(name) is not None)


def _camera_raw_complete(names,label):
    """Refuse unless names are exactly the fixed files and contiguous decimal funcs_0.c..funcs_N.c (N>=0)."""
    names=list(names)
    units=len(names)-len(RAW_FIXED)
    if units<1 or not all(type(name) is str for name in names) or len(set(names))!=len(names):
        raise ValueError(f'{label} is missing or not a grouped-entrypoint corpus')
    if set(names)!={*RAW_FIXED,*(f'funcs_{index}.c' for index in range(units))}:
        raise ValueError(f'{label} is not the complete grouped-entrypoint namespace')


def _camera_raw_entries(directory,label):
    """Direct entries by name; True only for a regular file that is not a link."""
    if not os.path.lexists(directory):
        return {}
    if directory.is_symlink() or not directory.is_dir():
        raise ValueError(f'{label} is not a plain directory; preserve it')
    return {entry.name:entry.is_file() and not entry.is_symlink() for entry in directory.iterdir()}


def _camera_raw_check_owned(present,owned,label):
    """Refuse, and preserve, entries that are not regular files owned by the current claim."""
    foreign=sorted(name for name,regular in present.items() if not (regular and owned(name)))
    if foreign:
        raise ValueError(f'{label} holds entries this stage does not own; preserve them: {foreign}')


def _camera_raw_roster_map(value,label):
    """A complete grouped-entrypoint name->digest map, or refusal."""
    if not isinstance(value,dict) or not all(_camera_raw_generated_name(name) and _camera_raw_is_digest(digest) for name,digest in value.items()):
        raise ValueError(f'{label} is not a raw name/digest map')
    _camera_raw_complete(value,label)
    return value


def _camera_raw_generated_outputs(raw):
    """Hashes of the complete namespace the generator emitted; any other entry refuses and is preserved."""
    present=_camera_raw_entries(raw,'camera raw')
    _camera_raw_check_owned(present,_camera_raw_generated_name,'camera raw')
    _camera_raw_complete(present,'camera raw corpus')
    return {name:sha(raw/name) for name in sorted(present)}


def _camera_raw_hashes(paths):
    """Ordered, deduplicated resolved true inputs and their bytes; a missing or non-file input refuses."""
    result={}
    for path in paths:
        resolved=Path(path).resolve()
        if not resolved.is_file():
            raise ValueError(f'camera raw true input is missing or not a regular file: {path}')
        if str(resolved) not in result:
            result[str(resolved)]=sha(resolved)
    return result


def _camera_parent_outputs(parent_raw,parent_receipt):
    """The base parent raw-receipt.json outputs map, required to be the complete current base raw membership/types/hashes."""
    outputs=parent_receipt.get('outputs') if isinstance(parent_receipt,dict) else None
    _camera_raw_roster_map(outputs,'base parent raw-receipt.json outputs')
    present=_camera_raw_entries(parent_raw,'base parent raw')
    _camera_raw_check_owned(present,_camera_raw_generated_name,'base parent raw')
    _camera_raw_complete(present,'base parent raw corpus')
    if set(present)!=set(outputs):
        raise ValueError(f'base parent raw-receipt.json outputs is not the complete parent raw membership: {sorted(set(present)^set(outputs))}')
    actual={name:sha(parent_raw/name) for name in sorted(present)}
    if actual!=outputs:
        raise ValueError('base parent raw bytes differ from raw-receipt.json outputs')
    return actual


def _camera_base_raw(root):
    """The complete baseline raw corpus prepare_raw reads; an active Raw15 dirty claim refuses."""
    if os.path.lexists(root/BASE_RAW_JOURNAL):
        raise ValueError('baseline raw holds an active Raw15 dirty claim; complete the baseline raw stage first')
    base=root/BASE_RAW
    present=_camera_raw_entries(base,'baseline raw')
    _camera_raw_check_owned(present,_camera_raw_generated_name,'baseline raw')
    _camera_raw_complete(present,'baseline raw corpus')
    return [base/name for name in sorted(present)]


def _camera_raw_sources(root,generator,parent,parent_outputs):
    """True source/upstream inputs, hashed before prepare_raw reads them. These are the executed recipe, its semantic
    modules, the roster/hook contract, the base parent config/raw products, baseline raw, the generator and the
    corrected-codegen inputs."""
    paths=[Path(__file__)]
    for relative,module in RAW_SEMANTIC_MODULES:
        loaded=getattr(module,'__file__',None)
        if not loaded or Path(loaded).name!=Path(relative).name:
            raise ValueError(f'camera raw semantic module has no loaded source file: {relative}')
        paths.append(Path(loaded))
    paths+=[root/SOURCE/'camera_roster.json',root/SOURCE/'camera_hook_contract.json',parent]
    paths+=[parent.parent/'raw'/name for name in parent_outputs]
    paths+=_camera_base_raw(root)
    paths.append(Path(generator))
    paths+=[root/relative for relative in codegen_fp_owner.dependencies()]
    return _camera_raw_hashes(paths)


def _camera_raw_config_inputs(config,config_path):
    """The files the generator reads through the derived config, resolved as N64Recomp does (config directory)."""
    section=config.get('input')
    if not isinstance(section,dict):
        raise ValueError('camera raw config has no input table')
    # functions_per_output_file is the integer group count that _camera_raw_mode validates; it is not a path input.
    unknown=sorted(key for key in section if key not in RAW_CONFIG_INPUTS and key not in ('output_func_path','functions_per_output_file') and key.endswith(('_path','_file','_files')))
    if unknown:
        raise ValueError(f'camera raw config names generator inputs this owner does not bind: {unknown}')
    paths=[]
    for key in RAW_CONFIG_INPUTS:
        value=section.get(key)
        if type(value) is not str or not value:
            raise ValueError(f'camera raw config input missing: {key}')
        paths.append(Path(config_path).parent/value)
    return paths


def _camera_anchored(anchor,relative):
    """anchor/relative at anchor's resolved location; refuses a descendant link/junction, escape or alias."""
    path=anchor
    resolved=anchor.resolve()
    for part in relative.parts:
        path=path/part
        resolved=resolved/part
        if part=='..' or path.is_symlink() or getattr(path,'is_junction',lambda:False)() or path.resolve()!=resolved:
            raise ValueError(f'camera raw path escapes or aliases its build anchor: {path}')
    return resolved


def _camera_raw_layout(root,output,destination,config_path):
    """Fixed camera raw custody paths under the root build anchor. Records never choose a path."""
    anchor=Path(root)/'build'
    try:
        relative=Path(output).relative_to(anchor)
    except ValueError as error:
        raise ValueError(f'camera raw output must lie under the build anchor {anchor}: {output}') from error
    if Path(destination)!=Path(output)/'raw' or Path(config_path)!=Path(output)/'raw.toml':
        raise ValueError('camera raw destination/config are not the fixed children of the camera output')
    relatives=dict(output=relative,raw=relative/'raw',config=relative/'raw.toml',binding=relative/'RAW_BINDING.json',
                   log=relative/RAW_LOG,state=relative/RAW_STATE_DIR)
    relatives.update({key:relative/RAW_STATE_DIR/name for key,name in RAW_STATE_FILES.items()})
    layout=dict(anchor=anchor,relatives=relatives)
    layout.update({key:_camera_anchored(anchor,path) for key,path in relatives.items()})
    identity=dict(root=str(Path(root).resolve()),output=str(layout['output']),raw=str(layout['raw']),config=str(layout['config']),
                  state=str(layout['state']),stage=RAW_STAGE,profile=RAW_PROFILE)
    return layout,identity


def _camera_raw_custody(layout):
    """Explicit custody before any mkdir/write/unlink. The mapping is unchanged and the controls are plain."""
    for key,relative in layout['relatives'].items():
        if _camera_anchored(layout['anchor'],relative)!=layout[key]:
            raise ValueError(f'camera raw build-anchor mapping changed for {key}; preserve outputs')
    if not layout['output'].is_dir():
        raise ValueError('camera output directory is missing')
    if os.path.lexists(layout['raw']) and not layout['raw'].is_dir():
        raise ValueError('camera raw is not a directory; preserve it')
    for key in ('config','binding'):
        if os.path.lexists(layout[key]) and not layout[key].is_file():
            raise ValueError(f'camera raw {key} control is not a regular file; preserve it')
    state=layout['state']
    if os.path.lexists(state):
        if not state.is_dir():
            raise ValueError('camera raw state is not a directory; preserve it')
        known=set(RAW_STATE_FILES.values())
        foreign=sorted(entry.name for entry in state.iterdir() if entry.name not in known or entry.is_symlink() or not entry.is_file())
        if foreign:
            raise ValueError(f'camera raw state holds entries this stage does not own; preserve them: {foreign}')


def _camera_raw_read_json(path,label):
    """A fixed control file's JSON, or None when absent. A non-file or malformed control refuses and is kept."""
    if not os.path.lexists(path):
        return None
    if path.is_symlink() or not path.is_file():
        raise ValueError(f'{label} is not a regular file; preserve it')
    try:
        return json.loads(path.read_text(encoding='utf-8'))
    except ValueError as error:
        raise ValueError(f'{label} is malformed; preserve it: {error}') from error


def _camera_raw_publish(layout,key,record):
    """Replace a fixed state file through its fixed sibling temporary."""
    _camera_raw_custody(layout)
    temporary=layout[key+'_temp']
    temporary.write_text(json.dumps(record,indent=2)+'\n',encoding='utf-8')
    os.replace(temporary,layout[key])


def _camera_raw_read_journal(layout,identity):
    """The active dirty claim for this output, or None. A malformed or foreign journal refuses and is kept."""
    record=_camera_raw_read_json(layout['journal'],'camera raw dirty journal')
    if record is None:
        return None
    expected=dict(schema=RAW_JOURNAL_SCHEMA,**identity)
    if not isinstance(record,dict) or set(record)!={*expected,'previous_outputs'}:
        raise ValueError('camera raw dirty journal is malformed; preserve it')
    if any(record[key]!=value for key,value in expected.items()):
        raise ValueError('camera raw dirty journal belongs to another output or profile; preserve it')
    previous=record['previous_outputs']
    if not isinstance(previous,list):
        raise ValueError('camera raw dirty journal roster is malformed; preserve it')
    if previous:
        _camera_raw_complete(previous,'camera raw dirty journal roster')
    return record


def _camera_raw_read_success(layout,identity,fields):
    """This owner's success receipt, or None. It establishes the previous owned roster even after input drift."""
    record=_camera_raw_read_json(layout['receipt'],'camera raw success receipt')
    if record is None:
        return None
    if not isinstance(record,dict) or set(record)!={*fields,'outputs'}:
        raise ValueError('camera raw success receipt is malformed; preserve it')
    if any(record[key]!=value for key,value in dict(schema=RAW_RECEIPT_SCHEMA,**identity).items()):
        raise ValueError('camera raw success receipt belongs to another output or profile; preserve it')
    _camera_raw_roster_map(record['outputs'],'camera raw success receipt outputs')
    return record


def _camera_raw_current(record,fields,layout,present,data):
    """True only for exact current inputs/config and the complete named owned products with their bytes."""
    if {key:value for key,value in record.items() if key!='outputs'}!=fields:
        return False
    outputs=record['outputs']
    if set(present)!=set(outputs) or not all(present.values()):
        return False
    if not layout['config'].is_file() or layout['config'].read_bytes()!=data:
        return False
    return all(sha(layout['raw']/name)==digest for name,digest in outputs.items())


def _camera_raw_mode(config):
    """The installed Raw15 grouped-entrypoint contract, made explicit before any ownership mutation. It requires an
    integer entrypoint, an integer functions_per_output_file of at least 2, no selected single_file_output and no
    output_binary_path."""
    settings=config.get('input') if isinstance(config,dict) else None
    if not isinstance(settings,dict):
        raise ValueError('camera raw config has no input table; refusing before ownership mutation')
    if type(settings.get('entrypoint')) is not int:
        raise ValueError('camera raw generation supports only the grouped entrypoint namespace: entrypoint must be an integer')
    per_file=settings.get('functions_per_output_file')
    if type(per_file) is not int or per_file<2:
        raise ValueError('camera raw generation supports only the grouped entrypoint namespace: functions_per_output_file must be an integer of at least 2')
    if settings.get('single_file_output',False) is not False:
        raise ValueError('camera raw generation supports only the grouped entrypoint namespace: single_file_output is selected or malformed')
    if 'output_binary_path' in settings:
        raise ValueError('camera raw generation supports only the grouped entrypoint namespace: output_binary_path is not supported')


def _camera_raw_legacy_owner(layout,selection,destination,data,current,codegen_record):
    """The previous roster from the exact RAW_BINDING the pre-B2-17 owner wrote. It establishes ownership only and is
    never a hit.

    This is a one-time migration premise, and every check below runs before any state write or raw deletion:
    * The existing raw.toml must be valid TOML and exactly the current derived config bound to this raw directory.
    * The binding must name this producer's current parent, selection, baseline raw map and body count, effective
      definitions/omissions and roster/contract digests, plus the current validated corrected-codegen record.
    * Old products may be missing or corrupt, because ownership is not freshness.
    Anything unprovable refuses and is preserved. New-schema receipts and journals never pass through here."""
    record=_camera_raw_read_json(layout['binding'],'camera RAW_BINDING')
    if record is None:
        raise ValueError('camera raw holds files without an ownership record; preserve them (no historical adoption)')
    config=layout['config']
    if not config.is_file():
        raise ValueError('camera raw holds files but no legacy raw.toml binds them; preserve camera raw')
    written=config.read_bytes()
    try:
        bound=toml.loads(written.decode('utf-8'))['input']['output_func_path']
    except (ValueError,KeyError,TypeError) as error:
        raise ValueError('legacy camera raw.toml is not a valid bound config; preserve camera raw') from error
    if bound!=str(destination) or written!=data:
        raise ValueError('legacy camera raw.toml is not the current derived config for this raw directory; preserve camera raw')
    expected=set(LEGACY_RAW_FIELDS)|({'music_gain'} if selection['minimum_host'] else set())|{'codegen_fp'}
    if not isinstance(record,dict) or set(record)!=expected or record['condition']!=LEGACY_RAW_CONDITION:
        raise ValueError('camera RAW_BINDING is not the exact record of this raw owner; preserve camera raw')
    differing=sorted(key for key,value in selection.items() if type(record[key]) is not type(value) or record[key]!=value)
    if differing:
        raise ValueError(f'camera RAW_BINDING records another selection {differing}; preserve camera raw')
    if selection['minimum_host'] and record['music_gain'] is not True:
        raise ValueError('camera RAW_BINDING HOST record is malformed; preserve camera raw')
    if not isinstance(record['codegen_fp'],dict):
        raise ValueError('camera RAW_BINDING corrected-codegen record is malformed; preserve camera raw')
    if not all(_camera_raw_is_digest(record[key]) for key in ('parent_sha256','contract_sha256','roster_sha256')):
        raise ValueError('camera RAW_BINDING digests are malformed; preserve camera raw')
    _camera_raw_roster_map(record['original_raw'],'camera RAW_BINDING original_raw')
    _camera_raw_roster_map(record['outputs'],'camera RAW_BINDING outputs')
    current=json.loads(json.dumps(current))
    stale=sorted(key for key,value in current.items() if record[key]!=value)
    if stale:
        raise ValueError(f'camera RAW_BINDING does not match the current producer identity in {stale}; preserve camera raw')
    if record['codegen_fp']!=json.loads(json.dumps(dict(codegen_record))):
        raise ValueError('camera RAW_BINDING names another corrected codegen record than the current validated one; preserve camera raw')
    return sorted(record['outputs'])


def _camera_raw_fields(layout,identity,inputs,config,config_path,data,generator,codegen_record,selection,parent_outputs):
    """The freshness key: identity, effective selection, actual generator/command, exact config bytes and true inputs."""
    if set(selection)!=set(RAW_SELECTION_KEYS) or not all(value is None or type(value) in (bool,int) for value in selection.values()):
        raise ValueError('camera raw selection must be the complete JSON flag set')
    inputs=dict(inputs)
    for name,digest in _camera_raw_hashes(_camera_raw_config_inputs(config,config_path)).items():
        inputs.setdefault(name,digest)
    own=[layout['raw'],layout['state']]
    for name in inputs:
        path=Path(name)
        if path in (layout['config'],layout['binding'],layout['log']) or any(path==owned or owned in path.parents for owned in own):
            raise ValueError(f'camera raw true input is one of its own outputs: {name}')
    fields=dict(schema=RAW_RECEIPT_SCHEMA,**identity,selection=dict(selection),generator=str(generator),
                command=[str(generator),str(config_path)],log=RAW_LOG,codegen_fp=dict(codegen_record),
                config_sha256=hashlib.sha256(data).hexdigest(),parent_outputs=dict(parent_outputs),inputs=inputs,dependencies=list(inputs))
    return json.loads(json.dumps(fields))


def _camera_raw_claim(layout,identity,fields,data,legacy_owner):
    """Hit, or claim the previous owned roster, retire success and clean only owned generated files before mutation."""
    _camera_raw_custody(layout)
    journal=_camera_raw_read_journal(layout,identity)
    present=_camera_raw_entries(layout['raw'],'camera raw')
    if journal is None:
        record=_camera_raw_read_success(layout,identity,fields)
        if record is not None:
            previous=sorted(record['outputs'])
            if _camera_raw_current(record,fields,layout,present,data):
                return dict(hit=True,record=record)
        elif present:
            previous=legacy_owner()
        else:
            previous=[]
        owned=lambda name:name in previous
        _camera_raw_check_owned(present,owned,'camera raw')
        # Claim ownership, carrying the previous roster, before success retirement or any config/raw change.
        _camera_raw_custody(layout)
        layout['state'].mkdir(exist_ok=True)
        _camera_raw_publish(layout,'journal',dict(schema=RAW_JOURNAL_SCHEMA,**identity,previous_outputs=previous))
    else:
        # Resuming the earlier claim: its namespace covers partial funcs_N.c absent from the previous roster.
        owned=_camera_raw_generated_name
        _camera_raw_check_owned(present,owned,'camera raw')
    _camera_raw_custody(layout)
    layout['receipt'].unlink(missing_ok=True)
    present=_camera_raw_entries(layout['raw'],'camera raw')
    _camera_raw_check_owned(present,owned,'camera raw')
    for name in sorted(present):
        (layout['raw']/name).unlink()
    return dict(hit=False,record=None)


def _camera_raw_write_config(layout,data):
    """The exact current serialized config, written inside the active claim only when its bytes differ."""
    _camera_raw_custody(layout)
    if not layout['config'].is_file() or layout['config'].read_bytes()!=data:
        layout['config'].write_bytes(data)


def _camera_raw_finish(layout,identity,fields,data,claim,outputs):
    """After complete semantic success: inputs, config and products held. Publish success and clear the claim (miss only)."""
    _camera_raw_custody(layout)
    if _camera_raw_hashes(list(fields['inputs']))!=fields['inputs']:
        raise ValueError('camera raw true inputs changed during generation/validation; rerun camera --raw')
    if not layout['config'].is_file() or layout['config'].read_bytes()!=data:
        raise ValueError('camera raw.toml changed during generation/validation; rerun camera --raw')
    generated=_camera_raw_generated_outputs(layout['raw'])
    if generated!=outputs:
        raise ValueError('camera raw products changed during validation; rerun camera --raw')
    record=dict(fields,outputs=generated)
    journal=_camera_raw_read_journal(layout,identity)
    if claim['hit']:
        if journal is not None or record!=claim['record'] or _camera_raw_read_success(layout,identity,fields)!=claim['record']:
            raise ValueError('camera raw success or claim changed during validation; rerun camera --raw')
        return
    if journal is None:
        raise ValueError('camera raw dirty claim vanished before success; preserve raw and rerun camera --raw')
    _camera_raw_publish(layout,'receipt',record)
    layout['journal'].unlink()


def _refuse_dirty_camera_raw(output):
    """Raw-reader boundary: refuse an active or malformed camera raw dirty claim before RAW_BINDING is read.
    Absent raw state keeps the legacy image route. A success receipt is never an image admission."""
    state=Path(output)/RAW_STATE_DIR
    if not os.path.lexists(state):
        return
    if state.is_symlink() or getattr(state,'is_junction',lambda:False)() or not state.is_dir():
        raise ValueError('camera raw state is not a plain directory; preserve it and rerun camera --raw')
    if os.path.lexists(state/RAW_STATE_FILES['journal']):
        raise ValueError('camera raw has an active or malformed dirty generation claim; its RAW_BINDING is not consumed until camera --raw completes')


def prepare_raw(root,output,run,shadow_observer=False,demo_timing=False,shadow_fix=False,pre_background=False,actor_palette=False,cpu625=False,minimum_host=False,npc665=False,backpack621=False,quiet_talon_trot=False,talon_trot_toggle=False,first_person_aim=False,flap_flip_landing=False,codegen_fp=None):
    assert type(flap_flip_landing) is bool and (not flap_flip_landing or first_person_aim), 'Landing image qualified for the current player composition'
    # P4b: the BK pipeline is the only camera composition. L06b-5: BK labels the split player itself (bk_pipeline.c 92224
    # route, attachment base 8), so it selects no secondary owner, and it retires the P04b redirect (no ckpack copy storage).
    assert cpu625 and flap_flip_landing, 'BK pipeline selection'
    # Corrected codegen: BK requires the validated source-owned tool selected by prepare().
    codegen_fp_tool=codegen_fp_generator(root,codegen_fp)
    assert type(quiet_talon_trot) is bool and (not quiet_talon_trot or (backpack621 and minimum_host))
    assert type(talon_trot_toggle) is bool and (not talon_trot_toggle or (backpack621 and minimum_host))
    assert type(backpack621) is bool and (not backpack621 or cpu625), "621 requires existing selected CPU625 transports"
    # F: one predicate (HOST && BK) selects the three complete guest caller providers and retires exactly the three native
    # HOST transports on their originals.
    assert type(minimum_host) is bool
    cutscene_providers=bool(minimum_host)
    cutscene_originals=list(host_owner.CUTSCENE_FORCE)
    assert [f for f,_,_ in host_hooks.HOOKS]==cutscene_originals, 'F: the three HOST transports sit on exactly the provider originals'
    # The parent is the base raw condition and its receipt; parent.parent/'raw' is the base raw (prepare_baseline_raw.RAW).
    parent=root/prepare_baseline_raw.CONFIG
    parent_receipt=json.loads((parent.parent/'raw-receipt.json').read_text())
    for name,digest in parent_receipt['outputs'].items():
        assert sha(parent.parent/'raw'/name)==digest, ('current helper raw input',name)
    # B2-17: the parent output map is the complete current parent raw membership, not a chosen subset. Every true
    # source/upstream input is hashed before it is read below, then hashed again after generation and validation.
    parent_outputs=_camera_parent_outputs(parent.parent/'raw',parent_receipt)
    raw_inputs=_camera_raw_sources(root,codegen_fp_tool,parent,parent_outputs)
    before=accepted.bodies(root/'build/windows-dev/baseline/raw')
    rows=roster(root);contract=json.loads((root/SOURCE/'camera_hook_contract.json').read_text());branch=contract['branches']['hook']
    functions=list(dict.fromkeys(held.GENERATED_FUNCTIONS+branch['providers']));omitted=list(dict.fromkeys(held.FUNCTIONS[3:]+branch['omissions']))
    if actor_palette:functions.append(FEATHER_LEAF_PATCH);omitted.append(FEATHER_LEAF_PATCH)
    if minimum_host:functions += [host_owner.PROJECTION]+host_owner.MUSIC_BODIES;omitted += [host_owner.PROJECTION]+host_owner.MUSIC_BODIES
    if backpack621:functions.append(rate_owner.BODY);omitted.append(rate_owner.BODY)
    if quiet_talon_trot:functions.append(quiet_owner.BODY);omitted.append(quiet_owner.BODY)
    if talon_trot_toggle:functions+=trot_owner.BODIES;omitted+=trot_owner.BODIES
    assert type(first_person_aim) is bool and (not first_person_aim or (talon_trot_toggle and minimum_host))
    # FPS: BODIES include the core2 player update func_800991B0. Like every FPS body its original raw row is
    # omitted (ignored); the guest replacement owns it and calls the capture provider itself.
    if first_person_aim:functions+=modern_owner.BODIES;omitted+=modern_owner.BODIES
    if flap_flip_landing:functions.append(flip_owner.BODY);omitted.append(flip_owner.BODY)
    # E/O21: the three whole PRE bodies replace their originals on every PRE route.
    if pre_background:functions+=PRE_BODIES;omitted+=PRE_BODIES
    # O22: the two whole demo bodies replace their originals whenever demo is selected.
    if demo_timing:functions+=DEMO_BODIES;omitted+=DEMO_BODIES
    # Link-interposed originals keep their raw rows: never omitted, whichever owner selected them above.
    omitted=[name for name in omitted if name not in CONVERGED]
    assert set(held.GENERATED_FUNCTIONS)<=set(functions) and len(set(omitted))==len(omitted)
    assert 'func_800DE498' not in omitted
    config=toml.loads(parent.read_text());patches=config['patches'];hooks=patches['hook']
    # The base raw condition is also the parent of `before`, so an interposed original it ignored would be missing from
    # the base raw too. Its unignored state belongs to baseline_raw_condition.toml; it is checked here, never filtered.
    ignored_interposed=sorted(CONVERGED&set(patches['ignored']))
    assert not ignored_interposed, ('interposed originals are not ignored by the base raw condition',ignored_interposed)
    # O22: with demo selected the original func_800151BC has no raw row. Its three inherited base-raw rows (first-sync
    # entry and promotion, 0x800153CC yield refusal) are proven exactly, then removed. The whole guest body keeps
    # entry/promotion services only; its yield loop calls the runtime directly. func_8001608C has no inherited row.
    if demo_timing:
        inherited_sync=sorted((h.get('before_vram') or 0,h['text']) for h in hooks if h['func'] in DEMO_BODIES)
        assert all(h['func']=='func_800151BC' for h in hooks if h['func'] in DEMO_BODIES) and \
            inherited_sync==sorted((pc or 0,text) for pc,text in DEMO_INHERITED_SYNC_ROWS), ('O22: exact inherited func_800151BC rows',inherited_sync)
        hooks[:]=[h for h in hooks if h['func'] not in DEMO_BODIES]
    edits=patches.get('instruction',[])
    allocation=[e for e in edits if e.get('func')=='func_8001A3A0']
    assert not allocation, 'the base condition carries no func_8001A3A0 allocation edit'
    patches['instruction']=[e for e in edits if e not in allocation]
    # L08b: the BK raw keeps the original Honey body; the base parent never ignores it.
    honey=accepted.BRIDGE_FUNCTIONS[1]
    assert BK_RAW_ONLY_PROVIDERS=={honey}, 'L08b raw-only provider is the accepted Honey body'
    assert honey in functions and honey in omitted and honey not in patches['ignored']
    functions.remove(honey);omitted.remove(honey)
    replaced_bodies=set(omitted)|CONVERGED
    assert not any(e.get('func') in replaced_bodies for kind in ('hook','instruction') for e in patches.get(kind,[])), 'omitted or interposed camera body already has hook/instruction'
    # E: in every BK selection the guest A7840/A73F4 frame operation calls its typed observation imports itself. The maintained raw
    # condition, which is the camera parent, carries no A7840 row (B4-adapters raw-arms: the startup observers A78B0/A78E8 and the begin A7888
    # were camera-OFF providers and are retired with their native bodies), and no native camera begin/end is installed; both originals
    # stay ordinary raw rows.
    frame_originals=('func_800A7840','func_800A73F4')
    assert not set(frame_originals)&(set(omitted)|set(patches['ignored'])), 'E: original A7840/A73F4 omitted/ignored'
    assert not [h for h in hooks if h['func']=='func_800A7840'], 'E: the parent carries an A7840 hook row (stale parent raw: regenerate it)'
    # G: in every BK selection the guest known overlay callers own the defrag move route and the ovl_unload policy
    # through their typed native imports. The two inherited defrag rows (81CC0 boundary arm, 81CF0 move return) and the
    # two inherited ovl_unload rows (819E4 entry refusal, 81A74 prefree) are proven exactly, then removed. All replaced
    # originals stay ordinary, present, unignored raw rows; every other inherited row is retained.
    overlay_originals=tuple(overlay_owner.REPLACEMENTS)
    # G5+CTX S1: the three restored originals (AGE, bulk, forced) run raw again: present, unignored, unhooked ordinary
    # raw rows (also refused below at the native hook/instruction, presence/unchanged and ordinary-row checks).
    overlay_restored=tuple(overlay_owner.RESTORED_ORIGINALS)
    assert not set(overlay_restored)&set(overlay_originals), 'G5+CTX: a restored original is also a replacement'
    defrag_hooks=[(0x80081CC0,'baseline_overlay_boundary_refusal(rdram, ctx, 0x80081CC0);'),(0x80081CF0,'baseline_overlay_move_returned(rdram, ctx);')]
    unload_hooks=list(overlay_owner.RETIRED_UNLOAD_ROWS)
    assert not (set(overlay_originals)|set(overlay_restored))&(set(omitted)|set(patches['ignored'])), 'G: replaced or restored overlay caller omitted/ignored'
    assert not set(overlay_restored)&set(functions), 'G5+CTX: restored original is a camera-provided body'
    inherited_defrag=sorted((h.get('before_vram'),h['text']) for h in hooks if h['func']=='defragment_overlays')
    assert inherited_defrag==defrag_hooks, ('G: exact inherited defrag rows',inherited_defrag)
    inherited_unload=sorted((h.get('before_vram'),h['text']) for h in hooks if h['func']==overlay_owner.UNLOAD)
    assert inherited_unload==unload_hooks, ('G: exact inherited ovl_unload rows',inherited_unload)
    hooks[:]=[h for h in hooks if h['func'] not in ('defragment_overlays',overlay_owner.UNLOAD)]
    # G24: the maintained raw condition carries no func_80012214 first-overlay witness row (B4-adapters raw-arms: the Retained0 observer is
    # retired with its native body); the original stays an ordinary raw row.
    first_overlay_func = 'func_80012214'
    first_overlay_pc = 0x80012398
    first_overlay_observer = 'baseline_first_overlay_returned'
    omitted_or_ignored = set(omitted) | set(patches['ignored'])
    assert first_overlay_func not in omitted_or_ignored, 'G24: first-overlay original omitted/ignored'
    assert not [h for h in hooks if (h['func'] == first_overlay_func and h.get('before_vram') == first_overlay_pc)
                or first_overlay_observer in h['text']], 'G24: the parent carries a first-overlay witness row (stale parent raw: regenerate it)'
    # Model: selected BK installs no DE498 hook or instruction of any family. The guest model operation replaces
    # that frame (its root/graph/skin/projection calls are lexical), so the original DE498 stays an ordinary,
    # present, unignored raw row equal to its baseline reference. The legacy DEFB0 camera ignore carrier stays
    # absent (checked below).
    de498_carrier='baseline_camera_de498_ignore'
    assert 'func_800DE498' not in patches['ignored'], 'Model: original DE498 ignored'
    # O25: the shadow-observer raw hooks (branch, end, pre-slot, feather-stable begin/end and the DE498 witnesses) are
    # retired with their native bodies. shadow_observer stays a recorded selection field and is always false, so the
    # receipt fields (shadow_hook_pcs, bk_retired_shadow_observations, bk_retired_de498_hook_pcs) keep their values;
    # SHADOW_BK_RETIRED_OBSERVATIONS stays as frozen history.
    assert not shadow_observer, 'O25: the shadow-observer raw hooks are retired'
    shadow_hooks=[]
    retired_de498_observations=(0x800DEFA0,0x800DEFE0)
    cpu_call='baseline_actor_cpu_root_begin(rdram, ctx);'
    # B4: the row DEFA0/entry3/PC[8] transports (actor CPU-root, CPU625, NPC665, secondary) are never installed.
    shadow_fix_hooks=[('func_800A6B24',0x800A6CF0,'baseline_shadow_source_local'),('func_800A6B24',0x800A6D60,'baseline_shadow_source_fallback'),
                      ('func_800A6250',0x800A6664,'baseline_shadow_prepare'),
                      # After the A6664 DE448 call/A6668 delay slot, before the optional backpack DE448 at A66BC.
                      # Raw has no coefficient selection; the thunk is a no-op unless TOOIE_SHADOW_MV.
                      ('func_800A6250',0x800A666C,'baseline_shadow_mv_end'),('func_800A6250',0x800A69D4,'baseline_shadow_fullframe'),
                      ('func_800A5EC4',0x800A5F84,'baseline_shadow_mode_begin'),('func_800A5EC4',0x800A6180,'baseline_shadow_mode_end'),
                      ('func_800A6250',0x800A69DC,'baseline_shadow_complete')]
    assert len(shadow_fix_hooks)==8 and {h[2] for h in shadow_fix_hooks}==SHADOW_BK_RETIRED_HOOKS, 'Shadow-fix: the eight non-BK rows'
    shadow_fix_hooks=[h for h in shadow_fix_hooks if h[2] not in SHADOW_BK_RETIRED_HOOKS]
    assert shadow_fix_hooks==[], 'Shadow producer: no shadow-fix transport row remains under BK'
    if shadow_fix:
        for func,pc,name in shadow_fix_hooks:
            existing=[h for h in hooks if h['func']==func and h.get('before_vram')==pc];assert len(existing)<=1
            if existing:existing[0]['text']=name+'(rdram, ctx);\n    '+existing[0]['text']
            else:hooks.append(dict(func=func,before_vram=pc,text=name+'(rdram, ctx);'))
    # E/O21: no route installs a PRE transport row. The whole guest bodies (PRE_BODIES) own the scope; the four
    # PRE_RETIRED_HOOKS rows are history and stay absent from every selected raw body (checked below).
    # O22: no route installs a demo transport row. The whole guest bodies (DEMO_BODIES) own the record and the wait; the
    # four DEMO_RETIRED_HOOKS rows are history and stay absent from every selected raw body (checked below).
    bk_graph_hooks.add_hooks(hooks,True)
    # Shadow producer: no route installs a BK shadow producer/light row; bk_shadow_attach_hooks.RETIRED_HOOKS is history only.
    host_hooks.add_hooks(hooks,minimum_host,cutscene_providers)
    # E-C6: no route installs an F4 audio-trace row; sound_trace_hooks.RETIRED_HOOKS is history, verified absent below.
    # FPS: the guest func_800991B0 replaced the 0x80099220 capture hook and its native thunk. After every owner has
    # added its rows, no hook or instruction edit may target any guest FPS body.
    if first_person_aim:
        fps_rows=[e for kind in ('hook','instruction') for e in patches.get(kind,[]) if e.get('func') in modern_owner.BODIES]
        assert not fps_rows, ('FPS: native hook/instruction on a guest FPS body',fps_rows)
    # Transition C, D and every selected generic catalogue force owner: the replaced originals keep ordinary selected
    # rows. They are never omitted or ignored and carry no native hooks (fade witnesses and the 32-row menu hook family
    # retired). A generic owner is selected by its row's presence predicate under the raw-side booleans this stage
    # records and the image re-checks (selected_force); an unselected one leaves its original an ordinary raw row with no
    # force intent. Every selected generic force name must be an existing original raw row: force intent replaces an
    # original and never introduces a new function (independent of the object's section placement).
    raw_side=dict(TOOIE_BASELINE_HOST=minimum_host,TOOIE_ACTOR_PALETTE=actor_palette,TOOIE_PRE_BACKGROUND=pre_background,TOOIE_BK_PIPELINE=True)
    generic_force=[n for unit_id,names in selected_force(raw_side).items() if unit_id in guest_build_inputs.GENERIC_UNITS for n in names]
    assert all(n in before for n in generic_force), ('Generic force intent names an existing original raw row',sorted(set(generic_force)-set(before)))
    replaced=TRANSITION_REPLACEMENTS+menu_owner.REPLACEMENTS+generic_force
    assert not set(replaced)&(set(omitted)|set(patches['ignored'])), 'Transition C/D original omitted/ignored'
    assert not any(h['func'] in replaced for h in hooks), 'Transition C/D: native hook on a replaced original'
    assert not any(e.get('func') in frame_originals for kind in ('hook','instruction') for e in patches.get(kind,[])), 'E: native hook/instruction on original A7840/A73F4'
    # E/O21: no hook or instruction edit of any family targets a whole PRE body's omitted original.
    if pre_background:assert not any(e.get('func') in PRE_BODIES for kind in ('hook','instruction') for e in patches.get(kind,[])), 'E/O21: native hook/instruction on a whole PRE body original'
    # O22: likewise for the two whole demo bodies' omitted originals.
    if demo_timing:assert not any(e.get('func') in DEMO_BODIES for kind in ('hook','instruction') for e in patches.get(kind,[])), 'O22: native hook/instruction on a whole demo body original'
    # Shadow producer: the nine replaced originals keep ordinary selected rows; selected BK installs no hook or instruction
    # on any of them.
    shadow_originals=set(model_owner.SHADOW_REPLACEMENTS)
    assert not shadow_originals&(set(omitted)|set(patches['ignored'])), 'Shadow producer: original omitted/ignored'
    assert not any(h['func'] in shadow_originals for h in hooks), 'Shadow producer: native hook on a replaced original'
    assert not any(e.get('func') in shadow_originals for kind in ('hook','instruction') for e in patches.get(kind,[])), 'Shadow producer: native hook/instruction on a replaced original'
    assert not any(e.get('func')=='func_800DE498' for kind in ('hook','instruction') for e in patches.get(kind,[])), 'Model: native hook/instruction on original DE498'
    # Model geometry: the five replaced graph originals keep ordinary raw rows (never omitted, ignored or camera-defined);
    # on the BK route no native hook or instruction edit touches them (the thirteen graph rows retired).
    assert not set(model_owner.GEOMETRY_REPLACEMENTS)&(set(omitted)|set(patches['ignored'])|set(functions)), 'Model geometry: graph original omitted/ignored'
    assert not any(e.get('func') in model_owner.GEOMETRY_REPLACEMENTS for kind in ('hook','instruction') for e in patches.get(kind,[])), 'Model geometry: native hook/instruction on a replaced graph original'
    # Model sort: the three sorted-branch originals keep ordinary raw rows (never omitted, ignored or camera-defined). No
    # route installs a hook or instruction edit on them; on BK the guest model_sort providers own selected execution.
    assert not set(model_owner.SORT_REPLACEMENTS)&(set(omitted)|set(patches['ignored'])|set(functions)), 'Model sort: sorted-branch original omitted/ignored'
    assert not any(e.get('func') in model_owner.SORT_REPLACEMENTS for kind in ('hook','instruction') for e in patches.get(kind,[])), 'Model sort: native hook/instruction on a sorted-branch original'
    # Model cull/LOD: the eight graph LOD and box/sphere cull originals keep ordinary raw rows (never omitted, ignored or
    # camera-defined). No route installs a hook or instruction edit on them: their six predicate and three LOD rows are
    # retired history (bk_pipeline_hooks.RETIRED_CULL_HOOKS); on BK the guest model_cull_lod providers own selected execution.
    assert not set(model_owner.CULL_REPLACEMENTS)&(set(omitted)|set(patches['ignored'])|set(functions)), 'Model cull/LOD: original omitted/ignored'
    assert not any(e.get('func') in model_owner.CULL_REPLACEMENTS for kind in ('hook','instruction') for e in patches.get(kind,[])), 'Model cull/LOD: native hook/instruction on a replaced original'
    # Model player: the six player model draw and resource-tier originals keep ordinary raw rows (never omitted, ignored or
    # camera-defined). No route installs a hook or instruction edit on them: their four player resource-tier and two
    # attachment rows are retired history (bk_pipeline_hooks.RETIRED_PLAYER_HOOKS and RETIRED_ATTACHMENT_HOOKS); on BK the
    # guest player_model_patches providers own selected execution.
    player_originals = set(model_owner.PLAYER_REPLACEMENTS)
    player_omitted = player_originals & (set(omitted) | set(patches['ignored']) | set(functions))
    assert not player_omitted, ('Model player: original omitted/ignored', sorted(player_omitted))
    player_edits = [
        e for kind in ('hook', 'instruction') for e in patches.get(kind, [])
        if e.get('func') in player_originals
    ]
    assert not player_edits, ('Model player: native hook/instruction on a replaced original', player_edits)
    assert not any(e.get('func') in overlay_originals+overlay_restored for kind in ('hook','instruction') for e in patches.get(kind,[])), 'G: native hook/instruction on a replaced or G5+CTX restored overlay caller'
    first_overlay_reinstalled = any(
        (h['func'] == first_overlay_func and h.get('before_vram') == first_overlay_pc)
        or first_overlay_observer in h['text']
        for h in hooks
    )
    assert not first_overlay_reinstalled, 'G24: first-overlay witness reinstalled'
    # F: the three cutscene originals keep ordinary raw rows (never omitted, ignored or camera-defined); on the provider
    # route no native hook or instruction edit touches them.
    assert not set(cutscene_originals)&(set(omitted)|set(patches['ignored'])|set(functions)), 'F: cutscene original omitted/ignored'
    if cutscene_providers:assert not any(e.get('func') in cutscene_originals for kind in ('hook','instruction') for e in patches.get(kind,[])), 'F: native hook/instruction on a replaced cutscene original'
    for name in omitted:
        assert name in before
        if name not in patches['ignored']:patches['ignored'].append(name)
    # 1A3A0 is a candidate C owner: never apply the accepted raw allocation edits.
    assert not any(e.get('vram') in (0x8001A3BC,0x8001A3CC) for e in patches.get('instruction',[]))
    destination=output/'raw';existing=destination.exists()
    config['input']['output_func_path']=str(destination);serialized=toml.dumps(config);config_path=output/'raw.toml'
    # B2-17: bind the exact serialized config, the effective selection and every true input, then validate custody and
    # previous ownership. On a miss, publish the dirty claim and retire success before any raw/config mutation. Only the
    # exact N64Recomp raw command below is skipped on a hit. Every validator after it still runs.
    data=serialized.encode('utf-8')
    # B2-17a: the exact supported grouped-entrypoint naming mode is checked explicitly before any ownership mutation.
    _camera_raw_mode(config)
    raw_layout,raw_identity=_camera_raw_layout(root,output,destination,config_path)
    raw_selection=dict(shadow_observer=shadow_observer,demo_timing=demo_timing,shadow_fix=shadow_fix,pre_background=pre_background,actor_palette=actor_palette,cpu625=cpu625,minimum_host=minimum_host,npc665=npc665,backpack621=backpack621,quiet_talon_trot=quiet_talon_trot,talon_trot_toggle=talon_trot_toggle,first_person_aim=first_person_aim,flap_flip_landing=flap_flip_landing,ckpack_copy_storage=False,bk_pipeline=True,player_secondary=False,cutscene_providers=cutscene_providers)
    raw_fields=_camera_raw_fields(raw_layout,raw_identity,raw_inputs,config,config_path,data,codegen_fp_tool,codegen_fp,raw_selection,parent_outputs)
    # B2-17a: one-time legacy ownership must match this producer's current identity. The facts are computed only if the
    # legacy path is reached, from inputs already observed above, and they are never a freshness requirement for new-schema state.
    raw_claim=_camera_raw_claim(raw_layout,raw_identity,raw_fields,data,lambda:_camera_raw_legacy_owner(
        raw_layout,raw_selection,destination,data,
        dict(parent_sha256=raw_inputs[str(parent.resolve())],
             original_raw={p.name:sha(p) for p in (root/BASE_RAW).iterdir() if p.is_file()},
             original_body_count=len(before),definitions=list(functions),omitted=list(omitted),
             contract_sha256=raw_inputs[str((root/SOURCE/'camera_hook_contract.json').resolve())],
             roster_sha256=raw_inputs[str((root/SOURCE/'camera_roster.json').resolve())]),
        codegen_fp))
    if not raw_claim['hit']:
        destination.mkdir(exist_ok=True)
        _camera_raw_write_config(raw_layout,data);run([codegen_fp_tool,config_path],'raw-codegen.log')
    actual_after=accepted.bodies(destination)
    after = bk_graph_hooks.strip_and_verify(dict(actual_after), True)
    # Model sort: each of the three original raw rows equals its clean parent with all six DE2A4 calls, including the
    # twelve formerly NOP-edited both-child JALs, and no selected raw body calls a retired native sort wrapper (frozen
    # retirement inventory: prepare_bk_model.SORT_RETIRED).
    sort_raw=model_owner.sort_raw_evidence(before,actual_after)
    # Model cull/LOD: each of the eight original raw rows equals its clean parent and keeps every original predicate/distance
    # call of its retired seams; no selected raw body calls a retired native bbox/LOD wrapper (frozen inventory:
    # bk_pipeline_hooks.RETIRED_CULL_HOOKS).
    cull_raw=model_owner.cull_raw_evidence(before,actual_after,bk_pipeline_hooks.RETIRED_CULL_HOOKS)
    # Model player (every route, OFF included): each of the six original raw rows equals its clean baseline parent, each
    # retired seam PC is still an original instruction there with the original JAL the owner now follows lexically, and no
    # selected raw body calls a retired player/attachment wrapper (frozen inventory: bk_pipeline_hooks.RETIRED_PLAYER_HOOKS
    # then RETIRED_ATTACHMENT_HOOKS).
    retired_player_rows = (list(bk_pipeline_hooks.RETIRED_PLAYER_HOOKS)
                           + list(bk_pipeline_hooks.RETIRED_ATTACHMENT_HOOKS))
    player_raw = model_owner.player_raw_evidence(before, actual_after, retired_player_rows, True)
    # Shadow producer (every route, OFF included): on the BK route each of the nine original raw rows equals its clean
    # parent; every retired seam PC is still an original instruction there, the A66C4 join label, the single allocator
    # return epilogue and the entry lifetime seams are present, and no selected raw body calls one of the sixteen retired
    # transports (frozen inventory: bk_shadow_attach_hooks.RETIRED_HOOKS). Nothing is installed, so nothing is stripped.
    shadow_raw = model_owner.shadow_raw_evidence(before, actual_after, bk_shadow_attach_hooks.RETIRED_HOOKS, True)
    after = host_hooks.strip_and_verify(after, minimum_host, cutscene_providers)
    sound_trace_hooks.verify_absent(after, actual_after)
    # P4b: no route installs a CPU625, NPC665, secondary or ckcopy row; the exact changed-owner audit below proves every
    # raw row they targeted equal to its reference.
    # bk_pipeline_hooks installs no row on any route: its origin/model, cull/LOD, player and attachment records are retired
    # history only, and each stays absent from every selected raw row.
    retired_pipeline_rows = (list(bk_pipeline_hooks.RETIRED_HOOKS) + list(bk_pipeline_hooks.RETIRED_CULL_HOOKS)
                             + retired_player_rows)
    for func, pc, name in retired_pipeline_rows:
        retired_call = '    ' + name + '(rdram, ctx);\n'
        assert retired_call not in after.get(func, ''), ('retired pipeline row', func, hex(pc))
    assert set(before)-set(after)==set(omitted) and not set(after)-set(before)
    assert all(n in after and after[n]==before[n] for n in replaced), 'Transition C/D and selected generic force: the replaced original raw bodies stay present and unchanged'
    if cutscene_providers:
        assert all(n in before and 'baseline_cutscene_' not in before[n] for n in cutscene_originals), 'F: clean parent cutscene raw rows'
        assert all(n in actual_after and actual_after[n]==before[n] and after[n]==before[n] for n in cutscene_originals), 'F: the three cutscene original raw rows stay present and equal their clean parent'
    # Comparison reference. before[A7840] is baseline/raw, whose maintained condition carries no startup observer (B4-adapters raw-arms), so E
    # compares its clean A7840 directly. A73F4 compares directly.
    reference=dict(before)
    frame_reference=before['func_800A7840']
    assert all(n in after for n in frame_originals), 'E: original A7840/A73F4 raw rows present'
    assert after['func_800A7840']==frame_reference, 'E: clean A7840 equals its baseline raw row'
    assert after['func_800A73F4']==before['func_800A73F4'], 'E: A73F4 original raw row unchanged'
    # G: before[defragment_overlays] is baseline/raw, which carries the two inherited defrag calls, so the clean
    # original compares only after their exact declared inverse (one call directly before each qualified PC). The
    # other three replaced originals compare directly. This proves the retirement, not unchanged hooked bytes.
    defrag_reference=before['defragment_overlays']
    for pc,text in defrag_hooks:
        call='    '+text+'\n'
        assert defrag_reference.count(call)==1 and call+'    // 0x%08X:'%pc in defrag_reference,('defrag reference hook',hex(pc))
        defrag_reference=defrag_reference.replace(call,'')
    reference['defragment_overlays']=defrag_reference
    # G11: before[ovl_unload] is baseline/raw, which carries the two inherited unload calls (entry refusal, prefree), so
    # the clean original compares only after their exact declared inverse (one call directly before each qualified PC).
    unload_reference=before[overlay_owner.UNLOAD]
    for pc,text in unload_hooks:
        call='    '+text+'\n'
        assert unload_reference.count(call)==1 and call+'    // 0x%08X:'%pc in unload_reference,('ovl_unload reference hook',hex(pc))
        unload_reference=unload_reference.replace(call,'')
    reference[overlay_owner.UNLOAD]=unload_reference
    # An interposed demo original keeps its raw row, but the demo selection removed its inherited first-sync rows above,
    # so the clean original compares only after their exact declared inverse (one call directly before each qualified PC).
    if demo_timing:
        for name in sorted(CONVERGED&set(DEMO_BODIES)):
            demo_reference=before[name]
            if name=='func_800151BC':
                for pc,text in DEMO_INHERITED_SYNC_ROWS:
                    call='    '+text+'\n'
                    assert demo_reference.count(call)==1, ('demo reference hook',text)
                    if pc is not None:
                        assert call+'    // 0x%08X:'%pc in demo_reference, ('demo reference hook position',hex(pc))
                    demo_reference=demo_reference.replace(call,'')
            reference[name]=demo_reference
    assert all(n in after for n in overlay_originals), 'G: every replaced overlay-caller raw row is present'
    assert all(n in after and n in before and after[n]==before[n] for n in overlay_restored), 'G5+CTX: every restored original raw row is present and unchanged'
    assert after['defragment_overlays']==defrag_reference, 'G: clean defrag equals its reference after the declared inverse'
    assert after[overlay_owner.UNLOAD]==unload_reference, 'G: clean ovl_unload equals its reference after the declared inverse'
    assert all(after[n]==before[n] for n in overlay_originals if n not in ('defragment_overlays',overlay_owner.UNLOAD)), 'G: every other replaced overlay-caller raw row is unchanged'
    # G13 removes the selected legacy prefree symbol: no selected raw body may still call it.
    assert not any(re.search(r'\bbaseline_alternate_before_free\s*\(',b) for b in actual_after.values()), 'G: selected legacy unload prefree call emitted'
    # G24: before[func_80012214] is baseline/raw, which carries no first-overlay observer (B4-adapters raw-arms), so the clean original compares
    # directly.
    assert first_overlay_func in after and after[first_overlay_func] == before[first_overlay_func], 'G24: clean func_80012214 equals its baseline raw row'

    first_overlay_emitted = any(
        re.search(r'\bbaseline_first_overlay_returned\s*\(', raw_body)
        for raw_body in actual_after.values()
    )
    assert not first_overlay_emitted, 'G24: selected first-overlay observer call emitted'
    overlapping_definitions=(set(functions)-CONVERGED)&set(after)
    missing_interposed=CONVERGED-set(after)
    assert not overlapping_definitions, ('raw/patch definition overlap',sorted(overlapping_definitions))
    assert not missing_interposed, ('interposed originals keep their raw rows',sorted(missing_interposed))
    changed=sorted(n for n in after if after[n]!=reference[n])
    # Expected changed owners come from the source inventories this function selected and filtered above, never from
    # changed itself. Selected BK filters shadow_fix_hooks to empty and drops the A6250/A6B24 optional observations, so
    # those owners are expected only where their rows are actually installed.
    shadow_fix_owners=[func for func,_,_ in shadow_fix_hooks] if shadow_fix else []
    shadow_observer_owners=[func for func,_,_ in shadow_hooks] if shadow_observer else []
    # E/O21 and O22: the PRE and demo originals are omitted (whole guest bodies), so they are never changed raw owners.
    expected_changed=sorted(set(shadow_fix_owners+shadow_observer_owners))
    unexpected_changed=sorted(set(changed)-set(expected_changed))
    missing_changed=sorted(set(expected_changed)-set(changed))
    assert changed==expected_changed,('changed raw owners',changed,'unexpected',unexpected_changed,'missing',missing_changed)
    hook='    baseline_render_construction_begin(rdram, ctx);\n';begin='    baseline_camera_construction_begin(rdram, ctx);\n';end='    baseline_camera_construction_end(rdram, ctx);\n';ignore='    '+de498_carrier+'(rdram, ctx);\n'
    assert 'func_800DE498' in after and 'func_800DE498' in actual_after, 'original DE498 raw row present'
    body=after['func_800A7840'];de=after['func_800DE498']
    assert de.count(ignore)==0
    # R1: E emits none of the lifter's CAMERA_SYNC_EDGES names, so that family stays empty there.
    legacy_camera_sync=('baseline_camera_construction_begin','baseline_camera_construction_end','baseline_camera_de498_ignore')
    assert not any(re.search(r'\b'+n+r'\s*\(',b) for b in actual_after.values() for n in legacy_camera_sync), 'E: legacy camera-sync carrier emitted'
    # Model: no retired DE498/origin witness or selected DE498 carrier/observation is emitted anywhere, and the
    # clean DE498 equals its original baseline reference directly (it has no inherited startup inverse).
    retired_raw_rows = (list(bk_pipeline_hooks.RETIRED_HOOKS) + list(bk_pipeline_hooks.RETIRED_CULL_HOOKS)
                        + list(bk_graph_hooks.RETIRED_HOOKS) + retired_player_rows)
    retired_transports = [n for _, _, n in retired_raw_rows] + ['baseline_shadow_de498', 'baseline_shadow_projection',
                                                                'baseline_actor_model_observer',
                                                                'baseline_actor_cpu_root_begin']
    assert not any(re.search(r'\b'+n+r'\s*\(',b) for b in actual_after.values() for n in retired_transports), 'Model: retired DE498/graph transport emitted'
    assert actual_after['func_800DE498']==before['func_800DE498']==de==reference['func_800DE498'], 'Model: selected DE498 raw row equals its original baseline reference'
    # Model geometry: none of the seven retired graph wrappers is emitted in any selected raw body, and each of the five
    # replaced graph originals equals its clean parent raw row (the parent never carried the thirteen graph rows).
    retired_graph=sorted({n for f,_,n in bk_graph_hooks.RETIRED_HOOKS if f!='func_800DE498'})
    assert len(retired_graph)==7 and not any(re.search(r'\b'+n+r'\s*\(',b) for b in actual_after.values() for n in retired_graph), 'Model geometry: retired graph wrapper emitted'
    assert all(actual_after[n]==before[n]==after[n] for n in model_owner.GEOMETRY_REPLACEMENTS), 'Model geometry: selected graph raw rows equal their clean parent rows'
    # E: no native construction wrapper in the clean original A7840 (exact declared reference above).
    assert body.count(hook)==body.count(begin)==body.count(end)==0 and body==reference['func_800A7840']
    de_original=de
    assert cpu_call not in de
    if shadow_observer or shadow_fix:
        selected_shadow_hooks=(shadow_hooks if shadow_observer else [])+(shadow_fix_hooks if shadow_fix else [])
        for func,pc,name in selected_shadow_hooks:
            call='    '+name+'(rdram, ctx);\n'
            assert after[func].count(call)==1 and re.search(re.escape(call)+r'(?:    baseline_shadow_\w+\(rdram, ctx\);\n)*'+re.escape('    // 0x%08X:'%pc),after[func])
        for func in sorted({f for f,_,_ in selected_shadow_hooks}-{'func_800DE498'}):
            restored=after[func]
            for owner,_,name in selected_shadow_hooks:
                if owner==func:restored=restored.replace('    '+name+'(rdram, ctx);\n','')
            assert restored==before[func]
        de_original=de_original.replace('    baseline_shadow_projection(rdram, ctx);\n','').replace('    baseline_actor_model_observer(rdram, ctx);\n','')
    assert de_original.replace(ignore,'')==before['func_800DE498']
    assert {'_ncpod_entrypoint_12','_ncpod_entrypoint_14'} <= set(after)
    # modern_fps_hook_pcs keeps the record shape and is empty: the guest func_800991B0 retired the capture hook.
    receipt=dict(flap_flip_landing=flap_flip_landing,first_person_aim=first_person_aim,modern_fps_bodies=modern_owner.BODIES if first_person_aim else [],modern_fps_hook_pcs=[],talon_trot_toggle=talon_trot_toggle,quiet_talon_trot=quiet_talon_trot,backpack621=backpack621,condition='BASELINE-CAMERA-DEFAULT-OFF-CANDIDATE',parent_sha256=sha(parent),definitions=functions,omitted=omitted,changed=changed,changed_scope='After exact CPU625/HOST/NPC665 declared-hook inverses; legacy camera changes only',actual_changed=sorted(n for n in actual_after if actual_after[n]!=before[n]),actual_unchanged_body_count=sum(actual_after[n]==before[n] for n in actual_after),original_body_count=len(before),child_body_count=len(after),unchanged_body_count=len(after)-len(changed),npc665=npc665,npc665_hook_pcs=[hex(pc) for _,pc,_ in RETIRED_NPC665_HOOKS] if npc665 else [],npc665_changed=sorted({f for f,_,_ in RETIRED_NPC665_HOOKS}) if npc665 else [],minimum_host=minimum_host,host_hook_functions=[f for f,_,_ in host_hooks.HOOKS] if minimum_host and not cutscene_providers else [],host_hook_pcs=[hex(pc) for _,pc,_ in host_hooks.HOOKS] if minimum_host and not cutscene_providers else [],cpu625=cpu625,cpu625_hook_pcs=[hex(pc) for _,pc,_ in RETIRED_CPU625_HOOKS] if cpu625 else [],cpu625_changed=sorted({f for f,_,_ in RETIRED_CPU625_HOOKS}) if cpu625 else [],actor_palette=actor_palette,demo_timing=demo_timing,demo_hook_pcs=[],shadow_observer=shadow_observer,shadow_hook_pcs=[hex(pc) for _,pc,_ in shadow_hooks] if shadow_observer else [],pre_background=pre_background,pre_hook_pcs=[],shadow_fix=shadow_fix,shadow_fix_hook_pcs=[hex(pc) for _,pc,_ in shadow_fix_hooks] if shadow_fix else [],hook_pcs=[],helper_lookup_contract=branch['helper_lookup'],contract_sha256=sha(root/SOURCE/'camera_hook_contract.json'),allocation_instruction_edits=False,roster_sha256=sha(root/SOURCE/'camera_roster.json'),original_raw={p.name:sha(p) for p in (root/'build/windows-dev/baseline/raw').iterdir() if p.is_file()},outputs={p.name:sha(p) for p in destination.iterdir() if p.is_file()})
    if minimum_host:receipt['music_gain']=True
    # F: the selected provider route and the actual remaining HOST transport hooks (zero on HOST && BK).
    receipt['cutscene_providers']=cutscene_providers
    receipt['cutscene_provider_functions']=cutscene_originals if cutscene_providers else []
    receipt['cutscene_retired_hook_pcs']=[hex(pc) for _,pc,_ in host_hooks.HOOKS] if cutscene_providers else []
    receipt['ckpack_copy_storage']=False;receipt['ckcopy_hook_pcs']=[]
    receipt['player_secondary']=False;receipt['secondary_hook_pcs']=[]
    receipt['bk_pipeline'] = True
    # No route installs a bk_pipeline_hooks row: the four player resource-tier rows retired with the player owners.
    receipt['bk_pipeline_hook_pcs'] = []
    receipt['bk_graph_hook_pcs']=[hex(pc) for _,pc,_ in bk_graph_hooks.HOOKS]
    # Corrected codegen (BK only): the consumed source-owned tool; the image requires this same record.
    codegen_fp_owner.validate_record(root,codegen_fp)
    receipt['codegen_fp']=dict(codegen_fp)
    # Model sort (BK only, automatic): no route installs a sort hook or NOP edit. The nested model_sort unit replaces the
    # three sorted-branch originals, which keep clean ordinary raw rows. The nine former hooks and twelve former both-child
    # NOP edits are recorded exactly from the frozen inventory (prepare_bk_model.SORT_RETIRED).
    receipt['bk_sort_hook_pcs']=[]
    receipt['bk_sort_nop_pcs']=[]
    receipt['model_sort']=True
    receipt['model_sort_replacements']=list(model_owner.SORT_REPLACEMENTS)
    receipt['bk_retired_sort_hooks']=model_owner.sort_retired_hooks()
    receipt['bk_retired_sort_nops']=model_owner.sort_retired_nops()
    receipt['sort_original_raw']=sort_raw
    # Model cull/LOD (BK only, automatic): no route installs a predicate or graph-LOD hook. The nested model_cull_lod unit
    # replaces the eight originals, which keep clean ordinary raw rows with every original predicate/distance call. The nine
    # former rows are recorded exactly from bk_pipeline_hooks.RETIRED_CULL_HOOKS; bk_pipeline_hook_pcs above is empty (the
    # four player resource-tier rows retired with the player owners below).
    receipt['model_cull_lod']=True
    receipt['model_cull_lod_replacements']=list(model_owner.CULL_REPLACEMENTS)
    receipt['bk_retired_cull_hooks']=[dict(func=f,pc=hex(pc),name=n) for f,pc,n in bk_pipeline_hooks.RETIRED_CULL_HOOKS]
    receipt['cull_original_raw']=cull_raw
    # Model player (BK only, automatic): no route installs a player resource-tier or attachment hook. The nested
    # player_model_patches unit replaces the six originals, which keep clean ordinary raw rows (proved above on every route,
    # OFF included). The four player and two attachment rows are recorded from the frozen model inventory, which the raw
    # evidence checked against bk_pipeline_hooks.
    receipt['player_model'] = True
    receipt['player_model_replacements'] = list(model_owner.PLAYER_REPLACEMENTS)
    receipt['bk_attach_hook_pcs'] = []
    receipt['bk_retired_player_hooks'] = model_owner.player_retired_hooks()
    receipt['player_original_raw'] = player_raw
    # The selection fields above still name the composition; these row hooks were not installed.
    receipt['bk_retired_row_transports']=[name for name,selected in (('actor_cpu_root',actor_palette),('cpu625',cpu625),('npc665',npc665),('player_secondary',cpu625 and flap_flip_landing)) if selected]
    # Shadow producer (BK only, automatic): no route installs one of the twelve BK-only producer/light transports. Selected
    # BK also installs none of the four compositor transports. There the nested shadow_producer unit replaces the nine
    # originals, and the raw evidence above proves their raw rows clean against the frozen sixteen-row inventory
    # (bk_shadow_attach_hooks.RETIRED_HOOKS). The sixteen retired rows are recorded here from the model inventory. The three
    # optional observations are retired capabilities; shadow_observer records whether this configuration had selected them
    # (false: no active observation was removed).
    receipt['shadow_producer']=True
    receipt['shadow_producer_replacements']=list(model_owner.SHADOW_REPLACEMENTS)
    receipt['bk_shadow_attach_hook_pcs']=[]
    receipt['bk_retired_shadow_hooks']=model_owner.shadow_retired_hooks()
    receipt['shadow_original_raw']=shadow_raw
    receipt['bk_retired_shadow_observations']=[dict(func=f,pc=hex(pc),name=n,reason=SHADOW_BK_OBSERVATION_REASON,shadow_observer=bool(shadow_observer)) for f,pc,n in SHADOW_BK_RETIRED_OBSERVATIONS]
    receipt['transition_replacements']=list(TRANSITION_REPLACEMENTS)
    receipt['menu_replacements']=list(menu_owner.REPLACEMENTS)
    # G: the automatic BK selection, its retired defrag rows and inverse PCs, and the retained original identities.
    receipt['overlay_callers']=True
    receipt['overlay_replacements']=list(overlay_originals)
    receipt['bk_retired_defrag_hook_pcs']=[hex(pc) for pc,_ in defrag_hooks]
    receipt['defrag_reference_inverse_pcs']=[hex(pc) for pc,_ in defrag_hooks]
    # G11: both inherited ovl_unload rows retired in the BK branch and their declared reference inverse PCs; no selected
    # unload row is retained.
    receipt['bk_retired_unload_hook_pcs']=[hex(pc) for pc,_ in unload_hooks]
    receipt['unload_reference_inverse_pcs']=[hex(pc) for pc,_ in unload_hooks]
    receipt['overlay_retained_unload_hook_pcs']=[]
    # Model: exactly the DE498 and diagnostic origin rows the former BK selection installed and this one retires.
    receipt['bk_retired_de498_hook_pcs']=[hex(pc) for f,pc,_ in bk_pipeline_hooks.RETIRED_HOOKS+bk_graph_hooks.RETIRED_HOOKS if f=='func_800DE498']+[hex(0x800DEFB0)]+([hex(pc) for pc in retired_de498_observations] if shadow_observer else [])
    receipt['bk_retired_origin_witness_hook_pcs']=[hex(pc) for f,pc,_ in bk_pipeline_hooks.RETIRED_HOOKS if f!='func_800DE498']
    # Model geometry (BK only, automatic): the nested model_geometry unit replaces the five graph originals, and exactly
    # the thirteen former graph rows (function, PC, wrapper) are retired; the DE498 history above stays separate.
    receipt['model_geometry']=True
    receipt['model_geometry_replacements']=list(model_owner.GEOMETRY_REPLACEMENTS)
    receipt['bk_retired_graph_hooks']=[dict(func=f,pc=hex(pc),name=n) for f,pc,n in bk_graph_hooks.RETIRED_HOOKS if f!='func_800DE498']
    # E/O21: the three PRE originals are omitted from the raw (whole guest bodies), and no selected raw body calls a
    # retired PRE transport.
    if pre_background:
        pre_raw_rows=set(after)|set(actual_after)
        omitted_pre=set(PRE_BODIES)-CONVERGED
        interposed_pre=set(PRE_BODIES)&CONVERGED
        assert not omitted_pre&pre_raw_rows, 'E/O21: PRE originals omitted from raw'
        assert interposed_pre<=set(after), ('interposed PRE originals keep their raw rows',sorted(interposed_pre-set(after)))
    assert not any(re.search(r'\b'+n+r'\s*\(',b) for b in actual_after.values() for _,_,n in PRE_RETIRED_HOOKS), 'E/O21: retired PRE transport emitted'
    receipt['pre_background_bodies']=list(PRE_BODIES) if pre_background else []
    receipt['pre_retired_hook_pcs']=[hex(pc) for _,pc,_ in PRE_RETIRED_HOOKS] if pre_background else []
    # O22: the two demo originals are omitted from the raw (whole guest bodies). No selected raw body calls a retired
    # demo thunk, and none keeps the three retired first-sync rows of the original func_800151BC.
    if demo_timing:
        demo_raw_rows=set(after)|set(actual_after)
        omitted_demo=set(DEMO_BODIES)-CONVERGED
        interposed_demo=set(DEMO_BODIES)&CONVERGED
        assert not omitted_demo&demo_raw_rows, 'O22: demo originals omitted from raw'
        assert interposed_demo<=set(after), ('interposed demo originals keep their raw rows',sorted(interposed_demo-set(after)))
    retired_demo=[n for _,_,n in DEMO_RETIRED_HOOKS]+(['baseline_first_sync_enter','baseline_first_sync_promotion'] if demo_timing else [])
    assert not any(re.search(r'\b'+n+r'\s*\(',b) for b in actual_after.values() for n in retired_demo), 'O22: retired demo/first-sync transport emitted'
    retired_yield_refusal='baseline_overlay_boundary_refusal(rdram, ctx, 0x800153CC)'
    assert not demo_timing or not any(retired_yield_refusal in b for b in actual_after.values()), 'O22: retired 0x800153CC yield refusal emitted'
    receipt['demo_bodies']=list(DEMO_BODIES) if demo_timing else []
    receipt['demo_retired_hook_pcs']=[hex(pc) for _,pc,_ in DEMO_RETIRED_HOOKS] if demo_timing else []
    receipt['demo_retired_sync_rows']=[hex(pc or 0x800151BC) for pc,_ in DEMO_INHERITED_SYNC_ROWS] if demo_timing else []
    # B2-17: complete semantic success. Check true inputs, config and the complete product roster again, then publish
    # success and clear the claim. The stable return gains only the ordered actual source/upstream dependencies.
    _camera_raw_finish(raw_layout,raw_identity,raw_fields,data,raw_claim,receipt['outputs'])
    receipt['dependencies']=list(raw_fields['dependencies'])
    return receipt

def overlay_id_tokens(path):
    """config/overlay-ids.txt as N64Recomp's read_list_file reads it (`input_file >> entry`): ASCII
    whitespace-separated tokens, so a blank line or stray whitespace cannot shift an overlay ID."""
    return [token.decode('utf-8') for token in Path(path).read_bytes().split()]

def restoration_lines(sections,overlay_ids):
    """L11 generated restoration rows from the same selected.syms rows as the core2 aliases.

    Providers keep their maintained owners' names: prepare_boot_heap.FUNCTIONS (whose boot row is
    boot_osInitialize), the native ROM-PIO provider and the two bsbtrot bodies. Both families' installers are retired:
    every member is link-interposed and keeps its raw row, so both tables are emitted empty and a restored member is
    refused with an explicit raise (not an assert, so python -O cannot disable it). L08b/P4c: the BK raw keeps the
    original Honey body, so the retired BK-off Honey row is never written."""
    def base_row(guard,name,provider):
        # The base restoration installer (camera_restore_base) is retired: a restored base provider would have no
        # native installer, so it is refused, never emitted.
        if name not in CONVERGED:
            raise ValueError(('retired base restoration family has a restored provider',name,guard,provider))
        return []
    def overlay_row(guard,name):
        # The overlay restoration installer is retired: every member of the overlay restoration family
        # (camera_overlay_restored) is link-interposed and keeps its raw row. A restored overlay provider would have no
        # native installer, so it is refused, never emitted.
        if name not in CONVERGED:
            raise ValueError(('retired overlay restoration family has a restored provider',name,guard))
        return []
    boot_initializer,core1_initializer,heap=boot_owner.FUNCTIONS
    trot_overlay=[name for name in trot_owner.BODIES if name not in CORE2_TROT_RESTORED]
    assert len(trot_overlay)==1, trot_overlay
    lines=['#define TOOIE_REGISTRY_GENERATED_RESTORATIONS 1','static CameraAlias camera_base_restored[] = {']
    lines+=base_row(None,boot_initializer,'baseline_boot_patch_registry::'+boot_initializer)
    lines+=base_row(None,core1_initializer,'baseline_boot_patch_registry::'+core1_initializer)
    lines+=base_row('#ifdef BASELINE_ROM_PIO_BRIDGE',ROM_PIO_PROVIDER,'::'+ROM_PIO_PROVIDER)
    lines+=base_row('#if BASELINE_HEAP_PATCH',heap,'baseline_boot_patch_registry::'+heap)
    lines+=['};','static CameraOverlayAlias camera_overlay_restored[] = {']
    # L08b: the BK raw keeps the original Honey body in its own overlay table; no restoration row.
    lines+=overlay_row('#if BASELINE_QUIET_TROT',quiet_owner.BODY)
    lines+=overlay_row('#if BASELINE_TROT_TOGGLE',trot_overlay[0])
    return lines

def registry_row_guards(quiet_talon_trot,talon_trot_toggle):
    """P3: each native guard a generated restoration row carries, mapped to the selection it must equal in the camera
    composition. The image always links over the held Silo prior and the heap prefix (held.GENERATED_FUNCTIONS,
    prepare_boot_heap.FUNCTIONS) and its core1 initializer always bridges ROM PIO (the base raw ignores rom_read_word);
    the bsbtrot rows follow the raw-verified Trot selections. A row under any other guard is refused."""
    assert type(quiet_talon_trot) is bool and type(talon_trot_toggle) is bool, 'Explicit Trot selections'
    return {'#if BASELINE_RENDER_SILO':True,'#ifdef BASELINE_ROM_PIO_BRIDGE':True,'#if BASELINE_HEAP_PATCH':True,
            '#if BASELINE_QUIET_TROT':quiet_talon_trot,'#if BASELINE_TROT_TOGGLE':talon_trot_toggle}

def selected_restoration_rows(lines,guards):
    """P3: provider names, in order, of the generated restoration rows in lines that this selection keeps. Guards are
    single-level; an undeclared, nested or unterminated guard is refused, so no native guard silently drops a row."""
    names,active=[],None
    for line in lines:
        if line.startswith('#if'):
            assert active is None and line in guards, ('undeclared or nested restoration guard',line)
            active=bool(guards[line])
        elif line=='#endif':
            assert active is not None, 'unpaired restoration #endif'
            active=None
        elif line.startswith('    {'):
            row=re.match(r'    \{(?:baseline_boot_patch_registry)?::(\w+),',line)
            assert row, ('restoration row form',line)
            if active is not False:names.append(row[1])
    assert active is None, 'unterminated restoration guard'
    return names

def collapse_empty(lines):
    """Each generated table left with no rows becomes an empty constexpr std::array of the same name and row type."""
    collapsed=[]
    index=0
    while index<len(lines):
        table=re.match(r'static (\w+) (\w+)\[\] = \{$',lines[index])
        table_is_empty=table is not None and index+1<len(lines) and lines[index+1]=='};'
        if table_is_empty:
            row_type=table[1]
            table_name=table[2]
            collapsed.append('static constexpr std::array<%s,0> %s{};'%(row_type,table_name))
            index+=2
        else:
            collapsed.append(lines[index])
            index+=1
    return collapsed

def table_start(lines,name):
    """The index of the one line that opens the named generated table, in its row form or its empty form."""
    opening=re.compile(r'static (?:constexpr std::array<\w+,0> %s\{\};|\w+ %s\[\] = \{)$'%(name,name))
    (start,)=[index for index,line in enumerate(lines) if opening.match(line)]
    return start

# P3-rem: the registry's appended sections after the five shared ones, in image order: the one ordered declaration of the
# layout (the BK image links no CPU625, NPC665 or 621 section). registry_slots derives every slot and the section count
# from it, and write_registry_header proves each emitted overlay-table section against its owner's measured layout.
REGISTRY_ORDER=('demo','shadow','pre','host','text','transition.force','transition.eligibility')
# L1-CODE: ordinary sections that no owner layout header restates. Only the generic manifest loop (write_registry_header
# and camera_registry.hpp) proves them; every other key keeps one CAMERA_LAYOUT_SECTION check.
GENERIC_REGISTRY_KEYS=('text',)
assert set(GENERIC_REGISTRY_KEYS)<=set(REGISTRY_ORDER)
assert [k for k in REGISTRY_ORDER if k.startswith('transition.')]==['transition.'+key for key,_ in TRANSITION_SECTIONS] and \
    not [k for k in REGISTRY_ORDER if k.startswith('menu.')], 'REGISTRY_ORDER names the owners\' sections in order (MENU-text: D takes none)'

def registry_slots(present):
    """P3-rem: the registry slot of every appended section, from REGISTRY_ORDER. Sections 0..4 are the shared ones. An
    absent owner takes no slot, so its key holds the slot it would hold. Returns ({key: slot}, section_count)."""
    assert set(present)==set(REGISTRY_ORDER), ('registry section keys',sorted(set(present)^set(REGISTRY_ORDER)))
    slots,next_slot={},5
    for key in REGISTRY_ORDER:
        slots[key]=next_slot
        next_slot+=int(bool(present[key]))
    return slots,next_slot

def selected_force(selection):
    """PLAN 5.3 supported selection: the selected catalogue force intent {unit: declared force names}, in catalogue order,
    from the catalogue and the raw-side booleans alone (never compiled objects or the link). selection maps each
    guest_build_inputs.RAW_SELECTIONS define to its boolean; a missing, extra or non-boolean one refuses. An owner-module
    force unit is selected with the BK image, F's cutscene providers with HOST (prepare_raw's cutscene_providers); a
    generic force unit by its row's one presence predicate, guest_build_inputs.definitions, which is distinct from the
    -D compile defines its row passes. prepare_raw, the image compile/attribution check, the alias refusal and the
    interposition equality read this one result."""
    assert set(selection)==set(guest_build_inputs.RAW_SELECTIONS) and all(type(value) is bool for value in selection.values()), ('Force selection: exactly the raw-side booleans',sorted(selection))
    intent={}
    for unit_id,unit in guest_build_inputs.UNITS.items():
        if not unit.force_definitions:
            continue
        if unit_id in guest_build_inputs.GENERIC_UNITS:
            selected=bool(guest_build_inputs.definitions(unit_id,selection))
        else:
            selected=unit_id!=guest_build_inputs.CUTSCENE_PATCHES_UNIT or selection['TOOIE_BASELINE_HOST']
        if selected:
            intent[unit_id]=tuple(unit.force_definitions)
    return intent

def force_groups(force,groups):
    """P3-rem: the shared force section's replacements by owner. groups is (owner, declared, measured) for every selected
    force owner, in any order: declared is the unit's guest_build_inputs force_definitions (the one intent), measured the
    names the same-link attribution homes in that unit's contribution (prepare_image), in address order. Each owner's
    measured names must be exactly its declaration and one consecutive segment of the section's names; together the
    owners hold every section name exactly once. Position, count and owner order are read from the link, never declared.
    Returns [(owner, first, count)] in section order."""
    force=list(force)
    assert len(set(force))==len(force), 'P3-rem: a shared force replacement is linked twice'
    result,claimed=[],set()
    for owner,declared,measured in groups:
        measured=list(measured)
        assert len(set(measured))==len(measured) and sorted(measured)==sorted(declared), ('P3-rem: force owner replacements equal their declaration',owner)
        assert not claimed&set(measured), ('P3-rem: a replacement has two declared owners',owner)
        claimed|=set(measured)
        if not measured:
            continue
        assert measured[0] in force, ('P3-rem: a declared replacement the section lacks',owner)
        at=force.index(measured[0])
        assert force[at:at+len(measured)]==measured, ('P3-rem: force owner replacements are one segment in link order',owner)
        result.append((owner,at,len(measured)))
    assert claimed==set(force), ('P3-rem: every shared force replacement has exactly one declared owner',sorted(claimed^set(force)))
    return sorted(result,key=lambda row:row[1])

def section_manifest(tuples,members,expected_rows,labels):
    """P3-rem: the manifest rows of every registry section, in slot order. tuples are the (rom, ram, size, index, funcs,
    relocs) of the overlay table N64Recomp emitted, members the provider names each holds, expected_rows the generated
    (name, slot) providers. Every section holds exactly the providers the generated table assigns its slot, by name,
    so its count follows. labels name the sections for registration diagnostics."""
    assert len(tuples)==len(members)==len(labels), ('P3-rem: one label and member list per section',len(tuples),len(members),len(labels))
    for slot,(row,names) in enumerate(zip(tuples,members)):
        expected=sorted(name for name,section in expected_rows if section==slot)
        assert list(names)==expected and row[4]==len(expected), ('P3-rem: section holds exactly its generated slot providers',labels[slot])
    return ['    {"%s",%s},'%(label,','.join('0x%Xu'%value for value in row)) for label,row in zip(labels,tuples)]

def force_extent_rows(force,groups,expected_rows,force_slot,spans):
    """P3-rem: camera_force_extents rows {owner, first, count, ram, bytes}: first indexes camera_expected_patches, where each
    owner's replacements must be consecutive rows of the shared force slot, in link order; ram/bytes are the owner's
    same-link contribution span (its .recomp_force_patch map rows, prepare_image), which registration checks every
    provider against."""
    index={name:position for position,(name,_) in enumerate(expected_rows)}
    rows=[]
    for owner,at,count in groups:
        if not count:continue
        positions=[index[name] for name in force[at:at+count]]
        assert positions==list(range(positions[0],positions[0]+count)), ('P3-rem: force owner rows are consecutive in the generated table',owner)
        assert all(expected_rows[position][1]==force_slot for position in positions), ('P3-rem: force owner rows hold the shared force slot',owner)
        assert owner in spans and spans[owner][1]>0, ('P3-rem: force owner has its measured contribution span',owner)
        rows.append('    {"%s",%du,%du,0x%Xu,%du},'%(owner,positions[0],count,spans[owner][0],spans[owner][1]))
    return rows

def write_registry_header(root,output,actor_palette,demo,shadow,pre,host=None,quiet_talon_trot=False,talon_trot_toggle=False,trot=None,modern_fps=None,flap_flip_landing=False,bk=None,npc_selected=None,backpack_selected=None,cpu_selected=None,transition=None,menu=None,graphics=None,overlay_callers=None,bk_model=None,cutscene=None,omitted=None,text=None):
    # P4c: the header has only the BK form. bk is the linked BK record; the BK image links no CPU625, NPC665 or 621
    # section (L06c-2/L06c-3/L06c-4), so no section parameter or BK-off row remains.
    assert bk, 'The camera registry header is generated for the BK composition only'
    assert transition, 'Transition C sections follow the BK selection'
    assert bool(menu)==bool(transition), 'D menu sections follow the BK selection'
    assert bool(graphics)==bool(menu), 'E graphics sections follow the BK selection'
    assert bool(overlay_callers)==bool(graphics), 'G overlay-caller sections follow the BK selection'
    assert bool(bk_model)==bool(overlay_callers), 'Model sections follow the BK selection'
    assert bool(cutscene)==(bool(bk_model) and bool(host)), 'F cutscene providers follow HOST && BK'
    assert type(actor_palette) is bool, 'Explicit registry actor selection'
    # L06c-2/L06c-4: npc_selected and cpu_selected are the unchanged selections (their sections are absent).
    assert type(npc_selected) is bool, 'Explicit NPC665 selection'
    # L06c-3: backpack_selected is the unchanged selection, which alone decides the rate body's alias/provider rows
    # and the section0 body count.
    assert type(backpack_selected) is bool, 'Explicit Backpack621 selection'
    assert type(cpu_selected) is bool, 'Explicit CPU625 selection'
    # P3: the selected raw's omission list (RAW_BINDING.json omitted) is the restoration declaration. It is empty when
    # every replaced original is link-interposed; that is a valid declaration (zero restoration rows), checked below.
    assert isinstance(omitted,list) and len(set(omitted))==len(omitted), 'Explicit selected raw omission declaration'
    roster_rows=roster(root)
    # The model owns func_800DE498 as a force replacement; its original keeps its ordinary row (no alias).
    rows=[row for row in roster_rows if row['name']!='func_800DE498']
    assert len(rows)==len(roster_rows)-1, 'func_800DE498 is one roster row'
    sections={sec['name']:sec for sec in toml.loads((root/'config/selected.syms.toml').read_text())['section']}
    for name in held.LIFECYCLE_FUNCTIONS:
        matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
        assert len(matches)==1, ('selected lifecycle owner',name,matches)
        sec,fn=matches[0]
        rows.append(dict(name=name,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if host:
        for name in [host_owner.PROJECTION]+host_owner.MUSIC_BODIES:
            matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
            assert len(matches)==1, ('HOST original owner',name)
            sec,fn=matches[0]
            rows.append(dict(name=name,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if backpack_selected:  # L06c-3: the rate body follows the 621 selection, not its section
        matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==rate_owner.BODY]
        assert len(matches)==1
        sec,fn=matches[0];rows.append(dict(name=fn['name'],section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if modern_fps:
        for name in modern_owner.BODIES:
            matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
            assert len(matches)==1, ('FPS original owner',name)
            sec,fn=matches[0]
            rows.append(dict(name=name,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if flap_flip_landing:
        matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==flip_owner.BODY]
        assert len(matches)==1, 'Flap Flip original owner'
        sec,fn=matches[0]
        rows.append(dict(name=flip_owner.BODY,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if pre:
        # E/O21: the three whole PRE bodies replace .core2 originals, so they add alias rows but no alias section.
        for name in PRE_BODIES:
            matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
            assert len(matches)==1 and matches[0][0]['name']=='.core2', ('PRE original owner',name)
            sec,fn=matches[0]
            rows.append(dict(name=name,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    if demo:
        # O22: the two whole demo bodies replace .core1 originals, so they add alias rows but no alias section.
        for name in DEMO_BODIES:
            matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
            assert len(matches)==1 and matches[0][0]['name']=='.core1', ('Demo original owner',name)
            sec,fn=matches[0]
            rows.append(dict(name=name,section=sec['name'],vram=hex(fn['vram']),section_offset=hex(fn['vram']-sec['vram']),extent=hex(fn['size'])))
    # Link-interposed originals keep their raw rows, so they take no alias row; the alias family has no installer, so a
    # row for any other original is refused (the camera_aliases table below is always empty).
    rows=interposed_alias_rows(rows)
    contract=json.loads((root/SOURCE/'camera_hook_contract.json').read_text())['branches']['hook']
    base_functions=list(held.GENERATED_FUNCTIONS)
    base_functions.remove(accepted.BRIDGE_FUNCTIONS[1])  # L08b: no BK Honey provider row
    helpers={held.HELPER:1,'tooie_player_begin':2,'tooie_player_end':2,'tooie_player_bone_push':2,'tooie_player_bone_pop':2,'tooie_player_leaf_begin':2,'tooie_player_leaf_end':2,'tooie_camera_construction_begin':3,'tooie_camera_construction_end':3,'tooie_camera_de498_ignore':3,'tooie_actor_palette_begin':4,'tooie_actor_palette_end':4}
    if actor_palette:helpers.update({CPU_ROOT_HELPERS[0]:4,CPU_ROOT_HELPERS[1]:3,FEATHER_LEAF_HELPER:4})
    # BK pipeline packet1 helpers also join the player helper section (registry section2).
    assert bool(pre) and len(set(held.BK_HELPERS))==len(held.BK_HELPERS) and not set(held.BK_HELPERS)&set(helpers)
    helpers.update({name:2 for name in held.BK_HELPERS})
    lines=['// Generated from the exact frozen camera roster and selected section identities.',
           'static constexpr uint32_t camera_actor_palette_selected = %du;'%int(actor_palette)]
    lines+=['static CameraAlias camera_aliases[] = {']
    for row in rows:
        sec=sections[row['section']];offset=int(row['section_offset'],16);extent=int(row['extent'],16)
        assert int(row['vram'],16)==sec['vram']+offset and offset+extent<=sec['size']
        lines.append('    {baseline_boot_patch_registry::%s,0x%Xu,0x%Xu,0x%Xu,0x%Xu,0x%Xu},'%(row['name'],sec['rom'],sec['vram'],sec['size'],offset,extent))
    lines+=['};']
    # Same selected.syms authority for the core2 stage; Silo rows keep the native Silo condition.
    core2=sections['.core2']
    silo_candidates=held.LEAF_FUNCTIONS+([FEATHER_LEAF_PATCH] if actor_palette else [])+held.SETTERS
    silo=[name for name in silo_candidates if name not in CONVERGED]
    if talon_trot_toggle:
        trot_core=[name for name in CORE2_TROT_RESTORED if name not in CONVERGED]
    else:
        trot_core=[]
    bridge_core=[name for name in CORE2_BRIDGE_RESTORED if name not in CONVERGED]
    restored=bridge_core+silo+trot_core
    # Every owner-module catalogue force original, every selected generic force original (transition['force']['intent']:
    # the catalogue under this image's raw-side selection, never the link) and the G5+CTX restored originals keep
    # ordinary rows: no alias or restoration.
    force_originals={n for unit_id,unit in guest_build_inputs.UNITS.items() if unit_id not in guest_build_inputs.GENERIC_UNITS for n in unit.force_definitions}
    force_originals|={n for names in transition['force']['intent'].values() for n in names}
    aliased=(force_originals|set(overlay_owner.RESTORED_ORIGINALS))&(set(restored)|{r['name'] for r in rows})
    assert not aliased, ('Catalogue force originals and the G5+CTX restored originals keep ordinary rows: no alias/restoration',sorted(aliased))
    assert len(set(restored))==len(restored) and set(CORE2_TROT_RESTORED)<=set(trot_owner.BODIES)
    camera_core2={int(r['section_offset'],16) for r in rows if r['section']=='.core2'}
    def core2_row(name):
        matches=[(sec,fn) for sec in sections.values() for fn in sec.get('functions',[]) if fn['name']==name]
        assert len(matches)==1 and matches[0][0] is core2, ('restored core2 original',name,matches)
        fn=matches[0][1];offset=fn['vram']-core2['vram']
        assert 0<=offset and offset+fn['size']<=core2['size'] and offset not in camera_core2, ('restored core2 extent/overlap',name)
        return '    {baseline_boot_patch_registry::%s,0x%Xu,0x%Xu,0x%Xu,0x%Xu,0x%Xu},'%(name,core2['rom'],core2['vram'],core2['size'],offset,fn['size'])
    lines+=['static CameraAlias camera_core2_aliases[] = {']+[core2_row(n) for n in bridge_core]
    if silo:
        lines+=['#if BASELINE_RENDER_SILO']+[core2_row(n) for n in silo]+['#endif']
    lines+=[core2_row(n) for n in trot_core]
    lines+=['};']+restoration_lines(sections,overlay_id_tokens(root/'config/overlay-ids.txt'))
    lines+=['};']
    lines=collapse_empty(lines)
    # P3: one restoration declaration. The selected raw omits exactly RAW_BINDING's omitted originals. The base family
    # (boot/core1 initializers, heap, ROM PIO: prepare_boot_heap.FUNCTIONS, ROM_PIO_PROVIDER) is retired and wholly
    # link-interposed, so it has no row. The native row total and section0 provider checks (camera_registry.hpp) derive
    # from these rows, never from feature arithmetic.
    restored=selected_restoration_rows(lines[table_start(lines,'camera_aliases'):],
                                       registry_row_guards(quiet_talon_trot,talon_trot_toggle))
    base_restored=boot_owner.FUNCTIONS+[ROM_PIO_PROVIDER]
    restorable=set(base_restored)-CONVERGED
    if restorable:
        raise ValueError(('retired base restoration family has a restored provider',sorted(restorable)))
    restored_or_omitted=set(restored)|set(omitted)
    assert len(set(restored))==len(restored) and restorable<=set(restored) and \
        sorted(set(restored)-restorable)==sorted(omitted), \
        ('P3: restoration rows equal the raw omission declaration',sorted(set(restored)^(set(omitted)|restorable)))
    assert not CONVERGED&restored_or_omitted, \
        ('interposed originals have no restoration row and no omission',sorted(CONVERGED&restored_or_omitted))
    lines+=['// P3: every restoration row this selection keeps; native guards must keep them all.',
            '#define TOOIE_REGISTRY_RESTORED_ROWS %du'%len(restored)]
    lines+=['static CameraPatchExpected camera_expected_patches[] = {']
    expected_names=base_functions+[n for n in contract['providers'] if n not in BK_RETIRED_CAMERA_HELPERS|BK_RAW_ONLY_PROVIDERS]+([FEATHER_LEAF_PATCH] if actor_palette else [])+(DEMO_HELPERS if demo else [])+(SHADOW_BK_HELPERS if shadow else [])+(PRE_HELPERS if pre else [])+(([host_owner.PROJECTION]+host_owner.HELPERS+host_owner.MUSIC_BODIES) if host else [])
    expected_names+=PRE_BODIES if pre else []  # E/O21: the three whole PRE bodies (section 0)
    expected_names+=DEMO_BODIES if demo else []  # O22: the two whole demo bodies (section 0)
    expected_names+=([rate_owner.BODY] if backpack_selected else [])  # L06c-3
    expected_names+=[quiet_owner.BODY] if quiet_talon_trot else []
    expected_names+=trot_owner.BODIES+trot_owner.HELPERS if talon_trot_toggle else []
    expected_names+=modern_owner.BODIES+modern_owner.HELPERS if modern_fps else []
    expected_names += [flip_owner.BODY] if flap_flip_landing else []
    expected_names += held.BK_HELPERS
    # Transition C: the four force replacements, both objects' helpers and the camera-owned predicate.
    expected_names += (transition['force']['names']+transition['helpers']['names']+transition['eligibility']['names']) if transition else []
    # D (MENU-text): its .text helper rows (its sixteen replacements are force-section names above).
    expected_names += menu['helpers']['names'] if menu else []
    # E: its one helper section. Its two replacements are force-section names above, counted once.
    expected_names += graphics['helpers']['names'] if graphics else []
    # G: its one helper section. Its four replacements are force-section names above, counted once.
    expected_names += overlay_callers['helpers']['names'] if overlay_callers else []
    # Model: its one helper section (four codegen local names). Its replacement is a force-section name above, counted once.
    expected_names += bk_model['helpers']['names'] if bk_model else []
    # Every attributed .text member (text_linked names) is a row of the generic .text section, including an owner's
    # measured static with no owner table of its own (Trot, FPS, Honey); dict.fromkeys below keeps each name once.
    expected_names += text['names'] if text else []
    # Registry sections: five shared (0..4), then the owners' sections in REGISTRY_ORDER (the BK image links no CPU625, NPC665
    # or 621 section, so none takes a slot). registry_slots derives each slot and the section count from that one ordered
    # declaration; an absent owner takes none.
    registry_present={'demo':demo,'shadow':shadow,'pre':pre,'host':host,'text':text,
                      'transition.force':transition,'transition.eligibility':transition}
    slots,section_count=registry_slots(registry_present)
    pre_registry_section=slots['pre']
    host_registry_section=slots['host']
    text_registry_section=slots['text']
    assert bool(text)==bool(trot or modern_fps or overlay_callers or graphics or transition or bk_model), 'L1-CODE .text follows the Trot/FPS/G/E/transition/model helper selection'
    # Transition C: two sections appended after the selected tail (force replacements, eligibility). Its helpers are rows
    # of the generic .text section (transition text) and take no registry section.
    transition_registry_section=slots['transition.force']
    transition_slots={name:slots['transition.'+key] for key,_ in TRANSITION_SECTIONS for name in (transition[key]['names'] if transition else [])}
    transition_slots.update({name:text_registry_section for name in (transition['helpers']['names'] if transition else [])})
    # D (MENU-text): its helpers are rows of the generic .text section; D appends no registry section.
    menu_registry_section=text_registry_section
    menu_slots={name:text_registry_section for name in (menu['helpers']['names'] if menu else [])}
    # E (L1-CODE E2): its two source statics are rows of the generic .text section; E appends no registry section.
    graphics_registry_section=text_registry_section
    graphics_slots={name:graphics_registry_section for name in (graphics['helpers']['names'] if graphics else [])}
    # G (L2-B-text): its two helpers are rows of the generic .text section; G appends no registry section.
    callers_registry_section=text_registry_section
    callers_slots={name:callers_registry_section for name in (overlay_callers['helpers']['names'] if overlay_callers else [])}
    # Model (MODEL-text): its statics are rows of the generic .text section; it appends no registry section.
    model_registry_section=text_registry_section
    model_slots={name:model_registry_section for name in (bk_model['helpers']['names'] if bk_model else [])}
    expected_rows=[]
    for name in dict.fromkeys(expected_names):
        if name in host_owner.HELPERS:section=host_registry_section
        elif name in PRE_HELPERS:section=pre_registry_section
        elif name in SHADOW_HELPERS+[SHADOW_MV_HELPER]:section=slots['shadow']
        elif name in DEMO_HELPERS:section=slots['demo']
        else:section=helpers.get(name,0)
        if name in trot_owner.HELPERS+modern_owner.HELPERS or (text and name in text['names']):section=text_registry_section
        if name in transition_slots:section=transition_slots[name]
        if name in menu_slots:section=menu_slots[name]
        if name in graphics_slots:section=graphics_slots[name]
        if name in callers_slots:section=callers_slots[name]
        if name in model_slots:section=model_slots[name]
        expected_rows.append((name,section))
        lines.append('    {baseline_boot_patch_registry::%s,%d},'%(name,section))
    lines+=['};']
    # The section0 (.recomp_patch) providers are exactly the guest-provided restored originals plus the link-interposed
    # originals; each provider is one or the other, never both.
    slot_names=lambda slot:sorted(name for name,section in expected_rows if section==slot)
    replacements=slot_names(0)
    interposed=sorted(name for name in CONVERGED if name!=ROM_PIO_PROVIDER)
    unplaced_interposed=set(interposed)-set(replacements)
    assert not unplaced_interposed, ('interposed originals are section0 providers',sorted(unplaced_interposed))
    section0_providers=(set(restored)|set(interposed))-{ROM_PIO_PROVIDER}
    assert replacements==sorted(section0_providers), \
        ('section0 providers equal the guest-provided restorations plus the interposed originals',sorted(set(replacements)^section0_providers))
    if interposed:
        lines.append('static recomp_func_t* const camera_interposed[] = {')
        for name in interposed:
            lines.append('    baseline_boot_patch_registry::%s,'%name)
        lines.append('};')
    else:
        lines.append('static constexpr std::array<recomp_func_t*,0> camera_interposed{};')
    for category in guest_build_inputs.CONVERGED_CATEGORIES:
        lines.append('#define TOOIE_CONVERGED_%s 1'%category)
    layout='#pragma once\n#define TOOIE_DEMO_TIMING_SELECTED %du\n'%int(bool(demo))
    if demo:
        for key,value in demo.items():layout+='#define TOOIE_DEMO_%s 0x%Xu\n'%(key.upper(),value)
    write_if_changed(output/'demo_timing_layout.h',layout)
    layout='#pragma once\n#define TOOIE_SHADOW_SELECTED %du\n'%int(bool(shadow))
    if shadow:
        for key,value in shadow.items():layout+='#define TOOIE_SHADOW_%s 0x%Xu\n'%(key.upper(),value)
    write_if_changed(output/'shadow_projection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_ACTOR_PALETTE_SELECTED %du\n#define TOOIE_PRE_SELECTED %du\n'%(int(actor_palette),int(bool(pre)))
    if pre:
        for key,value in pre.items():layout+='#define TOOIE_PRE_%s 0x%Xu\n'%(key.upper(),value)
        layout+='#define TOOIE_PRE_SECTION %du\n'%pre_registry_section
        overlay=(output/'recomp_overlays.inl').read_text();rows=re.findall(r'\{ \.rom_addr = (0x\w+), \.ram_addr = (0x\w+), \.size = (0x\w+), \.funcs = (\w+),.*?\.relocs = (\w+),.*?\.index = (\d+) \}',overlay)
        assert len(rows)==section_count, ('P3-rem: the emitted overlay table has exactly the declared registry sections',len(rows),section_count)
        tuples=[];members=[]
        for rom,ram,size,funcs,relocs,index in rows:
            f=re.search(r'static FuncEntry '+funcs+r'\[\] = \{(.*?)\n\};',overlay,re.S);q=re.search(r'static RelocEntry '+relocs+r'\[\] = \{(.*?)\n\};',overlay,re.S);assert f and q
            tuples.append((int(rom,16),int(ram,16),int(size,16),int(index),f[1].count('.func'),q[1].count('.offset')))
            members.append(sorted(re.findall(r'\.func = (\w+),',f[1])))
        first=tuples[0];assert (first[0],first[1],first[3],first[4])==(0,0x80801000,1,len(replacements)), 'P3: section0 holds the generated replacements'
        # L06c-3: with no owner section linked, BK keeps the five shared tuples it extends (section2 holds its
        # helpers): the overlay table N64Recomp emitted for this image, equal to the linked ELF sections.
        # P3: each shared section holds exactly its generated slot's providers (names, so counts follow); the ELF
        # indices are the shared_elf tuples below.
        assert all(members[slot]==slot_names(slot) for slot in range(5)), 'BK changed shared sections hold exactly their generated slot providers'
        assert [list(x[:4]) for x in tuples[:5]]==bk['shared_elf'], ('L06c-3: BK shared tuples equal the linked ELF sections',tuples[:5],bk['shared_elf'])
        bk['sections']=tuples[:5]
        if transition:
            assert section_count==len(tuples), 'Transition C then D, E, G and model registry slots follow the selected tail'
            for slot,(key,_) in enumerate(TRANSITION_SECTIONS):
                row=tuples[transition_registry_section+slot];part=transition[key]
                assert row[:4]==(part['rom'],part['ram'],part['size'],part['index']), ('Transition C appended section equals the linked ELF',key)
                assert row[4]==len(part['names']) and row[5]==part['relocs'], ('Transition C appended section membership/relocations',key)
        # E's two, G's two, the model's statics (MODEL-text) and D's (MENU-text) helpers are rows of the generic .text tuple, proved by the
        # P3-rem loop below and the manifest.
        # P3-rem: the sections not measured against an owner part above (demo timing, shadow, PRE, HOST) equal their owner's
        # measured layout. The manifest then proves every section holds exactly its generated slot providers (names), and the
        # force owners' rows derive from the owner declarations. camera_registry.hpp validates the section table, the owner
        # layout headers and the force extents against both; no section count, slot or replacement list is stated by hand.
        for key,part in (('demo',demo),('shadow',shadow),('pre',pre),('host',host),('text',text)):
            if part:
                row=tuples[slots[key]]
                assert row[:4]==(part['rom'],part['ram'],part['size'],part['index']) and row[5]==part['relocs'], ('P3-rem: appended section equals its measured layout',key,row)
        registry_labels=['BK shared section %d'%shared for shared in range(5)]+[key for key in REGISTRY_ORDER if registry_present[key]]
        manifest=section_manifest(tuples,members,expected_rows,['camera section mismatch: '+label for label in registry_labels])
        force=transition['force']['names']
        force_rows=force_extent_rows(force,transition['force']['owners'],expected_rows,transition_registry_section,transition['force']['spans'])
        layout+='#define TOOIE_PRE_TEXT_SIZE 0x%Xu\n#define TOOIE_PRE_TEXT_RELOCS %du\n'%(first[2],first[5])
    write_if_changed(output/'pre_background_layout.h',layout)
    layout='#pragma once\n#define TOOIE_CPU625_SELECTED %du\n#define TOOIE_CPU625_SECTION_PRESENT 0u\n'%int(cpu_selected)  # L06c-4: no BK section
    write_if_changed(output/'cpu625_selection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_MINIMUM_HOST_SELECTED %du\n'%int(bool(host))
    if host:
        for key,value in host.items():layout+='#define TOOIE_MINIMUM_HOST_%s 0x%Xu\n'%(key.upper(),value)
        layout+='#define TOOIE_MINIMUM_HOST_SECTION %du\n'%host_registry_section
    # F (HOST && BK): explicit selection/count/shared-force-slot macros, outside the integer host loop; zero when absent.
    # Its three names are attributed members of the shared force section (any position) and take that existing slot.
    cutscene_slot=0
    if cutscene:
        assert set(cutscene['force'])<=set(transition['force']['names']), 'F providers are shared force names'
        cutscene_slots={transition_slots[name] for name in cutscene['force']}
        assert len(cutscene_slots)==1, ('F shared force slot',cutscene_slots)
        cutscene_slot=cutscene_slots.pop()
    layout+='#define TOOIE_MINIMUM_HOST_CUTSCENE_SELECTED %du\n#define TOOIE_MINIMUM_HOST_CUTSCENE_FORCE_FUNCS %du\n#define TOOIE_MINIMUM_HOST_CUTSCENE_FORCE_SECTION %du\n'%(int(bool(cutscene)),len(cutscene['force']) if cutscene else 0,cutscene_slot)
    write_if_changed(output/'minimum_host_selection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_NPC665_SELECTED %du\n#define TOOIE_NPC665_SECTION_PRESENT 0u\n'%int(npc_selected)  # L06c-2: no BK section
    write_if_changed(output/'npc665_selection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_BACKPACK621_SELECTED %du\n#define TOOIE_BACKPACK621_SECTION_PRESENT 0u\n'%int(backpack_selected)  # L06c-3: no BK section
    write_if_changed(output/'backpack621_selection_layout.h',layout)
    # L1-CODE: the Trot and FPS helpers are symbols in the generic .text section the manifest proves; only the
    # selections remain.
    layout='#pragma once\n#define TOOIE_TROT_SELECTED %du\n'%int(talon_trot_toggle)
    write_if_changed(output/'trot_toggle_selection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_MODERN_FPS_SELECTED %du\n'%int(bool(modern_fps))
    write_if_changed(output/'modern_fps_selection_layout.h',layout)
    layout='#pragma once\n#define TOOIE_CKCOPY_SELECTED 0u\n'
    write_if_changed(output/'ckcopy_selection_layout.h',layout)
    # Transition C: the measured appended tuples/memberships, the state base and size, the prior tail end and
    # the new image end. Native code never guesses or mirrors the state layout.
    layout='#pragma once\n#define TOOIE_TRANSITION_SELECTED %du\n'%int(bool(transition))
    if transition:
        for slot,(key,_) in enumerate(TRANSITION_SECTIONS):
            part=transition[key];prefix=key.upper()
            for field in ('rom','ram','size','index','relocs'):
                layout+='#define TOOIE_TRANSITION_%s_%s 0x%Xu\n'%(prefix,field.upper(),part[field])
            layout+='#define TOOIE_TRANSITION_%s_FUNCS %du\n#define TOOIE_TRANSITION_%s_SECTION %du\n'%(prefix,len(part['names']),prefix,transition_registry_section+slot)
        for field in ('state','prior_end','image_end'):
            layout+='#define TOOIE_TRANSITION_%s 0x%Xu\n'%(field.upper(),transition[field])
        layout+='#define TOOIE_TRANSITION_STATE_BYTES %du\n'%transition['state_bytes']
        pool=transition['literals'] or dict(ram=0,size=0)
        layout+='#define TOOIE_TRANSITION_LITERALS 0x%Xu\n#define TOOIE_TRANSITION_LITERALS_BYTES %du\n'%(pool['ram'],pool['size'])
        # Transition text: the helpers are rows of the generic .text registry section; only its slot and the owner's
        # row count are restated (the manifest proves the .text tuple).
        layout+='#define TOOIE_TRANSITION_TEXT_FUNCS %du\n#define TOOIE_TRANSITION_TEXT_SECTION %du\n'%(len(transition['helpers']['names']),text_registry_section)
    write_if_changed(output/'transition_selection_layout.h',layout)
    # D: the shared contract words (zero when unselected), then the measured registry tuples.
    write_if_changed(output/'menu_selection_layout.h',menu_owner.layout_header(menu,menu_registry_section))
    # E: generated selection/profile metadata (zero when unselected), then the measured registry tuple and extents.
    write_if_changed(output/'graphics_selection_layout.h',graphics_owner.layout_header(graphics,graphics_registry_section))
    # G: the native contract words (selection, context VRAM/bytes), then the measured helper tuple and extents; zero when unselected.
    write_if_changed(output/'overlay_callers_selection_layout.h',overlay_owner.layout_header(overlay_callers,callers_registry_section))
    # Model: explicit ACTOR/PRE profile, helper tuple, literal range, prior G end, final end, the four generated private
    # names and the nested geometry five's, sort three's, cull/LOD eight's, player six's and shadow nine's shared force
    # slot/count/extent; zero ranges/counts and no private names when unselected.
    write_if_changed(output/'model_selection_layout.h',model_owner.layout_header(bk_model,model_registry_section,force_section=transition_registry_section))
    write_if_changed(output/'flap_flip_selection_layout.h','#pragma once\n#define TOOIE_FLAP_FLIP_SELECTED %du\n'%int(flap_flip_landing))
    write_if_changed(output/'secondary_selection_layout.h','#pragma once\n#define TOOIE_PLAYER_SECONDARY_SELECTED 0u\n#define TOOIE_PLAYER_SECONDARY_ADMIT 0u\n')
    layout='#pragma once\n#define TOOIE_BK_PIPELINE_SELECTED 1u\n#define TOOIE_BK_HELPERS %du\n#define TOOIE_BK_SHARED_SECTIONS %du\n'%(len(held.BK_HELPERS),int('sections' in bk))
    layout+='#define TOOIE_BK_STATE 0x%Xu\n#define TOOIE_BK_STATE_LINKED_BYTES %du\n#define TOOIE_BK_FLOAT 0x%Xu\n#define TOOIE_BK_CUT 0x%Xu\n'%(bk['state'],bk['state_bytes'],bk['float'],bk['cut'])
    layout+='#define TOOIE_BK_SHADOW 0x%Xu\n'%bk['shadow']
    # P3-rem: the measured section manifest (every registry section in slot order, the five shared ones included) and the
    # shared force section's replacements by owner. camera_registry.hpp validates the section table, the owner layout
    # headers and the force extents against them.
    lines+=['#define TOOIE_REGISTRY_SECTION_MANIFEST 1',
            '// P3-rem: the measured registry sections, in slot order; the section table must be exactly these.',
            'static constexpr CameraSectionExpected camera_sections[] = {']+manifest+['};']
    lines+=['// P3-rem: the shared force section\'s replacements by owner (first/count index camera_expected_patches).',
            'static constexpr CameraForceExtent camera_force_extents[] = {']+force_rows+['};']
    write_if_changed(output/'bk_pipeline_selection_layout.h',layout)
    # Force-patch interposition: the shared .recomp_force_patch replacements, reached only by link interposition (their raw originals keep
    # ordinary rows). The measured linked force names must equal this selection's catalogue force intent
    # (transition['force']['intent'], selected_force: F only on HOST && BK, a generic owner by its row's presence
    # predicate), never the attributed units; verify_baseline_binding.py native --interposed requires each to be owned by
    # BaselineBootPatch.
    declared_force=[n for names in transition['force']['intent'].values() for n in names]
    force_interposed=sorted(transition['force']['names'])
    assert len(set(force_interposed))==len(force_interposed) and force_interposed==sorted(declared_force), \
        ('interposed names equal the declared force replacements',sorted(set(force_interposed)^set(declared_force)))
    # The link-interposed originals (section0 providers whose raw originals keep their rows; the native ROM-PIO provider
    # is host-owned and excluded) join the force replacements, so the map gate requires BootPatch ownership of each.
    interposed_originals=set(interposed)
    forced_and_interposed=interposed_originals&set(force_interposed)
    assert not forced_and_interposed, ('interposed originals are not force replacements',sorted(forced_and_interposed))
    interposed_names=sorted(set(force_interposed)|interposed_originals)
    write_if_changed(output/'interposed_names.txt','\n'.join(interposed_names)+'\n')
    write_if_changed(output/'camera_registry_data.hpp','\n'.join(lines)+'\n')

def image_flags(root,pre_background,cpu625,npc665,backpack621,talon_trot_toggle=False):
    """Exact guest compile flags shared by the image and its same-selection 621OFF carrier.

    B2: guest_build_inputs.camera_flags owns this camera profile; the compiler is its first element."""
    flags=guest_build_inputs.camera_flags(root,win,pre_background,cpu625,npc665,backpack621,talon_trot_toggle)
    return flags[0],flags

def compile_backpack621_carrier(root,output,run,actor_palette,pre_background,cpu625,npc665,ckpack_copy_storage=False,bk_pipeline=False):
    """Fresh same-selection 621OFF owner objects; prepare_image(backpack621=True) proves them unchanged.

    P4b: only the selected BK profile remains (L06c-2/L06c-4: no CPU625 or NPC665 section object is compiled). The
    shared Silo call stays the legacy factory's BK-OFF recipe (CARRIER_SHARED_SELECTION)."""
    assert cpu625 and actor_palette and pre_background, "621 existing transport/carrier prerequisite"
    assert bk_pipeline is True and ckpack_copy_storage is False, 'The 621OFF carrier exists only for the BK composition (P4b)'
    assert not guest_build_inputs.camera_object_path(output,'player').exists() and not any((Path(output)/name).exists() for name in ('cpu625.o','npc665.o')), "Never replace existing carrier custody"
    image_flags(root,pre_background,cpu625,npc665,False)
    held.compile_objects(root,output,run,cpu_root=actor_palette,cpu625=cpu625,npc665=npc665,shared=True,backpack621=False)

# B2-14: the reusable selected 621OFF carrier preimage. Its fixed child of the camera image directory is custody separate
# from the image's selected postimages; prepare_image(carrier=...) is its explicit first reader. Only the actual selected
# BK profile is supported, because the retained CPU625/NPC665 direct compile owners return no compiler dependencies.
CARRIER_SCHEMA = 'backpack621-carrier/1'
CARRIER_CHILD = 'carrier-621-off'
CARRIER_ROLES = ('bone', 'pair', 'silo', 'player', 'actor', 'leaf', 'lifecycle')
CARRIER_PROTECTED = ('player',)
# The requested selection, with backpack621 OFF for this preimage.
CARRIER_SELECTION = dict(
    actor_palette=True,
    pre_background=True,
    cpu625=True,
    npc665=True,
    ckpack_copy_storage=False,
    bk_pipeline=True,
    backpack621=False,
)
# The different actual shared Silo parameters. The fresh factory never forwards BK to its shared call, so that recipe
# stays BK-OFF with the CPU root and feather helper; the remaining values are prepare_silo_bridge.compile_objects defaults.
CARRIER_SHARED_SELECTION = dict(
    cpu_root=True,
    cpu625=True,
    npc665=True,
    shared=True,
    backpack621=False,
    bk_pipeline=False,
    lifecycle_only=False,
    hand862=False,
    talon_trot_toggle=False,
    required_stop=False,
    player_secondary=False,
    secondary_admit=False,
    bridge_only=False,
)
CARRIER_FIELDS = (
    'schema',
    'root',
    'image_output',
    'output',
    'selection',
    'shared_selection',
    'objects',
    'protected_objects',
    'dependencies',
    'inputs',
)

def exact_booleans(value, expected):
    """True when value is a dictionary equal to expected whose values are all real booleans."""
    if not isinstance(value, dict) or value != expected:
        return False
    return all(type(flag) is bool for flag in value.values())

def carrier_selection(actor_palette, pre_background, cpu625, npc665, ckpack_copy_storage, bk_pipeline):
    """The requested carrier selection; any profile other than the actual selected BK one is refused."""
    selection = dict(
        actor_palette=actor_palette,
        pre_background=pre_background,
        cpu625=cpu625,
        npc665=npc665,
        ckpack_copy_storage=ckpack_copy_storage,
        bk_pipeline=bk_pipeline,
        backpack621=False,
    )
    supported = exact_booleans(selection, CARRIER_SELECTION)
    assert supported, ('The reusable 621OFF carrier supports only the selected actor/PRE/CPU625/NPC665 BK profile '
                       'without ckpack copy storage', selection)
    return selection

def carrier_paths(root, output):
    """Resolved source root, intended image directory and its fixed carrier child (absent or a real directory)."""
    root = Path(root).resolve()
    image = Path(output).resolve()
    child = image / CARRIER_CHILD
    assert image.is_dir(), ('The intended camera image directory must exist', str(image))
    if child.exists() or child.is_symlink():
        real_directory = not child.is_symlink() and child.is_dir() and child.resolve() == child
        assert real_directory, ('The 621OFF carrier child must be its fixed real directory, not an alias', str(child))
    return root, image, child

def carrier_semantic_paths(root):
    """The executed recipe, the source-root helper modules that select and validate this profile, and the API provenance
    (API, lock, header manifest). The recipe is this module's own truthful path, wherever it is run from."""
    tools = root / 'tools/baseline'
    paths = [Path(__file__).resolve()]
    for name in ('prepare_silo_bridge.py', 'prepare_render_bridge.py', 'prepare_cpu625.py', 'prepare_npc665.py'):
        paths.append((tools / name).resolve())
    for path in guest_build_inputs.provenance_paths(root):
        paths.append(Path(path).resolve())
    return list(dict.fromkeys(paths))

def carrier_hashes(paths):
    """Current hashes of the given true prerequisite files; a missing one is refused."""
    missing = [str(path) for path in paths if not Path(path).is_file()]
    assert not missing, ('Carrier dependency files are missing', missing)
    return {str(path): sha(path) for path in paths}

def carrier_rows(root, child):
    """The seven actual shared Silo compile rows of the carrier child, built exactly as compile_objects builds them for
    CARRIER_SHARED_SELECTION. Readonly custody: they name the real objects, depfiles, logs, declared inputs and argv,
    and are never compiled here."""
    shared = CARRIER_SHARED_SELECTION
    flags = guest_build_inputs.silo_flags(
        root,
        win,
        cpu625=shared['cpu625'],
        npc665=shared['npc665'],
        backpack621=shared['backpack621'],
        talon_trot_toggle=shared['talon_trot_toggle'],
        shared=shared['shared'],
        bk_pipeline=shared['bk_pipeline'],
    )
    # compile_objects's selection map for these parameters.
    selection = {
        'TOOIE_BRIDGE_REQUIRED_STOP': shared['required_stop'],
        'TOOIE_ACTOR_PALETTE': shared['cpu_root'],
        'TOOIE_PLAYER_SECONDARY': shared['player_secondary'],
        'TOOIE_PLAYER_SECONDARY_ADMIT': shared['secondary_admit'],
        'TOOIE_HAND862': shared['hand862'],
    }
    rows = {}
    for name in CARRIER_ROLES:
        rows[name] = guest_build_inputs.silo_row(root, child, name, flags, win, selection)
    return rows

def carrier_closure(root, child, rows, objects):
    """The ordered true prerequisites of the carrier's seven rows, then the semantic recipe/helper/provenance paths.

    The prerequisite authority is the compiler producer's readonly success predicate in the supplied guest_build_inputs
    (3d7f5831...). Its private _required_inputs gives each row's source, declared inputs, compiler and provenance.
    Its private _recorded_success gives the current recorded depfile prerequisites, or None when the row is not a
    current success. None refuses: nothing is compiled or published here, and rebuilding stays with
    prepare_backpack621_carrier. Each binding row must equal that actual evidence, the current declared input hashes,
    the actual argv and its object hash. This stage's own objects, depfiles, success records, temporaries, logs and
    OBJECT_BINDING.json are excluded; the objects are bound separately by hash and protected facts."""
    provenance_files = [Path(path).resolve() for path in guest_build_inputs.provenance_paths(root)]
    hashes = {}
    products = {(child / 'OBJECT_BINDING.json').resolve()}
    paths = []
    for name, row in rows.items():
        record = objects[name]
        assert isinstance(record, dict), ('Malformed carrier row record', name)
        argv = [str(arg) for arg in row.argv]
        target = argv[argv.index('-MT') + 1]
        required = guest_build_inputs._required_inputs(root, row, argv, provenance_files)
        hosts = guest_build_inputs._recorded_success(root, row, argv, target, required, hashes)
        assert hosts is not None, ('The carrier row is not a current compiler success; rerun the carrier operation', name)
        # The producer's result order for a row without a Honey template: depfile hosts, then the required inputs
        # (which already contain the declared inputs).
        row_dependencies = list(dict.fromkeys([*hosts, *required]))
        recorded_dependencies = [str(path) for path in row_dependencies]
        assert record.get('dependencies') == recorded_dependencies, (
            'Carrier row dependencies differ from the compiler evidence', name)
        assert record.get('inputs') == row.input_hashes(), ('Carrier row declared inputs differ from the current files', name)
        assert record.get('compile_argv') == argv, ('Carrier row command differs from the shared recipe', name)
        assert record.get('sha256') == sha(row.object), ('Carrier object differs from its row record', name)
        # The producer names its success record and temporary beside the depfile.
        success_record = row.depfile.with_name(row.depfile.name + '.success.json')
        success_temporary = success_record.with_name(success_record.name + '.tmp')
        for product in (row.object, row.depfile, success_record, success_temporary, child / row.log):
            products.add(product.resolve())
        paths.extend(row_dependencies)
    paths.extend(carrier_semantic_paths(root))
    dependencies = []
    for path in dict.fromkeys(paths):
        if path not in products:
            dependencies.append(path)
    return dependencies

def prepare_backpack621_carrier(root, output, run, actor_palette, pre_background, cpu625, npc665,
                                ckpack_copy_storage=False, bk_pipeline=False):
    """Reusable same-selection 621OFF carrier preimage in output/carrier-621-off; output is the intended image directory.

    Only the actual selected BK profile is supported; any other is refused before anything is written or run. Every
    invocation makes the legacy factory's exact shared Silo call into the fixed child, so the seven rows' producer success
    decides recompilation and every Silo validator still runs. Returns an in-memory binding for the explicit reader
    prepare_image(carrier=...). OBJECT_BINDING.json stays telemetry; no success record or cache is added."""
    selection = carrier_selection(actor_palette, pre_background, cpu625, npc665, ckpack_copy_storage, bk_pipeline)
    root, image, child = carrier_paths(root, output)
    semantic_before = carrier_hashes(carrier_semantic_paths(root))
    child.mkdir(exist_ok=True)
    _, _, created_child = carrier_paths(root, image)
    assert created_child == child and child.is_dir(), ('The 621OFF carrier child must be its fixed real directory', str(child))
    # The legacy factory's flag verification; under BK no CPU625/NPC665 section object follows.
    image_flags(root, pre_background, cpu625, npc665, False)

    def stage_run(command, label):
        # The caller's logger is rooted at the image directory; keep this stage's compiler logs in its child.
        run(command, CARRIER_CHILD + '/' + label)

    objects = held.compile_objects(
        root,
        child,
        stage_run,
        cpu_root=actor_palette,
        cpu625=cpu625,
        npc665=npc665,
        shared=True,
        backpack621=False,
    )
    assert list(objects) == list(CARRIER_ROLES), ('Selected carrier shared rows', list(objects))
    rows = carrier_rows(root, child)
    dependencies = carrier_closure(root, child, rows, objects)
    inputs = carrier_hashes(dependencies)
    drift = []
    for path, digest in semantic_before.items():
        if inputs.get(path) != digest:
            drift.append(path)
    assert not drift, ('Carrier semantic helpers changed during construction', drift)
    protected = {}
    for name in CARRIER_PROTECTED:
        protected[name] = cpu_owner.facts(rows[name].object)
    return dict(
        schema=CARRIER_SCHEMA,
        root=str(root),
        image_output=str(image),
        output=str(child),
        selection=selection,
        shared_selection=dict(CARRIER_SHARED_SELECTION),
        objects=objects,
        protected_objects=protected,
        dependencies=[str(path) for path in dependencies],
        inputs=inputs,
    )

def verify_backpack621_carrier(root, output, carrier):
    """Explicit first reader of a prepare_backpack621_carrier binding for the image directory output.

    Rederives the fixed child and its actual rows, checks the binding's shape, identities and selections, requires its
    rows and dependency closure to equal the compiler producer's current evidence, rehashes that closure and rereads the
    protected player facts. Returns those facts, the verified inputs and their ordered paths. Nothing is rebuilt or
    copied here."""
    # Shape, identity and selection, before any carrier file is read.
    assert isinstance(carrier, dict), 'Malformed 621OFF carrier binding'
    assert set(carrier) == set(CARRIER_FIELDS), ('Malformed 621OFF carrier binding fields', sorted(carrier))
    assert carrier['schema'] == CARRIER_SCHEMA, ('Unknown 621OFF carrier binding schema', carrier['schema'])
    root, image, child = carrier_paths(root, output)
    assert child.is_dir(), ('The 621OFF carrier child is absent', str(child))
    recorded_identity = [carrier['root'], carrier['image_output'], carrier['output']]
    derived_identity = [str(root), str(image), str(child)]
    assert recorded_identity == derived_identity, 'The carrier binding names another root, image or carrier child'
    assert exact_booleans(carrier['selection'], CARRIER_SELECTION), 'The carrier binding records another selection'
    assert exact_booleans(carrier['shared_selection'], CARRIER_SHARED_SELECTION), 'The carrier binding records another shared recipe'
    objects = carrier['objects']
    assert isinstance(objects, dict) and list(objects) == list(CARRIER_ROLES), 'The carrier binding names another object set'
    protected = carrier['protected_objects']
    assert isinstance(protected, dict) and list(protected) == list(CARRIER_PROTECTED), 'The carrier binding protects another object set'
    recorded_dependencies = carrier['dependencies']
    recorded_inputs = carrier['inputs']
    assert isinstance(recorded_dependencies, list) and isinstance(recorded_inputs, dict), 'Malformed carrier dependency closure'

    # The actual rows and the producer's current compiler evidence decide the closure; the binding only has to match it.
    rows = carrier_rows(root, child)
    dependencies = carrier_closure(root, child, rows, objects)
    names = [str(path) for path in dependencies]
    assert recorded_dependencies == names, 'The carrier dependency closure differs from the compiler evidence'
    assert list(recorded_inputs) == names, 'The carrier input closure differs from the compiler evidence'
    current = carrier_hashes(dependencies)
    assert current == recorded_inputs, 'Stale carrier dependency evidence'

    # The protected preimage facts are reread from the fixed child, never taken from the binding.
    facts = {}
    for name in CARRIER_PROTECTED:
        facts[name] = cpu_owner.facts(rows[name].object)
    assert facts == protected, 'Carrier protected player facts changed'
    return facts, current, names

def _pre_body_calls(elf,syms):
    """E/O21: the direct call targets of each whole PRE body in the compiled object, and its required-stop sites."""
    return _whole_body_calls(elf,syms,PRE_BODIES,'PRE')

def _whole_body_calls(elf,syms,names,label):
    """The direct call targets of each named whole body in an object's .recomp_patch, and its required-stop sites
    (E/O21 PRE, O22 demo).

    A named R_MIPS_26 target is a call (JAL, or J as a compiler tail call). A section-symbol R_MIPS_26 is either a J
    that stays inside its own body, or a call to the defined function at that address. Only HI16/LO16 data
    relocations may accompany them, and every .recomp_patch relocation lies inside one named body."""
    patch_index=elf.get_section_index('.recomp_patch')
    patch=elf.get_section(patch_index)
    bodies={s.name:s for s in syms if s.name in names and s['st_info']['type']=='STT_FUNC' and s['st_shndx']==patch_index}
    assert sorted(bodies)==sorted(names), (label+' whole bodies in .recomp_patch',sorted(bodies))
    functions=[s for s in syms if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
    reloc=elf.get_section_by_name('.rel.recomp_patch')
    assert reloc, label+' bodies relocate their calls'
    table=elf.get_section(reloc['sh_link'])
    code=patch.data()
    calls={name:set() for name in bodies}
    stops=0
    for item in reloc.iter_relocations():
        offset=item['r_offset']
        owners=[name for name,s in bodies.items() if s['st_value']<=offset<s['st_value']+s['st_size']]
        assert len(owners)==1, (label+' relocation outside one body',hex(offset))
        owner=bodies[owners[0]]
        if item['r_info_type']!=4:
            assert item['r_info_type'] in (5,6), (label+' body relocation kind',owners[0],item['r_info_type'])
            continue
        word=int.from_bytes(code[offset:offset+4],'big')
        assert word>>26 in (2,3), (label+' body R_MIPS_26 is J or JAL',owners[0],hex(offset))
        target=table.get_symbol(item['r_info_sym'])
        if target['st_info']['type']=='STT_SECTION':
            destination=target['st_value']+((word&0x3FFFFFF)<<2)
            local=target['st_shndx']==patch_index and owner['st_value']<=destination<owner['st_value']+owner['st_size']
            if local:
                assert word>>26==2, (label+' body local control flow is J only',owners[0],hex(offset))
                continue
            named=[s.name for s in functions if s['st_shndx']==target['st_shndx'] and s['st_value']==destination]
            assert len(named)==1, (label+' body section call target',owners[0],hex(destination))
            callee=named[0]
        else:
            callee=target.name
        calls[owners[0]].add(callee)
        stops+=int(callee=='tooie_bridge_required_stop')
    return calls,stops

def prepare_image(root,output,run,actor_palette=False,demo_timing=False,shadow_fix=False,pre_background=False,cpu625=False,minimum_host=False,npc665=False,backpack621=False,shadow_coefficients=False,quiet_talon_trot=False,talon_trot_toggle=False,first_person_aim=False,flap_flip_landing=False,player_boundary=False,codegen_fp=None,carrier=None):
    # B2-17 raw-reader boundary: an active or malformed camera raw dirty claim is never consumed through RAW_BINDING.
    # Absent raw state keeps the legacy image route unchanged.
    _refuse_dirty_camera_raw(output)
    raw_binding=json.loads((output/"RAW_BINDING.json").read_text())
    # E: the explicit guest player-boundary compile profile (TOOIE_PLAYER_BOUNDARY). It is recorded in the object,
    # receipt and graphics layout, and CMake matches it against native TOOIE_BASELINE_PLAYER_BOUNDARY. It is never
    # inferred from HOST, PLAYER or an observer selection, and it exists only with the BK graphics unit.
    assert type(player_boundary) is bool, 'Explicit player-boundary profile exists only with the BK graphics unit'
    assert type(talon_trot_toggle) is bool
    assert type(first_person_aim) is bool and (not first_person_aim or (talon_trot_toggle and minimum_host))
    assert raw_binding.get('first_person_aim',False) is first_person_aim, 'FPS raw/image selection mismatch'
    assert raw_binding.get('flap_flip_landing',False) is flap_flip_landing, 'Flap Flip raw/image selection mismatch'
    assert raw_binding.get('ckpack_copy_storage',False) is False, 'ckpack copy-storage raw/image selection mismatch'
    # L06b-5: the BK composition selects no secondary owner (prepare_raw).
    assert raw_binding.get('player_secondary',False) is False, 'secondary route raw/image selection mismatch'
    assert cpu625 and flap_flip_landing and raw_binding.get('bk_pipeline',False) is True, 'BK pipeline raw/image selection mismatch'
    # Corrected codegen (BK only): the image requires the same validated source-owned tool that RAW_BINDING records.
    codegen_fp_generator(root,codegen_fp)
    codegen_fp_owner.require_same(root,raw_binding.get('codegen_fp'),codegen_fp)
    assert raw_binding.get('overlay_callers',False) is True, 'G overlay-caller raw/image selection mismatch'
    assert raw_binding.get('music_gain',False) is minimum_host, 'Music raw/image HOST composition mismatch'
    assert raw_binding.get('cutscene_providers',False) is bool(minimum_host), 'F cutscene provider raw/image selection mismatch'
    raw_trot=raw_binding.get("talon_trot_toggle",False)
    assert type(raw_trot) is bool and raw_trot==talon_trot_toggle, "Raw/image Trot toggle selection mismatch"
    assert not talon_trot_toggle or (backpack621 and shadow_coefficients and minimum_host)
    assert type(quiet_talon_trot) is bool
    raw_quiet=raw_binding.get("quiet_talon_trot",False)
    assert type(raw_quiet) is bool and raw_quiet==quiet_talon_trot, "Raw/image quiet Trot selection mismatch"
    assert not quiet_talon_trot or (backpack621 and shadow_coefficients and minimum_host)
    assert type(backpack621) is bool and raw_binding.get('backpack621',False)==backpack621
    assert not backpack621 or (cpu625 and actor_palette and pre_background), "621 existing transport/carrier prerequisite"
    protected_before={}
    carrier_inputs = None
    carrier_dependencies = None
    if carrier is not None:
        # B2-14 explicit first reader: the separately owned 621OFF preimage in this image's fixed carrier child, validated
        # before any image compile. Its reread player facts become protected_before; the binding chooses no path.
        assert backpack621 is True, 'An explicit 621OFF carrier binding is consumed only by the 621 image'
        carrier_selection(actor_palette, pre_background, cpu625, npc665, False, True)
        protected_before, carrier_inputs, carrier_dependencies = verify_backpack621_carrier(root, output, carrier)
    elif backpack621:
        # Reuse current output custody; a fresh accepted OFF carrier precedes firstON.
        for name in ('player',):  # L06c-2/L06c-4: the BK carrier links no CPU625 or NPC665 section object
            obj=guest_build_inputs.camera_object_path(output,name)
            assert obj.is_file(), "Generate same-selection current621OFF carrier before firstON"
            protected_before[name]=cpu_owner.facts(obj)

    assert type(raw_binding.get("shadow_fix")) is bool and raw_binding["shadow_fix"]==shadow_fix, "Raw/image shadow selection mismatch"
    assert type(raw_binding.get("actor_palette")) is bool and raw_binding["actor_palette"]==actor_palette, "Raw/image actor selection mismatch"
    assert type(raw_binding.get("pre_background")) is bool and raw_binding["pre_background"]==pre_background, "Raw/image PRE selection mismatch"
    # E/O21: the raw omitted exactly the PRE originals this image defines and installed no PRE transport row.
    assert raw_binding.get('pre_background_bodies')==(PRE_BODIES if pre_background else []) and raw_binding.get('pre_hook_pcs')==[], 'Raw/image PRE whole-body selection mismatch'
    # O22: the raw omitted exactly the demo originals this image defines and installed no demo transport row.
    assert raw_binding.get('demo_bodies')==(DEMO_BODIES if demo_timing else []) and raw_binding.get('demo_hook_pcs')==[], 'Raw/image demo whole-body selection mismatch'
    assert type(cpu625) is bool and raw_binding.get("cpu625",False)==cpu625
    assert type(minimum_host) is bool and raw_binding.get("minimum_host",False)==minimum_host
    assert not minimum_host or (actor_palette and pre_background), "HOST requires accepted actor/PRE carrier"
    assert type(npc665) is bool and raw_binding.get("npc665",False)==npc665
    assert not npc665 or (actor_palette and pre_background), "NPC665 requires accepted actor/PRE carrier"
    assert not cpu625 or (actor_palette and pre_background), "CPU625 requires accepted actor/PRE carrier"
    assert not pre_background or (demo_timing and shadow_fix), "PRE requires accepted demo+shadow"
    assert shadow_fix, 'L06b-1a: BK retires the DEFB0 ignore leaf, so the shadow owner must own DEFB0'
    assert not (shadow_fix and actor_palette) or pre_background, "Combined actor/shadow requires reviewed PRE condition"
    assert type(actor_palette) is bool, "Explicit actor selection must be boolean"
    assert not shadow_fix or demo_timing, "Shadow requires accepted demo"
    assert type(shadow_coefficients) is bool and (not shadow_coefficients or (shadow_fix and backpack621)), "Shadow coefficient policy is qualified only on the 621 composition"
    from elftools.elf.elffile import ELFFile
    r=root;out=output;source=root/SOURCE;h=sha
    # B2-19: only the actual full selected BK profile with its verified Carrier14a binding (above, before any image compile)
    # owns link/codegen freshness. Its custody is checked and its semantic inputs are snapshotted here, before any
    # mutation; every other route gets None and keeps its fresh operation.
    image_fresh=_image_freshness_open(root,output,carrier,raw_binding,dict(
        actor_palette=actor_palette,demo_timing=demo_timing,shadow_fix=shadow_fix,pre_background=pre_background,
        cpu625=cpu625,minimum_host=minimum_host,npc665=npc665,backpack621=backpack621,
        shadow_coefficients=shadow_coefficients,quiet_talon_trot=quiet_talon_trot,talon_trot_toggle=talon_trot_toggle,
        first_person_aim=first_person_aim,flap_flip_landing=flap_flip_landing,bk_pipeline=True,
        ckpack_copy_storage=False,player_secondary=False,player_boundary=player_boundary,
        shadow_observer=raw_binding.get('shadow_observer',False)),codegen_fp)
    image_record=None
    if image_fresh is not None:
        image_run=run
        def run(command,name):
            # Every delegated real compile, link or codegen command first retires this image's success.
            _image_success_retire(image_fresh)
            return image_run(command,name)
    # Current maintained player selection only; historical compositions retain their exact objects.
    required_stop=first_person_aim
    assert not required_stop or (minimum_host and backpack621 and shadow_coefficients)
    # E/O21: a PRE scope that cannot close stops through the selected required-stop import. A PRE route without it is
    # refused, never built with a silent refusal.
    assert not pre_background or required_stop, 'PRE whole bodies require the selected required-stop import'
    # B2: guest_build_inputs owns the image flags: the carrier's common flags, then the required-stop define.
    flags=guest_build_inputs.camera_image_flags(root,win,pre_background,cpu625,npc665,backpack621,talon_trot_toggle,required_stop)
    compiler=flags[0]
    # BK selection: five helpers and the 56-byte prefix only (no source/prepare, no DEFB0 projection, no MODELVIEW close).
    shadow_helpers=SHADOW_BK_HELPERS
    shadow_state=bytes.fromhex('53484403')+bytes(52)
    # The image's boolean selections; each owned camera-loop role reads exactly the ones it declares.
    camera_selection={
        'TOOIE_BASELINE_HOST':minimum_host,
        'TOOIE_ACTOR_PALETTE':actor_palette,
        'TOOIE_PRE_BACKGROUND':pre_background,
        'TOOIE_SHADOW_COEFFICIENTS':shadow_coefficients,
        'TOOIE_CKCOPY':False,
        'TOOIE_BK_PIPELINE':True,
    }
    # New-owner path: the image's value of every selection define a generic catalogue unit may declare (the camera subset
    # above plus the explicit player-boundary profile); compile_generic_units refuses any other define.
    image_selection=dict(camera_selection,TOOIE_PLAYER_BOUNDARY=player_boundary)
    objects={};defs=[]
    # B2: build the selected rows in this order, make one producer call, then run the complete validation per aligned result.
    owned_rows=[]
    for name in (
        ['camera_lifecycle','camera_ncpod','camera_pools','camera_emitters','camera_replay','camera_hook_leaves',CAMERA_STATE_UNIT]
        +(['demo_timing'] if demo_timing else [])
        +(['shadow_projection'] if shadow_fix else [])
        +(['camera_pre_background_state','camera_pre_background_slots'] if pre_background else [])
    ):
        if name==CAMERA_STATE_UNIT:
            # B2: guest_build_inputs owns this unit's source, object, BK selection define and declared inputs.
            unit_row=guest_build_inputs.compile_row(root,out,name,flags,win,selection={'TOOIE_BK_PIPELINE':True})
            owned_row=unit_row
        else:
            # B2: guest_build_inputs owns each camera-loop role's source, object, log, additions and declared inputs.
            unit_row=None
            owned_row=guest_build_inputs.camera_row(root,out,name,flags,win,selection=camera_selection)
        owned_rows.append((name,owned_row))
    owned_results=guest_build_inputs.produce_compiles(root,[owned_row for _,owned_row in owned_rows],run)
    assert len(owned_results)==len(owned_rows), ('Camera main producer results',len(owned_rows),len(owned_results))
    for (name,owned_row),owned_result in zip(owned_rows,owned_results):
        command,object_path,log_label=list(owned_row.argv),owned_row.object,owned_row.log
        with object_path.open('rb') as stream:
            elf=ELFFile(stream)
            syms=list(elf.get_section_by_name('.symtab').iter_symbols())
            defined=[s.name for s in syms if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
            imports={s.name for s in syms if s.name and s['st_shndx']=='SHN_UNDEF'}
            if name=='camera_pre_background_slots':
                # E/O21: the three helpers keep their own section and imports. The three whole bodies join .recomp_patch
                # with their original callees, the helpers, the stop import and the original layer table. The optional
                # .rodata.cst4 pool holds the body's 5.0f near.
                assert sorted(defined)==sorted(PRE_HELPERS+PRE_BODIES) and len(defined)==len(PRE_HELPERS+PRE_BODIES), defined
                body_imports=set().union(*PRE_BODY_CALLS.values())-set(PRE_HELPERS)
                assert imports==set(PRE_HELPER_IMPORTS)|set(PRE_BODY_DATA)|body_imports, (defined,imports)
                pre_sections={s.name:s for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
                assert set(pre_sections)-{'.rodata.cst4'}=={'.tooie_pre_background_helpers','.recomp_patch','.reginfo','.MIPS.abiflags'}, sorted(pre_sections)
                pre_helper_index=elf.get_section_index('.tooie_pre_background_helpers')
                assert all(s['st_shndx']==pre_helper_index for s in syms if s.name in PRE_HELPERS and s['st_info']['type']=='STT_FUNC'), 'PRE helpers stay in their section'
                pre_body_calls,pre_stop_sites=_pre_body_calls(elf,syms)
                assert pre_body_calls==PRE_BODY_CALLS and pre_stop_sites>=1, (pre_body_calls,pre_stop_sites)
                pre_literal_bytes=pre_sections['.rodata.cst4']['sh_size'] if '.rodata.cst4' in pre_sections else 0
            elif name=='camera_pre_background_state':
                assert not defined and not imports
                storage=elf.get_section_by_name('.tooie_pre_background_state')
                assert storage['sh_type']=='SHT_PROGBITS' and storage['sh_flags']&7==3 and storage['sh_size']>0
            elif name=='shadow_projection':
                expected_imports=set('tooie_camera_state tooie_render_bridge_state D_80132E9C D_801354B0 D_80135490 D_8012D508 D_80127674 D_8007BEDA D_8007BCE8 D_8007BCF0 D_8007BCD0 D_80127658 D_8012C838 D_8012C9B0 D_8012CF8C'.split())
                if required_stop:
                    expected_imports.add('tooie_bridge_required_stop')
                if actor_palette:
                    expected_imports|={'D_8012D500','D_8012D558','tooie_actor_palette_begin'}|({'tooie_pre_background'} if pre_background else set())
                if shadow_coefficients:
                    expected_imports.add('D_8012C850') # Live silhouette selector words.
                # BK: compositor, mode scope and completion only. The bit40 projection policy is the model owner's
                # (prepare_bk_model.py), so only the camera state, the BK shadow state and the optional required
                # stop remain: no projection, actor-palette or PRE import.
                expected_imports={'tooie_camera_state','tooie_bk_shadow'}|({'tooie_bridge_required_stop'} if required_stop else set())
                assert 'tooie_shadow_de498' not in defined, 'Selected BK shadow object no longer defines the retired DEFB0 owner'
                assert defined==shadow_helpers and imports==expected_imports, (defined,imports)
                assert {s.name for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}=={'.tooie_shadow_helpers','.tooie_shadow_state','.reginfo','.MIPS.abiflags'}
                state=elf.get_section_by_name('.tooie_shadow_state')
                assert state['sh_type']=='SHT_PROGBITS' and state['sh_flags']&7==3 and state['sh_size']>=56 and state.data()[:8]==shadow_state[:8]
            elif name=='demo_timing':
                # O22: the three helpers keep their own section, state and no imports of their own. The two whole bodies
                # join .recomp_patch with their original callees, the helpers, the three typed first-sync imports and
                # their original data words. No literal pool or other section is admitted.
                assert sorted(defined)==sorted(DEMO_HELPERS+DEMO_BODIES) and len(defined)==len(DEMO_HELPERS+DEMO_BODIES), defined
                assert imports==(set().union(*DEMO_BODY_CALLS.values())-set(DEMO_HELPERS))|set(DEMO_BODY_DATA), (defined,imports)
                assert {s.name for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}=={'.tooie_demo_timing_helpers','.recomp_patch','.tooie_demo_timing_state','.reginfo','.MIPS.abiflags'}
                demo_helper_index=elf.get_section_index('.tooie_demo_timing_helpers')
                assert all(s['st_shndx']==demo_helper_index for s in syms if s.name in DEMO_HELPERS and s['st_info']['type']=='STT_FUNC'), 'Demo helpers stay in their section'
                demo_body_calls,demo_stop_sites=_whole_body_calls(elf,syms,DEMO_BODIES,'Demo')
                assert demo_body_calls==DEMO_BODY_CALLS and demo_stop_sites==0, (demo_body_calls,demo_stop_sites)
                for metadata in ['.reginfo','.MIPS.abiflags']:
                    assert elf.get_section_by_name(metadata)['sh_size']==24
                state=elf.get_section_by_name('.tooie_demo_timing_state')
                assert state['sh_type']=='SHT_PROGBITS' and state['sh_flags']&7==3 and state['sh_size']>0
            elif name=='camera_pools':
                assert set(defined)==set(['func_8001A3A0', 'func_8001A324', 'func_800BC690', 'func_800BC8A0'])
                assert imports==set(['heap_alloc', 'heap_free', 'func_8001A570', 'func_800A9800', 'func_8001A63C', 'func_800EA05C', 'func_800B5680', 'func_800EF410', 'func_800EEAA4', 'func_800EFA20', 'guMtxF2L', 'func_800EE7F8', 'D_8007BCD0', 'D_8007BCD4', 'D_8007BCD8', 'D_8007BCDC', 'D_8007BCE0', 'D_8007BCE4', 'D_8007BEDA', 'D_801282E0', 'D_8011A760', 'D_8011A7C0', 'tooie_camera_state', 'tooie_camera_main', 'tooie_camera_redirected', 'tooie_camera_matrix', 'tooie_camera_matrix_heap'])
            elif name in ('camera_emitters','camera_hook_leaves'):
                prior_object=source/(name+'_object_contract.json')  # Frozen emitter-seven-object-04/hook-leaves-object-02 definitions/imports.
                retired=BK_RETIRED_CAMERA_HELPERS if name=='camera_hook_leaves' else set()
                prior_record=json.loads(prior_object.read_text())
                assert set(defined)==(
                    (set(prior_record['definitions'])-retired)
                    |(({FEATHER_LEAF_PATCH}) if name=='camera_hook_leaves' and actor_palette else set())
                )
                expected_imports=(
                    set(prior_record['imports'])
                    |(
                        {'D_80127674','D_8012D500','D_8012D558','tooie_actor_palette_begin','tooie_actor_cpu_root_begin',FEATHER_LEAF_HELPER,'D_8012C960','D_8012CA18','osVirtualToPhysical'}|({'tooie_pre_background'} if pre_background else set())
                        if name=='camera_hook_leaves' and actor_palette else set()
                    )
                    |({'tooie_pre_background','D_80128780','D_80127658'} if name=='camera_emitters' and pre_background else set())
                )
                if name=='camera_hook_leaves':
                    # DD024's BK list node supersedes the feather bracket in this path; the retired DEFB0 leaf was this
                    # object's only tooie_actor_palette_begin caller (L06b-1a).
                    # L06b-7: nor is the camera CPU-root leaf, the only remaining user of cam_actor_camera_id's reads.
                    expected_imports=(expected_imports-{FEATHER_LEAF_HELPER,'D_8012CA18','tooie_actor_palette_begin','tooie_actor_cpu_root_begin','D_80127674','D_8012D500','D_8012D558','D_8012D508','tooie_pre_background'})|{'tooie_bk_list_begin','tooie_bk_list_end'}
                if name=='camera_emitters' and minimum_host:
                    # D_8012D470: original reticle compensation byte +0x23 read by HOST E42F0.
                    expected_imports|={'func_800A8984','func_800A8A04','func_800A8AD4','func_800A8AF0','func_80015D14','tooie_get_latched_widescreen_settings','D_80127674','D_8012D470'}
                assert imports==expected_imports, (name,imports^expected_imports)
            elif name=='camera_replay':
                assert set(defined)=={'func_800BC8F8','func_800BC948'}
                assert imports==set('func_800E42E4 func_800E4640 func_800BCC90 osWritebackDCache func_800E42A8 func_800CAA24 func_800E46E0 func_800E7FF8 func_800D674C func_800B2840 func_800B21CC func_800DF440 func_800DF830 func_800DF410 func_800DE498 D_80128390 D_8012839C D_8012D558 D_8012D508 D_801282E0 tooie_camera_state tooie_camera_redirected'.split()),imports
            elif name==CAMERA_STATE_UNIT:
                # Transition C: under BK only, the shared camera-owned admission predicate (lazy active -> latch
                # -> D_8012D508) lives in .tooie_camera_eligibility. The state and pool bytes are unchanged.
                # Its public-definition membership is the owner's (guest_build_inputs).
                assert defined==list(guest_build_inputs.definitions(name,{'TOOIE_BK_PIPELINE':True})) and imports==({'D_8012D508'}), (defined,imports)
            else:
                assert set(defined)==set(
                    ['func_800CA314', 'func_800CA334', 'func_800CA364', 'func_800CA384', 'func_800CA440', 'func_8010F9C0', 'func_8010FB34', 'func_8010FBD4', 'func_80110068', 'func_8010FD08'] if name=='camera_lifecycle'
                    else (['ncpod_entrypoint_12','ncpod_entrypoint_14'] if name=='camera_ncpod' else [])
                )
                assert imports==(
                    {'func_800CA6C0', 'func_800CA6F0', 'func_801150F8', 'func_800CA218', 'func_800CA2A8', '_ncpod_entrypoint_1', '_ncfixposrot_entrypoint_0', 'heap_alloc', '_ncfixposrot_entrypoint_1', 'func_80114C7C', 'tooie_camera_state', 'heap_free', 'func_80115324', 'func_801104F4', 'func_800139F8', 'defrag', 'func_800CA688', 'func_80110B68', 'func_80110FCC', 'D_80125970', 'func_800CAF34', 'func_800CA5F8', 'func_80110424', '_ncpod_entrypoint_0', 'func_80114BD4', 'aligned4_memcpy', 'func_80114CD4', 'func_800DA298', 'func_80115118', 'func_8010FC38'} if name=='camera_lifecycle'
                    else (set(['_ncpoddialog_entrypoint_3', '_ncpoducam_entrypoint_6', '_ncpodfixpos_entrypoint_1', '_ncpoddialog_entrypoint_2', '_ncpoducam_entrypoint_0', '_ncpodfixpos_entrypoint_0', 'ncpod_entrypoint_2', '_ncpoddialog_entrypoint_1', '_ncpoducam_entrypoint_7', '_ncpodfixpos_entrypoint_6', 'func_800A940C', 'func_8010FE14', 'func_800C5148', 'func_800C51A4', 'D_801276D0', 'D_8007BF10', 'tooie_camera_state']) if name=='camera_ncpod' else set())
                ),imports
            sections={s.name:{'type':s['sh_type'],'bytes':s['sh_size'],'alignment':s['sh_addralign']} for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
            if name in ('shadow_projection','camera_hook_leaves'):
                assert '.text' not in sections, 'Camera owners must not outline stray text'
                if name=='camera_hook_leaves':
                    assert set(sections)=={'.tooie_camera_helpers','.reginfo','.MIPS.abiflags'}|({'.recomp_patch'} if actor_palette else set()), 'Exact DD024 patch placement'
                calls=[]
                for sec in elf.iter_sections():
                    if sec['sh_type']!='SHT_REL':
                        continue
                    table=elf.get_section(sec['sh_link'])
                    code=elf.get_section(sec['sh_info']).data()
                    for item in sec.iter_relocations():
                        if item['r_info_type']!=4:
                            continue
                        offset=item['r_offset']
                        word=int.from_bytes(code[offset:offset+4],'big')
                        target=table.get_symbol(item['r_info_sym'])
                        if word>>26==3:
                            calls.append(target.name)
                        else:
                            owner=next(
                                s for s in syms
                                if s['st_shndx']==sec['sh_info'] and s['st_info']['type']=='STT_FUNC' and s['st_value']<=offset<s['st_value']+s['st_size']
                            )
                            destination=target['st_value']+((word&0x3FFFFFF)<<2)
                            assert (
                                word>>26==2
                                and target['st_shndx']==sec['sh_info']
                                and owner['st_value']<=destination<owner['st_value']+owner['st_size']
                            ), 'Only same-function local J control flow permitted'
                assert calls==(
                    # Selected BK: the model owner makes the shadow-project and palette calls; the shadow object has neither.
                    (
                        ([] if name in ('camera_hook_leaves','shadow_projection') else ['tooie_actor_palette_begin'])
                        +(['tooie_bk_list_begin','osVirtualToPhysical','tooie_bk_list_end'] if name=='camera_hook_leaves' else [])
                        if actor_palette else []
                    )
                    +(['tooie_bridge_required_stop'] if name=='shadow_projection' and required_stop else [])
                ), 'Exact separate actor begin JALs per selected owner'
            if name==CAMERA_STATE_UNIT:
                for sec in ['.tooie_camera_state','.tooie_camera_pools']:
                    assert elf.get_section_by_name(sec)['sh_type']=='SHT_PROGBITS'
                assert '.tooie_camera_eligibility' in sections and '.text' not in sections, ('Transition C camera eligibility placement',sections)
                owner=[s for s in syms if s.name==CAMERA_ELIGIBILITY]
                assert len(owner)==1 and owner[0]['st_info']['bind']=='STB_GLOBAL' and owner[0]['st_size']>0 and owner[0]['st_shndx']==elf.get_section_index('.tooie_camera_eligibility'), 'Transition C camera predicate'
            frames={}
            frame_record={}  # whole-body measured vs historical frames (provenance only)
            # Under BK the camera predicate's frame is recorded: the bk.o text helpers and D call it directly.
            if name in ('camera_hook_leaves','demo_timing','shadow_projection','camera_pre_background_slots') or (name==CAMERA_STATE_UNIT):
                for symbol in syms:
                    if symbol.name not in defined:
                        continue
                    code=elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value']+symbol['st_size']]
                    words=[int.from_bytes(code[i:i+4],'big') for i in range(0,len(code),4)]
                    frames[symbol.name]=max((0x10000-(w&0xffff) for w in words if w>>16==0x27bd and w&0x8000),default=0)
                    if symbol.name in PRE_BODIES+DEMO_BODIES:
                        # A whole guest body: its frame is this object's, measured in the supported form (not a bound value).
                        assert frames[symbol.name]==object_frame(symbol.name,words) and frames[symbol.name]>0, ('Whole body frame form',symbol.name)
                    if name=='camera_hook_leaves':
                        assert not any(w>>26==0 and w&63==9 for w in words), 'Camera owner must not add indirect JALR'
                    if name in ('demo_timing','shadow_projection','camera_pre_background_slots') and symbol.name not in PRE_BODIES+DEMO_BODIES:
                        combined_owner=name=='shadow_projection' and actor_palette and symbol.name=='tooie_shadow_de498'
                        assert frames[symbol.name]<=(32 if name in ('shadow_projection','camera_pre_background_slots') else 16), 'Compiled helper frame bound'
                        assert (
                            sum(w>>26==3 for w in words)==(
                                int(combined_owner)
                                +int(symbol.name=='tooie_shadow_de498')
                                +int(required_stop and symbol.name in ('tooie_shadow_complete',SHADOW_MV_HELPER))
                            )
                            and not any(w>>26==0 and w&63==9 for w in words)
                        ), 'Exact selected helper JAL/leaf bound'
                        assert not any(
                            (w>>26 in [15,32,33,35,36,37,40,41,43]) and ((w>>16&31)==28 if w>>26==15 else (w>>21&31)==28)
                            for w in words
                        ), 'Compiled demo helper GP dependency'
                    if name=='demo_timing' and symbol.name in DEMO_BODIES:
                        # O22: a whole demo body keeps its own measured frame, adds no indirect JALR and no GP use.
                        frame_record[symbol.name]=dict(measured=frames[symbol.name],recorded=DEMO_BODY_FRAMES_RECORDED[symbol.name],
                                                       equal=frames[symbol.name]==DEMO_BODY_FRAMES_RECORDED[symbol.name])
                        assert not any(w>>26==0 and w&63==9 for w in words), 'Demo body adds no indirect JALR'
                        assert not any(
                            (w>>26 in [15,32,33,35,36,37,40,41,43]) and ((w>>16&31)==28 if w>>26==15 else (w>>21&31)==28)
                            for w in words
                        ), 'Compiled demo body GP dependency'
                    if name=='camera_pre_background_slots' and symbol.name in PRE_BODIES:
                        # E/O21: a whole body keeps its own measured frame, adds no indirect JALR and no GP use.
                        frame_record[symbol.name]=dict(measured=frames[symbol.name],recorded=PRE_BODY_FRAMES_RECORDED[symbol.name],
                                                       equal=frames[symbol.name]==PRE_BODY_FRAMES_RECORDED[symbol.name])
                        assert not any(w>>26==0 and w&63==9 for w in words), 'PRE body adds no indirect JALR'
                        assert not any(
                            (w>>26 in [15,32,33,35,36,37,40,41,43]) and ((w>>16&31)==28 if w>>26==15 else (w>>21&31)==28)
                            for w in words
                        ), 'Compiled PRE body GP dependency'
            defs+=defined
            objects[name]={
                'sha256':h(object_path),
                'definitions':defined,
                'imports':sorted(imports),
                'allocated_sections':sections,
                'compile_argv':[str(x) for x in command],
                'frames':frames,
            }
            objects[name]['inputs']=owned_row.input_hashes()
            objects[name]['compiled']=owned_result['compiled']
            objects[name]['dependencies']=[str(path) for path in owned_result['dependencies']]
            if frame_record:
                objects[name]['frames_recorded']=frame_record
            # The object's own .rodata.cst4 words (measured), joined to its linked literal output below.
            cst4=elf.get_section_by_name('.rodata.cst4')
            objects[name]['literal_words']=[int.from_bytes(cst4.data()[i:i+4],'big') for i in range(0,cst4['sh_size'],4)] if cst4 is not None and cst4['sh_size'] else []
            if name=='camera_pre_background_slots':
                objects[name]['bodies']=list(PRE_BODIES)
                objects[name]['body_calls']={body:sorted(calls) for body,calls in pre_body_calls.items()}
                objects[name]['stop_sites']=pre_stop_sites
                objects[name]['literal_bytes']=pre_literal_bytes
            if name=='demo_timing':
                objects[name]['bodies']=list(DEMO_BODIES)
                objects[name]['body_calls']={body:sorted(calls) for body,calls in demo_body_calls.items()}
    demo=None;shadow=None;pre=None;host=None;graphics_rate=None;trot=None;modern_fps=None;text_layout=None;state_data=None;state_tail=None
    selected_shared=held.compile_objects(root,out,run,cpu_root=actor_palette,cpu625=cpu625,npc665=npc665,shared=True,backpack621=backpack621,hand862=backpack621 and shadow_coefficients,talon_trot_toggle=talon_trot_toggle,required_stop=required_stop,player_secondary=False,secondary_admit=False,bk_pipeline=True)
    lifecycle=selected_shared['lifecycle']
    if not npc665:
        # Camera player paid writes use the composed physical list, unlike the standalone bridge.
        for name in ('silo',)+(() if backpack621 else ('bone','leaf')):
            fresh=cpu_owner.facts(guest_build_inputs.camera_object_path(out,name))
            old=cpu_owner.facts(guest_build_inputs.camera_object_path(root/'build/windows-dev/baseline/render-bridge-silo-candidate',name))
            assert fresh['section_bytes']==old['section_bytes'] and fresh['relocations']==old['relocations'], ('NPC OFF exact shared object',name)
    # L06c-2: NPC665 stays selected under BK (raw, guest flags, receipt npc665_selected); only the retired BK-OFF
    # image linked its section (END) and 16-byte sidecar. A fresh BK tree carries no stale NPC object.
    if npc665:
        assert not (out/'npc665.o').exists() and not (out/'NPC665_UNQUALIFIED_LINK.json').exists(), 'L06c-2: stale NPC665 object/link record in a BK tree'
    fresh_lifecycle=cpu_owner.facts(guest_build_inputs.camera_object_path(out,guest_build_inputs.SILO_LIFECYCLE_ROLE))
    fresh_lifecycle['compile_argv']=lifecycle['compile_argv']
    # The owned lifecycle role's declared source and authored headers, as the Silo recipe recorded them.
    fresh_lifecycle['inputs']=dict(lifecycle['inputs'])
    # B2: the same latest lifecycle record's compiler custody, from the shared compile above.
    fresh_lifecycle['compiled']=lifecycle['compiled']
    fresh_lifecycle['dependencies']=list(lifecycle['dependencies'])
    # L06c-4: CPU625 stays selected under BK (raw, guest flags, BK/621 prerequisites); only the retired BK-OFF
    # image linked its section (retire) and 464-byte state. A fresh BK tree carries no stale CPU625 object.
    if not cpu625:
        previous=cpu_owner.facts(guest_build_inputs.camera_object_path(root/'build/windows-dev/baseline/render-bridge-silo-candidate',guest_build_inputs.SILO_LIFECYCLE_ROLE))
        assert fresh_lifecycle['section_bytes']['.recomp_patch']==previous['section_bytes']['.recomp_patch'] and fresh_lifecycle['relocations']==previous['relocations'], "OFF lifecycle exact text/relocations"
    else:
        calls=[x for x in fresh_lifecycle['relocations'] if x['target']=='tooie_cpu625_retire']
        # L06b-6: the BK lifecycle makes no CPU625 retirement call.
        assert not calls, "Exact lifecycle retire call relocations"
        assert not (out/'cpu625.o').exists(), 'L06c-4: stale CPU625 object in a BK tree'
    retire_calls=[row for row in fresh_lifecycle['relocations'] if row['target']=='tooie_trot_toggle_retire']
    assert len(retire_calls)==2*int(talon_trot_toggle) and all(row['kind']==4 for row in retire_calls), 'Exact Trot lifecycle retire calls'
    # L06c-3: backpack621 stays selected under BK (raw, guest flags, rate body, Hand862, Trot prerequisites);
    # only the retired BK-OFF image linked its section (retire) and 612-byte state. Under BK the owner compiles empty.
    b621_object=backpack_owner.compile_owner(root,out,run,flags,win)
    if backpack621:
        for name,before in protected_before.items():
            assert cpu_owner.facts(out/(name+'.o'))==before, ('621 unchanged existing owner object',name)
    if minimum_host:
        objects.update(host_owner.compile_objects(root,out,run,flags,win));defs += host_owner.HELPERS+[host_owner.PROJECTION]+host_owner.MUSIC_BODIES
    if backpack621:
        objects['graphics_rate']=rate_owner.compile_owner(root,out,run,flags,win);defs.append(rate_owner.BODY)
    if quiet_talon_trot:
        objects['quiet_talon_trot']=quiet_owner.compile_owner(root,out,run,flags,win);defs.append(quiet_owner.BODY)
    if talon_trot_toggle:
        objects['talon_trot_toggle']=trot_owner.compile_owner(root,out,run,flags,win)
        defs+=trot_owner.BODIES+trot_owner.HELPERS
    if first_person_aim:
        objects['modern_fps']=modern_owner.compile_owner(root,out,run,flags,win)
        defs+=modern_owner.BODIES+modern_owner.HELPERS
    if flap_flip_landing:
        objects['flap_flip_landing']=flip_owner.compile_owner(root,out,run,flags,win)
        defs.append(flip_owner.BODY)
    # Transition C (BK only): both explicit owner objects join the same ld.lld input list through objects.
    objects.update(compile_transition(root,out,run,flags))
    # D (BK only): the five menu objects join the same ld.lld input list through objects, after transition C's.
    objects.update(menu_owner.compile_owner(root,out,run,flags,win))
    # E (BK only): the one graphics unit joins the same ld.lld input list after D's five objects. It carries its
    # explicit HOST (minimum_host) and PLAYER_BOUNDARY (player_boundary) compile profile. Its native services are
    # absolute imports, which need the existing absolute-symbol codegen transport.
    assert minimum_host or npc665, 'E graphics native imports use the absolute-symbol codegen transport'
    objects.update(graphics_owner.compile_owner(root,out,run,flags,win,host=minimum_host,player_boundary=player_boundary))
    # G (BK only, automatic): the one overlay_patches unit joins the same ld.lld input list after E's object. Its two
    # native move services are absolute imports through the same absolute-symbol codegen transport.
    objects.update(overlay_owner.compile_owner(root,out,run,flags,win))
    # Model (BK only, automatic): the model_patches unit, then its nested model_geometry, model_sort, model_cull_lod,
    # player_model_patches and shadow_producer units, join the same ld.lld input list after G's object in that order,
    # with the explicit ACTOR_PALETTE/PRE_BACKGROUND booleans of this image. compile_owner returns the shadow object
    # after the player's; it is linked once through objects. They add no native import.
    objects.update(model_owner.compile_owner(root,out,run,flags,win,actor_palette=actor_palette,pre_background=pre_background))
    # F (HOST && BK, automatic): the one cutscene_patches unit joins the same ld.lld input list after the model's object,
    # with this image's explicit HOST/PLAYER_BOUNDARY/ACTOR_PALETTE profile. Its three helper calls are same-image guest
    # names; it adds no native import, state or literal.
    if minimum_host:
        objects.update(host_owner.compile_cutscene(root,out,run,flags,win,player_boundary=player_boundary,actor_palette=actor_palette))
    # New-owner path (PLAN 5.3): every selected generic catalogue unit joins the same ld.lld input list after F's object, in
    # catalogue order, compiled and checked from its row alone (compile_generic_units); no per-owner dispatch is written here.
    generic,generic_rows=compile_generic_units(root,out,run,flags,image_selection)
    objects.update(generic)
    # Selected force intent (PLAN 5.3 supported selection): the catalogue's force owners under this image's raw-side
    # booleans (selected_force; prepare_raw used the same predicate and this image checked those booleans against
    # RAW_BINDING above). It is never derived from objects or the link: every intended owner must be a compiled input and
    # no other force unit may be one, so an entirely missing selected object refuses here, before the link.
    force_intent=selected_force({name:image_selection[name] for name in guest_build_inputs.RAW_SELECTIONS})
    compiled_force=[unit_id for unit_id,unit in guest_build_inputs.UNITS.items() if unit.force_definitions and unit_id in objects]
    assert compiled_force==list(force_intent), ('Selected force owners: compiled inputs equal the catalogue selection',sorted(set(compiled_force)^set(force_intent)))
    heap=r/'build/windows-dev/baseline/heap-patch'
    # Every route takes Honey's actual producer record: its measured statics are a selected .text owner.
    honey,honey_record=prepare_honey_containment(root,output,run,npc665,backpack621,talon_trot_toggle,required_stop,return_record=True)
    selected_actor=selected_shared if actor_palette else None
    base_functions=list(held.GENERATED_FUNCTIONS)
    base_functions.remove(accepted.BRIDGE_FUNCTIONS[1])
    base_functions+=held.BK_HELPERS
    link_inputs=(
        [('boot',heap/'boot.o'),('core1',heap/'core1.o'),('heap',r/'generated/heap-patch-products/heap.o'),('honey',honey)]
        +[(n,guest_build_inputs.camera_object_path(out,n)) for n in (
            ['player']
            +['bk']
            +['actor','bone','pair','silo','leaf','lifecycle']
        )]
        # Every other linked object is an owned UNITS unit or camera role; an unknown name fails, never a guessed path.
        +[(n,guest_build_inputs.linked_object_path(out,n)) for n in objects]
    )
    inputs=[path for _,path in link_inputs]
    # One external spelling per input: the ld.lld.exe argument and its quoted selector in the effective script are identical.
    spelled=[(label,linker_path(path)) for label,path in link_inputs]
    script=out/SELECTED_SCRIPT
    _write_text_if_changed(script,selected_linker_script((source/'render_bridge.ld').read_text(),spelled),image_fresh)
    link_command=(
        [compiler.parent/'ld.lld.exe','-m','elf32btsmip','-T',linker_path(script),'-Map',linker_path(out/LINK_MAP),'--unresolved-symbols=ignore-all','--emit-relocs','--orphan-handling=error']
        +[spelling for _,spelling in spelled]
        +['-o',linker_path(out/'boot.elf')])
    if image_fresh is not None:
        # B2-19: after every actual compiler operation and check above, reuse is decided from the current true inputs,
        # the exact ordered link objects and argv, the corrected codegen argv and the complete owned products.
        image_codegen=[codegen_fp_generator(r,codegen_fp),out/'boot.toml']
        image_fields=_image_link_fields(
            image_fresh,link_command,image_codegen,inputs,
            [*owned_results,*objects.values(),*_image_shared_records(selected_shared),b621_object,honey_record],
            [*carrier_dependencies,*host_owner.cutscene_inputs(root,objects),*codegen_fp_owner.provenance(root,codegen_fp)],
            guest_build_inputs.patch_headers(root).record(),[row for _,row in owned_rows]+generic_rows,script)
        image_record=_image_success_holds(image_fresh,image_fields)
    if image_record is None:
        # A miss runs the same ld.lld command in the same place; the linked ELF checks below always run.
        run(link_command,'link.log')
    with (out/'boot.elf').open('rb') as stream:
        elf=ELFFile(stream)
        # Same-link attribution: the map this exact link wrote (a reused success binds it as a product of that link).
        contributions=link_contributions(out/LINK_MAP,spelled)
        symbols=image_symbols(elf)
        state=elf.get_section_by_name('.tooie_camera_state')
        pools=elf.get_section_by_name('.tooie_camera_pools')
        oldstate=elf.get_section_by_name('.tooie_render_bridge_state')
        if demo_timing:
            # O22 fix1: the two whole demo bodies are .recomp_patch replacements in the linked image, as the PRE bodies.
            assert all(symbols[n]['st_shndx']==elf.get_section_index('.recomp_patch') and symbols[n]['st_size']>0 for n in DEMO_BODIES), 'Demo whole bodies in .recomp_patch'
            section=elf.get_section_by_name('.tooie_demo_timing_helpers')
            storage=elf.get_section_by_name('.tooie_demo_timing_state')
            reloc=elf.get_section_by_name('.rel.tooie_demo_timing_helpers')
            kinds=[x['r_info_type'] for x in reloc.iter_relocations()] if reloc else []
            assert all(x in (4,5,6) for x in kinds), 'Demo helpers permit only local jumps and own-state HI16/LO16 relocations'
            # Demo: the measured extent of its one owned global, directly after its helpers. Its two words are typed at
            # their readers (demo fixture pending/active, graphics rate pending); no whole-state initializer approval.
            assert storage['sh_type']=='SHT_PROGBITS' and storage['sh_flags']&7==3 and storage['sh_size']>0 and storage['sh_addr']==section['sh_addr']+section['sh_size']
            assert symbols['tooie_demo_timing_state']['st_shndx']==elf.get_section_index(storage.name) and symbols['tooie_demo_timing_state']['st_value']==storage['sh_addr'] and symbols['tooie_demo_timing_state']['st_size']==storage['sh_size']
            assert all(symbols[n]['st_shndx']==elf.get_section_index('.tooie_demo_timing_helpers') and symbols[n]['st_size']>0 for n in DEMO_HELPERS)
            if reloc:
                table=elf.get_section(reloc['sh_link'])
                for item in reloc.iter_relocations():
                    target=table.get_symbol(item['r_info_sym'])
                    assert (target['st_shndx']==elf.get_section_index('.tooie_demo_timing_helpers')) if item['r_info_type']==4 else target.name=='tooie_demo_timing_state'
            demo=dict(rom=section['sh_addr']-0x80801000,ram=section['sh_addr'],size=section['sh_size'],index=elf.get_section_index('.tooie_demo_timing_helpers'),state=storage['sh_addr'],state_bytes=storage['sh_size'])
            demo_linked=storage.data()
        if shadow_fix:
            section=elf.get_section_by_name('.tooie_shadow_helpers')
            storage=elf.get_section_by_name('.tooie_shadow_state')
            assert storage['sh_type']=='SHT_PROGBITS' and storage['sh_size']>=56 and storage.data()[:8]==shadow_state[:8]; shadow_linked=storage.data()
            assert section['sh_addr']==((demo['state']+demo['state_bytes']+3)&~3) and storage['sh_addr']==section['sh_addr']+section['sh_size']
            assert all(symbols[n]['st_shndx']==elf.get_section_index('.tooie_shadow_helpers') and symbols[n]['st_size']>0 for n in shadow_helpers)
            reloc=elf.get_section_by_name('.rel.tooie_shadow_helpers')
            assert reloc
            table=elf.get_section(reloc['sh_link'])
            for item in reloc.iter_relocations():
                target=table.get_symbol(item['r_info_sym'])
                assert item['r_info_type'] in (4,5,6)
                if item['r_info_type']==4:
                    assert (
                        target['st_shndx']==elf.get_section_index('.tooie_shadow_helpers')
                        or (target.name=='tooie_bk_shadow_project' and target['st_shndx']==elf.get_section_index('.player_helper') and target['st_value']==symbols['tooie_bk_shadow_project']['st_value'])
                        or (actor_palette and target.name=='tooie_actor_palette_begin' and target['st_value']==symbols['tooie_actor_palette_begin']['st_value'])
                        or (required_stop and target.name=='tooie_bridge_required_stop' and target['st_shndx']=='SHN_ABS' and target['st_value']==SLOTS['tooie_bridge_required_stop'])
                    )
                else:
                    assert target.name in objects['shadow_projection']['imports']+['shadow_pending']
            shadow=dict(rom=section['sh_addr']-0x80801000,ram=section['sh_addr'],size=section['sh_size'],index=elf.get_section_index('.tooie_shadow_helpers'),state=storage['sh_addr'],state_bytes=storage['sh_size'],args=storage['sh_addr']+36,mv=0)
            shadow['helpers']=len(shadow_helpers)
        if pre_background:
            section=elf.get_section_by_name('.tooie_pre_background_helpers')
            storage=elf.get_section_by_name('.tooie_pre_background_state')
            # PRE: no native or fixture reader of its initial values exists; guest C initialization is authoritative. Kept:
            # loaded/writable storage of measured extent directly after its helpers.
            assert storage['sh_type']=='SHT_PROGBITS' and storage['sh_flags']&7==3 and storage['sh_size']>0 and storage['sh_addr']==section['sh_addr']+section['sh_size']
            assert all(symbols[n]['st_shndx']==elf.get_section_index('.tooie_pre_background_helpers') and symbols[n]['st_size']>0 for n in PRE_HELPERS)
            reloc=elf.get_section_by_name('.rel.tooie_pre_background_helpers')
            assert reloc
            table=elf.get_section(reloc['sh_link'])
            for item in reloc.iter_relocations():
                target=table.get_symbol(item['r_info_sym'])
                assert item['r_info_type'] in (4,5,6)
                if item['r_info_type']==4:
                    assert target['st_shndx']==elf.get_section_index('.tooie_pre_background_helpers')
                else:
                    assert target.name in objects['camera_pre_background_slots']['imports']
            # E/O21: the whole bodies are .recomp_patch replacements; the literal section holds exactly the object's pool.
            assert all(symbols[n]['st_shndx']==elf.get_section_index('.recomp_patch') and symbols[n]['st_size']>0 for n in PRE_BODIES), 'PRE whole bodies in .recomp_patch'
            literals=elf.get_section_by_name('.tooie_pre_background_literals')
            assert (literals['sh_size'] if literals else 0)==objects['camera_pre_background_slots']['literal_bytes'], 'PRE body literal extent'
            pre=dict(rom=section['sh_addr']-0x80801000,ram=section['sh_addr'],size=section['sh_size'],index=elf.get_section_index('.tooie_pre_background_helpers'),state=storage['sh_addr'],state_bytes=storage['sh_size'])
        if cpu625:
            cpu_owner.absent(elf)  # L06c-4: selected, no BK section/state/reference
        if minimum_host:
            prior_end=pre['state']+pre['state_bytes']
            host=host_owner.linked(elf,prior_end,objects['native_aspect_projection'])
        if npc665:
            npc_owner.absent(elf)  # L06c-2: selected, no BK section/sidecar/reference
        if backpack621:
            backpack_owner.absent(elf)  # L06c-3: selected, no BK section/state/reference
        if backpack621:
            assert host, 'The BK 621 rate state requires HOST (no CPU625, NPC665 or 621 section is linked)'
            graphics_rate=rate_owner.linked(elf)
        if talon_trot_toggle:
            trot=trot_owner.linked(elf)
        if first_person_aim:
            modern_fps=modern_owner.linked(elf,objects['modern_fps'])
        # One attribution authority: each selected .text owner's declared globals and its own object's measured statics,
        # keyed by link label; text_linked attributes every function to its same-link contribution (owners may share a
        # static name). Honey is always linked; its statics are measured by prepare_honey_containment.
        text_owners={'honey':dict(globals=set(),locals=set(honey_record['private']))}
        if trot:text_owners['talon_trot_toggle']=dict(globals=set(trot_owner.HELPERS),locals=set(objects['talon_trot_toggle']['object_contract']['private']))
        if modern_fps:text_owners['modern_fps']=dict(globals=set(modern_owner.HELPERS),locals=set(objects['modern_fps']['private']))
        if overlay_owner.UNIT in objects:text_owners[overlay_owner.UNIT]=dict(globals={overlay_owner.READY},locals=set(objects[overlay_owner.UNIT]['locals']))
        # Every other selected catalogue unit is a .text owner by its row alone: its declared non-force globals and its own
        # object's measured statics (record 'private'): transition C, D, E, the model and every generic owner. Modern FPS
        # (.recomp_patch bodies beside its helpers) and G (its record names statics 'locals') keep their rows above. A unit
        # whose object facts record no statics (camera_state's eligibility predicate, the force-only nested model
        # components and F) has no .text membership; text_linked refuses any .text contribution from it.
        for unit_id,record in objects.items():
            if unit_id in guest_build_inputs.UNITS and unit_id not in text_owners and 'private' in record:
                declared=guest_build_inputs.UNITS[unit_id]
                text_owners[unit_id]=dict(globals=set(declared.public_definitions)-set(declared.force_definitions),locals=set(record['private']))
        text_layout=text_linked(elf,contributions,text_owners)
        text_owned=owned_functions(elf,text_layout)
        state_data,state_tail=selected_state_tail(elf,contributions,host,trot,modern_fps)
        # L1-CODE E2: the FPS helper is no longer the last .text member; the tail transition C follows also covers .text.
        if text_layout and state_tail is not None:state_tail=max(state_tail,text_layout['ram']+text_layout['size'])
        if flap_flip_landing:
            assert symbols[flip_owner.BODY]['st_shndx']==elf.get_section_index('.recomp_patch')
        bk=None
        # The five BK states in this link: each its one owned initialized object with its header discriminator; extents
        # are the measured symbols' (L14-VR03 bk_text.inc included). Their image transport is checked against boot.bin.
        bk_linked=held.bk_state_extents(elf)
        assert all(symbols[n]['st_shndx']==elf.get_section_index('.player_helper') and symbols[n]['st_size']>0 for n in held.BK_HELPERS)
        # The bk.o text owner calls the actual camera-owned predicate in camera_state.o, never a second copy.
        assert CAMERA_ELIGIBILITY in selected_shared['bk']['imports'] and symbols[CAMERA_ELIGIBILITY]['st_shndx']==elf.get_section_index('.tooie_camera_eligibility'), 'BK text calls the camera eligibility owner'
        bk=dict(state=bk_linked['tooie_bk_state'][0],state_bytes=bk_linked['tooie_bk_state'][1],float=bk_linked['tooie_bk_float'][0],
                cut=bk_linked['tooie_bk_cut'][0],shadow=bk_linked['tooie_bk_shadow'][0],text=bk_linked['tooie_bk_text'][0],
                extents={owner:[address,size] for owner,(address,size,_) in bk_linked.items()})
        # L06c-3: the linked shared output sections (rom,ram,size,index) that the BK registry tuples must equal.
        bk['shared_elf']=[
            [s['sh_addr']-0x80801000,s['sh_addr'],s['sh_size'],elf.get_section_index(n)]
            for n in SHARED_ELF_SECTIONS for s in (elf.get_section_by_name(n),)
        ]
        transition=None;menu=None;graphics=None;overlay_callers=None;bk_model=None;cutscene=None
        assert modern_fps, 'Transition C appends after the BK tail (FPS literals; BK retires ckcopy)'
        menu_records={n:objects[n] for n in menu_owner.UNITS}
        # Shared force owners (P3-rem), from the one same-link attribution authority, before any owner reads its segment.
        # The template's one selected-input marker gives every selected input's .recomp_force_patch contribution, in link
        # order; attribute homes every function of the output in exactly one selected contribution (map order, each row's
        # own alignment, the output span; an unselected object refuses). The contribution's link label is the owner and
        # that unit's selected catalogue force intent (force_intent) the one declaration; force_groups proves each owner's
        # attributed names are exactly that declaration and one run of the section's names. Names, position, count, owner order and
        # each owner's span (its contribution rows) are measured; no owner reads a neighbour, a successor or the final row.
        shared_force_index=elf.get_section_index('.recomp_force_patch')
        shared_force_inputs=[row for row in contributions if row['output']=='.recomp_force_patch']
        shared_force_functions=sorted((s for s in elf.get_section_by_name('.symtab').iter_symbols() if s['st_shndx']==shared_force_index and s['st_info']['type']=='STT_FUNC'),key=lambda s:s['st_value'])
        shared_force_names=[s.name for s in shared_force_functions]
        shared_force_homes=attribute(shared_force_functions,shared_force_inputs,elf.get_section(shared_force_index),'P3-rem .recomp_force_patch')
        # The expected owners are force_intent (the catalogue under this image's raw-side selection, already equal to the
        # compiled inputs), never the attributed labels; an attributed contribution of any other input refuses.
        force_units=list(force_intent)
        foreign_force=sorted(str(label) for label in shared_force_homes if label not in force_units)
        assert not foreign_force, ('P3-rem: force replacements from an input with no declared force row',foreign_force)
        shared_force_members={unit_id:[s.name for s in sorted(shared_force_homes.get(unit_id,[]),key=lambda s:s['st_value'])] for unit_id in force_units}
        shared_force_owners=force_groups(shared_force_names,[(unit_id,force_intent[unit_id],shared_force_members[unit_id]) for unit_id in force_units])
        shared_force_spans={}
        for row in shared_force_inputs:
            if row['size']:
                low,high=shared_force_spans.get(row['label'],(row['address'],row['address']+row['size']))
                shared_force_spans[row['label']]=(min(low,row['address']),max(high,row['address']+row['size']))
        shared_force=dict(names=shared_force_names,owners=shared_force_owners,units=force_units,members=shared_force_members,
                          spans={label:(low,high-low) for label,(low,high) in shared_force_spans.items()})
        transition=transition_linked(elf,state_tail,{n:objects[n] for n in TRANSITION_OBJECTS},shared_force,text_owned,contributions)
        transition['force'].update(owners=shared_force['owners'],spans=shared_force['spans'],units=force_units,
                                   intent={unit_id:list(names) for unit_id,names in force_intent.items()})
        # D appends after the transition C tail: helper code, bounded literals, then initialized state.
        menu=menu_owner.linked(elf,transition['image_end'],menu_records,text_owned)
        # E appends after the D tail: bounded literals, then its state word. Its replacements are its attributed force members.
        graphics=graphics_owner.linked(elf,menu['image_end'],objects[graphics_owner.UNIT],shared_force,owned=text_owned)
        graphics_linked=elf.get_section_by_name('.tooie_graphics_state').data()
        # G appends after E's own tail (an empty component); the model's tail follows it and closes the image.
        overlay_callers=overlay_owner.linked(elf,graphics['image_end'],objects[overlay_owner.UNIT],shared_force,closes_image=model_owner.UNIT not in objects,owned=text_owned)
        # The model appends after G's context and closes the image: its helper section, then its bounded literals.
        bk_model=model_owner.linked(elf,overlay_callers['image_end'],objects[model_owner.UNIT],shared_force,owned=text_owned)
        # Model geometry: its five follow the model's one in the same force section and add no private section. The raw
        # binding retired exactly the thirteen graph rows and installed none.
        bk_model['geometry']=model_owner.geometry_linked(elf,objects[model_owner.GEOMETRY_UNIT],shared_force,bk_model['image_end'])
        retired_graph=[dict(func=f,pc=hex(pc),name=n) for f,pc,n in bk_graph_hooks.RETIRED_HOOKS if f!='func_800DE498']
        assert (raw_binding.get('model_geometry') is True and raw_binding.get('bk_graph_hook_pcs')==[]
                and sorted(raw_binding.get('model_geometry_replacements') or [])==sorted(bk_model['geometry']['force'])
                and raw_binding.get('bk_retired_graph_hooks')==retired_graph), 'Model geometry: raw retirement of the thirteen graph hooks matches the linked providers'
        bk_model['geometry'].update(retired_hooks=retired_graph,legacy_hook_count=0)
        # Model sort: its three follow the geometry five in the same force section, in measured object order, and add no
        # private section. The raw binding installs no sort hook or NOP edit and records the frozen retired inventory.
        bk_model['sort']=model_owner.sort_linked(elf,objects[model_owner.SORT_UNIT],shared_force,bk_model['image_end'])
        assert (raw_binding.get('model_sort') is True and raw_binding.get('bk_sort_hook_pcs')==[] and raw_binding.get('bk_sort_nop_pcs')==[]
                and sorted(raw_binding.get('model_sort_replacements') or [])==sorted(bk_model['sort']['force'])
                and raw_binding.get('bk_retired_sort_hooks')==model_owner.sort_retired_hooks()
                and raw_binding.get('bk_retired_sort_nops')==model_owner.sort_retired_nops()
                and sorted(raw_binding.get('sort_original_raw') or {})==sorted(model_owner.SORT_REPLACEMENTS)), 'Model sort: raw retirement of the nine sort hooks and twelve NOP edits matches the linked providers'
        bk_model['sort'].update(retired_hooks=model_owner.sort_retired_hooks(),retired_nops=model_owner.sort_retired_nops(),legacy_hook_count=0,legacy_nop_count=0)
        # Model cull/LOD: its eight follow the sort three in the same force section, in their exact object order, and add no
        # private section. The raw binding installs no predicate or graph-LOD hook, keeps no active pipeline row (the four
        # player resource-tier rows retired with the player owners) and records the nine retired rows and the eight clean
        # original raw rows.
        bk_model['cull']=model_owner.cull_linked(elf,objects[model_owner.CULL_UNIT],shared_force,bk_model['image_end'])
        retired_cull=[dict(func=f,pc=hex(pc),name=n) for f,pc,n in bk_pipeline_hooks.RETIRED_CULL_HOOKS]
        assert (raw_binding.get('model_cull_lod') is True and sorted(raw_binding.get('model_cull_lod_replacements') or [])==sorted(bk_model['cull']['force'])
                and raw_binding.get('bk_pipeline_hook_pcs')==[]
                and raw_binding.get('bk_retired_cull_hooks')==retired_cull
                and sorted(raw_binding.get('cull_original_raw') or {})==sorted(model_owner.CULL_REPLACEMENTS)), 'Model cull/LOD: raw retirement of the six predicate and three graph-LOD rows matches the linked providers'
        bk_model['cull'].update(retired_hooks=retired_cull,legacy_hook_count=0)
        # Model player: its six follow the cull/LOD eight in the same force section, in their exact object order, and add no
        # private section. DE448 and the four existing guest helpers keep their one same-image provider; the 44 original
        # functions (43 callees and the func_80092234 callback address) and the five tables stay external originals. The
        # raw binding installs no player or attachment hook and records the four player and two attachment retired rows
        # and the six clean original raw rows with their retired seams.
        bk_model['player'] = model_owner.player_linked(
            elf, objects[model_owner.PLAYER_UNIT], shared_force, bk_model['image_end'])
        retired_player = model_owner.player_retired_hooks()
        player_raw_rows = raw_binding.get('player_original_raw') or {}
        player_raw_matches = (
            raw_binding.get('player_model') is True
            and sorted(raw_binding.get('player_model_replacements') or []) == sorted(bk_model['player']['force'])
            and raw_binding.get('bk_pipeline_hook_pcs') == []
            and raw_binding.get('bk_attach_hook_pcs') == []
            and raw_binding.get('bk_retired_player_hooks') == retired_player
            and sorted(player_raw_rows) == sorted(model_owner.PLAYER_REPLACEMENTS))
        assert player_raw_matches, (
            'Model player: raw retirement of the four player and two attachment rows matches the linked providers')
        for func in model_owner.PLAYER_REPLACEMENTS:
            seams = [(hex(pc), name) for owner, pc, name in model_owner.PLAYER_RETIRED_HOOKS if owner == func]
            expected_row = dict(raw_equal=True, retired_seam_pcs=[pc for pc, _ in seams],
                                retired_wrappers=[name for _, name in seams])
            assert player_raw_rows[func] == expected_row, (
                'Model player: clean original raw row and its retired seams', func, player_raw_rows[func])
        bk_model['player'].update(retired_hooks=retired_player, legacy_hook_count=0)
        # Model shadow producer: its nine follow the player six in the same force section, in their exact object order, and
        # add no private section; their one literal pool is the second contribution to the existing model literal section.
        # DE448 keeps its one same-image provider, the eight existing helper services one same-image provider each, and the
        # original callees and data stay external. The raw binding installs no producer, light or compositor shadow
        # transport and records the sixteen retired rows, the three retired optional observations and the nine clean
        # original raw rows with their retired seams.
        bk_model['shadow'] = model_owner.shadow_linked(
            elf, objects[model_owner.SHADOW_UNIT], shared_force, bk_model['image_end'])
        retired_shadow = model_owner.shadow_retired_hooks()
        shadow_raw_rows = raw_binding.get('shadow_original_raw') or {}
        retired_shadow_observations = raw_binding.get('bk_retired_shadow_observations') or []
        observation_identities = [(row.get('func'), row.get('pc'), row.get('name'), row.get('reason'))
                                  for row in retired_shadow_observations]
        expected_observation_identities = [(func, hex(pc), name, SHADOW_BK_OBSERVATION_REASON)
                                           for func, pc, name in SHADOW_BK_RETIRED_OBSERVATIONS]
        observation_flags_recorded = all(type(row.get('shadow_observer')) is bool for row in retired_shadow_observations)
        shadow_raw_matches = (
            raw_binding.get('shadow_producer') is True
            and sorted(raw_binding.get('shadow_producer_replacements') or []) == sorted(bk_model['shadow']['force'])
            and raw_binding.get('bk_shadow_attach_hook_pcs') == []
            and raw_binding.get('bk_retired_shadow_hooks') == retired_shadow
            and observation_identities == expected_observation_identities
            and observation_flags_recorded
            and sorted(shadow_raw_rows) == sorted(model_owner.SHADOW_REPLACEMENTS))
        assert shadow_raw_matches, (
            'Model shadow: raw retirement of the sixteen transports and three optional observations matches the linked providers')
        for func in model_owner.SHADOW_REPLACEMENTS:
            seams = [(hex(pc), name) for owner, pc, name in model_owner.SHADOW_RETIRED_HOOKS if owner == func]
            expected_row = dict(raw_equal=True, retired_seam_pcs=[pc for pc, _ in seams],
                                retired_wrappers=[name for _, name in seams], observers=[])
            assert shadow_raw_rows[func] == expected_row, (
                'Model shadow: clean original raw row, its retired seams and no co-located observer', func,
                shadow_raw_rows[func])
        bk_model['shadow'].update(retired_hooks=retired_shadow, retired_observations=retired_shadow_observations,
                                  legacy_hook_count=0)
        if minimum_host:
            cutscene=host_owner.cutscene_linked(elf,objects[host_owner.CUTSCENE_UNIT],shared_force)
            assert (raw_binding.get('cutscene_providers') is True and raw_binding.get('host_hook_functions')==[]
                    and sorted(raw_binding.get('cutscene_provider_functions') or [])==sorted(cutscene['force'])), 'F: raw retirement of the three HOST transports matches the linked providers'
            cutscene.update(retired_hooks=[dict(func=f,pc=hex(pc)) for f,pc,_ in host_hooks.HOOKS],legacy_hook_count=0)
        # The camera state: the current linked bytes of camera_state.c's tooie_camera_state are its initializer
        # authority (transported to boot.bin below). Checked here: its typed contract only - one writable PROGBITS
        # section holding exactly the one object at the shared ABI extent, the protocol magic/layout its native and guest
        # readers check, and a first record id inside the shared id space. No other initial value is approved here.
        camera_contract=camera_state_contract(root)
        camera_symbol=symbols['tooie_camera_state']
        assert (state['sh_type']=='SHT_PROGBITS' and state['sh_flags']&7==3 and state['sh_addr']%4==0
                and camera_symbol['st_info']['type']=='STT_OBJECT' and camera_symbol['st_shndx']==elf.get_section_index('.tooie_camera_state')
                and camera_symbol['st_value']==state['sh_addr'] and camera_symbol['st_size']==state['sh_size']==camera_contract['TOOIE_CAMERA_STATE_BYTES']), \
            ('camera state is one writable linked object at the shared ABI extent',state['sh_size'],camera_symbol['st_size'])
        camera_linked=state.data()
        camera_word=lambda index:int.from_bytes(camera_linked[camera_contract['control_offset']+4*index:camera_contract['control_offset']+4*index+4],'big')
        cf=camera_contract['control_fields']
        assert camera_word(cf['magic'])==camera_contract['TOOIE_CAMERA_MAGIC'] and camera_word(cf['layout'])==camera_contract['TOOIE_CAMERA_LAYOUT'], \
            'camera state protocol header (magic, layout)'
        assert camera_contract['TOOIE_CAMERA_ID_FIRST']<=camera_word(cf['next_id'])<camera_contract['TOOIE_CAMERA_ID_END'], \
            'first camera record id (control.next_id) inside the shared id space'
        # First use: the guest rejects a zero or exhausted (0xFFFFFFFF) birth/session/serial counter (camera_internal.h,
        # camera_internal_02.h, camera_request_internal.h); the initial counters must be usable, not a particular value.
        assert all(camera_word(cf[n]) not in (0,0xFFFFFFFF) for n in ('next_birth','next_session','next_serial')), \
            'camera next_birth/next_session/next_serial start usable (nonzero, not exhausted)'
        assert all(state['sh_addr']+state['sh_size']<=other['sh_addr'] or other['sh_addr']+other['sh_size']<=state['sh_addr']
                   for other in (pools,oldstate)), 'camera state does not overlap the pools or the bridge state'
        # Camera literal outputs hold exactly the words their input objects compiled (equal words may merge): read-only,
        # word-sized, inside the summed input bytes and the image. No historical value or byte count is approved.
        for output_name,owners in (('.tooie_camera_constants',('camera_lifecycle',)),('.tooie_camera_ncpod_constants',('camera_ncpod',)),
                                   ('.tooie_camera_pool_constants',('camera_pools','camera_emitters'))):
            pool=elf.get_section_by_name(output_name);words=[w for owner in owners for w in objects[owner]['literal_words']]
            content=pool.data() if pool is not None else b''
            assert (len(content)%4==0 and len(content)<=4*len(words) and (not content or (not pool['sh_flags']&4 and pool['sh_addr']+len(content)<=0x81000000))
                    and {int.from_bytes(content[i:i+4],'big') for i in range(0,len(content),4)}==set(words)), ('camera literal output holds exactly its inputs\' words',output_name)
        # The pools' linked bytes are their initializer authority (camera_state.c zero-initializes them today); boot.bin
        # carries them unchanged (checked against the image below). Capacity/order/ownership are checked by the arena asserts.
        assert pools['sh_type']=='SHT_PROGBITS' and pools['sh_flags']&7==3 and len(pools.data())==1197832
        pool_linked=(pools['sh_addr'],pools.data())
        # The linked bridge state: one section of the current ABI size (render_bridge.h TOOIE_BRIDGE_STATE_BYTES, also the
        # native validate_bridge_image/verify_guest_binding extent) whose header words (magic, layout) are the protocol its
        # native and guest readers check. Every other initial value is the guest C initializer's; no Python image of it.
        # The retired layout-3 standalone image stays recorded by its LEGACY_STANDALONE_* facts in the receipt.
        assert oldstate['sh_type']=='SHT_PROGBITS' and oldstate['sh_flags']&7==3 and oldstate['sh_size']==BRIDGE_STATE_BYTES and oldstate.data()[:8]==bytes.fromhex('42524731')+BRIDGE_LAYOUT.to_bytes(4,'big')
        addresses={n:symbols[n]['st_value'] for n in ['tooie_camera_state','tooie_camera_main','tooie_camera_redirected','tooie_camera_matrix','tooie_camera_matrix_heap','tooie_render_bridge_state']}
        assert addresses['tooie_camera_main']%16==0 and addresses['tooie_camera_redirected']%16==0 and addresses['tooie_camera_matrix']%16==0
        assert symbols['tooie_camera_main']['st_size']==753024 and symbols['tooie_camera_redirected']['st_size']==60800
        # CAMERA-HEAP-RESIDENCY: the two resident matrix arenas (2 x 0x2EE00) and their two heap placeholder words are
        # intra-image data objects of the pool section, after the redirected pools; MAIN stays at the section start.
        assert symbols['tooie_camera_matrix']['st_size']==384000 and symbols['tooie_camera_matrix_heap']['st_size']==8
        pool_order=('tooie_camera_main','tooie_camera_redirected','tooie_camera_matrix','tooie_camera_matrix_heap')
        assert all(symbols[n]['st_info']['type']=='STT_OBJECT' and symbols[n]['st_shndx']==elf.get_section_index('.tooie_camera_pools')
                   for n in pool_order), 'Camera pool objects are defined data in .tooie_camera_pools'
        ranges=sorted([
            (addresses['tooie_camera_main'],addresses['tooie_camera_main']+753024),
            (addresses['tooie_camera_redirected'],addresses['tooie_camera_redirected']+60800),
            (addresses['tooie_camera_matrix'],addresses['tooie_camera_matrix']+384000),
            (addresses['tooie_camera_matrix_heap'],addresses['tooie_camera_matrix_heap']+8)
        ])
        assert [start for start,_ in ranges]==[addresses[n] for n in pool_order], 'Camera pool object order'
        assert all(ranges[i][1]==ranges[i+1][0] for i in range(3)) and ranges[0][0]==pools['sh_addr'] and \
            ranges[-1][1]==pools['sh_addr']+pools['sh_size'] and ranges[-1][1]<=0x81000000, 'Camera pool objects fill the section'
        data=silo_data_symbols(boot_owner.data_symbols())
        existing=[s for sec in data['section'] for s in sec.get('symbols',[])]
        assert not any(s['name']=='D_80125970' or s['vram']==0x80125970 for s in existing)
        data['section'][0]['symbols'].append(dict(name='D_80125970',vram=0x80125970))
        for name,address in [('D_801276D0',0x801276D0),('D_8007BF10',0x8007BF10)]:
            assert not any(s['name']==name or s['vram']==address for s in existing)
            data['section'][0]['symbols'].append(dict(name=name,vram=address))
        music_data=minimum_host and 'D_80079FA0' in objects['music_gain']['imports']
        if music_data:
            host_owner.music_data_identity(root)
        for name in (
            ['D_8007BCD0', 'D_8007BCD4', 'D_8007BCD8', 'D_8007BCDC', 'D_8007BCE0', 'D_8007BCE4', 'D_8007BEDA', 'D_801282E0', 'D_8011A760', 'D_8011A7C0','D_8012D500','D_8012D504','D_8012D554','D_8012D558','D_8012D508','D_80127674','D_80132DCC','D_80127EF4','D_80127658','D_80128390','D_8012839C']
            +(['D_80132E9C','D_80135490','D_801354B0','D_8012C9B0'] if shadow_fix else [])
            +(['D_8012C850'] if shadow_coefficients else [])
            +(['D_80128770','D_80128780'] if pre_background else [])
            # O22: the two whole demo bodies' original core1 data words.
            +(sorted(DEMO_BODY_DATA) if demo_timing else [])
            +(['D_80079FA0'] if music_data else [])
            +(['D_8012D470'] if minimum_host else [])
            +['D_8012C964','D_8012C978','D_8012AB40']  # D_8012AB40: absolute core transition registry (C)
            # D's absolute core data; a name already listed above is only checked again, never added twice.
            +list(menu_owner.ABSOLUTE_DATA)
            # E's seven original core data names. Existing owners (D_80127658, D_8007BCD0 and D_8007BEDA above) are only
            # checked again; the rest bind once to their absolute original address. Arrays/cursors are not guest state.
            +list(graphics_owner.DATA)
            # G's original count/list/busy/cursor, ROM-table-base and allocation-side-override names bind once to
            # their root-qualified absolute addresses. The cursor alias D_80117C68 is the original .data+8 word,
            # never patch data.
            +list(overlay_owner.DATA)
            # The model's original data names (ACTOR-conditional); existing owners are only checked again. Names only:
            # no table or content is materialized, and typed base views stay root qualifications.
            +list(model_owner.data_names(actor_palette))
            # Model geometry's five original names: existing assignments (D_8012C948, D_8012CEA8) are only checked again;
            # missing ones (notably D_8012CEAC = D_8012CEA8 + 4) are added once.
            +list(model_owner.GEOMETRY_DATA)
            # Model sort's fifteen original names: existing assignments are only checked again; missing ones are added once.
            +list(model_owner.SORT_DATA)
            # Model cull/LOD's seven original names: existing assignments (D_8012C948, D_8012CE58, D_8012CE98) are only checked
            # again; missing ones are added once.
            +list(model_owner.CULL_DATA)
            # Model player's five original table names: imported identities bound once to their original absolute address
            # (existing assignments are only checked again). Names only: no table, length or content is materialized.
            +list(model_owner.PLAYER_DATA)
            # Model shadow's seven original data names: D_80127658 keeps its existing row (only checked again); the six others
            # are added once. Names only: no table, length or content is materialized.
            +list(model_owner.SHADOW_DATA)
            # F's two resident cutscene names (HOST && BK), each bound once to its original absolute address. The ticker
            # table is ROM-qualified in its reference section below, never here.
            +(list(host_owner.CUTSCENE_RESIDENT_DATA) if minimum_host else [])
        ):
            address=int(name[2:],16)
            owners=[x for sec in data['section'] for x in sec.get('symbols',[]) if x['name']==name or x['vram']==address]
            if owners:
                assert owners==[dict(name=name,vram=address)],owners
            else:
                data['section'][0]['symbols'].append(dict(name=name,vram=address))
        if npc665:
            for name in sorted(npc_owner.IMPORTS):
                if not name.startswith('D_'):
                    continue
                address=int(name[2:],16)
                owners=[x for sec in data['section'] for x in sec.get('symbols',[]) if x['name']==name or x['vram']==address]
                if owners:
                    assert owners==[dict(name=name,vram=address)],owners
                else:
                    data['section'][0]['symbols'].append(dict(name=name,vram=address))
        assert not any(x['name']=='widescreen_enabled' or x['vram']==0x800799B8 for sec in data['section'] for x in sec.get('symbols',[]))
        data['section'][0]['symbols'].append(dict(name='widescreen_enabled',vram=0x800799B8))
        if minimum_host:
            assert not any(x['name']=='D_80041710' or x['vram']==0x80041710 for sec in data['section'] for x in sec.get('symbols',[]))
            data['section'][0]['symbols'].append(dict(name='D_80041710',vram=0x80041710))
        # Transition C: one ROM-qualified original .gctransitionDll data section (selected reference section 666).
        # The names never become absolute globals in section 0. The four names import as HI16/LO16 offsets
        # 0x10CC through 0x10E8.
        identity=TRANSITION_DATA_SECTION
        reference=[(i,s) for i,s in enumerate(toml.loads((r/'config/selected.syms.toml').read_text())['section']) if s['name']==identity['name'] or s.get('rom')==identity['rom']]
        assert len(reference)==1 and reference[0][0]==identity['index'] and all(reference[0][1][k]==identity[k] for k in ('name','rom','vram','size')), ('Transition C reference data section',[(i,s['name']) for i,s in reference])
        for name,address in TRANSITION_DATA.items():
            assert identity['vram']<=address<identity['vram']+identity['size'], name
            assert not any(x['name']==name for sec in data['section'] for x in sec.get('symbols',[])), ('Transition C duplicate data owner',name)
            assert not any(x['vram']==address for x in data['section'][0].get('symbols',[])), ('Transition C absolute data conflict',name)
        owners=[sec for sec in data['section'] if sec.get('name')==identity['name'] or sec.get('rom')==identity['rom']]
        assert len(owners)<=1 and data['section'][0] not in owners, 'Transition C unique ROM-qualified data section'
        if owners:
            assert all(owners[0].get(k)==identity[k] for k in ('name','rom','vram','size')), ('Transition C conflicting data section',owners[0])
            assert not any(x['vram'] in TRANSITION_DATA.values() for x in owners[0].get('symbols',[])), 'Transition C conflicting data owner'
            owners[0].setdefault('symbols',[]).extend(dict(name=n,vram=a) for n,a in TRANSITION_DATA.items())
        else:
            data['section'].append(dict(name=identity['name'],rom=identity['rom'],vram=identity['vram'],size=identity['size'],symbols=[dict(name=n,vram=a) for n,a in TRANSITION_DATA.items()]))
        # D: the three fxdialog BSS aliases, ROM-qualified in original overlay section 717.
        menu_owner.bind_original_data(data,toml.loads((r/'config/selected.syms.toml').read_text())['section'])
        # E: each original core data name keeps exactly its one existing identity (no second owner).
        graphics_owner.data_identity(data)
        # G: each original overlay data name keeps exactly its one absolute identity (no second owner).
        overlay_owner.data_identity(data)
        # Model: each original data name keeps exactly its one absolute identity (no second owner).
        model_owner.data_identity(data,actor_palette)
        # Model geometry: each of its five original data names keeps one absolute identity; D_8012CEAC = D_8012CEA8 + 4.
        model_owner.geometry_data_identity(data)
        # Model sort: each of its fifteen original data names keeps one absolute identity (names only; views stay facts).
        bk_model['sort']['data']=model_owner.sort_data_identity(data)
        # Model cull/LOD: each of its seven original data names keeps one absolute identity (names only; views stay facts).
        bk_model['cull']['data']=model_owner.cull_data_identity(data)
        # Model player: each of its five original table names keeps one absolute identity (names only; views stay facts).
        bk_model['player']['data'] = model_owner.player_data_identity(data)
        # Model shadow: each of its seven original data names keeps one absolute identity (names only; views stay facts).
        bk_model['shadow']['data'] = model_owner.shadow_data_identity(data)
        # F (HOST && BK): re-attest the original/reference rows, then bind the ticker table once, ROM-qualified in its
        # selected reference section 414 (never section 0); the two resident names keep their one absolute row.
        if minimum_host:
            assert cutscene, 'F cutscene providers are linked before their data binding'
            cutscene['references']=host_owner.cutscene_references(root,r/'config/selected.syms.toml')
            cutscene['data']=host_owner.bind_cutscene_data(data,toml.loads((r/'config/selected.syms.toml').read_text())['section'])
        data_bytes=_emitted_text(toml.dumps(data))
        if image_fresh is not None:
            # The recomputed derived data must equal its recorded/current bound bytes before a claimed hit skips codegen.
            image_data=_image_bound(image_fresh,image_record,'data_sha256','data.syms.toml',data_bytes)
        _write_bytes_if_changed(out/'data.syms.toml',data_bytes,image_fresh)
        # N64Recomp resolves every configured path against this file's directory, so the configuration carries no
        # checkout location and its bound digest is the same wherever the checkout lives.
        config={'input':{
            'elf_path':'boot.elf',
            'output_func_path':'.',
            'single_file_output':True,
            'func_reference_syms_file':Path(os.path.relpath(r/'config/selected.syms.toml',out)).as_posix(),
            'data_reference_syms_files':['data.syms.toml'],
            'output_binary_path':'boot.bin',
            'strict_patch_mode':True,
            'unpaired_lo16_warnings':False,
            'recomp_include':'#include "recomp.h"'
        }}
    # Existing absolute native-import transport: declarations plus named calls to 0x8F00xxxx symbols.
    if minimum_host or npc665:
        config['input']['use_absolute_symbols']=True
        config['input']['recomp_include']+='\n#include \"minimum_host_imports.h\"'
    config_bytes=_emitted_text(toml.dumps(config))
    if image_fresh is not None:
        # The recomputed config must equal its recorded/current bound bytes; a claimed hit never trusts an old record.
        image_config=_image_bound(image_fresh,image_record,'config_sha256','boot.toml',config_bytes)
    _write_bytes_if_changed(out/'boot.toml',config_bytes,image_fresh)
    if image_fresh is None:
        run([codegen_fp_generator(r,codegen_fp),out/'boot.toml'],'codegen.log')
    elif image_record is None:
        # A miss runs the same corrected N64Recomp command; every table/body/image/layout check below always runs.
        run(image_codegen,'codegen.log')
    # Recompiler traversal order is not address order (same-image calls can emit a later body early).
    # Authenticate every replacement against the ELF; the generated lookup table keeps N64Recomp's order.
    patch_section=symbols['boot_osInitialize']['st_shndx']
    patch_names=[name for name in base_functions+defs if symbols[name]['st_shndx']==patch_section]
    patch_table=accepted.authenticate_function_table(out/'boot.elf',out/'recomp_overlays.inl','.recomp_patch',patch_names)
    cpu_table=None
    host_table=accepted.authenticate_function_table(out/'boot.elf',out/'recomp_overlays.inl','.baseline_host_helpers',host_owner.HELPERS) if host else None
    npc_table=None
    # L1-CODE: one authenticated table for the shared .text output: every function text_linked attributed to a selected
    # link input, globals by their exact names and statics by their ROM-suffixed codegen names (local_rom_base is the
    # image ORIGIN). Each owner's tables() then checks its own rows by codegen name.
    text_table=accepted.authenticate_function_table(out/'boot.elf',out/'recomp_overlays.inl','.text',text_layout['names'],local_rom_base=0x80801000) if text_layout else None
    assert not text_table or text_table['local_names']==text_layout['local_names'], ('.text locals are the attributed owners\' measured statics',text_table and text_table['local_names'])
    backpack_table=None
    ckcopy_table=None
    transition_tables=None
    if transition:
        # Transition C: the exact appended tables. Local helpers carry their codegen names, derived from their
        # actual ELF location.
        overlay=(out/'recomp_overlays.inl').read_text();transition_tables={}
        for key,section_name in TRANSITION_SECTIONS:
            part=transition[key]
            transition_tables[key]=accepted.authenticate_function_table(out/'boot.elf',out/'recomp_overlays.inl',section_name,part['names'],local_rom_base=0x80801000)
            match=re.search(r'static RelocEntry section_%d_%s_relocs\[\] = \{(.*?)\n\};'%(part['index'],section_name.lstrip('.')),overlay,re.S)
            assert match, ('Transition C relocation table',section_name)
            part['relocs']=match[1].count('.offset')
        # Transition text: the helpers are rows of the one authenticated shared .text table above, each exactly once at its
        # linked offset, the statics under their ROM-suffixed names. Owner filter: other owners' rows and locals are not
        # this owner's; no table of its own is emitted.
        part=transition['helpers'];rows={row['name']:row for row in text_table['members']}
        assert text_table['section']=='.text' and text_table['index']==part['text_index']==text_layout['index'], ('Transition helper table is .text',text_table['section'])
        for name in part['names']:
            assert name in rows and part['addresses'][name]-text_layout['ram']==rows[name]['offset'], ('Transition helper is a .text table member at its linked offset',name)
        own={name:source for name,source in text_table['local_names'].items() if name in part['local_names']}
        assert own==part['local_names'], ('Transition: its source statics are .text locals by their ROM-suffixed names',own)
        transition_tables['helpers']=dict(section='.text',names=list(part['names']))
        assert transition['force']['relocs']>=transition['rom_data_relocations']-transition['rom_data_text'], 'gctransitionDll data references in the force section stay ROM-qualified relocations'
    transition_names=(transition['force']['names']+transition['helpers']['names']) if transition else []
    menu_tables=None;menu_names=[]
    graphics_tables=None;graphics_names=[]
    overlay_callers_tables=None;overlay_callers_names=[]
    model_tables=None;model_names=[]
    if menu:
        # D (MENU-text): its helpers are rows of the one authenticated shared .text table above, each exactly once at its
        # linked offset, the statics under their ROM-suffixed names. Owner filter; no table of its own is emitted.
        part=menu['helpers'];rows={row['name']:row for row in text_table['members']}
        assert text_table['section']=='.text' and text_table['index']==part['index']==text_layout['index'], ('D helper table is .text',text_table['section'])
        for name in part['names']:
            assert name in rows and part['addresses'][name]-text_layout['ram']==rows[name]['offset'], ('D helper is a .text table member at its linked offset',name)
        own={name:source for name,source in text_table['local_names'].items() if name in part['local_names']}
        assert own==part['local_names'], ('D: its source statics are .text locals by their ROM-suffixed names',own)
        menu_tables=dict(helpers=dict(section='.text',names=list(part['names'])))
        menu_names=list(part['names'])
        if graphics:
            # E (L1-CODE E2): its two locals are members of the authenticated shared .text table above, under their codegen
            # names. E's two force replacements are authenticated with the shared force table above.
            graphics_tables=graphics_owner.tables(graphics,text_layout,text_table)
            graphics_names=list(graphics['helpers']['names'])
            if overlay_callers:
                # G (L2-B-text): its two helpers are members of the authenticated shared .text table above. G's two
                # replacements are authenticated with the shared force table above.
                overlay_callers_tables=overlay_owner.tables(overlay_callers,text_layout,text_table)
                overlay_callers_names=list(overlay_callers['helpers']['names'])
                if bk_model:
                    # Model: the exact appended helper table; its locals carry their codegen names. Its replacement is
                    # authenticated with the shared force table above; its literals have no table.
                    model_tables=model_owner.tables(bk_model,text_layout,text_table)
                    model_names=list(bk_model['helpers']['names'])
    if demo:
        overlay=(out/'recomp_overlays.inl').read_text()
        match=re.search(r'static RelocEntry section_%d_tooie_demo_timing_helpers_relocs\[\] = \{(.*?)\n\};'%demo['index'],overlay,re.S)
        assert match
        demo['relocs']=match[1].count('.offset')
        assert demo['relocs']==0, 'Internal guest jumps must remain translated local control flow'
    if shadow:
        overlay=(out/'recomp_overlays.inl').read_text()
        match=re.search(r'static RelocEntry section_%d_tooie_shadow_helpers_relocs\[\] = \{(.*?)\n\};'%shadow['index'],overlay,re.S)
        assert match
        shadow['relocs']=match[1].count('.offset')
        assert shadow['relocs']==int(required_stop)*(1+shadow['mv']), 'Only the selected native required-stop import relocates'
    if pre:
        overlay=(out/'recomp_overlays.inl').read_text()
        match=re.search(r'static RelocEntry section_%d_tooie_pre_background_helpers_relocs\[\] = \{(.*?)\n\};'%pre['index'],overlay,re.S)
        assert match
        pre['relocs']=match[1].count('.offset')
        assert pre['relocs']==0
    binary=(out/'boot.bin').read_bytes()
    # boot.bin carries the camera pools' current linked bytes unchanged.
    assert binary[pool_linked[0]-0x80801000:pool_linked[0]-0x80801000+len(pool_linked[1])]==pool_linked[1], \
        'camera pool image bytes are their current linked initializer'
    # boot.bin carries the camera state's current linked C bytes unchanged.
    assert binary[addresses['tooie_camera_state']-0x80801000:addresses['tooie_camera_state']-0x80801000+len(camera_linked)]==camera_linked, \
        'camera state image bytes are its current linked initializer'
    if bk:
        # The BK states' current linked bytes are their initializer authority; boot.bin must carry them unchanged.
        for owner,(address,size,linked) in bk_linked.items():
            assert address-0x80801000+size<=len(binary) and binary[address-0x80801000:address-0x80801000+size]==linked, \
                ('BK state image bytes are its current linked initializer',owner)
    if shadow:
        assert binary[shadow['state']-0x80801000:shadow['state']-0x80801000+shadow['state_bytes']]==shadow_linked, \
            'shadow state image bytes are its current linked initializer'
    if graphics:
        assert binary[graphics['state']-0x80801000:graphics['state']-0x80801000+graphics['state_bytes']]==graphics_linked, \
            'E state image bytes are its current linked initializer'
    # The image ends at the last linked owner, checked from the newest append back to the pool extent.
    # The camera-state linked-bytes comparison (before the BK loop) is C's camera row and stays outside D.
    assert len(binary)==(
        bk_model['image_end'] if bk_model
        else overlay_callers['image_end'] if overlay_callers
        else graphics['image_end'] if graphics
        else menu['image_end'] if menu
        else transition['image_end'] if transition
        else state_tail if state_tail is not None
        else host['image_end'] if host
        else pre['state']+pre['state_bytes'] if pre
        else shadow['state']+shadow['state_bytes'] if shadow
        else demo['state']+demo['state_bytes'] if demo
        else ranges[-1][1]
    )-0x80801000
    if state_data:
        # The current linked ELF .data bytes are the initializer authority, compared plainly; boot.bin is then the PE gate's
        # embedded payload. A mismatch names the differing words and the .rel.data sites as diagnosis; nothing is masked.
        low,high,linked,sites=state_data
        assert high<=0x80801000+len(binary), 'A6-L1 .data lies inside the image'
        loaded=binary[low-0x80801000:high-0x80801000]
        assert loaded==linked, ('A6-L1 .data loads its current linked initializers with the image',
            [hex(low+i) for i in range(0,len(linked),4) if loaded[i:i+4]!=linked[i:i+4]],[hex(site) for site in sites])
    if demo:
        # The image carries the current linked demo initializer; its values are not separately approved.
        assert demo['ram']==ranges[-1][1] and binary[demo['state']-0x80801000:demo['state']-0x80801000+demo['state_bytes']]==demo_linked
    if text_layout:
        overlay=(out/'recomp_overlays.inl').read_text()
        match=re.search(r'static RelocEntry section_%d_text_relocs\[\] = \{(.*?)\n\};'%text_layout['index'],overlay,re.S)
        assert match
        text_layout['relocs']=match[1].count('.offset')
        # Transition text: its gctransitionDll data sites inside .text stay ROM-qualified generated relocations.
        assert not transition or text_layout['relocs']>=transition['rom_data_text'], 'gctransitionDll data references in .text stay ROM-qualified relocations'
    if pre:
        assert demo_timing and shadow_fix
        expected_image=(
            (
                backpack_owner.TROT_TOGGLE_IMAGE_SHA256 if talon_trot_toggle
                else backpack_owner.SHADOW_COEFFICIENTS_IMAGE_SHA256 if shadow_coefficients
                else backpack_owner.PRE_IMAGE_SHA256
            ) if backpack621
            else npc_owner.PRE_IMAGE_SHA256 if npc665
            else (host_owner.PRE_CPU_ON_SHA256 if cpu625 else host_owner.PRE_CPU_OFF_SHA256) if minimum_host
            else cpu_owner.PRE_IMAGE_SHA256 if cpu625
            else '9b52d782634dbd33c91588acf3804ffd51180fd9f7a8b6f6946b7cdb462d9718' if actor_palette
            else '9f55304f37a88c83579c0c4e5ac02deab9baec9bf278d3a705c4d3a0fe49dae7'
        )
        if first_person_aim:
            expected_image=modern_owner.QUALIFIED_IMAGE_SHA256
        if flap_flip_landing:
            expected_image=flip_owner.IMAGE_SHA256
        if minimum_host:
            # Separate music composition; historical pins above remain unchanged.
            selected=cpu625 and npc665 and backpack621 and shadow_coefficients and quiet_talon_trot and talon_trot_toggle and first_person_aim and flap_flip_landing
            expected_image=host_owner.MUSIC_SELECTED_IMAGE_SHA256 if selected else None
            if transition:
                # Transition C + D: MENU_UNQUALIFIED. The image is never accepted from itself; root pins after review.
                expected_image=menu_owner.IMAGE_SHA256 if selected else None
            if graphics:
                # E graphics: GRAPHICS_UNQUALIFIED. The C/D pin stays history; root pins E only after its own review.
                expected_image=graphics_owner.IMAGE_SHA256 if selected else None
            if overlay_callers:
                # G overlay callers: OVERLAY_CALLERS_UNQUALIFIED supersedes E's whole-image pin on this route; E's stays history.
                expected_image=overlay_owner.IMAGE_SHA256 if selected else None
            if bk_model:
                # Model: source authority. The selected route has no whole-image pin; prepare_player_guest admits this
                # run's image by same-run custody. C/D/E/G/model pins stay history; an unselected model route refuses.
                expected_image='ENSURE_ADMITTED' if selected else None
    if shadow and not pre:
        import hashlib
        assert hashlib.sha256(binary[:233884]).hexdigest()=='033f7b3ae4c987ef03398ad874eb92cf3a9982a81f00c1bcb6ea030eeb0b9122', 'Exact requalified playable665 demo prefix'
        assert sha(out/'boot.bin')=='1831cc65f28e6f3acdde02a40ce5ea4f660f9cefad8b0932cbc4ed4faabb0e7e', 'Exact requalified playable665 paletteOFF shadow/demo image'
    text=(out/'boot.c').read_text()
    if required_stop:
        assert symbols['tooie_bridge_required_stop']['st_shndx']=='SHN_ABS' and symbols['tooie_bridge_required_stop']['st_value']==SLOTS['tooie_bridge_required_stop']
        # E adds its explicit fatal sites (4 previous arm, 5 Gfx overflow, 6 bridge identity, 8 Mtx / 9 Vtx overflow) to the
        # retained BK sites, counted by prepare_bk_graphics.REQUIRED_STOP. E/O21 adds the PRE scope site (7) from the compiled PRE object.
        assert text.count('\n    tooie_bridge_required_stop(rdram, ctx);')==2+(graphics['required_stop']['sites'] if graphics else 0)+(objects['camera_pre_background_slots']['stop_sites'] if pre_background else 0)
        assert 'RECOMP_FUNC void tooie_bridge_required_stop' not in text
        assert 'tooie_bridge_required_stop' not in (out/'funcs.h').read_text()
        assert 'tooie_bridge_required_stop' not in (out/'recomp_overlays.inl').read_text()
    if pre_background:
        # E/O21: each whole PRE body is generated once, and the image calls no retired PRE transport.
        assert all(text.count('RECOMP_FUNC void %s('%name)==1 for name in PRE_BODIES), 'PRE whole bodies generated once'
        assert not any(re.search(r'\b'+name+r'\s*\(',text) for _,_,name in PRE_RETIRED_HOOKS), 'Retired PRE transport called from the image'
    if demo_timing:
        # O22: each whole demo body is generated once, the image calls no retired demo thunk, and each typed first-sync
        # entry/promotion import has its one generated call site. The retired typed yield refusal has none.
        assert all(text.count('RECOMP_FUNC void %s('%name)==1 for name in DEMO_BODIES), 'Demo whole bodies generated once'
        assert not any(re.search(r'\b'+name+r'\s*\(',text) for _,_,name in DEMO_RETIRED_HOOKS), 'Retired demo transport called from the image'
        assert not re.search(r'\btooie_first_sync_yield_refusal_recomp\s*\(',text), 'Retired typed yield refusal emitted'
        assert all(text.count('    %s(rdram, ctx);'%name)==1 for name in DEMO_SYNC_IMPORTS), 'O22 first-sync import call sites'
        assert not any('RECOMP_FUNC void %s('%name in text for name in DEMO_SYNC_IMPORTS), 'No guest provider behind a first-sync import'
    # E: absolute-import, same-image and original call routes of the E functions, measured from the generated text.
    if graphics:graphics['generated']=graphics_owner.generated(out,text,graphics)
    # G: exact absolute move-import sites, the one helper provider, original unload only inside it, no copied originals.
    if overlay_callers:overlay_callers['generated']=overlay_owner.generated(out,text,overlay_callers)
    # Model: same-image/original/OS call routes, private helper providers and the four dynamic callback routes.
    if bk_model:bk_model['generated']=model_owner.generated(out,text,bk_model)
    # Model geometry: five providers, the dispatcher's two dynamic routes, direct calls equal to the object, same-image
    # helpers and no copied original.
    if bk_model:bk_model['geometry']['generated']=model_owner.geometry_generated(out,text,bk_model['geometry'])
    # Model sort: three providers with direct calls equal to the object, no dynamic route, same-image dispatcher/helpers,
    # and no copied original or retired native sort wrapper.
    if bk_model:bk_model['sort']['generated']=model_owner.sort_generated(out,text,bk_model['sort'])
    # Model cull/LOD: eight providers with direct calls equal to the object, no dynamic route, same-image dispatcher/helpers,
    # and no copied original or retired native bbox/LOD wrapper.
    if bk_model:
        bk_model['cull']['generated'] = model_owner.cull_generated(out, text, bk_model['cull'])
    # Model player: six providers with direct calls equal to the object, no dynamic route, one same-image DE448/helper
    # provider each, the callback kept an address, and no copied original or retired native player/attachment wrapper.
    if bk_model:
        bk_model['player']['generated'] = model_owner.player_generated(out, text, bk_model['player'])
    # Model shadow: nine providers with direct calls equal to the object, one same-image DE448/helper provider each, original
    # callees and data external, and no copied original or retired native shadow transport.
    if bk_model:
        bk_model['shadow']['generated'] = model_owner.shadow_generated(out, text, bk_model['shadow'])
    # F: three generated providers, their same-image helper and original callee routes, no original copy or legacy transport.
    if cutscene:cutscene['generated']=host_owner.cutscene_generated(out,text,cutscene)
    # The selected old DEFB0 owner is retired: no provider, declaration or table entry remains.
    assert not any('tooie_shadow_de498' in body for body in (text,(out/'funcs.h').read_text(),(out/'recomp_overlays.inl').read_text())), 'Selected old shadow DEFB0 owner absent'
    if minimum_host:
        assert symbols['tooie_baseline_music_volume']['st_shndx']=='SHN_ABS' and symbols['tooie_baseline_music_volume']['st_value']==SLOTS['tooie_baseline_music_volume']
        assert 'RECOMP_FUNC void tooie_baseline_music_volume' not in text
        assert 'tooie_baseline_music_volume' not in (out/'funcs.h').read_text()
        assert 'tooie_baseline_music_volume' not in (out/'recomp_overlays.inl').read_text()
    # BK: the model owner's private bit40 projection makes the one selected palette call; the shadow object has none.
    assert text.count('\n    tooie_actor_palette_begin(rdram, ctx);')==int(actor_palette), 'Exact compiled actor hook call selection'
    # New-owner path: each generic owner's attributed .text members under their codegen names (statics ROM-suffixed).
    generic_names=[name if not local else '%s_%08X'%(name,address-0x80801000) for unit_id in generic for name,address,local,_ in text_layout['owners'][unit_id]['members']] if text_layout else []
    # Attributed .text statics of owners whose names no owner list above carries (Trot, FPS, Honey): ROM-suffixed rows.
    listed=set(transition_names+menu_names+graphics_names+overlay_callers_names+model_names+generic_names)
    text_statics=[n for n in (text_layout['local_names'] if text_layout else {}) if n not in listed]
    expected_order=base_functions+defs+transition_names+menu_names+graphics_names+overlay_callers_names+model_names+generic_names+text_statics
    if minimum_host:
        # The raster correction calls the existing guest aspect replacement.
        # Recompiler traversal now emits it at that first use, before the HUD.
        expected_order.remove(host_owner.PROJECTION)
        expected_order.insert(expected_order.index('func_800E44FC')+1,host_owner.PROJECTION)
    actual_order=re.findall(r'^RECOMP_FUNC void (\w+)\(',text,re.M)
    if minimum_host or npc665 or backpack621:
        new_helpers=(npc_owner.HELPERS if npc665 else [])+((backpack_owner.HELPERS+[rate_owner.BODY]) if backpack621 else [])+([quiet_owner.BODY] if quiet_talon_trot else [])+(trot_owner.BODIES+trot_owner.HELPERS if talon_trot_toggle else [])+(modern_owner.BODIES+modern_owner.HELPERS if first_person_aim else [])
        new_helpers += host_owner.MUSIC_BODIES if minimum_host else []
        new_helpers += held.BK_HELPERS
        # Transition C: the appended sections and the camera predicate are emitted at their actual traversal points.
        new_helpers += ([CAMERA_ELIGIBILITY]+transition_names) if transition else []
        new_helpers += menu_names
        new_helpers += graphics_names
        new_helpers += overlay_callers_names
        new_helpers += model_names
        new_helpers += generic_names + text_statics
        # E/O21: traversal emits the PRE bodies and helpers at first use (E9F20 -> BFD6C -> helpers), not in object order.
        new_helpers += (PRE_BODIES+PRE_HELPERS) if pre_background else []
        original_order=[n for n in actual_order if n not in new_helpers]
        assert len(actual_order)==len(set(actual_order)) and set(actual_order)==set(expected_order)
        assert original_order==[n for n in expected_order if n not in new_helpers], 'Existing provider order preserved'
    else:assert len(actual_order)==len(set(actual_order)) and actual_order==expected_order, 'Exact ordered generated providers'
    assert set(base_functions+defs)==(
        set(base_functions)
        |set(json.loads((source/'camera_hook_contract.json').read_text())['branches']['hook']['providers'])-(BK_RETIRED_CAMERA_HELPERS|BK_RAW_ONLY_PROVIDERS)
        |set(DEMO_HELPERS if demo_timing else [])
        |set(DEMO_BODIES if demo_timing else [])
        |set(shadow_helpers if shadow_fix else [])
        |set(PRE_HELPERS if pre_background else [])
        |set(PRE_BODIES if pre_background else [])
        |set(([host_owner.PROJECTION]+host_owner.HELPERS+host_owner.MUSIC_BODIES) if minimum_host else [])
        |set([rate_owner.BODY] if backpack621 else [])
        |set([quiet_owner.BODY] if quiet_talon_trot else [])
        |set(trot_owner.BODIES+trot_owner.HELPERS if talon_trot_toggle else [])
        |set(([FEATHER_LEAF_PATCH]) if actor_palette else [])
        |set(modern_owner.BODIES+modern_owner.HELPERS if first_person_aim else [])
        |set([flip_owner.BODY] if flap_flip_landing else [])
        |set([CAMERA_ELIGIBILITY])
    )
    # L06b-1: the BK image neither builds the DEFB0 ignore leaf nor calls the 0x8F000034 import.
    assert 'RECOMP_FUNC void tooie_camera_de498_ignore(' not in text, 'L06b-1a: BK image builds no DEFB0 ignore leaf'
    if npc665:assert 'baseline_npc665_end_checked' not in text, 'L06b-1b: BK image must not call the retired 0x8F000034 import'
    if backpack621:assert not any(n in text for n in backpack_owner.BK_RETIRED), 'L06b-2/L06c-3: BK image neither builds nor calls any 621 helper, retire included'
    if npc665:assert not any(n in text for n in npc_owner.BK_RETIRED), 'L06b-3/L06c-2: BK image neither builds nor calls any NPC665 helper, END included'
    if cpu625:assert not any(n in text for n in cpu_owner.BK_RETIRED), 'L06b-4/L06c-4: BK image neither builds nor calls any CPU625 helper, retire included'
    assert 'RECOMP_FUNC void func_80800380_chhoneycarrier(' not in text, 'L08b: the BK image builds no Honey patch body'
    if actor_palette:assert not any(n in text for n in CPU_ROOT_HELPERS), 'L06b-7: BK image neither builds nor calls the CPU-root pair'
    if actor_palette:assert FEATHER_LEAF_HELPER not in text, 'L06b-8: BK image neither builds nor calls the feather helper'
    # Ordered generated providers were already proven above; no generated name changes.
    if minimum_host or npc665 or backpack621:expected_order=actual_order
    shared=r/'tests/extract_heap_realloc.py'
    spec=importlib.util.spec_from_file_location('extract_camera_body',shared)
    extractor=importlib.util.module_from_spec(spec);spec.loader.exec_module(extractor)
    _write_text_if_changed(out/'candidate_camera_lifecycle_ncpod_slice.inc',''.join(extractor.extract(text,n,allowed=defs) for n in defs),image_fresh);write_if_changed(out/'camera_identity_layout.h','#pragma once\n#define TOOIE_CAMERA_STATE_VRAM 0x%08Xu\n#define TOOIE_CAMERA_MAIN_VRAM 0x%08Xu\n#define TOOIE_CAMERA_REDIRECTED_VRAM 0x%08Xu\n#define TOOIE_CAMERA_MATRIX_VRAM 0x%08Xu\n#define TOOIE_CAMERA_MATRIX_HEAP_VRAM 0x%08Xu\n#define TOOIE_BRIDGE_STATE_VRAM 0x%08Xu\n'%(addresses['tooie_camera_state'],addresses['tooie_camera_main'],addresses['tooie_camera_redirected'],addresses['tooie_camera_matrix'],addresses['tooie_camera_matrix_heap'],addresses['tooie_render_bridge_state']))
    write_if_changed(out/'render_bridge_layout.h','#pragma once\n#define TOOIE_BRIDGE_STATE_VRAM 0x%08Xu\n#define TOOIE_BRIDGE_IMAGE_BYTES %du\n#define TOOIE_BRIDGE_STATE_IMAGE_OFFSET %du\n'%(addresses['tooie_render_bridge_state'],len(binary),addresses['tooie_render_bridge_state']-0x80801000))
    assert text.count("\n    tooie_cpu625_retire(rdram, ctx);")==0, "Exact generated lifecycle call selection"
    if host:
        overlay=(out/'recomp_overlays.inl').read_text();match=re.search(r'static RelocEntry section_%d_baseline_host_helpers_relocs\[\] = \{(.*?)\n\};'%host['index'],overlay,re.S);assert match
        host['relocs']=match[1].count('.offset')
    assert text.count('\n    tooie_backpack621_retire(rdram, ctx);')==0, 'Exact621 lifecycle call selection'
    write_registry_header(root,output,actor_palette,demo,shadow,pre,host,quiet_talon_trot,talon_trot_toggle,trot,modern_fps,flap_flip_landing,bk=bk,npc_selected=npc665,backpack_selected=backpack621,cpu_selected=cpu625,transition=transition,menu=menu,graphics=graphics,overlay_callers=overlay_callers,bk_model=bk_model,cutscene=cutscene,omitted=raw_binding['omitted'],text=text_layout)
    if image_record is not None and not _image_products_hold(image_fresh,image_record):
        # A changed derived layout/registry product retires the claimed hit's success; publication binds the new bytes.
        _image_success_retire(image_fresh)
    if pre:
        if minimum_host:
            names=['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','pre_background_layout.h','cpu625_selection_layout.h','minimum_host_selection_layout.h']
            candidate=dict(scope='UNQUALIFIED mechanically validated HOST/music candidate; no native/readiness authority',music_object=objects['music_gain'],cpu625=cpu625,minimum_host=host,host_table=host_table,image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),addresses=addresses,raw_binding_sha256=sha(out/'RAW_BINDING.json'),generated={name:sha(out/name) for name in names})
            (out/'HOST_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
        elif cpu625:
            candidate=dict(scope='UNQUALIFIED mechanically validated linked candidate; no native/readiness authority',image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),cpu625=None,cpu625_table=cpu_table,lifecycle=fresh_lifecycle,addresses=addresses,shared_state_bytes=23036,camera_state_bytes=1380,pool_bytes=1197832,raw_binding_sha256=sha(out/'RAW_BINDING.json'),generated={name:sha(out/name) for name in ['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','pre_background_layout.h','cpu625_selection_layout.h']})
            (out/'CPU625_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
        if graphics_rate:  # L06c-3: the rate record follows the 621 selection, not its section
            (out/'GRAPHICS_RATE_UNQUALIFIED_LINK.json').write_text(json.dumps(dict(scope='UNQUALIFIED exact public-rate replacement; stop before image pin acceptance',graphics_rate=graphics_rate,object=objects['graphics_rate'],image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),raw_binding_sha256=sha(out/'RAW_BINDING.json')),indent=2)+'\n')
        if modern_fps:
            candidate=dict(scope='UNQUALIFIED six-body FPS (player update caller and five firstp bodies); independent fixture/image acceptance required',
                first_person_aim=True,image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),
                component=modern_fps,table=text_table,object=objects['modern_fps'],raw_binding_sha256=sha(out/'RAW_BINDING.json'))
            (out/'MODERN_FPS_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
        if menu:
            # Transition C and D together form the selected BK guest image. D reflows the authored image (the bk_text
            # code and the shared force section change size), so no prefix equality with any earlier image is
            # claimed: every address, layout and provider recorded here is measured from this link.
            names=['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','data.syms.toml','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','bk_pipeline_selection_layout.h','transition_selection_layout.h','menu_selection_layout.h']
            candidate=dict(scope='MENU_UNQUALIFIED linked BK transition C + D menu candidate. Root measures and reviews the image, linked functions, imports, data bindings, layouts and providers before binding any pin',
                image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),image_end=hex(0x80801000+len(binary)),
                previous_c_image_sha256=TRANSITION_IMAGE_SHA256,
                transition=transition,transition_tables=transition_tables,menu=menu,menu_tables=menu_tables,
                objects={n:objects[n] for n in TRANSITION_OBJECTS+menu_owner.UNITS},camera_state=objects['camera_state'],bk_object=selected_shared['bk'],
                data_imports=dict(absolute=['D_8012AB40']+list(menu_owner.ABSOLUTE_DATA)+list(menu_owner.EXISTING_ABSOLUTE_DATA),
                    rom_qualified=[dict(section=TRANSITION_DATA_SECTION,symbols=TRANSITION_DATA),
                                   dict(section=menu_owner.FXDIALOG_SECTION,bss_bytes=menu_owner.FXDIALOG_BSS_BYTES,symbols=menu_owner.FXDIALOG_DATA)]),
                original_rows_retained=TRANSITION_REPLACEMENTS+menu_owner.REPLACEMENTS,raw_binding_sha256=sha(out/'RAW_BINDING.json'),
                inputs={**{str(p):sha(p) for p in (root/'tools/baseline/prepare_camera_bridge.py',root/'tools/baseline/prepare_bk_menu.py',root/'tools/baseline/prepare_render_bridge.py',source/'render_bridge.ld')},**guest_build_inputs.provenance(root)},
                generated={name:sha(out/name) for name in names})
            (out/'MENU_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
            # The C-only candidate record describes an image this composition no longer builds.
            (out/'TRANSITION_UNQUALIFIED_LINK.json').unlink(missing_ok=True)
            assert menu_owner.IMAGE_SHA256!=menu_owner.UNQUALIFIED, 'MENU_UNQUALIFIED gate: review MENU_UNQUALIFIED_LINK.json; root binds the measured image digest'
        if graphics and not overlay_callers:
            # Without G, E closes the selected BK guest image (transition C + D menu + E graphics). It reflows the shared force
            # section and every following address. No prefix equality with the C/D image (menu_owner.IMAGE_SHA256, now
            # history) is claimed; every value recorded here is measured from this link and its generated outputs.
            assert graphics['image_end']==0x80801000+len(binary), 'E graphics closes the linked image'
            names=['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','data.syms.toml','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','bk_pipeline_selection_layout.h','transition_selection_layout.h','menu_selection_layout.h','graphics_selection_layout.h']
            candidate=dict(scope='GRAPHICS_UNQUALIFIED linked BK transition C + D menu + E graphics candidate. Before binding any pin, root measures and reviews the image, linked functions, imports, native slots, original references, data bindings, layouts, providers and retained raw identity. This record claims no build, operation, startup or player PASS',
                image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),image_end=hex(0x80801000+len(binary)),elf_sha256=sha(out/'boot.elf'),
                previous_menu_image_sha256=menu_owner.IMAGE_SHA256,previous_c_image_sha256=TRANSITION_IMAGE_SHA256,
                profile=objects[graphics_owner.UNIT]['profile'],
                graphics=graphics,graphics_tables=graphics_tables,registry=graphics_owner.registry_rows(out,graphics),
                transition=transition,transition_tables=transition_tables,menu=menu,menu_tables=menu_tables,
                object=objects[graphics_owner.UNIT],
                data_imports=dict(absolute=list(graphics_owner.DATA)),
                original_rows_retained=TRANSITION_REPLACEMENTS+menu_owner.REPLACEMENTS+graphics_owner.REPLACEMENTS,
                raw_binding_sha256=sha(out/'RAW_BINDING.json'),
                inputs={**{str(p):sha(p) for p in (root/'tools/baseline/prepare_camera_bridge.py',root/'tools/baseline/prepare_bk_menu.py',root/'tools/baseline/prepare_bk_graphics.py',root/'tools/baseline/prepare_render_bridge.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld')},**guest_build_inputs.provenance(root),**objects[graphics_owner.UNIT]['inputs']},
                generated={name:sha(out/name) for name in names})
            (out/'GRAPHICS_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
            # The C+D candidate record describes an image this composition no longer builds.
            (out/'MENU_UNQUALIFIED_LINK.json').unlink(missing_ok=True)
            assert graphics_owner.IMAGE_SHA256!=graphics_owner.UNQUALIFIED, 'GRAPHICS_UNQUALIFIED gate: review GRAPHICS_UNQUALIFIED_LINK.json; root binds the measured image digest'
        if overlay_callers:
            # G11: the selected raw retirement of both inherited ovl_unload rows is admitted only with the connected G
            # component (five replacements, both helpers and all four typed native imports), and vice versa.
            overlay_callers['selection']=overlay_owner.selection_cross_check(raw_binding,overlay_callers)
        if overlay_callers and not bk_model:
            # Without the model owner, G closes the selected BK guest image (C + D menu + E graphics + G). Its five
            # replacements grow the shared force section and reflow every following address. No prefix equality with the
            # C/D/E images (their pins are now history) is claimed. E's component end is G's prior end, and G owns the
            # image end. This supersedes E's whole-image gate on this route; every component check above is retained.
            assert graphics['image_end']==overlay_callers['prior_end'], 'E graphics tail precedes G'
            assert overlay_callers['image_end']==0x80801000+len(binary), 'G overlay callers close the linked image'
            names=['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','data.syms.toml','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','bk_pipeline_selection_layout.h','transition_selection_layout.h','menu_selection_layout.h','graphics_selection_layout.h','overlay_callers_selection_layout.h']
            candidate=dict(scope='OVERLAY_CALLERS_UNQUALIFIED linked BK transition C + D menu + E graphics + G known overlay-caller candidate. Before binding any pin, root measures and reviews the image, linked functions, imports, native slots, initialized context, original references, data bindings, layouts, providers, hook dispositions and retained raw identity. This record claims no build, operation, startup or player PASS',
                image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),image_end=hex(0x80801000+len(binary)),elf_sha256=sha(out/'boot.elf'),
                previous_graphics_image_sha256=graphics_owner.IMAGE_SHA256,previous_menu_image_sha256=menu_owner.IMAGE_SHA256,previous_c_image_sha256=TRANSITION_IMAGE_SHA256,
                overlay_callers=overlay_callers,overlay_callers_tables=overlay_callers_tables,registry=overlay_owner.registry_rows(out,overlay_callers),
                object=objects[overlay_owner.UNIT],
                graphics=graphics,graphics_tables=graphics_tables,graphics_registry=graphics_owner.registry_rows(out,graphics),graphics_object=objects[graphics_owner.UNIT],
                transition=transition,transition_tables=transition_tables,menu=menu,menu_tables=menu_tables,
                data_imports=dict(absolute={n:hex(int(n[2:],16)) for n in overlay_owner.DATA}),
                raw_hooks={k:raw_binding.get(k) for k in overlay_owner.RAW_RECEIPT_KEYS},
                original_rows_retained=TRANSITION_REPLACEMENTS+menu_owner.REPLACEMENTS+graphics_owner.REPLACEMENTS+overlay_owner.REPLACEMENTS,
                raw_binding_sha256=sha(out/'RAW_BINDING.json'),
                inputs={**{str(p):sha(p) for p in (root/'tools/baseline/prepare_camera_bridge.py',root/'tools/baseline/prepare_bk_menu.py',root/'tools/baseline/prepare_bk_graphics.py',root/'tools/baseline/prepare_overlay_callers.py',root/'tools/baseline/prepare_render_bridge.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld')},**guest_build_inputs.provenance(root),**objects[graphics_owner.UNIT]['inputs'],**objects[overlay_owner.UNIT]['inputs']},
                generated={name:sha(out/name) for name in names})
            (out/'OVERLAY_CALLERS_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
            # The C+D and C+D+E candidate records describe images this composition no longer builds.
            for stale in ('GRAPHICS_UNQUALIFIED_LINK.json','MENU_UNQUALIFIED_LINK.json'):(out/stale).unlink(missing_ok=True)
            assert overlay_owner.IMAGE_SHA256!=overlay_owner.UNQUALIFIED, 'OVERLAY_CALLERS_UNQUALIFIED gate: review OVERLAY_CALLERS_UNQUALIFIED_LINK.json; root binds the measured image digest'
        if bk_model:
            # The model owner closes the selected BK guest image (C + D + E + G + model with its nested geometry). Its one
            # replacement follows G's two in the shared force section, the geometry five follow it (F's three HOST
            # providers, when selected, follow those and close that section) and its helpers/literals follow G's context.
            # G's component end is the model's prior end.
            # No prefix equality with the C/D/E/G images (their pins are history) is claimed; every value is measured here.
            assert graphics['image_end']==overlay_callers['prior_end'], 'E graphics tail precedes G'
            assert overlay_callers['image_end']==bk_model['prior_end'], 'G overlay-caller helper section precedes the model tail'
            assert bk_model['image_end']==0x80801000+len(binary), 'The model owner closes the linked image'
            registry_text=(out/'camera_registry_data.hpp').read_text()
            assert 'tooie_shadow_de498' not in registry_text, 'Selected old shadow DEFB0 owner has no registry row'
            names=['boot.c','boot.bin','boot.elf','recomp_overlays.inl','funcs.h','data.syms.toml','camera_identity_layout.h','render_bridge_layout.h','camera_registry_data.hpp','bk_pipeline_selection_layout.h','transition_selection_layout.h','menu_selection_layout.h','graphics_selection_layout.h','overlay_callers_selection_layout.h','shadow_projection_layout.h','model_selection_layout.h']+(['minimum_host_selection_layout.h'] if cutscene else [])
            candidate=dict(checkout_root=str(root),checkout_native_root=win(root),scope='MODEL_UNQUALIFIED linked BK transition C + D menu + E graphics + G overlay callers + model operation + nested model geometry + nested model sort + nested model cull/LOD + nested player model + nested shadow producer candidate. Before binding any pin, root measures and reviews the image, linked functions, imports, conditional profile, callback sites/routes, the geometry, sort, cull/LOD, player and shadow objects/profiles/relocations, the player callback address encoding, linked order/extents, generated direct and dynamic routes, original references and handler-table route facts, data bindings, aliases and typed views, layouts, providers, OS routes, the thirteen retired graph rows, the nine retired sort hooks and twelve reversed sort NOP edits, the six retired predicate and three retired graph-LOD rows, the four retired player resource-tier and two retired attachment rows, the sixteen retired shadow producer/light/compositor rows and the three retired optional shadow observations against the previous admitted corpus, the shadow literal placement in the shared model literal section, the shadow header closure, providers and raw delta, and retained raw identity. This record claims no full DE498, graph, sort, cull/LOD, player model or shadow producer operation, native, build, startup or player PASS',
                image_sha256=sha(out/'boot.bin'),image_bytes=len(binary),image_end=hex(0x80801000+len(binary)),elf_sha256=sha(out/'boot.elf'),
                previous_overlay_callers_image_sha256=overlay_owner.IMAGE_SHA256,previous_graphics_image_sha256=graphics_owner.IMAGE_SHA256,previous_menu_image_sha256=menu_owner.IMAGE_SHA256,previous_c_image_sha256=TRANSITION_IMAGE_SHA256,
                model=bk_model,model_tables=model_tables,registry=model_owner.registry_rows(out,bk_model),object=objects[model_owner.UNIT],
                geometry=bk_model['geometry'],geometry_object=objects[model_owner.GEOMETRY_UNIT],geometry_registry=model_owner.geometry_registry_rows(out,bk_model['geometry']),
                geometry_original_references=objects[model_owner.GEOMETRY_UNIT]['original_references'],geometry_raw_hooks={k:raw_binding.get(k) for k in model_owner.GEOMETRY_RAW_RECEIPT_KEYS},
                geometry_unresolved=model_owner.geometry_unresolved(),
                sort=bk_model['sort'],sort_object=objects[model_owner.SORT_UNIT],sort_registry=model_owner.sort_registry_rows(out,bk_model['sort']),
                sort_original_references=objects[model_owner.SORT_UNIT]['original_references'],sort_raw_hooks={k:raw_binding.get(k) for k in model_owner.SORT_RAW_RECEIPT_KEYS},
                sort_unresolved=model_owner.sort_unresolved(),previous_model_image_sha256=model_owner.PREVIOUS_IMAGE_SHA256,
                cull=bk_model['cull'],cull_object=objects[model_owner.CULL_UNIT],cull_registry=model_owner.geometry_registry_rows(out,bk_model['cull']),
                cull_original_references=objects[model_owner.CULL_UNIT]['original_references'],cull_raw_hooks={k:raw_binding.get(k) for k in model_owner.CULL_RAW_RECEIPT_KEYS},
                cull_unresolved=model_owner.cull_unresolved(),
                player=bk_model['player'],player_object=objects[model_owner.PLAYER_UNIT],
                player_original_references=objects[model_owner.PLAYER_UNIT]['original_references'],
                player_raw_hooks={k:raw_binding.get(k) for k in model_owner.PLAYER_RAW_RECEIPT_KEYS},
                player_unresolved=model_owner.player_unresolved(),
                shadow=bk_model['shadow'],shadow_object=objects[model_owner.SHADOW_UNIT],
                shadow_registry=model_owner.shadow_registry_rows(out,bk_model['shadow']),
                shadow_original_references=objects[model_owner.SHADOW_UNIT]['original_references'],
                shadow_raw_hooks={k:raw_binding.get(k) for k in SHADOW_RAW_RECEIPT_KEYS},
                shadow_unresolved=model_owner.shadow_unresolved(),
                shared_force=dict(names=transition['force']['names'],total=len(transition['force']['names']),owners=[dict(unit=u,first=a,count=c,ram=transition['force']['spans'][u][0],bytes=transition['force']['spans'][u][1]) for u,a,c in transition['force']['owners']]),
                retired_selected_shadow_owner=dict(helper='tooie_shadow_de498',selected_shadow_helpers=SHADOW_BK_HELPERS,shadow_object=objects.get('shadow_projection')),
                overlay_callers=overlay_callers,overlay_callers_tables=overlay_callers_tables,overlay_callers_registry=overlay_owner.registry_rows(out,overlay_callers),overlay_callers_object=objects[overlay_owner.UNIT],
                overlay_callers_raw_hooks={k:raw_binding.get(k) for k in overlay_owner.RAW_RECEIPT_KEYS},overlay_callers_original_references=objects[overlay_owner.UNIT]['original_references'],
                graphics=graphics,graphics_tables=graphics_tables,graphics_registry=graphics_owner.registry_rows(out,graphics),graphics_object=objects[graphics_owner.UNIT],
                transition=transition,transition_tables=transition_tables,menu=menu,menu_tables=menu_tables,
                data_imports=dict(absolute={n:hex(int(n[2:],16)) for n in model_owner.data_names(actor_palette)},unqualified_views=list(model_owner.UNQUALIFIED_DATA_VIEWS),geometry=model_owner.geometry_data_views(),sort=model_owner.sort_data_views(),cull=model_owner.cull_data_views(),player=model_owner.player_data_views(),shadow=model_owner.shadow_data_views(),shadow_absolute=bk_model['shadow']['data']),
                original_references=objects[model_owner.UNIT]['original_references'],
                original_rows_retained=list(transition['force']['names']),
                # F (HOST && BK): distinct cutscene provider component facts of this connected image (no separate gate).
                cutscene=cutscene,cutscene_object=objects.get(host_owner.CUTSCENE_UNIT),
                cutscene_registry=host_owner.cutscene_registry_rows(out,cutscene) if cutscene else None,
                raw_binding_sha256=sha(out/'RAW_BINDING.json'),
                inputs={**{str(p):sha(p) for p in (root/'tools/baseline/prepare_camera_bridge.py',root/'tools/baseline/prepare_bk_menu.py',root/'tools/baseline/prepare_bk_graphics.py',root/'tools/baseline/prepare_overlay_callers.py',root/'tools/baseline/prepare_bk_model.py',root/'tools/baseline/prepare_render_bridge.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld',source/'shadow_projection.c')},**guest_build_inputs.provenance(root),**objects[graphics_owner.UNIT]['inputs'],**objects[overlay_owner.UNIT]['inputs'],**objects[model_owner.UNIT]['inputs'],**objects[model_owner.GEOMETRY_UNIT]['inputs'],**objects[model_owner.SORT_UNIT]['inputs'],**objects[model_owner.CULL_UNIT]['inputs'],**objects[model_owner.PLAYER_UNIT]['inputs'],**objects[model_owner.SHADOW_UNIT]['inputs'],**(host_owner.cutscene_inputs(root,objects) if cutscene else {})},
                generated={name:sha(out/name) for name in names})
            (out/'MODEL_UNQUALIFIED_LINK.json').write_text(json.dumps(candidate,indent=2)+'\n')
            # The C+D, C+D+E and C+D+E+G candidate records describe images this composition no longer builds.
            for stale in ('OVERLAY_CALLERS_UNQUALIFIED_LINK.json','GRAPHICS_UNQUALIFIED_LINK.json','MENU_UNQUALIFIED_LINK.json'):(out/stale).unlink(missing_ok=True)
        assert expected_image=='ENSURE_ADMITTED' or sha(out/'boot.bin')==expected_image, 'Exact separately qualified PREON actorON/OFF/NPC/FPS image'
    frame_facts=selected_frame_facts(root,out,selected_shared['actor']['frames'])
    whole_body_frames=whole_body_frame_join(root,out,objects)
    receipt={
        'scope':'Mechanically checked emitter/replay composition; selection and player acceptance are recorded separately',
        # The checkout this envelope's absolute paths are under; the location-independent identity removes it.
        'checkout_root':str(root),
        # The same checkout as native tools spell it (the argv win() mapping); the identity binds it to checkout_root.
        'checkout_native_root':win(root),
        'objects':objects,
        'addresses':addresses,
        'camera_state_bytes':len(camera_linked),
        'state_bytes':23036,
        'pool_bytes':1197832,
        'pool_alignment':16,
        'image_bytes':len(binary),
        'image_final_extent':hex(ranges[-1][1]),
        'initialized_PROGBITS':True,
        'prefix_bytes':2760,
        'old_state_bytes':23036,
        'state_vram':addresses['tooie_render_bridge_state'],
        'bridge_state_bytes':23036,
        'helper_definitions':held.HELPERS+['tooie_camera_construction_begin','tooie_camera_construction_end','tooie_camera_de498_ignore'],
        'bone_frame_bytes':frame_facts['bone_frame_bytes'],
        'leaf_frame_bytes':frame_facts['leaf_frame_bytes'],
        'pair_frames':frame_facts['pair_frames'],
        'player_frames':frame_facts['player_frames'],
        'actor_frames':frame_facts['actor_frames'],
        'selected_frames_equal_recorded':frame_facts['frames_equal_recorded'],
        'lifecycle_frames':lifecycle['frames'],
        'definitions':base_functions+defs,
        'inputs':{str(p):h(p) for p in inputs+list(source.glob('camera*')) if p.is_file()},
        # Exclude this receipt and the downstream PLAYER_GUEST receipt that hashes it.
        'outputs':{p.name:h(p) for p in sorted(out.iterdir(),key=lambda p:p.name) if p.is_file() and p.name not in ('receipt.json','PLAYER_GUEST.json') and p.name not in CMAKE_TEST_FIXTURES},
    }
    receipt['flap_flip_landing']=flap_flip_landing
    receipt['player_secondary']=False
    receipt['player_secondary_admit']=False
    receipt['bk_pipeline']=bk
    receipt['helper_definitions']+=held.BK_HELPERS if bk else []
    receipt['transition']=transition
    receipt['transition_tables']=transition_tables
    receipt['menu']=menu
    receipt['menu_tables']=menu_tables
    if menu:
        # D's helper-section registry rows (its sixteen replacements are counted with the force names below).
        receipt['helper_definitions']+=menu_names
        for name in menu_owner.UNITS:receipt['inputs'].update(objects[name]['inputs'])
        receipt['inputs'][str(root/'tools/baseline/prepare_bk_menu.py')]=h(root/'tools/baseline/prepare_bk_menu.py')
    if transition:
        # Every non-section-0 registry row, including the four force replacements (CMake counts these rows).
        receipt['helper_definitions']+=transition['force']['names']+transition['helpers']['names']+transition['eligibility']['names']
        for name in TRANSITION_OBJECTS:receipt['inputs'].update(objects[name]['inputs'])
        for path in (root/'tools/baseline/prepare_camera_bridge.py',root/'tools/baseline/prepare_render_bridge.py',source/'render_bridge.ld'):
            receipt['inputs'][str(path)]=h(path)
    # E: the measured graphics layout and its explicit compile profile. Also its helper-section rows (its two
    # replacements are counted with the force names above), declared inputs, owner module and registry source.
    receipt['graphics']=graphics
    receipt['graphics_tables']=graphics_tables
    if graphics:
        receipt['helper_definitions']+=graphics_names
        receipt['inputs'].update(objects[graphics_owner.UNIT]['inputs'])
        for path in (root/'tools/baseline/prepare_bk_graphics.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld'):
            receipt['inputs'][str(path)]=h(path)
    # G: the measured overlay-caller layout and context. Also its one helper-section row (its four replacements are
    # counted with the force names above), declared inputs and owner module.
    receipt['overlay_callers']=overlay_callers
    receipt['overlay_callers_tables']=overlay_callers_tables
    if overlay_callers:
        receipt['helper_definitions']+=overlay_callers_names
        receipt['inputs'].update(objects[overlay_owner.UNIT]['inputs'])
        # native_services() validates and records these native declaration headers: true ensure dependencies, not
        # telemetry. The native implementation is no guest input.
        for path in (root/'tools/baseline/prepare_overlay_callers.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld',
                     *(root/name for name in overlay_owner.NATIVE_DECLARATIONS)):
            receipt['inputs'][str(path)]=h(path)
    # Model: the measured model layout, explicit ACTOR/PRE profile, private frames/names and its helper-section row (its
    # one replacement and the nested geometry five are counted with the force names above; the geometry record is nested
    # under model), declared inputs and owner module.
    receipt['model']=bk_model
    receipt['model_tables']=model_tables
    if bk_model:
        receipt['helper_definitions']+=model_names
        receipt['inputs'].update(objects[model_owner.UNIT]['inputs'])
        receipt['inputs'].update(objects[model_owner.GEOMETRY_UNIT]['inputs'])
        receipt['inputs'].update(objects[model_owner.SORT_UNIT]['inputs'])
        receipt['inputs'].update(objects[model_owner.CULL_UNIT]['inputs'])
        receipt['inputs'].update(objects[model_owner.PLAYER_UNIT]['inputs'])
        receipt['inputs'].update(objects[model_owner.SHADOW_UNIT]['inputs'])
        for path in (root/'tools/baseline/prepare_bk_model.py',root/'src/game/camera_registry.hpp',source/'render_bridge.ld',
                     root/'tools/baseline/bk_shadow_attach_hooks.py'):
            receipt['inputs'][str(path)]=h(path)
    # F (HOST && BK): the separate cutscene provider record (source/argv/profile/object/references/force/data/generated and
    # retired transport facts), null otherwise. Its three replacements are counted once with the shared force names.
    receipt['cutscene']=cutscene
    if cutscene:receipt['inputs'].update(host_owner.cutscene_inputs(root,objects))
    if bk:
        receipt['helper_definitions']=[n for n in receipt['helper_definitions'] if n not in BK_RETIRED_CAMERA_HELPERS]
    if flap_flip_landing:receipt['inputs'].update(objects['flap_flip_landing']['inputs'])
    receipt['first_person_aim']=first_person_aim
    receipt['legacy_standalone_reference']=dict(
        image_sha256=LEGACY_STANDALONE_IMAGE_SHA256,
        image_bytes=LEGACY_STANDALONE_IMAGE_BYTES,
        state_bytes=LEGACY_STANDALONE_STATE_BYTES,
        layout=LEGACY_STANDALONE_LAYOUT,
        regenerated=False,
        current_state_bytes=BRIDGE_STATE_BYTES,
        current_layout=BRIDGE_LAYOUT)
    receipt['patch_table']=patch_table
    receipt['modern_fps']=modern_fps
    receipt['text']=text_layout
    receipt['text_table']=text_table
    if modern_fps:receipt['inputs'].update(objects['modern_fps']['inputs'])
    receipt['ckpack_copy_storage']=None
    receipt['ckpack_copy_storage_table']=ckcopy_table
    receipt['backpack621']=None
    receipt['backpack621_table']=backpack_table
    receipt['backpack621_selected']=backpack621
    receipt['backpack621_section_present']=False
    receipt['backpack621_object']=b621_object
    receipt['backpack621_protected_objects']={name:row['sha256'] for name,row in protected_before.items()}
    receipt['minimum_host']=host
    receipt['host_table']=host_table
    if host:receipt['music_gain']=dict(state=host['music_state'],state_bytes=host['music_bytes'],bodies=host_owner.MUSIC_BODIES,native_import=SLOTS['tooie_baseline_music_volume'])
    if host:
        receipt['helper_definitions'] += host_owner.HELPERS
        for name in ('minimum_cutscene','native_aspect_projection','music_gain'):receipt['inputs'].update(objects[name]['inputs'])
        for path in (root/'tools/baseline/prepare_camera_bridge.py',source/'render_bridge.ld'):
            receipt['inputs'][str(path)]=h(path)
    receipt['npc665']=None
    receipt['npc665_table']=npc_table
    receipt['npc665_end']=None
    receipt['shared_objects']=selected_shared
    receipt['npc665_selected']=npc665
    receipt['npc665_section_present']=False
    receipt['cpu625']=None
    receipt['lifecycle_object']=fresh_lifecycle
    receipt['cpu625_selected']=cpu625
    receipt['cpu625_section_present']=False
    receipt['cpu625_table']=cpu_table
    receipt['talon_trot_toggle']=talon_trot_toggle
    receipt['trot_toggle']=trot
    if talon_trot_toggle:
        receipt['inputs'].update(objects['talon_trot_toggle']['inputs'])
        receipt['helper_definitions']+=trot_owner.HELPERS
    receipt['quiet_talon_trot']=quiet_talon_trot
    if quiet_talon_trot:receipt['inputs'].update(objects['quiet_talon_trot']['inputs'])
    receipt['graphics_rate']=graphics_rate
    if graphics_rate:receipt['inputs'].update(objects['graphics_rate']['inputs'])
    receipt['definitions']=expected_order
    # Current shared-object frames replace the prior-receipt values above; each key keeps its first position. Same-run
    # join: the object-measured frames equal the translated frames measured from this image's boot.c (selected_frame_facts).
    assert (frame_facts['bone_frame_bytes']==selected_shared['bone']['frames']['func_800DCF48']
            and frame_facts['leaf_frame_bytes']==selected_shared['leaf']['frames']['func_800DD998']
            and frame_facts['player_frames']==selected_shared['player']['frames']
            and frame_facts['pair_frames']==selected_shared['pair']['frames']), \
        ('Object frames differ from the same-run translated frames',frame_facts,{k:selected_shared[k]['frames'] for k in ('bone','leaf','player','pair')})
    receipt['bone_frame_bytes']=selected_shared['bone']['frames']['func_800DCF48']
    receipt['leaf_frame_bytes']=selected_shared['leaf']['frames']['func_800DD998']
    receipt['player_frames']=selected_shared['player']['frames']
    receipt['pair_frames']=selected_shared['pair']['frames']
    receipt['actor_frames']=selected_shared['actor']['frames']
    receipt['inputs'].update(fresh_lifecycle['inputs'])
    receipt['helper_definitions']+=modern_owner.HELPERS if modern_fps else []
    # New-owner path: each generic owner's codegen names are .text helper rows (CMake's provider/helper counts follow); its
    # record is under receipt['objects'] and its declared inputs join the receipt.
    receipt['generic_owners']=dict(units=sorted(generic),names=generic_names)
    receipt['helper_definitions']+=generic_names+text_statics
    for name in generic:receipt['inputs'].update(objects[name]['inputs'])
    # The image extent replaces the pool extent recorded above, which moves to its own key.
    receipt['image_final_extent']=hex(0x80801000+len(binary))
    receipt['pool_final_extent']=hex(ranges[-1][1])
    receipt['demo_timing']=demo
    receipt['helper_definitions']+=DEMO_HELPERS if demo_timing else []
    receipt['pre_background']=pre
    receipt['helper_definitions']+=PRE_HELPERS if pre_background else []
    receipt['pre_background_bodies']=list(PRE_BODIES) if pre_background else []
    receipt['demo_bodies']=list(DEMO_BODIES) if demo_timing else []
    receipt['shadow_projection']=shadow
    receipt['helper_definitions']+=shadow_helpers if shadow_fix else []
    receipt['shadow_coefficients']=shadow_coefficients
    if shadow_fix:receipt['inputs'][str(source/'shadow_projection.c')]=h(source/'shadow_projection.c')
    receipt['inputs'][str(source/'camera_actor_admission.h')]=h(source/'camera_actor_admission.h')
    receipt['inputs'][str(root/'patches/silo/render_bridge.c')]=h(root/'patches/silo/render_bridge.c')
    if demo_timing:
        # The demo_timing catalogue row's declared source/header inputs, already hashed above.
        receipt['inputs'].update(objects['demo_timing']['inputs'])
    if selected_actor:
        receipt['actor_frames']=selected_actor['actor']['frames']
        receipt['pair_frames']=selected_actor['pair']['frames']
        receipt['actor_root_objects']=selected_actor
    receipt['actor_palette_enabled']=actor_palette
    receipt['actor_palette_compile_define']='TOOIE_ACTOR_PALETTE='+str(int(actor_palette))
    # B2: the owner module, the dependency lock, the declared A7 header domain, the owned camera_state unit's declared
    # local/public inputs (the transition units' inputs are added above when selected) and each owned camera-loop
    # role's declared source/authored-header inputs.
    receipt['inputs'].update(guest_build_inputs.provenance(root))
    receipt['inputs'].update(objects[CAMERA_STATE_UNIT]['inputs'])
    for name in guest_build_inputs.CAMERA_LOOP_ROLES:
        if name in objects:
            receipt['inputs'].update(objects[name]['inputs'])
    receipt['guest_header_domain']=guest_build_inputs.patch_headers(root).record()
    # Corrected codegen (BK only): the consumed source-owned tool, equal to RAW_BINDING's record. The existing
    # provenance gains its maintained patch/owner/driver and the executable.
    receipt['codegen_fp']=codegen_fp_owner.require_same(root,raw_binding.get('codegen_fp'),codegen_fp)
    receipt['inputs'].update(codegen_fp_owner.provenance(root,codegen_fp))
    if carrier_inputs is not None:
        # B2-14: the verified carrier's true prerequisites, rechecked before publication. Different evidence already
        # recorded under the same key is refused, never overwritten.
        current_carrier_inputs = carrier_hashes(carrier_dependencies)
        assert current_carrier_inputs == carrier_inputs, 'Carrier dependency changed during image preparation'
        conflicts = []
        for path, digest in carrier_inputs.items():
            recorded = receipt['inputs'].get(path, digest)
            if recorded != digest:
                conflicts.append(path)
        assert not conflicts, ('Carrier inputs conflict with image receipt evidence', conflicts)
        receipt['inputs'].update(carrier_inputs)
        receipt['carrier_dependencies'] = list(carrier_dependencies)
    receipt['inputs']=dict(sorted(receipt['inputs'].items()))
    if image_fresh is not None:
        # B2-19: the ordered true dependencies for the later selected ensure: the entry semantic snapshot, the actual
        # compiler-returned and verified carrier closure, the upstream link inputs and this receipt's input evidence.
        receipt['dependencies']=_image_dependencies(image_fresh,[*inputs,*receipt['inputs'],out/'RAW_BINDING.json'])
        # Truthful execution metadata; never a freshness prerequisite.
        receipt['link_codegen_reused']=image_record is not None
        _image_recheck(image_fresh,image_fields,image_data,image_config)
    _write_text_if_changed(out/'receipt.json',json.dumps(receipt,indent=2)+'\n')
    if image_fresh is not None:
        _image_publish(image_fresh,image_fields,image_data,image_config)
    return receipt

def prepare(root,output,run,raw=False,image=False,actor_palette=False,shadow_observer=False,demo_timing=False,shadow_fix=False,pre_background=False,cpu625=False,minimum_host=False,npc665=False,backpack621=False,shadow_coefficients=False,first_person_aim=False,flap_flip_landing=False,player_boundary=False,codegen_cmake=None,carrier=None):
    # P4b: the BK pipeline (CPU625 + Flap Flip) is the only camera composition. It retires the P04b redirect: the
    # original vertex address plus the BK PARSED wait own vertex lifetime. The former bk_pipeline=False composition
    # (P04b ckpack copy storage and the BK-off CPU625/NPC665/secondary transports) is retired, so any other selection is
    # refused here, before any output, raw, codegen or image work.
    if not (cpu625 is True and flap_flip_landing is True):
        raise ValueError('The camera composition is the BK pipeline only: select CPU625 and the Flap Flip landing '
                         '(the non-BK camera composition is retired)')
    assert carrier is None or (image and backpack621 is True), 'An explicit 621OFF carrier binding needs the 621 image that consumes it'
    output.mkdir(exist_ok=True)
    quiet_talon_trot=bool(backpack621 and shadow_coefficients and minimum_host)
    talon_trot_toggle=quiet_talon_trot
    # E: the explicit guest player-boundary profile; recorded by the image and matched by CMake, never inferred.
    assert type(player_boundary) is bool
    # B2-14: an explicit carrier is refused before any raw, codegen or image work unless it is the supported profile.
    if carrier is not None:
        carrier_selection(actor_palette, pre_background, cpu625, npc665, False, True)
    # Corrected codegen: the BK composition builds/selects the source-owned condition-bit tool once, here, before raw or
    # image work, and both owners consume this same validated choice. codegen_cmake selects only the host CMake.
    codegen_fp=None
    if raw or image:
        codegen_fp=codegen_fp_owner.build(root,cmake=codegen_cmake)
    else:
        assert codegen_cmake is None, 'The corrected codegen CMake prerequisite builds only the BK composition tool'
    if raw:
        receipt=prepare_raw(root,output,run,shadow_observer,demo_timing,shadow_fix,pre_background,actor_palette,cpu625,minimum_host,npc665,backpack621,quiet_talon_trot,talon_trot_toggle,first_person_aim,flap_flip_landing,codegen_fp=codegen_fp);write_if_changed(output/'RAW_BINDING.json',json.dumps(receipt,indent=2)+'\n');print('camera raw',sha(output/'RAW_BINDING.json'))
    if image:
        receipt=prepare_image(root,output,run,actor_palette,demo_timing,shadow_fix,pre_background,cpu625,minimum_host,npc665,backpack621,shadow_coefficients,quiet_talon_trot,talon_trot_toggle,first_person_aim,flap_flip_landing,player_boundary=player_boundary,codegen_fp=codegen_fp,carrier=carrier);print('camera image',sha(output/'receipt.json'))
