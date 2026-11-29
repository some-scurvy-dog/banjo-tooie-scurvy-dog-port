#!/usr/bin/env python3
'''Extract the bounded actual graph operation fixture input (authored guest bodies only).

Pins boot.c, the linked boot.bin and ELF and the root-normalized GRAPH_OPERATION_BINDINGS_01.json. The
canonical extract_heap_realloc.py library runs from its explicitly located current sibling bytes (read once;
the SHA256 of exactly those executing bytes is recorded in every output header and in the manifest). The
whole-file pin, ELF symbol, canonical r29 frame/call form and atomic output infrastructure is adapted
from tests/extract_model_operation.py. None of its model roster, private helpers, profile,
initializer pins or recursion conclusion is used.

Copies exactly the 21 measured authored bodies, unchanged:
  - the dispatcher func_800DE2A4;
  - the billboards func_800DC634, func_800DC740 and func_800DC84C;
  - the type-12 selector func_800DD56C;
  - the bone handler func_800DCF48;
  - 15 BK guest helpers.
It never copies an original game body.

Before copying, it checks:
  - the binding status and pins, and the exact ordered roster;
  - function and external membership;
  - code and state placement inside the authenticated image;
  - same-run ELF placement in each function's own section (bound address/extent and relative geometry layout are
    recorded provenance) and recorded body-hash equality;
  - this run's r29 frames in the supported forms, including a retained r30 frame pointer (bound frames recorded);
  - direct call multiplicities;
  - the two canonical LOOKUP_FUNC(ctx->r25) dispatcher sites.
No other indirect or call form is admitted, and no dynamic target list is derived.

The direct-call maximum is measured from this run's frames and direct calls; it is not a recursion bound.
Graph recursion runs only through the dispatcher's dynamic sites. GRAPH_FIXTURE_STACK_BYTES is a finite
test-shape bound from this run's frames: at most 3 active actual handlers and 4 dispatcher activations,
which the runner enforces later, inside the fixed 4096-byte fixture stack window with the 16-byte home.
The bindings' frames, direct bound/chain and stack value are historical provenance, recorded with their
equality. It is not a game graph recursion maximum.

Outputs are extracted fixture input, NOT an operation pass. The extractor invokes no compiler or
code generator, executes nothing and reads no original body or asset.

Optional mapping mode (the maintained CMake path) takes all four of these arguments or none of them:
--mapping-facts, --mapping-sha256, --original-registry and --original-registry-sha256.

In mapping mode it:
  - pins the fixed admitted GRAPH_ORIGINAL_MAPPING_01.json and checks its exact shape, status, core2, row and
    table-route facts;
  - authenticates the selected raw recomp_overlays.inl against both the argument and the mapping registry_sha256;
  - locates its one canonical N64Recomp core2 section table entry and that entry's own FuncEntry array;
  - copies only the five normalized actual row lines, unchanged, into a seventh output, graph_original_rows.inc.

It copies no original body, table cell or other registry data. The row rom_size is the original extent, never a
replacement function size.

usage: extract_graph_operation.py --source-sha256 HEX --image-sha256 HEX --elf-sha256 HEX
       --bindings-sha256 HEX [--mapping-facts MAPPING_JSON --mapping-sha256 HEX
       --original-registry RECOMP_OVERLAYS_INL --original-registry-sha256 HEX]
       BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR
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
# Root-normalized measured closure metadata (GRAPH_OPERATION_BINDINGS_01.json), not an operation pass.
BINDINGS_SHA256 = '107c308c01cb7e44396c8f4403247365bc6d90d385d5ae64ad9c25fe9dadb75d'
BINDINGS_STATUS = 'MEASURED_GRAPH_CLOSURE_NOT_OPERATION_PASS'
GEOMETRY_OBJECT_SHA256 = '9dc325247bc96fddad64106e1d41ca0e6ce8c70dc73fbd313b9f212138ea73a0'
GEOMETRY_PROFILE = {'TOOIE_ACTOR_PALETTE': 1, 'TOOIE_PRE_BACKGROUND': 1}
TABLE_ROUTES_SHA256 = '8589e126b4b8693019f5ccb1c536bd742ed7039c4d33a5f2c41cca8a8f15963b'
OUTPUT_STATUS = 'EXTRACTED_GRAPH_FIXTURE_INPUT_NOT_OPERATION_PASS'
IMAGE_ORIGIN = 0x80801000

KEYS = ('source', 'image', 'elf', 'bindings')
METAVARS = {'source': 'BOOT_C', 'image': 'BOOT_BIN', 'elf': 'BOOT_ELF', 'bindings': 'BINDINGS_JSON'}
PIN_LABELS = {'source': 'boot.c', 'image': 'boot.bin', 'elf': 'boot.elf'}
OUTPUTS = ('graph_fixture.inc', 'graph_fixture_declarations.inc', 'graph_fixture_externals.inc',
           'graph_fixture_layout.h', 'graph_fixture.bin', 'graph_fixture_manifest.json')
# Optional all-or-none mapping mode: the seventh output copies the five actual ordinary core2 FuncEntry row lines.
ROWS_OUTPUT = 'graph_original_rows.inc'
ROWS_ARRAY = 'graph_original_rows'
MAPPING_ARGUMENTS = ('mapping_facts', 'mapping_sha256', 'original_registry', 'original_registry_sha256')
# Root-normalized GRAPH_ORIGINAL_MAPPING_01.json, the fixed admitted identity; not a runtime pass.
MAPPING_SHA256 = 'd71f906a6e791cc2576d06cf8671587f268cc27d30429b0a2b7647a46ecf27e4'
MAPPING_STATUS = 'ROOT_EXTRACTED_ACTUAL_FIVE_ORIGINAL_PROVIDER_ROWS_NOT_RUNTIME_PASS'
MAPPING_KEYS = ('status', 'registry_sha256', 'core2', 'rows', 'table_routes_sha256', 'include_name',
                'include_sha256', 'limits')
CORE2_SECTION = '.core2'
CORE2 = {'index': 2, 'rom': 0x01E5AEB0, 'ram': 0x800815C0, 'size': 0x000A5170}
# N64Recomp names a section's array section_{index}_{section name without leading dots}_funcs.
CORE2_FUNCS = 'section_{}_{}_funcs'.format(CORE2['index'], CORE2_SECTION.lstrip('.'))
# (provider, core2 offset, ORIGINAL rom_size) in the normalized order. rom_size is the original row extent, never the
# selected replacement function size.
MAPPING_ROWS = (
    ('func_800DE2A4', 0x0005CCE4, 116),
    ('func_800DC634', 0x0005B074, 268),
    ('func_800DC740', 0x0005B180, 268),
    ('func_800DC84C', 0x0005B28C, 268),
    ('func_800DD56C', 0x0005BFAC, 240),
)

DISPATCHER = 'func_800DE2A4'
BILLBOARDS = ('func_800DC634', 'func_800DC740', 'func_800DC84C')
SELECTOR = 'func_800DD56C'
BONE = 'func_800DCF48'
FORCE = (DISPATCHER,) + BILLBOARDS + (SELECTOR,)
HANDLERS = BILLBOARDS + (SELECTOR, BONE)
NAMES = (
    'func_800DE2A4', 'func_800DC634', 'func_800DC740', 'func_800DC84C', 'func_800DD56C',
    'tooie_bk_billboard_entry', 'tooie_bk_handler_begin', 'tooie_bk_handler_end',
    'tooie_bk_selector_begin', 'tooie_bk_selector_child', 'tooie_bk_selector_end',
    'tooie_bk_set_model_matrix_group', 'tooie_bk_pop_model_matrix_group', 'tooie_bk_frame_begin',
    'tooie_bk_root_begin', 'tooie_bk_root_end', 'tooie_bk_root_join', 'tooie_bk_skin_segment',
    'tooie_bk_skin_capture', 'tooie_bk_branch_submitted', 'func_800DCF48',
)
EXTERNALS = (
    'func_800193C4', 'func_80019AA0', 'func_800ADE2C', 'func_800DC580', 'func_800DC5BC', 'mlMtxApply',
    'mlMtxPop', 'mlMtxRotPitch', 'mlMtxRotYaw', 'mlMtxScale', 'mlMtxTranslate', 'mlMtx_push_translation',
)
# The two bone animation services have no original reference row in the bindings.
NO_REFERENCE_ROW = ('func_80019AA0', 'func_800ADE2C')
EXTERNAL_LABELS = {
    'func_800193C4': 'func_800DC634 pivot transform (destination a0, source a1); meaning not claimed',
    'func_80019AA0': 'func_800DCF48 animated-bone service (D_8012CE58, matrix); fail-on-use, meaning not claimed',
    'func_800ADE2C': 'func_800DCF48 animated-bone matrix service (animation, s8 node+9); fail-on-use, meaning not claimed',
    'func_800DC580': 'func_800DC740 pivot: source times the context scale (destination a0, source a1)',
    'func_800DC5BC': 'func_800DC84C pivot: source times the context scale plus the context position (a0, a1)',
    'mlMtxApply': 'matrix stack apply into the Mtx destination a0',
    'mlMtxPop': 'CPU matrix stack pop',
    'mlMtxRotPitch': 'matrix stack pitch rotation, f32 in f12',
    'mlMtxRotYaw': 'matrix stack yaw rotation, f32 in f12',
    'mlMtxScale': 'matrix stack uniform scale, f32 in f12',
    'mlMtxTranslate': 'matrix stack translation, f32 x/y/z in f12/f14/a2',
    'mlMtx_push_translation': 'matrix stack push of a translation, f32 x/y/z in f12/f14/a2',
}
INDIRECT = {DISPATCHER: 2}
CALLBACK_FORM = 'LOOKUP_FUNC(ctx->r25)(rdram, ctx)'
# (macro, full symbol, header-backed byte extent or None, alignment). None: the symbol's measured st_size. The BK state and
# shadow sizeof contracts are the runner's bk_pipeline.h static_asserts; bk_float/bk_cut are private layouts.
STATES = (
    ('BK_STATE', 'tooie_bk_state', None, 4),                  # bk_pipeline.h sizeof: runner static_assert
    ('BK_FLOAT', 'tooie_bk_float', None, 8),                  # bk_float.inc private layout, aligned(8)
    ('BK_CUT', 'tooie_bk_cut', None, 4),                      # bk_cut.inc private layout
    ('BK_SHADOW', 'tooie_bk_shadow', None, 4),                # bk_pipeline.h sizeof: runner static_assert
    ('CAMERA_STATE', 'tooie_camera_state', None, 4),          # measured binding extent only
    ('BRIDGE_STATE', 'tooie_render_bridge_state', 23036, 4),  # render_bridge.h TOOIE_BRIDGE_STATE_BYTES
)
DATA_VIEWS = ('D_8012CF8C', 'D_8012C850', 'D_8012C948', 'D_8012CEA8', 'D_8012CEAC')

# Finite fixture shape (GRAPH_FIXTURE_ROSTER_SOL_01): not a game recursion bound.
MAX_ACTIVE_HANDLERS = 3
MAX_DISPATCHERS = MAX_ACTIVE_HANDLERS + 1
INCOMING_HOME_BYTES = 16
# The fixture stack window: the finite capacity the runners reserve for body frames plus the incoming home.
STACK_WINDOW_BYTES = 4096
# Historical measured body bound of the first bound image (provenance only, recorded as stack bound_equal).
BOUND_STACK_BYTES = 752
SIGNATURE = 'RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)'

_DIGEST = re.compile(r'[0-9a-f]{64}')
_HEX_ADDRESS = re.compile(r'0x[0-9a-f]{8}')
_DATA_SYMBOL = re.compile(r'D_[0-9A-F]{8}')
_R29_WRITE = re.compile(r'ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)')
_R29_ADJUST = re.compile(r'(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$')
_FP_CAPTURE = re.compile(r'(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$')
_FP_RESTORE = re.compile(r'(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$')
_CALL_SITE = re.compile(r'\(rdram, ctx\)')
_DIRECT_CALL = re.compile(r'(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$')
_CALLBACK = re.compile(r'(?m)^[ \t]*LOOKUP_FUNC\(ctx->r25\)\(rdram, ctx\);[ \t]*(?://.*)?$')
# Finite N64Recomp registry emission syntax (src/main.cpp): one section table entry or FuncEntry row per line.
_SECTION_ENTRY = re.compile(
    r'(?m)^[ \t]*\{ \.rom_addr = 0x([0-9A-F]{8}), \.ram_addr = 0x([0-9A-F]{8}), \.size = 0x([0-9A-F]{8}), '
    r'\.funcs = ([A-Za-z_]\w*), \.num_funcs = ARRLEN\(([A-Za-z_]\w*)\), \.relocs = ([A-Za-z_]\w*), '
    r'\.num_relocs = (0|ARRLEN\([A-Za-z_]\w*\)), \.index = ([0-9]+) \},[ \t]*$')
_FUNC_ROW = re.compile(r'    \{ \.func = ([A-Za-z_]\w*), \.offset = 0x([0-9A-F]{8}), \.rom_size = 0x([0-9A-F]{8}) \},')


class ExtractionError(RuntimeError):
    '''A pinned input, binding fact or canonical body form differs from the measured fixture.'''


def _fail(message):
    raise ExtractionError(message)


def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _pin(label, data, expected):
    actual = _sha(data)
    if actual != expected:
        _fail(f'{label} SHA256 {actual} differs from pin {expected}')


def _library():
    '''Execute the explicitly located current sibling from one read (no search-path import); return the module and
    the SHA256 of exactly those executing bytes.'''
    data = LIBRARY.read_bytes()
    module = types.ModuleType('extract_heap_realloc_current')
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), 'exec'), module.__dict__)
    if not callable(getattr(module, 'extract', None)):
        _fail('extract_heap_realloc.py defines no extract()')
    return module, _sha(data)


def _object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            _fail(f'JSON input repeats key {key!r}')
        result[key] = value
    return result


def _get(mapping, key, label):
    if not isinstance(mapping, dict) or key not in mapping:
        _fail(f'bindings lack {label}')
    return mapping[key]


def _int(value, label):
    if type(value) is not int:
        _fail(f'{label} is not an integer')
    return value


def _hex(value, label):
    if not isinstance(value, str) or not _HEX_ADDRESS.fullmatch(value):
        _fail(f'{label} is not a 0x-prefixed 32-bit address')
    return int(value, 16)


def _inside(label, address, size, origin, image_bytes):
    if size <= 0 or address < origin or address + size > origin + image_bytes:
        _fail(f'{label} [0x{address:08X}, +{size}) is not inside the authenticated image')


def _overlap(first, second):
    return first[0] < second[1] and second[0] < first[1]


def _align16(value):
    return (value + 15) & ~15


def _section(name):
    if name in FORCE:
        return '.recomp_force_patch'
    if name == BONE:
        return '.recomp_patch'
    return '.player_helper'


def _validate_bindings(bindings, digests, image):
    '''Status, pins, exact roster, membership, code placement and the exact external closure.'''
    if _get(bindings, 'status', 'status') != BINDINGS_STATUS:
        _fail('bindings status is not ' + BINDINGS_STATUS)
    # The recorded boot triple is measurement provenance; the files are pinned by the same-run CLI digests.
    pins = _get(bindings, 'pins', 'pins')
    for key, label in PIN_LABELS.items():
        _get(pins, label, 'pins ' + label)
    if _get(bindings, 'roots', 'roots') != list(NAMES):
        _fail('bindings roots are not the exact ordered 21-function roster')
    functions = _get(bindings, 'functions', 'functions')
    if not isinstance(functions, dict) or sorted(functions) != sorted(NAMES):
        _fail('bindings functions are not exactly the 21-function roster')
    if _get(bindings, 'external_services', 'external_services') != list(EXTERNALS):
        _fail('bindings external services are not the exact twelve boundaries')
    if set(NAMES) & set(EXTERNALS):
        _fail('authored and external names overlap')
    origin = _int(_get(bindings, 'image_origin', 'image_origin'), 'image_origin')
    _int(_get(bindings, 'image_bytes', 'image_bytes'), 'image_bytes')
    size = len(image)
    if origin != IMAGE_ORIGIN or size <= 0:
        _fail(f'image origin 0x{origin:08X}, {size} bytes and {len(image)} authenticated bytes differ from the measured image')
    rows = {}
    for name in NAMES:
        row = functions[name]
        address = _int(_get(row, 'address', name + ' address'), name + ' address')
        nbytes = _int(_get(row, 'bytes', name + ' bytes'), name + ' bytes')
        frame = _int(_get(row, 'frame_bytes', name + ' frame_bytes'), name + ' frame_bytes')
        direct = _get(row, 'direct_calls', name + ' direct_calls')
        digest = _get(row, 'body_sha256', name + ' body_sha256')
        if _get(row, 'elf_symbol', name + ' elf_symbol') != name:
            _fail(f'{name}: ELF symbol name differs')
        if _get(row, 'section', name + ' section') != _section(name):
            _fail(f'{name}: section differs from {_section(name)}')
        if address % 4 or nbytes % 4 or frame < 0 or frame % 8:
            _fail(f'{name}: misaligned address, extent or frame')
        if not isinstance(direct, list) or any(callee not in NAMES and callee not in EXTERNALS for callee in direct):
            _fail(f'{name}: direct callee outside the authored roster and the twelve boundaries')
        if _get(row, 'indirect_calls', name + ' indirect_calls') != ['ctx->r25'] * INDIRECT.get(name, 0):
            _fail(f'{name}: indirect calls differ from the measured dispatcher sites')
        if _get(row, 'relocated_data_counts', name + ' relocated_data_counts') != {}:
            _fail(f'{name}: relocated data counts are not empty')
        if not isinstance(digest, str) or not _DIGEST.fullmatch(digest):
            _fail(f'{name}: body_sha256 is not a lowercase SHA256')
        rows[name] = {'address': address, 'bytes': nbytes, 'frame_bytes': frame, 'section': _section(name),
                      'direct_calls': list(direct), 'body_sha256': digest}
    ordered = sorted(NAMES, key=lambda item: rows[item]['address'])
    for first, second in zip(ordered, ordered[1:]):
        if rows[first]['address'] + rows[first]['bytes'] > rows[second]['address']:
            _fail(f'code extents of {first} and {second} overlap')
    used = {callee for name in NAMES for callee in rows[name]['direct_calls'] if callee in EXTERNALS}
    if used != set(EXTERNALS):
        _fail('the authored closure does not call exactly the twelve external boundaries')
    return origin, size, rows


def _validate_states(bindings, origin, size, rows):
    '''Six disjoint full-symbol state ranges inside the image, disjoint from every code extent.'''
    ranges = _get(bindings, 'state_ranges', 'state_ranges')
    if not isinstance(ranges, dict) or sorted(ranges) != sorted(symbol for _m, symbol, _b, _a in STATES):
        _fail('state ranges are not exactly the six measured state symbols')
    states = {}
    for _macro, symbol, expected_bytes, align in STATES:
        row = ranges[symbol]
        address = _int(_get(row, 'address', symbol + ' address'), symbol + ' address')
        nbytes = _int(_get(row, 'bytes', symbol + ' bytes'), symbol + ' bytes')
        section = _get(row, 'section', symbol + ' section')
        if section != '.' + symbol:
            _fail(f'{symbol}: section {section!r} differs from .{symbol}')
        if expected_bytes is not None and nbytes != expected_bytes:
            _fail(f'{symbol}: {nbytes} bytes differ from the source layout {expected_bytes}')
        if address % align:
            _fail(f'{symbol}: address 0x{address:08X} is not {align}-byte aligned')
        states[symbol] = {'address': address, 'bytes': nbytes, 'section': section}
    spans = [(row['address'], row['address'] + row['bytes'], symbol) for symbol, row in states.items()]
    code = [(row['address'], row['address'] + row['bytes'], name) for name, row in rows.items()]
    for index, span in enumerate(spans):
        for other in spans[index + 1:] + code:
            if _overlap(span, other):
                _fail(f'state range {span[2]} overlaps {other[2]}')
    return states


def _validate_geometry(bindings, functions):
    '''Geometry profile/object identity, the five force names and their facts, data views and table routes.'''
    geometry = _get(bindings, 'geometry', 'geometry')
    if _get(geometry, 'force', 'geometry force') != list(FORCE):
        _fail('geometry force names are not the exact five graph owners')
    if _get(geometry, 'section', 'geometry section') != '.recomp_force_patch':
        _fail('geometry section is not .recomp_force_patch')
    if _get(geometry, 'object_sha256', 'geometry object_sha256') != GEOMETRY_OBJECT_SHA256:
        _fail('geometry object differs from the accepted source/object')
    if _get(geometry, 'profile', 'geometry profile') != GEOMETRY_PROFILE:
        _fail('geometry profile is not the measured ACTOR1/PRE1 profile')
    for flag in ('actor_palette', 'pre_background', 'measured_profile', 'measured_object_equal'):
        if _get(geometry, flag, 'geometry ' + flag) is not True:
            _fail(f'geometry {flag} is not true')
    base = functions[DISPATCHER]['address']
    total = sum(functions[name]['bytes'] for name in FORCE)
    if (_int(_get(geometry, 'ram', 'geometry ram'), 'geometry ram') != base
            or _int(_get(geometry, 'bytes', 'geometry bytes'), 'geometry bytes') != total
            or _hex(_get(geometry, 'base', 'geometry base'), 'geometry base') != base
            or _hex(_get(geometry, 'end', 'geometry end'), 'geometry end') != base + total):
        _fail('geometry force extent differs from the bound functions')
    addresses = _get(geometry, 'addresses', 'geometry addresses')
    extents = _get(geometry, 'extents', 'geometry extents')
    frames = _get(geometry, 'frames', 'geometry frames')
    facts = _get(geometry, 'frame_facts', 'geometry frame_facts')
    sites = _get(geometry, 'indirect_call_sites', 'geometry indirect_call_sites')
    direct = _get(geometry, 'direct_calls', 'geometry direct_calls')
    generated = _get(geometry, 'generated', 'geometry generated')
    generated_calls = _get(generated, 'calls', 'geometry generated calls')
    for name in FORCE:
        row = functions[name]
        expected_calls = dict(collections.Counter(row['direct_calls']))
        extent = _get(extents, name, 'geometry extent ' + name)
        fact = _get(facts, name, 'geometry frame fact ' + name)
        indirect_sites = _get(sites, name, 'geometry indirect sites ' + name)
        if (_hex(_get(addresses, name, 'geometry address ' + name), name) != row['address']
                or _hex(_get(extent, 'start', 'geometry extent start ' + name), name) != row['address']
                or _get(extent, 'bytes', 'geometry extent bytes ' + name) != row['bytes']
                or _get(frames, name, 'geometry frame ' + name) != row['frame_bytes']
                or _get(fact, 'frame', 'geometry fact frame ' + name) != row['frame_bytes']
                or _get(fact, 'bytes', 'geometry fact bytes ' + name) != row['bytes']
                or _get(fact, 'saves_ra', 'geometry fact saves_ra ' + name) is not True
                or not isinstance(indirect_sites, list) or len(indirect_sites) != INDIRECT.get(name, 0)
                or _get(fact, 'indirect_call_sites', 'geometry fact sites ' + name) != indirect_sites
                or _get(direct, name, 'geometry direct calls ' + name) != expected_calls
                or _get(generated_calls, name, 'geometry generated calls ' + name) != expected_calls):
            _fail(f'geometry facts for {name} differ from the bound function')
    routes = _get(generated, 'dynamic_routes', 'geometry dynamic_routes')
    if (_get(routes, 'function', 'dynamic route function') != DISPATCHER
            or _get(routes, 'generated', 'dynamic route forms') != ['ctx->r25'] * INDIRECT[DISPATCHER]):
        _fail('geometry dynamic routes are not the two dispatcher ctx->r25 sites')

    views = _get(_get(geometry, 'data_views', 'geometry data_views'), 'views', 'geometry data views')
    if not isinstance(views, dict) or sorted(views) != sorted(DATA_VIEWS):
        _fail('geometry data views are not the five bound original data views')
    data_views = {}
    for name in DATA_VIEWS:
        view = views[name]
        address = _hex(_get(view, 'address', name + ' address'), name)
        if address != int(name[2:], 16):
            _fail(f'data view {name} address differs from its symbol')
        data_views[name] = {'address': address, 'bytes': _int(_get(view, 'bytes', name + ' bytes'), name),
                            'view': _get(view, 'view', name + ' view')}
    table_facts = _get(geometry, 'tables', 'geometry tables')
    if (_get(table_facts, 'routes_sha256', 'table routes_sha256') != TABLE_ROUTES_SHA256
            or _get(table_facts, 'current_table_pointer', 'table pointer') != 'D_8012CF8C'):
        _fail('geometry table facts differ from GRAPH_TABLE_ROUTES_01 and D_8012CF8C')
    tables = _get(table_facts, 'tables', 'geometry table list')
    if not isinstance(tables, list) or len(tables) != len(BILLBOARDS):
        _fail('geometry tables are not the three original handler tables')
    routed = []
    for table, billboard in zip(tables, BILLBOARDS):
        symbol = _get(table, 'symbol', 'table symbol')
        address = _hex(_get(table, 'address', 'table address'), 'table address')
        if not isinstance(symbol, str) or not _DATA_SYMBOL.fullmatch(symbol) or int(symbol[2:], 16) != address:
            _fail(f'table {symbol!r} address differs from its symbol')
        expected_routes = [{'index': 0, 'target': billboard}, {'index': 12, 'target': SELECTOR}]
        if _get(table, 'named_routes', 'table named_routes') != expected_routes:
            _fail(f'table {symbol} routes are not row0 {billboard} and row12 {SELECTOR}')
        routed.append({'symbol': symbol, 'address': address,
                       'observed_bytes': _int(_get(table, 'observed_bytes', 'table observed_bytes'), 'observed_bytes'),
                       'routes': {'0': billboard, '12': SELECTOR}})
    references = _get(bindings, 'geometry_original_references', 'geometry_original_references')
    expected = set(FORCE) | (set(EXTERNALS) - set(NO_REFERENCE_ROW))
    if not isinstance(references, dict) or set(references) != expected:
        _fail('original references are not the five replaced owners and ten referenced imports')
    originals = {}
    for name in sorted(expected):
        row = references[name]
        vram = _hex(_get(row, 'vram', name + ' vram'), name + ' vram')
        role = _get(row, 'role', name + ' role')
        if role != ('replaced original' if name in FORCE else 'original import'):
            _fail(f'original reference {name} role {role!r} differs')
        if name.startswith('func_') and vram != int(name[5:], 16):
            _fail(f'original reference {name} vram differs from its name')
        originals[name] = {'section': _get(row, 'section', name + ' section'), 'vram': vram,
                           'bytes': _int(_get(row, 'bytes', name + ' bytes'), name + ' bytes'), 'role': role}
    return {'data_views': data_views, 'tables': routed, 'references': originals,
            'unreferenced_externals': list(NO_REFERENCE_ROW)}


def _elf(elf):
    '''Return ELF32 big-endian section headers and every symbol (value, size, section index) by name.'''
    if len(elf) < 0x34 or elf[:6] != b'\x7fELF\x01\x02':
        _fail('linked ELF is not ELF32 big-endian')
    shoff = struct.unpack_from('>I', elf, 0x20)[0]
    shentsize, shnum = struct.unpack_from('>HH', elf, 0x2E)
    if shentsize != 40 or not shnum or shoff + shnum * shentsize > len(elf):
        _fail('linked ELF section header table is malformed')
    sections = [struct.unpack_from('>10I', elf, shoff + index * shentsize) for index in range(shnum)]
    shstrndx = struct.unpack_from('>H', elf, 0x32)[0]
    if shstrndx >= shnum:
        _fail('linked ELF section name table is malformed')
    names_section = sections[shstrndx]
    if names_section[1] != 3 or names_section[4] + names_section[5] > len(elf):
        _fail('linked ELF section name table is malformed')
    names = elf[names_section[4]:names_section[4] + names_section[5]]
    named_sections = []
    for section in sections:
        start = section[0]
        end = names.find(b'\0', start) if start < len(names) else -1
        if end < 0:
            _fail('linked ELF section name is outside its string table or unterminated')
        named_sections.append(section + (names[start:end].decode('ascii', 'replace'),))
    sections = named_sections
    found = collections.defaultdict(list)
    for section in sections:
        if section[1] != 2:
            continue
        if section[9] != 16 or section[6] >= shnum or section[4] + section[5] > len(elf):
            _fail('linked ELF symbol table is malformed')
        strings = sections[section[6]][4]
        for offset in range(section[4], section[4] + section[5], 16):
            name, value, size, _info, _other, index = struct.unpack_from('>IIIBBH', elf, offset)
            start = strings + name
            text = elf[start:elf.index(b'\0', start)].decode('ascii', 'replace')
            found[text].append((value, size, index))
    if not found:
        _fail('linked ELF has no symbol table')
    return sections, found


def _symbol(sections, symbols, name, bound_bytes, align, section_name=None):
    '''Same-run placement: the one defined symbol's boot.elf (address, bytes, source) in an allocated section (for a
    function, its own named executable section).'''
    defined = [row for row in symbols.get(name, ()) if row[2] != 0]
    if len(defined) != 1:
        _fail(f'ELF symbol {name} is not uniquely defined ({len(defined)} definitions)')
    address, size, index = defined[0]
    if section_name is not None and size <= 0:
        _fail(f'ELF function {name} has no measured extent')
    source = 'elf' if size else 'binding'
    size = size or bound_bytes
    if size <= 0 or address % align:
        _fail(f'ELF symbol {name} at 0x{address:08X}+{size} is not a nonempty {align}-aligned extent')
    if index >= len(sections):
        _fail(f'ELF symbol {name} is not in an ordinary section')
    section = sections[index]
    if not section[2] & 2 or address < section[3] or address + size > section[3] + section[5]:
        _fail(f'ELF symbol {name} extent is not inside its allocated section')
    if section_name is not None and (section[10] != section_name or not section[2] & 4):
        _fail(f'ELF symbol {name} is in {section[10]!r}, not its executable section {section_name}')
    return address, size, source


def _place(sections, symbols, origin, size, functions, states):
    '''Bound extents become provenance; derived boot.elf extents are re-checked (sizes, image, no overlap).'''
    aligns = {symbol: (expected, align) for _m, symbol, expected, align in STATES}
    for table, names in ((functions, NAMES), (states, tuple(aligns))):
        for name in names:
            row = table[name]
            expected, align = aligns.get(name, (None, 4))
            address, nbytes, source = _symbol(sections, symbols, name, row['bytes'], align,
                                              row['section'] if table is functions else None)
            if (expected is not None and nbytes != expected) or (table is functions and nbytes % 4):
                _fail(f'{name}: ELF extent {nbytes} differs from the source layout or is not whole words')
            _inside(name, address, nbytes, origin, size)
            row.update(bound_address=row['address'], bound_bytes=row['bytes'], address=address,
                       bytes=nbytes, bytes_source=source)
    spans = sorted((r['address'], r['address'] + r['bytes'], n)
                   for n, r in list(functions.items()) + list(states.items()))
    for first, second in zip(spans, spans[1:]):
        if first[1] > second[0]:
            _fail(f'extents of {first[2]} and {second[2]} overlap')


def _frame(name, body):
    '''Return the function's r29 frame size in bytes.

    Accepted forms:
      - no r29 writes at all (frame 0);
      - one negative r29 prologue adjustment with matching positive restores;
      - that form plus the canonical retained frame pointer: r30 captures the adjusted r29 once and
        epilogues copy r30 back into r29.

    Any other r29 write form is rejected.
    '''
    adjusts = _R29_ADJUST.findall(body)
    restores = len(_FP_RESTORE.findall(body))
    captures = len(_FP_CAPTURE.findall(body))
    if len(_R29_WRITE.findall(body)) != len(adjusts) + restores:
        _fail(f'{name}: unexpected r29 write form')
    if not adjusts:
        if restores or captures:
            _fail(f'{name}: frame pointer form without an r29 frame')
        return 0
    if captures > 1 or (restores and not captures):
        _fail(f'{name}: unexpected frame pointer form')
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    frame = -sizes[0]
    if (frame <= 0 or frame % 8 or sizes.count(-frame) != 1 or frame not in sizes[1:]
            or any(size not in (-frame, frame) for size in sizes)):
        _fail(f'{name}: unexpected r29 frame form {sizes}')
    return frame


def _calls(name, body, indirect):
    '''Direct callees in body order; only the bound count of canonical dispatcher callbacks is admitted.'''
    callbacks = len(_CALLBACK.findall(body))
    uses = body.count('LOOKUP_FUNC')
    if uses != callbacks or callbacks != indirect:
        _fail(f'{name}: {callbacks} canonical callbacks, {uses} LOOKUP_FUNC uses, bound {indirect}')
    direct = _DIRECT_CALL.findall(body)
    if len(direct) + callbacks != len(_CALL_SITE.findall(body)):
        _fail(f'{name}: unexpected call form')
    return direct


def _bodies(library, source, functions):
    '''Extract the 21 definitions with the canonical whitelist and check hash, frame and call forms.'''
    bodies, frames, calls, hashes, equal = {}, {}, {}, {}, {}
    for name in NAMES:
        body = library.extract(source, name, allowed=NAMES)
        if not body.startswith(SIGNATURE.format(name) + ' {') or not body.endswith('}\n'):
            _fail(f'{name}: unexpected canonical definition form')
        row = functions[name]
        # The established convention: the bound hash covers the body with or without its sole final newline.
        accepted = (_sha(body.encode('utf-8')), _sha(body[:-1].encode('utf-8')))
        # Recorded custody, not an oracle: call multiplicities and the runner's expectations stay checked.
        equal[name] = row['body_sha256'] in accepted
        # This run's generated frame (_frame refuses any unsupported r29 form) feeds the stack shape; the bound frame
        # is historical provenance, recorded as frame_equal.
        frames[name] = _frame(name, body)
        calls[name] = _calls(name, body, INDIRECT.get(name, 0))
        if collections.Counter(calls[name]) != collections.Counter(row['direct_calls']):
            _fail(f'{name}: direct calls differ from the bound multiplicities')
        bodies[name] = body
        hashes[name] = accepted[0]
    return bodies, frames, calls, hashes, equal


def _direct_bound(frames, calls):
    '''Deepest chain over DIRECT authored calls only; dynamic dispatcher sites are not edges here.'''
    memo = {}

    def deepest(name, active):
        if name in active:
            _fail('unexpected direct authored call cycle: ' + ' -> '.join(active + (name,)))
        if name not in memo:
            best = (0, ())
            for callee in calls[name]:
                if callee in frames:
                    found = deepest(callee, active + (name,))
                    if found[0] > best[0]:
                        best = found
            memo[name] = (frames[name] + best[0], (name,) + best[1])
        return memo[name]

    best = (0, ())
    for name in NAMES:
        found = deepest(name, ())
        if found[0] > best[0]:
            best = found
    return best


def _validate_mapping(mapping, original):
    '''Check the fixed admitted GRAPH_ORIGINAL_MAPPING_01 against the authenticated bindings.

    Checks the exact shape and status, core2, the five rows and the table-route facts. Each row is cross-checked
    against the bound replaced-original references.
    '''
    if not isinstance(mapping, dict) or sorted(mapping) != sorted(MAPPING_KEYS):
        _fail('mapping facts are not exactly the admitted GRAPH_ORIGINAL_MAPPING_01 members')
    if mapping['status'] != MAPPING_STATUS:
        _fail('mapping status is not ' + MAPPING_STATUS)
    for key in ('registry_sha256', 'include_sha256'):
        if not isinstance(mapping[key], str) or not _DIGEST.fullmatch(mapping[key]):
            _fail(f'mapping {key} is not a lowercase SHA256')
    core2 = mapping['core2']
    if (not isinstance(core2, dict) or sorted(core2) != sorted(CORE2)
            or any(type(core2[key]) is not int or core2[key] != CORE2[key] for key in CORE2)):
        _fail('mapping core2 is not index 2, rom 0x01E5AEB0, ram 0x800815C0, size 0x000A5170')
    if mapping['table_routes_sha256'] != TABLE_ROUTES_SHA256:
        _fail('mapping table routes differ from GRAPH_TABLE_ROUTES_01')
    if mapping['include_name'] != ROWS_OUTPUT:
        _fail('mapping include_name is not ' + ROWS_OUTPUT)
    if not isinstance(mapping['limits'], str):
        _fail('mapping limits are not a statement')
    if [row[0] for row in MAPPING_ROWS] != list(FORCE):
        _fail('the normalized row order is not the five graph owners')
    rows = mapping['rows']
    if not isinstance(rows, list) or len(rows) != len(MAPPING_ROWS):
        _fail('mapping rows are not the five normalized provider rows')
    checked = []
    for row, (name, offset, rom_size) in zip(rows, MAPPING_ROWS):
        vram = CORE2['ram'] + offset
        if (not isinstance(row, dict) or sorted(row) != ['name', 'offset', 'original_vram', 'rom_size']
                or row['name'] != name
                or any(type(row[key]) is not int for key in ('offset', 'rom_size', 'original_vram'))
                or row['offset'] != offset or row['rom_size'] != rom_size or row['original_vram'] != vram):
            _fail(f'mapping row for {name} differs from the normalized offset/rom_size/original_vram')
        if (vram != int(name[5:], 16) or offset % 4 or rom_size <= 0 or rom_size % 4
                or offset + rom_size > CORE2['size']):
            _fail(f'mapping row for {name} is not a core2 function at its named original address')
        reference = original['references'][name]
        if reference['section'] != CORE2_SECTION or reference['vram'] != vram or reference['bytes'] != rom_size:
            _fail(f'mapping row for {name} differs from its bound replaced-original reference')
        checked.append({'name': name, 'offset': offset, 'rom_size': rom_size, 'original_vram': vram})
    return checked


def _registry_rows(text):
    '''Return the five actual canonical row lines from the core2 section table entry's own FuncEntry array.

    Only the finite N64Recomp emission syntax is parsed (one entry or row per line); there is no C/C++ parsing.
    It requires:
      - exactly one ordinary core2 section table entry;
      - every line of that entry's array to be a canonical row;
      - each normalized provider to appear exactly once, at its normalized offset and original rom_size;
      - the actual entry ram plus that offset to equal the provider's original vram.
    '''
    index, rom, ram, size = CORE2['index'], CORE2['rom'], CORE2['ram'], CORE2['size']
    entries = list(_SECTION_ENTRY.finditer(text))
    selected = [entry for entry in entries if int(entry.group(8)) == index]
    if len(selected) != 1 or text.count(f'.index = {index} }}') != 1:
        _fail(f'registry has {len(selected)} canonical section table entries with index {index}, not exactly one')
    entry = selected[0]
    if tuple(int(entry.group(group), 16) for group in (1, 2, 3)) != (rom, ram, size):
        _fail(f'registry section {index} is not rom 0x{rom:08X}, ram 0x{ram:08X}, size 0x{size:08X}')
    same_extent = [other for other in entries
                   if tuple(int(other.group(group), 16) for group in (1, 2, 3)) == (rom, ram, size)]
    if len(same_extent) != 1:
        _fail('the core2 extent is not named by exactly one section table entry')
    if entry.group(4) != CORE2_FUNCS or entry.group(5) != CORE2_FUNCS:
        _fail(f'the core2 entry .funcs/.num_funcs do not both reference {CORE2_FUNCS}')
    if text.count(f'.funcs = {CORE2_FUNCS},') != 1 or text.count(f'ARRLEN({CORE2_FUNCS})') != 1:
        _fail(f'{CORE2_FUNCS} is not referenced by exactly one section table entry')
    relocs, num_relocs = entry.group(6), entry.group(7)
    named_relocs = CORE2_FUNCS[:-len('_funcs')] + '_relocs'
    if not ((relocs == 'nullptr' and num_relocs == '0')
            or (relocs == named_relocs and num_relocs == f'ARRLEN({named_relocs})')):
        _fail('the core2 entry relocation fields are not the canonical generator form')
    header = f'static FuncEntry {CORE2_FUNCS}[] = {{'
    lines = text.split('\n')
    starts = [number for number, line in enumerate(lines) if line == header]
    if len(starts) != 1 or text.count(f'{CORE2_FUNCS}[]') != 1:
        _fail(f'registry does not define exactly one canonical {CORE2_FUNCS} array')
    rows = []
    for line in lines[starts[0] + 1:]:
        if line == '};':
            break
        match = _FUNC_ROW.fullmatch(line)
        if match is None:
            _fail(f'{CORE2_FUNCS} contains a non-canonical row line')
        rows.append((match.group(1), int(match.group(2), 16), int(match.group(3), 16), line))
    else:
        _fail(f'{CORE2_FUNCS} is not terminated')
    copied = []
    for name, offset, rom_size in MAPPING_ROWS:
        found = [row for row in rows if row[0] == name]
        if len(found) != 1:
            _fail(f'{CORE2_FUNCS} lists {name} {len(found)} times, not exactly once')
        _name, actual_offset, actual_size, line = found[0]
        if actual_offset != offset or actual_size != rom_size or ram + actual_offset != int(name[5:], 16):
            _fail(f'{CORE2_FUNCS} row {name} offset 0x{actual_offset:08X}/rom_size 0x{actual_size:08X} differs from '
                  f'the normalized 0x{offset:08X}/0x{rom_size:08X} or its original vram')
        copied.append(line)
    return {'funcs': CORE2_FUNCS, 'relocs': relocs, 'num_relocs': num_relocs, 'array_rows': len(rows), 'lines': copied}


def _write(path, data):
    temporary = path.with_name(path.name + '.tmp')
    temporary.write_bytes(data)
    os.replace(temporary, path)


def _remove_outputs(output):
    '''Remove only this extractor's own outputs (and their temporaries).'''
    for name in OUTPUTS + (ROWS_OUTPUT,):
        (output / name).unlink(missing_ok=True)
        (output / (name + '.tmp')).unlink(missing_ok=True)


