"""Maintained player guest recipe: baseline raw, boot/core1/heap, then the selected
621 composition with the existing shadow policy, qualified hand labels
and a public refresh-rate command using the intended game/demo cadence.

Run under the existing WSL codegen environment after tools/prepare_codegen.py has
produced config/, generated/heap-patch-products/ and generated/core2-expected.bin
from the user's validated ROM (--rom) and decomp build. Every step writes only
fresh build/windows-dev/baseline outputs.

Every input derives from the user's ROM and the pinned maintained sources. The retired
layout-3 Silo standalone image is recorded only by its facts in prepare_camera_bridge.py;
its data symbols and fixture frames are derived there from this build's own products.
"""
import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import guest_build_inputs as _catalogue  # noqa: E402  the one declaration of each owner's force replacements


BASELINE = 'build/windows-dev/baseline'
CAMERA = BASELINE + '/render-bridge-camera-candidate/composition-v2'
OUTPUTS = [BASELINE + '/raw', BASELINE + '/heap-patch', CAMERA,
           BASELINE + '/core1-publication', BASELINE + '/core2-publication', BASELINE + '/ipl3-scatter']
# Explicit render-bridge flags; shadow_observer stays OFF. Quiet/Toggled Talon
# Trot follow backpack621 + shadow-coefficients + minimum-host in camera preparation.
# The receipt and independent image pins below identify the complete selection.
# E: the explicit guest player-boundary compile profile (TOOIE_PLAYER_BOUNDARY 0/1), passed and recorded here. CMake
# rejects a native TOOIE_BASELINE_PLAYER_BOUNDARY mismatch. The selected profile is OFF; ON stays a retained profile.
PLAYER_BOUNDARY = 0
SELECTION = ['--actor-palette', '--demo-timing', '--shadow-fix', '--pre-background', '--cpu625',
             '--minimum-host', '--npc665', '--backpack621', '--shadow-coefficients', '--first-person-aim', '--flap-flip-landing',
             '--player-boundary', str(PLAYER_BOUNDARY)]
# Historical quiet-only image: 3ab2614823ac33e1d6f271aeb0ba6a34f8457efcbf5b75da6d2c4b952f7c7e7e
PRE_MUSIC_IMAGE_SHA256 = '290755f1ecd95da325877c5dab99ed807c8bc373db04ec1c8a3a85fc633f6aaf'
PRE_MUSIC_IMAGE_BYTES = 320976
PRE_MUSIC_LAYOUT_SHA256 = 'b726ebea67ddb48241d9fe590a41048ca7d89c576158ac36297098526746b8c7'
# Unqualified music composition: root installs only measured, independently checked pins.
# Pre-transition-C BK image (historical, and the C candidate's required old prefix):
#   6845c8ced20a737a46324e7d388cf9c73e07d6f32d8dda8a71467bb8661f5bc8, 1769616 bytes ending 0x809B1090,
#   layout 528e3e1e2a368b93855ed07f496058d6410e585b636f77e2344ee2cfe0d908a9.
# TRANSITION_UNQUALIFIED: root replaces these three only from measured, reviewed transition C evidence.
IMAGE_SHA256 = '0699b518a24a322cd3a2fd756b7f20eeee4ecd999e6b5053c555b1871bfc0c27'
IMAGE_BYTES = 1789604
LAYOUT_SHA256 = '5bfa8a40384c2fd49480fec0862936c6a0b931310f1ed59c2fd12fc8a1e66032'
ROM_SHA256 = '9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583'
DECOMPRESSED_SHA256 = '8c9d316b2edca686ec8393ddf95d480a7dfd9879ef434dbcfc4ea3000f2ffe89'
# GRAPHICS_UNQUALIFIED: E's guest frame operation reflows the BK image (the shared force section and every following
# address), so the pre-E pins above remain history and are never a prefix. Root replaces these three only from its own
# measured, reviewed GRAPHICS_UNQUALIFIED_LINK.json evidence, never from a hash of the candidate itself.
GRAPHICS_UNQUALIFIED = 'GRAPHICS_UNQUALIFIED'
GRAPHICS_IMAGE_SHA256 = '45ba7256eb7a47d17647fd1dac8b04c5f4c540aad78251c9b804180f992a04f5'
GRAPHICS_IMAGE_BYTES = 1790936
GRAPHICS_LAYOUT_SHA256 = '5ebd8683dd83b6c162070edc026f4c64f8f1b14c31437a461b8224eb4124f8b7'
# OVERLAY_CALLERS_UNQUALIFIED: G's four known overlay-caller replacements grow the shared force section, and its helper
# and call context follow E's tail. This reflows the BK image again, so the E pins above remain history and are never a
# prefix. Root replaces these three only from its own measured, reviewed OVERLAY_CALLERS_UNQUALIFIED_LINK.json
# evidence, never from a hash of the candidate itself.
OVERLAY_CALLERS_UNQUALIFIED = 'OVERLAY_CALLERS_UNQUALIFIED'
OVERLAY_CALLERS_IMAGE_SHA256 = '08197742d1771414efc1602f8b5a000b8b2264be43230d9c913ae6e1d29f6945'
OVERLAY_CALLERS_IMAGE_BYTES = 1791972
OVERLAY_CALLERS_LAYOUT_SHA256 = '0ae411a9978fadb05235accadf02d99ae46244076a88db1f6127cb02fc06a418'
# MODEL_UNQUALIFIED: the model operation's replacement closes the shared force section, and its helpers and literals follow
# G's context. This reflows the BK image again, so the G pins above remain history and are never a prefix. Root replaces
# these three only from its own measured, reviewed MODEL_UNQUALIFIED_LINK.json evidence, never from a hash of the
# candidate itself.
MODEL_UNQUALIFIED = 'MODEL_UNQUALIFIED'
# The P1+P2 whole bodies (F/O13 player update, E/O21 PRE) reflow this same image by 0x650 bytes. The prior pins are
# history and never a prefix (IMAGE_DELTA_05.json).
PREVIOUS_MODEL_IMAGE_SHA256 = 'a25d6ef986da81dc97f0ac7b295e7e14bd1b4b761fc9c6003a96604580c91bed'
PREVIOUS_MODEL_IMAGE_BYTES = 1813888
PREVIOUS_MODEL_LAYOUT_SHA256 = '99f50feda9d8865a700ef09e90176fd47cb706119350d00795d1da9963b9469a'
# Source authority: no selected image, layout or maintained guest source is pinned here. admit_selected checks the image
# and layout against this run's receipt; the ensure manifest records every dependency and product digest (same-run
# custody, not a reviewed-image or semantic check). The last reviewed values remain in the operation-fixture bindings.
# F cutscene, model geometry, sort, cull/LOD and player providers join this same connected MODEL_UNQUALIFIED image; no
# separate gate. Their membership is each unit's guest_build_inputs force_definitions (compared sorted: the order is the
# measured object order). The raw bindings' retired-hook inventories below stay independent facts. The measured
# ACTOR1/PRE1 candidate object digests are recorded measurements only, never admission pins.
def _declared(unit_id):
    return sorted(_catalogue.UNITS[unit_id].force_definitions)


