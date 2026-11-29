#!/usr/bin/env python3
'''Extract the actual cull/LOD operation fixture input. The result is NOT an operation pass.

usage:
  extract_cull_lod_operation.py --source-sha256 HEX --image-sha256 HEX --elf-sha256 HEX --bindings-sha256 HEX
                                [--receipt JSON --receipt-sha256 HEX] BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR

Every raw input is authenticated against a root-reviewed fixed lowercase SHA256 before extraction. The bindings JSON
is the root-normalized measured closure (status MEASURED_CULL_CLOSURE_NOT_OPERATION_PASS) and must pin the same
boot.c/boot.bin/boot.elf. The template status ROOT_BINDING_REQUIRED_NOT_EXTRACTABLE and any ROOT_REQUIRED value are
refused. Nothing is learned at run time, defaulted, or inferred from function names.

Current-candidate facts are this run's: each subject's address, bytes and section from boot.elf and its frame from its
generated body (the measured frames feed the stack shape). Each owner is its own non-overlapping extent in the one
.recomp_force_patch of boot.elf; order and gaps are unconstrained. With --receipt (the same-run producer receipt, which
must record this boot triple), each owner's linked address is the cull object's same-link contribution start plus its
object offset, with its object bytes and frame, and the current
authored source digests are recorded. The bindings' addresses, bytes, frames, stack values, source digests and the
object37 facts are historical provenance only. The ordered direct calls, the services, the component boundary, the
data views, the relocation map, the fixture shape and the import/semantic checks stay independent.

Subjects (10, roster order): the eight approved owners, then tooie_bk_lod_distance and tooie_bk_bbox_visible.
Boundaries (never subjects): the 13 original services and the same-image component func_800DE2A4.

Outputs, all or none (only these names, and their .tmp files, are ever removed):
  cull_fixture_owners.inc        8 actual owner bodies, byte-unchanged; include inside namespace candidate
  cull_fixture_helpers.inc       2 actual helper bodies, byte-unchanged; include inside namespace actual_helpers
  cull_fixture_declarations.inc  10 exact RECOMP_FUNC prototypes; include inside namespace candidate
  cull_fixture_externals.inc     extern "C" prototypes: 13 original services, then the component boundary
  cull_fixture_layout.h          image, counts, addresses, frames, stack shape, data addresses, field offsets
  cull_fixture_relocations.inc   CULL_FIXTURE_RELOCATION(index, base, bytes) rows, or a comment only
  cull_fixture.bin               the authenticated authored image, unchanged
  cull_fixture_manifest.json     EXTRACTED_CULL_FIXTURE_INPUT_NOT_OPERATION_PASS, executed=false
'''

import argparse
import collections
import hashlib
import json
import os
import re
import struct
import sys
import types
from pathlib import Path


LIBRARY = Path(__file__).resolve().with_name('extract_heap_realloc.py')

TEMPLATE_STATUS = 'ROOT_BINDING_REQUIRED_NOT_EXTRACTABLE'
BINDINGS_STATUS = 'MEASURED_CULL_CLOSURE_NOT_OPERATION_PASS'
OUTPUT_STATUS = 'EXTRACTED_CULL_FIXTURE_INPUT_NOT_OPERATION_PASS'
ROOT_REQUIRED_MARKERS = ('ROOT_REQUIRED', 'ROOT_BINDING_REQUIRED')

# Historical provenance (never a current-candidate pin): the reviewed authored source identities and the isolated
# object37 measurement the bindings were made from. The bindings must still record exactly these (custody of the oracle
# file); the current source and object digests come from the same-run receipt.
SOURCE_INPUTS = {
    'patches/model_cull_lod.c': '7a49f491127cf7b5db3a3a8d27e6761e2119a84ff2aa8984775688b0b58f3e22',
    'patches/model_cull_lod.h': '0214e1787193eefa01858d8ab732af680c072082562ca8ff8f7b020398024017',
}
CULL_OBJECT_SHA256 = '8c0e835a61389672a1cdb15ad9db0febe183b8be0ed66d9ea4d7002c5775a0fa'
PROFILE = {'TOOIE_BK_PIPELINE': 1, 'TOOIE_ACTOR_PALETTE': 1, 'TOOIE_PRE_BACKGROUND': 1}
# The producer receipt's cull object record (prepare_bk_model._cull_compile under receipt['objects']).
CULL_UNIT = 'model_cull_lod'

# Authored patch image origin; the image extent is root-bound. Synthetic guest RAM is 16 MiB from RAM_BASE.
IMAGE_ORIGIN = 0x80801000
RAM_BASE = 0x80000000
RAM_BYTES = 0x1000000

OWNERS = ('func_800DD214', 'func_800DD2E8', 'func_800DD37C', 'func_800DDC28', 'func_800DDD14', 'func_800DDDC4',
          'func_800DDF14', 'func_800DDFA0')
HELPERS = ('tooie_bk_lod_distance', 'tooie_bk_bbox_visible')
NAMES = OWNERS + HELPERS
# TOOIE_CULL_LOD_OWNER places every owner in .recomp_force_patch; the helper section is root-bound.
OWNER_SECTION = '.recomp_force_patch'

