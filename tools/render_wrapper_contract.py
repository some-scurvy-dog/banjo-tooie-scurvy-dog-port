"""Finite contract of the qualified eight-object rendering replacement image.

Shared by the canonical preparer and strict verifier. Original reference rows
are normalized identities, not original instructions or a runtime registry.
The object stems, sources, link order and public definition membership are the
canonical and ordinary compile roles of baseline.guest_build_inputs; this module keeps each
object's imports and the original, native, storage and literal contracts.
"""
from types import MappingProxyType
from typing import NamedTuple
from baseline.guest_build_inputs import (CANONICAL_ROLES, HEADER_VIEW_MANIFEST, LOCK, ORDINARY_CAMERA_ANALOG_ROLE,
                                         ORDINARY_CUTSCENE_ROLE, ORDINARY_ROLES, OWNER, ROLES)

CALLEES = ('heap_resize_block', 'func_8001B864', 'heap_alloc',
           'aligned8_memcpy', 'func_8001BD30', 'heap_free')
HEAP_DATA = {'D_8003F750': 0x8003F750}
INITIALIZE_DATA = {
    'boot___osFinalrom': 0x80006F50, 'boot_osClockRate': 0x80004250,
    'boot_osViClock': 0x80004258, 'boot___Dom1SpeedParam': 0x80006F60,
    'boot___Dom2SpeedParam': 0x80006FD8, 'boot___osExceptionPreamble': 0x80001C90,
    '__osFinalrom': 0x8007EAD0, 'osClockRate': 0x80041390,
    'osViClock': 0x80041398, '__Dom1SpeedParam': 0x8007EAE0,
    '__Dom2SpeedParam': 0x8007EB58, '__osExceptionPreamble': 0x80031FE0,
    'osTvType': 0x80000300, 'osResetType': 0x8000030C, 'osAppNMIBuffer': 0x8000031C}


class OriginalSection(NamedTuple):
    """One original ELF section a replacement restores into: its selected-config ROM, RAM base and extent, and
    its original ELF section index (an ELF identity check only, never a runtime section-table index)."""
    rom: int
    base: int
    size: int
    elf_index: int


class OriginalProvider(NamedTuple):
    """The original function one whole replacement provider restores."""
    symbol: str   # original ELF name; only the core1 alias tooie_core1_osInitialize differs (osInitialize)
    section: str  # its ORIGINAL_SECTIONS key, the original ELF section name
    address: int
    size: int     # original function size in bytes

    @property
    def offset(self):
        return self.address - ORIGINAL_SECTIONS[self.section].base

    @property
    def identity(self):
        """The selected-config (vram, size) identity of the replacement."""
        return (self.address, self.size)


# F26 ordinary cutscene original identities, from Root's normalized ELF facts (work/ELF_FACTS_CUTSCENE_ROOT.json; the
# outer and release original ELFs are identical, 331fe747...373f): .glcutDll is ELF section 2778 at ROM 34743952,
# VRAM 0x80800000, 2048 bytes; the replaced func_80800018_glcutDll is a 792-byte STT_FUNC GLOBAL in it and its only
# selected function row.
CUTSCENE_GLCUT_SECTION = OriginalSection(rom=34743952, base=0x80800000, size=2048, elf_index=2778)
CUTSCENE_PROVIDER = 'func_80800018_glcutDll'
CUTSCENE_PROVIDER_BYTES = 792
# Root's normalized original sections of every provider. The four overlays share RAM base 0x80800000; only their
# ROM (and ELF section) distinguishes them.
ORIGINAL_SECTIONS = {
    '.boot': OriginalSection(rom=4096, base=0x80000400, size=16608, elf_index=3),
    '.core1': OriginalSection(rom=31628128, base=0x80012030, size=201552, elf_index=13),
    '.core2': OriginalSection(rom=31829680, base=0x800815C0, size=676208, elf_index=16),
    '.babackpack': OriginalSection(rom=32874352, base=0x80800000, size=1904, elf_index=456),
    '.baeggcursor': OriginalSection(rom=32907248, base=0x80800000, size=1696, elf_index=512),
    '.scinfobar': OriginalSection(rom=35065840, base=0x80800000, size=3520, elf_index=3338),
    '.glcutDll': CUTSCENE_GLCUT_SECTION,
}
# Every whole replacement provider of either bundle and the original it restores. Bundle membership comes from the
# compile roles below, never from this table.
ORIGINAL_PROVIDERS = {
    'heap_realloc': OriginalProvider('heap_realloc', '.core1', 0x8001B208, 384),
    'boot_osInitialize': OriginalProvider('boot_osInitialize', '.boot', 0x800016F0, 680),
    'tooie_core1_osInitialize': OriginalProvider('osInitialize', '.core1', 0x8002D7B0, 680),
    'func_80015D14': OriginalProvider('func_80015D14', '.core1', 0x80015D14, 76),
    'func_8001A324': OriginalProvider('func_8001A324', '.core1', 0x8001A324, 124),
    'func_8001A3A0': OriginalProvider('func_8001A3A0', '.core1', 0x8001A3A0, 160),
    'func_800A7840': OriginalProvider('func_800A7840', '.core2', 0x800A7840, 220),
    'func_800DE448': OriginalProvider('func_800DE448', '.core2', 0x800DE448, 80),
    'func_800E42F0': OriginalProvider('func_800E42F0', '.core2', 0x800E42F0, 332),
    'func_800EBED4': OriginalProvider('func_800EBED4', '.core2', 0x800EBED4, 184),
    'func_800F3880': OriginalProvider('func_800F3880', '.core2', 0x800F3880, 40),
    'func_800F482C': OriginalProvider('func_800F482C', '.core2', 0x800F482C, 144),
    'func_800F759C': OriginalProvider('func_800F759C', '.core2', 0x800F759C, 132),
    'func_800FA508': OriginalProvider('func_800FA508', '.core2', 0x800FA508, 256),
    'func_80101970': OriginalProvider('func_80101970', '.core2', 0x80101970, 224),
    'func_8010A79C': OriginalProvider('func_8010A79C', '.core2', 0x8010A79C, 100),
    'babackpack_entrypoint_3': OriginalProvider('babackpack_entrypoint_3', '.babackpack', 0x80800320, 276),
    'baeggcursor_entrypoint_1': OriginalProvider('baeggcursor_entrypoint_1', '.baeggcursor', 0x8080001C, 244),
    'scinfobar_entrypoint_24': OriginalProvider('scinfobar_entrypoint_24', '.scinfobar', 0x80800764, 332),
    # Ordinary-only music owner: original sizes, never the compiled replacement extents.
    'func_80017404': OriginalProvider('func_80017404', '.core1', 0x80017404, 188),
    'func_800FB968': OriginalProvider('func_800FB968', '.core2', 0x800FB968, 1376),
    # Ordinary-only F25 camera owner: Root's genuine original row (core2, 256 bytes), never the compiled extent.
    'func_800A4878': OriginalProvider('func_800A4878', '.core2', 0x800A4878, 256),
    # Ordinary-only F26 cutscene owner: Root's original row (.glcutDll, 792 bytes), never the compiled extent.
    CUTSCENE_PROVIDER: OriginalProvider(CUTSCENE_PROVIDER, '.glcutDll', 0x80800018, CUTSCENE_PROVIDER_BYTES),
}
if any(not 0 <= original.offset <= ORIGINAL_SECTIONS[original.section].size - original.size
       for original in ORIGINAL_PROVIDERS.values()):
    raise RuntimeError('render_wrapper_contract: an original provider lies outside its original section')
RENDER_STORAGE = {'.tooie_gfx_buffers': ('tooie_gfx_pools', 112016, 8),
                  '.tooie_family_birth_state': ('tooie_family_birth_state', 1168, 4)}
NATIVE_IMPORT = {'tooie_get_construction_model_policy': 0x8F000000}
# The E42F0 raw-query owner's native HUD queries. 0x8F000004, the retired half-width query, stays unassigned.
HUD_IMPORT = {'tooie_get_hud_proportions': 0x8F00006C, 'tooie_get_hud_widescreen_enabled': 0x8F000070,
              'tooie_get_hud_aspect_bits': 0x8F000074}
HUD_DATA = {'widescreen_enabled': 0x800799B8, 'D_8012D554': 0x8012D554}
HUD_CALLEES = ('guOrtho', 'guMtxIdent', *HUD_IMPORT)
HUD_LITERALS = bytes.fromhex('44180000444a8000c4180000c44a8000')
HUD_LINKED_LITERALS = bytes.fromhex('44180000c44a8000c4180000444a8000')
GRAPHICS_DATA = {name: int(name[2:], 16) for name in (
    'D_8007BCD0', 'D_8007BCD8', 'D_8007BCE0', 'D_8007BCE8', 'D_8007BEDA',
    'D_80127634', 'D_80127658', 'D_80127650', 'D_801255F4')}
FAMILY_DATA = {name: int(name[2:], 16) for name in (
    'D_80132ED0', 'D_80135450', 'D_8007BCD0', 'D_8007BCE8', 'D_8007BEDA')}
GRAPHICS_CALLEES = ('heap_alloc', 'heap_free', 'func_8001A570', 'func_800A9800',
    'func_8001A63C', 'func_8001A4B8', 'func_80014F58', 'func_8001BD50',
    'func_800A73F4', 'func_80015410', 'func_800A7FD4', 'func_800E82EC',
    'func_8001A270', 'func_80015878', 'func_800E4628', *NATIVE_IMPORT)
FAMILY_CALLEES = ('_bzero', 'func_800EBD78', 'func_800EC854', 'func_800EBB50',
    'func_800EBE74', 'func_80100368', 'func_800A7180', 'func_800A89F8', 'func_800EB854')

