"""Maintained guest build inputs (B2 first cut).

This module owns three things:

1. The A7 maintained-guest header domain. patch_headers() returns the include, src and lib/ultralib/include
   roots of the one header view deps/banjo-tooie-patch-headers: public headers of the pinned Allomgie A7 commit
   and its ultralib gitlink, verified file by file against tools/baseline/guest_patch_headers.json, whose
   digest is bound here. The view is a content-verified copy, not a Git checkout. There is no fallback to the
   Wiseguy original-generation checkout and no per-unit revision choice. Each recipe keeps its own include
   profile and order; only the upstream roots come from here.
2. The source/compile-input rows of the maintained C units: camera_state, transition_patches,
   transition_state, and the five BK-only D menu units (menu_state, menu_patches, sprite_patches,
   ui_model_patches and text_patches) and the selected first-person aim unit modern_fps. A caller compiles each
   once from compile_row(), whose command also writes the object's dependency file (row.depfile), and keeps its
   own object, link and codegen validation.
3. The camera/Silo compile roles of CAMERA_ROLES: the ten camera-loop roles, the eight shared Silo/BK roles, the
   three minimum-host roles, graphics_rate, quiet_talon_trot, talon_trot_toggle, flap_flip_landing, the Honey copy
   profile and two companions (the Silo bridge-only comparison and backpack621, whose selected BK compile is an empty
   unlinked validation). Each row owns its source,
   object, log and declared inputs; camera_flags()/camera_image_flags(), silo_flags(), camera_row(), silo_row()
   and honey_row() build its exact ordered command, which also writes the object's dependency file (row.depfile).
   Its caller runs that command once and keeps its own object, link and codegen validation.

4. The header contract (HEADER CONTRACT, below): the declared include roots, the one shadowing rule, the named
   A7 supplement views and the reconciled A7 declaration obligations. produce_compiles() refuses a row that names
   an undeclared -I root or whose roots share a header path outside the declared shadows.

The canonical, boot and standalone compile roles of ROLES (below) each own a whole command and its dependency file.
The standalone stage is the patches/{bone_handler,draw_boundaries}.c role metadata, distinct from the Silo
candidate copies of CAMERA_ROLES. The one maintained bridge implementation is patches/silo/render_bridge.c.

Not owned here: original generation and its provenance (banjo_tooie_decomp, deps/banjo-tooie), and any compile this
module does not name.

Importing this module reads and writes nothing, and building a row writes nothing. produce_compiles() runs owned
compile commands when needed and reads their dependency files; its success records establish compile freshness,
not artifact acceptance. Each patch_headers() call re-reads the manifest and every header; a missing, extra or
modified input fails here and is never fetched, replaced or substituted.
"""
import hashlib
import json
import os
import re
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Optional

OWNER = 'tools/baseline/guest_build_inputs.py'
LOCK = 'dependencies.lock.json'
DEPS = 'deps'

# The A7 header dependency in dependencies.lock.json, which must carry these fields, the ultralib pin and
# header_view. kind/url/commit are future acquisition provenance; the local input is the header view.
PATCH_HEADERS_KEY = 'banjo_tooie_patch_headers'
PATCH_HEADERS = {
    'kind': 'git',
    'directory': 'banjo-tooie-patch-headers',
    'url': 'https://github.com/Allomgie/banjo-tooie.git',
    'commit': '7f7beddac98802b2a9002eeb2fdaf06b0f219890',
    'recursive_submodules': True,
}
# The ultralib gitlink whose include tree is one of the maintained-guest roots.
PATCH_HEADERS_ULTRALIB = ('lib/ultralib', '97c8b26282730fcec7109035e79e60a5158a8e2c')
# The header view, bound here and in the lock entry's header_view. The manifest digest fixes every file row.
HEADER_VIEW_MATERIALIZATION = 'content-verified-header-view'
HEADER_VIEW_MANIFEST = 'tools/baseline/guest_patch_headers.json'
HEADER_VIEW_MANIFEST_SHA256 = '40ff1c75bf854b3f61976acb547d5e0e78861c2b9d5125f86da7b8a39e164b9a'
HEADER_VIEW_FILE_COUNT = 441
HEADER_VIEW = {'materialization': HEADER_VIEW_MATERIALIZATION, 'manifest': HEADER_VIEW_MANIFEST,
               'sha256': HEADER_VIEW_MANIFEST_SHA256}
# Root name -> path under the one header view. A recipe selects names; it never selects another directory.
HEADER_ROOTS = (('include', 'include'), ('src', 'src'), ('ultralib_include', 'lib/ultralib/include'))
# Public runtime include roots, root-relative in this checkout (the n64modernruntime entry of dependencies.lock.json).
# A unit names a root here for its -I and declares each runtime header it includes in runtime_headers, so the
# header's actual bytes join its declared inputs. Never a build-folder copy and never an incidental include path.
RT64_ROOTS = (('rt64_include', 'deps/rt64/include'),)
RUNTIME_ROOTS = (('ultramodern_include', 'deps/N64ModernRuntime/ultramodern/include'),) + RT64_ROOTS
# The original-generation dependency. This module never reads it; it only refuses to alias its directory.
ORIGINAL_GENERATION_KEY = 'banjo_tooie_decomp'

# A7 declaration obligations, reconciled by the header contract (B2, P3b). Each was open in the first cut; none is
# open now, and tests/guest_header_contract_test.py checks the facts below against the sources.
# 1. DF944 signature: RESOLVED, a fact. include/core2/1EB5E70.h declares ImageStruct *func_800DF944(u32, f32 *, f32,
#    f32, f32 *, s32, ImageStruct *). patches/ui_model_patches.c includes that header and defines func_800DF944 with
#    exactly that prototype (a different one would not compile), and the transition unit includes it and does not
#    call DF944. No compatibility umbrella keeps the old signature.
# 2. include/core2/1E66990.h int returns: RESOLVED for every consumer. The header returns int (selected ultralib s32
#    is long, not an int typedef) from func_8008D0E0, func_8008D3B0, func_8008D790, func_8008DF18, func_8008DF8C,
#    func_8008E0E8 and func_8008E39C. Three units include it (talon_trot_toggle.c, flap_flip_landing.c and
#    first_person_patches.c). Only func_8008E39C is called, by talon_trot_toggle.c, which asserts sizeof(int) == 4
#    and has no local s32 redeclaration. The flip and first-person units call only the header's s32 returns. No
#    authored source names the other six, and the test refuses one that does, so a new caller must reconcile int
#    against s32 first.
# 3. The A4 gc/newoption.h gcnewoption_entrypoint_41 / _41 second argument (s32 instead of A7 u8): RETIRED. No authored
#    source names either function and no unit includes gc/newoption.h; menu_patches.c declares its gcnewoption
#    imports itself. There is no A4 header root, and none is planned.


class GuestInputError(RuntimeError):
    """A declared maintained-guest input is absent or differs from its declaration."""


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


# Typed-import ledger scripts. Each binds native import names to absolute 0x8F slots for its guest link; the
# camera script is the selected ledger and heap.ld shares names with it. Across both, a name has one slot and a slot
# has one name.
LEDGER_SCRIPTS = ('patches/camera/render_bridge.ld', 'patches/game/heap.ld')
_LEDGER_ASSIGNMENT = re.compile(
    r'^[ \t]*(?:PROVIDE\([ \t]*)?(\w+)[ \t]*=[ \t]*(0x8F[0-9A-Fa-f]{6})[ \t]*\)?[ \t]*;', re.M)


def ledger_slots(root, scripts=LEDGER_SCRIPTS):
    """{name: slot} of the first script, after checking every script against all the others.

    Refuses a name assigned twice in one script, a name bound to two slots, or a slot bound to two names, within or
    across the scripts. Reads only the named scripts."""
    slot_of_name, name_of_slot = {}, {}
    first = None
    for script in scripts:
        slots = {}
        for name, value in _LEDGER_ASSIGNMENT.findall((Path(root) / script).read_text(encoding='utf-8')):
            if name in slots:
                raise GuestInputError(f'{script}: ledger name {name} is assigned twice')
            slots[name] = int(value, 16)
        for name, slot in slots.items():
            known_slot = slot_of_name.setdefault(name, slot)
            if known_slot != slot:
                raise GuestInputError(
                    f'{script}: ledger name {name} is {slot:#x} here but {known_slot:#x} in another script')
            known_name = name_of_slot.setdefault(slot, name)
            if known_name != name:
                raise GuestInputError(f'{script}: ledger slot {slot:#x} names {name} here but {known_name} elsewhere')
        if first is None:
            first = slots
    return first


# The checkout holding this module. Preparation modules read every typed-import slot value from its ledger.
SOURCE_ROOT = Path(__file__).resolve().parents[2]


def source_ledger_slots():
    """ledger_slots of this checkout: the one source of each 0x8F slot value a preparation module checks.

    Reads the two ledger scripts when called; importing this module still reads nothing."""
    return ledger_slots(SOURCE_ROOT)


def _lock_entry(root):
    path = Path(root) / LOCK
    if not path.is_file():
        raise GuestInputError(f'dependency lock is missing: {path}')
    dependencies = json.loads(path.read_text(encoding='utf-8')).get('dependencies', {})
    entry = dependencies.get(PATCH_HEADERS_KEY)
    if not isinstance(entry, dict):
        raise GuestInputError(f'{path}: no {PATCH_HEADERS_KEY} dependency is declared')
    wrong = sorted(field for field, value in PATCH_HEADERS.items() if entry.get(field) != value)
    if wrong:
        raise GuestInputError(f'{path}: {PATCH_HEADERS_KEY} differs from the declared header input in {wrong}')
    gitlink, commit = PATCH_HEADERS_ULTRALIB
    if dict(entry.get('submodules', {})).get(gitlink) != commit:
        raise GuestInputError(f'{path}: {PATCH_HEADERS_KEY} does not pin {gitlink} at {commit}')
    if entry.get('header_view') != HEADER_VIEW:
        raise GuestInputError(f'{path}: {PATCH_HEADERS_KEY} header_view differs from {HEADER_VIEW}')
    original = dependencies.get(ORIGINAL_GENERATION_KEY)
    if isinstance(original, dict) and original.get('directory') == PATCH_HEADERS['directory']:
        raise GuestInputError(f'{path}: the patch header checkout must be separate from {ORIGINAL_GENERATION_KEY}')
    return entry


_VIEW_PREFIXES = tuple(relative + '/' for _, relative in HEADER_ROOTS)
_HEX = frozenset('0123456789abcdef')


def _manifest_files(root):
    """The bound manifest's file rows, after checking its digest, schema, materialization and pins."""
    path = Path(root) / HEADER_VIEW_MANIFEST
    if not path.is_file():
        raise GuestInputError(f'header view manifest is missing: {path}')
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != HEADER_VIEW_MANIFEST_SHA256:
        raise GuestInputError(f'{path}: SHA256 {digest} differs from the bound {HEADER_VIEW_MANIFEST_SHA256}')
    manifest = json.loads(data.decode('utf-8'))
    if not isinstance(manifest, dict):
        raise GuestInputError(f'{path}: not a manifest object')
    gitlink, ultralib = PATCH_HEADERS_ULTRALIB
    expected = {'schema': 1, 'materialization': HEADER_VIEW_MATERIALIZATION,
                'upstream': {'url': PATCH_HEADERS['url'], 'commit': PATCH_HEADERS['commit']},
                'submodules': {gitlink: ultralib}}
    wrong = sorted(field for field, value in expected.items() if manifest.get(field) != value)
    if wrong:
        raise GuestInputError(f'{path}: manifest differs from the declared header view in {wrong}')
    files = manifest.get('files')
    if not isinstance(files, list) or len(files) != HEADER_VIEW_FILE_COUNT:
        raise GuestInputError(f'{path}: manifest does not list {HEADER_VIEW_FILE_COUNT} files')
    if 'file_count' in manifest and manifest['file_count'] != len(files):
        raise GuestInputError(f'{path}: file_count differs from the listed files')
    return files


def _manifest_rows(files):
    """Relative path -> (bytes, sha256) of each listed header; every path stays under a declared header root."""
    rows, folded = {}, set()
    for row in files:
        if not isinstance(row, dict) or set(row) != {'path', 'bytes', 'sha256'}:
            raise GuestInputError(f'{HEADER_VIEW_MANIFEST}: malformed file row {row!r}')
        relative, size, digest = row['path'], row['bytes'], row['sha256']
        if (not isinstance(relative, str) or type(size) is not int or size < 0 or not isinstance(digest, str)
                or len(digest) != 64 or not set(digest) <= _HEX):
            raise GuestInputError(f'{HEADER_VIEW_MANIFEST}: malformed file row {row!r}')
        if ('\\' in relative or ':' in relative or not relative.startswith(_VIEW_PREFIXES)
                or any(part in ('', '.', '..') for part in relative.split('/'))):
            raise GuestInputError(f'{HEADER_VIEW_MANIFEST}: {relative!r} is not a file under {list(_VIEW_PREFIXES)}')
        if relative in rows or relative.casefold() in folded:
            raise GuestInputError(f'{HEADER_VIEW_MANIFEST}: {relative!r} is listed twice')
        rows[relative] = (size, digest)
        folded.add(relative.casefold())
    return rows


def _walk_error(error):
    raise GuestInputError(f'cannot list the header view: {error}')


def _view_files(view):
    """Relative paths of every file actually under the view's header roots. Links are not part of the view."""
    found = set()
    for _, relative in HEADER_ROOTS:
        top = view / relative
        if top.is_symlink() or not top.is_dir():
            raise GuestInputError(f'{view}: declared header root is absent: {top}')
        for directory, dirnames, filenames in os.walk(top, onerror=_walk_error):
            here = Path(directory)
            for name in dirnames:
                if (here / name).is_symlink():
                    raise GuestInputError(f'{here / name}: a link is not part of the header view')
            for name in filenames:
                entry = here / name
                if entry.is_symlink() or not entry.is_file():
                    raise GuestInputError(f'{entry}: not a regular header file')
                found.add(entry.relative_to(view).as_posix())
    return found


@dataclass(frozen=True)
class PatchHeaders:
    """The verified A7 header roots, all under the one header view (checkout is the view root)."""
    checkout: Path
    include: Path
    src: Path
    ultralib_include: Path

    def record(self):
        gitlink, commit = PATCH_HEADERS_ULTRALIB
        return dict(dependency=PATCH_HEADERS_KEY, directory=PATCH_HEADERS['directory'],
                    materialization=HEADER_VIEW_MATERIALIZATION,
                    manifest=dict(path=HEADER_VIEW_MANIFEST, sha256=HEADER_VIEW_MANIFEST_SHA256,
                                  files=HEADER_VIEW_FILE_COUNT),
                    url=PATCH_HEADERS['url'], commit=PATCH_HEADERS['commit'],
                    ultralib=dict(path=gitlink, commit=commit),
                    roots={name: str(getattr(self, name)) for name, _ in HEADER_ROOTS})


def patch_headers(root):
    """The A7 header roots, after verifying the whole header view against the bound manifest.

    Every call re-reads the manifest and every listed file; nothing is cached. Fails on a missing, extra or
    modified header; never fetches or creates the view."""
    root = Path(root)
    _lock_entry(root)
    rows = _manifest_rows(_manifest_files(root))
    view = root / DEPS / PATCH_HEADERS['directory']
    if not view.is_dir():
        raise GuestInputError(f'declared header view is absent: {view} (preparation never fetches or creates it)')
    actual = _view_files(view)
    missing, extra = sorted(set(rows) - actual), sorted(actual - set(rows))
    if missing or extra:
        raise GuestInputError(f'{view}: differs from {HEADER_VIEW_MANIFEST}: missing {missing}, extra {extra}')
    resolved = view.resolve()
    modified = []
    for relative, (size, digest) in sorted(rows.items()):
        path = view / relative
        if resolved not in path.resolve().parents:
            raise GuestInputError(f'{path}: resolves outside the header view {resolved}')
        data = path.read_bytes()
        if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
            modified.append(relative)
    if modified:
        raise GuestInputError(f'{view}: headers differ from {HEADER_VIEW_MANIFEST}: {modified}')
    return PatchHeaders(checkout=view, **{name: view / relative for name, relative in HEADER_ROOTS})


def provenance_paths(root):
    """This owner module, the dependency lock and the header view manifest, for preparation receipts."""
    root = Path(root)
    owner, lock, manifest = root / OWNER, root / LOCK, root / HEADER_VIEW_MANIFEST
    if Path(__file__).resolve() != owner.resolve():
        raise GuestInputError(f'{__file__} is not the owner module of the prepared root {root}')
    absent = [str(path) for path in (lock, manifest) if not path.is_file()]
    if absent:
        raise GuestInputError(f'declared provenance inputs are missing: {absent}')
    return owner, lock, manifest


def provenance(root):
    return {str(path): sha256(path) for path in provenance_paths(root)}


@dataclass(frozen=True)
class GuestUnit:
    """One maintained C translation unit: its whole source/compile-input definition."""
    id: str
    source: str                        # root-relative maintained source
    output: str                        # object file name in the caller's output directory
    log: str                           # compile log label
    selection_defines: tuple = ()      # -DNAME=0/1 from the caller's boolean selection, in this order
    fixed_flags: tuple = ()            # unit-specific additions after the caller's image flags
    includes: tuple = ()               # ordered ('authored', root-relative dir), ('patch_headers', root name) or ('runtime', RUNTIME_ROOTS name)
    local_headers: tuple = ()          # root-relative authored headers the source includes
    public_headers: tuple = ()         # declared A7 headers (view-relative); direct declarations, not a depfile
    public_definitions: tuple = ()     # STB_GLOBAL functions the object defines, in declared order
    force_definitions: tuple = ()      # subset of public_definitions placed in .recomp_force_patch
    local_definitions: Optional[frozenset] = None  # bounded source statics that may stay STB_LOCAL functions (None: no closed list is declared)
    definitions_selected_by: str = ''  # public_definitions exist only when this selection define is 1
    runtime_headers: tuple = ()        # root-relative public runtime headers the source includes (under RUNTIME_ROOTS)
    # Canonical/boot compile roles only (ROLES below); empty for the units in UNITS.
    stage: str = ''                    # STAGE_ROLES key of the role
    stem: str = ''                     # object stem, the key of the caller's object contract
    compiler_output: str = ''          # object the compile writes; differs from output only where the caller normalizes it
    depfile: str = ''                  # -MF dependency file name in the caller's output directory
    dep_target: str = ''               # -MT target: the bare stem
    # Camera/Silo compile roles only (CAMERA_ROLES below); empty for UNITS and ROLES.
    profile: str = ''                  # CAMERA_PROFILE, SILO_PROFILE or HONEY_PROFILE: the common flags it starts from
    staged_source: str = ''            # Honey only: the output-directory byte-identical copy of source that is compiled