# Historical object37 facts per owner (provenance and the bindings' internal consistency, never a current-ELF pin):
# (offset in that object's owner section, bytes, frame bytes, direct call multiplicities).
OBJECT37 = {
    'func_800DD214': (0, 256, 40, {'func_800DE2A4': 2, 'func_800193C4': 1, 'func_800EEB40': 1,
                                   'tooie_bk_lod_distance': 1}),
    'func_800DD2E8': (256, 196, 40, {'func_800DC580': 1, 'func_800EEB40': 1, 'tooie_bk_lod_distance': 1,
                                     'func_800DE2A4': 1}),
    'func_800DD37C': (452, 196, 40, {'func_800DC5BC': 1, 'func_800EEB40': 1, 'tooie_bk_lod_distance': 1,
                                     'func_800DE2A4': 1}),
    'func_800DDC28': (648, 272, 56, {'func_800E3D0C': 1, 'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}),
    'func_800DDD14': (920, 232, 72, {'func_800EE88C': 2, 'func_800EF334': 2, 'func_800EF04C': 2,
                                     'func_800E3D0C': 1, 'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}),
    'func_800DDDC4': (1152, 312, 56, {'func_800EE88C': 1, 'func_800ADE2C': 1, 'func_80019AA0': 1,
                                      'func_80019224': 2, 'mlMtxPop': 1, 'func_800EF334': 1, 'func_800E3E8C': 1,
                                      'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}),
    'func_800DDF14': (1464, 188, 56, {'func_800EE88C': 1, 'func_800EF334': 1, 'func_800E3E8C': 1,
                                      'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}),
    'func_800DDFA0': (1652, 204, 56, {'func_800EE88C': 1, 'func_800EF334': 1, 'func_800EF04C': 1,
                                      'func_800E3E8C': 1, 'tooie_bk_bbox_visible': 1, 'func_800DE2A4': 1}),
}

ORIGINAL_SERVICES = ('func_80019224', 'func_800193C4', 'func_80019AA0', 'func_800ADE2C', 'func_800DC580',
                     'func_800DC5BC', 'func_800E3D0C', 'func_800E3E8C', 'func_800EE88C', 'func_800EEB40',
                     'func_800EF04C', 'func_800EF334', 'mlMtxPop')
COMPONENT = 'func_800DE2A4'
COMPONENT_ORIGINAL_VRAM = 0x800DE2A4
COMPONENT_SECTION = '.recomp_force_patch'
OWNER_CALLEES = frozenset(ORIGINAL_SERVICES + HELPERS + (COMPONENT,))

# Original data views in the required binding order: (name, source view kind, source view bytes, section or None).
# D_8012C948 is the 0x3C render-context prefix (model_layout.h): the owners read scale +0, the position POINTER +4
# and the animation POINTER +0x20. D_8012CE58 is address-only: it is passed to func_80019AA0 and not read here.
DATA_VIEWS = (
    ('D_8012C948', 'render_context', 0x3C, None),
    ('D_8012CA38', 'ordinal_pair', 4, '.core2_bss'),
    ('D_8012CE58', 'address_only', 0, None),
    ('D_8012CE98', 'vector3', 12, '.core2_bss'),
    ('D_8012CF60', 'vector3', 12, '.core2_bss'),
    ('D_8012CF70', 'vector3', 12, '.core2_bss'),
    ('D_8012CF80', 'vector3', 12, '.core2_bss'),
)

# Source-backed field offsets for the host fixture (pinned model_cull_lod.h, model_geometry.h, model_layout.h).
# The host must use these instead of compiling the guest-only MIPS headers.
FIELD_OFFSETS = (
    ('CULL_CONTEXT_SCALE_OFFSET', 0x00),
    ('CULL_CONTEXT_POSITION_POINTER_OFFSET', 0x04),
    ('CULL_CONTEXT_ANIMATION_POINTER_OFFSET', 0x20),
    ('CULL_ORDINAL_REQUESTED_OFFSET', 0x00),
    ('CULL_ORDINAL_RUNNING_OFFSET', 0x02),
    ('CULL_LOD_MAXIMUM_OFFSET', 0x08),
    ('CULL_LOD_MINIMUM_OFFSET', 0x0C),
    ('CULL_LOD_POINT_OFFSET', 0x10),
    ('CULL_LOD_CHILD_OFFSET', 0x1C),
    ('CULL_LOD_VIEW_BYTES', 0x20),
    ('CULL_BOX_MINIMUM_OFFSET', 0x08),
    ('CULL_BOX_MAXIMUM_OFFSET', 0x0E),
    ('CULL_BOX_CHILD_OFFSET', 0x14),
    ('CULL_BOX_VIEW_BYTES', 0x18),
    ('CULL_SPHERE_CENTER_OFFSET', 0x08),
    ('CULL_SPHERE_RADIUS_OFFSET', 0x0E),
    ('CULL_SPHERE_CHILD_OFFSET', 0x10),
    ('CULL_SPHERE_BONE_OFFSET', 0x12),
    ('CULL_SPHERE_VIEW_BYTES', 0x14),
    ('CULL_BUFFERS_GFX_OFFSET', 0x00),
    ('CULL_BUFFERS_MTX_OFFSET', 0x04),
    ('CULL_BUFFERS_BYTES', 0x08),
)

# Finite fixture shape: two active owners (outer plus one nested at the component double). Not a game bound.
MAX_ACTIVE_OWNERS = 2
INCOMING_HOME_BYTES = 16

KEYS = ('source', 'image', 'elf', 'bindings')
METAVARS = {'source': 'BOOT_C', 'image': 'BOOT_BIN', 'elf': 'BOOT_ELF', 'bindings': 'BINDINGS_JSON'}
PIN_LABELS = {'source': 'boot.c', 'image': 'boot.bin', 'elf': 'boot.elf'}

OUTPUTS = ('cull_fixture_owners.inc', 'cull_fixture_helpers.inc', 'cull_fixture_declarations.inc',
           'cull_fixture_externals.inc', 'cull_fixture_layout.h', 'cull_fixture_relocations.inc',
           'cull_fixture.bin', 'cull_fixture_manifest.json')
MANIFEST = 'cull_fixture_manifest.json'
IMAGE_OUTPUT = 'cull_fixture.bin'

TOP_LEVEL_KEYS = ('status', 'pins', 'source_inputs', 'cull_object_sha256', 'profile', 'image_origin', 'image_bytes',
                  'roots', 'functions', 'original_services', 'component_boundaries', 'original_data_views',
                  'relocation_sections', 'direct_stack_bound', 'direct_deepest_chain', 'fixture_shape', 'limits')
FUNCTION_KEYS = ('elf_symbol', 'address', 'bytes', 'section', 'frame_bytes', 'direct_calls', 'indirect_calls',
                 'body_sha256')
COMPONENT_KEYS = ('role', 'original_vram', 'linked_address', 'section', 'body_extracted')
DATA_VIEW_KEYS = ('name', 'address', 'source_view', 'source_view_bytes', 'symbol_size', 'section',
                  'whole_allocation_claim', 'provenance')
RELOCATION_KEYS = ('index', 'base', 'bytes')
SHAPE_KEYS = ('max_active_owners', 'incoming_home_bytes', 'stack_bytes')
# The ten bodies are bound to zero indirect calls; any dynamic or special emission form is unexpected.
FORBIDDEN_BODY_TOKENS = ('LOOKUP_FUNC', 'get_function', 'switch_error', 'do_break', 'recomp_syscall_handler')

SIGNATURE = 'RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)'
EXTERN_SIGNATURE = 'extern "C" void {}(uint8_t* rdram, recomp_context* ctx);'

_DIGEST = re.compile(r'[0-9a-f]{64}')
_R29_WRITE = re.compile(r'ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)')
_R29_ADJUST = re.compile(r'(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$')
_FP_CAPTURE = re.compile(r'(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$')
_FP_RESTORE = re.compile(r'(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$')
_CALL_SITE = re.compile(r'\(rdram, ctx\)')
_DIRECT_CALL = re.compile(r'(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$')
_RELOC_USE = re.compile(r'RELOC_(HI|LO)16\(([0-9]+), (0[xX][0-9A-Fa-f]+|[0-9]+)\)')
_RELOC_TOKEN = re.compile(r'RELOC_')

Section = collections.namedtuple('Section', 'name kind flags address offset size')
Symbol = collections.namedtuple('Symbol', 'value size info index')
EM_MIPS = 8
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHF_ALLOC = 2
SHF_EXECINSTR = 4
STT_FUNC = 2

BACKSLASH = chr(92)
QUOTE = chr(34)


class ExtractError(RuntimeError):
    '''A validation failure; every output of this extractor is removed.'''


def fail(message):
    raise ExtractError(message)


def sha256_hex(data):
    return hashlib.sha256(data).hexdigest()


def require_digest(label, value):
    if not isinstance(value, str) or not _DIGEST.fullmatch(value):
        fail(f'{label} must be a lowercase 64-digit hex SHA256, got {value!r}')


def authenticate(label, data, expected):
    actual = sha256_hex(data)
    if actual != expected:
        fail(f'{label} SHA256 {actual} differs from pin {expected}')


def require_int(label, value, minimum):
    if type(value) is not int or value < minimum:
        fail(f'{label} must be an integer >= {minimum}, got {value!r}')


def require_text(label, value):
    if not isinstance(value, str) or not value.strip():
        fail(f'{label} must be a nonempty string, got {value!r}')


def require_exact_keys(label, mapping, required, optional=()):
    if not isinstance(mapping, dict):
        fail(f'{label} must be a JSON object')
    present = set(mapping)
    missing = sorted(set(required) - present)
    unexpected = sorted(present - set(required) - set(optional))
    if missing or unexpected:
        fail(f'{label}: missing keys {missing}, unexpected keys {unexpected}')


def definition_pattern(name):
    '''The canonical library's definition line for name.'''
    return re.compile(r'(?m)^RECOMP_FUNC void ' + re.escape(name) +
                      r'\(uint8_t\* rdram, recomp_context\* ctx\) \{')


def parse_number(text):
    if text[:2] in ('0x', '0X'):
        return int(text[2:], 16)
    return int(text, 10)


def align16(value):
    return (value + 15) // 16 * 16


# ---- Canonical extractor (current sibling bytes) and source text ----

def load_library():
    '''Execute the explicitly located current sibling from one read (no search-path import); return the module and
    the SHA256 of exactly those executing bytes.'''
    data = LIBRARY.read_bytes()
    module = types.ModuleType('extract_heap_realloc_current')
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), 'exec'), module.__dict__)
    if not callable(getattr(module, 'extract', None)):
        fail('extract_heap_realloc.py defines no extract()')
    return module, sha256_hex(data)


def decode_source(data):
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError as error:
        fail(f'boot.c is not UTF-8: {error}')
    # The canonical library's universal-newline convention.
    return text.replace('\r\n', '\n').replace('\r', '\n')


# ---- Bindings ----

def reject_duplicate_keys(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            fail(f'bindings JSON repeats key {key!r}')
        result[key] = value
    return result


def reject_constant(name):
    fail(f'bindings JSON uses the non-finite constant {name}')


def find_root_required(value, where):
    if isinstance(value, dict):
        for key, item in value.items():
            find_root_required(key, where + ' key')
            find_root_required(item, f'{where}.{key}')
    elif isinstance(value, list):
        for index, item in enumerate(value):
            find_root_required(item, f'{where}[{index}]')
    elif isinstance(value, str):
        for marker in ROOT_REQUIRED_MARKERS:
            if marker in value:
                fail(f'{where} is still {value!r}; root must supply the measured value')


def load_bindings(data):
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError as error:
        fail(f'bindings JSON is not UTF-8: {error}')
    try:
        bindings = json.loads(text, object_pairs_hook=reject_duplicate_keys, parse_constant=reject_constant)
    except json.JSONDecodeError as error:
        fail(f'bindings JSON is malformed: {error}')
    if not isinstance(bindings, dict):
        fail('bindings JSON is not an object')
    status = bindings.get('status')
    if status == TEMPLATE_STATUS:
        fail(f'bindings JSON is the {TEMPLATE_STATUS} template; root must supply the measured connected bindings')
    if status != BINDINGS_STATUS:
        fail(f'bindings status {status!r} is not {BINDINGS_STATUS}')
    find_root_required(bindings, 'bindings')
    return bindings


def check_identity(bindings, digests):
    '''Pins bind the same raw inputs; source, object, profile, roster and service identities are the approved ones.'''
    require_exact_keys('bindings', bindings, TOP_LEVEL_KEYS, ('final_required_status',))
    if 'final_required_status' in bindings:
        final_status = bindings['final_required_status']
        if final_status != BINDINGS_STATUS:
            fail(f'bindings final_required_status {final_status!r} is not {BINDINGS_STATUS}')
    pins = bindings['pins']
    require_exact_keys('bindings pins', pins, tuple(PIN_LABELS.values()))
    # The recorded boot triple is measurement provenance; the files are pinned by the same-run CLI digests.
    source_inputs = bindings['source_inputs']
    require_exact_keys('bindings source_inputs', source_inputs, tuple(SOURCE_INPUTS))
    for path, digest in SOURCE_INPUTS.items():
        bound = source_inputs[path]
        if bound != digest:
            fail(f'bindings source input {path} {bound!r} is not the approved {digest}')
    object_digest = bindings['cull_object_sha256']
    if object_digest != CULL_OBJECT_SHA256:
        fail(f'bindings cull_object_sha256 {object_digest!r} is not the measured object37 {CULL_OBJECT_SHA256}')
    profile = bindings['profile']
    require_exact_keys('bindings profile', profile, tuple(PROFILE))
    for key, value in PROFILE.items():
        bound = profile[key]
        if type(bound) is not int or bound != value:
            fail(f'bindings profile {key} is {bound!r}, the measured profile requires {value}')
    roots = bindings['roots']
    if roots != list(NAMES):
        fail(f'bindings roots {roots!r} differ from the exact ordered ten-name roster')
    services = bindings['original_services']
    if services != list(ORIGINAL_SERVICES):
        fail(f'bindings original_services {services!r} differ from the exact ordered thirteen services')
    origin = bindings['image_origin']
    require_int('bindings image_origin', origin, 0)
    if origin != IMAGE_ORIGIN:
        fail(f'bindings image_origin 0x{origin:08X} is not 0x{IMAGE_ORIGIN:08X}')
    require_int('bindings image_bytes', bindings['image_bytes'], 4)
    require_text('bindings limits', bindings['limits'])


def check_function_rows(bindings):
    '''Ten exact function rows. The owners' recorded bytes, frames and call multiplicities agree with object37 (the
    bindings' own historical consistency, not a current-candidate fact); recorded addresses, and so relative offsets,
    are provenance only. Current placement, bytes and frames are measured (check_owner_placement, extract_bodies).'''
    functions = bindings['functions']
    require_exact_keys('bindings functions', functions, NAMES)
    rows = {}
    for name in NAMES:
        row = functions[name]
        label = f'bindings functions {name}'
        require_exact_keys(label, row, FUNCTION_KEYS)
        if row['elf_symbol'] != name:
            fail(f'{label} elf_symbol {row["elf_symbol"]!r} is not {name}')
        require_int(label + ' address', row['address'], 1)
        require_int(label + ' bytes', row['bytes'], 4)
        require_int(label + ' frame_bytes', row['frame_bytes'], 0)
        require_text(label + ' section', row['section'])
        require_digest(label + ' body_sha256', row['body_sha256'])
        address = row['address']
        size = row['bytes']
        if address % 4 != 0 or size % 4 != 0:
            fail(f'{label} address 0x{address:08X} or bytes {size} is not word aligned')
        calls = row['direct_calls']
        if not isinstance(calls, list):
            fail(f'{label} direct_calls must be an ordered list')
        for callee in calls:
            if not isinstance(callee, str):
                fail(f'{label} direct_calls entry {callee!r} is not a name')
        if row['indirect_calls'] != []:
            fail(f'{label} indirect_calls must be the empty list')
        if name in OBJECT37:
            _offset, object_bytes, object_frame, multiplicities = OBJECT37[name]
            if row['section'] != OWNER_SECTION:
                fail(f'{label} section {row["section"]!r} is not {OWNER_SECTION}')
            if size != object_bytes:
                fail(f'{label} bytes {size} differ from object37 {object_bytes}')
            if row['frame_bytes'] != object_frame:
                fail(f'{label} frame_bytes {row["frame_bytes"]} differ from object37 {object_frame}')
            if collections.Counter(calls) != collections.Counter(multiplicities):
                fail(f'{label} direct call multiplicities differ from object37')
        else:
            if calls:
                fail(f'{label} helper direct_calls must be empty, got {calls!r}')
        rows[name] = row
    return rows


def check_component_row(bindings):
    boundaries = bindings['component_boundaries']
    require_exact_keys('bindings component_boundaries', boundaries, (COMPONENT,))
    row = boundaries[COMPONENT]
    label = f'bindings component_boundaries {COMPONENT}'
    require_exact_keys(label, row, COMPONENT_KEYS)
    require_text(label + ' role', row['role'])
    vram = row['original_vram']
    if type(vram) is not int or vram != COMPONENT_ORIGINAL_VRAM:
        fail(f'{label} original_vram {vram!r} is not 0x{COMPONENT_ORIGINAL_VRAM:08X}')
    require_int(label + ' linked_address', row['linked_address'], 1)
    if row['section'] != COMPONENT_SECTION:
        fail(f'{label} section {row["section"]!r} is not {COMPONENT_SECTION}')
    if row['body_extracted'] is not False:
        fail(f'{label} body_extracted must be false: the component body is not a subject here')
    return row


def check_data_view_rows(bindings):
    '''Seven exact source-backed views; addresses are the source names, never allocation claims.'''
    views = bindings['original_data_views']
    if not isinstance(views, list) or len(views) != len(DATA_VIEWS):
        fail(f'bindings original_data_views must list exactly {len(DATA_VIEWS)} views')
    rows = []
    for row, expected in zip(views, DATA_VIEWS):
        name, view, view_bytes, section = expected
        label = f'bindings original_data_views {name}'
        require_exact_keys(label, row, DATA_VIEW_KEYS)
        found_name = row['name']
        if found_name != name:
            fail(f'bindings original_data_views order: found {found_name!r} where {name} is required')
        address = int(name[2:], 16)
        require_int(label + ' address', row['address'], 0)
        if row['address'] != address:
            fail(f'{label} address 0x{row["address"]:08X} is not the source identity 0x{address:08X}')
        if row['source_view'] != view:
            fail(f'{label} source_view {row["source_view"]!r} is not {view!r}')
        bound_bytes = row['source_view_bytes']
        if type(bound_bytes) is not int or bound_bytes != view_bytes:
            fail(f'{label} source_view_bytes {bound_bytes!r} is not the source view {view_bytes}')
        require_int(label + ' symbol_size', row['symbol_size'], 0)
        require_text(label + ' section', row['section'])
        if section is not None and row['section'] != section:
            fail(f'{label} section {row["section"]!r} is not {section}')
        if row['whole_allocation_claim'] is not False:
            fail(f'{label} whole_allocation_claim must be false')
        require_text(label + ' provenance', row['provenance'])
        rows.append(row)
    return rows


def check_relocation_rows(bindings):
    '''The root-declared finite map: section index -> (base, bytes). An explicit empty list is allowed.'''
    entries = bindings['relocation_sections']
    if not isinstance(entries, list):
        fail('bindings relocation_sections must be an explicit list (empty when the bodies use no RELOC)')
    declared = {}
    for entry in entries:
        require_exact_keys('bindings relocation_sections entry', entry, RELOCATION_KEYS)
        require_int('bindings relocation_sections index', entry['index'], 0)
        require_int('bindings relocation_sections base', entry['base'], 1)
        require_int('bindings relocation_sections bytes', entry['bytes'], 1)
        index = entry['index']
        if index in declared:
            fail(f'bindings relocation_sections repeats index {index}')
        declared[index] = (entry['base'], entry['bytes'])
    return declared


def check_shape_rows(bindings):
    shape = bindings['fixture_shape']
    require_exact_keys('bindings fixture_shape', shape, SHAPE_KEYS)
    owners = shape['max_active_owners']
    if type(owners) is not int or owners != MAX_ACTIVE_OWNERS:
        fail(f'bindings fixture_shape max_active_owners {owners!r} is not {MAX_ACTIVE_OWNERS}')
    homes = shape['incoming_home_bytes']
    if type(homes) is not int or homes != INCOMING_HOME_BYTES:
        fail(f'bindings fixture_shape incoming_home_bytes {homes!r} is not {INCOMING_HOME_BYTES}')
    require_int('bindings fixture_shape stack_bytes', shape['stack_bytes'], 1)
    require_int('bindings direct_stack_bound', bindings['direct_stack_bound'], 0)
    chain = bindings['direct_deepest_chain']
    if not isinstance(chain, list) or not chain:
        fail('bindings direct_deepest_chain must be a nonempty ordered list')
    for name in chain:
        if name not in NAMES:
            fail(f'bindings direct_deepest_chain names {name!r}, which is not an authored subject')


# ---- Authenticated ELF32BE MIPS ----

def read_cstring(data, start, limit):
    if start >= limit or limit > len(data):
        fail('boot.elf string offset is outside its string table')
    end = data.find(b'\0', start, limit)
    if end < 0:
        fail('boot.elf string is unterminated')
    return data[start:end].decode('ascii', 'replace')


def parse_elf(elf):
    '''Return named section headers and every symbol (value, size, info, section index) by name.'''
    if len(elf) < 0x34 or elf[:6] != b'\x7fELF\x01\x02':
        fail('boot.elf is not ELF32 big-endian')
    machine = struct.unpack_from('>H', elf, 0x12)[0]
    if machine != EM_MIPS:
        fail(f'boot.elf machine {machine} is not MIPS ({EM_MIPS})')
    section_offset = struct.unpack_from('>I', elf, 0x20)[0]
    entry_size, count, names_index = struct.unpack_from('>HHH', elf, 0x2E)
    if entry_size != 40 or count == 0 or names_index >= count or section_offset + count * 40 > len(elf):
        fail('boot.elf section header table is malformed')
    headers = []
    for index in range(count):
        headers.append(struct.unpack_from('>10I', elf, section_offset + index * 40))
    names_header = headers[names_index]
    names_start = names_header[4]
    names_end = names_header[4] + names_header[5]
    sections = []
    for header in headers:
        name = read_cstring(elf, names_start + header[0], names_end)
        sections.append(Section(name, header[1], header[2], header[3], header[4], header[5]))
    symbols = collections.defaultdict(list)
    for header in headers:
        if header[1] != SHT_SYMTAB:
            continue
        if header[9] != 16 or header[6] >= count or header[4] + header[5] > len(elf) or header[5] % 16 != 0:
            fail('boot.elf symbol table is malformed')
        strings = headers[header[6]]
        strings_start = strings[4]
        strings_end = strings[4] + strings[5]
        for offset in range(header[4], header[4] + header[5], 16):
            name_offset, value, size, info, _other, index = struct.unpack_from('>IIIBBH', elf, offset)
            name = read_cstring(elf, strings_start + name_offset, strings_end)
            symbols[name].append(Symbol(value, size, info, index))
    if not symbols:
        fail('boot.elf has no symbol table')
    return sections, symbols


def defined_symbols(symbols, name):
    found = []
    for symbol in symbols.get(name, ()):
        if symbol.index != 0:
            found.append(symbol)
    return found


def check_code_extent(elf, image, sections, symbols, name, section_name):
    '''One defined STT_FUNC symbol (returned) in the named allocated executable section, inside the image and whose
    file extent is inside boot.elf. Raw ELF code bytes are not compared with boot.bin: the pinned N64Recomp resolves
    original-data HI16/LO16 references into the output image, so they legitimately differ; root reconciles those
    fixups separately. Bound address/bytes are recorded provenance only.'''
    defined = defined_symbols(symbols, name)
    if len(defined) != 1:
        fail(f'ELF symbol {name} has {len(defined)} defined entries, expected exactly one')
    symbol = defined[0]
    # Same-run placement from boot.elf; the bound address/bytes are recorded provenance only.
    address, size = symbol.value, symbol.size
    if size == 0 or address % 4 or size % 4:
        fail(f'ELF symbol {name} at 0x{address:08X}+{size} is not a nonempty word-aligned extent')
    if symbol.info & 0xF != STT_FUNC:
        fail(f'ELF symbol {name} is not a function symbol')
    if symbol.index >= len(sections):
        fail(f'ELF symbol {name} is not in an ordinary section')
    section = sections[symbol.index]
    if section.name != section_name:
        fail(f'ELF symbol {name} is in section {section.name!r}, bound {section_name!r}')
    if section.kind != SHT_PROGBITS or (section.flags & (SHF_ALLOC | SHF_EXECINSTR)) != (SHF_ALLOC | SHF_EXECINSTR):
        fail(f'ELF section {section.name} of {name} is not allocated executable code')
    if address < section.address or address + size > section.address + section.size:
        fail(f'ELF symbol {name} extent is outside its section {section.name}')
    if address < IMAGE_ORIGIN or address + size > IMAGE_ORIGIN + len(image):
        fail(f'{name} extent 0x{address:08X}+{size} is outside the authored image')
    file_start = section.offset + (address - section.address)
    if file_start + size > len(elf):
        fail(f'ELF symbol {name} file extent is outside boot.elf')
    return address, size


def check_no_overlap(extents, what):
    ordered = sorted(extents)
    for previous, current in zip(ordered, ordered[1:]):
        if current[0] < previous[1]:
            fail(f'{what}: {previous[2]} and {current[2]} overlap')


def check_receipt(path, expected, digests):
    '''The same-run producer receipt, authenticated by --receipt-sha256; it must record this boot triple. Returns the
    current cull object's measured owner order, bytes, offsets and frames, its digest and its authored source custody
    (prepare_bk_model._cull_compile), and its same-link .recomp_force_patch contribution (map start and extent, padding
    included; prepare_bk_model.cull_linked under receipt['model']). These are current-candidate facts, never an oracle.'''
    require_digest('--receipt-sha256', expected)
    data = path.read_bytes()
    authenticate(f'receipt {path.name}', data, expected)
    try:
        receipt = json.loads(data.decode('utf-8'))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        fail(f'receipt is not UTF-8 JSON: {error}')
    outputs = receipt.get('outputs') if isinstance(receipt, dict) else None
    if not isinstance(outputs, dict) or any(outputs.get(label) != digests[key] for key, label in PIN_LABELS.items()):
        fail('the producer receipt does not record this boot triple; reconfigure')
    objects = receipt.get('objects')
    record = objects.get(CULL_UNIT) if isinstance(objects, dict) else None
    if not isinstance(record, dict):
        fail(f'the producer receipt records no {CULL_UNIT} object')
    try:
        order = list(record['force_order'])
        sizes = {name: record['sizes'][name] for name in OWNERS}
        offsets = {name: record['offsets'][name] for name in OWNERS}
        frames = {name: record['frames'][name]['frame'] for name in OWNERS}
        sources = {source_path: row['sha256'] for source_path, row in record['source_custody'].items()}
        object_sha256 = record['sha256']
        linked = receipt['model']['cull']
        contribution = {'ram': linked['ram'], 'bytes': linked['bytes'], 'section': linked['section']}
    except (KeyError, TypeError, AttributeError) as error:
        fail(f'receipt {CULL_UNIT} object facts are incomplete: {error!r}')
    if sorted(order) != sorted(OWNERS):
        fail(f'receipt {CULL_UNIT} force_order {order!r} is not the eight owners')
    for label, values in (('sizes', sizes), ('offsets', offsets), ('frames', frames)):
        for name, value in values.items():
            require_int(f'receipt {CULL_UNIT} {label} {name}', value, 0)
    missing = sorted(set(SOURCE_INPUTS) - set(sources))
    if missing:
        fail(f'receipt {CULL_UNIT} source custody lacks {missing}')
    for source_path, digest in sources.items():
        require_digest(f'receipt {CULL_UNIT} source {source_path}', digest)
    require_digest(f'receipt {CULL_UNIT} sha256', object_sha256)
    require_int(f'receipt {CULL_UNIT} contribution ram', contribution['ram'], 1)
    require_int(f'receipt {CULL_UNIT} contribution bytes', contribution['bytes'], 4)
    if contribution['section'] != OWNER_SECTION:
        fail(f'receipt {CULL_UNIT} contribution is in {contribution["section"]!r}, not {OWNER_SECTION}')
    return {'order': order, 'sizes': sizes, 'offsets': offsets, 'frames': frames,
            'object_sha256': object_sha256, 'source_sha256': sources,
            'contribution': {'ram': contribution['ram'], 'bytes': contribution['bytes']}}


def check_owner_placement(sections, rows, current):
    '''Each of the eight owners is its own measured extent in the one .recomp_force_patch of this boot.elf
    (check_code_extent; check_no_overlap rejects any overlap). Their order and the gaps between them are not constrained, and
    no aggregate run or intruder interval is formed: the producer attributes every function of the contribution to its
    declaring object. With the receipt, each owner's linked address is the cull object's same-link contribution start plus
    its section-relative object offset, with its object bytes, inside that contribution's map extent (padding included).
    Without the receipt (legacy) there is no contribution identity, so only membership and nonoverlap hold.'''
    matches = [index for index, section in enumerate(sections) if section.name == OWNER_SECTION]
    if len(matches) != 1:
        fail(f'boot.elf has {len(matches)} {OWNER_SECTION} sections, expected one')
    section = sections[matches[0]]
    ordered = sorted(OWNERS, key=lambda name: rows[name]['address'])
    placement = {'order': ordered,
                 'members': {name: {'address': rows[name]['address'], 'bytes': rows[name]['bytes']} for name in ordered}}
    if current is not None:
        base, extent = current['contribution']['ram'], current['contribution']['bytes']
        if base < section.address or base + extent > section.address + section.size:
            fail(f'the cull contribution 0x{base:08X}+{extent} is outside {OWNER_SECTION}')
        if ordered != current['order']:
            fail(f'boot.elf owner order {ordered} is not the current object order {current["order"]}')
        for name in OWNERS:
            offset, size = current['offsets'][name], current['sizes'][name]
            if rows[name]['bytes'] != size or rows[name]['address'] != base + offset or offset + size > extent:
                fail(f'{name}: boot.elf 0x{rows[name]["address"]:08X}+{rows[name]["bytes"]} is not the cull contribution '
                     f'start 0x{base:08X} + object offset {offset} with {size} bytes inside {extent}')
        placement['contribution'] = {'ram': base, 'bytes': extent}
    return placement


def check_service_symbols(symbols, image):
    image_end = IMAGE_ORIGIN + len(image)
    for name in ORIGINAL_SERVICES:
        for symbol in defined_symbols(symbols, name):
            if IMAGE_ORIGIN <= symbol.value < image_end:
                fail(f'original service {name} is defined inside the authored image at 0x{symbol.value:08X}')


def check_data_symbols(symbols, image, views):
    image_end = IMAGE_ORIGIN + len(image)
    extents = []
    for row in views:
        name = row['name']
        address = row['address']
        extent = max(row['source_view_bytes'], 1)
        if address < RAM_BASE or address + extent > RAM_BASE + RAM_BYTES:
            fail(f'original data view {name} is outside the 16 MiB synthetic RAM')
        if address < image_end and address + extent > IMAGE_ORIGIN:
            fail(f'original data view {name} overlaps the authored image')
        defined = defined_symbols(symbols, name)
        if len(defined) > 1:
            fail(f'ELF symbol {name} is defined more than once')
        if len(defined) == 1 and defined[0].value != address:
            fail(f'ELF symbol {name} is at 0x{defined[0].value:08X}, the bound view is 0x{address:08X}')
        extents.append((address, address + extent, name))
    check_no_overlap(extents, 'original data views')


def check_source_definitions(source):
    for name in ORIGINAL_SERVICES:
        if definition_pattern(name).search(source):
            fail(f'original service {name} is defined in boot.c; it must remain an external boundary')
    found = len(definition_pattern(COMPONENT).findall(source))
    if found != 1:
        fail(f'boot.c has {found} definitions of the same-image component {COMPONENT}, expected one')


# ---- Actual bodies, frames, calls and relocations ----

def measure_frame(name, body):
    '''Return the r29 frame in bytes: none, or one negative prologue adjustment with matching positive restores,
    optionally with the canonical retained frame pointer. Any other r29 write form is rejected.'''
    adjusts = _R29_ADJUST.findall(body)
    restores = len(_FP_RESTORE.findall(body))
    captures = len(_FP_CAPTURE.findall(body))
    writes = len(_R29_WRITE.findall(body))
    if writes != len(adjusts) + restores:
        fail(f'{name}: unexpected r29 write form')
    if not adjusts:
        if restores or captures:
            fail(f'{name}: frame pointer form without an r29 frame')
        return 0
    if captures > 1:
        fail(f'{name}: more than one frame pointer capture')
    if restores and not captures:
        fail(f'{name}: frame pointer restore without a capture')
    sizes = []
    for sign, digits in adjusts:
        magnitude = int(digits, 16)
        if sign:
            sizes.append(-magnitude)
        else:
            sizes.append(magnitude)
    frame = -sizes[0]
    if frame <= 0 or frame % 8 != 0:
        fail(f'{name}: unexpected r29 prologue {sizes[0]}')
    if sizes.count(-frame) != 1 or frame not in sizes[1:]:
        fail(f'{name}: unexpected r29 frame form {sizes}')
    for size in sizes:
        if size != frame and size != -frame:
            fail(f'{name}: unexpected r29 frame form {sizes}')
    return frame


def measure_calls(name, body):
    '''Ordered canonical direct calls; every (rdram, ctx) site is one, and every target is declared.'''
    for token in FORBIDDEN_BODY_TOKENS:
        if token in body:
            fail(f'{name}: unexpected dynamic or special call form {token}; zero indirect calls are bound')
    direct = _DIRECT_CALL.findall(body)
    sites = len(_CALL_SITE.findall(body))
    if len(direct) != sites:
        fail(f'{name}: {sites} (rdram, ctx) call sites but {len(direct)} canonical direct calls')
    if name in HELPERS:
        allowed = frozenset()
    else:
        allowed = OWNER_CALLEES
    for callee in direct:
        if callee not in allowed:
            fail(f'{name}: direct call target {callee} is not a declared service, helper or component boundary')
    return direct


def extract_bodies(library, source, rows, current):
    bodies = {}
    frames = {}
    calls = {}
    hashes = {}
    for name in NAMES:
        found = len(definition_pattern(name).findall(source))
        if found != 1:
            fail(f'boot.c has {found} canonical definitions of {name}, expected exactly one')
        body = library.extract(source, name, allowed=NAMES)
        if not body.startswith(SIGNATURE.format(name) + ' {') or not body.endswith('}\n'):
            fail(f'{name}: unexpected canonical definition form')
        row = rows[name]
        bound_hash = row['body_sha256']
        with_newline = sha256_hex(body.encode('utf-8'))
        without_newline = sha256_hex(body[:-1].encode('utf-8'))
        # Recorded custody, not an oracle: frame, ordered calls and the runner's expectations stay checked.
        row['body_equal'] = bound_hash in (with_newline, without_newline)
        # The generated frame is this run's and feeds the stack shape; the bound frame is historical provenance. With the
        # receipt, an owner's generated frame must equal its current object frame.
        frame = measure_frame(name, body)
        row['frame_equal'] = frame == row['frame_bytes']
        if current is not None and name in OWNERS and frame != current['frames'][name]:
            fail(f'{name}: generated frame {frame} differs from the current object frame {current["frames"][name]}')
        direct = measure_calls(name, body)
        bound_calls = row['direct_calls']
        if direct != bound_calls:
            fail(f'{name}: ordered direct calls {direct} differ from bound {bound_calls}')
        bodies[name] = body
        frames[name] = frame
        calls[name] = direct
        hashes[name] = with_newline
    return bodies, frames, calls, hashes


def measure_relocations(bodies, declared, sections):
    '''Observed RELOC section indices must equal the root-declared finite map; nothing defaults to zero.'''
    used = {}
    for name in NAMES:
        body = bodies[name]
        if 'section_addresses' in body:
            fail(f'{name}: raw section_addresses use outside the canonical RELOC_HI16/RELOC_LO16 form')
        uses = _RELOC_USE.findall(body)
        tokens = len(_RELOC_TOKEN.findall(body))
        if len(uses) != tokens:
            fail(f'{name}: {tokens} RELOC_ tokens but {len(uses)} canonical RELOC_HI16/RELOC_LO16 uses')
        for _kind, index_text, offset_text in uses:
            index = int(index_text, 10)
            offset = parse_number(offset_text)
            if index not in declared:
                fail(f'{name}: RELOC section index {index} is absent from the root-declared relocation_sections map')
            _base, size = declared[index]
            if offset >= size:
                fail(f'{name}: RELOC offset 0x{offset:X} is outside declared section {index} ({size} bytes)')
            used.setdefault(index, []).append({'function': name, 'offset': offset})
    rows = []
    for index in sorted(declared):
        if index not in used:
            fail(f'root-declared relocation section {index} is not used by the ten actual bodies')
        base, size = declared[index]
        if base < RAM_BASE or base + size > RAM_BASE + RAM_BYTES:
            fail(f'relocation section {index} at 0x{base:08X} is outside the 16 MiB synthetic RAM')
        matching = []
        for section in sections:
            if section.address == base and section.size == size and section.flags & SHF_ALLOC:
                matching.append(section)
        if len(matching) != 1:
            fail(f'relocation section {index} (0x{base:08X}, {size} bytes) matches {len(matching)} ELF sections')
        rows.append({'index': index, 'base': base, 'bytes': size, 'elf_section': matching[0].name,
                     'uses': used[index]})
    return rows


def direct_closure(frames, calls):
    '''Deepest chain over measured DIRECT authored calls: frame plus deepest authored callee. Ties keep the first
    callee in body order and the first root in roster order. No helper frame is invented.'''
    memo = {}

    def deepest(name, active):
        if name in active:
            fail('unexpected direct authored call cycle: ' + ' -> '.join(active + (name,)))
        if name in memo:
            return memo[name]
        best_bytes = 0
        best_chain = ()
        chosen = False
        for callee in calls[name]:
            if callee not in frames:
                continue
            found_bytes, found_chain = deepest(callee, active + (name,))
            if not chosen or found_bytes > best_bytes:
                best_bytes = found_bytes
                best_chain = found_chain
                chosen = True
        result = (frames[name] + best_bytes, (name,) + best_chain)
        memo[name] = result
        return result

    overall = None
    for name in NAMES:
        found = deepest(name, ())
        if overall is None or found[0] > overall[0]:
            overall = found
    return overall


def measure_stack(frames, calls, bindings):
    '''The stack shape from this run's measured frames and direct calls. The bindings' direct bound, deepest chain and
    stack bytes are historical provenance, recorded with their equality and never a refusal.'''
    direct_bytes, chain = direct_closure(frames, calls)
    max_owner = 0
    for name in OWNERS:
        max_owner = max(max_owner, frames[name])
    max_helper = 0
    for name in HELPERS:
        max_helper = max(max_helper, frames[name])
    stack_bytes = align16(MAX_ACTIVE_OWNERS * max_owner + max_helper)
    if stack_bytes < direct_bytes:
        fail('fixture stack shape is smaller than the direct authored chain')
    bound = {'direct_stack_bytes': bindings['direct_stack_bound'], 'direct_deepest_chain': bindings['direct_deepest_chain'],
             'stack_bytes': bindings['fixture_shape']['stack_bytes']}
    return {'direct_stack_bytes': direct_bytes,
            'direct_deepest_chain': list(chain),
            'direct_rule': 'frame plus deepest measured authored direct callee; ties keep first callee and root',
            'max_owner_frame_bytes': max_owner,
            'max_helper_frame_bytes': max_helper,
            'max_active_owners': MAX_ACTIVE_OWNERS,
            'formula': 'align16(2 * max owner frame + max helper frame)',
            'stack_bytes': stack_bytes,
            'incoming_home_bytes': INCOMING_HOME_BYTES,
            'guarded_stack_bytes': stack_bytes + INCOMING_HOME_BYTES,
            'scope': 'finite two-active-owner fixture shape, not a game recursion maximum',
            'bound': bound,
            'bound_equal': bound == {'direct_stack_bytes': direct_bytes, 'direct_deepest_chain': list(chain),
                                     'stack_bytes': stack_bytes}}


# ---- Rendering ----

def c_string_literal(text):
    for character in text:
        if ord(character) < 0x20 or ord(character) > 0x7E:
            fail(f'output path {text!r} is not printable ASCII; cannot emit CULL_FIXTURE_IMAGE_PATH')
    escaped = text.replace(BACKSLASH, BACKSLASH + BACKSLASH).replace(QUOTE, BACKSLASH + QUOTE)
    return QUOTE + escaped + QUOTE


def banner(what):
    return f'// Generated by tests/extract_cull_lod_operation.py ({OUTPUT_STATUS}): {what}'


def render_bodies(bodies, names, what):
    parts = [banner(what) + '\n']
    for name in names:
        parts.append('\n')
        parts.append(bodies[name])
    return ''.join(parts)


def render_declarations():
    lines = [banner('the ten exact prototypes; include inside namespace candidate before the bodies.'),
             '// Owners: the eight actual subjects in cull_fixture_owners.inc.']
    for name in OWNERS:
        lines.append(SIGNATURE.format(name) + ';')
    lines.append('// Helper names: candidate forwarders that only record and invoke the unchanged actual_helpers:: bodies.')
    for name in HELPERS:
        lines.append(SIGNATURE.format(name) + ';')
    return '\n'.join(lines) + '\n'


def render_externals(component):
    linked = component['linked_address']
    lines = [banner('global boundary prototypes; the fixture defines each as an explicit double.'),
             '// Original services (13): typed deterministic doubles; no original math, geometry or visibility runs.']
    for name in ORIGINAL_SERVICES:
        lines.append(EXTERN_SIGNATURE.format(name))
    lines.append(f'// Same-image component boundary (linked 0x{linked:08X}): not an original service, not a subject;')
    lines.append('// its actual body is qualified separately (graph21).')
    lines.append(EXTERN_SIGNATURE.format(COMPONENT))
    return '\n'.join(lines) + '\n'


def render_relocations(relocations):
    lines = [banner('root-declared relocation sections used by the ten actual bodies.')]
    if not relocations:
        lines.append('// None: the authenticated bodies contain no RELOC_HI16/RELOC_LO16 use.')
    else:
        lines.append('// CULL_FIXTURE_RELOCATION(section index, linked base, section bytes); the fixture owns storage.')
        for row in relocations:
            index = row['index']
            base = row['base']
            size = row['bytes']
            lines.append(f'CULL_FIXTURE_RELOCATION({index}u, 0x{base:08X}u, 0x{size:08X}u)')
    return '\n'.join(lines) + '\n'


def render_layout(image_path, image, rows, frames, component, component_size, views, relocations, stack):
    lines = [banner('host fixture layout.'),
             '// Field offsets come from the pinned model_cull_lod.h/model_geometry.h/model_layout.h views; the host must',
             '// not compile those guest-only headers. Data addresses are original views, never allocations.',
             '#ifndef CULL_FIXTURE_LAYOUT_H',
             '#define CULL_FIXTURE_LAYOUT_H',
             '',
             f'#define CULL_FIXTURE_IMAGE_ORIGIN 0x{IMAGE_ORIGIN:08X}u',
             f'#define CULL_FIXTURE_IMAGE_BYTES {len(image)}u',
             f'#define CULL_FIXTURE_IMAGE_PATH {c_string_literal(image_path)}',
             '',
             f'#define CULL_FIXTURE_OWNER_COUNT {len(OWNERS)}u',
             f'#define CULL_FIXTURE_HELPER_COUNT {len(HELPERS)}u',
             f'#define CULL_FIXTURE_SUBJECT_COUNT {len(NAMES)}u',
             f'#define CULL_FIXTURE_ORIGINAL_SERVICE_COUNT {len(ORIGINAL_SERVICES)}u',
             '#define CULL_FIXTURE_COMPONENT_BOUNDARY_COUNT 1u',
             '']
    for name in NAMES:
        macro = name.upper()
        address = rows[name]['address']
        size = rows[name]['bytes']
        frame = frames[name]
        lines.append(f'#define CULL_FIXTURE_ADDRESS_{macro} 0x{address:08X}u')
        lines.append(f'#define CULL_FIXTURE_BYTES_{macro} {size}u')
        lines.append(f'#define CULL_FIXTURE_FRAME_{macro} {frame}u')
    linked = component['linked_address']
    lines += ['',
              f'#define CULL_FIXTURE_COMPONENT_ORIGINAL_VRAM 0x{COMPONENT_ORIGINAL_VRAM:08X}u',
              f'#define CULL_FIXTURE_COMPONENT_LINKED_ADDRESS 0x{linked:08X}u',
              f'#define CULL_FIXTURE_COMPONENT_BYTES {component_size}u',
              '',
              f'#define CULL_FIXTURE_MAX_OWNER_FRAME_BYTES {stack["max_owner_frame_bytes"]}u',
              f'#define CULL_FIXTURE_MAX_HELPER_FRAME_BYTES {stack["max_helper_frame_bytes"]}u',
              f'#define CULL_FIXTURE_DIRECT_STACK_BYTES {stack["direct_stack_bytes"]}u',
              f'#define CULL_FIXTURE_STACK_BYTES {stack["stack_bytes"]}u',
              f'#define CULL_FIXTURE_MAX_ACTIVE_OWNERS {MAX_ACTIVE_OWNERS}u',
              f'#define CULL_FIXTURE_INCOMING_HOME_BYTES {INCOMING_HOME_BYTES}u',
              f'#define CULL_FIXTURE_GUARDED_STACK_BYTES {stack["guarded_stack_bytes"]}u',
              '']
    for row in views:
        name = row['name']
        address = row['address']
        view_bytes = row['source_view_bytes']
        lines.append(f'#define CULL_FIXTURE_DATA_{name} 0x{address:08X}u')
        lines.append(f'#define CULL_FIXTURE_VIEW_BYTES_{name} {view_bytes}u')
    lines.append('')
    for macro, value in FIELD_OFFSETS:
        lines.append(f'#define {macro} 0x{value:02X}u')
    lines += ['',
              f'#define CULL_FIXTURE_RELOCATION_COUNT {len(relocations)}u',
              '',
              '#endif']
    return '\n'.join(lines) + '\n'


def render_manifest(args, digests, rows, hashes, calls, frames, component, component_size, views, relocations,
                    stack, image, output_hashes, owner_run, current, library_sha256):
    inputs = {}
    for key in KEYS:
        path = getattr(args, key)
        inputs[METAVARS[key]] = {'path': str(path.resolve()), 'sha256': digests[key]}
    inputs['extract_heap_realloc.py'] = {'path': str(LIBRARY), 'sha256': library_sha256}
    if args.receipt is not None:
        inputs['RECEIPT'] = {'path': str(args.receipt.resolve()), 'sha256': args.receipt_sha256}
    subjects = []
    for name in NAMES:
        row = rows[name]
        if name in OWNERS:
            role = 'actual owner subject'
            namespace = 'candidate'
            include = 'cull_fixture_owners.inc'
        else:
            role = 'actual shared helper subject'
            namespace = 'actual_helpers'
            include = 'cull_fixture_helpers.inc'
        subjects.append({'name': name, 'role': role, 'namespace': namespace, 'include': include,
                         'elf_symbol': row['elf_symbol'], 'address': row['address'], 'bytes': row['bytes'],
                         'section': row['section'], 'frame_bytes': frames[name], 'direct_calls': calls[name],
                         'indirect_calls': 0, 'bound_body_sha256': row['body_sha256'],
                         'extracted_body_sha256': hashes[name], 'body_equal': row['body_equal'],
                         'bound_address': row['bound_address'], 'bound_bytes': row['bound_bytes'],
                         'bound_frame_bytes': row['frame_bytes'], 'frame_equal': row['frame_equal']})
    forwarders = []
    for name in HELPERS:
        forwarders.append({'name': name, 'namespace': 'candidate',
                           'behaviour': f'records, then invokes actual_helpers::{name} with the same rdram/context',
                           'implements_return_or_policy': False, 'provider_binding_evidence': False})
    services = []
    for name in ORIGINAL_SERVICES:
        services.append({'name': name, 'role': 'original service: typed deterministic fixture double'})
    manifest = {
        'status': OUTPUT_STATUS,
        'executed': False,
        'bindings_status': BINDINGS_STATUS,
        'inputs': inputs,
        'source_inputs': SOURCE_INPUTS,
        'cull_object_sha256': CULL_OBJECT_SHA256,
        'profile': PROFILE,
        # Current-candidate measurement and the historical object37 provenance (never an oracle or a pin).
        'owner_placement': owner_run,
        'current_object': None if current is None else {'sha256': current['object_sha256'], 'order': current['order'],
                                                        'source_sha256': current['source_sha256']},
        'object37_provenance': {name: {'offset': offset, 'bytes': size, 'frame_bytes': frame}
                                for name, (offset, size, frame, _calls) in OBJECT37.items()},
        'image': {'origin': IMAGE_ORIGIN, 'bytes': len(image), 'file': IMAGE_OUTPUT},
        'subjects': subjects,
        'helper_forwarders': forwarders,
        'original_services': services,
        'component_boundaries': [{'name': COMPONENT, 'role': component['role'],
                                  'fixture_role': 'same-image component boundary double; not an original service, '
                                                  'not a subject',
                                  'original_vram': COMPONENT_ORIGINAL_VRAM,
                                  'linked_address': component['linked_address'], 'bytes': component_size,
                                  'bound_linked_address': component['bound_linked_address'],
                                  'section': component['section'], 'body_extracted': False}],
        'original_data_views': views,
        'relocations': relocations,
        'stack': stack,
        'outputs': output_hashes,
        'limitations': [
            'Extraction only: nothing was executed; no cull, LOD, graph or operation behaviour is claimed.',
            'Helpers are byte-unchanged in namespace actual_helpers; the two candidate-name forwarders are '
            'instrumentation, not provider binding evidence.',
            'The 13 original services and func_800DE2A4 are fixture doubles; no original math, table traversal, '
            'graph dispatch or native registry is modeled.',
            'Original data views are source-backed prefixes or addresses; symbol sizes are reported, never '
            'treated as allocations.',
            'The stack bytes are a finite two-active-owner fixture shape plus 16 incoming home bytes, not a game '
            'recursion maximum.',
            'The independent oracle is the root-normalized bindings authenticated by --bindings-sha256 (ordered direct '
            'calls, services, component, data views, relocation map, fixture shape). Current placement, bytes and '
            'frames are measured from this boot triple (and the same-run receipt when given); recorded addresses, '
            'bytes, frames, stack values, source digests and object37 facts are historical provenance.',
            'boot.bin is the post-reference N64Recomp image: original-data HI16/LO16 reference fixups resolved by '
            'the pinned codegen make subject bytes differ from raw boot.elf code, so no ELF-to-image byte equality is '
            'checked here. Root separately reconciles the exact reference fixups; this extractor checks authentic '
            'independently fixed input digests, ELF symbols, sections and extents, and the unchanged actual '
            'generated bodies.'],
    }
    return json.dumps(manifest, indent=2) + '\n'


# ---- Orchestration ----

def build_outputs(args, output):
    digests = {}
    for key in KEYS:
        value = getattr(args, key + '_sha256')
        require_digest(f'--{key}-sha256', value)
        digests[key] = value
    library, library_sha256 = load_library()
    raw = {}
    for key in KEYS:
        path = getattr(args, key)
        data = path.read_bytes()
        authenticate(f'{METAVARS[key]} {path.name}', data, digests[key])
        raw[key] = data
    bindings = load_bindings(raw['bindings'])
    check_identity(bindings, digests)
    rows = check_function_rows(bindings)
    component = check_component_row(bindings)
    views = check_data_view_rows(bindings)
    declared_relocations = check_relocation_rows(bindings)
    check_shape_rows(bindings)

    image = raw['image']
    elf = raw['elf']
    if IMAGE_ORIGIN - RAM_BASE + len(image) > RAM_BYTES:
        fail('the authored image does not fit the 16 MiB synthetic RAM')
    source = decode_source(raw['source'])
    sections, symbols = parse_elf(elf)
    current = None
    if args.receipt is not None:
        current = check_receipt(args.receipt, args.receipt_sha256, digests)
    extents = []
    for name in NAMES:
        row = rows[name]
        row['bound_address'], row['bound_bytes'] = row['address'], row['bytes']
        row['address'], row['bytes'] = check_code_extent(elf, image, sections, symbols, name, row['section'])
        extents.append((row['address'], row['address'] + row['bytes'], name))
    # Current placement: each owner's measured extent (nonoverlap: check_no_overlap below) and, with the receipt, its
    # object's same-link contribution start + its object offset, with its object bytes.
    owner_run = check_owner_placement(sections, rows, current)
    component['bound_linked_address'] = component['linked_address']
    linked, component_size = check_code_extent(elf, image, sections, symbols, COMPONENT, COMPONENT_SECTION)
    component['linked_address'] = linked
    extents.append((linked, linked + component_size, COMPONENT))
    check_no_overlap(extents, 'authored code extents')
    check_service_symbols(symbols, image)
    check_data_symbols(symbols, image, views)
    check_source_definitions(source)

    bodies, frames, calls, hashes = extract_bodies(library, source, rows, current)
    relocations = measure_relocations(bodies, declared_relocations, sections)
    stack = measure_stack(frames, calls, bindings)

    image_path = (output / IMAGE_OUTPUT).as_posix()
    contents = {
        'cull_fixture_owners.inc': render_bodies(
            bodies, OWNERS, 'the eight actual owner bodies, byte-unchanged; include inside namespace candidate.'
        ).encode('utf-8'),
        'cull_fixture_helpers.inc': render_bodies(
            bodies, HELPERS, 'the two actual helper bodies, byte-unchanged; include inside namespace actual_helpers.'
        ).encode('utf-8'),
        'cull_fixture_declarations.inc': render_declarations().encode('utf-8'),
        'cull_fixture_externals.inc': render_externals(component).encode('utf-8'),
        'cull_fixture_layout.h': render_layout(image_path, image, rows, frames, component, component_size, views,
                                               relocations, stack).encode('utf-8'),
        'cull_fixture_relocations.inc': render_relocations(relocations).encode('utf-8'),
        IMAGE_OUTPUT: bytes(image),
    }
    output_hashes = {}
    for name in OUTPUTS:
        if name != MANIFEST:
            output_hashes[name] = sha256_hex(contents[name])
    contents[MANIFEST] = render_manifest(args, digests, rows, hashes, calls, frames, component, component_size,
                                         views, relocations, stack, image, output_hashes, owner_run,
                                         current, library_sha256).encode('utf-8')
    return contents


def remove_outputs(output):
    '''Remove only this extractor's own outputs and their temporaries; unrelated files are preserved.'''
    for name in OUTPUTS:
        (output / name).unlink(missing_ok=True)
        (output / (name + '.tmp')).unlink(missing_ok=True)


def publish(output, contents):
    '''Stage every output, then replace each final file; called only after complete validation.'''
    staged = []
    for name in OUTPUTS:
        temporary = output / (name + '.tmp')
        temporary.write_bytes(contents[name])
        staged.append((temporary, output / name))
    for temporary, final in staged:
        os.replace(temporary, final)


def parse_arguments(argv):
    parser = argparse.ArgumentParser(
        description='Extract the actual cull/LOD operation fixture input (not an operation pass).', allow_abbrev=False)
    for key in KEYS:
        parser.add_argument(f'--{key}-sha256', required=True, metavar='HEX')
    for key in KEYS:
        parser.add_argument(key, type=Path, metavar=METAVARS[key])
    parser.add_argument('output', type=Path, metavar='OUTPUT_DIR')
    parser.add_argument('--receipt', type=Path, metavar='JSON')
    parser.add_argument('--receipt-sha256', metavar='HEX')
    args = parser.parse_args(argv)
    if (args.receipt is None) != (args.receipt_sha256 is None):
        parser.error('--receipt and --receipt-sha256 go together')
    return args


def main(argv=None):
    args = parse_arguments(argv)
    output = args.output.resolve()
    try:
        output.mkdir(parents=True, exist_ok=True)
        remove_outputs(output)
        contents = build_outputs(args, output)
        publish(output, contents)
    except Exception as error:
        try:
            remove_outputs(output)
        except OSError:
            pass
        print(f'extract_cull_lod_operation: FAIL: {type(error).__name__}: {error}', file=sys.stderr)
        return 1
    print(f'extract_cull_lod_operation: {len(OWNERS)} owner and {len(HELPERS)} helper actual bodies, '
          f'{len(ORIGINAL_SERVICES)} original services and 1 component boundary extracted; {OUTPUT_STATUS}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