CUTSCENE_FORCE = _declared(_catalogue.CUTSCENE_PATCHES_UNIT)
GEOMETRY_FORCE = _declared(_catalogue.MODEL_GEOMETRY_UNIT)
SORT_FORCE = _declared(_catalogue.MODEL_SORT_UNIT)
CULL_FORCE = _declared(_catalogue.MODEL_CULL_LOD_UNIT)
CULL_OBJECT_SHA256 = '8c0e835a61389672a1cdb15ad9db0febe183b8be0ed66d9ea4d7002c5775a0fa'
PLAYER_FORCE = _declared(_catalogue.PLAYER_MODEL_PATCHES_UNIT)
PLAYER_OBJECT_SHA256 = '81a74cd426929a2557843388ee09c8e8f77e208e1e4df6a2b3f9300385800ae2'
PLAYER_RETIRED_WRAPPERS = ['baseline_bk_player_lod_distance', 'baseline_bk_player_lod_initial_begin',
                           'baseline_bk_player_lod_initial', 'baseline_bk_player_lod_initial_end',
                           'baseline_bk_attachment_begin', 'baseline_bk_attachment_end']
# Native publication references that Baseline.cmake authenticates at configure.
CORE1_OBSERVATION = BASELINE + '/core1-publication/core1-observation.bin'
CORE1_RANGE = (0x01E29B60, 0x01E5AEB0)  # Decompressed ROM core1 slice, 201552 bytes.
CORE1_SHA256 = '965ccdb935542a113c1d58e12fccdb3ff326f3c02abebdda95cc7657403d7ad0'
CORE2_OBSERVATION = BASELINE + '/core2-publication/core2-observation.bin'
CORE2_SHA256 = '6522eefee489b670fb24e594642c5bfb693e639e2c6d82c40dc9fe2eaa12adc7'
IPL3_SHAPE = BASELINE + '/ipl3-scatter/ipl3_shape.hpp'
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()


def prepare_native_references(root, rom):
    """Core1/core2 observation bytes and the IPL3 shape from the validated ROM inputs."""
    if sha(rom) != ROM_SHA256:
        raise ValueError('NTSC-U ROM identity mismatch')
    decompressed = (root / 'deps/banjo-tooie/decompressed.us.z64').read_bytes()
    if hashlib.sha256(decompressed).hexdigest() != DECOMPRESSED_SHA256:
        raise ValueError('decompressed ROM identity mismatch')
    # Core2 is prepare_codegen's ELF-checked inflation of the ROM's compressed core2 streams.
    for name, data, digest in [(CORE1_OBSERVATION, decompressed[CORE1_RANGE[0]:CORE1_RANGE[1]], CORE1_SHA256),
                               (CORE2_OBSERVATION, (root / 'generated/core2-expected.bin').read_bytes(), CORE2_SHA256)]:
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f'native reference differs from its pin: {name}')
        (root / name).parent.mkdir(parents=True)
        (root / name).write_bytes(data)
    sys.path.insert(0, str(root / 'tools'))
    from prepare_ipl3_shape import prepare as prepare_ipl3_shape
    (root / IPL3_SHAPE).parent.mkdir(parents=True)
    prepare_ipl3_shape(rom, root / IPL3_SHAPE)