@dataclass(frozen=True)
class CompileRow:
    """The one compile command of an owned unit on its selected route, with its declared inputs and the dependency
    file that command writes for object. inputs are declarations; produce_compiles() reads depfile for freshness."""
    unit: GuestUnit
    source: Path
    object: Path
    log: str
    argv: tuple
    inputs: tuple
    depfile: Optional[Path] = None      # the -MF dependency file argv writes for object (every built row)
    # ROLES only: object above is the compiler output; link_object is the object the caller links.
    link_object: Optional[Path] = None  # output; canonical model_nodes.o is normalized from model_nodes.raw.o
    include_roots: tuple = ()           # the ordered -I directories, the admitted header roots of the command
    template: Optional[Path] = None     # Honey only: the maintained source copied byte for byte into source

    def input_hashes(self):
        return {str(path): sha256(path) for path in self.inputs}


CAMERA_STATE_UNIT = 'camera_state'
TRANSITION_PATCHES_UNIT = 'transition_patches'
TRANSITION_STATE_UNIT = 'transition_state'
TRANSITION_UNITS = (TRANSITION_PATCHES_UNIT, TRANSITION_STATE_UNIT)
MENU_STATE_UNIT = 'menu_state'
MENU_PATCHES_UNIT = 'menu_patches'
SPRITE_PATCHES_UNIT = 'sprite_patches'
UI_MODEL_PATCHES_UNIT = 'ui_model_patches'
TEXT_PATCHES_UNIT = 'text_patches'
# D (BK only), in link order: render_bridge.ld places their force replacements after transition C's in this order.
MENU_UNITS = (MENU_STATE_UNIT, MENU_PATCHES_UNIT, SPRITE_PATCHES_UNIT, UI_MODEL_PATCHES_UNIT, TEXT_PATCHES_UNIT)
# First-person aim: compiled only when the image selects first_person_aim; its caller owns that selection.
MODERN_FPS_UNIT = 'modern_fps'
# E graphics frame operation (BK only): compiled only when the image selects the BK pipeline. Its caller owns that
# selection and supplies the explicit HOST and PLAYER_BOUNDARY booleans (prepare_bk_graphics.py).
GRAPHICS_PATCHES_UNIT = 'graphics_patches'
# G known overlay callers (BK only, automatic with the BK pipeline). The source has no conditional definitions; its
# compile/link owner (prepare_camera_bridge.py with prepare_overlay_callers.py) selects the unit only in BK.
OVERLAY_PATCHES_UNIT = 'overlay_patches'
# Model operation (BK only, automatic with the BK pipeline): the complete func_800DE498 owner. Its caller
# (prepare_bk_model.py) supplies the explicit numeric ACTOR_PALETTE and PRE_BACKGROUND selections.
MODEL_PATCHES_UNIT = 'model_patches'
# Model geometry (BK only, automatic with the BK pipeline): the five complete geometry-graph replacements nested under the
# model owner. Its caller (prepare_bk_model.py) compiles it once with the model's flags and explicit ACTOR_PALETTE and
# PRE_BACKGROUND selections, after the model object and before F's.
MODEL_GEOMETRY_UNIT = 'model_geometry'
# Model sort (BK only, automatic with the BK pipeline): the three complete sorted-branch handlers nested under the model
# owner after the geometry five. Its caller (prepare_bk_model.py) compiles it once with the model's flags and explicit
# ACTOR_PALETTE and PRE_BACKGROUND selections, after the geometry object and before F's.
MODEL_SORT_UNIT = 'model_sort'
# Model cull/LOD (BK only, automatic with the BK pipeline): the eight complete graph LOD and box/sphere cull handlers nested
# under the model owner after the sort three. Its caller (prepare_bk_model.py) compiles it once with the model's flags and
# explicit ACTOR_PALETTE and PRE_BACKGROUND selections, after the sort object and before F's.
MODEL_CULL_LOD_UNIT = 'model_cull_lod'
# Model player (BK only, automatic with the BK pipeline): the six complete player model draw and resource-tier replacements
# nested under the model owner after the cull/LOD eight. Its caller (prepare_bk_model.py) compiles it once with the model's
# flags and explicit ACTOR_PALETTE and PRE_BACKGROUND selections, after the cull/LOD object and before F's.
PLAYER_MODEL_PATCHES_UNIT = 'player_model_patches'
# Model shadow producer (BK only, automatic with the BK pipeline): the nine complete projected-shadow producer and light
# lifetime replacements nested under the model owner after the player six. Its caller (prepare_bk_model.py) compiles it
# once with the model's flags and explicit ACTOR_PALETTE and PRE_BACKGROUND selections, after the player object and before
# F's.
SHADOW_PRODUCER_UNIT = 'shadow_producer'
# F cutscene caller providers (BK only, automatic with HOST && BK): the three complete glcut command / intro-ticker caller
# replacements. Its caller (prepare_minimum_host.compile_cutscene through prepare_camera_bridge.py) selects the unit only on
# HOST && BK and supplies the explicit HOST, PLAYER_BOUNDARY and ACTOR_PALETTE booleans of the image.
CUTSCENE_PATCHES_UNIT = 'cutscene_patches'

_CAMERA = 'patches/camera'
_SILO = 'patches/silo'
# Transition C unit profile, unchanged: BK only, F3DEX_GBI_2, no jump tables, no FP contraction and no frameless
# or restore override. The authored patches and silo roots, then the declared A7 src root, in that order, after
# the image's own include profile.
_TRANSITION_FLAGS = ('-DTOOIE_BK_PIPELINE=1', '-DF3DEX_GBI_2', '-fno-jump-tables', '-ffp-contract=off')
_TRANSITION_INCLUDES = (('authored', 'patches'), ('authored', _SILO), ('patch_headers', 'src'))
# D menu C unit profile: exactly the transition C family (same selected image flags, BK define, GBI, no jump tables,
# no FP contraction, the same authored patches/silo and declared A7 src roots), one selected MIPS profile for both.
_MENU_FLAGS = _TRANSITION_FLAGS
_MENU_INCLUDES = _TRANSITION_INCLUDES
# Direct A7 declarations common to every D unit; a unit adds the core2 header it includes itself.
_MENU_PUBLIC = ('include/common.h', 'include/types.h', 'lib/ultralib/include/PR/ultratypes.h')
# E graphics C unit profile: the transition C / D family (BK define, GBI, no jump tables, no FP contraction, no
# frameless or restore override, the authored patches/silo and declared A7 src roots). It adds lowercase -Dmips for
# the guest declaration branch of the public ultramodern/extensions.h, plus that header's declared runtime root.
_GRAPHICS_FLAGS = _TRANSITION_FLAGS + ('-Dmips',)
_GRAPHICS_INCLUDES = _TRANSITION_INCLUDES + (('runtime', 'ultramodern_include'),)
# G overlay-caller C unit profile: exactly the transition C / D family (BK define, GBI, no jump tables, no FP
# contraction, no frameless or restore override, the authored patches/silo and declared A7 src roots). These follow
# the image's selected MIPS2 big-endian o32 flags and include profile.
_OVERLAY_FLAGS = _TRANSITION_FLAGS
_OVERLAY_INCLUDES = _TRANSITION_INCLUDES
# Model C unit profile: the transition C family (BK define, GBI, no jump tables, no FP contraction, no frameless or
# restore override, the authored patches/silo and declared A7 src roots), plus the authored guest root its
# camera/ and silo/ includes are relative to. No HOST/PLAYER define: not its policy.
_MODEL_FLAGS = _TRANSITION_FLAGS
# The maintained guest root is now patches/, already first in _TRANSITION_INCLUDES (one -I, same resolution).
_MODEL_INCLUDES = _TRANSITION_INCLUDES
# F cutscene caller-provider C unit profile: exactly the E graphics family (BK define, GBI, no jump tables, no FP
# contraction, -Dmips, the authored patches/silo, declared A7 src and runtime roots), after the explicit HOST,
# PLAYER_BOUNDARY and ACTOR_PALETTE booleans of the image (root's measured candidate command; the actor define is placed
# with the ordinary selection defines). The source includes only its four direct A7 headers and defines exactly the
# three force replacements: no static, state, literal or private helper section.
_CUTSCENE_SELECTION = ('TOOIE_BASELINE_HOST', 'TOOIE_PLAYER_BOUNDARY', 'TOOIE_ACTOR_PALETTE')
_CUTSCENE_FLAGS = _GRAPHICS_FLAGS
_CUTSCENE_INCLUDES = _GRAPHICS_INCLUDES
_CUTSCENE_PUBLIC = ('include/common.h', 'include/gl/cutDll.h', 'include/gc/sectionDll.h', 'include/core1/1E2D890.h')
_CUTSCENE_FORCE = ('func_80800018_glcutDll', 'func_808005AC_chintroticker', 'func_808003BC_chintroticker')
# Link-interposed originals: selected guest replacements whose original keeps its ordinary raw row and is reached by
# link resolution instead of raw omission plus a registry restoration row. CONVERGED_CATEGORIES names each restoration
# family whose every member is listed here; the registry header defines TOOIE_CONVERGED_<category> 1 for each. The
# families: BOOT_INITIALIZER, CORE1_INITIALIZER_HEAP, ROM_PIO_PROVIDER, CORE1_CAMERA_ALIASES, CORE2_CAMERA_ALIASES,
# OVERLAY_CAMERA_ALIASES, CORE2_BRIDGE, CORE2_SILO, CORE2_TROT and OVERLAY_RESTORED.
CONVERGED_ORIGINALS = frozenset({'anctrl_setSmoothTransition', 'bainput_update', 'boot_osInitialize', 'bs_setState',
                                 'func_800123BC',
                                 'func_800151BC', 'func_80015D14', 'func_8001608C', 'func_8001A324', 'func_8001A3A0',
                                 'func_80025ED0', 'func_8008B10C', 'func_80092898', 'func_800991B0', 'func_800BC690',
                                 'func_800BC8A0', 'func_800BC8F8', 'func_800BC948', 'func_800BFD6C', 'func_800BFF28',
                                 'func_800BFF4C', 'func_800CA314', 'func_800CA334', 'func_800CA364', 'func_800CA384',
                                 'func_800CA440', 'func_800DCF48', 'func_800DD024', 'func_800DD998', 'func_800DE448',
                                 'func_800E41CC', 'func_800E4208', 'func_800E42F0', 'func_800E44FC', 'func_800E4628',
                                 'func_800E4640', 'func_800E7EF4', 'func_800E9F20', 'func_800EBED4', 'func_800F3880',
                                 'func_800F86D8', 'func_80101808', 'func_8010F9C0', 'func_8010FB34', 'func_8010FBD4',
                                 'func_8010FD08', 'func_80110068', 'func_808000DC_bsbtrot', 'func_80800710_bsbtrot',
                                 'func_80804848_bsfirstp', 'func_80806928_bsfirstp', 'func_808069FC_bsfirstp',
                                 'func_80808E78_bsfirstp', 'func_808099B4_bsfirstp', 'bsbflip_update',
                                 'ncpod_entrypoint_12', 'ncpod_entrypoint_14',
                                 'heap_realloc', 'rom_read_word', 'tooie_core1_osInitialize'})
CONVERGED_CATEGORIES = ('CORE2_BRIDGE', 'CORE2_SILO', 'CORE2_TROT', 'CORE2_CAMERA_ALIASES', 'CORE1_CAMERA_ALIASES',
                        'OVERLAY_CAMERA_ALIASES', 'BOOT_INITIALIZER', 'CORE1_INITIALIZER_HEAP', 'OVERLAY_RESTORED',
                        'ROM_PIO_PROVIDER')