def _extract(args, digests, output):
    supplied = [getattr(args, name) is not None for name in MAPPING_ARGUMENTS]
    if any(supplied) and not all(supplied):
        _fail('--mapping-facts, --mapping-sha256, --original-registry and --original-registry-sha256 are all-or-none')
    mapping_mode = all(supplied)
    for key, digest in digests.items():
        if not _DIGEST.fullmatch(digest):
            _fail(f'--{key}-sha256 requires a lowercase 64-digit hex digest')
    if mapping_mode:
        for option in ('mapping_sha256', 'original_registry_sha256'):
            if not _DIGEST.fullmatch(getattr(args, option)):
                _fail('--{} requires a lowercase 64-digit hex digest'.format(option.replace('_', '-')))
    data = {key: getattr(args, key).read_bytes() for key in KEYS}
    for key in KEYS:
        _pin(getattr(args, key).name, data[key], digests[key])
    source_sha, image_sha, elf_sha, bindings_sha = (digests[key] for key in KEYS)
    if bindings_sha != BINDINGS_SHA256:
        _fail(f'bindings SHA256 {bindings_sha} is not the measured graph binding {BINDINGS_SHA256}')
    mapping_bytes = registry_bytes = registry_sha = None
    if mapping_mode:
        if args.mapping_sha256 != MAPPING_SHA256:
            _fail(f'mapping SHA256 {args.mapping_sha256} is not the admitted graph original mapping {MAPPING_SHA256}')
        mapping_bytes = args.mapping_facts.read_bytes()
        _pin(args.mapping_facts.name, mapping_bytes, MAPPING_SHA256)
        registry_sha = args.original_registry_sha256
        registry_bytes = args.original_registry.read_bytes()
        _pin(args.original_registry.name, registry_bytes, registry_sha)
    library, library_sha256 = _library()
    bindings = json.loads(data['bindings'].decode('utf-8'), object_pairs_hook=_object)
    image = data['image']
    origin, size, functions = _validate_bindings(bindings, digests, image)
    states = _validate_states(bindings, origin, size, functions)
    original = _validate_geometry(bindings, functions)
    sections, symbols = _elf(data['elf'])
    _place(sections, symbols, origin, size, functions, states)
    # The geometry object's recorded extents and positions relative to the dispatcher are historical provenance; this
    # run's ELF placement (own section, image, alignment, no overlap) is what the fixture uses.
    base = functions[DISPATCHER]
    geometry_layout_equal = all(
        functions[name]['bytes'] == functions[name]['bound_bytes']
        and functions[name]['address'] - base['address'] == functions[name]['bound_address'] - base['bound_address']
        for name in FORCE)
    registry = None
    if mapping_mode:
        mapping = json.loads(mapping_bytes.decode('utf-8'), object_pairs_hook=_object)
        mapping_rows = _validate_mapping(mapping, original)
        mapped_registry = mapping['registry_sha256']
        if mapped_registry != registry_sha:
            _fail(f'registry SHA256 {registry_sha} differs from the authenticated mapping registry_sha256 {mapped_registry}')
        registry = _registry_rows(registry_bytes.decode('utf-8').replace('\r\n', '\n').replace('\r', '\n'))
        registry.update(mapping=mapping, rows=mapping_rows)
    outputs = OUTPUTS + ((ROWS_OUTPUT,) if registry is not None else ())

    source = data['source'].decode('utf-8').replace('\r\n', '\n').replace('\r', '\n')
    bodies, frames, calls, hashes, equal = _bodies(library, source, functions)
    direct_bytes, direct_chain = _direct_bound(frames, calls)
    # The bindings' direct bound and chain are historical provenance, checked for shape and recorded with their equality.
    bound_direct = _int(_get(bindings, 'direct_stack_bound', 'direct_stack_bound'), 'direct_stack_bound')
    bound_chain = _get(bindings, 'direct_deepest_chain', 'direct_deepest_chain')
    if not isinstance(bound_chain, list) or any(name not in NAMES for name in bound_chain):
        _fail('bindings direct_deepest_chain is not a chain of authored names')
    dispatcher_frame = frames[DISPATCHER]
    handler_frame = max(frames[name] for name in HANDLERS)
    stack_bytes = _align16(MAX_DISPATCHERS * dispatcher_frame + MAX_ACTIVE_HANDLERS * handler_frame + direct_bytes)
    # The finite capacity: the measured body bound and the incoming home fit the fixture stack window.
    if direct_bytes > stack_bytes or stack_bytes + INCOMING_HOME_BYTES > STACK_WINDOW_BYTES:
        _fail(f'finite fixture body bound {stack_bytes} (direct {direct_bytes}) plus the {INCOMING_HOME_BYTES}-byte '
              f'home exceeds the {STACK_WINDOW_BYTES}-byte fixture stack window')
    bound_stack = {'direct_bytes': bound_direct, 'direct_chain': list(bound_chain), 'body_bytes': BOUND_STACK_BYTES}
    measured_stack = {'direct_bytes': direct_bytes, 'direct_chain': list(direct_chain), 'body_bytes': stack_bytes}

    image_text = (output / 'graph_fixture.bin').as_posix()
    if not image_text.isascii() or not image_text.isprintable():
        _fail('fixture image path must be printable ASCII')
    header = ('// Generated by tests/extract_graph_operation.py; do not edit.\n'
              f'// Status {OUTPUT_STATUS}: extracted fixture input only; nothing here has been compiled or executed.\n'
              f'// Inputs: boot.c {source_sha}, boot.bin {image_sha}, ELF {elf_sha},\n'
              f'// bindings {bindings_sha}, extract_heap_realloc.py {library_sha256}.\n')
    fixture = (header + '// The 21 actual authored bodies, unchanged; include inside namespace candidate.\n'
               + '\n'.join(bodies[name] for name in NAMES))
    declarations = (header + '// Prototypes of the 21 actual authored bodies; include inside namespace candidate.\n'
                    + ''.join(SIGNATURE.format(name) + ';\n' for name in NAMES))
    labels = {}
    for name in EXTERNALS:
        reference = original['references'].get(name)
        if reference is None:
            where = 'no original vram row in the bindings'
        else:
            where = 'original {} 0x{:08X}'.format(reference['section'], reference['vram'])
        labels[name] = f'{EXTERNAL_LABELS[name]}; {where}; boundary double, original body not copied'
    externals = header + '// Global extern-C original-service boundaries; the runner defines each as a recording or failing double.\n'
    for name in EXTERNALS:
        externals += f'extern "C" void {name}(uint8_t* rdram, recomp_context* ctx); // {labels[name]}\n'

    lines = ['#pragma once', header.rstrip('\n'),
             '// Finite test-shape stack: align16(4 * dispatcher frame + 3 * max actual handler frame + direct helper bound)',
             '// plus the incoming o32 home words; not a game graph recursion maximum. The runner enforces the shape.',
             f'#define GRAPH_FIXTURE_IMAGE_ORIGIN 0x{origin:08X}u',
             f'#define GRAPH_FIXTURE_IMAGE_BYTES {size}u',
             f'#define GRAPH_FIXTURE_IMAGE_PATH {json.dumps(image_text)}',
             f'#define GRAPH_FIXTURE_DIRECT_STACK_BYTES {direct_bytes}u',
             f'#define GRAPH_FIXTURE_STACK_BYTES {stack_bytes}u',
             f'#define GRAPH_FIXTURE_INCOMING_HOME_BYTES {INCOMING_HOME_BYTES}u',
             f'#define GRAPH_FIXTURE_STACK_WINDOW_BYTES {STACK_WINDOW_BYTES}u',
             f'#define GRAPH_FIXTURE_MAX_ACTIVE_HANDLERS {MAX_ACTIVE_HANDLERS}u',
             f'#define GRAPH_FIXTURE_MAX_DISPATCHERS {MAX_DISPATCHERS}u',
             f'#define GRAPH_FIXTURE_DISPATCHER_FRAME_BYTES {dispatcher_frame}u',
             f'#define GRAPH_FIXTURE_HANDLER_FRAME_BYTES {handler_frame}u',
             '// Measured linked state extents; the runner compares loaded bytes and never repairs them.']
    for macro, symbol, _bytes, _align in STATES:
        lines.append('#define GRAPH_FIXTURE_{} 0x{:08X}u'.format(macro, states[symbol]['address']))
        lines.append('#define GRAPH_FIXTURE_{}_BYTES {}u'.format(macro, states[symbol]['bytes']))
    lines.append('// Original data, table and replaced-handler addresses named by the bindings; no original bytes are copied.')
    for name in DATA_VIEWS:
        lines.append('#define GRAPH_FIXTURE_ORIGINAL_{} 0x{:08X}u'.format(name, original['data_views'][name]['address']))
    for table in original['tables']:
        lines.append('#define GRAPH_FIXTURE_ORIGINAL_{} 0x{:08X}u'.format(table['symbol'], table['address']))
    for name in FORCE:
        lines.append('#define GRAPH_FIXTURE_ORIGINAL_{} 0x{:08X}u'.format(name.upper(), original['references'][name]['vram']))

    manifest = {
        'schema': 1,
        'status': OUTPUT_STATUS,
        'executed': False,
        'pins': {'boot.c': source_sha, 'boot.bin': image_sha, 'boot.elf': elf_sha, 'bindings': bindings_sha,
                 'extract_heap_realloc.py': library_sha256, 'bindings_status': BINDINGS_STATUS,
                 'geometry_object_sha256': GEOMETRY_OBJECT_SHA256, 'table_routes_sha256': TABLE_ROUTES_SHA256},
        'image': {'origin': origin, 'bytes': size, 'path': image_text,
                  'copy': 'graph_fixture.bin is the exact authenticated boot.bin'},
        'membership': list(NAMES),
        'functions': {name: {'elf_symbol': name, 'address': functions[name]['address'],
                             'address_hex': '0x{:08X}'.format(functions[name]['address']),
                             'bytes': functions[name]['bytes'], 'section': functions[name]['section'],
                             'frame_bytes': frames[name], 'bound_frame_bytes': functions[name]['frame_bytes'],
                             'frame_equal': frames[name] == functions[name]['frame_bytes'], 'direct_calls': calls[name],
                             'indirect_calls': [CALLBACK_FORM] * INDIRECT.get(name, 0),
                             'body_sha256': hashes[name], 'bound_body_sha256': functions[name]['body_sha256'],
                             'body_equal': equal[name], 'bound_address': functions[name]['bound_address'],
                             'bound_bytes': functions[name]['bound_bytes'],
                             'bytes_source': functions[name]['bytes_source']}
                      for name in NAMES},
        'external_services': [{'name': name, 'label': labels[name]} for name in EXTERNALS],
        'dynamic_calls': {DISPATCHER: {'form': CALLBACK_FORM, 'count': INDIRECT[DISPATCHER],
                                       'targets': 'not enumerated: current handler table words are data resolved at run time; '
                                                  'the later runner supplies a closed, depth-limited lookup'}},
        'state_ranges': states,
        'stack': {'direct_bytes': direct_bytes, 'direct_chain': list(direct_chain),
                  'dispatcher_frame_bytes': dispatcher_frame, 'handler_frame_bytes': handler_frame,
                  'handler_frames': {name: frames[name] for name in HANDLERS},
                  'max_active_handlers': MAX_ACTIVE_HANDLERS, 'max_dispatchers': MAX_DISPATCHERS,
                  'body_bytes': stack_bytes, 'incoming_home_bytes': INCOMING_HOME_BYTES,
                  'window_bytes': STACK_WINDOW_BYTES, 'bound': bound_stack, 'bound_equal': bound_stack == measured_stack,
                  'formula': 'align16(4 * func_800DE2A4 frame + 3 * max actual handler frame + direct helper bound)',
                  'limit': 'Finite test-shape bound only. The direct-call maximum is not a recursion bound; graph '
                           'recursion runs only through the two dispatcher sites. The runner must reject a fourth '
                           'active handler and bound lookups. Not a game graph recursion maximum.'},
        'original': original,
        'geometry_layout_equal': geometry_layout_equal,
        'outputs': list(outputs),
        'limits': ['Extracted fixture input, not an operation pass; this tool compiled and executed nothing.',
                   'The 12 external services are boundary doubles; no original math, animation, point/list/leaf '
                   'handler or other original body is copied or executed.',
                   'No native runtime registry, provider qualification, RT64, pixel, player or renderer claim.'],
    }
    rows_bytes = None
    if registry is not None:
        provenance = ('// The five actual ordinary FuncEntry row lines of {} (core2 index {}, rom 0x{:08X}, ram 0x{:08X},\n'
                      '// size 0x{:08X}) in the selected raw recomp_overlays.inl {},\n').format(
                          CORE2_FUNCS, CORE2['index'], CORE2['rom'], CORE2['ram'], CORE2['size'], registry_sha)
        rows_text = (header + provenance
                     + f'// copied unchanged in the normalized order of graph original mapping {MAPPING_SHA256}.\n'
                     + '// Include inside namespace candidate after the actual21 declarations: the unqualified provider\n'
                     + '// names bind to those candidate functions. Runtime registration input only, not a runtime pass.\n'
                     + f'static FuncEntry {ROWS_ARRAY}[] = {{\n'
                     + ''.join(line + '\n' for line in registry['lines'])
                     + '};\n')
        rows_bytes = rows_text.encode('utf-8')
        manifest['pins']['graph_original_mapping'] = MAPPING_SHA256
        manifest['pins']['original_registry'] = registry_sha
        manifest['original_mapping'] = {
            'status': MAPPING_STATUS,
            'mapping_sha256': MAPPING_SHA256,
            'registry_sha256': registry_sha,
            'registry': 'selected raw recomp_overlays.inl (authenticated against the argument and the mapping); '
                        'distinct from the boot composition registry pinned by the bindings',
            'core2': dict(CORE2, section=CORE2_SECTION, funcs=registry['funcs'],
                          num_funcs='ARRLEN({})'.format(registry['funcs']), relocs=registry['relocs'],
                          num_relocs=registry['num_relocs'], array_rows=registry['array_rows']),
            'rows': [dict(row, original_vram_hex='0x{:08X}'.format(row['original_vram'])) for row in registry['rows']],
            'table_routes_sha256': TABLE_ROUTES_SHA256,
            'include': {'name': ROWS_OUTPUT, 'array': ROWS_ARRAY, 'rows': len(registry['lines']),
                        'sha256': _sha(rows_bytes),
                        'content': 'the five actual canonical row lines, unchanged; no original body or other registry data'},
            'prior_include_sha256': registry['mapping']['include_sha256'],
            'prior_include': 'root private earlier formatting/output history; not compared with this measured include',
        }
        manifest['limits'].append('graph_original_rows.inc copies five actual ordinary registry row lines as runtime '
                                  'registration input; no runtime mapping, interposition or provider pass is claimed.')
    _write(output / 'graph_fixture.inc', fixture.encode('utf-8'))
    _write(output / 'graph_fixture_declarations.inc', declarations.encode('utf-8'))
    _write(output / 'graph_fixture_externals.inc', externals.encode('utf-8'))
    _write(output / 'graph_fixture_layout.h', ('\n'.join(lines) + '\n').encode('utf-8'))
    _write(output / 'graph_fixture.bin', image)
    if rows_bytes is not None:
        _write(output / ROWS_OUTPUT, rows_bytes)
    _write(output / 'graph_fixture_manifest.json',
           (json.dumps(manifest, indent=2, sort_keys=True) + '\n').encode('utf-8'))
    return 0 if registry is None else len(registry['lines'])