# Canonical native imports: the eight rendering queries, then the E42F0 raw HUD queries. 0x8F000004, the retired
# HUD half-width query, is never reassigned.
NATIVE_IMPORTS = {
    "tooie_get_construction_model_policy": 0x8F000000,
    "tooie_get_submitted_render_tuple": 0x8F000008,
    "tooie_wrapper_attachment_begin": 0x8F00000C,
    "tooie_wrapper_attachment_end": 0x8F000010,
    "tooie_wrapper_source_span_begin": 0x8F000014,
    "tooie_wrapper_source_span_end": 0x8F000018,
    "tooie_get_scene_tuple32": 0x8F00001C,
    "tooie_get_latched_widescreen_settings": 0x8F000020,
    **HUD_IMPORT
}
# Row[0] is the address, in hex to match the D_/func_ names; row[1] and row[2] are not read in this module.
ORIGINAL_REFERENCES = {
    "D_8003F750": [0x8003F750, 0, 1],
    "D_80041710": [0x80041710, 0, 0],
    "D_8007BCD0": [0x8007BCD0, 0, 0],
    "D_8007BCD8": [0x8007BCD8, 0, 0],
    "D_8007BCE0": [0x8007BCE0, 0, 0],
    "D_8007BCE8": [0x8007BCE8, 0, 0],
    "D_8007BCF0": [0x8007BCF0, 0, 0],
    "D_8007BEDA": [0x8007BEDA, 0, 0],
    "D_8007BF00": [0x8007BF00, 0, 1],
    "D_8007E990": [0x8007E990, 0, 1],
    "D_80123198": [0x80123198, 0, 0],
    "D_80123418": [0x80123418, 0, 1],
    "D_80123428": [0x80123428, 0, 1],
    "D_801255F4": [0x801255F4, 0, 0],
    "D_8012762C": [0x8012762C, 0, 1],
    "D_80127634": [0x80127634, 0, 0],
    "D_80127650": [0x80127650, 0, 1],
    "D_80127658": [0x80127658, 0, 1],
    "D_80127760": [0x80127760, 0, 0],
    "D_8012B3F1": [0x8012B3F1, 0, 0],
    "D_8012B3F2": [0x8012B3F2, 0, 0],
    "D_8012C824": [0x8012C824, 0, 1],
    "D_8012C838": [0x8012C838, 0, 0],
    "D_8012C83C": [0x8012C83C, 0, 0],
    "D_8012C840": [0x8012C840, 0, 0],
    "D_8012C844": [0x8012C844, 0, 0],
    "D_8012C848": [0x8012C848, 0, 0],
    "D_8012C948": [0x8012C948, 0, 0],
    "D_8012C9A8": [0x8012C9A8, 0, 0],
    "D_8012C9B0": [0x8012C9B0, 0, 0],
    "D_8012CA28": [0x8012CA28, 0, 0],
    "D_8012CEC4": [0x8012CEC4, 0, 0],
    "D_8012CF8C": [0x8012CF8C, 0, 0],
    "D_8012D554": [0x8012D554, 0, 1],
    "D_8012D5E0": [0x8012D5E0, 0, 1],
    "D_80132ED0": [0x80132ED0, 0, 0],
    "D_80135450": [0x80135450, 0, 0],
    "D_80135490": [0x80135490, 0, 1],
    "D_801354B0": [0x801354B0, 0, 0],
    "D_801354D9": [0x801354D9, 0, 0],
    "__Dom1SpeedParam": [0x8007EAE0, 116, 1],
    "__Dom2SpeedParam": [0x8007EB58, 116, 1],
    "__osExceptionPreamble": [0x80031FE0, 16, 2],
    "__osFinalrom": [0x8007EAD0, 4, 1],
    "_bzero": [0x8002D6E0, 156, 2],
    "aligned8_memcpy": [0x80019E70, 40, 2],
    "baanim_getTimer": [0x8008CAC8, 36, 2],
    "babackpack_entrypoint_1": [0x808000E0, 60, 2],
    "boot___Dom1SpeedParam": [0x80006F60, 116, 1],
    "boot___Dom2SpeedParam": [0x80006FD8, 116, 1],
    "boot___osExceptionPreamble": [0x80001C90, 16, 2],
    "boot___osFinalrom": [0x80006F50, 4, 1],
    "boot___osSetFpcCsr": [0x80001BD0, 16, 2],
    "boot_osClockRate": [0x80004250, 8, 1],
    "boot_osViClock": [0x80004258, 4, 1],
    "func_80014F58": [0x80014F58, 12, 2],
    "func_80015410": [0x80015410, 32, 2],
    "func_80015878": [0x80015878, 108, 2],
    "func_8001A270": [0x8001A270, 32, 2],
    "func_8001A4B8": [0x8001A4B8, 184, 2],
    "func_8001A570": [0x8001A570, 8, 2],
    "func_8001A63C": [0x8001A63C, 132, 2],
    "func_8001B864": [0x8001B864, 12, 2],
    "func_8001BD30": [0x8001BD30, 32, 2],
    "func_8001BD50": [0x8001BD50, 92, 2],
    "func_8008B10C": [0x8008B10C, 40, 2],
    "func_8008B304": [0x8008B304, 32, 2],
    "func_8008B4D4": [0x8008B4D4, 32, 2],
    "func_8008CA74": [0x8008CA74, 36, 2],
    "func_80098E64": [0x80098E64, 824, 2],
    "func_800A0714": [0x800A0714, 1292, 2],
    "func_800A3274": [0x800A3274, 12, 2],
    "func_800A7180": [0x800A7180, 12, 2],
    "func_800A73F4": [0x800A73F4, 400, 2],
    "func_800A7FD4": [0x800A7FD4, 404, 2],
    "func_800A89F8": [0x800A89F8, 12, 2],
    "func_800A91F4": [0x800A91F4, 180, 2],
    "func_800A9800": [0x800A9800, 40, 2],
    "func_800DE498": [0x800DE498, 3724, 2],
    "func_800DF41C": [0x800DF41C, 12, 2],
    "func_800DF720": [0x800DF720, 12, 2],
    "func_800DF738": [0x800DF738, 12, 2],
    "func_800DF818": [0x800DF818, 12, 2],
    "func_800E4628": [0x800E4628, 24, 2],
    "func_800E82EC": [0x800E82EC, 1008, 2],
    "func_800EB854": [0x800EB854, 12, 2],
    "func_800EBB50": [0x800EBB50, 12, 2],
    "func_800EBD78": [0x800EBD78, 172, 2],
    "func_800EBE74": [0x800EBE74, 96, 2],
    "func_800EC854": [0x800EC854, 60, 2],
    "func_800F82C0": [0x800F82C0, 20, 2],
    "func_80100368": [0x80100368, 36, 2],
    "func_80100AC4": [0x80100AC4, 120, 2],
    "func_80101238": [0x80101238, 152, 2],
    "func_8080021C_babackpack": [0x8080021C, 72, 2],
    "guMtxIdent": [0x8002EF3C, 48, 2],
    "guOrtho": [0x8002DE04, 100, 2],
    "heap_alloc": [0x8001ACCC, 32, 2],
    "heap_free": [0x8001B084, 68, 2],
    "heap_resize_block": [0x8001B1C8, 64, 2],
    "osAppNMIBuffer": [0x8000031C, 0, 1],
    "osClockRate": [0x80041390, 8, 1],
    "osGetThreadId": [0x80031BD0, 24, 2],
    "osResetType": [0x8000030C, 0, 1],
    "osTvType": [0x80000300, 0, 1],
    "osViClock": [0x80041398, 4, 1],
    "widescreen_enabled": [0x800799B8, 0, 1]
}
# Each canonical object's original/native/custom imports, by object stem.
OBJECT_IMPORTS = {
    'heap': [
        'D_8003F750', 'aligned8_memcpy', 'func_8001B864', 'func_8001BD30', 'heap_alloc', 'heap_free',
        'heap_resize_block'],
    'initialize': [
        '__Dom1SpeedParam', '__Dom2SpeedParam', '__osExceptionPreamble', '__osFinalrom',
        'boot___Dom1SpeedParam', 'boot___Dom2SpeedParam', 'boot___osExceptionPreamble', 'boot___osFinalrom',
        'boot___osSetFpcCsr', 'boot_osClockRate', 'boot_osViClock', 'osAppNMIBuffer', 'osClockRate',
        'osResetType', 'osTvType', 'osViClock'],
    'hud_projection': [
        'D_8012D554', 'guMtxIdent', 'guOrtho', 'tooie_get_hud_aspect_bits', 'tooie_get_hud_proportions',
        'tooie_get_hud_widescreen_enabled', 'widescreen_enabled'],
    'graphics_buffers': [
        'D_8007BCD0', 'D_8007BCD8', 'D_8007BCE0', 'D_8007BCE8', 'D_8007BEDA', 'D_801255F4', 'D_80127634',
        'D_80127650', 'D_80127658', 'func_80014F58', 'func_80015410', 'func_80015878', 'func_8001A270',
        'func_8001A4B8', 'func_8001A570', 'func_8001A63C', 'func_8001BD50', 'func_800A73F4', 'func_800A7FD4',
        'func_800A9800', 'func_800E4628', 'func_800E82EC', 'heap_alloc', 'heap_free', 'osGetThreadId',
        'tooie_get_construction_model_policy', 'tooie_get_submitted_render_tuple', 'tooie_wrapper_state'],
    'family': [
        'D_8007BCD0', 'D_8007BCE8', 'D_8007BEDA', 'D_80132ED0', 'D_80135450', '_bzero', 'func_800A7180',
        'func_800A89F8', 'func_800EB854', 'func_800EBB50', 'func_800EBD78', 'func_800EBE74', 'func_800EC854',
        'func_80100368', 'tooie_gfx_pools'],
    'model_nodes': [
        'D_8007BCD0', 'D_8007BCD8', 'D_8007BCE8', 'D_8007BCF0', 'D_8007BEDA', 'D_8007BF00', 'D_8007E990',
        'D_80123198', 'D_80123418', 'D_80123428', 'D_8012762C', 'D_80127634', 'D_80127760', 'D_8012B3F1',
        'D_8012B3F2', 'D_8012C824', 'D_8012C838', 'D_8012C83C', 'D_8012C840', 'D_8012C844', 'D_8012C848',
        'D_8012C948', 'D_8012C9A8', 'D_8012C9B0', 'D_8012CA28', 'D_8012CEC4', 'D_8012CF8C', 'D_8012D5E0',
        'D_80135490', 'baanim_getTimer', 'babackpack_entrypoint_1', 'func_8008B10C', 'func_8008B304',
        'func_8008B4D4', 'func_8008CA74', 'func_80098E64', 'func_800A0714', 'func_800A7180', 'func_800A89F8',
        'func_800DE498', 'func_800DF41C', 'func_800DF720', 'func_800DF738', 'func_800DF818', 'func_800EB854',
        'func_80100AC4', 'func_8080021C_babackpack', 'heap_free', 'osGetThreadId', 'tooie_get_scene_tuple32',
        'tooie_get_submitted_render_tuple', 'tooie_gfx_pools', 'tooie_wrapper_attachment_begin',
        'tooie_wrapper_attachment_end', 'tooie_wrapper_source_span_begin', 'tooie_wrapper_source_span_end',
        'tooie_wrapper_state'],
    'player_release': [
        'D_80135490', 'D_801354B0', 'D_801354D9', 'func_800A3274', 'func_800A91F4', 'func_800F3880',
        'func_800F82C0', 'func_80101238', 'tooie_wrapper_state'],
    'native_aspect_projection': [
        'D_80041710', 'tooie_get_latched_widescreen_settings', 'widescreen_enabled'],
}
_CANONICAL_UNITS = tuple(ROLES[role_id] for role_id in CANONICAL_ROLES)
if {unit.stem for unit in _CANONICAL_UNITS} != set(OBJECT_IMPORTS):
    raise RuntimeError('render_wrapper_contract: canonical compile roles differ from the object import rows')
# Stem, link order and functions are the canonical roles' declared stems and public definitions.
OBJECT_CONTRACTS = [
    {'stem': unit.stem, 'functions': list(unit.public_definitions), 'imports': OBJECT_IMPORTS[unit.stem]}
    for unit in _CANONICAL_UNITS]
if any(name not in ORIGINAL_PROVIDERS for row in OBJECT_CONTRACTS for name in row['functions']):
    raise RuntimeError('render_wrapper_contract: a canonical role definition has no original provider row')
# Canonical replacement identities: each canonical role definition's original provider (vram, size).
REPLACEMENTS = {name: ORIGINAL_PROVIDERS[name].identity for row in OBJECT_CONTRACTS for name in row['functions']}
# Read-only view of the canonical roles' sources, for the strict verifier and PATCH_INPUTS only.
SOURCES = MappingProxyType({unit.stem: unit.source for unit in _CANONICAL_UNITS})
CUSTOM_DATA = {'tooie_gfx_pools', 'tooie_family_birth_state', 'tooie_wrapper_state',
               'tooie_ordinary_jukebox_tracks', 'tooie_ordinary_music_applied_generation'}
PATCH_INPUTS = (
    *SOURCES.values(), 'patches/game/heap.ld',
    'tools/prepare_heap_patch.py', 'tools/render_wrapper_contract.py',
    'tools/render_wrapper_validator.py', 'tools/verify_render_wrapper_image.py',
    'tools/codegen_provenance.py',
    # The canonical compile-role owner, its dependency lock and its bound header view manifest.
    OWNER, LOCK, HEADER_VIEW_MANIFEST,
    'deps/LLVM-19.1.3-Windows-X64/bin/clang.exe',
    'deps/LLVM-19.1.3-Windows-X64/bin/ld.lld.exe',
    'deps/LLVM-19.1.3-Windows-X64/bin/llvm-objcopy.exe',
)
# Canonical linked literal sections; .tooie_hud_literals8 holds the E42F0 owner's own .rodata.cst8 pool.
LITERAL_SECTIONS = ('.tooie_hud_literals', '.tooie_wrapper_literals', '.tooie_aspect_literals', '.tooie_hud_literals8')
ORIGINAL_ELF_SHA256 = '331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f'

# Ordinary-only whole actor-distance owner (F20). The canonical eight-object
# image above stays exact for its preparer, verifier and --player-inputs; only
# full ordinary generation and its replay select this bundle. Original rows are
# Root's normalized ELF measurements. 0x8F000064 is Root's reserved ordinary
# import; 0x8F000024 is the baseline presentation_settings slot and is refused.
CANONICAL_BUNDLE = 'canonical'
# The ordinary bundle keeps its F20 name; since F23 it also selects the HUD counter and egg cursor owners.
ORDINARY_ACTOR_BUNDLE = 'ordinary_actor_distance'
ACTOR_DISTANCE_IMPORT = {'tooie_get_latched_actor_distance': 0x8F000064}
ACTOR_DISTANCE_REFERENCES = {
    'func_80101970': [0x80101970, 224, 2],
    'func_80100368': [0x80100368, 36, 2],
    'func_800DF440': [0x800DF440, 36, 2],
    'func_800DF428': [0x800DF428, 24, 2],
    'func_800DF470': [0x800DF470, 12, 2],
    'func_800D2F20': [0x800D2F20, 36, 2],
    'func_800EA068': [0x800EA068, 40, 2],
}
# Each ordinary-only object's original/native imports, by object stem. Stems, link order (after the canonical eight),
# sources and public definitions are the ordinary compile roles of baseline.guest_build_inputs. Since F23 hud_counters
# owns func_800FA508 and the .scinfobar provider scinfobar_entrypoint_24, and egg_cursor owns the .baeggcursor provider
# baeggcursor_entrypoint_1; the original core2 _scinfobar/_baeggcursor wrappers are not replacements and
# _scinfobar_entrypoint_24 stays an import.
# O15 ordinary session reader: one patch-only operation that reads original data and calls nothing.
# It answers the cheats tick (player file), the Save Progress pause tick (admission) and the model draw end (shared
# camera game state), and since O15b the chnests nest-body producer hook (cached child radius) and the
# Practice ticks (admission). Its byte rows are the canonical model_nodes rows, reused exactly; its one word row
# is its own measured reference row (checked below). Its stem,
# source, link position and definition are its ordinary compile role in baseline.guest_build_inputs.
SESSION_STEM = 'ordinary_session'
SESSION_SOURCE = 'patches/game/ordinary_session.c'
SESSION_OPERATION = 'tooie_ordinary_session_operate'
SESSION_BYTE_DATA = ('D_80127760', 'D_8012762C', 'D_8012B3F1', 'D_8012B3F2')
# O15b: the original words the session reader loads with LW (render_wrapper_validator admits LW for exactly these):
# the actor-metadata vector pointer of the nest-body child radius query.
SESSION_WORD_DATA = ('D_80136EE0',)
# O15c: the session reader's Practice leaf reads (queries 6-10). The two reload halves are Root-measured rows
# (PRACTICE_DATA_REFERENCES, below); the transition byte is an unsymbolized original datum (UNSYMBOLIZED_DATA, below);
# the player table is the canonical D_80135490 row, reused exactly, with its reviewed two-entry extent
# (PRACTICE_TABLE_EXTENTS).
SESSION_PRACTICE_BYTE_DATA = ('D_801275C0',)
SESSION_HALF_DATA = ('D_80132DC2', 'D_80132DC8')
SESSION_TABLE_DATA = ('D_80135490',)
SESSION_ORIGINAL_DATA = (SESSION_BYTE_DATA + SESSION_WORD_DATA + SESSION_PRACTICE_BYTE_DATA + SESSION_HALF_DATA
                         + SESSION_TABLE_DATA)
# Original ELF row (address, size, ELF type) of each session word. The address is the one the retired native nest
# code read (the retired src/nest_visibility_policy.hpp vector_address). Size and type are a Root measurement
# against the pinned original ELF (ORIGINAL_ELF_SHA256); None marks them owed, and the ordinary bundle refuses
# selection until then. The row is kept verbatim as the ELF has it.
SESSION_MEASURED_REFERENCES = {'D_80136EE0': (0x80136EE0, 0, 0)}
# The reviewed load extent of each session word, independent of its ELF row. A zero-sized row is a label and declares
# no extent (as every canonical D_ row in ORIGINAL_REFERENCES), so the 4 bytes LW reads are this constant. Evidence:
# the retired native read_word(0x80136EE0) and the selected guest's `extern u32* D_80136EE0`. The session row check
# requires the LW width, an address aligned to it, an ELF size that is a label (0) or exactly the extent, and (after
# REFERENCE_ADDRESSES) no other declared original reference inside the extent.
SESSION_WORD_EXTENTS = {'D_80136EE0': 4}
# O15c ordinary Practice operation: one patch-only, native-invoked, non-leaf operation (no original provider) that
# makes the Practice warp and form reload's original calls (func_800A7990 and the D_80132DCA setter func_800EA334, the
# form getters, func_800F5410 and bs_getCurrentState), its one declared store (the transition byte D_801275C0, whose
# only original setter is in the non-resident gc overlay) and its player-table reads. Native keeps the request
# lifetime, the host facts and the labels (src/practice_forms.cpp, src/practice_travel.cpp).
PRACTICE_STEM = 'ordinary_practice'
PRACTICE_SOURCE = 'patches/game/ordinary_practice.c'
PRACTICE_OPERATION = 'tooie_ordinary_practice_operate'
PRACTICE_CALLEES = ('bs_getCurrentState', 'func_800A7990', 'func_800EA05C', 'func_800EA090', 'func_800EA334',
                    'func_800F5410', 'func_800F54E4')