UNITS = {
    # Camera state and pools; under BK only, the camera-owned admission predicate in .tooie_camera_eligibility.
    # Its compile inherits the image include profile; its only unit addition is the BK selection define.
    CAMERA_STATE_UNIT: GuestUnit(
        id=CAMERA_STATE_UNIT,
        source=_CAMERA + '/camera_state.c',
        output='camera_state.o',
        log='camera_state-compile.log',
        selection_defines=('TOOIE_BK_PIPELINE',),
        local_headers=(_CAMERA + '/camera_identity.h',),
        public_headers=('include/common.h', 'include/types.h', 'lib/ultralib/include/PR/ultratypes.h'),
        public_definitions=('tooie_camera_main_admitted',),
        definitions_selected_by='TOOIE_BK_PIPELINE',
    ),
    # F cutscene caller providers (HOST && BK): three complete force replacements in .recomp_force_patch, each notifying
    # the existing minimum_cutscene.c policy. No source static, state or literal.
    CUTSCENE_PATCHES_UNIT: GuestUnit(
        id=CUTSCENE_PATCHES_UNIT,
        source='patches/cutscene_patches.c',
        output='cutscene_patches.o',
        log='cutscene_patches-compile.log',
        selection_defines=_CUTSCENE_SELECTION,
        fixed_flags=_CUTSCENE_FLAGS,
        includes=_CUTSCENE_INCLUDES,
        public_headers=_CUTSCENE_PUBLIC,
        public_definitions=_CUTSCENE_FORCE,
        force_definitions=_CUTSCENE_FORCE,
        local_definitions=frozenset(),
    ),
    # Four force replacements and the A78E8 submit entry; the source statics stay STB_LOCAL.
    TRANSITION_PATCHES_UNIT: GuestUnit(
        id=TRANSITION_PATCHES_UNIT,
        source='patches/transition_patches.c',
        output='transition_patches.o',
        log='transition_patches-compile.log',
        fixed_flags=_TRANSITION_FLAGS,
        includes=_TRANSITION_INCLUDES,
        local_headers=(_CAMERA + '/camera_identity.h', _SILO + '/bk_pipeline.h',
                       'patches/transition_state.h', 'patches/transition_layout.h'),
        public_headers=('include/common.h', 'include/types.h', 'include/memory.h', 'include/core2/anctrl.h',
                        'include/core2/1EAF950.h', 'include/core2/1EB5E70.h', 'src/overlays/ba/assets.h',
                        'lib/ultralib/include/PR/ultratypes.h'),
        public_definitions=('gctransitionDll_entrypoint_0', 'func_808000D8_gctransitionDll', 'func_800C9214',
                            'func_800C929C', 'tooie_transition_submit_current'),
        force_definitions=('gctransitionDll_entrypoint_0', 'func_808000D8_gctransitionDll', 'func_800C9214',
                           'func_800C929C'),
    ),
    # Twelve state exports over pure local state: the canonical 104-byte initializer in .tooie_transition_state.
    TRANSITION_STATE_UNIT: GuestUnit(
        id=TRANSITION_STATE_UNIT,
        source='patches/transition_state.c',
        output='transition_state.o',
        log='transition_state-compile.log',
        fixed_flags=_TRANSITION_FLAGS,
        includes=_TRANSITION_INCLUDES,
        local_headers=('patches/transition_state.h',),
        public_headers=('lib/ultralib/include/PR/ultratypes.h',),
        public_definitions=('tooie_transition_frame', 'tooie_transition_invalidate',
                            'tooie_transition_invalidate_all', 'tooie_transition_config', 'tooie_transition_free',
                            'tooie_transition_reset', 'tooie_transition_registered',
                            'tooie_transition_drawn_frame', 'tooie_transition_fresh', 'tooie_transition_draw',
                            'tooie_transition_emitted', 'tooie_transition_submitted'),
    ),
    # D menu continuity owner: eleven exports and their source statics (measured, not declared) in .tooie_menu_helpers; the explicitly
    # initialized 96-byte all-zero state in .tooie_menu_state.
    MENU_STATE_UNIT: GuestUnit(
        id=MENU_STATE_UNIT,
        source='patches/menu_state.c',
        output='menu_state.o',
        log='menu_state-compile.log',
        fixed_flags=_MENU_FLAGS,
        includes=_MENU_INCLUDES,
        local_headers=('patches/menu_state.h',),
        public_headers=_MENU_PUBLIC,
        public_definitions=('tooie_menu_frame', 'tooie_menu_initialize', 'tooie_menu_retire', 'tooie_menu_enter',
                            'tooie_menu_leave', 'tooie_menu_occurrence', 'tooie_menu_invalidate_active',
                            'tooie_menu_identity', 'tooie_menu_emitted', 'tooie_menu_submitted', 'tooie_menu_active'),
    ),
    # D option/zoombox/fxdialog callers: nine force replacements, three exports in .tooie_menu_helpers (DF944 gate,
    # sprite buffers and the A78E8 submission), the 16-byte lexical scope in .tooie_menu_scope.
    MENU_PATCHES_UNIT: GuestUnit(
        id=MENU_PATCHES_UNIT,
        source='patches/menu_patches.c',
        output='menu_patches.o',
        log='menu_patches-compile.log',
        fixed_flags=_MENU_FLAGS,
        includes=_MENU_INCLUDES,
        local_headers=(_CAMERA + '/camera_identity.h', _SILO + '/bk_pipeline.h', 'patches/menu_state.h',
                       'patches/menu_patches.h'),
        public_headers=_MENU_PUBLIC + ('include/core2/1EAF950.h',),
        public_definitions=('tooie_menu_model_gated', 'tooie_menu_sprite_buffers', 'tooie_menu_submit_current',
                            'gcnewoption_entrypoint_5', 'gcnewoption_entrypoint_7', 'gcnewoption_entrypoint_1',
                            'func_80800FE0_gczoombox', 'func_80801424_gczoombox', 'func_808014A8_gczoombox',
                            'gczoombox_entrypoint_2', 'fxdialog_entrypoint_3', 'fxdialog_entrypoint_4'),
        force_definitions=('gcnewoption_entrypoint_5', 'gcnewoption_entrypoint_7', 'gcnewoption_entrypoint_1',
                           'func_80800FE0_gczoombox', 'func_80801424_gczoombox', 'func_808014A8_gczoombox',
                           'gczoombox_entrypoint_2', 'fxdialog_entrypoint_3', 'fxdialog_entrypoint_4'),
    ),
    # D core sprite operations E2E48/E30E0: two force replacements; measured source statics; no state section.
    SPRITE_PATCHES_UNIT: GuestUnit(
        id=SPRITE_PATCHES_UNIT,
        source='patches/sprite_patches.c',
        output='sprite_patches.o',
        log='sprite_patches-compile.log',
        fixed_flags=_MENU_FLAGS,
        includes=_MENU_INCLUDES,
        local_headers=(_SILO + '/bk_pipeline.h', 'patches/menu_state.h', 'patches/menu_patches.h'),
        public_headers=_MENU_PUBLIC + ('include/core2/1EAF950.h',),
        public_definitions=('func_800E2E48', 'func_800E30E0'),
        force_definitions=('func_800E2E48', 'func_800E30E0'),
    ),
    # D core UI model DF944: one force replacement; its source statics (measured, not declared) stay STB_LOCAL; the
    # 360-byte all-zero history in .tooie_ui_state.
    UI_MODEL_PATCHES_UNIT: GuestUnit(
        id=UI_MODEL_PATCHES_UNIT,
        source='patches/ui_model_patches.c',
        output='ui_model_patches.o',
        log='ui_model_patches-compile.log',
        fixed_flags=_MENU_FLAGS,
        includes=_MENU_INCLUDES,
        local_headers=(_CAMERA + '/camera_identity.h', _SILO + '/bk_pipeline.h', 'patches/menu_patches.h'),
        public_headers=_MENU_PUBLIC + ('include/core2/1EB5E70.h',),
        public_definitions=('func_800DF944',),
        force_definitions=('func_800DF944',),
    ),
    # D core print-buffer text: four force replacements calling the bk.o text owner (bk_text.inc) directly; this unit's
    # source statics are measured, not declared.
    TEXT_PATCHES_UNIT: GuestUnit(
        id=TEXT_PATCHES_UNIT,
        source='patches/text_patches.c',
        output='text_patches.o',
        log='text_patches-compile.log',
        fixed_flags=_MENU_FLAGS,
        includes=_MENU_INCLUDES,
        local_headers=('patches/text_patches.h',),
        public_headers=_MENU_PUBLIC,
        public_definitions=('func_800B5E04', 'func_800B62CC', 'func_800B7448', 'func_800B798C'),
        force_definitions=('func_800B5E04', 'func_800B62CC', 'func_800B7448', 'func_800B798C'),
    ),
    # First-person aim: five original-firstp reconstructions and the whole core2 player update func_800991B0 in
    # .recomp_patch, the capture provider in .tooie_modern_fps_helpers and the 28-byte scope in
    # the shared .data output (A6-L1). The player update adds the seven direct A7 headers that declare its callees
    # (statetimer, roll, anim, cough, 1E66990, 1EAD6C0 and 1EB3750). Profile unchanged: the image
    # flags, no jump tables, the declared A7 src root, then the authored source directory (patches, which also
    # holds the checked types/ view) and the shared native/guest ABI root include.
    MODERN_FPS_UNIT: GuestUnit(
        id=MODERN_FPS_UNIT,
        source='patches/first_person_patches.c',
        output='modern_fps.o',
        log='modern-fps-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=(('patch_headers', 'src'), ('authored', 'patches'), ('authored', 'include')),
        local_headers=('include/first_person_aim_abi.h', 'patches/types/first_person_state.h'),
        public_headers=('include/common.h', 'include/maps.h', 'src/overlays/ba/stick.h', 'src/overlays/ba/key.h',
                        'src/overlays/bs/state.h', 'src/overlays/ba/statetimer.h', 'src/overlays/ba/roll.h',
                        'src/overlays/ba/anim.h', 'src/overlays/ba/cough.h', 'include/core2/1E66990.h',
                        'include/core2/1EAD6C0.h', 'include/core2/1EB3750.h', 'lib/ultralib/include/ultra64.h'),
        public_definitions=('func_80804848_bsfirstp', 'func_80808E78_bsfirstp', 'func_808099B4_bsfirstp',
                            'func_808069FC_bsfirstp', 'func_80806928_bsfirstp', 'func_800991B0',
                            'tooie_modern_fps_capture'),
    ),
    # E graphics frame operation (BK only). Defines the two complete replacements func_800A73F4/func_800A7840 in
    # .recomp_force_patch, its noinline source statics (measured from the object, never declared) in ordinary .text
    # and the one four-byte bridge-check word in .tooie_graphics_state. HOST and PLAYER_BOUNDARY are explicit numeric selections; the BK
    # define is fixed because the source refuses any other composition.
    GRAPHICS_PATCHES_UNIT: GuestUnit(
        id=GRAPHICS_PATCHES_UNIT,
        source='patches/graphics_patches.c',
        output='graphics_patches.o',
        log='graphics_patches-compile.log',
        selection_defines=('TOOIE_BASELINE_HOST', 'TOOIE_PLAYER_BOUNDARY'),
        fixed_flags=_GRAPHICS_FLAGS,
        includes=_GRAPHICS_INCLUDES + (('runtime', 'rt64_include'),),
        local_headers=('patches/graphics_services.h', 'patches/transition_state.h', 'patches/menu_patches.h',
                       _CAMERA + '/camera_identity.h', _SILO + '/render_bridge.h', _SILO + '/bk_pipeline.h'),
        public_headers=_MENU_PUBLIC + ('lib/ultralib/include/ultra64.h',),
        runtime_headers=('deps/N64ModernRuntime/ultramodern/include/ultramodern/extensions.h',
                         'deps/rt64/include/rt64_extended_gbi.h'),
        public_definitions=('func_800A73F4', 'func_800A7840'),
        force_definitions=('func_800A73F4', 'func_800A7840'),
    ),
    # G known overlay callers (BK only). Defines the two complete replacements defragment_overlays and the ovl_unload
    # o32 entry veneer (file-scope assembly) in .recomp_force_patch. Ordinary .text holds the source-local used/noinline
    # policy tooie_overlay_unload_policy (measured from the object, not declared), which only the veneer calls, and the
    # exported noinline O11 ready policy tooie_overlay_fresh_normal_ready, which only native code calls.
    # It defines no data. B9: it defines no ovl_load; the original runs. G5+CTX: the three restored caller originals
    # (prepare_overlay_callers.RESTORED_ORIGINALS) are not defined; their original bodies run again.
    OVERLAY_PATCHES_UNIT: GuestUnit(
        id=OVERLAY_PATCHES_UNIT,
        source='patches/overlay_patches.c',
        output='overlay_patches.o',
        log='overlay_patches-compile.log',
        fixed_flags=_OVERLAY_FLAGS,
        includes=_OVERLAY_INCLUDES,
        local_headers=('patches/overlay_patches.h',),
        public_headers=('include/types.h', 'include/overlays.h', 'include/memory.h', 'lib/ultralib/include/ultra64.h'),
        public_definitions=('defragment_overlays', 'ovl_unload', 'tooie_overlay_fresh_normal_ready'),
        force_definitions=('defragment_overlays', 'ovl_unload'),
    ),
    # Model operation (BK only). Defines the complete replacement func_800DE498 in .recomp_force_patch and its
    # noinline source statics, measured from the object, in .text; no state. ACTOR_PALETTE and PRE_BACKGROUND are explicit
    # numeric selections; the BK define is fixed because the source compiles nothing else.
    MODEL_PATCHES_UNIT: GuestUnit(
        id=MODEL_PATCHES_UNIT,
        source='patches/model_patches.c',
        output='model_patches.o',
        log='model_patches-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS,
        includes=_MODEL_INCLUDES,
        local_headers=('patches/model_layout.h', _CAMERA + '/camera_projection_internal_04.h',
                       _CAMERA + '/camera_actor_admission.h', _SILO + '/silo_bridge.h', _SILO + '/bk_pipeline.h'),
        public_headers=(),
        public_definitions=('func_800DE498',),
        force_definitions=('func_800DE498',),
    ),
    # Model geometry (BK only, nested in the model owner). Defines the five complete graph replacements (the sibling-list
    # dispatcher func_800DE2A4, three billboards and the type-12 selector) in .recomp_force_patch; no helper, literal or
    # state. Same fixed flags, includes and explicit ACTOR_PALETTE/PRE_BACKGROUND selection plumbing as the model unit.
    # Its five local headers are exactly the compiler's measured authored dependencies.
    MODEL_GEOMETRY_UNIT: GuestUnit(
        id=MODEL_GEOMETRY_UNIT,
        source='patches/model_geometry.c',
        output='model_geometry.o',
        log='model_geometry-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS,
        includes=_MODEL_INCLUDES,
        local_headers=('patches/model_geometry.h', 'patches/model_layout.h', _SILO + '/silo_bridge.h',
                       _SILO + '/render_bridge.h', _SILO + '/npc665_owner.h'),
        public_headers=(),
        public_definitions=('func_800DE2A4', 'func_800DC634', 'func_800DC740', 'func_800DC84C', 'func_800DD56C'),
        force_definitions=('func_800DE2A4', 'func_800DC634', 'func_800DC740', 'func_800DC84C', 'func_800DD56C'),
        local_definitions=frozenset(),
    ),
    # Model sort (BK only, nested in the model owner after the geometry). Defines the three complete sorted-branch
    # handlers func_800DC958, func_800DCB58 and func_800DCD10 in .recomp_force_patch; no helper, literal or state. It uses
    # the same fixed flags, includes and explicit ACTOR_PALETTE/PRE_BACKGROUND selection plumbing as the geometry unit.
    # Its local headers are model_sort.h and its model_geometry/model_layout/Silo include ancestry.
    MODEL_SORT_UNIT: GuestUnit(
        id=MODEL_SORT_UNIT,
        source='patches/model_sort.c',
        output='model_sort.o',
        log='model_sort-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS,
        includes=_MODEL_INCLUDES,
        local_headers=('patches/model_sort.h', 'patches/model_geometry.h', 'patches/model_layout.h', _SILO + '/silo_bridge.h',
                       _SILO + '/render_bridge.h', _SILO + '/npc665_owner.h'),
        public_headers=(),
        public_definitions=('func_800DC958', 'func_800DCB58', 'func_800DCD10'),
        force_definitions=('func_800DC958', 'func_800DCB58', 'func_800DCD10'),
        local_definitions=frozenset(),
    ),
    # Model cull/LOD (BK only, nested in the model owner after the sort). Defines the eight complete graph LOD and
    # box/sphere cull handlers in .recomp_force_patch, in this exact object order; no helper (its bit-carrier utility is
    # inline and outlines nothing), literal or state. It uses the same fixed flags, includes and explicit
    # ACTOR_PALETTE/PRE_BACKGROUND selection plumbing as the sort unit. Its local headers are model_cull_lod.h and its
    # model_geometry/model_layout/Silo include ancestry. model_cull_lod.h includes the two direct A7 headers that
    # declare its math callees (header contract B2).
    MODEL_CULL_LOD_UNIT: GuestUnit(
        id=MODEL_CULL_LOD_UNIT,
        source='patches/model_cull_lod.c',
        output='model_cull_lod.o',
        log='model_cull_lod-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS,
        includes=_MODEL_INCLUDES,
        local_headers=('patches/model_cull_lod.h', 'patches/model_geometry.h', 'patches/model_layout.h',
                       _SILO + '/silo_bridge.h', _SILO + '/render_bridge.h', _SILO + '/npc665_owner.h'),
        public_headers=('include/core2/1EC8070.h', 'include/core1/mlmtx.h'),
        public_definitions=('func_800DD214', 'func_800DD2E8', 'func_800DD37C', 'func_800DDC28', 'func_800DDD14',
                            'func_800DDDC4', 'func_800DDF14', 'func_800DDFA0'),
        force_definitions=('func_800DD214', 'func_800DD2E8', 'func_800DD37C', 'func_800DDC28', 'func_800DDD14',
                           'func_800DDDC4', 'func_800DDF14', 'func_800DDFA0'),
        local_definitions=frozenset(),
    ),
    # Model player (BK only, nested in the model owner after the cull/LOD). Defines the six complete player model draw and
    # resource-tier owners in .recomp_force_patch, in this exact object order; no private helper, literal or state. It uses
    # the same fixed flags, includes and explicit ACTOR_PALETTE/PRE_BACKGROUND selection plumbing as the cull/LOD unit; the
    # source has no conditional on either define, so they select no player behavior. The source includes only its private
    # layout, which includes only the public A7 PR/ultratypes.h.
    PLAYER_MODEL_PATCHES_UNIT: GuestUnit(
        id=PLAYER_MODEL_PATCHES_UNIT,
        source='patches/player_model_patches.c',
        output='player_model_patches.o',
        log='player_model_patches-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS,
        includes=_MODEL_INCLUDES,
        local_headers=('patches/player_model_layout.h',),
        public_headers=('lib/ultralib/include/PR/ultratypes.h',),
        public_definitions=('func_80093F30', 'func_800941C8', 'func_80093FD4', 'func_800942D0', 'func_80094070',
                            'func_80092444'),
        force_definitions=('func_80093F30', 'func_800941C8', 'func_80093FD4', 'func_800942D0', 'func_80094070',
                           'func_80092444'),
        local_definitions=frozenset(),
    ),
    # Model shadow producer (BK only, nested in the model owner after the player). Defines the nine complete projected-shadow
    # producer and light lifetime owners in .recomp_force_patch, in this exact object order; no private helper or state. Its
    # one .rodata.cst4 pool joins the existing model literal section. It uses the same includes and explicit
    # ACTOR_PALETTE/PRE_BACKGROUND selection plumbing as the player unit, and the model fixed flags plus a unit-local
    # -mllvm -mno-check-zero-division: its only variable integer divide (A5EC4 4096 / rounded width) follows an explicit
    # width == 0 __builtin_trap, so this drops only the redundant implicit TEQ the selected recompiler cannot translate.
    # Not a blanket trap omission: any new unguarded variable integer divide in this unit needs review. The source
    # includes only its private header, which includes the direct A7 declarations below (view-relative): ultra64.h and
    # vector.h, and the headers that declare its A7-prototyped callees (header contract B2).
    SHADOW_PRODUCER_UNIT: GuestUnit(
        id=SHADOW_PRODUCER_UNIT,
        source='patches/shadow_producer.c',
        output='shadow_producer.o',
        log='shadow_producer-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND'),
        fixed_flags=_MODEL_FLAGS + ('-mllvm', '-mno-check-zero-division'),
        includes=_MODEL_INCLUDES,
        local_headers=('patches/shadow_producer.h',),
        public_headers=('lib/ultralib/include/ultra64.h', 'include/vector.h', 'include/core2/1EA1DA0.h',
                        'include/core2/1EC8070.h', 'include/core2/1ECA640.h', 'include/core2/1ECB9F0.h'),
        public_definitions=('func_800A5DB0', 'func_800A5EC4', 'func_800A6250', 'func_800A69F0', 'func_800A6B24',
                            'func_800C8A98', 'func_800C90AC', 'func_800C90D0', 'func_800C90F4'),
        force_definitions=('func_800A5DB0', 'func_800A5EC4', 'func_800A6250', 'func_800A69F0', 'func_800A6B24',
                           'func_800C8A98', 'func_800C90AC', 'func_800C90D0', 'func_800C90F4'),
        local_definitions=frozenset(),
    ),
}

# Catalogue units whose compile, object contract and link destination belong to a named owner module (special sections,
# nested order or explicit selection): prepare_camera_bridge compiles CAMERA_STATE_UNIT in its camera loop and each other
# through its owner module. Every other UNITS row is a generic owner that prepare_camera_bridge.compile_generic_units
# compiles, checks, links, attributes and registers from the row alone, including its declared existing-original force
# replacements (the shared .recomp_force_patch output takes every selected input's contribution in link order).
OWNER_MODULE_UNITS = frozenset({CAMERA_STATE_UNIT, *TRANSITION_UNITS, *MENU_UNITS, MODERN_FPS_UNIT, GRAPHICS_PATCHES_UNIT,
                                OVERLAY_PATCHES_UNIT, MODEL_PATCHES_UNIT, MODEL_GEOMETRY_UNIT, MODEL_SORT_UNIT,
                                MODEL_CULL_LOD_UNIT, PLAYER_MODEL_PATCHES_UNIT, SHADOW_PRODUCER_UNIT,
                                CUTSCENE_PATCHES_UNIT})
# The supported generic-owner compile profiles: the existing BK unit families' fixed flags and include roots (transition
# C / D / G / model; E / F add -Dmips and the runtime root). Another profile or a declared static roster needs an owner
# module.
GENERIC_PROFILES = ((_TRANSITION_FLAGS, _TRANSITION_INCLUDES), (_GRAPHICS_FLAGS, _GRAPHICS_INCLUDES))
GENERIC_UNITS = tuple(unit_id for unit_id in UNITS if unit_id not in OWNER_MODULE_UNITS)
# The selection defines whose boolean the raw stage holds (prepare_camera_bridge.prepare_raw records each in RAW_BINDING)
# and the image re-checks: minimum_host, actor_palette, pre_background and the BK route. A generic force owner may be
# selected (definitions_selected_by) only by one of these, because its original's raw row is decided before the image
# exists. TOOIE_PLAYER_BOUNDARY and TOOIE_SHADOW_COEFFICIENTS enter only the image, so a force owner selected by either
# stays unsupported (stated limit); F's three HOST transports keep their raw retirement in host_hooks.
RAW_SELECTIONS = ('TOOIE_BASELINE_HOST', 'TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND', 'TOOIE_BK_PIPELINE')


def declared_inputs(root, unit_id, headers=None):
    """The unit's declared source, authored headers and A7 public headers; every one must exist."""
    root = Path(root)
    unit = UNITS[unit_id]
    headers = headers if headers is not None else patch_headers(root)
    paths = ([root / unit.source] + [root / path for path in unit.local_headers]
             + [headers.checkout / path for path in unit.public_headers]
             + [root / path for path in unit.runtime_headers])
    missing = [str(path) for path in paths if not path.is_file()]
    if missing:
        raise GuestInputError(f'{unit_id}: declared inputs are absent: {missing}')
    return tuple(paths)


def _dependency_output(output, unit, win):
    """The -MMD/-MT/-MF options of a UNITS or CAMERA_ROLES command and the dependency file they name.

    The file is the object's name with .d in the caller's output directory, beside row.object; its target is the
    bare object stem, the canonical/boot convention. Nothing is created here."""
    stem = Path(unit.output).stem
    depfile = output / (stem + '.d')
    return depfile, ['-MMD', '-MT', stem, '-MF', win(depfile)]


def compile_row(root, output, unit_id, flags, win, selection=None):
    """The one compile command and declared input set of an owned unit.

    flags are the caller's selected image flags (compiler first, with that image's own include profile); the
    unit's additions follow them unchanged, then its dependency-output options, -c source and -o object. win maps
    a path to the compiler's path form. selection supplies a boolean for each of the unit's selection defines and
    nothing else."""
    root, output = Path(root), Path(output)
    unit = UNITS[unit_id]
    headers = patch_headers(root)
    selection = dict(selection or {})
    if set(selection) != set(unit.selection_defines):
        raise GuestInputError(f'{unit_id}: selection {sorted(selection)} differs from {list(unit.selection_defines)}')
    argv = list(flags)
    for name in unit.selection_defines:
        if type(selection[name]) is not bool:
            raise GuestInputError(f'{unit_id}: selection {name} must be a boolean')
        argv.append('-D%s=%d' % (name, int(selection[name])))
    argv += list(unit.fixed_flags)
    for kind, name in unit.includes:
        if kind == 'authored':
            argv.append('-I' + win(root / name))
        elif kind == 'patch_headers':
            argv.append('-I' + win(getattr(headers, name)))
        elif kind == 'runtime':
            argv.append('-I' + win(root / dict(RUNTIME_ROOTS)[name]))
        else:
            raise GuestInputError(f'{unit_id}: unknown include kind {kind}')
    source, target = root / unit.source, output / unit.output
    depfile, dependency = _dependency_output(output, unit, win)
    argv += dependency + ['-c', win(source), '-o', win(target)]
    return CompileRow(unit=unit, source=source, object=target, log=unit.log, argv=tuple(argv),
                      inputs=declared_inputs(root, unit_id, headers), depfile=depfile)