def main():
    # The camera/render/Silo steps check identity with assert; never skip them.
    if not __debug__:  # also false when PYTHONOPTIMIZE is set
        raise SystemExit('prepare_player_guest.py: required validation uses assert; '
                         'run without -O and with PYTHONOPTIMIZE unset')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path.cwd())
    parser.add_argument('--rom', type=Path, required=True, help='User-supplied NTSC-U ROM; never copied')
    args = parser.parse_args()
    root, rom = args.root.resolve(), args.rom.resolve()
    if sys.platform != 'linux':
        raise RuntimeError('Use the existing WSL codegen environment')
    for name in OUTPUTS:
        if (root / name).exists():
            raise ValueError(f'fresh build tree required; preserve existing {name}')
    prepare_native_references(root, rom)
    tools = root / 'tools/baseline'
    def step(script, *args):
        subprocess.run([sys.executable, str(tools / script), '--root', str(root), *args], cwd=root, check=True)
    step('prepare_baseline_raw.py')
    step('prepare_boot_heap.py')
    # The 621 image proves its existing owner objects unchanged against a same-selection OFF carrier.
    sys.path.insert(0, str(tools))
    import prepare_camera_bridge as camera_owner
    camera = root / CAMERA
    camera.mkdir(parents=True)
    def run(command, label):
        with (camera / label).open('w') as log:
            subprocess.run(list(map(str, command)), cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    # P04a/BK: the carrier's CPU625 object must use the image's ckpack copy-storage selection, which
    # prepare_camera_bridge.prepare derives: the default BK pipeline (CPU625 + Flap Flip) retires P04b,
    # so the selected image compiles CPU625 without copy storage. The 621 custody check
    # (prepare_image, "621 unchanged existing owner object") then compares like objects.
    # L06c-2/L06c-4: under that BK selection neither the carrier nor the image builds an NPC665 or CPU625
    # object, so the custody check compares the player object only; BK-OFF carriers keep both custodies.
    camera_owner.compile_backpack621_carrier(root, camera, run, actor_palette=True, pre_background=True,
                                             cpu625=True, npc665=True, ckpack_copy_storage=False,
                                             bk_pipeline=True)
    step('prepare_render_bridge.py', '--camera', '--raw', '--image', *SELECTION)
    record = admit_selected(root, camera)
    (camera / 'PLAYER_GUEST.json').write_text(json.dumps(record, indent=2) + '\n')
    print(json.dumps({k: record[k] for k in ('image_sha256', 'image_bytes', 'layout_sha256')}))


def admit_selected(root, camera):
    # Every final selected image/raw/provider/layout/profile admission of the camera image directory, shared by the
    # fresh main, the ensure and the read-only admission. Reads only; returns the PLAYER_GUEST record. The body below is the unchanged fresh admission (it uses only root and camera).
    root, camera = Path(root), Path(camera)
    # Source authority: no reviewed whole-image, layout or byte-size pin gates this image (the pin groups above are
    # history and never a prefix). Same-run custody only: the image and its layout header are the bytes this run's
    # receipt recorded, and the ensure manifest records them as products. Not a reviewed-image or semantic check.
    image, receipt = camera / 'boot.bin', json.loads((camera / 'receipt.json').read_text())
    recorded = receipt.get('outputs') if isinstance(receipt.get('outputs'), dict) else {}
    image_sha256, image_bytes = sha(image), image.stat().st_size
    layout_sha256 = sha(camera / 'render_bridge_layout.h')
    if (recorded.get('boot.bin') != image_sha256 or receipt.get('image_bytes') != image_bytes
            or recorded.get('render_bridge_layout.h') != layout_sha256):
        raise ValueError('selected player guest image/layout/policy differs')
    graphics = receipt.get('graphics')
    if (not isinstance(graphics, dict) or graphics.get('player_boundary') is not bool(PLAYER_BOUNDARY)
            or graphics.get('profile', {}).get('TOOIE_PLAYER_BOUNDARY') != PLAYER_BOUNDARY):
        raise ValueError('selected player guest graphics profile differs')
    callers = receipt.get('overlay_callers')
    overlay_force = _declared(_catalogue.OVERLAY_PATCHES_UNIT)
    overlay_imports = {'tooie_overlay_move_check_recomp', 'tooie_overlay_move_complete_recomp',
                       'tooie_overlay_unload_check_recomp', 'tooie_overlay_unload_prefree_recomp',
                       'tooie_overlay_publish_recomp'}
    helpers = callers.get('helpers', {}) if isinstance(callers, dict) else {}
    helper_names, helper_locals = helpers.get('names') or [], helpers.get('local_names') or []
    if (not isinstance(callers, dict) or 'context_bytes' in callers
            or sorted(callers.get('force', [])) != overlay_force
            or 'tooie_overlay_fresh_normal_ready' not in helper_names or helpers.get('private_name') not in helper_locals
            or sorted(helper_locals) != sorted(name for name in helper_names
                                               if name != 'tooie_overlay_fresh_normal_ready')
            or set(callers.get('native_imports', {})) != overlay_imports):
        raise ValueError('selected player guest overlay-caller composition differs')
    # G11: the raw retires both inherited ovl_unload rows (819E4 entry, 81A74 prefree) only with this connected image.
    overlay_raw = json.loads((camera / 'RAW_BINDING.json').read_text())
    if (overlay_raw.get('overlay_callers') is not True
            or sorted(overlay_raw.get('overlay_replacements', [])) != overlay_force
            or overlay_raw.get('bk_retired_unload_hook_pcs') != ['0x800819e4', '0x80081a74']
            or overlay_raw.get('overlay_retained_unload_hook_pcs') != []):
        raise ValueError('selected player guest overlay-caller raw retirement differs')
    model = receipt.get('model')
    model_helpers = model.get('helpers', {}) if isinstance(model, dict) else {}
    model_names, model_locals = model_helpers.get('names') or [], model_helpers.get('local_names') or {}
    objects = receipt.get('objects')
    model_unit = objects.get('model_patches') if isinstance(objects, dict) else None
    model_private = model_unit.get('private') if isinstance(model_unit, dict) else None
    if (not isinstance(model, dict) or sorted(model.get('force') or []) != _declared(_catalogue.MODEL_PATCHES_UNIT)
            or not model_names or len(set(model_names)) != len(model_names)
            or sorted(model_names) != sorted(model_locals)
            or sorted(model_locals.values()) != sorted(model_private or [])
            or len(set(model_locals.values())) != len(model_locals)
            or 'tooie_model_bit40_projection' not in model_locals.values()
            or model.get('actor_palette') is not receipt.get('actor_palette_enabled')
            or model.get('pre_background') is not isinstance(receipt.get('pre_background'), dict)):
        raise ValueError('selected player guest model composition differs')
    geometry = model.get('geometry')
    geometry_raw = json.loads((camera / 'RAW_BINDING.json').read_text())
    if (not isinstance(geometry, dict) or sorted(geometry.get('force') or []) != GEOMETRY_FORCE
            or geometry.get('profile') != model.get('profile')
            or geometry_raw.get('model_geometry') is not True
            or sorted(geometry_raw.get('model_geometry_replacements') or []) != GEOMETRY_FORCE
            or geometry_raw.get('bk_graph_hook_pcs') != []
            or len(geometry_raw.get('bk_retired_graph_hooks') or []) != 13):
        raise ValueError('selected player guest model geometry composition or graph-hook retirement differs')
    # Model sort: the receipt's sort record and the raw retirement name the same three providers and profile. The raw
    # installs no sort hook or NOP edit and records the nine retired hooks and the twelve reversed NOP edits.
    sort = model.get('sort')
    if (not isinstance(sort, dict) or sorted(sort.get('force') or []) != SORT_FORCE
            or sort.get('profile') != model.get('profile')
            or geometry_raw.get('model_sort') is not True
            or sorted(geometry_raw.get('model_sort_replacements') or []) != SORT_FORCE
            or geometry_raw.get('bk_sort_hook_pcs') != [] or geometry_raw.get('bk_sort_nop_pcs') != []
            or len(geometry_raw.get('bk_retired_sort_hooks') or []) != 9
            or len(geometry_raw.get('bk_retired_sort_nops') or []) != 12):
        raise ValueError('selected player guest model sort composition or sort hook/NOP retirement differs')
    # Model cull/LOD: the receipt's cull record and the raw retirement name the same eight providers, in order, and profile.
    cull = model.get('cull')
    if (not isinstance(cull, dict) or sorted(cull.get('force') or []) != CULL_FORCE
            or cull.get('profile') != model.get('profile') or cull.get('legacy_hook_count') != 0
            or geometry_raw.get('model_cull_lod') is not True
            or sorted(geometry_raw.get('model_cull_lod_replacements') or []) != CULL_FORCE
            or geometry_raw.get('bk_pipeline_hook_pcs') != []
            or len(geometry_raw.get('bk_retired_cull_hooks') or []) != 9
            or sorted(geometry_raw.get('cull_original_raw') or {}) != sorted(CULL_FORCE)):
        raise ValueError('selected player guest model cull/LOD composition or predicate/LOD hook retirement differs')
    # Model player: the receipt's player record and the raw retirement name the same six providers, in order, and profile,
    # from the reviewed source42 C/H. The six original raw rows stay clean and all six former native rows are retired.
    player = model.get('player')
    player_raw_rows = geometry_raw.get('player_original_raw') or {}
    player_retired_names = [row.get('name') for row in geometry_raw.get('bk_retired_player_hooks') or []]
    player_raw_clean = (
        sorted(player_raw_rows) == sorted(PLAYER_FORCE)
        and all(row.get('raw_equal') is True for row in player_raw_rows.values()))
    player_admitted = (
        isinstance(player, dict)
        and sorted(player.get('force') or []) == PLAYER_FORCE
        and player.get('profile') == model.get('profile')
        and player.get('legacy_hook_count') == 0
        and player.get('source_sha256') == sha(root / 'patches/player_model_patches.c')
        and isinstance(player.get('ram'), int)
        and isinstance(player.get('bytes'), int)
        and geometry_raw.get('player_model') is True
        and sorted(geometry_raw.get('player_model_replacements') or []) == PLAYER_FORCE
        and geometry_raw.get('bk_pipeline_hook_pcs') == []
        and geometry_raw.get('bk_attach_hook_pcs') == []
        and player_retired_names == PLAYER_RETIRED_WRAPPERS
        and player_raw_clean)
    if not player_admitted:
        raise ValueError('selected player guest model player composition or player/attachment hook retirement differs')
    # The generated model layout binds the six to the cull/LOD eight's shared force slot with their measured extent.
    model_layout = (camera / 'model_selection_layout.h').read_text()
    player_section = re.findall(r'^#define TOOIE_MODEL_PLAYER_FORCE_SECTION (\d+)u$', model_layout, re.M)
    cull_section = re.findall(r'^#define TOOIE_MODEL_CULL_FORCE_SECTION (\d+)u$', model_layout, re.M)
    player_layout_lines = ['#define TOOIE_MODEL_PLAYER_FORCE_FUNCS %du' % len(PLAYER_FORCE),
                           '#define TOOIE_MODEL_PLAYER_FORCE_RAM 0x%08Xu' % player['ram'],
                           '#define TOOIE_MODEL_PLAYER_FORCE_BYTES %du' % player['bytes']]
    layout_rows = model_layout.splitlines()
    player_layout_ok = (
        len(player_section) == 1
        and player_section == cull_section
        and int(player_section[0]) > 0
        and all(layout_rows.count(line) == 1 for line in player_layout_lines))
    if not player_layout_ok:
        raise ValueError('selected player guest model player layout differs')
    # F: the receipt's cutscene record and the raw transport retirement name the same three providers and profile.
    cutscene = receipt.get('cutscene')
    raw_binding = json.loads((camera / 'RAW_BINDING.json').read_text())
    cutscene_profile = cutscene.get('profile', {}) if isinstance(cutscene, dict) else {}
    actor = 1 if receipt.get('actor_palette_enabled') is True else 0
    if (not isinstance(cutscene, dict) or sorted(cutscene.get('force') or []) != CUTSCENE_FORCE
            or cutscene_profile != {'TOOIE_BASELINE_HOST': 1, 'TOOIE_PLAYER_BOUNDARY': PLAYER_BOUNDARY, 'TOOIE_ACTOR_PALETTE': actor}
            or cutscene.get('source_sha256') != sha(root / 'patches/cutscene_patches.c')
            or cutscene.get('legacy_hook_count') != 0 or len(cutscene.get('retired_hooks', [])) != 3
            or raw_binding.get('cutscene_providers') is not True or raw_binding.get('host_hook_functions') != []
            or sorted(raw_binding.get('cutscene_provider_functions') or []) != CUTSCENE_FORCE):
        raise ValueError('selected player guest cutscene provider composition differs')
    for flag in ('shadow_coefficients', 'talon_trot_toggle',
                 'first_person_aim', 'flap_flip_landing'):
        if receipt.get(flag) is not True:
            raise ValueError('selected player guest image/layout/policy differs')
    record = dict(selection=SELECTION, image_sha256=image_sha256, image_bytes=image_bytes,
                  layout_sha256=layout_sha256, player_boundary=PLAYER_BOUNDARY,
                  cutscene_force=cutscene['force'], cutscene_object_sha256=cutscene['object_sha256'],
                  geometry_force=geometry['force'], geometry_object_sha256=geometry['object_sha256'],
                  sort_force=sort['force'], sort_object_sha256=sort['object_sha256'],
                  cull_force=cull['force'], cull_object_sha256=cull['object_sha256'],
                  cull_measured_object_sha256=CULL_OBJECT_SHA256, cull_measured_object_equal=cull.get('measured_object_equal'),
                  player_force=player['force'], player_object_sha256=player['object_sha256'],
                  player_source_sha256=sha(root / 'patches/player_model_patches.c'),
                  player_header_sha256=sha(root / 'patches/player_model_layout.h'),
                  player_measured_object_sha256=PLAYER_OBJECT_SHA256,
                  player_measured_object_equal=player.get('measured_object_equal'),
                  previous_model_image_sha256=PREVIOUS_MODEL_IMAGE_SHA256,
                  pre_model_image_sha256=OVERLAY_CALLERS_IMAGE_SHA256,
                  pre_overlay_callers_image_sha256=GRAPHICS_IMAGE_SHA256,
                  pre_graphics_image_sha256=IMAGE_SHA256, raw_binding_sha256=sha(camera / 'RAW_BINDING.json'),
                  receipt_sha256=sha(camera / 'receipt.json'),
                  baseline_raw=json.loads((root / BASELINE / 'raw-receipt.json').read_text())['outputs'],
                  native_references={name: sha(root / name) for name in (CORE1_OBSERVATION, CORE2_OBSERVATION, IPL3_SHAPE)})
    return record


# Selected ensure. The actual existing stages run in the fresh recipe's order, each through its own reusable owner,
# cache and independent guards, then the shared final admission above. Scope: the selected windows-player/windows-dev
# composition under the fixed build/windows-dev producer paths. Neither the fresh main above nor
# prepare_codegen --player-inputs is called here; both keep their fresh-tree refusals.
ENSURE = BASELINE + '/selected-ensure'
ENSURE_SCHEMA = 'tooie-selected-guest-ensure/3'
CANONICAL_HEAP_OBJECT = 'generated/heap-patch-products/heap.o'
DECOMPRESSED_ROM = 'deps/banjo-tooie/decompressed.us.z64'
CORE2_EXPECTED = 'generated/core2-expected.bin'
# Ensure-owned outputs. A producer-returned dependency under one is an owned intermediate (a stage-local input), never
# an aggregate source prerequisite, so the aggregate edge has no self, BYPRODUCT, state, log or receipt cycle.
OWNED_DIRECTORIES = (BASELINE + '/raw', BASELINE + '/heap-patch', CAMERA, BASELINE + '/core1-publication',
                     BASELINE + '/core2-publication', BASELINE + '/ipl3-scatter', ENSURE,
                     'generated/heap-patch-products', 'generated/heap-stage-state')
# Native-consumed camera products the existing Baseline.cmake readers name (the selected boot patch directory is this
# image directory); the camera raw roster joins them from RAW_BINDING.json.
# Superseding the guessed subset: B19a's own finite IMAGE_PRODUCTS is the camera image ownership. Only the native
# metadata Baseline.cmake parses beside it is named here; the camera raw roster joins them in ensure().
CAMERA_METADATA = ('receipt.json', 'RAW_BINDING.json')
BACKSLASH = chr(92)
# Make/Ninja depfile line continuation: space, backslash, newline, indent.
CONTINUATION = ' ' + BACKSLASH + chr(10) + '  '


def _plain_file(path):
    # None when absent; otherwise the lstat of one plain single-link regular file. A symlink, alias, non-regular or
    # multi-link entry refuses, so nothing is ever read as ours or written through it.
    try:
        info = os.lstat(path)
    except FileNotFoundError:
        return None
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError(f'owned file is linked, aliased or not a plain regular file: {path}')
    return info


def _owned_directory(root, relative):
    # One anchored owned directory below the resolved app root: every component is a real directory, never a symlink or
    # junction. Absent components are created one at a time; a redirected one refuses before anything is written.
    path = Path(root)
    for part in Path(relative).parts:
        path = path / part
        if path.is_symlink() or (path.exists() and not path.is_dir()):
            raise ValueError(f'owned directory is redirected or not a directory: {path}')
        if not path.exists():
            path.mkdir()
    return path


def _write_owned(directory, name, data, atomic=False):
    # One fixed owned file in an anchored owned directory, written only when its bytes differ, so completion and products
    # stay stable when bytes do. The destination and its fixed temp must be absent or plain single-link files: an
    # admitted input or foreign file hardlinked or aliased there is refused, never overwritten. Ensure-state files use
    # an exclusive temp and an atomic replace; producer-directory files are written in place as their producers write
    # them, so no foreign temp file ever appears in a producer directory.
    path = Path(directory) / name
    data = data.encode('utf-8') if isinstance(data, str) else data
    if _plain_file(path) is not None and path.read_bytes() == data:
        return False
    flags = os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW
    if atomic:
        temp = Path(directory) / (name + '.tmp')
        if _plain_file(temp) is not None:
            temp.unlink()
        with os.fdopen(os.open(temp, flags | os.O_EXCL, 0o644), 'wb') as output:
            output.write(data)
        os.replace(temp, path)
    else:
        with os.fdopen(os.open(path, flags, 0o644), 'wb') as output:
            info = os.fstat(output.fileno())
            if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
                raise ValueError(f'owned file is linked or not a plain regular file: {path}')
            output.truncate(0)
            output.write(data)
    return True


def _stage_run(root, directory):
    # The fresh recipe's runner: each actual command's log stays in its own stage directory.
    def run(command, label):
        with (directory / label).open('w') as log:
            subprocess.run(list(map(str, command)), cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True)
    return run


def _selection_kwargs():
    # camera.prepare keywords of exactly SELECTION; nothing is added or inferred.
    kwargs, index = {}, 0
    while index < len(SELECTION):
        flag = SELECTION[index]
        name = flag[2:].replace('-', '_')
        if flag == '--player-boundary':
            kwargs[name] = bool(int(SELECTION[index + 1]))
            index += 2
        else:
            kwargs[name] = True
            index += 1
    if kwargs.get('player_boundary') is not bool(PLAYER_BOUNDARY):
        raise ValueError('selected player-boundary profile differs')
    return kwargs


def ensure_native_references(root, rom, state, ipl3):
    # The fresh prepare_native_references derivation and pins, written only when bytes differ, into anchored owned
    # directories. The IPL3 shape is rederived only when its tool or the pinned ROM key changed or its output differs
    # from the recorded one; its fixed candidate and key follow the same plain single-link custody.
    if sha(rom) != ROM_SHA256:
        raise ValueError('NTSC-U ROM identity mismatch')
    decompressed = (root / DECOMPRESSED_ROM).read_bytes()
    if hashlib.sha256(decompressed).hexdigest() != DECOMPRESSED_SHA256:
        raise ValueError('decompressed ROM identity mismatch')
    for name, data, digest in [(CORE1_OBSERVATION, decompressed[CORE1_RANGE[0]:CORE1_RANGE[1]], CORE1_SHA256),
                               (CORE2_OBSERVATION, (root / CORE2_EXPECTED).read_bytes(), CORE2_SHA256)]:
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f'native reference differs from its pin: {name}')
        _write_owned(_owned_directory(root, Path(name).parent), Path(name).name, data)
    target_directory = _owned_directory(root, Path(IPL3_SHAPE).parent)
    target = target_directory / Path(IPL3_SHAPE).name
    key = dict(schema='tooie-selected-ipl3-shape/1', rom_sha256=ROM_SHA256, tool_sha256=sha(ipl3.__file__))
    record = state / 'ipl3-shape.key.json'
    if _plain_file(target) is not None and _plain_file(record) is not None:
        if json.loads(record.read_text()) == dict(key, output_sha256=sha(target)):
            return
    candidates = _owned_directory(root, ENSURE + '/ipl3-candidate')
    candidate = candidates / target.name
    if _plain_file(candidate) is not None:
        candidate.unlink()
    ipl3.prepare(rom, candidate)
    if _plain_file(candidate) is None:
        raise ValueError('IPL3 shape preparation wrote no candidate')
    data = candidate.read_bytes()
    candidate.unlink()
    _write_owned(target_directory, target.name, data)
    _write_owned(state, record.name, json.dumps(dict(key, output_sha256=hashlib.sha256(data).hexdigest()), indent=2) + '\n',
                 atomic=True)