def _arguments(argv):
    parser = argparse.ArgumentParser(description='Extract the actual graph operation fixture input (not an operation pass).',
                                     allow_abbrev=False)
    for key in KEYS:
        parser.add_argument(f'--{key}-sha256', required=True, metavar='HEX')
    # Optional all-or-none mapping group, checked before any output is written.
    parser.add_argument('--mapping-facts', type=Path, metavar='MAPPING_JSON')
    parser.add_argument('--mapping-sha256', metavar='HEX')
    parser.add_argument('--original-registry', type=Path, metavar='RECOMP_OVERLAYS_INL')
    parser.add_argument('--original-registry-sha256', metavar='HEX')
    for key in KEYS:
        parser.add_argument(key, type=Path, metavar=METAVARS[key])
    parser.add_argument('output', type=Path, metavar='OUTPUT_DIR')
    return parser.parse_args(argv)


def main(argv=None) -> int:
    args = _arguments(argv)
    digests = {key: getattr(args, key + '_sha256') for key in KEYS}
    output = args.output.resolve()
    try:
        output.mkdir(parents=True, exist_ok=True)
        _remove_outputs(output)
        rows = _extract(args, digests, output)
    except Exception as error:
        try:
            _remove_outputs(output)
        except OSError:
            pass
        print(f'extract_graph_operation: FAIL: {type(error).__name__}: {error}', file=sys.stderr)
        return 1
    mapped = f'; {rows} actual ordinary core2 rows in {ROWS_OUTPUT}' if rows else ''
    print(f'extract_graph_operation: {len(NAMES)} authored bodies and {len(EXTERNALS)} external boundaries '
          f'extracted{mapped}; {OUTPUT_STATUS}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