def object_path(output, unit_id):
    """The owned unit's object in the caller's output directory (link input custody)."""
    return Path(output) / UNITS[unit_id].output


def definitions(unit_id, selection=None):
    """The unit's public definitions under the caller's selection."""
    unit = UNITS[unit_id]
    if unit.definitions_selected_by:
        value = dict(selection or {}).get(unit.definitions_selected_by)
        if type(value) is not bool:
            raise GuestInputError(f'{unit_id}: selection {unit.definitions_selected_by} must be a boolean')
        if not value:
            return ()
    return unit.public_definitions


def _check_tables():
    """Pure consistency of the finite tables above; reads no file."""
    roots = {name for name, _ in HEADER_ROOTS}
    outputs = [unit.output for unit in UNITS.values()]
    if not OWNER_MODULE_UNITS <= set(UNITS) or len(set(outputs)) != len(outputs):
        raise RuntimeError('guest_build_inputs: owned unit table is inconsistent')
    for unit_id, unit in UNITS.items():
        if unit.id != unit_id or not set(unit.force_definitions) <= set(unit.public_definitions):
            raise RuntimeError(f'guest_build_inputs: unit {unit_id} definitions are inconsistent')
        if len(set(unit.public_definitions)) != len(unit.public_definitions):
            raise RuntimeError(f'guest_build_inputs: unit {unit_id} repeats a definition')
        if unit.definitions_selected_by and unit.definitions_selected_by not in unit.selection_defines:
            raise RuntimeError(f'guest_build_inputs: unit {unit_id} definition selection is undeclared')
        runtime_roots = dict(RUNTIME_ROOTS)
        for kind, name in unit.includes:
            if (kind not in ('authored', 'patch_headers', 'runtime') or (kind == 'patch_headers' and name not in roots)
                    or (kind == 'runtime' and name not in runtime_roots)):
                raise RuntimeError(f'guest_build_inputs: unit {unit_id} include {kind}:{name} is undeclared')
        included = tuple(runtime_roots[name] + '/' for kind, name in unit.includes if kind == 'runtime')
        if any(not path.startswith(included) for path in unit.runtime_headers):
            raise RuntimeError(f'guest_build_inputs: unit {unit_id} runtime header outside its declared runtime roots')
    for unit_id in GENERIC_UNITS:
        unit = UNITS[unit_id]
        # A generic force owner is selected with the BK image or by one raw-side selection (RAW_SELECTIONS).
        if (unit.local_definitions is not None or not unit.public_definitions
                or (unit.force_definitions and unit.definitions_selected_by
                    and unit.definitions_selected_by not in RAW_SELECTIONS)
                or (unit.fixed_flags, unit.includes) not in GENERIC_PROFILES):
            raise RuntimeError(f'guest_build_inputs: generic unit {unit_id} is outside the supported ordinary owner profile')


_check_tables()


# Camera/Silo compile roles (B2 second source cut).
#
# Each CAMERA_ROLES row owns one camera-image, Silo or Honey compile: its source, object, log and declared inputs.
# The profile helpers below build its exact ordered argv: the profile's common flags, the role's own additions, the
# dependency-output options (-MMD -MT stem -MF stem.d, named after the object in the caller's output directory and
# exposed as row.depfile), then -c source -o object. The caller still selects which roles a composition
# compiles and keeps its own ELF/import/section/state/frame, link and codegen validation, including the expected
# definitions (only the Silo-off bridge and Honey bridge rows declare public_definitions, both derived from
# BRIDGE_ORIGINALS). A source path is not a profile: host native_aspect_projection is not
# canonical_native_aspect_projection, bridge is not camera_honey_bridge, and a Silo role compiles under whichever
# selection its composition supplies (shared camera, standalone, lifecycle-only or bridge-only).
#
# Profiles; each role has exactly one:
# camera: the image flags from camera_image_flags() or the same-selection 621OFF carrier's camera_flags(). The
#   caller passes those owned flags to camera_row(), as it passes them to compile_row() for the UNITS above.
# silo: prepare_silo_bridge.compile_objects's common flags from silo_flags(), passed to silo_row().
# honey: honey_row(), the one camera containment command, over a byte-identical copy of the Silo bridge template.
#
# Declared inputs are the maintained source (Honey: its template) and the authored headers and .inc fragments it
# directly includes. A7 public headers enter through the profile's verified view roots.
# These are declarations, not dependency evidence.
#
# Evidence (normalized generation04 facts): 25 of the 26 primary roles have logged commands. Honey's argv is
# recipe-captured from its function, with its source-copy and object identity bound separately. The companion
# bridge is source-preserved and unmeasured in that BK generation; backpack621 ran only as its selected empty,
# unlinked validation, and its nonempty BK-off profile is unmeasured. P4b retired the BK-off secondary, CPU625, NPC665
# and ckcopy companions, which no BK compile reaches.
CAMERA_PROFILE = 'camera'
SILO_PROFILE = 'silo'
HONEY_PROFILE = 'honey'
CAMERA_PROFILES = (CAMERA_PROFILE, SILO_PROFILE, HONEY_PROFILE)
# The selected MIPS compiler of these commands. Their MIPS flags are ROLE_MIPS_FLAGS, declared with the canonical
# roles below and read only when a command is built.
GUEST_COMPILER = 'deps/LLVM-19.1.3-Windows-X64/bin/clang.exe'
_GUEST = 'patches'
_MINIMUM_HOST = _GUEST + '/minimum-host'
_CPU625 = _GUEST + '/cpu625'
_BACKPACK621 = _GUEST + '/backpack621'
# The RT64 public include root of these profiles: the same root that RT64_ROOTS names for the canonical roles below.
_RT64_INCLUDE = 'deps/rt64/include'
# Authored headers with established root-relative paths, declared by each role that includes one directly.
_CAMERA_IDENTITY = _CAMERA + '/camera_identity.h'
_CAMERA_PROJECTION = _CAMERA + '/camera_projection_internal_04.h'
_CAMERA_ADMISSION = _CAMERA + '/camera_actor_admission.h'
_DEMO_TIMING_HEADER = 'patches/demo_timing.h'
_SHADOW_STATE = _CAMERA + '/shadow_state.h'
_SILO_BRIDGE = _SILO + '/silo_bridge.h'
_RENDER_BRIDGE = _SILO + '/render_bridge.h'
_BK_PIPELINE = _SILO + '/bk_pipeline.h'
_NPC665_HEADER = _SILO + '/npc665_owner.h'
_BACKPACK621_HEADER = _BACKPACK621 + '/backpack621_owner.h'
_CPU625_LAYOUT = _CPU625 + '/cpu625_layout.h'
_CKPACK_ROWS = _CPU625 + '/ckpack_rows.h'
_WIDESCREEN_ABI = 'patches/game/widescreen_settings_abi.h'
_CAMERA_INTERNAL = _CAMERA + '/camera_internal_02.h'
_CAMERA_REQUEST = _CAMERA + '/camera_request_internal.h'
_CAMERA_FLOAT = _CAMERA + '/camera_float.h'
_CAMERA_PRE_BACKGROUND = _CAMERA + '/camera_pre_background.h'
_ACTOR_PALETTE_HEADER = _SILO + '/actor_palette.h'
_PLAYER_SECONDARY_HEADER = _SILO + '/player_secondary.h'
# The authored .inc fragments bk_pipeline.c includes directly; they are compile inputs like its headers.
_BK_FRAGMENTS = tuple(_SILO + '/' + name for name in ('bk_float.inc', 'bk_cut.inc', 'bk_select.inc', 'bk_graph.inc',
                                                       'bk_sort.inc', 'bk_attach.inc', 'bk_shadow_attach.inc',
                                                       'bk_text.inc', 'bk_draw_owner.inc'))

# Camera loop (prepare_camera_bridge.prepare_image), in its compile order; camera_state is a UNITS unit.
CAMERA_LIFECYCLE_ROLE = 'camera_lifecycle'
CAMERA_NCPOD_ROLE = 'camera_ncpod'
CAMERA_POOLS_ROLE = 'camera_pools'
CAMERA_EMITTERS_ROLE = 'camera_emitters'
CAMERA_REPLAY_ROLE = 'camera_replay'
CAMERA_HOOK_LEAVES_ROLE = 'camera_hook_leaves'
DEMO_TIMING_ROLE = 'demo_timing'
SHADOW_PROJECTION_ROLE = 'shadow_projection'
CAMERA_PRE_BACKGROUND_STATE_ROLE = 'camera_pre_background_state'
CAMERA_PRE_BACKGROUND_SLOTS_ROLE = 'camera_pre_background_slots'
CAMERA_LOOP_ROLES = (CAMERA_LIFECYCLE_ROLE, CAMERA_NCPOD_ROLE, CAMERA_POOLS_ROLE, CAMERA_EMITTERS_ROLE,
                     CAMERA_REPLAY_ROLE, CAMERA_HOOK_LEAVES_ROLE, DEMO_TIMING_ROLE, SHADOW_PROJECTION_ROLE,
                     CAMERA_PRE_BACKGROUND_STATE_ROLE, CAMERA_PRE_BACKGROUND_SLOTS_ROLE)
# The bridge's two original replacement identities, in their established order (EBED4, then the Honey carrier).
# One declaration: the Silo-off bridge role defines both; the shipped Honey-on role defines only the first.
BRIDGE_ORIGINALS = ('func_800EBED4', 'func_80800380_chhoneycarrier')
# Silo/BK (prepare_silo_bridge.compile_objects), in its compile order. Each id is also that recipe's receipt key.
SILO_BRIDGE_ROLE = 'bridge'
SILO_BONE_ROLE = 'bone'
SILO_PAIR_ROLE = 'pair'
SILO_NODES_ROLE = 'silo'
SILO_PLAYER_ROLE = 'player'
SILO_ACTOR_ROLE = 'actor'
SILO_LEAF_ROLE = 'leaf'
SILO_LIFECYCLE_ROLE = 'lifecycle'
SILO_BK_ROLE = 'bk'
SILO_ROLES = (SILO_BRIDGE_ROLE, SILO_BONE_ROLE, SILO_PAIR_ROLE, SILO_NODES_ROLE, SILO_PLAYER_ROLE, SILO_ACTOR_ROLE,
              SILO_LEAF_ROLE, SILO_LIFECYCLE_ROLE, SILO_BK_ROLE)
# Minimum host (prepare_minimum_host.compile_objects), in its compile order.
MUSIC_GAIN_ROLE = 'music_gain'
MINIMUM_CUTSCENE_ROLE = 'minimum_cutscene'
HOST_NATIVE_ASPECT_PROJECTION_ROLE = 'native_aspect_projection'
MINIMUM_HOST_ROLES = (MUSIC_GAIN_ROLE, MINIMUM_CUTSCENE_ROLE, HOST_NATIVE_ASPECT_PROJECTION_ROLE)
# Gameplay leaves and owners, each compiled by its own prepare_*.compile_owner after the camera flags.
GRAPHICS_RATE_ROLE = 'graphics_rate'
QUIET_TALON_TROT_ROLE = 'quiet_talon_trot'
TALON_TROT_TOGGLE_ROLE = 'talon_trot_toggle'
FLAP_FLIP_LANDING_ROLE = 'flap_flip_landing'
BACKPACK621_ROLE = 'backpack621'
# Honey containment (prepare_camera_bridge.prepare_honey_containment).
CAMERA_HONEY_BRIDGE_ROLE = 'camera_honey_bridge'
# The 26 primary role definitions and the 2 companions that close the touched compile paths.
CAMERA_PRIMARY_ROLES = (CAMERA_LOOP_ROLES
                        + (SILO_PLAYER_ROLE, SILO_ACTOR_ROLE, SILO_BONE_ROLE, SILO_PAIR_ROLE, SILO_NODES_ROLE,
                           SILO_LEAF_ROLE, SILO_LIFECYCLE_ROLE, SILO_BK_ROLE)
                        + MINIMUM_HOST_ROLES
                        + (GRAPHICS_RATE_ROLE, QUIET_TALON_TROT_ROLE, TALON_TROT_TOGGLE_ROLE, FLAP_FLIP_LANDING_ROLE,
                           CAMERA_HONEY_BRIDGE_ROLE))
CAMERA_COMPANION_ROLES = (SILO_BRIDGE_ROLE, BACKPACK621_ROLE)