def native_path(path, maps):
    # The explicit WSL -> native mapping with the longest prefix. An unmapped path refuses, so no /mnt/... spelling can
    # reach the native Windows Ninja depfile, configure dependencies or byproducts.
    text = str(path)
    matches = [(wsl, native) for wsl, native in maps if text == wsl or text.startswith(wsl.rstrip('/') + '/')]
    if not matches:
        raise ValueError(f'no explicit native mapping for {text}')
    wsl, native = max(matches, key=lambda pair: len(pair[0]))
    result = native.rstrip('/') + text[len(wsl.rstrip('/')):]
    if not re.match(r'[A-Za-z]:/', result) or any(ch in result for ch in (BACKSLASH, ';', chr(9), chr(10), chr(13))):
        raise ValueError(f'unsupported native path spelling: {result!r}')
    return result


def make_escape(path):
    # Make/Ninja depfile spelling of one native path.
    return path.replace('$', '$$').replace('#', BACKSLASH + '#').replace(' ', BACKSLASH + ' ')


def _loaded_modules():
    # Every loaded module with a source or extension file, by name: this interpreter's actual import resolution.
    loaded = {}
    for name, module in list(sys.modules.items()):
        origin = getattr(module, '__file__', None)
        if isinstance(origin, str) and Path(origin).is_file():
            loaded[name] = str(Path(origin).resolve())
    return dict(sorted(loaded.items()))