PRACTICE_STORE_DATA = ('D_801275C0',)
PRACTICE_TABLE_DATA = ('D_80135490',)
PRACTICE_ORIGINAL_DATA = PRACTICE_STORE_DATA + PRACTICE_TABLE_DATA


class UnsymbolizedDatum(NamedTuple):
    """An original datum that A7 C names but the pinned reference ELF gives no symbol (STOP-0.3): its address, its
    reviewed extent, its neighbour proof (the nearest named symbol at or below and the nearest above, each as
    (name, address)) and its evidence. It is never an ELF-checked reference row (it has no ELF row to compare) and never
    an addend on a neighbour (that would defeat the extent rule). Its address reaches data.syms.toml through
    REFERENCE_ADDRESSES; prepare_heap_patch re-proves the neighbourhood against the pinned ELF on every generation."""
    address: int
    extent: int
    below: tuple
    above: tuple
    evidence: str


# The Practice transition byte. The retired native code addressed it as a literal (MEM_BU(0, 0x801275C0)); A7 names it
# `extern int D_801275C0[]` (overlays/gc/goto.c: gcgoto_entrypoint_13 clears it, func_8080011C_gcgoto's caller reads it)
# and gcgoto_entrypoint_14 writes the same byte as (u8 *)&D_80127194 + 0x42C. Root (ROOT_PRACTICE_ROWS.json 1cf9e342,
# ROOT_D801275C0_NEIGHBORS.json 424bb0c9): no symbol at or over 0x801275C0; nearest at or below D_80127194 (size 0),
# nearest above D_801275E0 (size 0).
UNSYMBOLIZED_DATA = {'D_801275C0': UnsymbolizedDatum(
    0x801275C0, 1, ('D_80127194', 0x80127194), ('D_801275E0', 0x801275E0),
    'A7 overlays/gc/goto.c extern int D_801275C0[]; gcgoto_entrypoint_14 (u8 *)&D_80127194 + 0x42C; '
    'Root ROOT_PRACTICE_ROWS.json 1cf9e342 (absent), ROOT_D801275C0_NEIGHBORS.json 424bb0c9')}
# BEGIN O15c measured rows (stage_o15c.py --rows restages exactly this block from ROOT_PRACTICE_ROWS.json)
# Original ELF rows (address, size, ELF type), kept verbatim as the pinned original ELF has them (Root:
# measure_practice_rows.py, ELF sha256 331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f).
PRACTICE_DATA_REFERENCES = {
    'D_80132DC2': (0x80132DC2, 0, 1),
    'D_80132DC8': (0x80132DC8, 0, 0),
}
PRACTICE_CALLEE_REFERENCES = {
    'bs_getCurrentState': (0x8009E6F8, 12, 2),
    'func_800A7990': (0x800A7990, 68, 2),
    'func_800EA05C': (0x800EA05C, 12, 2),
    'func_800EA090': (0x800EA090, 12, 2),
    'func_800EA334': (0x800EA334, 12, 2),
    'func_800F5410': (0x800F5410, 44, 2),
    'func_800F54E4': (0x800F54E4, 12, 2),
}
# END O15c measured rows
PRACTICE_MEASURED_REFERENCES = {**PRACTICE_DATA_REFERENCES, **PRACTICE_CALLEE_REFERENCES}
ORDINARY_OBJECT_IMPORTS = {
    'actor_distance': [
        'func_800D2F20', 'func_800DF428', 'func_800DF440', 'func_800DF470', 'func_800EA068', 'func_80100368',
        'tooie_get_latched_actor_distance'],
    'hud_counters': [
        'D_80123880', 'D_80123998', 'D_801239B4', 'D_80123D6C', 'D_8012B2C0', 'D_801357B0', 'D_80800D54_scinfobar',
        '_scinfobar_entrypoint_24', 'func_800A9C98', 'func_800DB9B0', 'func_80800608_scinfobar',
        'func_808006EC_scinfobar', 'tooie_get_hud_aspect_bits', 'tooie_get_hud_counter_layout',
        'tooie_get_hud_proportions', 'tooie_get_hud_widescreen_enabled', 'widescreen_enabled'],
    'egg_cursor': [
        'D_8012D554', 'func_800A4C68', 'func_800A7180', 'func_800A89F8', 'func_800A9C98', 'func_800D674C',
        'func_800E2434', 'func_800E24CC', 'func_800E253C', 'func_800E257C', 'func_800E30E0',
        'tooie_get_hud_aspect_bits', 'tooie_get_hud_proportions', 'tooie_get_hud_widescreen_enabled',
        'widescreen_enabled'],
    'ordinary_music_volume': [
        'D_80079FA0', 'D_801357D0', 'D_801359B0', 'func_80017070', 'func_800170D4', 'func_80017330',
        'func_800173B0', 'func_80017534', 'func_800175F0', 'func_80017778', 'func_800177C4', 'func_80017EC0',
        'func_80025ED0', 'func_80090200', 'func_800A5490', 'func_800D8FF8', 'func_800F13F0', 'func_800FB774',
        'func_800FDC58', 'tooie_get_music_volume_generation', 'tooie_get_music_volume_percent'],
    'ordinary_camera_analog': [
        'D_801247A0', 'bainput_func_80097B4C', 'bainput_should_rotate_camera_left',
        'bainput_should_rotate_camera_right', 'func_8009CC68', 'func_800A4CA8', 'func_800A4D40', 'func_800F65D0',
        'func_80110EFC', 'func_801111D0', 'func_80114D98', 'tooie_camera_get_analog_enabled',
        'tooie_camera_get_game_input_disabled', 'tooie_camera_get_horizontal_inverted',
        'tooie_camera_get_right_x_bits'],
    # F26: the whole func_80800018_glcutDll's A7 original callees and data, its six ordinary-only host-mirror
    # transports and the shared raw HUD wide getter.
    'ordinary_cutscene': [
        'D_801275E8', 'D_8012762C', '_gcsectionDll_entrypoint_4', 'func_80090708', 'func_800A7990',
        'func_800A8230', 'func_800C78CC', 'func_800D9290', 'func_800D92F4', 'func_800D9330', 'func_800DA298',
        'func_800DA524', 'func_800DA544', 'func_800FE734', 'func_800FE844', 'func_80800000_glcutDll',
        'func_8080000C_glcutDll', 'set_widescreen', 'tooie_cutscene_get_active',
        'tooie_cutscene_get_latched_aspect', 'tooie_cutscene_get_pillarbox_available', 'tooie_cutscene_mirror_enter',
        'tooie_cutscene_mirror_exit', 'tooie_cutscene_request_skip', 'tooie_get_hud_widescreen_enabled'],
    # Ordinary cheats/progression patch-only operations: original callees, then the ordinary-only transports.
    'ordinary_cheats': [
        'func_800D3DD0', 'func_800D3E14', 'func_800D3E40', 'func_800D3F58', 'func_800D3FD4', 'func_800DA298',
        'func_800DA544', 'tooie_cheats_publish_status'],
    'ordinary_progression': [
        '_gcegg_entrypoint_5', 'func_8008FD48', 'func_80094510', 'func_800C6E38', 'func_800C7010', 'func_800C7074',
        'func_800D035C', 'func_800D0894', 'func_800D0A80', 'func_800D0C78', 'func_800D129C', 'func_800D1338',
        'func_800D1864', 'func_800D1A04', 'func_800D1A6C', 'func_800D24E8', 'func_800D3DD0', 'func_800D3E14',
        'func_800D3E40', 'func_800D3F58', 'func_800D3FD4', 'func_800D4E18', 'func_800D4E7C', 'func_800D4EB8',
        'func_800D4FB8', 'func_800D517C', 'func_800DA298', 'func_800DA3B8', 'func_800DA544', 'func_800DA564',
        'func_800DA7A8', 'tooie_progression_egg_callsite_pop', 'tooie_progression_egg_callsite_push',
        'tooie_progression_get_boss_environment', 'tooie_progression_publish'],
    # O15c Practice operation: its original callees and its declared data (the stored transition byte and the
    # player table); no transport.
    PRACTICE_STEM: sorted(PRACTICE_CALLEES + PRACTICE_ORIGINAL_DATA),
    # O15 session reader: only its declared original data (bytes, and since O15b one word); no callee and no
    # transport.
    SESSION_STEM: list(SESSION_ORIGINAL_DATA),
}
CUTSCENE_STEM = 'ordinary_cutscene'
CUTSCENE_SOURCE = 'patches/game/ordinary_cutscene.c'
_ORDINARY_UNITS = tuple(ROLES[role_id] for role_id in ORDINARY_ROLES)
if [unit.stem for unit in _ORDINARY_UNITS] != list(ORDINARY_OBJECT_IMPORTS):
    raise RuntimeError('render_wrapper_contract: ordinary compile roles differ from the object import rows')
ORDINARY_OBJECT_CONTRACTS = [
    {'stem': unit.stem, 'functions': list(unit.public_definitions), 'imports': ORDINARY_OBJECT_IMPORTS[unit.stem]}
    for unit in _ORDINARY_UNITS]
ORDINARY_SOURCES = {unit.stem: unit.source for unit in _ORDINARY_UNITS}
ACTOR_DISTANCE_CONTRACT = next(row for row in ORDINARY_OBJECT_CONTRACTS if row['stem'] == 'actor_distance')
ACTOR_DISTANCE_SOURCE = ORDINARY_SOURCES['actor_distance']
# Measured authored actor object, identical in both trees (Root ACTOR_OBJECT_FACTS_20,
# ACTOR_CALLER_AND_FRAME_FACTS_20): one 312-byte owner, one 4-byte .rodata.cst4
# pool holding the source 29999.0f (binary32 46ea5e00) at local $CPI0_0, its
# owner-relative HI16/LO16 references and two owner-relative R_MIPS_26 getter
# sites. Only the ordinary bundle links this pool, in its own output section.
ACTOR_LITERAL_SECTION = '.tooie_actor_literals'
ACTOR_DISTANCE_LITERALS = bytes.fromhex('46ea5e00')
ACTOR_DISTANCE_OWNER_BYTES = 312
ACTOR_DISTANCE_LITERAL_REFERENCES = ((144, 5), (148, 6))
ACTOR_DISTANCE_QUERY_OFFSETS = (68, 180)
ACTOR_DISTANCE_REPLACEMENT = {name: ORIGINAL_PROVIDERS[name].identity
                              for name in ACTOR_DISTANCE_CONTRACT['functions']}
# Root-reserved ordinary-only HUD counter layout query.
ORDINARY_HUD_IMPORT = {'tooie_get_hud_counter_layout': 0x8F000068}
# Root HUD_REFERENCE_SYMBOL_FACTS_21 original ELF rows (address, size, ELF type) of the ordinary HUD imports
# beyond ORIGINAL_REFERENCES. Zero-sized data rows declare no extent.
ORDINARY_HUD_REFERENCES = {
    'D_80123880': [0x80123880, 0, 0],
    'D_80123998': [0x80123998, 0, 0],
    'D_801239B4': [0x801239B4, 0, 0],
    'D_80123D6C': [0x80123D6C, 0, 0],
    'D_8012B2C0': [0x8012B2C0, 0, 0],
    'D_801357B0': [0x801357B0, 0, 0],
    'D_80800D54_scinfobar': [0x80800D54, 0, 0],
    '_scinfobar_entrypoint_24': [0x8008A640, 8, 2],
    'func_800A4C68': [0x800A4C68, 32, 2],
    'func_800A9C98': [0x800A9C98, 20, 2],
    'func_800D674C': [0x800D674C, 960, 2],
    'func_800DB9B0': [0x800DB9B0, 32, 2],
    'func_800E2434': [0x800E2434, 12, 2],
    'func_800E24CC': [0x800E24CC, 12, 2],
    'func_800E253C': [0x800E253C, 24, 2],
    'func_800E257C': [0x800E257C, 12, 2],
    'func_800E30E0': [0x800E30E0, 320, 2],
    'func_80800608_scinfobar': [0x80800608, 228, 2],
    'func_808006EC_scinfobar': [0x808006EC, 120, 2],
}
# Original data imports inside a ROM-keyed overlay section. The data reference TOML gives each its overlay section
# row, so the reference resolves against that section (D_80800D54_scinfobar: .scinfobar, offset 0xD54); core, BSS
# and fresh patch data stay absolute.
OVERLAY_DATA = {'D_80800D54_scinfobar': '.scinfobar'}
# The ordinary HUD pools: one output section per object and entry size; no input in canonical links.
# Ordinary-only guest Jukebox music owner, from Root's measured raw object: two whole providers, two settings
# transports, two stored objects and one three-entry f32 pool whose linked order is read, never pinned.
MUSIC_STEM = 'ordinary_music_volume'
MUSIC_IMPORT = {'tooie_get_music_volume_percent': 0x8F000078, 'tooie_get_music_volume_generation': 0x8F00007C}
MUSIC_OWNER_BYTES = {'func_80017404': 348, 'func_800FB968': 1340}
MUSIC_STORAGE = {'.tooie_ordinary_music_tracks': ('tooie_ordinary_jukebox_tracks', 94, 2),
                 '.tooie_ordinary_music_state': ('tooie_ordinary_music_applied_generation', 4, 4)}
# Stored name -> (section flags, initializer SHA-256): readonly 47-entry track table, writable all-zero token.
MUSIC_STORAGE_INITIALIZERS = {
    'tooie_ordinary_jukebox_tracks': (2, 'c66b9baa3e53765e602531a26d551201bc455c3c758ecc2a7f99aa0d3dd4f5df'),
    'tooie_ordinary_music_applied_generation': (3, 'df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119')}