CAMERA_ROLES = {
    # Camera loop: the image flags, then each role's additions.
    CAMERA_LIFECYCLE_ROLE: GuestUnit(
        id=CAMERA_LIFECYCLE_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_lifecycle.c',
        output='camera_lifecycle.o',
        log='camera_lifecycle-compile.log',
        local_headers=(_CAMERA_INTERNAL,),
    ),
    CAMERA_NCPOD_ROLE: GuestUnit(
        id=CAMERA_NCPOD_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_ncpod.c',
        output='camera_ncpod.o',
        log='camera_ncpod-compile.log',
        local_headers=(_CAMERA_REQUEST,),
    ),
    CAMERA_POOLS_ROLE: GuestUnit(
        id=CAMERA_POOLS_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_pools.c',
        output='camera_pools.o',
        log='camera_pools-compile.log',
        local_headers=(_CAMERA_INTERNAL,),
    ),
    # The explicit HOST selection, then the authored patches/game root of widescreen_settings_abi.h.
    CAMERA_EMITTERS_ROLE: GuestUnit(
        id=CAMERA_EMITTERS_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_emitters.c',
        output='camera_emitters.o',
        log='camera_emitters-compile.log',
        selection_defines=('TOOIE_BASELINE_HOST',),
        includes=(('authored', 'patches/game'),),
        local_headers=(_CAMERA_PROJECTION, _WIDESCREEN_ABI, _CAMERA_INTERNAL, _CAMERA_FLOAT),
    ),
    CAMERA_REPLAY_ROLE: GuestUnit(
        id=CAMERA_REPLAY_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_replay.c',
        output='camera_replay.o',
        log='camera_replay-compile.log',
        local_headers=(_CAMERA_PROJECTION,),
    ),
    CAMERA_HOOK_LEAVES_ROLE: GuestUnit(
        id=CAMERA_HOOK_LEAVES_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_hook_leaves.c',
        output='camera_hook_leaves.o',
        log='camera_hook_leaves-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND', 'TOOIE_BK_PIPELINE'),
        local_headers=(_CAMERA_PROJECTION, _RENDER_BRIDGE, _CAMERA_ADMISSION),
    ),
    # Selected with demo timing.
    DEMO_TIMING_ROLE: GuestUnit(
        id=DEMO_TIMING_ROLE, profile=CAMERA_PROFILE,
        source='patches/demo_timing.c',
        output='demo_timing.o',
        log='demo_timing-compile.log',
        local_headers=(_DEMO_TIMING_HEADER,),
    ),
    # Selected with the shadow fix. Its PRE selection define repeats the image's PRE define, as recorded.
    SHADOW_PROJECTION_ROLE: GuestUnit(
        id=SHADOW_PROJECTION_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/shadow_projection.c',
        output='shadow_projection.o',
        log='shadow_projection-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PRE_BACKGROUND', 'TOOIE_SHADOW_COEFFICIENTS', 'TOOIE_CKCOPY',
                           'TOOIE_BK_PIPELINE'),
        local_headers=(_CAMERA_PROJECTION, _SILO_BRIDGE, _CAMERA_ADMISSION, _BK_PIPELINE, _SHADOW_STATE,
                       _CPU625_LAYOUT, _CKPACK_ROWS),
    ),
    # Selected with PRE.
    CAMERA_PRE_BACKGROUND_STATE_ROLE: GuestUnit(
        id=CAMERA_PRE_BACKGROUND_STATE_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_pre_background_state.c',
        output='camera_pre_background_state.o',
        log='camera_pre_background_state-compile.log',
        local_headers=(_CAMERA_PROJECTION, _CAMERA_PRE_BACKGROUND),
    ),
    CAMERA_PRE_BACKGROUND_SLOTS_ROLE: GuestUnit(
        id=CAMERA_PRE_BACKGROUND_SLOTS_ROLE, profile=CAMERA_PROFILE,
        source=_CAMERA + '/camera_pre_background_slots.c',
        output='camera_pre_background_slots.o',
        log='camera_pre_background_slots-compile.log',
        local_headers=(_CAMERA_PROJECTION, _CAMERA_PRE_BACKGROUND),
    ),
    # Silo/BK: the Silo flags, then each role's additions. The actor, player and bk row chains must stay
    # instructions: -fno-jump-tables also stops LLVM's switch-to-lookup-table, so none emits the .rodata the
    # recipe's section check forbids.
    # The standalone Silo image's bridge object, also camera Honey's bridge-only comparison object.
    SILO_BRIDGE_ROLE: GuestUnit(
        id=SILO_BRIDGE_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/render_bridge.c',
        output='bridge.o',
        log='bridge-compile.log',
        local_headers=(_RENDER_BRIDGE,),
        public_definitions=BRIDGE_ORIGINALS,
    ),
    SILO_BONE_ROLE: GuestUnit(
        id=SILO_BONE_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/bone_handler.c',
        output='bone.o',
        log='bone-compile.log',
        local_headers=(_SILO_BRIDGE, _BACKPACK621_HEADER, _BK_PIPELINE),
    ),
    SILO_PAIR_ROLE: GuestUnit(
        id=SILO_PAIR_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/draw_boundaries.c',
        output='pair.o',
        log='pair-compile.log',
        selection_defines=('TOOIE_ACTOR_PALETTE', 'TOOIE_PLAYER_SECONDARY'),
        local_headers=(_SILO_BRIDGE, _BK_PIPELINE, _ACTOR_PALETTE_HEADER),
    ),
    SILO_NODES_ROLE: GuestUnit(
        id=SILO_NODES_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/silo_nodes.c',
        output='silo.o',
        log='silo-compile.log',
        local_headers=(_SILO_BRIDGE,),
    ),
    SILO_PLAYER_ROLE: GuestUnit(
        id=SILO_PLAYER_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/player_boundary.c',
        output='player.o',
        log='player-compile.log',
        fixed_flags=('-fno-jump-tables',),
        local_headers=(_SILO_BRIDGE, _CAMERA_IDENTITY, _PLAYER_SECONDARY_HEADER),
    ),
    # Required stop and actor palette, no jump tables, then -DTOOIE_HAND862=1 only in the Hand862 composition.
    SILO_ACTOR_ROLE: GuestUnit(
        id=SILO_ACTOR_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/actor_palette.c',
        output='actor.o',
        log='actor-compile.log',
        selection_defines=('TOOIE_BRIDGE_REQUIRED_STOP', 'TOOIE_ACTOR_PALETTE'),
        fixed_flags=('-fno-jump-tables',),
        local_headers=(_SILO_BRIDGE, _BK_PIPELINE, _ACTOR_PALETTE_HEADER, _CAMERA_IDENTITY),
    ),
    SILO_LEAF_ROLE: GuestUnit(
        id=SILO_LEAF_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/leaf_handler.c',
        output='leaf.o',
        log='leaf-compile.log',
        local_headers=(_NPC665_HEADER, _BACKPACK621_HEADER),
    ),
    SILO_LIFECYCLE_ROLE: GuestUnit(
        id=SILO_LIFECYCLE_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/player_lifecycle.c',
        output='lifecycle.o',
        log='lifecycle-compile.log',
        local_headers=(_SILO_BRIDGE, _BACKPACK621_HEADER, _CPU625_LAYOUT),
    ),
    SILO_BK_ROLE: GuestUnit(
        id=SILO_BK_ROLE, profile=SILO_PROFILE,
        source=_SILO + '/bk_pipeline.c',
        output='bk.o',
        log='bk-compile.log',
        fixed_flags=('-fno-jump-tables',),
        local_headers=(_SILO_BRIDGE, _BK_PIPELINE) + _BK_FRAGMENTS,
    ),
    # Minimum host: the fixed HOST define, the role's authored root, then -fno-jump-tables. This
    # native_aspect_projection is the minimum-host profile, never canonical_native_aspect_projection.
    MUSIC_GAIN_ROLE: GuestUnit(
        id=MUSIC_GAIN_ROLE, profile=CAMERA_PROFILE,
        source='patches/music_gain.c',
        output='music_gain.o',
        log='music_gain-compile.log',
        includes=(('authored', _MINIMUM_HOST),),
        local_headers=(_MINIMUM_HOST + '/minimum_host_imports.h',),
    ),
    MINIMUM_CUTSCENE_ROLE: GuestUnit(
        id=MINIMUM_CUTSCENE_ROLE, profile=CAMERA_PROFILE,
        source='patches/minimum_cutscene.c',
        output='minimum_cutscene.o',
        log='minimum_cutscene-compile.log',
        includes=(('authored', _MINIMUM_HOST), ('authored', 'include')),
        local_headers=('include/minimum_presentation_abi.h',),
    ),
    HOST_NATIVE_ASPECT_PROJECTION_ROLE: GuestUnit(
        id=HOST_NATIVE_ASPECT_PROJECTION_ROLE, profile=CAMERA_PROFILE,
        source='patches/game/native_aspect_projection.c',
        output='native_aspect_projection.o',
        log='native_aspect_projection-compile.log',
        includes=(('authored', 'patches/game'),),
        local_headers=(_WIDESCREEN_ABI,),
    ),
    # Source range 1..60 dominates DIVU; suppress only this object's unsupported TEQ guard.
    GRAPHICS_RATE_ROLE: GuestUnit(
        id=GRAPHICS_RATE_ROLE, profile=CAMERA_PROFILE,
        source='patches/graphics_rate.c',
        output='graphics_rate.o',
        log='graphics-rate-compile.log',
        fixed_flags=('-mno-check-zero-division',),
        local_headers=(_DEMO_TIMING_HEADER,),
    ),
    QUIET_TALON_TROT_ROLE: GuestUnit(
        id=QUIET_TALON_TROT_ROLE, profile=CAMERA_PROFILE,
        source='patches/quiet_talon_trot.c',
        output='quiet_talon_trot.o',
        log='quiet_talon_trot-compile.log',
    ),
    # The declared A7 src root.
    TALON_TROT_TOGGLE_ROLE: GuestUnit(
        id=TALON_TROT_TOGGLE_ROLE, profile=CAMERA_PROFILE,
        source='patches/talon_trot_toggle.c',
        output='talon_trot_toggle.o',
        log='talon_trot_toggle-compile.log',
        includes=(('patch_headers', 'src'),),
    ),
    FLAP_FLIP_LANDING_ROLE: GuestUnit(
        id=FLAP_FLIP_LANDING_ROLE, profile=CAMERA_PROFILE,
        source='patches/flap_flip_landing.c',
        output='flap_flip_landing.o',
        log='flap-flip-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=(('patch_headers', 'src'),),
    ),
    # Its selected BK compile is an empty, unlinked validation; only the BK-off image links its nonempty object.
    BACKPACK621_ROLE: GuestUnit(
        id=BACKPACK621_ROLE, profile=CAMERA_PROFILE,
        source=_BACKPACK621 + '/backpack621_owner.c',
        output='backpack621.o',
        log='backpack621-compile.log',
        selection_defines=('TOOIE_BK_PIPELINE',),
        local_headers=(_SILO_BRIDGE, _CAMERA_PROJECTION, _BACKPACK621_HEADER, _CPU625_LAYOUT),
    ),
    # Honey containment: the recipe copies the maintained Silo bridge template byte for byte to staged_source and
    # compiles that copy with camera containment on. The copy is never an independently maintained source.
    CAMERA_HONEY_BRIDGE_ROLE: GuestUnit(
        id=CAMERA_HONEY_BRIDGE_ROLE, profile=HONEY_PROFILE,
        source=_SILO + '/render_bridge.c',
        staged_source='camera_honey_bridge.c',
        output='camera_honey_bridge.o',
        log='camera-honey-compile.log',
        local_headers=(_RENDER_BRIDGE, _CAMERA_IDENTITY),
        public_definitions=BRIDGE_ORIGINALS[:1],
    ),
}


def _boolean(owner, name, value):
    """A boolean selection value; nothing else selects a profile branch."""
    if type(value) is not bool:
        raise GuestInputError(f'{owner}: selection {name} must be a boolean')
    return value


def _define(owner, name, value):
    """The -DNAME=0/1 flag of one boolean selection."""
    return '-D%s=%d' % (name, int(_boolean(owner, name, value)))


def _selected(role_id, selection, name):
    """A selection value the role declares; an absent one fails and never defaults."""
    if name not in selection:
        raise GuestInputError(f'{role_id}: selection {name} is not supplied')
    return selection[name]


def _profile_headers(root, headers, owner):
    """The caller's just-verified PatchHeaders, or a fresh verification of the one header view."""
    headers = headers if headers is not None else patch_headers(root)
    if not isinstance(headers, PatchHeaders):
        raise GuestInputError(f'{owner}: header roots must come from patch_headers()')
    return headers


def guest_compiler(root):
    """The selected MIPS compiler of the camera, Silo and Honey commands."""
    return Path(root) / GUEST_COMPILER


def camera_role(role_id):
    """The declared camera/Silo compile role; any other name fails."""
    unit = CAMERA_ROLES.get(role_id) if isinstance(role_id, str) else None
    if unit is None:
        raise GuestInputError(f'{role_id!r}: not a declared camera/Silo compile role')
    return unit


def _profile_role(role_id, profile):
    unit = camera_role(role_id)
    if unit.profile != profile:
        raise GuestInputError(f'{role_id}: a {unit.profile} role, not a {profile} role')
    return unit


def camera_role_inputs(root, role_id):
    """The role's declared maintained source (Honey: its template) and authored headers; every one must exist."""
    root = Path(root)
    unit = camera_role(role_id)
    paths = [root / unit.source] + [root / path for path in unit.local_headers]
    missing = [str(path) for path in paths if not path.is_file()]
    if missing:
        raise GuestInputError(f'{role_id}: declared inputs are absent: {missing}')
    return tuple(paths)


def camera_object_path(output, role_id):
    """The role's object in the caller's output directory (link and comparison custody)."""
    return Path(output) / camera_role(role_id).output


def linked_object_path(output, name):
    """The object of an owned UNITS unit or camera/Silo role; any other name fails rather than guessing a path."""
    if name in UNITS:
        return object_path(output, name)
    return camera_object_path(output, name)


def camera_flags(root, win, pre_background, cpu625, npc665, backpack621, talon_trot_toggle, headers=None):
    """The camera profile's common flags, compiler first: the 621OFF carrier's flags and the image's prefix.

    In order: the MIPS flags, the PRE define (present only when PRE is selected), the camera, guest, A7 include,
    ultralib and RT64 roots, then the CPU625, NPC665, 621 and Trot defines."""
    root = Path(root)
    headers = _profile_headers(root, headers, CAMERA_PROFILE)
    flags = [guest_compiler(root), *ROLE_MIPS_FLAGS]
    if _boolean(CAMERA_PROFILE, 'TOOIE_PRE_BACKGROUND', pre_background):
        flags.append('-DTOOIE_PRE_BACKGROUND=1')
    for directory in (root / _CAMERA, root / _GUEST, headers.include, headers.ultralib_include, root / _RT64_INCLUDE):
        flags.append('-I' + win(directory))
    flags.append(_define(CAMERA_PROFILE, 'TOOIE_CPU625', cpu625))
    flags.append(_define(CAMERA_PROFILE, 'TOOIE_NPC665', npc665))
    flags.append(_define(CAMERA_PROFILE, 'TOOIE_BACKPACK621', backpack621))
    flags.append(_define(CAMERA_PROFILE, 'TOOIE_TROT_TOGGLE', talon_trot_toggle))
    return flags


def camera_image_flags(root, win, pre_background, cpu625, npc665, backpack621, talon_trot_toggle, required_stop,
                       headers=None):
    """The camera image's flags: camera_flags(), then its required-stop define (the carrier has none)."""
    flags = camera_flags(root, win, pre_background, cpu625, npc665, backpack621, talon_trot_toggle, headers)
    flags.append(_define(CAMERA_PROFILE, 'TOOIE_BRIDGE_REQUIRED_STOP', required_stop))
    return flags


def silo_flags(root, win, cpu625, npc665, backpack621, talon_trot_toggle, shared, bk_pipeline, headers=None):
    """The Silo profile's common flags, compiler first, in prepare_silo_bridge.compile_objects's order.

    The MIPS flags; the Silo, A7 include, ultralib and RT64 roots; the CPU625, NPC665, 621 and Trot defines; the
    physical list size of the shared (camera) or standalone composition; then the BK define."""
    root = Path(root)
    headers = _profile_headers(root, headers, SILO_PROFILE)
    flags = [guest_compiler(root), *ROLE_MIPS_FLAGS]
    for directory in (root / _SILO, headers.include, headers.ultralib_include, root / _RT64_INCLUDE):
        flags.append('-I' + win(directory))
    flags.append(_define(SILO_PROFILE, 'TOOIE_CPU625', cpu625))
    flags.append(_define(SILO_PROFILE, 'TOOIE_NPC665', npc665))
    flags.append(_define(SILO_PROFILE, 'TOOIE_BACKPACK621', backpack621))
    flags.append(_define(SILO_PROFILE, 'TOOIE_TROT_TOGGLE', talon_trot_toggle))
    list_bytes = '0x5BEC0u' if _boolean(SILO_PROFILE, 'shared', shared) else '0x8FC0u'
    flags.append('-DTOOIE_BRIDGE_PHYSICAL_LIST_BYTES=' + list_bytes)
    flags.append(_define(SILO_PROFILE, 'TOOIE_BK_PIPELINE', bk_pipeline))
    return flags


def _include_flags(root, unit, win, headers):
    """The role's own ordered -I flags: authored root-relative directories or roots of the one header view."""
    flags = []
    for kind, name in unit.includes:
        if kind == 'authored':
            flags.append('-I' + win(root / name))
        elif kind == 'patch_headers':
            headers = _profile_headers(root, headers, unit.id)
            flags.append('-I' + win(getattr(headers, name)))
        else:
            raise GuestInputError(f'{unit.id}: unknown include kind {kind}')
    return flags


def _camera_role_flags(root, unit, win, headers, selection):
    """The role's additions after the camera flags, in the order its recipe has always used.

    Most roles add their selection defines, fixed flags and then includes, the order compile_row() gives the UNITS.
    A minimum-host role keeps its own recorded order: the fixed HOST define, its authored root and then
    -fno-jump-tables."""
    defines = [_define(unit.id, name, _selected(unit.id, selection, name)) for name in unit.selection_defines]
    includes = _include_flags(root, unit, win, headers)
    if unit.id in MINIMUM_HOST_ROLES:
        return ['-DTOOIE_BASELINE_HOST=1'] + includes + ['-fno-jump-tables']
    return defines + list(unit.fixed_flags) + includes


def _silo_role_flags(unit, selection):
    """The role's additions after the Silo flags: selection defines, fixed flags, then the actor's
    -DTOOIE_HAND862=1, which exists only in the Hand862 composition (never =0)."""
    flags = [_define(unit.id, name, _selected(unit.id, selection, name)) for name in unit.selection_defines]
    flags += unit.fixed_flags
    if unit.id == SILO_ACTOR_ROLE and _boolean(unit.id, 'TOOIE_HAND862', _selected(unit.id, selection, 'TOOIE_HAND862')):
        flags.append('-DTOOIE_HAND862=1')
    return flags


def camera_row(root, output, role_id, flags, win, selection=None, headers=None):
    """The one compile command of a camera-profile role, with its declared inputs.

    flags are the image flags from camera_image_flags() or the carrier flags from camera_flags(), unchanged; the
    role's additions, its dependency-output options, -c source and -o object follow them. selection maps the
    composition's boolean selection names to values; the role reads exactly the names it declares and an absent one
    fails. headers is an optional just-verified PatchHeaders for a role that adds a header-view root."""
    root, output = Path(root), Path(output)
    unit = _profile_role(role_id, CAMERA_PROFILE)
    argv = list(flags) + _camera_role_flags(root, unit, win, headers, dict(selection or {}))
    source, target = root / unit.source, output / unit.output
    depfile, dependency = _dependency_output(output, unit, win)
    argv += dependency + ['-c', win(source), '-o', win(target)]
    return CompileRow(unit=unit, source=source, object=target, log=unit.log, argv=tuple(argv),
                      inputs=camera_role_inputs(root, role_id), depfile=depfile)


def silo_row(root, output, role_id, flags, win, selection):
    """The one compile command of a Silo-profile role, with its declared inputs.

    flags are the composition's silo_flags(), unchanged. selection maps the composition's boolean selection names to
    values; the role reads exactly the names it declares (actor also reads TOOIE_HAND862)."""
    root, output = Path(root), Path(output)
    unit = _profile_role(role_id, SILO_PROFILE)
    argv = list(flags) + _silo_role_flags(unit, dict(selection))
    source, target = root / unit.source, output / unit.output
    depfile, dependency = _dependency_output(output, unit, win)
    argv += dependency + ['-c', win(source), '-o', win(target)]
    return CompileRow(unit=unit, source=source, object=target, log=unit.log, argv=tuple(argv),
                      inputs=camera_role_inputs(root, role_id), depfile=depfile)


def honey_row(root, output, win, npc665, backpack621, talon_trot_toggle, required_stop, bk_pipeline, headers=None):
    """The one Honey containment command, with its template, staged copy and declared inputs.

    The caller copies row.template byte for byte to row.source before running argv. In order: the MIPS flags; the
    Silo, guest, A7 include, ultralib, RT64 and camera roots; the NPC665, 621 and Trot defines; the fixed camera
    containment define; the required-stop and BK defines; then the dependency-output options of its object."""
    root, output = Path(root), Path(output)
    unit = _profile_role(CAMERA_HONEY_BRIDGE_ROLE, HONEY_PROFILE)
    headers = _profile_headers(root, headers, unit.id)
    argv = [guest_compiler(root), *ROLE_MIPS_FLAGS]
    for directory in (root / _SILO, root / _GUEST, headers.include, headers.ultralib_include, root / _RT64_INCLUDE,
                      root / _CAMERA):
        argv.append('-I' + win(directory))
    argv.append(_define(unit.id, 'TOOIE_NPC665', npc665))
    argv.append(_define(unit.id, 'TOOIE_BACKPACK621', backpack621))
    argv.append(_define(unit.id, 'TOOIE_TROT_TOGGLE', talon_trot_toggle))
    argv.append('-DTOOIE_CAMERA_HONEY=1')
    argv.append(_define(unit.id, 'TOOIE_BRIDGE_REQUIRED_STOP', required_stop))
    argv.append(_define(unit.id, 'TOOIE_BK_PIPELINE', bk_pipeline))
    template, staged, target = root / unit.source, output / unit.staged_source, output / unit.output
    depfile, dependency = _dependency_output(output, unit, win)
    argv += dependency + ['-c', win(staged), '-o', win(target)]
    return CompileRow(unit=unit, source=staged, object=target, log=unit.log, argv=tuple(argv),
                      inputs=camera_role_inputs(root, unit.id), template=template, depfile=depfile)