def _environment():
    # The executing interpreter and every module the completed ensure loaded, with their bytes. Nothing else records the
    # Python side of the run (interpreter, toml, pyelftools, stage-module resolution), so any change misses reuse.
    executable = str(Path(sys.executable).resolve())
    modules = _loaded_modules()
    return dict(version=sys.version, executable=executable, modules=modules,
                files={path: sha(path) for path in sorted({executable, *modules.values()})})


def _environment_holds(recorded, loaded):
    # The recorded environment is this interpreter; every module this process has loaded resolves to its recorded file;
    # every recorded file keeps its bytes; and no recorded top-level module now resolves elsewhere on sys.path (a new
    # module shadowing a lazily imported one).
    import importlib.machinery
    if not isinstance(recorded, dict) or set(recorded) != {'version', 'executable', 'modules', 'files'}:
        return False
    modules, files = recorded['modules'], recorded['files']
    if (recorded['version'] != sys.version or recorded['executable'] != str(Path(sys.executable).resolve())
            or not isinstance(modules, dict) or not isinstance(files, dict)
            or set(files) != {recorded['executable'], *modules.values()}
            or any(modules.get(name) != path for name, path in loaded.items())
            or any(not Path(path).is_file() or sha(path) != digest for path, digest in files.items())):
        return False
    for name, path in modules.items():
        if '.' not in name and name not in loaded:
            spec = importlib.machinery.PathFinder.find_spec(name, sys.path)
            origin = spec.origin if spec is not None else None
            if origin and Path(origin).is_file() and str(Path(origin).resolve()) != path:
                return False
    return True


def _header_roots(guest_build_inputs, root):
    # The header contract's shadow domain: every declared include root's header membership, which check_header_roots
    # and each compile's #include resolution read but no compile success record binds, after the full A7 view
    # verification every producer call makes. An added, removed or renamed header changes it.
    root = Path(root).resolve()
    catalogue = guest_build_inputs._include_root_catalogue(root, guest_build_inputs.patch_headers(root))
    listing = guest_build_inputs._header_paths
    return {str(directory): hashlib.sha256('\n'.join(sorted(listing(directory))).encode('utf-8')).hexdigest()
            for directory in sorted(catalogue, key=str)}


def _native_publications(dependencies, products, state, maps):
    # The three native files the configure reads, spelled through this invocation's explicit maps, in snapshot order.
    native_dependencies = [native_path(path, maps) for path in dependencies]
    native_products = [native_path(path, maps) for path in products]
    target = native_path(Path(state) / 'manifest.json', maps)
    depfile = make_escape(target) + ':' + ''.join(CONTINUATION + make_escape(path) for path in native_dependencies) + '\n'
    return {'native-dependencies.txt': ''.join(path + '\n' for path in native_dependencies),
            'native-products.txt': ''.join(path + '\n' for path in native_products),
            'selected-guest.d': depfile}