MUSIC_LITERAL_SECTION = '.tooie_ordinary_music_literals4'
MUSIC_LITERALS = {'$CPI1_0': 0x44160000, '$CPI1_1': 0x3F800000, '$CPI1_2': 0x3D4CCCCD}
MUSIC_LITERAL_REFERENCES = (
    ('func_800FB968', 160, 5, '$CPI1_0'), ('func_800FB968', 164, 6, '$CPI1_0'),
    ('func_800FB968', 168, 5, '$CPI1_1'), ('func_800FB968', 172, 6, '$CPI1_1'),
    ('func_800FB968', 176, 5, '$CPI1_2'), ('func_800FB968', 180, 6, '$CPI1_2'))
MUSIC_QUERY_SITES = (('func_80017404', 172, 'tooie_get_music_volume_percent'),
                     ('func_800FB968', 60, 'tooie_get_music_volume_generation'))
MUSIC_REFERENCES = {
    'D_80079FA0': (0x80079FA0, 0, 0), 'D_801357D0': (0x801357D0, 0, 0), 'D_801359B0': (0x801359B0, 0, 0),
    'func_80017070': (0x80017070, 100, 2), 'func_800170D4': (0x800170D4, 52, 2),
    'func_80017330': (0x80017330, 128, 2), 'func_800173B0': (0x800173B0, 84, 2),
    'func_80017534': (0x80017534, 108, 2), 'func_800175F0': (0x800175F0, 372, 2),
    'func_80017778': (0x80017778, 76, 2), 'func_800177C4': (0x800177C4, 76, 2),
    'func_80017EC0': (0x80017EC0, 256, 2), 'func_80025ED0': (0x80025ED0, 80, 2),
    'func_80090200': (0x80090200, 32, 2), 'func_800A5490': (0x800A5490, 48, 2),
    'func_800D8FF8': (0x800D8FF8, 12, 2), 'func_800F13F0': (0x800F13F0, 40, 2),
    'func_800FB774': (0x800FB774, 148, 2), 'func_800FDC58': (0x800FDC58, 1940, 2)}
# The ordinary rows keep their order (checked below); each measured row is found by its stem, never by position.
_ORDINARY_ROWS = {row['stem']: row for row in ORDINARY_OBJECT_CONTRACTS}
_MUSIC_ROW = _ORDINARY_ROWS[MUSIC_STEM]
if (_MUSIC_ROW['stem'] != MUSIC_STEM
        or _MUSIC_ROW['functions'] != list(MUSIC_OWNER_BYTES)
        or set(MUSIC_IMPORT) - set(_MUSIC_ROW['imports'])
        or {row[0] for row in MUSIC_STORAGE.values()} != set(MUSIC_STORAGE_INITIALIZERS)):
    raise RuntimeError('render_wrapper_contract: ordinary music row differs from its measured contract')
# F25 measured ordinary camera owner: the whole func_800A4878 compiled with this tree's no-early-update role flag,
# four ordinary-only native value transports, one 4-byte 45.0f pool and no guest storage. Its $CPI0_0 also names the
# actor pool; it is admitted only through its own section and declared owner. Offsets are owner-relative raw facts.
CAMERA_STEM = 'ordinary_camera_analog'
CAMERA_SOURCE = 'patches/game/ordinary_camera_analog.c'
CAMERA_EARLY_UPDATE_FLAG = '-DTOOIE_ORDINARY_CAMERA_EARLY_UPDATE=0'
CAMERA_IMPORT = {'tooie_camera_get_analog_enabled': 0x8F000080, 'tooie_camera_get_game_input_disabled': 0x8F000084,
                 'tooie_camera_get_right_x_bits': 0x8F000088, 'tooie_camera_get_horizontal_inverted': 0x8F00008C}
CAMERA_OWNER_BYTES = {'func_800A4878': 484}
CAMERA_LITERAL_SECTION = '.tooie_ordinary_camera_literals4'
CAMERA_LITERALS = {'$CPI0_0': 0x42340000}
CAMERA_LITERAL_SHA256 = '396ba88d41361ea6d72292d2bd09c3072cbdb9a3e2ecb1c52e58bd210577d5a2'
CAMERA_LITERAL_REFERENCES = (('func_800A4878', 384, 5, '$CPI0_0'), ('func_800A4878', 388, 6, '$CPI0_0'))
CAMERA_DATA_REFERENCES = (('func_800A4878', 248, 5, 'D_801247A0'), ('func_800A4878', 252, 6, 'D_801247A0'))
CAMERA_QUERY_SITES = (
    ('func_800A4878', 208, 'tooie_camera_get_analog_enabled'),
    ('func_800A4878', 224, 'tooie_camera_get_game_input_disabled'),
    ('func_800A4878', 280, 'tooie_camera_get_right_x_bits'),
    ('func_800A4878', 324, 'tooie_camera_get_horizontal_inverted'))
# Root's genuine original ELF rows (address, size, ELF type) of the camera's original imports. D_801247A0 is a
# zero-sized STT_NOTYPE row and declares no extent.
CAMERA_MEASURED_REFERENCES = {
    'D_801247A0': (0x801247A0, 0, 0),
    'bainput_func_80097B4C': (0x80097B4C, 36, 2), 'bainput_should_rotate_camera_left': (0x80097B70, 36, 2),
    'bainput_should_rotate_camera_right': (0x80097B94, 36, 2), 'func_8009CC68': (0x8009CC68, 40, 2),
    'func_800A4CA8': (0x800A4CA8, 64, 2), 'func_800A4D40': (0x800A4D40, 44, 2),
    'func_800F65D0': (0x800F65D0, 52, 2), 'func_80110EFC': (0x80110EFC, 72, 2),
    'func_801111D0': (0x801111D0, 224, 2), 'func_80114D98': (0x80114D98, 64, 2)}
_CAMERA_ROW = _ORDINARY_ROWS[CAMERA_STEM]
if ([row['stem'] for row in ORDINARY_OBJECT_CONTRACTS] !=
        ['actor_distance', 'hud_counters', 'egg_cursor', MUSIC_STEM, CAMERA_STEM, CUTSCENE_STEM, 'ordinary_cheats',
         'ordinary_progression', PRACTICE_STEM, SESSION_STEM]
        or _CAMERA_ROW['stem'] != CAMERA_STEM
        or _CAMERA_ROW['functions'] != list(CAMERA_OWNER_BYTES)
        or len(set(_CAMERA_ROW['imports'])) != len(_CAMERA_ROW['imports'])
        or set(_CAMERA_ROW['imports']) != set(CAMERA_IMPORT) | set(CAMERA_MEASURED_REFERENCES)
        or ORDINARY_SOURCES.get(CAMERA_STEM) != CAMERA_SOURCE
        or ROLES[ORDINARY_CAMERA_ANALOG_ROLE].stem != CAMERA_STEM
        or ROLES[ORDINARY_CAMERA_ANALOG_ROLE].fixed_flags != (CAMERA_EARLY_UPDATE_FLAG,)
        or CAMERA_LITERAL_SECTION in (*LITERAL_SECTIONS, MUSIC_LITERAL_SECTION)
        or {row[0] for row in (*CAMERA_LITERAL_REFERENCES, *CAMERA_DATA_REFERENCES, *CAMERA_QUERY_SITES)}
        != set(CAMERA_OWNER_BYTES)
        or {name for _, _, name in CAMERA_QUERY_SITES} != set(CAMERA_IMPORT)):
    raise RuntimeError('render_wrapper_contract: ordinary camera row differs from its measured contract')
# F26 ordinary cutscene owner. Native import slots are Master 3's accepted collision-free assignment inside the
# cutscene range 0x8F000090..0x8F0000AC (heap.ld PROVIDE); the raw wide sample is the shared HUD_IMPORT getter, never
# the profile-gated latched settings word.
CUTSCENE_IMPORT = {'tooie_cutscene_mirror_enter': 0x8F000090, 'tooie_cutscene_mirror_exit': 0x8F000094,
                   'tooie_cutscene_request_skip': 0x8F000098, 'tooie_cutscene_get_pillarbox_available': 0x8F00009C,
                   'tooie_cutscene_get_active': 0x8F0000A0, 'tooie_cutscene_get_latched_aspect': 0x8F0000A4}
CUTSCENE_RAW_WIDE_QUERY = 'tooie_get_hud_widescreen_enabled'
CUTSCENE_NATIVE_CALLS = (*CUTSCENE_IMPORT, CUTSCENE_RAW_WIDE_QUERY)
CUTSCENE_ORIGINAL_DATA = ('D_801275E8', 'D_8012762C')
# Root's normalized original ELF rows (address, size, ELF type), ELF_FACTS_CUTSCENE_ROOT.json. Both data rows are
# zero-sized STT_OBJECT .core2_bss symbols: the 0x12-byte layout rests on the source's static asserts and A7, never
# on an ELF extent. _gcsectionDll_entrypoint_4 is pinned only as its 8-byte resident .core2 symbol: its DLL-stub
# dispatch semantics are NOT proved by these facts. The strict owner calls it exactly as the original body did and,
# like the HUD owner's _scinfobar_entrypoint_24, without a native callsite observation.
CUTSCENE_MEASURED_REFERENCES = {
    'D_801275E8': (0x801275E8, 0, 1), 'D_8012762C': (0x8012762C, 0, 1),
    '_gcsectionDll_entrypoint_4': (0x80088268, 8, 2), 'func_80090708': (0x80090708, 44, 2),
    'func_800A7990': (0x800A7990, 68, 2), 'func_800A8230': (0x800A8230, 16, 2),
    'func_800C78CC': (0x800C78CC, 52, 2), 'func_800D9290': (0x800D9290, 92, 2),
    'func_800D92F4': (0x800D92F4, 60, 2), 'func_800D9330': (0x800D9330, 112, 2),
    'func_800DA298': (0x800DA298, 288, 2), 'func_800DA524': (0x800DA524, 32, 2),
    'func_800DA544': (0x800DA544, 32, 2), 'func_800FE734': (0x800FE734, 12, 2),
    'func_800FE844': (0x800FE844, 12, 2), 'func_80800000_glcutDll': (0x80800000, 12, 2),
    'func_8080000C_glcutDll': (0x8080000C, 12, 2), 'set_widescreen': (0x800157E0, 12, 2)}
# Root's values of the two A7 gameflags.h constants the owner passes (fact row D), for the operation fixture.
CUTSCENE_FLAG_VALUES = {'FLAG3_A52_UNK': 2642, 'FLAG2_641_CUTSCENE_STORAGE_ACTIVE': 1601}
# Compiled-owner facts (ELF_FACT_REQUEST_CUTSCENE section E), measured by Master3 from a standalone raw compile of
# this exact ordinary_cutscene.c (-O2 -G0 -mips2 -fno-jump-tables, the ordinary
# flags; object sha256 3e3d14d50b682787..., identical in both trees): .recomp_patch only, no .rodata pool. Offsets are owner-relative raw facts; every heap preparation
# re-measures them and refuses on any difference.
CUTSCENE_OWNER_BYTES = {CUTSCENE_PROVIDER: 1168}
CUTSCENE_QUERY_SITES = (
    (CUTSCENE_PROVIDER, 100, 'tooie_cutscene_mirror_exit'),
    (CUTSCENE_PROVIDER, 116, 'tooie_cutscene_request_skip'),
    (CUTSCENE_PROVIDER, 124, 'tooie_get_hud_widescreen_enabled'),
    (CUTSCENE_PROVIDER, 584, 'tooie_cutscene_mirror_enter'),
    (CUTSCENE_PROVIDER, 592, 'tooie_cutscene_request_skip'),
    (CUTSCENE_PROVIDER, 600, 'tooie_cutscene_get_pillarbox_available'),
    (CUTSCENE_PROVIDER, 616, 'tooie_cutscene_get_active'),
    (CUTSCENE_PROVIDER, 632, 'tooie_cutscene_get_latched_aspect'),
    (CUTSCENE_PROVIDER, 648, 'tooie_get_hud_widescreen_enabled'))
CUTSCENE_DATA_REFERENCES = (
    (CUTSCENE_PROVIDER, 184, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 188, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 256, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 260, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 268, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 272, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 324, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 328, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 348, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 380, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 384, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 424, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 428, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 488, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 492, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 500, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 504, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 556, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 560, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 672, 5, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 676, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 680, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 740, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 748, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 752, 5, 'D_8012762C'), (CUTSCENE_PROVIDER, 756, 6, 'D_8012762C'),
    (CUTSCENE_PROVIDER, 776, 6, 'D_801275E8'), (CUTSCENE_PROVIDER, 780, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 804, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 808, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 864, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 868, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 912, 5, 'D_8012762C'), (CUTSCENE_PROVIDER, 916, 6, 'D_8012762C'),
    (CUTSCENE_PROVIDER, 936, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 940, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 1004, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 1008, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 1036, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 1040, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 1072, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 1076, 6, 'D_801275E8'),
    (CUTSCENE_PROVIDER, 1124, 5, 'D_801275E8'), (CUTSCENE_PROVIDER, 1128, 6, 'D_801275E8'))