def _check_camera_roles():
    """Pure consistency of the camera/Silo role table; reads no file. UNITS is checked by _check_tables."""
    roots = {name for name, _ in HEADER_ROOTS}
    primary, companions = set(CAMERA_PRIMARY_ROLES), set(CAMERA_COMPANION_ROLES)
    if (len(primary) != len(CAMERA_PRIMARY_ROLES) or len(primary) != 26
            or len(companions) != len(CAMERA_COMPANION_ROLES) or len(companions) != 2
            or primary & companions or set(CAMERA_ROLES) != primary | companions
            or not set(CAMERA_ROLES).isdisjoint(UNITS)):
        raise RuntimeError('guest_build_inputs: camera/Silo role table is inconsistent')
    families = ((CAMERA_LOOP_ROLES, CAMERA_PROFILE), (MINIMUM_HOST_ROLES, CAMERA_PROFILE), (SILO_ROLES, SILO_PROFILE),
                ((CAMERA_HONEY_BRIDGE_ROLE,), HONEY_PROFILE))
    for role_ids, profile in families:
        if any(role_id not in CAMERA_ROLES or CAMERA_ROLES[role_id].profile != profile for role_id in role_ids):
            raise RuntimeError(f'guest_build_inputs: a {profile} family role is undeclared or has another profile')
    for field in ('output', 'log'):
        values = [getattr(unit, field) for unit in (*UNITS.values(), *CAMERA_ROLES.values())]
        if len(set(values)) != len(values):
            raise RuntimeError(f'guest_build_inputs: camera roles and units repeat a {field}')
    for role_id, unit in CAMERA_ROLES.items():
        if (unit.id != role_id or unit.profile not in CAMERA_PROFILES or not unit.source.endswith('.c')
                or not unit.output.endswith('.o') or not unit.log.endswith('.log')):
            raise RuntimeError(f'guest_build_inputs: camera role {role_id} identity is inconsistent')
        if (unit.stage or unit.stem or unit.compiler_output or unit.depfile or unit.dep_target
                or unit.force_definitions or unit.local_definitions is not None
                or unit.definitions_selected_by or unit.public_headers or unit.runtime_headers):
            raise RuntimeError(f'guest_build_inputs: camera role {role_id} declares a field it does not own')
        if len(set(unit.public_definitions)) != len(unit.public_definitions):
            raise RuntimeError(f'guest_build_inputs: camera role {role_id} repeats a public definition')
        if (unit.profile == HONEY_PROFILE) != bool(unit.staged_source):
            raise RuntimeError(f'guest_build_inputs: camera role {role_id} staged source is inconsistent')
        if unit.profile == HONEY_PROFILE and (unit.selection_defines or unit.fixed_flags):
            raise RuntimeError(f'guest_build_inputs: honey role {role_id} declares role additions')
        if unit.profile != CAMERA_PROFILE and unit.includes:
            raise RuntimeError(f'guest_build_inputs: {unit.profile} role {role_id} adds an include root')
        if len(set(unit.selection_defines)) != len(unit.selection_defines):
            raise RuntimeError(f'guest_build_inputs: camera role {role_id} repeats a selection')
        for kind, name in unit.includes:
            if kind not in ('authored', 'patch_headers') or (kind == 'patch_headers' and name not in roots):
                raise RuntimeError(f'guest_build_inputs: camera role {role_id} include {kind}:{name} is undeclared')


_check_camera_roles()


# Canonical rendering, boot-initializer, standalone bone/pair and ordinary-only compile roles.
#
# Each of these rows owns its whole compile: the source, the selected big-endian MIPS2/o32 flags, the
# -MMD/-MT/-MF dependency flags with the bare stem as target, any role addition, the ordered include profile and
# the object, log and depfile names. Unlike the units in UNITS (and item 1 of the module docstring), the caller
# supplies no image flags or include profile: role_row()/role_rows() take only the compiler, its path form and the
# output directory the caller keeps custody of. The caller keeps its own object, relocation, link, codegen and
# receipt validation; the canonical and boot callers also collect and refuse the compiler's actual .d dependencies.
# Declared inputs below are direct-include declarations, not dependency evidence. A source path is not a profile:
# these roles stay distinct from any other unit or recipe compiling the same file. canonical_initialize,
# boot_initialize and core1_initialize are three compile profiles of one body owner, patches/initialize.c: the
# canonical profile defines neither selection flag and emits both entries; the boot and core1 profiles each add one
# explicit -DTOOIE_*_INITIALIZER_ONLY=1 compile selection. The standalone roles are not the Silo bridge/bone/pair
# roles of CAMERA_ROLES.
#
# canonical: the eight objects of the canonical rendering replacement image, in its link order. canonical_model_nodes
# compiles model_nodes.raw.o; its caller normalizes that into the linked model_nodes.o. Only canonical_heap (heap.o,
# pinned by the boot preparer) also enters the final selected boot image; the other seven objects are consumers of
# the canonical intermediate image only.
# boot: the boot and core1 initializers, in link order, ahead of the accepted canonical heap object.
# standalone: the bone and pair objects of patches (role metadata for their original identities), after the heap
# image's boot and core1 objects and the canonical heap object. Their ids are prefixed so they never alias the Silo
# roles that compile the silo copies under the Silo profile. The bridge has one maintained source, the Silo copy.
# ordinary: the whole func_80101970 actor-distance owner, then the HUD counter owner (func_800FA508 and the .scinfobar
# provider scinfobar_entrypoint_24) and the egg cursor owner (the .baeggcursor provider baeggcursor_entrypoint_1),
# compiled after the eight canonical objects only for full ordinary generation and its replay. None is ever a
# canonical, boot or --player-inputs role.
CANONICAL_STAGE = 'canonical'
BOOT_STAGE = 'boot'
STANDALONE_STAGE = 'standalone'
ORDINARY_STAGE = 'ordinary'
CANONICAL_HEAP_ROLE = 'canonical_heap'
CANONICAL_INITIALIZE_ROLE = 'canonical_initialize'
CANONICAL_HUD_PROJECTION_ROLE = 'canonical_hud_projection'
CANONICAL_GRAPHICS_BUFFERS_ROLE = 'canonical_graphics_buffers'
CANONICAL_FAMILY_ROLE = 'canonical_family'
CANONICAL_MODEL_NODES_ROLE = 'canonical_model_nodes'
CANONICAL_PLAYER_RELEASE_ROLE = 'canonical_player_release'
CANONICAL_NATIVE_ASPECT_PROJECTION_ROLE = 'canonical_native_aspect_projection'
BOOT_INITIALIZE_ROLE = 'boot_initialize'
CORE1_INITIALIZE_ROLE = 'core1_initialize'
CANONICAL_ROLES = (CANONICAL_HEAP_ROLE, CANONICAL_INITIALIZE_ROLE, CANONICAL_HUD_PROJECTION_ROLE,
                   CANONICAL_GRAPHICS_BUFFERS_ROLE, CANONICAL_FAMILY_ROLE, CANONICAL_MODEL_NODES_ROLE,
                   CANONICAL_PLAYER_RELEASE_ROLE, CANONICAL_NATIVE_ASPECT_PROJECTION_ROLE)
BOOT_ROLES = (BOOT_INITIALIZE_ROLE, CORE1_INITIALIZE_ROLE)
STANDALONE_BONE_ROLE = 'standalone_bone'
STANDALONE_PAIR_ROLE = 'standalone_pair'
STANDALONE_ROLES = (STANDALONE_BONE_ROLE, STANDALONE_PAIR_ROLE)
ORDINARY_ACTOR_DISTANCE_ROLE = 'ordinary_actor_distance'
ORDINARY_HUD_COUNTERS_ROLE = 'ordinary_hud_counters'
ORDINARY_EGG_CURSOR_ROLE = 'ordinary_egg_cursor'
ORDINARY_MUSIC_VOLUME_ROLE = 'ordinary_music_volume'
ORDINARY_CAMERA_ANALOG_ROLE = 'ordinary_camera_analog'
ORDINARY_CUTSCENE_ROLE = 'ordinary_cutscene'
ORDINARY_CHEATS_ROLE = 'ordinary_cheats'
ORDINARY_PROGRESSION_ROLE = 'ordinary_progression'
ORDINARY_PRACTICE_ROLE = 'ordinary_practice'
ORDINARY_SESSION_ROLE = 'ordinary_session'
ORDINARY_ROLES = (ORDINARY_ACTOR_DISTANCE_ROLE, ORDINARY_HUD_COUNTERS_ROLE, ORDINARY_EGG_CURSOR_ROLE,
                  ORDINARY_MUSIC_VOLUME_ROLE, ORDINARY_CAMERA_ANALOG_ROLE, ORDINARY_CUTSCENE_ROLE,
                  ORDINARY_CHEATS_ROLE, ORDINARY_PROGRESSION_ROLE, ORDINARY_PRACTICE_ROLE, ORDINARY_SESSION_ROLE)
STAGE_ROLES = {CANONICAL_STAGE: CANONICAL_ROLES, BOOT_STAGE: BOOT_ROLES, STANDALONE_STAGE: STANDALONE_ROLES,
               ORDINARY_STAGE: ORDINARY_ROLES}
# The final selected boot image: the two boot objects, then the accepted canonical heap object, in link and
# definition-emission order.
BOOT_IMAGE_ROLES = BOOT_ROLES + (CANONICAL_HEAP_ROLE,)
# The selected MIPS2 big-endian o32 role flags after the compiler, in this order.
ROLE_MIPS_FLAGS = ('-target', 'mips', '-EB', '-mips2', '-mabi=32', '-O2', '-G0', '-mno-abicalls', '-mno-odd-spreg',
                   '-nostdinc', '-D_LANGUAGE_C', '-DMIPS', '-fno-builtin')
_PRODUCTION = 'patches/render_wrapper/guest/production'
_RT64_GBI = 'deps/rt64/include/rt64_extended_gbi.h'
_ULTRA64 = 'lib/ultralib/include/ultra64.h'
_R4300 = 'lib/ultralib/include/PR/R4300.h'
# Canonical include profile, in order: the authored production, wrapper and game roots, the RT64 public root, then
# the A7 include, src and ultralib roots.
_CANONICAL_INCLUDES = (('authored', _PRODUCTION), ('authored', 'patches/render_wrapper/guest'),
                       ('authored', 'patches/game'), ('rt64', 'rt64_include'), ('patch_headers', 'include'),
                       ('patch_headers', 'src'), ('patch_headers', 'ultralib_include'))
# Boot include profile, in order: the A7 include and ultralib roots.
_BOOT_INCLUDES = (('patch_headers', 'include'), ('patch_headers', 'ultralib_include'))
# Standalone include profile, in order: the authored guest root, the A7 include and ultralib roots, then the RT64
# public root. No camera root: bone_handler.c and draw_boundaries.c include only common.h.
_STANDALONE_INCLUDES = (('authored', _GUEST), ('patch_headers', 'include'), ('patch_headers', 'ultralib_include'),
                        ('rt64', 'rt64_include'))

ROLES = {
    CANONICAL_HEAP_ROLE: GuestUnit(
        id=CANONICAL_HEAP_ROLE, stage=CANONICAL_STAGE, stem='heap',
        source='patches/game/heap.c',
        output='heap.o', compiler_output='heap.o', depfile='heap.d', dep_target='heap',
        log='heap-compile.log',
        includes=_CANONICAL_INCLUDES,
        public_headers=('include/core1/heap.h', 'include/memory.h'),
        public_definitions=('heap_realloc',),
    ),
    CANONICAL_INITIALIZE_ROLE: GuestUnit(
        id=CANONICAL_INITIALIZE_ROLE, stage=CANONICAL_STAGE, stem='initialize',
        source='patches/initialize.c',
        output='initialize.o', compiler_output='initialize.o', depfile='initialize.d', dep_target='initialize',
        log='initialize-compile.log',
        includes=_CANONICAL_INCLUDES,
        public_headers=(_ULTRA64, _R4300),
        public_definitions=('boot_osInitialize', 'tooie_core1_osInitialize'),
    ),
    CANONICAL_HUD_PROJECTION_ROLE: GuestUnit(
        id=CANONICAL_HUD_PROJECTION_ROLE, stage=CANONICAL_STAGE, stem='hud_projection',
        source='patches/game/hud_projection.c',
        output='hud_projection.o', compiler_output='hud_projection.o', depfile='hud_projection.d',
        dep_target='hud_projection', log='hud_projection-compile.log',
        # The E42F0 raw HUD query owner keeps switches as branches, like every HUD owner: no .rodata jump tables.
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        # Direct-include declarations bound by Root's measurement: the source's include directives and actual .d
        # membership, plus the settings ABI header hud_policy.h includes. No runtime header.
        local_headers=('patches/game/hud_policy.h', 'patches/game/widescreen_settings_abi.h'),
        public_headers=(_ULTRA64, 'lib/ultralib/include/PR/gbi.h', 'include/gfx.h'),
        public_definitions=('func_800E42F0',),
    ),
    CANONICAL_GRAPHICS_BUFFERS_ROLE: GuestUnit(
        id=CANONICAL_GRAPHICS_BUFFERS_ROLE, stage=CANONICAL_STAGE, stem='graphics_buffers',
        source=_PRODUCTION + '/graphics_buffers.c',
        output='graphics_buffers.o', compiler_output='graphics_buffers.o', depfile='graphics_buffers.d',
        dep_target='graphics_buffers', log='graphics_buffers-compile.log',
        includes=_CANONICAL_INCLUDES,
        local_headers=(_PRODUCTION + '/render_abi.h', _PRODUCTION + '/wrapper_policy.h'),
        public_headers=('include/common.h', 'include/core1/heap.h', 'include/memory.h'),
        runtime_headers=(_RT64_GBI,),
        public_definitions=('func_8001A324', 'func_8001A3A0', 'func_800A7840'),
    ),
    CANONICAL_FAMILY_ROLE: GuestUnit(
        id=CANONICAL_FAMILY_ROLE, stage=CANONICAL_STAGE, stem='family',
        source=_PRODUCTION + '/family.c',
        output='family.o', compiler_output='family.o', depfile='family.d', dep_target='family',
        log='family-compile.log',
        includes=_CANONICAL_INCLUDES,
        local_headers=(_PRODUCTION + '/render_abi.h',),
        public_headers=('include/common.h',),
        runtime_headers=(_RT64_GBI,),
        public_definitions=('func_800EBED4', 'func_8010A79C'),
    ),
    # Compiles model_nodes.raw.o; the caller normalizes it into the linked model_nodes.o.
    CANONICAL_MODEL_NODES_ROLE: GuestUnit(
        id=CANONICAL_MODEL_NODES_ROLE, stage=CANONICAL_STAGE, stem='model_nodes',
        source=_PRODUCTION + '/model_nodes.c',
        output='model_nodes.o', compiler_output='model_nodes.raw.o', depfile='model_nodes.d',
        dep_target='model_nodes', log='model_nodes-compile.log',
        includes=_CANONICAL_INCLUDES,
        local_headers=(_PRODUCTION + '/render_abi.h', _PRODUCTION + '/wrapper_policy.h',
                       _PRODUCTION + '/scene_abi.h'),
        public_headers=('include/common.h', 'include/memory.h', 'include/core2/anctrl.h', 'include/core2/1EB5E70.h',
                        'src/overlays/ba/anim.h', 'src/overlays/ba/backpack.h', 'src/overlays/ba/playerstate.h'),
        runtime_headers=(_RT64_GBI,),
        public_definitions=('babackpack_entrypoint_3', 'func_800DE448', 'func_800F3880'),
    ),
    CANONICAL_PLAYER_RELEASE_ROLE: GuestUnit(
        id=CANONICAL_PLAYER_RELEASE_ROLE, stage=CANONICAL_STAGE, stem='player_release',
        source=_PRODUCTION + '/player_release.c',
        output='player_release.o', compiler_output='player_release.o', depfile='player_release.d',
        dep_target='player_release', log='player_release-compile.log',
        includes=_CANONICAL_INCLUDES,
        local_headers=(_PRODUCTION + '/wrapper_policy.h',),
        public_headers=('include/common.h', 'src/overlays/ba/playerstate.h', 'include/core2/1E7BFA0.h'),
        public_definitions=('func_800F482C', 'func_800F759C'),
    ),
    # The canonical (non-HOST) profile with its later -fno-jump-tables; never the minimum-host variant.
    CANONICAL_NATIVE_ASPECT_PROJECTION_ROLE: GuestUnit(
        id=CANONICAL_NATIVE_ASPECT_PROJECTION_ROLE, stage=CANONICAL_STAGE, stem='native_aspect_projection',
        source='patches/game/native_aspect_projection.c',
        output='native_aspect_projection.o', compiler_output='native_aspect_projection.o',
        depfile='native_aspect_projection.d', dep_target='native_aspect_projection',
        log='native_aspect_projection-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/widescreen_settings_abi.h',),
        public_headers=(_ULTRA64,),
        public_definitions=('func_80015D14',),
    ),
    # Ordinary-only whole func_80101970 owner: the canonical include profile and flags, no added flag.
    ORDINARY_ACTOR_DISTANCE_ROLE: GuestUnit(
        id=ORDINARY_ACTOR_DISTANCE_ROLE, stage=ORDINARY_STAGE, stem='actor_distance',
        source='patches/game/actor_distance.c',
        output='actor_distance.o', compiler_output='actor_distance.o', depfile='actor_distance.d',
        dep_target='actor_distance', log='actor_distance-compile.log',
        includes=_CANONICAL_INCLUDES,
        public_headers=(_ULTRA64,),
        public_definitions=('func_80101970',),
    ),
    # Ordinary-only HUD counter owner: whole func_800FA508 and the .scinfobar provider scinfobar_entrypoint_24 (never
    # the core2 _scinfobar wrapper). The canonical include profile and, like every HUD owner, -fno-jump-tables. Its
    # direct-include declarations are bound by Root's measurement: the source's include directives and actual .d
    # membership, plus the settings ABI header hud_policy.h includes. The caller still refuses any actual .d
    # dependency outside the admitted roots, as for every role.
    ORDINARY_HUD_COUNTERS_ROLE: GuestUnit(
        id=ORDINARY_HUD_COUNTERS_ROLE, stage=ORDINARY_STAGE, stem='hud_counters',
        source='patches/game/hud_counters.c',
        output='hud_counters.o', compiler_output='hud_counters.o', depfile='hud_counters.d',
        dep_target='hud_counters', log='hud_counters-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/hud_policy.h', 'patches/game/widescreen_settings_abi.h'),
        public_headers=(_ULTRA64, 'lib/ultralib/include/PR/gbi.h', 'include/gfx.h'),
        runtime_headers=(_RT64_GBI,),
        public_definitions=('func_800FA508', 'scinfobar_entrypoint_24'),
    ),
    # Ordinary-only egg cursor owner: the whole .baeggcursor provider baeggcursor_entrypoint_1 (never the core2
    # _baeggcursor wrapper), with the counter owner's profile. Its direct-include declarations are bound by Root's
    # measurement: the two HUD local headers and its own A7 public headers, with no runtime header.
    ORDINARY_EGG_CURSOR_ROLE: GuestUnit(
        id=ORDINARY_EGG_CURSOR_ROLE, stage=ORDINARY_STAGE, stem='egg_cursor',
        source='patches/game/egg_cursor.c',
        output='egg_cursor.o', compiler_output='egg_cursor.o', depfile='egg_cursor.d',
        dep_target='egg_cursor', log='egg_cursor-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/hud_policy.h', 'patches/game/widescreen_settings_abi.h'),
        public_headers=(_ULTRA64, 'include/gfx.h', 'src/overlays/ba/playerstate.h'),
        public_definitions=('baeggcursor_entrypoint_1',),
    ),
    # The measured ordinary music owner: the base ordinary profile, no extra flags or defines.
    ORDINARY_MUSIC_VOLUME_ROLE: GuestUnit(
        id=ORDINARY_MUSIC_VOLUME_ROLE, stage=ORDINARY_STAGE, stem='ordinary_music_volume',
        source='patches/game/ordinary_music_volume.c',
        output='ordinary_music_volume.o', compiler_output='ordinary_music_volume.o',
        depfile='ordinary_music_volume.d', dep_target='ordinary_music_volume',
        log='ordinary_music_volume-compile.log',
        includes=_CANONICAL_INCLUDES,
        public_headers=('include/common.h',),
        public_definitions=('func_80017404', 'func_800FB968'),
    ),
    # The measured ordinary camera owner: the base ordinary profile plus its one release role flag (no early update).
    ORDINARY_CAMERA_ANALOG_ROLE: GuestUnit(
        id=ORDINARY_CAMERA_ANALOG_ROLE, stage=ORDINARY_STAGE, stem='ordinary_camera_analog',
        source='patches/game/ordinary_camera_analog.c',
        output='ordinary_camera_analog.o', compiler_output='ordinary_camera_analog.o',
        depfile='ordinary_camera_analog.d', dep_target='ordinary_camera_analog',
        log='ordinary_camera_analog-compile.log',
        fixed_flags=('-DTOOIE_ORDINARY_CAMERA_EARLY_UPDATE=0',),
        includes=_CANONICAL_INCLUDES,
        public_headers=(_ULTRA64,),
        public_definitions=('func_800A4878',),
    ),
    # The ordinary cutscene owner: the whole func_80800018_glcutDll in the base ordinary profile plus
    # -fno-jump-tables (its two switches stay branches: the image admits no .rodata from it). Its direct A7 headers
    # are exactly the selected cutscene unit's four public headers; no local or runtime header.
    ORDINARY_CUTSCENE_ROLE: GuestUnit(
        id=ORDINARY_CUTSCENE_ROLE, stage=ORDINARY_STAGE, stem='ordinary_cutscene',
        source='patches/game/ordinary_cutscene.c',
        output='ordinary_cutscene.o', compiler_output='ordinary_cutscene.o',
        depfile='ordinary_cutscene.d', dep_target='ordinary_cutscene',
        log='ordinary_cutscene-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        public_headers=_CUTSCENE_PUBLIC,
        public_definitions=('func_80800018_glcutDll',),
    ),
    # Ordinary cheats/progression patch-only operations (one native-invoked definition each, no original provider,
    # each in its own executable helper section). The canonical include profile, -fno-jump-tables (no .rodata), only
    # the shared ordinary_features.h and no A7 header: each source declares the original prototypes it calls.
    ORDINARY_CHEATS_ROLE: GuestUnit(
        id=ORDINARY_CHEATS_ROLE, stage=ORDINARY_STAGE, stem='ordinary_cheats',
        source='patches/game/ordinary_cheats.c',
        output='ordinary_cheats.o', compiler_output='ordinary_cheats.o',
        depfile='ordinary_cheats.d', dep_target='ordinary_cheats',
        log='ordinary_cheats-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/ordinary_features.h',),
        public_definitions=('tooie_ordinary_cheats_operate',),
    ),
    ORDINARY_PROGRESSION_ROLE: GuestUnit(
        id=ORDINARY_PROGRESSION_ROLE, stage=ORDINARY_STAGE, stem='ordinary_progression',
        source='patches/game/ordinary_progression.c',
        output='ordinary_progression.o', compiler_output='ordinary_progression.o',
        depfile='ordinary_progression.d', dep_target='ordinary_progression',
        log='ordinary_progression-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/ordinary_features.h',),
        public_definitions=('tooie_ordinary_progression_operate',),
    ),
    # O15c ordinary Practice operation: one patch-only native-invoked operation (no original provider) that calls
    # its declared original callees, in its own executable helper section, linked just before the session reader.
    # The session reader's profile: the canonical includes, -fno-jump-tables (no .rodata), only the shared
    # ordinary_features.h and no A7 header (extern declarations only).
    ORDINARY_PRACTICE_ROLE: GuestUnit(
        id=ORDINARY_PRACTICE_ROLE, stage=ORDINARY_STAGE, stem='ordinary_practice',
        source='patches/game/ordinary_practice.c',
        output='ordinary_practice.o', compiler_output='ordinary_practice.o',
        depfile='ordinary_practice.d', dep_target='ordinary_practice',
        log='ordinary_practice-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/ordinary_features.h',),
        public_definitions=('tooie_ordinary_practice_operate',),
    ),
    # O15 ordinary session reader: one patch-only native-invoked leaf (no original provider, no call) in its own
    # executable helper section, linked last. Same profile as the cheats/progression pair: the canonical includes,
    # -fno-jump-tables (no .rodata), only the shared ordinary_features.h and no A7 header (extern data only).
    ORDINARY_SESSION_ROLE: GuestUnit(
        id=ORDINARY_SESSION_ROLE, stage=ORDINARY_STAGE, stem='ordinary_session',
        source='patches/game/ordinary_session.c',
        output='ordinary_session.o', compiler_output='ordinary_session.o',
        depfile='ordinary_session.d', dep_target='ordinary_session',
        log='ordinary_session-compile.log',
        fixed_flags=('-fno-jump-tables',),
        includes=_CANONICAL_INCLUDES,
        local_headers=('patches/game/ordinary_features.h',),
        public_definitions=('tooie_ordinary_session_operate',),
    ),
    BOOT_INITIALIZE_ROLE: GuestUnit(
        id=BOOT_INITIALIZE_ROLE, stage=BOOT_STAGE, stem='boot',
        source='patches/initialize.c',
        output='boot.o', compiler_output='boot.o', depfile='boot.d', dep_target='boot',
        log='boot-compile.log',
        fixed_flags=('-DTOOIE_BOOT_INITIALIZER_ONLY=1',),
        includes=_BOOT_INCLUDES,
        public_headers=(_ULTRA64, _R4300),
        public_definitions=('boot_osInitialize',),
    ),
    CORE1_INITIALIZE_ROLE: GuestUnit(
        id=CORE1_INITIALIZE_ROLE, stage=BOOT_STAGE, stem='core1',
        source='patches/initialize.c',
        output='core1.o', compiler_output='core1.o', depfile='core1.d', dep_target='core1',
        log='core1-compile.log',
        fixed_flags=('-DTOOIE_CORE1_INITIALIZER_ONLY=1',),
        includes=_BOOT_INCLUDES,
        public_headers=(_ULTRA64, _R4300),
        public_definitions=('tooie_core1_osInitialize',),
    ),
    STANDALONE_BONE_ROLE: GuestUnit(
        id=STANDALONE_BONE_ROLE, stage=STANDALONE_STAGE, stem='bone',
        source=_GUEST + '/bone_handler.c',
        output='bone.o', compiler_output='bone.o', depfile='bone.d', dep_target='bone',
        log='bone-compile.log',
        includes=_STANDALONE_INCLUDES,
        public_headers=('include/common.h',),
        public_definitions=('func_800DCF48',),
    ),
    STANDALONE_PAIR_ROLE: GuestUnit(
        id=STANDALONE_PAIR_ROLE, stage=STANDALONE_STAGE, stem='pair',
        source=_GUEST + '/draw_boundaries.c',
        output='pair.o', compiler_output='pair.o', depfile='pair.d', dep_target='pair',
        log='pair-compile.log',
        includes=_STANDALONE_INCLUDES,
        public_headers=('include/common.h',),
        public_definitions=('func_80101808', 'func_800DE448'),
    ),
}