def _stages_hold(root, camera, raw_binding, camera_owner, codegen_fp):
    # The stage owners' own read-only guards on what a full run revisits beyond the manifest; each raises on, or this
    # returns False for, a stale, dirty, foreign or incomplete state: the pinned clean codegen checkout and its build
    # record, the corrected seven-file view and tool record, the baseline raw claim, membership and bytes (Raw15), the
    # camera raw claim, state custody, success receipt and exact product membership (the native raw GLOB reads it),
    # and the image success record (every link object, the linker and generator, the script and its bound products).
    codegen_fp.verify_generator(root)
    codegen_fp.verified_postimages(root / codegen_fp.SOURCE_VIEW)
    codegen_fp.validate_record(root, raw_binding.get('codegen_fp'))
    camera_owner._camera_base_raw(root)
    parent = json.loads((root / BASELINE / 'raw-receipt.json').read_text())
    camera_owner._camera_parent_outputs(root / BASELINE / 'raw', parent)
    camera_owner._refuse_dirty_camera_raw(camera)
    layout, _ = camera_owner._camera_raw_layout(root, camera, camera / 'raw', camera / 'raw.toml')
    camera_owner._camera_raw_custody(layout)
    success = camera_owner._camera_raw_read_json(layout['receipt'], 'camera raw success receipt')
    present = camera_owner._camera_raw_entries(camera / 'raw', 'camera raw')
    # The existing read-only image state custody guard, with the same fixed output/state/success/temporary paths the
    # image stage derives (prepare_image), before the success record is read.
    anchor = Path(camera)
    fresh = dict(output=anchor.resolve(),
                 state=camera_owner._camera_anchored(anchor, Path(camera_owner.IMAGE_FRESHNESS_DIR)),
                 success=camera_owner._camera_anchored(anchor, Path(camera_owner.IMAGE_FRESHNESS_DIR, camera_owner.IMAGE_SUCCESS)),
                 temporary=camera_owner._camera_anchored(anchor, Path(camera_owner.IMAGE_FRESHNESS_DIR, camera_owner.IMAGE_SUCCESS_TEMP)))
    camera_owner._image_state_custody(fresh)
    image = json.loads(fresh['success'].read_text())
    bound = [*image['objects'], *image['tools'], image['script'],
             *([str(camera / name), digest] for name, digest in image['products'].items())]
    return (isinstance(success, dict) and success.get('outputs') == raw_binding.get('outputs')
            and success.get('codegen_fp') == raw_binding.get('codegen_fp')
            and set(present) == set(raw_binding.get('outputs') or {}) and all(present.values())
            and image.get('schema') == camera_owner.IMAGE_SUCCESS_SCHEMA and image.get('root') == str(root)
            and all(Path(path).is_file() and sha(path) == digest for path, digest in bound))


def _retire_completion(state):
    # A miss retires the last completion before any producer write (every stage record's retire-first rule), so a
    # failed or interrupted full ensure leaves nothing a later configure could reuse; only its completion republishes.
    # state is the already validated owned ensure directory (_owned_directory), never a path through unchecked parents.
    manifest = Path(state) / 'manifest.json'
    if _plain_file(manifest) is not None:
        manifest.unlink()


def _reuse_or_retire(root, invocation, maps, snapshot, camera_owner, codegen_fp, guest_build_inputs):
    # The owned ensure directory is validated FIRST (a redirected or non-directory component refuses before anything is
    # read for reuse, retired or written, as the full path's directory check always did); then the current completion
    # is reused, or retired through that validated directory before the full path writes. Returns (state, current).
    state = _owned_directory(root, ENSURE)
    current = _reuse_current(root, invocation, maps, snapshot, camera_owner, codegen_fp, guest_build_inputs)
    if current is None:
        _retire_completion(state)
    return state, current


def _reuse_current(root, invocation, maps, snapshot, camera_owner, codegen_fp, guest_build_inputs):
    # Configure reuse of the last completed ensure through its own completion, admission and stage records (no new
    # cache). Returns (manifest, admitted record) only when that completion is this schema, selection, app root,
    # invocation and interpreter/module environment; the shared admission holds (every recorded prerequisite, product
    # and intermediate rehashed, admit_selected, PLAYER_GUEST and the fixture envelopes); this invocation's explicit
    # prerequisites, the image's semantic file set, its JSON records and every declared include root's header
    # membership are the recorded ones; products are plain files; the native lists are this mapping's spelling; and
    # the stage guards hold. Anything else (absent, old, foreign, malformed or retired record) is None. Reads only.
    loaded = _loaded_modules()
    try:
        manifest, record, _ = _admit_last(root)
        dependencies, products, intermediates = (manifest[name] for name in ('dependencies', 'products', 'intermediates'))
        state, camera = root / ENSURE, root / CAMERA
        raw_binding = json.loads((camera / 'RAW_BINDING.json').read_text())
        stale = [name for name, holds in (
            ('invocation', manifest.get('invocation') == invocation),
            ('environment', _environment_holds(manifest.get('environment'), loaded)),
            ('explicit prerequisites', all(dependencies.get(str(path)) == digest for path, digest in snapshot.items())),
            ('semantic file set', all(str(path) in dependencies or str(path) in intermediates
                                      for path in camera_owner._image_semantic_files(root))),
            ('image records', manifest.get('records') == {str(path): sha(path) for path in sorted(camera.glob('*.json'))}),
            ('include-root membership', manifest.get('header_roots') == _header_roots(guest_build_inputs, root)),
            # Single-link plain files: every product and every intermediate the ensure or its stages publish. The corrected
            # codegen executable is an intermediate the ensure never writes (another tree may hard-link it); it keeps exactly
            # the full path's owner guard (resolved inside its owned build directory, a file) plus its recorded digest.
            ('plain products', all(_plain_file(path) is not None for path in [*products, *intermediates]
                                   if path != str(root / codegen_fp.EXECUTABLE))
                               and codegen_fp.checked_executable(root) is not None),
            ('native publications', all(_plain_file(state / name) is not None
                                        and (state / name).read_bytes() == text.encode('utf-8')
                                        for name, text in _native_publications(dependencies, products, state, maps).items())),
            ('stage states', _stages_hold(root, camera, raw_binding, camera_owner, codegen_fp))) if not holds]
    except Exception as error:  # noqa: BLE001  any refusal is a miss; the full path raises it again if it persists
        print(f'selected ensure: full run (last completion not reusable: {type(error).__name__}: {error})', file=sys.stderr)
        return None
    if stale:
        print(f'selected ensure: full run (last completion differs in {stale})', file=sys.stderr)
        return None
    # Final currentness, as the full path's drift recheck before it publishes: every recorded dependency, product and
    # intermediate, and every declared include root's header membership, is checked again AFTER all the admission and
    # stage checks above; anything changed in that seam is a miss (never resealed, never reported as reused).
    try:
        late = [path for section in ('dependencies', 'products', 'intermediates')
                for path, digest in manifest[section].items() if not Path(path).is_file() or sha(path) != digest]
        if manifest.get('header_roots') != _header_roots(guest_build_inputs, root):
            late.append('include-root membership')
    except Exception as error:  # noqa: BLE001  any refusal is a miss
        print(f'selected ensure: full run (final currentness check failed: {type(error).__name__}: {error})', file=sys.stderr)
        return None
    if late:
        print(f'selected ensure: full run (changed during the reuse checks: {late})', file=sys.stderr)
        return None
    return manifest, record


def _record_dependencies(root, snapshot, maps, owned_files, paths, reported=None):
    # Adds one completed stage's returned dependencies, and the hashes that stage itself reports, to the ordered snapshot
    # right after it (explicit prerequisites before any write). Only real owned intermediates are excluded. A path enters
    # with its first digest and is never relearned. A missing path, a path without an explicit native mapping, or stage
    # evidence that conflicts with the snapshot refuses here, before later stages write.
    owned = [(root / name).resolve() for name in OWNED_DIRECTORIES]

    def admit(item):
        path = Path(item)
        path = (path if path.is_absolute() else root / path).resolve()
        if path in owned_files or any(path == directory or directory in path.parents for directory in owned):
            return None
        if path not in snapshot:
            if not path.is_file():
                raise ValueError(f'selected ensure dependency is missing: {path}')
            native_path(path, maps)
            snapshot[path] = sha(path)
        return path

    for item in paths:
        admit(item)
    for item, digest in (reported or {}).items():
        path = admit(item)
        if (path is not None and isinstance(digest, str) and re.fullmatch('[0-9a-f]{64}', digest)
                and snapshot[path] != digest):
            raise ValueError(f'stage-reported dependency evidence conflicts with the ensure snapshot: {path}')