_CUTSCENE_ROW = _ORDINARY_ROWS[CUTSCENE_STEM]
if (_CUTSCENE_ROW['functions'] != [CUTSCENE_PROVIDER] or list(CUTSCENE_OWNER_BYTES) != [CUTSCENE_PROVIDER]
        or ORDINARY_SOURCES.get(CUTSCENE_STEM) != CUTSCENE_SOURCE
        or len(set(_CUTSCENE_ROW['imports'])) != len(_CUTSCENE_ROW['imports'])
        or set(_CUTSCENE_ROW['imports']) != set(CUTSCENE_NATIVE_CALLS) | set(CUTSCENE_MEASURED_REFERENCES)
        or set(CUTSCENE_MEASURED_REFERENCES) & set(CUTSCENE_NATIVE_CALLS)
        or CUTSCENE_RAW_WIDE_QUERY not in HUD_IMPORT or set(CUTSCENE_IMPORT) & set(NATIVE_IMPORTS)
        or any(not 0x8F000090 <= slot <= 0x8F0000AC or slot % 4 for slot in CUTSCENE_IMPORT.values())
        or set(CUTSCENE_ORIGINAL_DATA) != {name for name in CUTSCENE_MEASURED_REFERENCES if name.startswith('D_')}
        or ORIGINAL_PROVIDERS[CUTSCENE_PROVIDER].identity != (0x80800018, CUTSCENE_PROVIDER_BYTES)
        or ORIGINAL_SECTIONS[ORIGINAL_PROVIDERS[CUTSCENE_PROVIDER].section] != CUTSCENE_GLCUT_SECTION
        or {row[0] for row in (*CUTSCENE_QUERY_SITES, *CUTSCENE_DATA_REFERENCES)} != {CUTSCENE_PROVIDER}
        or {row[2] for row in CUTSCENE_QUERY_SITES} != set(CUTSCENE_NATIVE_CALLS)
        or {row[3] for row in CUTSCENE_DATA_REFERENCES} != set(CUTSCENE_ORIGINAL_DATA)
        or any(row[2] not in (5, 6) for row in CUTSCENE_DATA_REFERENCES)
        or any(row[1] % 4 or not 0 <= row[1] < CUTSCENE_OWNER_BYTES[CUTSCENE_PROVIDER]
               for row in (*CUTSCENE_QUERY_SITES, *CUTSCENE_DATA_REFERENCES))
        or set(CUTSCENE_FLAG_VALUES) != {'FLAG3_A52_UNK', 'FLAG2_641_CUTSCENE_STORAGE_ACTIVE'}):
    raise RuntimeError('render_wrapper_contract: ordinary cutscene row differs from its measured contract')
_CUTSCENE_ROLE = ROLES[ORDINARY_CUTSCENE_ROLE]
if (_CUTSCENE_ROLE.stem != CUTSCENE_STEM or _CUTSCENE_ROLE.source != CUTSCENE_SOURCE
        or _CUTSCENE_ROLE.fixed_flags != ('-fno-jump-tables',)
        or tuple(_CUTSCENE_ROLE.public_definitions) != (CUTSCENE_PROVIDER,)):
    raise RuntimeError('render_wrapper_contract: ordinary cutscene compile role differs from its contract')
_SESSION_UNITS = [unit for unit in _ORDINARY_UNITS if unit.stem == SESSION_STEM]
if (len(_SESSION_UNITS) != 1 or _SESSION_UNITS[0].source != SESSION_SOURCE
        or _SESSION_UNITS[0].fixed_flags != ('-fno-jump-tables',)
        or tuple(_SESSION_UNITS[0].public_definitions) != (SESSION_OPERATION,)
        or tuple(_SESSION_UNITS[0].local_headers) != ('patches/game/ordinary_features.h',)):
    raise RuntimeError('render_wrapper_contract: ordinary session compile role differs from its contract')
# O15c: the Practice operation's compile role has the session reader's profile (owner-applied in
# baseline.guest_build_inputs ORDINARY_PRACTICE_ROLE, linked just before the session reader).
_PRACTICE_UNITS = [unit for unit in _ORDINARY_UNITS if unit.stem == PRACTICE_STEM]
if (len(_PRACTICE_UNITS) != 1 or _PRACTICE_UNITS[0].source != PRACTICE_SOURCE
        or _PRACTICE_UNITS[0].fixed_flags != ('-fno-jump-tables',)
        or tuple(_PRACTICE_UNITS[0].public_definitions) != (PRACTICE_OPERATION,)
        or tuple(_PRACTICE_UNITS[0].local_headers) != ('patches/game/ordinary_features.h',)):
    raise RuntimeError('render_wrapper_contract: ordinary practice compile role differs from its contract')
ORDINARY_HUD_LITERAL_SECTIONS = ('.tooie_counter_literals8', '.tooie_counter_literals4',
                                 '.tooie_egg_cursor_literals4', '.tooie_egg_cursor_literals8')
# Ordinary-only cheats/progression owners. Each object defines exactly one patch-only guest operation: no original
# provider, never ignored by N64Recomp, never restored into an original section and never the target of a guest JAL.
# Only the native tooie_cheats_tick calls them, by their recompiled C names (boot_hooks.h), through its
# context-restoring adapter while it holds the recursive cheat execution mutex. Each is the sole function of its own
# executable helper section, never .recomp_patch or .recomp_force_patch: N64Recomp strict patch mode refuses a
# patch-section function with no same-named original (main.cpp "is marked as a replacement, but no function with the
# same name was found"), and recompiles a function outside the patch sections normally. This is the selected guest's
# .tooie_*_helpers precedent. They add no literal pool and no guest storage (integer-only C, -fno-jump-tables).
# Whole-replacement rules are unchanged for every other definition: only these two names are admitted without an
# ORIGINAL_PROVIDERS row.
CHEATS_STEM = 'ordinary_cheats'
PROGRESSION_STEM = 'ordinary_progression'
CHEATS_SOURCE = 'patches/game/ordinary_cheats.c'
PROGRESSION_SOURCE = 'patches/game/ordinary_progression.c'
CHEATS_JUMP_TABLE_FLAG = '-fno-jump-tables'
# Patch-only operation entry -> owning object stem, in link order.
ORDINARY_OPERATIONS = {'tooie_ordinary_cheats_operate': CHEATS_STEM,
                       'tooie_ordinary_progression_operate': PROGRESSION_STEM}
# Patch-only operation entry -> its own executable helper section (heap.ld; ordinary_features.h names the same).
CHEATS_OPERATION_SECTION = '.tooie_ordinary_cheats_operations'
PROGRESSION_OPERATION_SECTION = '.tooie_ordinary_progression_operations'
# The session reader is the third patch-only operation, linked after the pair whose tick it answers.
SESSION_OPERATIONS = {SESSION_OPERATION: SESSION_STEM}
# O15c: the Practice operation, linked between the cheats/progression pair and the session reader.
PRACTICE_OPERATIONS = {PRACTICE_OPERATION: PRACTICE_STEM}
PATCH_ONLY_OPERATIONS = {**ORDINARY_OPERATIONS, **PRACTICE_OPERATIONS, **SESSION_OPERATIONS}
SESSION_OPERATION_SECTION = '.tooie_ordinary_session_operations'
PRACTICE_OPERATION_SECTION = '.tooie_ordinary_practice_operations'
OPERATION_SECTIONS = {'tooie_ordinary_cheats_operate': CHEATS_OPERATION_SECTION,
                      'tooie_ordinary_progression_operate': PROGRESSION_OPERATION_SECTION,
                      PRACTICE_OPERATION: PRACTICE_OPERATION_SECTION,
                      SESSION_OPERATION: SESSION_OPERATION_SECTION}
# O15c: the access kind of every declared original datum of a patch-only operation (HI16/LO16 pairs,
# render_wrapper_validator _check_reader_only): 'byte' LB/LBU, 'half' LH/LHU, 'word' LW, 'table' LW at a constant entry
# offset, 'store_byte' SB only. The session reader reads; the Practice operation stores the transition byte and reads
# the player table.
DATA_KIND_WIDTHS = {'byte': 1, 'half': 2, 'word': 4, 'table': 4, 'store_byte': 1}
# The reviewed extent of each table, in 4-byte entries. D_80135490 is the two-entry PlayerState* table: the retired
# native player_pointer read 0x80135490 + index * 4 with index < 2, and A7 core2/1ECE0B0.c func_800F5410 indexes it by
# the controlled index. It is a canonical zero-sized label, so its extent cannot come from its ELF row.
PRACTICE_TABLE_EXTENTS = {'D_80135490': 2}
OPERATION_DATA_KINDS = {
    PRACTICE_OPERATION: {**{name: 'store_byte' for name in PRACTICE_STORE_DATA},
                         **{name: 'table' for name in PRACTICE_TABLE_DATA}},
    SESSION_OPERATION: {**{name: 'byte' for name in SESSION_BYTE_DATA + SESSION_PRACTICE_BYTE_DATA},
                        **{name: 'word' for name in SESSION_WORD_DATA},
                        **{name: 'half' for name in SESSION_HALF_DATA},
                        **{name: 'table' for name in SESSION_TABLE_DATA}}}
# Original data each patch-only operation may access (only the session reader and the Practice operation).
OPERATION_DATA = {operation: tuple(kinds) for operation, kinds in OPERATION_DATA_KINDS.items()}
# The declared original words of the session reader (O15b), each read only by LW.
OPERATION_WORD_DATA = {SESSION_OPERATION: SESSION_WORD_DATA}
# The declared extent of each, in bytes (R24 FU1): the relocation addend of every reference must lie inside it. A
# scalar's extent is its width; a table's is 4 * its entries.
OPERATION_DATA_EXTENTS = {operation: {name: (4 * PRACTICE_TABLE_EXTENTS.get(name, 0) if kind == 'table' else
                                             SESSION_WORD_EXTENTS.get(name, 0) if kind == 'word' else
                                             DATA_KIND_WIDTHS.get(kind, 0))
                                      for name, kind in kinds.items()}
                          for operation, kinds in OPERATION_DATA_KINDS.items()}
# Ordinary-only native transports, in the allocated range 0x8F0000B0..0x8F0000FC.
CHEATS_IMPORT = {'tooie_cheats_publish_status': 0x8F0000B0}
JIGGY_CHECKLIST_IMPORT = {}   # TREE LINE: release
PROGRESSION_IMPORT = {'tooie_progression_publish': 0x8F0000B4, 'tooie_progression_get_boss_environment': 0x8F0000B8,
                      'tooie_progression_egg_callsite_push': 0x8F0000BC,
                      'tooie_progression_egg_callsite_pop': 0x8F0000C0, **JIGGY_CHECKLIST_IMPORT}
CHEATS_OPERATION_IMPORTS = {**CHEATS_IMPORT, **PROGRESSION_IMPORT}
# Each operation's own transports: a transport is referenced only from the operation that owns it.
OPERATION_TRANSPORTS = {'tooie_ordinary_cheats_operate': tuple(CHEATS_IMPORT),
                        'tooie_ordinary_progression_operate': tuple(PROGRESSION_IMPORT),
                        PRACTICE_OPERATION: (), SESSION_OPERATION: ()}
CHEATS_SLOT_RANGE = (0x8F0000B0, 0x8F0000FC)
# Original ELF rows (address, size, ELF type) of the operations' original callees. Addresses are the A7 names. Sizes
# are the A7 decompilation's adjacent-definition extents; prepare_heap_patch checks every row against the pinned
# original ELF and refuses on any difference. None marks a Root fact this package could not derive: the ordinary
# bundle refuses selection while any remains (bundle_parameters).
_CHEAT_STATE_REFERENCES = {
    'func_800D3DD0': (0x800D3DD0, 68, 2), 'func_800D3E14': (0x800D3E14, 44, 2),
    'func_800D3E40': (0x800D3E40, 44, 2), 'func_800D3F58': (0x800D3F58, 104, 2),
    'func_800D3FD4': (0x800D3FD4, 516, 2)}
CHEATS_MEASURED_REFERENCES = {
    **_CHEAT_STATE_REFERENCES,
    'func_800DA298': (0x800DA298, 288, 2), 'func_800DA544': (0x800DA544, 32, 2)}
PROGRESSION_MEASURED_REFERENCES = {
    **_CHEAT_STATE_REFERENCES,
    'func_800DA298': (0x800DA298, 288, 2), 'func_800DA3B8': (0x800DA3B8, 364, 2),
    'func_800DA544': (0x800DA544, 32, 2), 'func_800DA564': (0x800DA564, 580, 2),
    'func_800DA7A8': (0x800DA7A8, 412, 2), 'func_800C6E38': (0x800C6E38, 32, 2),
    'func_800C7010': (0x800C7010, 100, 2), 'func_800C7074': (0x800C7074, 60, 2),
    'func_800D035C': (0x800D035C, 272, 2), 'func_800D0894': (0x800D0894, 116, 2),
    'func_800D0A80': (0x800D0A80, 28, 2), 'func_800D0C78': (0x800D0C78, 80, 2),
    'func_800D129C': (0x800D129C, 156, 2), 'func_800D1338': (0x800D1338, 176, 2),
    'func_800D24E8': (0x800D24E8, 140, 2), 'func_8008FD48': (0x8008FD48, 40, 2),
    'func_800D4E18': (0x800D4E18, 100, 2), 'func_800D4E7C': (0x800D4E7C, 60, 2),
    'func_800D4EB8': (0x800D4EB8, 60, 2), 'func_800D4FB8': (0x800D4FB8, 124, 2),
    'func_800D517C': (0x800D517C, 148, 2), 'func_80094510': (0x80094510, 40, 2),
    'func_800D1A04': (0x800D1A04, 104, 2), 'func_800D1A6C': (0x800D1A6C, 96, 2),
    'func_800D1864': (0x800D1864, 200, 2),
    # The core2 gcegg wrapper func_80094B14 calls; its ELF row is a Root fact (address and size not in A7 source).
    '_gcegg_entrypoint_5': (0x800883E0, 8, 2)}
_ORDINARY_ROW_BY_STEM = {row['stem']: row for row in ORDINARY_OBJECT_CONTRACTS}
_ORDINARY_STEM_ORDER = [row['stem'] for row in ORDINARY_OBJECT_CONTRACTS]
_CHEATS_SLOTS = list(CHEATS_OPERATION_IMPORTS.values())
_RESERVED_SECTION_NAMES = {'.recomp_patch', '.recomp_force_patch', *LITERAL_SECTIONS, ACTOR_LITERAL_SECTION,
                           *ORDINARY_HUD_LITERAL_SECTIONS, MUSIC_LITERAL_SECTION, CAMERA_LITERAL_SECTION,
                           *RENDER_STORAGE, *MUSIC_STORAGE}