def _role(role_id):
    unit = ROLES.get(role_id) if isinstance(role_id, str) else None
    if unit is None:
        raise GuestInputError(f'{role_id!r}: not a declared canonical/boot/standalone compile role')
    return unit


def role_inputs(root, role_id, headers=None):
    """The role's declared source, authored headers, A7 public headers and RT64 headers; every one must exist."""
    root = Path(root)
    unit = _role(role_id)
    headers = headers if headers is not None else patch_headers(root)
    paths = ([root / unit.source] + [root / path for path in unit.local_headers]
             + [headers.checkout / path for path in unit.public_headers]
             + [root / path for path in unit.runtime_headers])
    missing = [str(path) for path in paths if not path.is_file()]
    if missing:
        raise GuestInputError(f'{role_id}: declared inputs are absent: {missing}')
    return tuple(paths)


def role_row(root, output, role_id, compiler, win, headers=None):
    """The one compile command of a canonical/boot/standalone role, with its depfile, link object and header roots.

    The caller supplies the compiler, win (a path to the compiler's path form), the output directory it keeps
    custody of and, optionally, the PatchHeaders it has just verified; nothing else."""
    root, output = Path(root), Path(output)
    unit = _role(role_id)
    headers = headers if headers is not None else patch_headers(root)
    if not isinstance(headers, PatchHeaders):
        raise GuestInputError(f'{role_id}: header roots must come from patch_headers()')
    roots = []
    for kind, name in unit.includes:
        if kind == 'authored':
            roots.append(root / name)
        elif kind == 'patch_headers':
            roots.append(getattr(headers, name))
        elif kind == 'rt64':
            roots.append(root / dict(RT64_ROOTS)[name])
        else:
            raise GuestInputError(f'{role_id}: unknown include kind {kind}')
    source, target, depfile = root / unit.source, output / unit.compiler_output, output / unit.depfile
    argv = [str(compiler), *ROLE_MIPS_FLAGS, '-MMD', '-MT', unit.dep_target, '-MF', win(depfile), *unit.fixed_flags]
    argv += ['-I' + win(directory) for directory in roots]
    argv += ['-c', win(source), '-o', win(target)]
    return CompileRow(unit=unit, source=source, object=target, log=unit.log, argv=tuple(argv),
                      inputs=role_inputs(root, role_id, headers), depfile=depfile,
                      link_object=output / unit.output, include_roots=tuple(roots))


def role_rows(root, output, stage, compiler, win, headers=None):
    """The compile rows of one stage, in its link order, from one verified header view."""
    if stage not in STAGE_ROLES:
        raise GuestInputError(f'{stage!r}: not a declared compile role stage {sorted(STAGE_ROLES)}')
    headers = headers if headers is not None else patch_headers(root)
    return tuple(role_row(root, output, role_id, compiler, win, headers) for role_id in STAGE_ROLES[stage])


def role_definitions(role_id):
    """The role object's public definitions, in declared order."""
    return _role(role_id).public_definitions


def _check_roles():
    """Pure consistency of the canonical/boot role table; reads no file. UNITS is checked by _check_tables."""
    roots = {name for name, _ in HEADER_ROOTS}
    rt64_roots = dict(RT64_ROOTS)
    staged = [role_id for role_ids in STAGE_ROLES.values() for role_id in role_ids]
    if (len(set(staged)) != len(staged) or set(staged) != set(ROLES) or not set(ROLES).isdisjoint(UNITS)
            or not set(ROLES).isdisjoint(CAMERA_ROLES) or not set(BOOT_IMAGE_ROLES) <= set(ROLES)):
        raise RuntimeError('guest_build_inputs: canonical/boot role table is inconsistent')
    for stage, role_ids in STAGE_ROLES.items():
        units = [ROLES[role_id] for role_id in role_ids]
        for field in ('stem', 'output', 'compiler_output', 'depfile', 'log'):
            values = [getattr(unit, field) for unit in units]
            if len(set(values)) != len(values):
                raise RuntimeError(f'guest_build_inputs: {stage} roles repeat a {field}')
        named = [name for unit in units for name in unit.public_definitions]
        if len(set(named)) != len(named):
            raise RuntimeError(f'guest_build_inputs: {stage} roles repeat a definition')
        for role_id, unit in zip(role_ids, units):
            stem = unit.stem
            if (unit.id != role_id or unit.stage != stage or not stem or unit.output != stem + '.o'
                    or unit.compiler_output not in (unit.output, stem + '.raw.o') or unit.depfile != stem + '.d'
                    or unit.dep_target != stem or unit.log != stem + '-compile.log'):
                raise RuntimeError(f'guest_build_inputs: role {role_id} output custody is inconsistent')
            if (unit.selection_defines or unit.force_definitions or unit.definitions_selected_by
                    or unit.local_definitions is not None or not unit.public_definitions):
                raise RuntimeError(f'guest_build_inputs: role {role_id} definitions are inconsistent')
            for kind, name in unit.includes:
                if (kind not in ('authored', 'patch_headers', 'rt64') or (kind == 'patch_headers' and name not in roots)
                        or (kind == 'rt64' and name not in rt64_roots)):
                    raise RuntimeError(f'guest_build_inputs: role {role_id} include {kind}:{name} is undeclared')
            if any(not path.startswith(_VIEW_PREFIXES) for path in unit.public_headers):
                raise RuntimeError(f'guest_build_inputs: role {role_id} public header outside the header view')
            included = tuple(rt64_roots[name] + '/' for kind, name in unit.includes if kind == 'rt64')
            if any(not path.startswith(included) for path in unit.runtime_headers):
                raise RuntimeError(f'guest_build_inputs: role {role_id} RT64 header outside its declared roots')


_check_roles()


# HEADER CONTRACT (B2, P3b).
#
# One rule set governs every header a maintained guest command resolves. BK declares no authored header root before its
# pinned decomp tree (patches/Makefile: -nostdinc, one decomp include tree, then the RT64 and runtime roots) and keeps
# its supplements beside the sources that include them. Tooie keeps that shape, with the A7 view as the one upstream tree.
#
# 1. One upstream view. The A7 roots come only from patch_headers(). There is no Wiseguy fallback and no per-unit
#    revision choice.
# 2. Declared roots. A command names only AUTHORED_INCLUDE_ROOTS, the A7 roots of HEADER_ROOTS and the runtime roots
#    (RT64_ROOTS, RUNTIME_ROOTS). check_header_roots() refuses any other -I.
# 3. One shadowing rule. A recipe keeps its recorded -I order, because the order is part of its command identity (the
#    receipts record each command). A new recipe lists its authored roots first, then the A7 roots, then the runtime
#    roots. Resolution never depends on that order: a root-relative header path is held by one root of a command only,
#    and an A7 root never shares a path with another root. The exceptions are DECLARED_SHADOWS, authored pairs that no
#    includer reaches by an unqualified name from outside its own directory; the contract test checks every includer.
# 4. Named supplement views. An authored header may declare an A7 function only as an entry of SUPPLEMENT_VIEWS, which
#    names the A7 header that declares it and whether it 'differs' (another type or prototype) or is 'identical'. An
#    identical redeclaration is retired once the object bytes stay identical, and is kept only with a recorded reason.
#    tests/guest_header_contract_test.py refuses any other authored declaration of an A7 function, a listed entry its
#    header no longer declares, and an entry whose comparison with the A7 declaration changed.
# 5. Private layouts (PRIVATE_LAYOUTS) are authored views of original data. They declare no A7 function.
HEADER_SUFFIXES = ('.h', '.inc')
# Every authored directory a maintained guest command may name with -I, root-relative. _GUEST is patches/ itself,
# so the literal 'patches' entry is dropped (first occurrence and order kept; _check_contract_tables needs no repeat).
AUTHORED_INCLUDE_ROOTS = (_CAMERA, _GUEST, _SILO, _MINIMUM_HOST, 'include', 'patches/game', _PRODUCTION,
                          'patches/render_wrapper/guest')
# The authored directories whose headers and sources the contract test reads.
AUTHORED_SOURCE_DIRS = ('patches', 'include')   # _GUEST is patches/ itself (first occurrence kept)
# C++ native test stubs in a guest directory; no guest compile reaches them.
NATIVE_ONLY_HEADERS = (_SILO + '/candidategetter_stub.h',)
# Root-relative header name -> (the authored roots that both hold it, why). The first listed root is not a winner:
# every includer reaches its own sibling or a qualified path, so no command resolves the name through -I order.
DECLARED_SHADOWS = {
    'render_bridge.h': ((_GUEST, _SILO),
                        'the layout-1 view (native src/game/adapters.cpp non-Silo branch; no guest includer) and '
                        'the Silo candidate bridge (layout 5)'),
    'render_abi.h': ((_PRODUCTION, 'patches/game'),
                     'the wrapper guest ABI (adds the wrapper state) and the native-side view of the same constants'),
}


@dataclass(frozen=True)
class ViewDeclaration:
    """One A7-declared function an authored header declares again."""
    name: str
    status: str       # 'differs': the authored prototype is not A7's; 'identical': the same prototype
    a7_header: str    # the view-relative A7 header that declares name
    note: str         # what differs, or why an identical redeclaration is kept


@dataclass(frozen=True)
class SupplementView:
    """An authored header that carries A7-function declarations, and the declarations it carries."""
    purpose: str
    declarations: tuple


def _declarations(status, a7_header, note, *names):
    return tuple(ViewDeclaration(name, status, a7_header, note) for name in names)


_COLOCATED = ('identical to A7, kept: include/core1/mlmtx.h also declares mlMtxGet with MtxF *, which cannot be '
              'included beside the f32[4][4] view')
SUPPLEMENT_VIEWS = {
    'patches/shadow_producer.h': SupplementView(
        purpose='caller views of the original callees of the projected-shadow producer (SHADOW_ORIGINAL_CALL_ABI_01)',
        declarations=(
            ViewDeclaration('mlMtxGet', 'differs', 'include/core1/mlmtx.h',
                            'the producer fills an f32[4][4]; A7 passes the MtxF struct pointer'),
            ViewDeclaration('func_800D674C', 'differs', 'include/core2/1EAF950.h',
                            'returns the model as void *; A7 returns ImageStruct *'),
            ViewDeclaration('func_800DE448', 'differs', 'include/core2/1EB5E70.h',
                            'the fifth word is the model resource as void *; A7 declares s32'),
            ViewDeclaration('func_800DF41C', 'differs', 'include/core2/1EB5E70.h',
                            'takes a pointer argument; A7 declares s32'),
            ViewDeclaration('func_800F53D0', 'differs', 'include/core2/1ECE0B0.h',
                            'takes the owner slot as u32 and returns s32; A7 takes s32 and returns PlayerState *'),
            ViewDeclaration('func_80092B04', 'differs', 'include/core2/1E6B900.h',
                            'takes the player as the raw word s32 and returns void *; A7 takes and returns '
                            'PlayerState *'),
            ViewDeclaration('func_80092BE8', 'differs', 'include/core2/1E6B900.h',
                            'takes the player as the raw word s32; A7 takes PlayerState *'),
            ViewDeclaration('func_800B27E0', 'differs', 'include/core2/1E6B900.h',
                            'takes and returns the model as void *; A7 uses PlayerState *'),
            ViewDeclaration('func_8009BFCC', 'differs', 'include/core2/1E75710.h',
                            'takes the player as the raw word s32; A7 takes PlayerState *'),
            ViewDeclaration('baroll_get', 'differs', 'src/overlays/ba/roll.h',
                            'takes the player as the raw word s32; A7 takes PlayerState *'),
            ViewDeclaration('func_8008CA74', 'differs', 'src/overlays/ba/anim.h',
                            'takes the player as the raw word s32 and returns void *; A7 takes PlayerState * and '
                            'returns s32'),
            *_declarations('identical', 'include/core1/mlmtx.h', _COLOCATED, 'mlMtxRotPitch', 'mlMtxRotRoll',
                           'mlMtxRotYaw'),
        )),
}
# Authored headers that declare original data layouts and no A7 function: path -> what they view.
PRIVATE_LAYOUTS = {
    'patches/types/first_person_state.h': 'first-person aim player-state views',
    'patches/transition_layout.h': 'the gctransitionDll object; it forward-declares the A7 tag struct anctrl_s only',
    'patches/model_layout.h': 'model owner render-context and node views',
    'patches/player_model_layout.h': 'player model resource-tier views',
}