def ensure(root, rom, codegen_cmake, path_maps):
    # Incremental selected preparation. Every stage keeps its own cache and validators; a hit skips only its tool
    # command. The ordered dependency snapshot is captured from the explicit prerequisites before any write and from
    # each completed stage's own returned dependencies and hashes right after it. The union is rechecked before the
    # completion, and the manifest records those snapshot digests and its app root.
    if sys.platform != 'linux':
        raise RuntimeError('Use the existing WSL codegen environment')
    root, rom = Path(root).resolve(), Path(rom).resolve()
    codegen_cmake = Path(codegen_cmake)
    if not codegen_cmake.is_absolute() or not codegen_cmake.is_file():
        raise ValueError(f'explicit corrected-codegen CMake is missing: {codegen_cmake}')
    maps = [(str(Path(wsl).resolve()), native) for wsl, native in path_maps]
    for directory in (root / 'tools', root / 'tools/baseline'):
        if str(directory) not in sys.path:
            sys.path.insert(0, str(directory))
    import guest_build_inputs
    import prepare_baseline_raw as base_raw
    import prepare_boot_heap as boot
    import prepare_camera_bridge as camera_owner
    import prepare_codegen_fp as codegen_fp
    import prepare_ipl3_shape as ipl3
    import render_wrapper_contract as contract
    import render_wrapper_validator as validator
    owned_files = {(root / name).resolve() for name in [
        *(base_raw.BASE / name for name in base_raw.FILES.values()), codegen_fp.EXECUTABLE]}
    snapshot = {}

    def capture(paths, reported=None):
        _record_dependencies(root, snapshot, maps, owned_files, paths, reported)

    # Explicit prerequisites are admitted, mapped and captured before any write. The heap role compile below produces
    # heap.o (source authority; never a prerequisite pin). The corrected-tool focused test is that build's own admitted input.
    pins = {**base_raw.PINS, **boot.PINS}
    for name, digest in pins.items():
        if not (root / name).is_file() or sha(root / name) != digest:
            raise ValueError(f'pinned selected prerequisite changed or missing: {name}')
    if not (root / codegen_fp.TEST).is_file() or sha(root / codegen_fp.TEST) != codegen_fp.TEST_SHA256:
        raise ValueError(f'corrected-codegen focused test changed or missing: {codegen_fp.TEST}')
    capture([Path(__file__), rom, root / DECOMPRESSED_ROM, root / CORE2_EXPECTED, Path(ipl3.__file__),
             codegen_cmake, root / codegen_fp.TEST,
             *(root / name for name in codegen_fp.dependencies())],
            {**{str(root / name): digest for name, digest in pins.items()},
             str(rom): ROM_SHA256, str(root / DECOMPRESSED_ROM): DECOMPRESSED_SHA256,
             str(root / codegen_fp.TEST): codegen_fp.TEST_SHA256})
    invocation = dict(rom=str(rom), codegen_cmake=str(codegen_cmake), path_maps=[list(pair) for pair in maps])
    # A test-only (or otherwise input-unchanged) configure reuses the last completed ensure; a miss retires it first.
    state, current = _reuse_or_retire(root, invocation, maps, snapshot, camera_owner, codegen_fp, guest_build_inputs)
    if current is not None:
        manifest, admitted = current
        _write_owned(state, 'last-run.json',
                     json.dumps(dict(schema=ENSURE_SCHEMA + '/last-run', reused=True), indent=2) + '\n', atomic=True)
        return dict(dependencies=len(manifest['dependencies']), products=len(manifest['products']),
                    image_sha256=admitted['image_sha256'], reused=True)
    heap_logs =_owned_directory(root, ENSURE + '/heap-evidence/logs')
    ensure_native_references(root, rom, state, ipl3)
    # The selected image links heap.o alone of the canonical image. Its one owned compile row runs through the shared
    # producer, whose success record beside heap.d skips only the compiler; the object contract is checked on every
    # run and the object is recorded as an ensure intermediate, never pinned. The canonical image, its link, codegen and generated sources stay with full generation
    # and --player-inputs.
    heap_row = guest_build_inputs.role_row(root, _owned_directory(root, 'generated/heap-patch-products'),
                                           guest_build_inputs.CANONICAL_HEAP_ROLE,
                                           guest_build_inputs.guest_compiler(root), boot.win)
    if heap_row.object.resolve() != (root / CANONICAL_HEAP_OBJECT).resolve():
        raise ValueError('canonical heap row does not write the shipped heap object')
    (heap_result,) = guest_build_inputs.produce_compiles(root, [heap_row], _stage_run(root, heap_logs))
    heap_contract = next(row for row in contract.OBJECT_CONTRACTS if row['stem'] == heap_row.unit.stem)
    heap_data, heap_functions, heap_calls, heap_storage, heap_native = contract.object_parameters(heap_contract)
    validator.validate_heap_object(heap_row.object, heap_data, heap_functions, heap_calls,
                                   storage=heap_storage, native=heap_native)
    # The consumed compile inputs (depfile prerequisites, declared inputs, compiler, owner provenance), the executing
    # contract, validator and path-form helper sources, and the typed-import ledger scripts that the camera and
    # overlay owners read at import.
    capture([*heap_result['dependencies'], Path(contract.__file__), Path(validator.__file__), Path(boot.__file__),
             *(root / name for name in guest_build_inputs.LEDGER_SCRIPTS)])
    raw_receipt = base_raw.prepare(root)
    capture(raw_receipt['dependencies'], raw_receipt.get('inputs'))
    boot_receipt = boot.prepare(root, root / boot.OUTPUT)
    capture(boot_receipt['dependencies'], boot_receipt.get('inputs'))
    # The independent fixed 621OFF carrier child, then the camera raw and image through their own guards.
    camera = _owned_directory(root, CAMERA)
    camera_run = _stage_run(root, camera)
    selection = _selection_kwargs()
    bk_pipeline = bool(selection['cpu625'] and selection['flap_flip_landing'])
    carrier = camera_owner.prepare_backpack621_carrier(
        root, camera, camera_run, actor_palette=selection['actor_palette'], pre_background=selection['pre_background'],
        cpu625=selection['cpu625'], npc665=selection['npc665'], ckpack_copy_storage=False, bk_pipeline=bk_pipeline)
    carrier_inputs = carrier.get('inputs')
    capture(carrier['dependencies'], carrier_inputs if isinstance(carrier_inputs, dict) else None)
    camera_owner.prepare(root, camera, camera_run, raw=True, image=True, codegen_cmake=str(codegen_cmake),
                         carrier=carrier, **selection)
    raw_binding = json.loads((camera / 'RAW_BINDING.json').read_text())
    image_receipt = json.loads((camera / 'receipt.json').read_text())
    for label, binding in (('camera raw', raw_binding), ('camera image', image_receipt)):
        if not isinstance(binding, dict) or not isinstance(binding.get('dependencies'), list) or not binding['dependencies']:
            raise ValueError(f'{label} exposes no ordered true dependencies')
    image_inputs = image_receipt.get('inputs')
    capture(raw_binding['dependencies'])
    capture(image_receipt['dependencies'], image_inputs if isinstance(image_inputs, dict) else None)
    admitted = admit_selected(root, camera)
    _write_owned(camera, 'PLAYER_GUEST.json', json.dumps(admitted, indent=2) + '\n')
    outputs = raw_binding.get('outputs')
    if not isinstance(outputs, dict) or not {'funcs.h', 'recomp_overlays.inl'} <= set(outputs):
        raise ValueError('camera RAW_BINDING exposes no raw product roster')
    # B19a's own finite image ownership plus the native metadata parsed beside it. Logs and temporaries stay
    # producer-owned evidence and are never native products.
    names = []
    for name in [*map(str, camera_owner.IMAGE_PRODUCTS), *CAMERA_METADATA]:
        if Path(name).is_absolute() or '..' in Path(name).parts:
            raise ValueError(f'camera image product is not a fixed relative name: {name}')
        if not name.endswith(('.log', '.tmp')) and name not in names:
            names.append(name)
    products = [root / name for name in (CORE1_OBSERVATION, CORE2_OBSERVATION, IPL3_SHAPE)]
    products += [camera / name for name in names]
    for name, digest in sorted(outputs.items()):
        path = camera / 'raw' / name
        if Path(name).name != name or not path.is_file() or (isinstance(digest, str) and sha(path) != digest):
            raise ValueError(f'camera raw product differs from its RAW_BINDING roster: {name}')
        products.append(path)
    missing = [str(path) for path in products if path.is_symlink() or not path.is_file()]
    if missing:
        raise ValueError(f'selected native products are missing: {missing}')
    intermediates = [root / codegen_fp.EXECUTABLE, camera / 'PLAYER_GUEST.json', root / CANONICAL_HEAP_OBJECT]
    # One union recheck before any completion write: the products derive from these captured bytes, never later ones.
    drift = [str(path) for path, digest in snapshot.items() if not path.is_file() or sha(path) != digest]
    if drift:
        raise ValueError(f'selected dependencies changed during the ensure: {drift}')
    for name, text in _native_publications(snapshot, products, state, maps).items():
        _write_owned(state, name, text, atomic=True)
    manifest = dict(schema=ENSURE_SCHEMA, root=str(root),
                    scope='selected windows-player/windows-dev guest; fixed build/windows-dev paths',
                    selection=SELECTION, player_boundary=PLAYER_BOUNDARY,
                    dependencies={str(path): digest for path, digest in snapshot.items()},
                    products={str(path): sha(path) for path in products},
                    intermediates={str(path): sha(path) for path in intermediates},
                    # Reuse evidence only: this invocation, the image directory's JSON records (fixture-read ones
                    # included), every declared include root's header membership and the Python environment.
                    invocation=invocation, records={str(path): sha(path) for path in sorted(camera.glob('*.json'))},
                    header_roots=_header_roots(guest_build_inputs, root), environment=_environment())
    # The completion last: only a fully admitted ensure publishes it, and only when its bytes change.
    _write_owned(state, 'manifest.json', json.dumps(manifest, indent=2) + '\n', atomic=True)
    # Truthful execution metadata only: never an output, dependency or configure input.
    telemetry = dict(schema=ENSURE_SCHEMA + '/last-run',
                     heap_compiled=heap_result['compiled'],
                     baseline_raw_generated=raw_receipt.get('generated'),
                     boot_commands=len(boot_receipt.get('commands', [])),
                     image_link_codegen_reused=image_receipt.get('link_codegen_reused'),
                     not_reported_by_producer=['carrier compile rows', 'camera raw generation',
                                               'canonical heap image (full generation only)'])
    _write_owned(state, 'last-run.json', json.dumps(telemetry, indent=2) + '\n', atomic=True)
    return dict(dependencies=len(snapshot), products=len(products), image_sha256=admitted['image_sha256'])