if (_ORDINARY_STEM_ORDER.count(CHEATS_STEM) != 1 or _ORDINARY_STEM_ORDER.count(PROGRESSION_STEM) != 1
        or _ORDINARY_STEM_ORDER.index(PROGRESSION_STEM) != _ORDINARY_STEM_ORDER.index(CHEATS_STEM) + 1
        or _ORDINARY_STEM_ORDER.index(CHEATS_STEM) <= _ORDINARY_STEM_ORDER.index(CAMERA_STEM)
        or ORDINARY_SOURCES.get(CHEATS_STEM) != CHEATS_SOURCE
        or ORDINARY_SOURCES.get(PROGRESSION_STEM) != PROGRESSION_SOURCE
        or _ORDINARY_ROW_BY_STEM[CHEATS_STEM]['functions'] != ['tooie_ordinary_cheats_operate']
        or _ORDINARY_ROW_BY_STEM[PROGRESSION_STEM]['functions'] != ['tooie_ordinary_progression_operate']
        or sorted(_ORDINARY_ROW_BY_STEM[CHEATS_STEM]['imports']) !=
            sorted({*CHEATS_IMPORT, *CHEATS_MEASURED_REFERENCES})
        or sorted(_ORDINARY_ROW_BY_STEM[PROGRESSION_STEM]['imports']) !=
            sorted({*PROGRESSION_IMPORT, *PROGRESSION_MEASURED_REFERENCES})
        or set(PATCH_ONLY_OPERATIONS) & set(ORIGINAL_PROVIDERS)
        or set(OPERATION_SECTIONS) != set(PATCH_ONLY_OPERATIONS)
        or set(OPERATION_TRANSPORTS) != set(PATCH_ONLY_OPERATIONS)
        or len(set(OPERATION_SECTIONS.values())) != len(OPERATION_SECTIONS)
        or any(section in _RESERVED_SECTION_NAMES or not section.startswith('.tooie_ordinary_')
               or section.startswith(('.text', '.rodata', '.data', '.bss')) for section in OPERATION_SECTIONS.values())
        or any(name in row['functions'] for row in ORDINARY_OBJECT_CONTRACTS
               if row['stem'] not in (CHEATS_STEM, PROGRESSION_STEM) for name in ORDINARY_OPERATIONS)
        or any(not CHEATS_SLOT_RANGE[0] <= slot <= CHEATS_SLOT_RANGE[1] or slot % 4 for slot in _CHEATS_SLOTS)
        or len(set(_CHEATS_SLOTS)) != len(_CHEATS_SLOTS)
        or any(CHEATS_MEASURED_REFERENCES[name] != PROGRESSION_MEASURED_REFERENCES[name]
               for name in set(CHEATS_MEASURED_REFERENCES) & set(PROGRESSION_MEASURED_REFERENCES))):
    raise RuntimeError('render_wrapper_contract: ordinary cheats/progression rows differ from their contract')
# The session row: last in link order, exactly its one reader, only its declared original data (each byte an
# existing canonical row; each word its own 4-byte-aligned measured row, declared nowhere else and read only by
# LW within its reviewed 4-byte extent), no transport and no other row defining the reader.
if (_ORDINARY_STEM_ORDER.count(SESSION_STEM) != 1 or _ORDINARY_STEM_ORDER[-1] != SESSION_STEM
        or ORDINARY_SOURCES.get(SESSION_STEM) != SESSION_SOURCE
        or _ORDINARY_ROW_BY_STEM[SESSION_STEM]['functions'] != [SESSION_OPERATION]
        or sorted(_ORDINARY_ROW_BY_STEM[SESSION_STEM]['imports']) != sorted(SESSION_ORIGINAL_DATA)
        or len(set(SESSION_ORIGINAL_DATA)) != len(SESSION_ORIGINAL_DATA)
        or set(OPERATION_DATA) != set(SESSION_OPERATIONS) | set(PRACTICE_OPERATIONS)
        or OPERATION_TRANSPORTS[SESSION_OPERATION]
        or any(not name.startswith('D_') or name not in ORIGINAL_REFERENCES for name in SESSION_BYTE_DATA)
        or any(not name.startswith('D_') or name in ORIGINAL_REFERENCES for name in SESSION_WORD_DATA)
        or set(SESSION_BYTE_DATA) & set(SESSION_WORD_DATA)
        or any(OPERATION_DATA_KINDS[SESSION_OPERATION][name] != 'byte'
               for name in SESSION_BYTE_DATA + SESSION_PRACTICE_BYTE_DATA)
        or any(OPERATION_DATA_KINDS[SESSION_OPERATION][name] != 'word' for name in SESSION_WORD_DATA)
        or any(OPERATION_DATA_KINDS[SESSION_OPERATION][name] != 'half' for name in SESSION_HALF_DATA)
        or any(OPERATION_DATA_KINDS[SESSION_OPERATION][name] != 'table' for name in SESSION_TABLE_DATA)
        or set(SESSION_MEASURED_REFERENCES) != set(SESSION_WORD_DATA)
        or set(SESSION_WORD_EXTENTS) != set(SESSION_WORD_DATA)
        or any(SESSION_WORD_EXTENTS[name] != 4 for name in SESSION_WORD_DATA)
        or any(SESSION_MEASURED_REFERENCES[name][0] % SESSION_WORD_EXTENTS[name] for name in SESSION_WORD_DATA)
        or any(SESSION_MEASURED_REFERENCES[name][1] not in (None, 0, SESSION_WORD_EXTENTS[name])
               for name in SESSION_WORD_DATA)
        or set(OPERATION_WORD_DATA) != set(SESSION_OPERATIONS)
        or tuple(OPERATION_WORD_DATA[SESSION_OPERATION]) != SESSION_WORD_DATA
        or set(OPERATION_DATA_EXTENTS) != set(SESSION_OPERATIONS) | set(PRACTICE_OPERATIONS)
        or set(OPERATION_DATA_EXTENTS[SESSION_OPERATION]) != set(SESSION_ORIGINAL_DATA)
        or any(OPERATION_DATA_EXTENTS[SESSION_OPERATION][name] != 1 for name in SESSION_BYTE_DATA)
        or any(OPERATION_DATA_EXTENTS[SESSION_OPERATION][name] != SESSION_WORD_EXTENTS[name]
               for name in SESSION_WORD_DATA)
        or any(name in row['functions'] for row in ORDINARY_OBJECT_CONTRACTS
               if row['stem'] != SESSION_STEM for name in SESSION_OPERATIONS)):
    raise RuntimeError('render_wrapper_contract: ordinary session row differs from its contract')
ORDINARY_REPLACEMENTS = {name: ORIGINAL_PROVIDERS[name].identity
                         for row in ORDINARY_OBJECT_CONTRACTS for name in row['functions']
                         if name not in PATCH_ONLY_OPERATIONS}
ORDINARY_NATIVE_IMPORTS = {**ACTOR_DISTANCE_IMPORT, **ORDINARY_HUD_IMPORT, **MUSIC_IMPORT, **CAMERA_IMPORT,
                           **CUTSCENE_IMPORT, **CHEATS_OPERATION_IMPORTS}
# A camera row already declared elsewhere is reused exactly, never overridden; only its new rows are added.
_DECLARED_REFERENCES = {**ORIGINAL_REFERENCES, **ACTOR_DISTANCE_REFERENCES, **ORDINARY_HUD_REFERENCES,
                        **MUSIC_REFERENCES}
if any(tuple(_DECLARED_REFERENCES[name]) != row for name, row in CAMERA_MEASURED_REFERENCES.items()
       if name in _DECLARED_REFERENCES):
    raise RuntimeError('render_wrapper_contract: camera original reference differs from its declared row')
CAMERA_REFERENCES = {name: row for name, row in CAMERA_MEASURED_REFERENCES.items()
                     if name not in _DECLARED_REFERENCES}
# A cutscene row already declared elsewhere (D_8012762C is a canonical model_nodes import) is reused exactly.
_CUTSCENE_DECLARED = {**_DECLARED_REFERENCES, **CAMERA_REFERENCES}
if any(tuple(_CUTSCENE_DECLARED[name]) != row for name, row in CUTSCENE_MEASURED_REFERENCES.items()
       if name in _CUTSCENE_DECLARED):
    raise RuntimeError('render_wrapper_contract: cutscene original reference differs from its declared row')
CUTSCENE_REFERENCES = {name: row for name, row in CUTSCENE_MEASURED_REFERENCES.items()
                       if name not in _CUTSCENE_DECLARED}
# Cheats/progression rows: a row already declared elsewhere is reused exactly, never overridden.
_CHEATS_MEASURED = {**CHEATS_MEASURED_REFERENCES, **PROGRESSION_MEASURED_REFERENCES}
_CHEATS_PRIOR = {**_DECLARED_REFERENCES, **CAMERA_REFERENCES, **CUTSCENE_REFERENCES}
if any(tuple(_CHEATS_PRIOR[name]) != row for name, row in _CHEATS_MEASURED.items()
       if name in _CHEATS_PRIOR and None not in row):
    raise RuntimeError('render_wrapper_contract: cheats original reference differs from its declared row')
CHEATS_REFERENCES = {name: row for name, row in _CHEATS_MEASURED.items() if name not in _CHEATS_PRIOR}
# Root facts still owed before the ordinary bundle can be selected.
CHEATS_PENDING_REFERENCES = tuple(sorted(name for name, row in CHEATS_REFERENCES.items() if None in row))
# O15b session word rows: a row already declared elsewhere is reused exactly, never overridden.
_SESSION_PRIOR = {**_CHEATS_PRIOR, **CHEATS_REFERENCES}
if any(tuple(_SESSION_PRIOR[name]) != row for name, row in SESSION_MEASURED_REFERENCES.items()
       if name in _SESSION_PRIOR and None not in row):
    raise RuntimeError('render_wrapper_contract: session original reference differs from its declared row')
SESSION_REFERENCES = {name: row for name, row in SESSION_MEASURED_REFERENCES.items() if name not in _SESSION_PRIOR}
# Root facts still owed before the ordinary bundle can be selected.
SESSION_PENDING_REFERENCES = tuple(sorted(name for name, row in SESSION_REFERENCES.items() if None in row))
# O15c Practice rows: a row already declared elsewhere is reused exactly, never overridden (func_800A7990 is the
# cutscene row); the measured data rows are declared nowhere else.
_PRACTICE_PRIOR = {**_SESSION_PRIOR, **SESSION_REFERENCES}
if any(tuple(_PRACTICE_PRIOR[name]) != row for name, row in PRACTICE_MEASURED_REFERENCES.items()
       if name in _PRACTICE_PRIOR and None not in row):
    raise RuntimeError('render_wrapper_contract: practice original reference differs from its declared row')
PRACTICE_REFERENCES = {name: row for name, row in PRACTICE_MEASURED_REFERENCES.items() if name not in _PRACTICE_PRIOR}
# Root facts still owed before the ordinary bundle can be selected.
PRACTICE_PENDING_REFERENCES = tuple(sorted(name for name, row in PRACTICE_REFERENCES.items() if None in row))
# The Practice row: second to last in link order (before the session reader that answers its ticks), exactly its one
# operation, its declared callees and data, no transport, the stored byte the session reader reads, the canonical
# player table with its reviewed two-entry extent, and no other row defining the operation.
_PRACTICE_ROW = _ORDINARY_ROW_BY_STEM.get(PRACTICE_STEM, {})
_PRACTICE_IMPORTS = PRACTICE_CALLEES + PRACTICE_ORIGINAL_DATA
if (_ORDINARY_STEM_ORDER.count(PRACTICE_STEM) != 1
        or _ORDINARY_STEM_ORDER.index(PRACTICE_STEM) != len(_ORDINARY_STEM_ORDER) - 2
        or ORDINARY_SOURCES.get(PRACTICE_STEM) != PRACTICE_SOURCE
        or _PRACTICE_ROW.get('functions') != [PRACTICE_OPERATION]
        or sorted(_PRACTICE_ROW.get('imports', ())) != sorted(_PRACTICE_IMPORTS)
        or len(set(_PRACTICE_IMPORTS)) != len(_PRACTICE_IMPORTS)
        or set(PRACTICE_OPERATIONS) != {PRACTICE_OPERATION}
        or OPERATION_SECTIONS.get(PRACTICE_OPERATION) != PRACTICE_OPERATION_SECTION
        or OPERATION_TRANSPORTS.get(PRACTICE_OPERATION) != ()
        or OPERATION_DATA_KINDS.get(PRACTICE_OPERATION) != {**{name: 'store_byte' for name in PRACTICE_STORE_DATA},
                                                            **{name: 'table' for name in PRACTICE_TABLE_DATA}}
        or set(PRACTICE_STORE_DATA) != set(SESSION_PRACTICE_BYTE_DATA)
        or set(PRACTICE_TABLE_DATA) != set(SESSION_TABLE_DATA)
        or set(PRACTICE_TABLE_EXTENTS) != set(SESSION_TABLE_DATA)
        or any(PRACTICE_TABLE_EXTENTS[name] != 2 for name in PRACTICE_TABLE_EXTENTS)
        or any(name.startswith('D_') for name in PRACTICE_CALLEES)
        or any(not name.startswith('D_') for name in PRACTICE_ORIGINAL_DATA + SESSION_HALF_DATA)
        or set(PRACTICE_CALLEE_REFERENCES) != set(PRACTICE_CALLEES)
        or set(PRACTICE_DATA_REFERENCES) != set(SESSION_HALF_DATA)
        or set(UNSYMBOLIZED_DATA) != set(SESSION_PRACTICE_BYTE_DATA)
        or set(UNSYMBOLIZED_DATA) & (set(PRACTICE_MEASURED_REFERENCES) | set(_PRACTICE_PRIOR) | set(ORIGINAL_REFERENCES))
        or any(PRACTICE_DATA_REFERENCES[name][0] is None for name in PRACTICE_DATA_REFERENCES)
        or any(name in _PRACTICE_PRIOR or name in ORIGINAL_REFERENCES for name in PRACTICE_DATA_REFERENCES)
        or any(name not in ORIGINAL_REFERENCES or ORIGINAL_REFERENCES[name][1] != 0 for name in SESSION_TABLE_DATA)
        or any(name in row['functions'] for row in ORDINARY_OBJECT_CONTRACTS
               if row['stem'] != PRACTICE_STEM for name in PRACTICE_OPERATIONS)):
    raise RuntimeError('render_wrapper_contract: ordinary practice row differs from its contract')
ORDINARY_REFERENCES = {**ACTOR_DISTANCE_REFERENCES, **ORDINARY_HUD_REFERENCES, **MUSIC_REFERENCES,
                       **CAMERA_REFERENCES, **CUTSCENE_REFERENCES, **CHEATS_REFERENCES, **SESSION_REFERENCES,
                       **PRACTICE_REFERENCES}