def _check_contract_tables():
    """Pure consistency of the header contract tables; reads no file."""
    if len(set(AUTHORED_INCLUDE_ROOTS)) != len(AUTHORED_INCLUDE_ROOTS):
        raise RuntimeError('guest_build_inputs: authored include roots repeat')
    for name, (roots, reason) in DECLARED_SHADOWS.items():
        if (not name.endswith(HEADER_SUFFIXES) or '/' in name or len(set(roots)) < 2 or not reason
                or not set(roots) <= set(AUTHORED_INCLUDE_ROOTS)):
            raise RuntimeError(f'guest_build_inputs: declared shadow {name} is inconsistent')
    for path, view in SUPPLEMENT_VIEWS.items():
        names = [declaration.name for declaration in view.declarations]
        if (not path.endswith('.h') or path in PRIVATE_LAYOUTS or not view.purpose or not names
                or len(set(names)) != len(names)):
            raise RuntimeError(f'guest_build_inputs: supplement view {path} is inconsistent')
        for declaration in view.declarations:
            if (declaration.status not in ('differs', 'identical') or not declaration.note
                    or not declaration.a7_header.startswith(_VIEW_PREFIXES)):
                raise RuntimeError(f'guest_build_inputs: supplement view {path} entry {declaration.name} is inconsistent')
    for path, note in PRIVATE_LAYOUTS.items():
        if not path.endswith('.h') or not note:
            raise RuntimeError(f'guest_build_inputs: private layout {path} is inconsistent')


_check_contract_tables()


def _include_root_catalogue(root, headers):
    """Every declared -I directory of the contract: resolved Path -> (tier, label)."""
    catalogue = {}
    for relative in AUTHORED_INCLUDE_ROOTS:
        catalogue[(root / relative).resolve()] = ('authored', relative)
    for name, _ in HEADER_ROOTS:
        catalogue[getattr(headers, name).resolve()] = ('a7', name)
    for name, relative in (*RT64_ROOTS, *RUNTIME_ROOTS):
        catalogue[(root / relative).resolve()] = ('runtime', name)
    return catalogue


def _header_paths(directory):
    """The root-relative header paths a directory offers to #include (links are not followed)."""
    found = set()
    for current, _, names in os.walk(directory):
        for name in names:
            if name.endswith(HEADER_SUFFIXES):
                found.add((Path(current) / name).relative_to(directory).as_posix())
    return found


def _undeclared_shadows(catalogue, directories, listings):
    """The header paths held by more than one of a command's roots, minus DECLARED_SHADOWS: [(path, owners)]."""
    held = {}
    for directory in directories:
        tier, label = catalogue[directory]
        if directory not in listings:
            listings[directory] = _header_paths(directory)
        for relative in listings[directory]:
            held.setdefault(relative, []).append((tier, label))
    problems = []
    for relative, owners in sorted(held.items()):
        if len(owners) < 2:
            continue
        declared = DECLARED_SHADOWS.get(relative)
        if (declared is None or any(tier != 'authored' for tier, _ in owners)
                or not {label for _, label in owners} <= set(declared[0])):
            problems.append((relative, owners))
    return problems


def check_header_roots(root, rows, headers, converted=None):
    """Refuse a row whose -I roots are not declared by the header contract or share a header path outside the declared
    shadows. rows are CompileRow objects (any object with .unit.id and .argv); headers are the verified PatchHeaders.

    The roots are read from each row's own argv, so a recipe keeps its recorded order; only the set matters."""
    root = Path(root).resolve()
    converted = {} if converted is None else converted
    catalogue = _include_root_catalogue(root, headers)
    listings = {}
    for row in rows:
        directories = []
        for argument in (str(arg) for arg in row.argv):
            if not argument.startswith('-I'):
                continue
            directory = _host_path(argument[2:], converted)
            if directory not in catalogue:
                raise GuestInputError(f'{row.unit.id}: include root {argument[2:]} is not a declared header root '
                                      '(AUTHORED_INCLUDE_ROOTS, the A7 roots, RT64_ROOTS or RUNTIME_ROOTS)')
            if directory not in directories:
                directories.append(directory)
        problems = _undeclared_shadows(catalogue, directories, listings)
        if problems:
            relative, owners = problems[0]
            raise GuestInputError(f'{row.unit.id}: header {relative} is held by more than one include root '
                                  f'{[tier + ":" + label for tier, label in owners]}; only DECLARED_SHADOWS may '
                                  f'share a path ({len(problems)} undeclared)')


# B2 compile producer. produce_compiles() runs an owned row's command only when its compiler object and dependency
# file are not this producer's current success. The record beside the depfile is cache state for that freshness alone.
# It is never an acceptance pin or a provenance receipt, and it says nothing about link objects, images or codegen.
COMPILE_RECORD_SCHEMA = 'guest-compile-success/1'
_DRIVE_PATH = re.compile(r'[A-Za-z]:[\\/]')
_MAKE_BREAKS = ('', ' ', '\t', '\n')


def read_depfile(depfile, target):
    """The prerequisites of the one rule 'target: ...' of a compiler Make dependency file, in order, unconverted.

    This reads clang's Make output, not general Make. A backslash before a line end continues the line. A run of
    2n+1 backslashes before a space, tab or colon is n backslashes and that character; a run of 2n is n backslashes
    and then a separator. Before '#' every backslash but the last is literal. $$ is $. A one-letter word followed by
    a colon and more path is a Windows drive. Any other backslash is literal, as in Windows paths. A comment,
    variable, second rule, order-only prerequisite, other colon, other target or empty rule fails."""
    depfile = Path(depfile)
    text = depfile.read_text(encoding='utf-8').replace('\r\n', '\n')
    lines = [[]]  # the words of each logical line; None is the rule colon
    word = []

    def finish_word():
        finished = ''.join(word)
        word.clear()
        if finished:
            lines[-1].append(finished)

    position, size = 0, len(text)
    while position < size:
        char = text[position]
        if char == '\\':
            end = position
            while end < size and text[end] == '\\':
                end += 1
            count = end - position
            following = text[end] if end < size else ''
            if following == '\n':
                if count != 1:
                    raise GuestInputError(f'{depfile}: {count} backslashes before a line end are not a continuation')
                finish_word()
                position = end + 1
            elif following == '#':
                word.append('\\' * (count - 1) + '#')
                position = end + 1
            elif following in (' ', '\t', ':'):
                word.append('\\' * (count // 2))
                if count % 2:
                    word.append(following)
                    position = end + 1
                else:
                    position = end
            else:
                word.append('\\' * count)
                position = end
        elif char == '$':
            if text[position + 1:position + 2] != '$':
                raise GuestInputError(f'{depfile}: a Make variable reference is not supported')
            word.append('$')
            position += 2
        elif char == '#':
            raise GuestInputError(f'{depfile}: a Make comment is not supported')
        elif char == '\n':
            finish_word()
            lines.append([])
            position += 1
        elif char in ' \t':
            finish_word()
            position += 1
        elif char == ':':
            following = text[position + 1:position + 2]
            current = ''.join(word)
            if len(current) == 1 and current.isascii() and current.isalpha() and following not in _MAKE_BREAKS:
                word.append(':')  # a Windows drive
            elif following in _MAKE_BREAKS:
                finish_word()
                lines[-1].append(None)
            else:
                raise GuestInputError(f'{depfile}: a colon after {current!r} is not supported')
            position += 1
        else:
            word.append(char)
            position += 1
    finish_word()
    rules = [line for line in lines if line]
    if len(rules) != 1:
        raise GuestInputError(f'{depfile}: expected one dependency rule, found {len(rules)}')
    rule = rules[0]
    prerequisites = rule[2:]
    if rule[:2] != [target, None] or not prerequisites:
        raise GuestInputError(f'{depfile}: expected the one rule {target!r}: with prerequisites')
    if None in prerequisites or '|' in prerequisites:
        raise GuestInputError(f'{depfile}: a second rule colon or an order-only prerequisite is not supported')
    return tuple(prerequisites)


def _host_path(token, converted):
    """The host Path of a compiler-native dependency path; under WSL a Windows path is converted by wslpath."""
    if os.name == 'nt':
        path = Path(token)
        if not path.is_absolute():
            raise GuestInputError(f'dependency path is not absolute: {token!r}')
        return path.resolve()
    if token not in converted:
        if _DRIVE_PATH.match(token) or token.startswith('\\\\'):
            host = subprocess.check_output(['wslpath', '-u', token], text=True).rstrip('\n')
        elif token.startswith('/'):
            host = token
        else:
            raise GuestInputError(f'dependency path is not absolute: {token!r}')
        converted[token] = Path(host).resolve()
    return converted[token]


def _content_hash(path, hashes):
    """sha256 of an input, hashed once per call while its size and modification time are unchanged."""
    status = path.stat()
    key = (status.st_mtime_ns, status.st_size)
    known = hashes.get(path)
    if known is None or known[0] != key:
        known = (key, sha256(path))
        hashes[path] = known
    return known[1]


def _file_identity(path):
    """The modification time, size and inode of a compiler product, or None when it is absent."""
    try:
        status = path.stat()
    except FileNotFoundError:
        return None
    return (status.st_mtime_ns, status.st_size, status.st_ino)


def _compile_record(row):
    """The producer's success record of row, beside its dependency file."""
    return row.depfile.with_name(row.depfile.name + '.success.json')


def compiled_prerequisites(root, row):
    """S2: row's depfile prerequisites as host Paths, from the success record produce_compiles published for exactly this
    command, object and depfile (call it after produce_compiles). The record's tokens must equal the current depfile; a
    stale or foreign record refuses. Read-only: it compiles nothing and never relearns a path."""
    argv = [str(arg) for arg in row.argv]
    try:
        record = json.loads(_compile_record(row).read_text(encoding='utf-8'))
    except (FileNotFoundError, ValueError) as error:
        raise GuestInputError(f'{row.unit.id}: no compile success record beside {row.depfile}') from error
    if (not isinstance(record, dict) or any(record.get(name) != value for name, value in _record_fields(root, row, argv).items())
            or record.get('object_sha256') != sha256(row.object) or record.get('depfile_sha256') != sha256(row.depfile)):
        raise GuestInputError(f'{row.unit.id}: the compile success record is not this command, object and depfile')
    pairs = record.get('dependencies')
    target = argv[argv.index('-MT') + 1]
    if (not isinstance(pairs, list) or not all(isinstance(pair, list) and len(pair) == 2 for pair in pairs)
            or [token for token, _ in pairs] != list(read_depfile(row.depfile, target))):
        raise GuestInputError(f'{row.unit.id}: the success record does not list the current depfile prerequisites')
    return tuple(dict.fromkeys(Path(host).resolve() for _, host in pairs))


def _check_owned_row(row):
    """Fail unless row is a CompileRow of a unit this module declares, carrying its dependency-output options."""
    if not isinstance(row, CompileRow):
        raise GuestInputError(f'{row!r}: produce_compiles accepts only CompileRow objects of {OWNER}')
    unit = row.unit
    if unit.stage:
        declared = _role(unit.id)
    elif unit.profile:
        declared = camera_role(unit.id)
    else:
        declared = UNITS.get(unit.id)
    if declared != unit:
        raise GuestInputError(f'{unit.id}: not a unit declared by {OWNER}')
    argv = [str(arg) for arg in row.argv]
    if row.depfile is None or argv.count('-MT') != 1 or argv[-1] == '-MT' or '-MF' not in argv:
        raise GuestInputError(f'{unit.id}: the compile row lacks its dependency-output options')


def _required_inputs(root, row, argv, provenance_files):
    """row's inputs that must exist: source, declared inputs, Honey template, compiler and owner provenance."""
    compiler = Path(argv[0])
    if not compiler.is_absolute():
        compiler = root / compiler
    required = [row.source.resolve()]
    required.extend(Path(path).resolve() for path in row.inputs)
    if row.template is not None:
        required.append(row.template.resolve())
    required.append(compiler.resolve())
    required.extend(provenance_files)
    return list(dict.fromkeys(required))


def _record_fields(root, row, argv):
    """The identity a success record must match: unit, root, exact command, log, object and depfile paths."""
    return dict(schema=COMPILE_RECORD_SCHEMA, unit=row.unit.id, root=str(root), argv=argv, log=row.log,
                object=str(row.object), depfile=str(row.depfile))


def _recorded_success(root, row, argv, target, required, hashes):
    """row's recorded host prerequisites when its record is this producer's current success, else None (a miss)."""
    try:
        record = json.loads(_compile_record(row).read_text(encoding='utf-8'))
    except (FileNotFoundError, ValueError):
        return None
    if not isinstance(record, dict):
        return None
    if any(record.get(name) != value for name, value in _record_fields(root, row, argv).items()):
        return None
    if not row.object.is_file() or not row.depfile.is_file():
        return None
    if sha256(row.object) != record.get('object_sha256') or sha256(row.depfile) != record.get('depfile_sha256'):
        return None
    pairs = record.get('dependencies')
    if not isinstance(pairs, list):
        return None
    for pair in pairs:
        if not isinstance(pair, list) or len(pair) != 2 or not all(isinstance(part, str) for part in pair):
            return None
    hosts = tuple(dict.fromkeys(Path(host) for _, host in pairs))
    paths = list(dict.fromkeys([*hosts, *required]))
    # A vanished prerequisite is a miss for the compiler to redo; it is never pruned into a hit.
    if any(not path.is_file() for path in paths):
        return None
    if {str(path): _content_hash(path, hashes) for path in paths} != record.get('inputs'):
        return None
    if list(read_depfile(row.depfile, target)) != [native for native, _ in pairs]:
        return None
    return hosts


def _compile(root, row, run, argv, target, source, required, hashes, converted):
    """Run row's command once, check its products and prerequisites, then publish its success record."""
    record_path = _compile_record(row)
    # Retire the old success first, so a failed or incomplete compile never leaves a cache hit.
    record_path.unlink(missing_ok=True)
    before = {path: _file_identity(path) for path in (row.object, row.depfile)}
    declared = {str(path): _content_hash(path, hashes) for path in required}
    run(list(row.argv), row.log)
    for path, identity in before.items():
        if not path.is_file():
            raise GuestInputError(f'{row.unit.id}: the compile wrote no {path}')
        if identity is not None and _file_identity(path) == identity:
            raise GuestInputError(f'{row.unit.id}: the compile did not rewrite {path}')
    natives = read_depfile(row.depfile, target)
    pairs = [(token, _host_path(token, converted)) for token in natives]
    hosts = tuple(dict.fromkeys(path for _, path in pairs))
    if source not in hosts:
        raise GuestInputError(f'{row.depfile}: does not list the compiled source {source}')
    absent = [str(path) for path in hosts if not path.is_file()]
    if absent:
        raise GuestInputError(f'{row.depfile}: lists prerequisites that are absent: {absent}')
    if {str(path): _content_hash(path, hashes) for path in required} != declared:
        raise GuestInputError(f'{row.unit.id}: declared compile inputs changed during the compile')
    inputs = {str(path): _content_hash(path, hashes) for path in dict.fromkeys([*hosts, *required])}
    record = _record_fields(root, row, argv)
    record['object_sha256'] = sha256(row.object)
    record['depfile_sha256'] = sha256(row.depfile)
    record['dependencies'] = [[token, str(path)] for token, path in pairs]
    record['inputs'] = inputs
    temporary = record_path.with_name(record_path.name + '.tmp')
    temporary.write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    os.replace(temporary, record_path)
    return hosts


def _produce_compile(root, row, run, provenance_files, hashes, converted):
    """One row's result: compile it unless it is this producer's current success."""
    argv = [str(arg) for arg in row.argv]
    target = argv[argv.index('-MT') + 1]
    source = row.source.resolve()
    required = _required_inputs(root, row, argv, provenance_files)
    absent = [str(path) for path in required if not path.is_file()]
    if absent:
        raise GuestInputError(f'{row.unit.id}: required compile inputs are missing: {absent}')
    if row.template is not None and _content_hash(row.template.resolve(), hashes) != _content_hash(source, hashes):
        raise GuestInputError(f'{row.unit.id}: staged source {source} differs from its template {row.template}; '
                              'the caller copies the template before producing')
    hosts = _recorded_success(root, row, argv, target, required, hashes)
    compiled = hosts is None
    if compiled:
        hosts = _compile(root, row, run, argv, target, source, required, hashes, converted)
    dependencies = list(dict.fromkeys([*hosts, *required]))
    if row.template is not None:
        # The staged copy is the caller's product; the template listed above is the consumed input.
        dependencies.remove(source)
    return {'compiled': compiled, 'dependencies': tuple(dependencies)}


def produce_compiles(root, rows, run):
    """Compile, in order, each owned row whose compiler object and dependency file are not this producer's current
    success, and return one {'compiled': bool, 'dependencies': tuple} per row.

    rows are CompileRow objects of this module's units and roles; run is the caller's command callback, called once
    per compiled row as run(list(row.argv), row.log). The declared A7 header view is verified on every call, a cache
    hit included, and so is the header contract's root rule (check_header_roots) for every row before any compile.
    A row is a hit only when its record beside row.depfile binds the same unit, root, argv, log, object
    and depfile bytes, and the current bytes of every input below. Any other row compiles: its record is retired
    before the command runs and republished only after the object, the depfile and its prerequisites check out.
    dependencies are host Paths in order: the depfile's prerequisites, then the declared inputs, the Honey template,
    the compiler and this owner's provenance files; a staged Honey copy is represented by its template. Only
    row.object and row.depfile freshness is owned here. Link objects (model_nodes.o), links, codegen, images and every
    object/ABI/semantic validation stay with the caller."""
    root = Path(root).resolve()
    rows = tuple(rows)
    headers = patch_headers(root)
    provenance_files = tuple(Path(path).resolve() for path in provenance_paths(root))
    products = set()
    for row in rows:
        _check_owned_row(row)
        for path in (row.object, row.depfile):
            product = Path(path).resolve()
            if product in products:
                raise GuestInputError(f'{row.unit.id}: {product} is written by two rows of one call')
            products.add(product)
    converted = {}
    check_header_roots(root, rows, headers, converted)
    hashes = {}
    results = []
    for row in rows:
        results.append(_produce_compile(root, row, run, provenance_files, hashes, converted))
    return tuple(results)