def ensure_main(argv):
    if not __debug__:  # also false when PYTHONOPTIMIZE is set
        raise SystemExit('prepare_player_guest.py ensure: required validation uses assert; '
                         'run without -O and with PYTHONOPTIMIZE unset')
    parser = argparse.ArgumentParser(prog='prepare_player_guest.py ensure',
                                     description='Incremental selected guest ensure through the existing stage owners')
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--rom', type=Path, required=True, help='User-supplied NTSC-U ROM; never copied')
    parser.add_argument('--codegen-cmake', type=Path, required=True, help='Explicit corrected-codegen host CMake')
    parser.add_argument('--path-map', nargs=2, action='append', required=True, metavar=('WSL', 'NATIVE'),
                        help='Explicit WSL prefix and its native spelling for depfile/configure/byproduct paths')
    args = parser.parse_args(argv)
    print(json.dumps(ensure(args.root, args.rom, args.codegen_cmake, args.path_map)))


def operation_receipt_identities(root, camera):
    # The two fixture-consumed composition envelopes (receipt.json and MODEL_UNQUALIFIED_LINK.json), authenticated here
    # where their recorded POSIX inputs are readable: every recorded input, output/generated digest, image/ELF identity
    # and the RAW_BINDING indirection must be current. Returns each kind's semantic identity and envelope digest for
    # Root's measurement; the root-bound identity pins are compared by the native fixtures and never learned here.
    import importlib.util
    path = Path(root) / 'tests/operation_receipt_identity.py'
    if _plain_file(path) is None:
        raise ValueError(f'the shared operation receipt identity owner is missing: {path}')
    spec = importlib.util.spec_from_file_location('selected_operation_receipt_identity', path)
    helper = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(helper)
    return {kind: helper.authenticate_current(kind, Path(camera) / name, Path(camera)) for kind, name in helper.ENVELOPES}


def _admit_last(root):
    # Read-only admission of the last ensure, shared by admit and the configure reuse: recorded prerequisites, products
    # and intermediates are rehashed, the shared final admission rerun and the fixture envelopes authenticated. No
    # producer, compiler or codegen runs. Returns the completion, the admitted record and the envelope identities.
    manifest_path = root / ENSURE / 'manifest.json'
    if _plain_file(manifest_path) is None:
        raise ValueError('selected ensure published no completion')
    manifest = json.loads(manifest_path.read_text())
    if (manifest.get('schema') != ENSURE_SCHEMA or manifest.get('selection') != SELECTION
            or manifest.get('player_boundary') != PLAYER_BOUNDARY):
        raise ValueError('selected ensure manifest names another selection')
    # The completion is bound to the app root it was produced for; a copied manifest never validates another root.
    owner = manifest.get('root')
    if owner != str(root):
        raise ValueError(f'selected ensure manifest belongs to another app root: {owner}')
    drift = [path for section in ('dependencies', 'products', 'intermediates')
             for path, digest in manifest[section].items() if not Path(path).is_file() or sha(path) != digest]
    if drift:
        raise ValueError(f'selected inputs or products differ from the last ensure: {drift}')
    camera = root / CAMERA
    record = admit_selected(root, camera)
    if json.loads((camera / 'PLAYER_GUEST.json').read_text()) != record:
        raise ValueError('selected player guest record differs from the current admission')
    identities = operation_receipt_identities(root, camera)
    return manifest, record, identities


def admit_main(argv):
    # Read-only per-build admission of the last ensure: recorded prerequisites, products and intermediates are rehashed,
    # and the shared final admission rerun. No producer, compiler or codegen runs.
    if not __debug__:  # also false when PYTHONOPTIMIZE is set
        raise SystemExit('prepare_player_guest.py admit: run without -O and with PYTHONOPTIMIZE unset')
    parser = argparse.ArgumentParser(prog='prepare_player_guest.py admit')
    parser.add_argument('--root', type=Path, required=True)
    root = parser.parse_args(argv).root.resolve()
    manifest, record, identities = _admit_last(root)
    print(json.dumps(dict(admitted=record['image_sha256'], dependencies=len(manifest['dependencies']),
                          products=len(manifest['products']), operation_receipts=identities)))


if __name__ == '__main__':
    if sys.argv[1:2] == ['ensure']:
        ensure_main(sys.argv[2:])
    elif sys.argv[1:2] == ['admit']:
        admit_main(sys.argv[2:])
    else:
        main()