# The original address of every reference row either bundle declares, for its data imports.
REFERENCE_ADDRESSES = {name: row[0] for name, row in {**ORIGINAL_REFERENCES, **ORDINARY_REFERENCES}.items()}
# O15c: each unsymbolized original datum's address joins the reference map (so data.syms.toml carries it as one
# absolute row and the validator's map-row rule finds it), checked first: a D_ name declared by no ELF-checked row, an
# address in KSEG0 RDRAM aligned to and holding its extent strictly between its recorded neighbour bounds, no declared
# reference row in that open window, and its evidence recorded. prepare_heap_patch re-proves the window in the ELF.
def _check_unsymbolized():
    for name, datum in UNSYMBOLIZED_DATA.items():
        declared = [(other, row) for other, row in {**ORIGINAL_REFERENCES, **ORDINARY_REFERENCES}.items()
                    if row[0] is not None]
        window = [other for other, row in declared if datum.below[1] < row[0] < datum.above[1]]
        # R25: also any declared sized row over the datum's extent, wherever it starts.
        window += [other for other, row in declared
                   if (row[1] or 0) and row[0] < datum.address + datum.extent and datum.address < row[0] + row[1]]
        if (not name.startswith('D_') or name in ORIGINAL_REFERENCES or name in ORDINARY_REFERENCES
                or name in REFERENCE_ADDRESSES or not isinstance(datum.address, int) or datum.extent <= 0
                or datum.address % datum.extent or not 0x80000400 <= datum.address
                or datum.address + datum.extent > 0x80800000
                or not datum.below[1] < datum.address or datum.address + datum.extent > datum.above[1]
                or window or not datum.evidence
                or any(extents.get(name, datum.extent) != datum.extent for extents in OPERATION_DATA_EXTENTS.values())):
            raise RuntimeError(f'render_wrapper_contract: unsymbolized original datum {name} differs from its proof')


_check_unsymbolized()
REFERENCE_ADDRESSES.update({name: datum.address for name, datum in UNSYMBOLIZED_DATA.items()})
# O15b: no other declared original reference row overlaps a session word's reviewed extent: neither one that starts
# inside it nor an earlier sized row that extends into it (a zero-sized row is a label and covers its address only).
_SESSION_ROWS = {**ORIGINAL_REFERENCES, **ORDINARY_REFERENCES,
                 **{name: (datum.address, datum.extent, None) for name, datum in UNSYMBOLIZED_DATA.items()}}
# O15c: the same rule for every reviewed datum extent the O15b/O15c reads and store declare (the session word, the
# Practice byte (the unsymbolized datum, as a pseudo-row of its extent) and halves and the player table). A row still
# owed (None) is checked once measured.
_REVIEWED_EXTENTS = {name: OPERATION_DATA_EXTENTS[SESSION_OPERATION][name]
                     for name in SESSION_WORD_DATA + SESSION_PRACTICE_BYTE_DATA + SESSION_HALF_DATA + SESSION_TABLE_DATA}
if any(name != datum and row[0] is not None and row[0] < REFERENCE_ADDRESSES[datum] + extent
       and row[0] + max(row[1] or 0, 1) > REFERENCE_ADDRESSES[datum]
       for datum, extent in _REVIEWED_EXTENTS.items() for name, row in _SESSION_ROWS.items()):
    raise RuntimeError('render_wrapper_contract: a declared reference lies inside a reviewed ordinary datum extent')


def _check_data_kinds():
    """Every declared datum of every operation: a known kind, its reviewed extent (a scalar's width, a table's
    4 * entries, the same in every operation that declares it), an address aligned to the width, and, for a measured
    row, an ELF size that is a label (0), exactly the extent, or still owed (None)."""
    for operation, kinds in OPERATION_DATA_KINDS.items():
        for name, kind in kinds.items():
            width, extent, row = DATA_KIND_WIDTHS.get(kind), OPERATION_DATA_EXTENTS[operation][name], _SESSION_ROWS.get(name)
            want = (4 * PRACTICE_TABLE_EXTENTS.get(name, 0) if kind == 'table' else
                    SESSION_WORD_EXTENTS.get(name, 0) if kind == 'word' else width)
            if (width is None or row is None or row[0] is None or row[0] % width or extent != want
                    or (kind != 'table' and extent != width)
                    or (name not in ORIGINAL_REFERENCES and row[1] not in (None, 0, extent))
                    or any(extents.get(name, extent) != extent for extents in OPERATION_DATA_EXTENTS.values())):
                raise RuntimeError(f'render_wrapper_contract: ordinary datum {name} differs from its {kind} kind')


_check_data_kinds()
# Never-assigned native slots: the retired HUD half-width query and the baseline presentation_settings slot.
REFUSED_NATIVE_SLOTS = (0x8F000004, 0x8F000024)
_NATIVE_SLOTS = [*NATIVE_IMPORTS.values(), *ORDINARY_NATIVE_IMPORTS.values()]
_CANONICAL_IMPORTS = {name for row in OBJECT_CONTRACTS for name in row['imports']}
_ORDINARY_IMPORTS = {name for row in ORDINARY_OBJECT_CONTRACTS for name in row['imports']}
if (set(ORDINARY_NATIVE_IMPORTS) & set(NATIVE_IMPORTS)
        or len(set(_NATIVE_SLOTS)) != len(_NATIVE_SLOTS) or set(_NATIVE_SLOTS) & set(REFUSED_NATIVE_SLOTS)
        or not set(NATIVE_IMPORTS) <= _CANONICAL_IMPORTS
        or not set(ORDINARY_NATIVE_IMPORTS) <= _ORDINARY_IMPORTS
        or [row['stem'] for row in ORDINARY_OBJECT_CONTRACTS] != list(ORDINARY_SOURCES)
        or set(ORDINARY_SOURCES) & set(SOURCES)
        or set(ORDINARY_REPLACEMENTS) & set(REPLACEMENTS)
        or set(ORIGINAL_PROVIDERS) != set(REPLACEMENTS) | set(ORDINARY_REPLACEMENTS)
        or set(ORDINARY_HUD_REFERENCES) & set(ORIGINAL_REFERENCES)
        or set(MUSIC_STORAGE) & set(RENDER_STORAGE)):
    raise RuntimeError('render_wrapper_contract: ordinary bundle collides with the canonical image')
if any(not 0 <= REFERENCE_ADDRESSES[name] - ORIGINAL_SECTIONS[section].base < ORIGINAL_SECTIONS[section].size
       for name, section in OVERLAY_DATA.items()):
    raise RuntimeError('render_wrapper_contract: overlay data import lies outside its original section')


# F23 measured HUD literal admission (Root STRICT_READER_COMPACT_FACTS_23C4_SOL_01, this tree). Each HUD owner object
# declares every pool it may define: its raw .rodata.cst4/.rodata.cst8 input section and its own linked output
# section, each SHT_PROGBITS with flags 18 (SHF_ALLOC|SHF_MERGE), exact size, alignment, entry size, SHA256 and
# complete section-local symbols (STB_LOCAL STT_NOTYPE STV_DEFAULT, size 0, other-local 0). Its owner-relative
# HI16/LO16 pairs and JAL native query sites are the same raw and linked; only pool offsets differ (the linker merges
# equal entries: raw counter cst8 is 136 bytes, linked 80). $CPI names repeat across pools, objects and linked
# sections, so a pool symbol is identified only by its actual section and offset, never by its name alone.
class LiteralShape(NamedTuple):
    """One measured pool section at one stage, with the (symbol, section offset) of every pool symbol."""
    section: str
    size: int
    alignment: int
    entry_size: int
    sha256: str
    symbols: tuple


class LiteralPool(NamedTuple):
    """One owner object pool: its raw and linked shapes and its owner-relative reference pairs
    (owner, ((HI16 offset, LO16 offset, symbol), ...)), each resolving only within this pool's own section."""
    raw: LiteralShape
    linked: LiteralShape
    references: tuple


class HudLiteralObject(NamedTuple):
    """One HUD owner object: its (declared owner, measured extent) rows, its pools and its (owner, owner offset,
    native query) JAL R_MIPS_26 sites."""
    owners: tuple
    pools: tuple
    queries: tuple


HUD_LITERAL_OBJECTS = {
    'hud_projection': HudLiteralObject(
        owners=(('func_800E42F0', 564),),
        pools=(
            LiteralPool(
                LiteralShape('.rodata.cst4', 16, 4, 4,
                             'bc2d8ff90217c1ebfabbf3c096df56850d069f7ae1e2ce0c151b191689d16908',
                             (('$CPI0_6', 0), ('$CPI0_7', 4), ('$CPI0_8', 8), ('$CPI0_9', 12))),
                LiteralShape('.tooie_hud_literals', 16, 4, 4,
                             '2c49bea71ce6399132335b98bdb64f9984fa05729b847b742c95c9484c010c3b',
                             (('$CPI0_6', 0), ('$CPI0_7', 12), ('$CPI0_8', 8), ('$CPI0_9', 4))),
                (('func_800E42F0', ((112, 120, '$CPI0_6'), (124, 132, '$CPI0_9'), (136, 144, '$CPI0_7'),
                                    (148, 152, '$CPI0_8'))),)),
            LiteralPool(
                LiteralShape('.rodata.cst8', 48, 8, 8,
                             '75fa2258a2fa278272e19b3db15d007587c08eca54815065d8f90cc2c0452b9c',
                             (('$CPI0_0', 0), ('$CPI0_1', 8), ('$CPI0_2', 16), ('$CPI0_3', 24), ('$CPI0_4', 32),
                              ('$CPI0_5', 40))),
                LiteralShape('.tooie_hud_literals8', 48, 8, 8,
                             '552c0576566db8722f2b8e9698b0f80ec501be34b26f2bd1fa65b4b5dd846a4b',
                             (('$CPI0_0', 16), ('$CPI0_1', 40), ('$CPI0_2', 32), ('$CPI0_3', 0), ('$CPI0_4', 24),
                              ('$CPI0_5', 8))),
                (('func_800E42F0', ((384, 388, '$CPI0_3'), (420, 424, '$CPI0_0'), (432, 436, '$CPI0_1'),
                                    (460, 464, '$CPI0_0'), (516, 520, '$CPI0_4'), (532, 536, '$CPI0_2'),
                                    (548, 552, '$CPI0_5'))),))),
        queries=(('func_800E42F0', 48, 'tooie_get_hud_widescreen_enabled'),
                 ('func_800E42F0', 64, 'tooie_get_hud_proportions'),
                 ('func_800E42F0', 336, 'tooie_get_hud_aspect_bits'))),
    'hud_counters': HudLiteralObject(
        owners=(('func_800FA508', 804), ('scinfobar_entrypoint_24', 1884)),
        pools=(
            LiteralPool(
                LiteralShape('.rodata.cst8', 136, 8, 8,
                             '40a8a91f56b04b63a98fe3e15a027d200e85853a1ddfe662777bfa28dfaeb436',
                             (('$CPI0_0', 0), ('$CPI0_1', 8), ('$CPI0_2', 16), ('$CPI0_3', 24), ('$CPI0_4', 32),
                              ('$CPI0_5', 40), ('$CPI0_6', 48), ('$CPI1_0', 56), ('$CPI1_1', 64), ('$CPI1_2', 72),
                              ('$CPI1_3', 80), ('$CPI1_4', 88), ('$CPI1_5', 96), ('$CPI1_6', 104), ('$CPI1_7', 112),
                              ('$CPI1_8', 120), ('$CPI1_9', 128))),
                LiteralShape('.tooie_counter_literals8', 80, 8, 8,
                             '56be309faee51966e811aca9b80092a04ff00f936844a8767723fa88f65a12f3',
                             (('$CPI0_0', 24), ('$CPI0_1', 72), ('$CPI0_2', 40), ('$CPI0_3', 16), ('$CPI0_4', 0),
                              ('$CPI0_5', 56), ('$CPI0_6', 64), ('$CPI1_0', 24), ('$CPI1_1', 72), ('$CPI1_2', 40),
                              ('$CPI1_3', 16), ('$CPI1_4', 0), ('$CPI1_5', 56), ('$CPI1_6', 64), ('$CPI1_7', 8),
                              ('$CPI1_8', 32), ('$CPI1_9', 48))),
                (('func_800FA508', ((168, 172, '$CPI0_1'), (176, 180, '$CPI0_0'), (184, 188, '$CPI0_2'),
                                    (196, 200, '$CPI0_3'), (204, 208, '$CPI0_4'), (212, 216, '$CPI0_5'),
                                    (220, 224, '$CPI0_6'))),
                 ('scinfobar_entrypoint_24', ((552, 556, '$CPI1_0'), (644, 648, '$CPI1_1'), (652, 656, '$CPI1_0'),
                                              (660, 664, '$CPI1_2'), (672, 676, '$CPI1_3'), (680, 684, '$CPI1_4'),
                                              (688, 692, '$CPI1_5'), (696, 700, '$CPI1_6'),
                                              (1244, 1248, '$CPI1_0'), (1280, 1284, '$CPI1_0'),
                                              (1292, 1296, '$CPI1_7'), (1304, 1308, '$CPI1_8'),
                                              (1316, 1320, '$CPI1_9'), (1336, 1344, '$CPI1_5'),
                                              (1380, 1384, '$CPI1_6'), (1836, 1840, '$CPI1_2'),
                                              (1852, 1856, '$CPI1_1'), (1868, 1872, '$CPI1_3'))))),
            LiteralPool(
                LiteralShape('.rodata.cst4', 4, 4, 4,
                             'a6b6b6d7f59da4f12c403b4610551a59aeb3650f4987b1fa8c84e562c787218c', (('$CPI1_10', 0),)),
                LiteralShape('.tooie_counter_literals4', 4, 4, 4,
                             'a6b6b6d7f59da4f12c403b4610551a59aeb3650f4987b1fa8c84e562c787218c', (('$CPI1_10', 0),)),
                (('scinfobar_entrypoint_24', ((248, 252, '$CPI1_10'),)),))),
        queries=(('func_800FA508', 364, 'tooie_get_hud_counter_layout'),
                 ('func_800FA508', 400, 'tooie_get_hud_widescreen_enabled'),
                 ('func_800FA508', 416, 'tooie_get_hud_aspect_bits'),
                 ('scinfobar_entrypoint_24', 148, 'tooie_get_hud_widescreen_enabled'),
                 ('scinfobar_entrypoint_24', 164, 'tooie_get_hud_counter_layout'),
                 ('scinfobar_entrypoint_24', 184, 'tooie_get_hud_proportions'),
                 ('scinfobar_entrypoint_24', 480, 'tooie_get_hud_aspect_bits'),
                 ('scinfobar_entrypoint_24', 780, 'tooie_get_hud_counter_layout'),
                 ('scinfobar_entrypoint_24', 816, 'tooie_get_hud_widescreen_enabled'),
                 ('scinfobar_entrypoint_24', 832, 'tooie_get_hud_aspect_bits'),
                 ('scinfobar_entrypoint_24', 1196, 'tooie_get_hud_aspect_bits'))),
    'egg_cursor': HudLiteralObject(
        owners=(('baeggcursor_entrypoint_1', 672),),
        pools=(
            LiteralPool(
                LiteralShape('.rodata.cst4', 16, 4, 4,
                             'f3ccc96a4da00f8208ee349ac0a3d3a5338ffba562714bc7e58b74dbbb0cf2de',
                             (('$CPI0_0', 0), ('$CPI0_7', 4), ('$CPI0_8', 8), ('$CPI0_9', 12))),
                LiteralShape('.tooie_egg_cursor_literals4', 16, 4, 4,
                             'b96582f0d9bd8cf6c3daf6bbc1ec03a0ae167442dac1ffc5181891ea7235441b',
                             (('$CPI0_0', 8), ('$CPI0_7', 12), ('$CPI0_8', 4), ('$CPI0_9', 0))),
                (('baeggcursor_entrypoint_1', ((172, 176, '$CPI0_0'), (500, 504, '$CPI0_7'), (512, 516, '$CPI0_8'),
                                               (524, 528, '$CPI0_9'))),)),
            LiteralPool(
                LiteralShape('.rodata.cst8', 48, 8, 8,
                             '75fa2258a2fa278272e19b3db15d007587c08eca54815065d8f90cc2c0452b9c',
                             (('$CPI0_1', 0), ('$CPI0_2', 8), ('$CPI0_3', 16), ('$CPI0_4', 24), ('$CPI0_5', 32),
                              ('$CPI0_6', 40))),
                LiteralShape('.tooie_egg_cursor_literals8', 48, 8, 8,
                             '552c0576566db8722f2b8e9698b0f80ec501be34b26f2bd1fa65b4b5dd846a4b',
                             (('$CPI0_1', 16), ('$CPI0_2', 40), ('$CPI0_3', 32), ('$CPI0_4', 0), ('$CPI0_5', 24),
                              ('$CPI0_6', 8))),
                (('baeggcursor_entrypoint_1', ((412, 416, '$CPI0_4'), (448, 452, '$CPI0_1'), (460, 464, '$CPI0_2'),
                                               (484, 488, '$CPI0_1'), (588, 592, '$CPI0_5'), (640, 644, '$CPI0_3'),
                                               (656, 660, '$CPI0_6'))),))),
        queries=(('baeggcursor_entrypoint_1', 252, 'tooie_get_hud_widescreen_enabled'),
                 ('baeggcursor_entrypoint_1', 268, 'tooie_get_hud_proportions'),
                 ('baeggcursor_entrypoint_1', 364, 'tooie_get_hud_aspect_bits'))),
}
_HUD_OWNER_ROWS = {row['stem']: row for row in [*OBJECT_CONTRACTS, *ORDINARY_OBJECT_CONTRACTS]}


def _hud_literal_drift(stem, hud):
    """Whether one measured HUD object leaves its declared owner/import closure or its own pool shapes."""
    row, owners = _HUD_OWNER_ROWS.get(stem), dict(hud.owners)
    if (row is None or len(owners) != len(hud.owners) or set(owners) != set(row['functions'])
            or any(owner not in owners or query not in row['imports']
                   or query not in {**NATIVE_IMPORTS, **ORDINARY_NATIVE_IMPORTS}
                   or offset % 4 or not 0 <= offset < owners[owner] for owner, offset, query in hud.queries)):
        return True
    for pool in hud.pools:
        names = {name for name, _ in pool.raw.symbols}
        if (any(shape.entry_size != shape.alignment or len(shape.symbols) != len(names)
                or {name for name, _ in shape.symbols} != names
                or any(offset % shape.entry_size or not 0 <= offset < shape.size for _, offset in shape.symbols)
                for shape in (pool.raw, pool.linked))
                or any(owner not in owners or name not in names or hi % 4 or lo % 4
                       or not 0 <= hi < lo < owners[owner]
                       for owner, pairs in pool.references for hi, lo, name in pairs)):
            return True
    return False


if (list(HUD_LITERAL_OBJECTS) != ['hud_projection', 'hud_counters', 'egg_cursor']
        or {pool.linked.section for pool in HUD_LITERAL_OBJECTS['hud_projection'].pools}
        != {'.tooie_hud_literals', '.tooie_hud_literals8'}
        or not {'.tooie_hud_literals', '.tooie_hud_literals8'} <= set(LITERAL_SECTIONS)
        or sorted(pool.linked.section for stem in ('hud_counters', 'egg_cursor')
                  for pool in HUD_LITERAL_OBJECTS[stem].pools) != sorted(ORDINARY_HUD_LITERAL_SECTIONS)
        or any(_hud_literal_drift(stem, hud) for stem, hud in HUD_LITERAL_OBJECTS.items())):
    raise RuntimeError('render_wrapper_contract: measured HUD literal admission drift')


class PatchBundle(NamedTuple):
    """One finite patch image selection: link-ordered objects and its closure."""
    name: str
    objects: list
    replacements: dict
    native_imports: dict
    sources: dict
    references: dict      # Original ELF rows checked beyond ORIGINAL_REFERENCES.
    extra_sources: tuple  # Bundle sources outside PATCH_INPUTS.
    file_symbols: tuple   # Linked STT_FILE names beyond the canonical image.
    literal_sections: tuple  # Linked literal output sections serialized in heap.bin.
    storage: dict  # Guest storage sections the image defines: section -> (symbol, bytes, alignment).
    operations: tuple = ()  # Patch-only native-invoked guest operation definitions (no original provider), link order.

    @property
    def operation_sections(self):
        """Each patch-only operation's own executable helper section, in link order (empty for every other image)."""
        return {name: OPERATION_SECTIONS[name] for name in self.operations}


def bundle_parameters(bundle):
    """The finite patch image a real consumer selects; any other name is refused."""
    if bundle == CANONICAL_BUNDLE:
        return PatchBundle(
            name=CANONICAL_BUNDLE, objects=list(OBJECT_CONTRACTS),
            replacements=dict(REPLACEMENTS), native_imports=dict(NATIVE_IMPORTS),
            sources=dict(SOURCES), references={}, extra_sources=(), file_symbols=(),
            literal_sections=LITERAL_SECTIONS, storage=dict(RENDER_STORAGE))
    if bundle == ORDINARY_ACTOR_BUNDLE:
        if CHEATS_PENDING_REFERENCES:
            raise ValueError('ordinary cheats/progression original reference rows await Root measurement: '
                             f'{list(CHEATS_PENDING_REFERENCES)}')
        if SESSION_PENDING_REFERENCES:
            raise ValueError('ordinary session original reference rows await Root measurement: '
                             f'{list(SESSION_PENDING_REFERENCES)}')
        if PRACTICE_PENDING_REFERENCES:
            raise ValueError('ordinary practice original reference rows await Root measurement: '
                             f'{list(PRACTICE_PENDING_REFERENCES)}')
        return PatchBundle(
            name=ORDINARY_ACTOR_BUNDLE,
            objects=list(OBJECT_CONTRACTS) + list(ORDINARY_OBJECT_CONTRACTS),
            replacements={**REPLACEMENTS, **ORDINARY_REPLACEMENTS},
            native_imports={**NATIVE_IMPORTS, **ORDINARY_NATIVE_IMPORTS},
            sources={**SOURCES, **ORDINARY_SOURCES},
            references=dict(ORDINARY_REFERENCES),
            extra_sources=tuple(ORDINARY_SOURCES.values()),
            file_symbols=tuple(source.rsplit('/', 1)[-1] for source in ORDINARY_SOURCES.values()),
            literal_sections=(*LITERAL_SECTIONS, ACTOR_LITERAL_SECTION, *ORDINARY_HUD_LITERAL_SECTIONS,
                              MUSIC_LITERAL_SECTION, CAMERA_LITERAL_SECTION),
            storage={**RENDER_STORAGE, **MUSIC_STORAGE},
            operations=tuple(PATCH_ONLY_OPERATIONS))
    raise ValueError(f'unknown patch image bundle: {bundle!r}')


def music_selected(image):
    """True only for an image selecting the music role with its literal pool and both stored objects; partial or
    role-less music presence is refused."""
    role = MUSIC_STEM in {row['stem'] for row in image.objects}
    present = [MUSIC_LITERAL_SECTION in image.literal_sections,
               *(image.storage.get(section) == entry for section, entry in MUSIC_STORAGE.items())]
    if any(present) != role or all(present) != role:
        raise ValueError('ordinary music sections differ from the image role')
    return role


def camera_selected(image):
    """True only for an image selecting the camera role with its literal pool, its whole replacement and all four
    native transports; partial or role-less camera presence is refused. The camera adds no guest storage."""
    role = CAMERA_STEM in {row['stem'] for row in image.objects}
    present = [CAMERA_LITERAL_SECTION in image.literal_sections,
               *(image.replacements.get(name) == ORIGINAL_PROVIDERS[name].identity for name in CAMERA_OWNER_BYTES),
               *(image.native_imports.get(name) == slot for name, slot in CAMERA_IMPORT.items())]
    if any(present) != role or all(present) != role:
        raise ValueError('ordinary camera sections differ from the image role')
    return role


def cutscene_selected(image):
    """True only for an image selecting the cutscene role with its whole replacement and all six native transports;
    partial or role-less cutscene presence is refused. The cutscene adds no literal pool and no guest storage."""
    role = CUTSCENE_STEM in {row['stem'] for row in image.objects}
    present = [*(image.replacements.get(name) == ORIGINAL_PROVIDERS[name].identity for name in CUTSCENE_OWNER_BYTES),
               *(image.native_imports.get(name) == slot for name, slot in CUTSCENE_IMPORT.items())]
    if any(present) != role or all(present) != role:
        raise ValueError('ordinary cutscene owner/transports differ from the image role')
    return role


def cheats_selected(image):
    """True only for an image selecting both cheats/progression roles, the session reader that answers their tick,
    the Practice operation (O15c), exactly their four patch-only operations and all their ordinary-only transports; partial or role-less presence is
    refused. They add no literal pool or storage."""
    stems = {row['stem'] for row in image.objects}
    role = CHEATS_STEM in stems
    present = [PROGRESSION_STEM in stems, PRACTICE_STEM in stems, SESSION_STEM in stems,
               tuple(image.operations) == tuple(PATCH_ONLY_OPERATIONS),
               *(image.native_imports.get(name) == slot for name, slot in CHEATS_OPERATION_IMPORTS.items())]
    if any(present) != role or all(present) != role or (not role and image.operations):
        raise ValueError('ordinary cheats/progression operations differ from the image role')
    return role


def restoration_rows(image):
    """The image's native restoration rows, by original section ROM then offset, for the semantic record and the
    generated original_replacements.inc. Each names its whole replacement provider, the original ELF symbol it
    restores (the core1 alias restores osInitialize) and that original's section ROM, RAM base and extent, offset
    and original size. Overlay sections share RAM base 0x80800000; only ROM selects one. A runtime section-table
    index is never derived here."""
    rows = []
    for provider in image.replacements:
        original = ORIGINAL_PROVIDERS[provider]
        section = ORIGINAL_SECTIONS[original.section]
        rows.append(dict(provider=provider, original_symbol=original.symbol, section=original.section,
                         section_rom=section.rom, section_ram=section.base, section_size=section.size,
                         offset=original.offset, address=original.address, size=original.size))
    return sorted(rows, key=lambda row: (row['section_rom'], row['offset']))


def original_replacements_inc(restorations):
    """The initializer-only native restoration rows, from the semantic record's restorations. Each row is the
    original section {rom_addr, ram_addr, size}, then the provider FuncEntry {func, offset, rom_size}."""
    lines = ['/* Generated by tools/prepare_heap_patch.py from module-semantic.json restorations; '
             'initializer rows only. */\n']
    for row in restorations:
        lines.append(f'{{{{0x{row["section_rom"]:08X}u, 0x{row["section_ram"]:08X}u, '
                     f'0x{row["section_size"]:08X}u}}, {{{row["provider"]}, 0x{row["offset"]:08X}u, '
                     f'0x{row["size"]:08X}u}}}}, /* {row["original_symbol"]} in {row["section"]} */\n')
    return ''.join(lines)


def object_parameters(row):
    """Collect the symbols and storage used to validate one patch object."""
    imports = set(row['imports'])

    data_names = set()
    for name in imports:
        if (name.startswith('D_')
                or name in INITIALIZE_DATA
                or name == 'widescreen_enabled'
                or name in CUSTOM_DATA):
            data_names.add(name)

    data = {name: REFERENCE_ADDRESSES.get(name) for name in data_names}

    calls = imports - data_names

    storage = {}
    for section, entry in RENDER_STORAGE.items():
        row_stem = row['stem']        # read before entry[0], as the original does
        if entry[0] == 'tooie_gfx_pools':
            owner_stem = 'graphics_buffers'
        else:
            owner_stem = 'family'
        if row_stem == owner_stem:
            storage[section] = entry
    if row['stem'] == MUSIC_STEM:
        storage.update(MUSIC_STORAGE)

    native = {name: address for name, address in {**NATIVE_IMPORTS, **ORDINARY_NATIVE_IMPORTS}.items()
              if name in imports}

    functions = row['functions']
    return data, functions, calls, storage, native


def linked_parameters(bundle=CANONICAL_BUNDLE):
    """Collect the data symbols, definitions and external calls in the linked image."""
    image = bundle_parameters(bundle)
    definitions = set(image.replacements) | set(image.operations)

    all_imports = set()
    for row in image.objects:
        for name in row['imports']:
            all_imports.add(name)

    data_names = set()
    for row in image.objects:
        for name in object_parameters(row)[0]:
            data_names.add(name)

    data = {name: REFERENCE_ADDRESSES.get(name) for name in data_names}

    calls = all_imports - data_names
    return data, definitions, calls
