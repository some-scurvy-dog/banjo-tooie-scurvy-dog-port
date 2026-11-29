#!/usr/bin/env python3
'''Extract the selected shadow producer operation fixture input (authored generated guest bodies only).

Authenticates boot.c, the linked boot.bin and ELF and the root-normalized bindings JSON against four
caller-supplied digests, and runs the canonical extract_heap_realloc.py library from its current sibling
bytes (a build dependency). The bindings must be the measured schema1 selected_shadow_producer input; the source-only
BINDING_TEMPLATE.json is refused.

Copies exactly eighteen whole canonical generated definitions: the nine shadow producer owners (included in
namespace candidate) and the nine actual helpers (included in namespace actual_helpers), among them
tooie_bk_scope_end, the transitive callee of tooie_bk_shadow_end. It never copies an original game body, the
same-image func_800DE448 draw component (a declared boundary only) or the tooie_bridge_required_stop native
import (declared only). Before writing anything it checks:
  - the bindings schema, three pins, selected profile, six source paths and roots;
  - same-run ELF placement of the eighteen bodies and func_800DE448 (measured size and section; owners in the
    force-patch section) and of the seven states at their bound state-view widths (recorded rows are provenance);
  - each measured r29 frame form, and the whole ordered direct-call sequence equal to its bound semantic call
    oracle, with zero indirect calls;
  - the closed outgoing routes: 76 root-mapped original services, func_800DE448 and the required stop;
  - zero RELOC/section_addresses uses (a nonempty relocation observation is refused) and the one do_break site;
  - the measured deepest acyclic direct stack chain and the one finite nested fixture shape.

N64Recomp resolves original absolute HI16/LO16 references into the image, so raw ELF code may differ from the
pinned image; no raw byte equality is asserted. Root's independently reviewed static reference fixup proof is
carried as a provenance reference only.

Invokes no compiler, code generator or process and reads no original body or asset. Extraction is not an
operation PASS: the manifest records executed false.

usage: extract_shadow_producer_operation.py --source-sha256 HEX --image-sha256 HEX --elf-sha256 HEX
       --bindings-sha256 HEX BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR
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

PROGRAM = 'extract_shadow_producer_operation.py'
LIBRARY = Path(__file__).resolve().with_name('extract_heap_realloc.py')
TEMPLATE_SHA256 = '8e231bb390ef811083e1207129c2aa65672b9f93e4d7519333aeac2c11f90929'
TEMPLATE_STATUS = 'TEMPLATE_NOT_EXECUTABLE_ROOT_MEASUREMENT_REQUIRED'
OPERATION = 'selected_shadow_producer'
STATUS = 'MEASURED_SHADOW_PRODUCER_OPERATION_INPUT_NOT_OPERATION_PASS'
EXTRACTED_STATUS = 'EXTRACTED_SHADOW_PRODUCER_FIXTURE_INPUT_NOT_OPERATION_PASS'
KEYS = ('source', 'image', 'elf', 'bindings')
METAVARS = {'source': 'BOOT_C', 'image': 'BOOT_BIN', 'elf': 'BOOT_ELF', 'bindings': 'BINDINGS_JSON'}
PIN_LABELS = {'source': 'boot.c', 'image': 'boot.bin', 'elf': 'boot.elf'}
INPUT_LABELS = dict(PIN_LABELS, bindings='bindings.json')
IMAGE_ORIGIN = '0x80801000'

OWNERS = ('func_800A5DB0', 'func_800A5EC4', 'func_800A6250', 'func_800A69F0', 'func_800A6B24', 'func_800C8A98',
          'func_800C90AC', 'func_800C90D0', 'func_800C90F4')
HELPERS = ('tooie_bk_shadow_route', 'tooie_bk_shadow_light_event', 'tooie_bk_shadow_begin', 'tooie_bk_shadow_end',
           'tooie_bk_scope_end', 'tooie_shadow_rectangle_args', 'tooie_shadow_mode_begin', 'tooie_shadow_mode_end',
           'tooie_shadow_complete')
SUBJECTS = OWNERS + HELPERS
# The owners replace original functions and must be emitted from the force-patch section. Every subject's address,
# size, section, frame and stack are measured from the same-run boot.elf/boot.c. The bound ordered direct calls stay
# the semantic oracle; the other function rows are provenance.
FORCE_SECTION = '.recomp_force_patch'
# tooie_bk_scope_end is the real transitive helper called by the actual tooie_bk_shadow_end. The other eight
# helpers are the ones the producer owners call directly (the runner may forward those eight).
SCOPE_END = 'tooie_bk_scope_end'
SCOPE_END_CALLER = 'tooie_bk_shadow_end'
PRODUCER_HELPERS = tuple(name for name in HELPERS if name != SCOPE_END)

# Fixed original service identities: 74 called by the owners plus the two view/phase getters of
# tooie_bk_shadow_begin. Generated spellings come only from the authenticated root binding.
OWNER_SERVICES = (
    '_babackpack_entrypoint_1', '_babackpack_entrypoint_2', '_babackpack_get_scale', '_bapreload_entrypoint_1',
    '_gclightsDll_entrypoint_0', '_gclightsDll_entrypoint_1', '_gclightsDll_entrypoint_2',
    'baroll_get', 'func_80013A7C', 'func_8001575C', 'func_80019CD4', 'func_8008CA74', 'func_80092738', 'func_80092B04',
    'func_80092BDC', 'func_80092BE8', 'func_80092E80', 'func_8009BFCC', 'func_800A06E8', 'func_800A61D4', 'func_800A7180',
    'func_800AE708', 'func_800B2354', 'func_800B27E0', 'func_800B2840', 'func_800C6A7C', 'func_800C8760', 'func_800C878C',
    'func_800C8800', 'func_800C8898', 'func_800C89A8', 'func_800C8CB8', 'func_800C8D4C', 'func_800C8E84', 'func_800D674C',
    'func_800DF330', 'func_800DF41C', 'func_800DF540', 'func_800DF72C', 'func_800DF830', 'func_800E4190', 'func_800E7CF4',
    'func_800EE780', 'func_800EE7F8', 'func_800EE97C', 'func_800EEAA4', 'func_800EF04C', 'func_800EF174', 'func_800EF334',
    'func_800EFA4C', 'func_800EFB24', 'func_800EFD24', 'func_800F10B4', 'func_800F1988', 'func_800F23D0', 'func_800F254C',
    'func_800F274C', 'func_800F27D4', 'func_800F53D0', 'func_800F5410', 'func_800F554C', 'func_800F5680', 'func_800F5BC4',
    'mlAbsF', 'mlMtxGet', 'mlMtxRotPitch', 'mlMtxRotRoll', 'mlMtxRotYaw', 'osVirtualToPhysical', 'sqrtf',
    'vector_begin', 'vector_end', 'vector_index_of', 'vector_push_back',
)
HELPER_SERVICES = ('func_800A89F8', 'func_800EB854')
ORIGINAL_SERVICES = OWNER_SERVICES + HELPER_SERVICES
PUBLIC_OS = 'osVirtualToPhysical'

# The one explicit component boundary: an existing same-image draw provider outside the eighteen subjects.
DE448 = 'func_800DE448'
COMPONENT_ROUTE = 'same_image_draw_component'
COMPONENT_SECTION = '.recomp_patch'
DE448_SITES = {'func_800A5DB0': 1, 'func_800A6250': 2}
# The one existing selected native boundary (throws in the later runner; never copied).
REQUIRED_STOP = 'tooie_bridge_required_stop'
REQUIRED_STOP_ROUTE = 'required_stop'
REQUIRED_STOP_SITE = 3
REQUIRED_STOP_CALLER = 'tooie_shadow_complete'
# The one admitted do_break site (SHADOW_GUARDED_DIVISION_LINKED_63, the selected rounded-zero guard) and the owner
# whose measured frame locates its incoming fifth (alpha) word for the runner.
BREAK_OWNER = 'func_800A5EC4'
ALPHA_FRAME_OWNER = 'func_800A6250'

NESTED_OUTER_ROOT = 'func_800A6250'
NESTED_ROOT = 'func_800A5DB0'
INCOMING_HOME_BYTES = 16
INCOMING_ARGUMENT_BYTES = 32
FIXTURE_SHAPE_FIXED = {'nested_outer_root': NESTED_OUTER_ROOT, 'component_boundary': DE448,
                       'nested_root': NESTED_ROOT, 'maximum_nested_entries': 1,
                       'incoming_home_bytes': INCOMING_HOME_BYTES, 'incoming_argument_bytes': INCOMING_ARGUMENT_BYTES}
SHAPE_KEYS = tuple(FIXTURE_SHAPE_FIXED) + ('nested_stack_bytes', 'stack_bytes')

PROFILE = {'TOOIE_ACTOR_PALETTE': 1, 'TOOIE_BASELINE_HOST': 1, 'TOOIE_BK_PIPELINE': 1, 'TOOIE_BRIDGE_REQUIRED_STOP': 1,
           'TOOIE_HAND862': 0, 'TOOIE_PLAYER_BOUNDARY': 0, 'TOOIE_PRE_BACKGROUND': 1}
# The six maintained source inputs: CMake build dependencies of this fixture. The binding's recorded digests are
# provenance only; the same-run boot.c/ELF triple is the compiled product of the current sources.
SOURCE_INPUT_PATHS = ('patches/shadow_producer.c', 'patches/shadow_producer.h', 'patches/silo/bk_shadow_attach.inc',
                      'patches/silo/bk_pipeline.c', 'patches/silo/bk_cut.inc', 'patches/camera/shadow_projection.c')
STATES = {'bk_state': 'tooie_bk_state', 'bk_shadow': 'tooie_bk_shadow', 'bk_float': 'tooie_bk_float',
          'bk_cut': 'tooie_bk_cut', 'bridge_state': 'tooie_render_bridge_state', 'camera_state': 'tooie_camera_state',
          'shadow_state': 'shadow_pending'}
DATA_VIEWS = ('D_8011A2F8', 'D_8011A350', 'D_8011A9CC', 'D_8011A9D8', 'D_8011A9E0', 'D_80127658', 'D_8012AB00',
              'D_80132ED0', 'D_80135450', 'D_80127674', 'D_8012D558', 'D_8012D500')
# Source-fixed view widths. The remaining five views take root's source-backed field widths. All are typed
# views of existing original data, never recovered allocation maxima.
FIXED_VIEW_BYTES = {'D_8011A2F8': 0, 'D_8011A350': 0, 'D_8011A9CC': 12, 'D_8011A9D8': 8, 'D_8011A9E0': 12,
                    'D_80127658': 4, 'D_8012AB00': 4}

# shadow_producer.h ShadowReceiver and ShadowLightRecord offsets and constants (source-fixed scalars).
RECEIVER_OFFSETS = (('POSITION', 0x04), ('GROUND', 0x24), ('ROTATION_X', 0x44), ('ROTATION_Y', 0x48),
                    ('SCALE', 0x58), ('OWNER', 0x76), ('FLAGS', 0x7E))
RECEIVER_COMPLETED = 0x10
OWNER_SLOT_SHIFT = 7
LIGHT_RECORD_BYTES = 0x1C
LIGHT_OFFSETS = (('BYTE_14', 0x14), ('FLAGS', 0x15), ('STATE_CHANGED', 0x16), ('STATE', 0x17),
                 ('STATE_CLEARED', 0x18), ('BYTE_19', 0x19))
SEAMS = (('BODY', 0), ('ATTACHMENT', 1), ('BLOB', 2))

TOP_KEYS = ('schema', 'operation', 'status', 'pins', 'image_origin', 'image_bytes', 'profile', 'source_inputs', 'roots',
            'functions', 'original_services', 'component_boundaries', 'native_boundaries', 'states',
            'original_data_views', 'relocation_sections', 'relocation_observation', 'reference_fixup_observation',
            'direct_stack_bytes', 'direct_deepest_chain', 'fixture_shape')
FUNCTION_KEYS = ('role', 'section', 'address', 'bytes', 'frame_bytes', 'body_sha256', 'direct_calls', 'indirect_calls')
SERVICE_KEYS = ('original_name', 'generated_name', 'route', 'reference_section_index', 'address', 'bytes')
COMPONENT_KEYS = ('route', 'section', 'address', 'bytes', 'limit')
NATIVE_KEYS = ('route', 'address', 'site')
STATE_KEYS = ('symbol', 'address', 'bytes', 'section', 'image_offset', 'initialization')
VIEW_KEYS = ('address', 'source_view_bytes', 'allocation_claim')
RELOCATION_KEYS = ('body_count', 'uses', 'measurement_sha256')
FIXUP_KEYS = ('proof_sha256', 'scope')

OWNERS_INC = 'shadow_producer_fixture_owners.inc'
HELPERS_INC = 'shadow_producer_fixture_helpers.inc'
DECLARATIONS_INC = 'shadow_producer_fixture_declarations.inc'
EXTERNALS_INC = 'shadow_producer_fixture_externals.inc'
LAYOUT_H = 'shadow_producer_fixture_layout.h'
RELOCATIONS_INC = 'shadow_producer_fixture_relocations.inc'
IMAGE_BIN = 'shadow_producer_fixture.bin'
MANIFEST_JSON = 'shadow_producer_fixture_manifest.json'
# The manifest is last: it is replaced only after every other output is in place.
OUTPUTS = (OWNERS_INC, HELPERS_INC, DECLARATIONS_INC, EXTERNALS_INC, LAYOUT_H, RELOCATIONS_INC, IMAGE_BIN,
           MANIFEST_JSON)
SIGNATURE = 'RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)'
EXTERN = 'extern "C" void {}(uint8_t* rdram, recomp_context* ctx);'

SHF_ALLOC = 0x2
SHF_EXECINSTR = 0x4
SHT_PROGBITS = 1
SHT_SYMTAB = 2

RELOCATION_LIMIT = ('Extractor rescanned the eighteen bodies for RELOC/section_addresses uses and found none. '
                    'No runtime relocation contract exists; any nonempty observation is refused.')
FIXUP_LIMIT = ('Provenance reference to root independently reviewed static original-reference fixup proof. '
               'It is not a relocation-equivalence claim verified by this extractor.')
STACK_LIMIT = ('Finite fixture shape: the deepest acyclic direct chain of the eighteen subjects, or func_800A6250 with '
               'one nested func_800A5DB0 entry through its first func_800DE448 boundary (no simulated DE448 guest frame, '
               'no reentry). Not a game stack maximum. The 32-byte entry argument reservation is separate.')
PROOF_LIMITS = (
    'Extraction only: no compiler, code generator, build or process ran and no operation executed (executed false). '
    'This is fixture input, not an operation PASS.',
    'Root final post-shadow composition is not measured here. Subject and DE448 addresses, sizes and sections (owners '
    'in .recomp_force_patch, DE448 in .recomp_patch), r29 frames, the do_break PC and the stack shape are same-run '
    'boot.elf/boot.c measurements; recorded rows and body digests are provenance. Each subject\'s ordered direct calls '
    'must equal the bound call oracle; state addresses and widths are same-run (each the one symbol\'s st_size) and '
    'state sections stay bound.',
    'func_800DE448 is the one same-image draw component boundary outside the eighteen subjects. Its definition is bound '
    'in boot.c and the ELF but never extracted or copied; no DE448, model or draw policy is implemented.',
    'tooie_bridge_required_stop is the existing selected native import at complete site 3. It is declared only, never '
    'defined or copied; root binds its native identity separately.',
    'Original services are declared by root-measured generated spellings only. Their rows carry normalized original '
    'identities, not ELF st_value; no original game body, data byte or asset is copied or required.',
    'No raw ELF/image byte-equality assertion for code: N64Recomp resolves original absolute HI16/LO16 references into '
    'the image. Each state\'s image bytes must equal its current linked ELF bytes (ordinary initialized data). '
    + FIXUP_LIMIT,
    STACK_LIMIT,
    'States are measured ELF and image ranges. The runner loads the authored image, checks only header words and '
    'explicitly initializes synthetic RDRAM; no game restart or load reset guarantee is claimed.',
    'Original data views are typed source views, not recovered allocations; no original bytes are exported.',
    'No graph21, original math, runtime provider mapping, pixel or player claim. Model23 and BK-shadow helper/model '
    'tests remain separate retained evidence. Original-public, ABI, radius, source and readability proofs are '
    'independent and not reimplemented here.',
)

if (len(set(ORIGINAL_SERVICES)) != 76 or len(set(SUBJECTS)) != 18 or set(ORIGINAL_SERVICES) & set(SUBJECTS)
        or len(DATA_VIEWS) != 12 or len(STATES) != 7):
    raise RuntimeError('internal fixed identity sets are inconsistent')

_DIGEST = re.compile(r'[0-9a-f]{64}')
_ADDRESS = re.compile(r'0x[0-9A-Fa-f]{8}')
_IDENTIFIER = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
_SECTION = re.compile(r'\.[A-Za-z0-9_.$]+')
_R29_WRITE = re.compile(r'ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)')
_R29_ADJUST = re.compile(r'(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$')
_FP_CAPTURE = re.compile(r'(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$')
_FP_RESTORE = re.compile(r'(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$')
_CALL_SITE = re.compile(r'\(rdram, ctx\)')
_DIRECT_CALL = re.compile(r'(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$')
_DEFINITION = re.compile(r'(?m)^[^\n;{}]*?\b([A-Za-z_]\w*)\(uint8_t\* rdram, recomp_context\* ctx\)\s*\{')
_RELOCATION_USE = re.compile(r'RELOC|section_addresses')
_BREAK_USE = re.compile(r'\bdo_break\(')
_BREAK_SITE = re.compile(r'(?m)^[ \t]*do_break\((0[xX][0-9A-Fa-f]+|[1-9][0-9]*)u?\);[ \t]*(?://.*)?$')


def _fail(message):
    raise RuntimeError(message)


def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _pin(label, data, expected):
    actual = _sha(data)
    if actual != expected:
        _fail(f'{label} SHA256 {actual} differs from pin {expected}')


def _library():
    '''Execute the canonical extractor from its current sibling bytes (no search-path import); returns its digest too.'''
    data = LIBRARY.read_bytes()
    module = types.ModuleType('extract_heap_realloc_pinned')
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), 'exec'), module.__dict__)
    return module, _sha(data)


def _unique_pairs(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f'duplicate JSON key {key!r}')
        result[key] = value
    return result


def _no_constant(text):
    raise ValueError(f'non-finite JSON constant {text}')


def _record(label, value, keys):
    if not isinstance(value, dict) or set(value) != set(keys):
        found = sorted(value) if isinstance(value, dict) else type(value).__name__
        _fail(f'{label}: expected exactly the keys {sorted(keys)}, found {found}')
    return value


def _integer(label, value, minimum):
    if type(value) is not int or value < minimum:
        _fail(f'{label}: expected an integer >= {minimum}, found {value!r}')
    return value


def _text(label, value):
    if not isinstance(value, str) or not value.strip():
        _fail(f'{label}: expected a nonempty string, found {value!r}')
    return value


def _digest(label, value):
    if not isinstance(value, str) or not _DIGEST.fullmatch(value):
        _fail(f'{label}: expected a lowercase 64-digit hex digest, found {value!r}')
    return value


def _address(label, value):
    if not isinstance(value, str) or not _ADDRESS.fullmatch(value):
        _fail(f'{label}: expected a 0x-prefixed eight-digit hex address, found {value!r}')
    return int(value, 16)


def _section(label, value):
    if not isinstance(value, str) or not _SECTION.fullmatch(value):
        _fail(f'{label}: expected an actual ELF section name, found {value!r}')
    return value


def _same(left, right):
    '''Typed equality: 1 and true, or 1 and 1.0, are different binding values.'''
    return json.dumps(left, sort_keys=True) == json.dumps(right, sort_keys=True)


def _inside(label, address, size, origin, end):
    if not origin <= address < address + size <= end:
        _fail(f'{label}: extent 0x{address:08X}+{size} is outside the pinned image 0x{origin:08X}..0x{end:08X}')


def _placed_text(recorded, address):
    '''Same-run address in the recorded string's own spelling (unchanged values stay byte-identical).'''
    if int(recorded, 16) == address:
        return recorded
    return ('0x{:08x}' if any(c in 'abcdef' for c in recorded[2:]) else '0x{:08X}').format(address)


def _align16(value):
    return (value + 15) & ~15


def _frame(name, body):
    '''Return the function's r29 frame size in bytes (the established model parser).

    Accepted forms:
      - no r29 writes at all (frame 0);
      - one negative r29 prologue adjustment with matching positive restores (multiple ordinary epilogues);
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


def _calls(name, body):
    '''Whole ordered direct callee sequence. Every subject is bound with zero indirect or dynamic calls.'''
    if 'LOOKUP_FUNC' in body:
        _fail(f'{name}: LOOKUP_FUNC dynamic call refused (every subject has zero indirect calls)')
    direct = _DIRECT_CALL.findall(body)
    sites = len(_CALL_SITE.findall(body))
    if len(direct) != sites:
        _fail(f'{name}: unknown call form ({sites} call sites, {len(direct)} ordinary direct calls)')
    return direct


def _stack_bound(frames, calls):
    '''Deepest acyclic direct chain over the eighteen subjects (ordinary DFS; external callees add no frame).'''
    memo = {}

    def deepest(name, active):
        if name in active:
            _fail('recursive shadow producer call chain: ' + ' -> '.join(active + (name,)))
        if name not in memo:
            best = (0, ())
            for callee in calls[name]:
                if callee in frames:
                    found = deepest(callee, active + (name,))
                    if found[0] > best[0]:
                        best = found
            memo[name] = (frames[name] + best[0], (name,) + best[1])
        return memo[name]

    total, chain = max((deepest(name, ()) for name in SUBJECTS), key=lambda item: item[0])
    return total, chain, memo


def _cstring(elf, start, label):
    stop = elf.find(b'\0', start) if 0 <= start < len(elf) else -1
    if stop < 0:
        _fail(f'linked ELF {label} at offset {start} is not a terminated string')
    return elf[start:stop].decode('ascii', 'replace')


def _elf(elf):
    '''ELF32 big-endian section headers, section names and every symbol (value, size, section index) by name.'''
    if len(elf) < 0x34 or elf[:6] != b'\x7fELF\x01\x02':
        _fail('linked ELF is not ELF32 big-endian')
    shoff = struct.unpack_from('>I', elf, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from('>HHH', elf, 0x2E)
    if shentsize != 40 or not shnum or shstrndx >= shnum or shoff + shnum * shentsize > len(elf):
        _fail('linked ELF section header table is malformed')
    sections = [struct.unpack_from('>10I', elf, shoff + index * shentsize) for index in range(shnum)]
    names = [_cstring(elf, sections[shstrndx][4] + section[0], 'section name') for section in sections]
    symbols = collections.defaultdict(list)
    for section in sections:
        if section[1] != SHT_SYMTAB:
            continue
        if section[9] != 16 or section[6] >= shnum or section[5] % 16 or section[4] + section[5] > len(elf):
            _fail('linked ELF symbol table is malformed')
        strings = sections[section[6]][4]
        for offset in range(section[4], section[4] + section[5], 16):
            name, value, size, _info, _other, index = struct.unpack_from('>IIIBBH', elf, offset)
            symbols[_cstring(elf, strings + name, 'symbol name')].append((value, size, index))
    if not symbols:
        _fail('linked ELF has no symbol table')
    return sections, names, symbols


def _bind(elf, raw, image, label, name, section, executable, origin, end):
    '''Same-run placement of a state: the one defined symbol with its measured nonzero size, inside one allocated
    PROGBITS section of the bound name and kind and inside the pinned image, whose image bytes equal its current linked
    ELF bytes. Returns (address, size); the recorded address and width are provenance.'''
    sections, names, symbols = elf
    defined = [row for row in symbols.get(name, ()) if row[2] != 0]
    if len(defined) != 1 or not defined[0][1]:
        _fail(f'{label}: ELF symbol {name} is not uniquely defined with a nonzero measured size (defined rows {defined})')
    address, size, index = defined[0]
    if index >= len(sections):
        _fail(f'{label}: ELF symbol {name} is not in an ordinary section (index 0x{index:X})')
    header = sections[index]
    kind = 'executable' if executable else 'non-executable'
    if names[index] != section:
        _fail(f'{label}: ELF symbol {name} is in section {names[index]!r}, bound {section!r}')
    if header[1] != SHT_PROGBITS or not header[2] & SHF_ALLOC or bool(header[2] & SHF_EXECINSTR) != executable:
        _fail(f'{label}: ELF section {section} is not an allocated {kind} section')
    if address < header[3] or address + size > header[3] + header[5]:
        _fail(f'{label}: {name} extent is not inside its section {section}')
    _inside(label, address, size, origin, end)
    start = header[4] + address - header[3]
    if raw[start:start + size] != image[address - origin:address - origin + size]:
        _fail(f'{label}: the image bytes of {name} are not its current linked initializer')
    return address, size


def _place(elf, label, name, origin, end):
    '''Same-run placement of a candidate function: the one defined symbol, its ELF size and its allocated executable
    section, inside the pinned image. Returns (address, size, section name); nothing is compared with a bound row.'''
    sections, names, symbols = elf
    defined = [row for row in symbols.get(name, ()) if row[2] != 0]
    if len(defined) != 1:
        _fail(f'{label}: ELF symbol {name} is not uniquely defined (defined rows {defined})')
    address, size, index = defined[0]
    if not size or size % 4 or address % 4:
        _fail(f'{label}: ELF symbol {name} 0x{address:08X}+{size} is not a nonempty word-aligned instruction extent')
    if index >= len(sections):
        _fail(f'{label}: ELF symbol {name} is not in an ordinary section (index 0x{index:X})')
    header = sections[index]
    if not header[2] & SHF_ALLOC or not header[2] & SHF_EXECINSTR:
        _fail(f'{label}: ELF section {names[index]} is not an allocated executable section')
    if address < header[3] or address + size > header[3] + header[5]:
        _fail(f'{label}: {name} extent is not inside its section {names[index]}')
    _inside(label, address, size, origin, end)
    return address, size, names[index]


def _validate(b, digests, image):
    '''Check the measured binding record by record. Returns the parsed addresses; raw rows stay in b.'''
    if not isinstance(b, dict):
        _fail('bindings are not a JSON object')
    if b.get('status') == TEMPLATE_STATUS or digests['bindings'] == TEMPLATE_SHA256:
        _fail('bindings are the source-only BINDING_TEMPLATE.json (TEMPLATE_NOT_EXECUTABLE_ROOT_MEASUREMENT_REQUIRED); '
              'it is not executable: root must supply its coherent measured shadow-union binding')
    _record('bindings', b, TOP_KEYS)
    status = b['status']
    if not _same(b['schema'], 1) or b['operation'] != OPERATION or status != STATUS:
        _fail(f'bindings are not the measured schema1 {OPERATION} input (status {status!r})')
    pins = _record('bindings pins', b['pins'], tuple(PIN_LABELS.values()))
    # The recorded boot triple is measurement provenance; the files are pinned by the same-run CLI digests.
    image_origin = b['image_origin']
    if image_origin != IMAGE_ORIGIN:
        _fail(f'bindings image_origin {image_origin!r} is not {IMAGE_ORIGIN}')
    origin = int(IMAGE_ORIGIN, 16)
    _integer('bindings image_bytes', b['image_bytes'], 1)
    size = len(image)
    end = origin + size
    if not _same(b['profile'], PROFILE):
        _fail('bindings profile is not the selected BK/HOST profile (ACTOR1 HOST1 BK1 STOP1 HAND0 PLAYER0 PRE1)')
    sources = b['source_inputs']
    if not isinstance(sources, dict) or set(sources) != set(SOURCE_INPUT_PATHS):
        _fail('bindings source_inputs are not exactly the six maintained source paths')
    for path in SOURCE_INPUT_PATHS:
        _digest(f'bindings source_inputs {path}', sources[path])
    if not _same(b['roots'], list(OWNERS)):
        _fail('bindings roots are not the nine owners in OWNERS order')

    spans = []
    functions = b['functions']
    if not isinstance(functions, dict) or set(functions) != set(SUBJECTS):
        _fail('bindings functions are not exactly the eighteen fixed subjects')
    addresses = {}
    for name in SUBJECTS:
        label = f'function {name}'
        row = _record(label, functions[name], FUNCTION_KEYS)
        role = 'owner' if name in OWNERS else 'helper'
        if row['role'] != role:
            _fail(f'{label}: role is not {role}')
        _section(f'{label} section', row['section'])
        address = _address(f'{label} address', row['address'])
        extent = _integer(f'{label} bytes', row['bytes'], 1)
        _integer(f'{label} frame_bytes', row['frame_bytes'], 0)
        _digest(f'{label} body_sha256', row['body_sha256'])
        calls = row['direct_calls']
        if not isinstance(calls, list) or not all(isinstance(c, str) and _IDENTIFIER.fullmatch(c) for c in calls):
            _fail(f'{label}: direct_calls is not a list of generated callee identifiers')
        if not _same(row['indirect_calls'], 0):
            _fail(f'{label}: indirect_calls must be 0')
        addresses[name] = address
        spans.append((address, address + extent, label))

    services = b['original_services']
    if not isinstance(services, list) or len(services) != len(ORIGINAL_SERVICES):
        _fail(f'bindings original_services is not a list of exactly {len(ORIGINAL_SERVICES)} rows')
    reserved = set(SUBJECTS) | {DE448, REQUIRED_STOP}
    by_original = {}
    generated = set()
    for index, row in enumerate(services):
        label = f'original_services[{index}]'
        _record(label, row, SERVICE_KEYS)
        original = row['original_name']
        if not isinstance(original, str) or original not in ORIGINAL_SERVICES or original in by_original:
            _fail(f'{label}: original_name {original!r} is not a fixed identity or is repeated')
        name = row['generated_name']
        if not isinstance(name, str) or not _IDENTIFIER.fullmatch(name) or name in generated or name in reserved:
            _fail(f'{label}: generated_name {name!r} is not a unique C identifier outside the subjects and boundaries')
        route = 'public_os' if original == PUBLIC_OS else 'original'
        if row['route'] != route:
            _fail(f'{label}: {original} route must be {route}')
        _integer(f'{label} reference_section_index', row['reference_section_index'], 0)
        _address(f'{label} address', row['address'])
        _integer(f'{label} bytes', row['bytes'], 1)
        by_original[original] = row
        generated.add(name)
    if set(by_original) != set(ORIGINAL_SERVICES):
        _fail('bindings original_services do not cover the fixed 76 identities')

    components = b['component_boundaries']
    if not isinstance(components, dict) or set(components) != {DE448}:
        _fail(f'bindings component_boundaries is not exactly the one {DE448} row')
    component = _record(f'component {DE448}', components[DE448], COMPONENT_KEYS)
    if component['route'] != COMPONENT_ROUTE or component['section'] != COMPONENT_SECTION:
        _fail(f'component {DE448} is not the {COMPONENT_ROUTE} in {COMPONENT_SECTION}')
    component_address = _address(f'component {DE448} address', component['address'])
    component_bytes = _integer(f'component {DE448} bytes', component['bytes'], 1)
    _text(f'component {DE448} limit', component['limit'])
    # Recorded DE448 address is provenance; same-run containment is checked in _extract.
    spans.append((component_address, component_address + component_bytes, f'component {DE448}'))

    natives = b['native_boundaries']
    if not isinstance(natives, dict) or set(natives) != {REQUIRED_STOP}:
        _fail(f'bindings native_boundaries is not exactly the one {REQUIRED_STOP} row')
    native = _record(f'native {REQUIRED_STOP}', natives[REQUIRED_STOP], NATIVE_KEYS)
    if native['route'] != REQUIRED_STOP_ROUTE or not _same(native['site'], REQUIRED_STOP_SITE):
        _fail(f'native {REQUIRED_STOP} is not the {REQUIRED_STOP_ROUTE} route at site {REQUIRED_STOP_SITE}')
    _address(f'native {REQUIRED_STOP} address', native['address'])

    states = b['states']
    if not isinstance(states, dict) or set(states) != set(STATES):
        _fail('bindings states are not exactly the seven fixed state keys')
    state_addresses = {}
    for key, symbol in STATES.items():
        label = f'state {key}'
        row = _record(label, states[key], STATE_KEYS)
        if row['symbol'] != symbol:
            _fail(f'{label}: symbol is not {symbol}')
        _section(f'{label} section', row['section'])
        address = _address(f'{label} address', row['address'])
        extent = _integer(f'{label} bytes', row['bytes'], 1)
        offset = _integer(f'{label} image_offset', row['image_offset'], 0)
        _text(f'{label} initialization', row['initialization'])
        if offset != address - origin:
            _fail(f'{label}: recorded image_offset {offset} is not its recorded address - origin')
        state_addresses[key] = address
        spans.append((address, address + extent, label))
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        if left[1] > right[0]:
            _fail(f'{left[2]} overlaps {right[2]}')

    views = b['original_data_views']
    if not isinstance(views, dict) or set(views) != set(DATA_VIEWS):
        _fail('bindings original_data_views are not exactly the twelve fixed views')
    for name in DATA_VIEWS:
        label = f'data view {name}'
        row = _record(label, views[name], VIEW_KEYS)
        if _address(f'{label} address', row['address']) != int(name[2:], 16):
            _fail(f'{label}: address is not its name-derived original address 0x{name[2:]}')
        width = _integer(f'{label} source_view_bytes', row['source_view_bytes'], 0)
        if name in FIXED_VIEW_BYTES and width != FIXED_VIEW_BYTES[name]:
            _fail(f'{label}: source_view_bytes {width} differ from the source-fixed {FIXED_VIEW_BYTES[name]}')
        if row['allocation_claim'] is not False:
            _fail(f'{label}: allocation_claim must be false (typed view, not a recovered allocation)')

    if not isinstance(b['relocation_sections'], list) or b['relocation_sections']:
        _fail('bindings relocation_sections must be []: a nonempty relocation map is refused pending a narrow actual '
              'root map')
    observation = _record('relocation_observation', b['relocation_observation'], RELOCATION_KEYS)
    if not _same(observation['body_count'], len(SUBJECTS)) or not _same(observation['uses'], 0):
        _fail('relocation_observation is not body_count 18 with zero uses; nonempty observations are refused')
    _digest('relocation_observation measurement_sha256', observation['measurement_sha256'])
    fixup = _record('reference_fixup_observation', b['reference_fixup_observation'], FIXUP_KEYS)
    _digest('reference_fixup_observation proof_sha256', fixup['proof_sha256'])
    _text('reference_fixup_observation scope', fixup['scope'])

    _integer('direct_stack_bytes', b['direct_stack_bytes'], 1)
    chain = b['direct_deepest_chain']
    if not isinstance(chain, list) or not chain or not all(isinstance(n, str) and n in SUBJECTS for n in chain):
        _fail('direct_deepest_chain is not a nonempty list of subject names')
    shape = _record('fixture_shape', b['fixture_shape'], SHAPE_KEYS)
    for key, value in FIXTURE_SHAPE_FIXED.items():
        if not _same(shape[key], value):
            _fail(f'fixture_shape {key} is not {value!r}')
    _integer('fixture_shape nested_stack_bytes', shape['nested_stack_bytes'], 1)
    _integer('fixture_shape stack_bytes', shape['stack_bytes'], 1)
    return types.SimpleNamespace(origin=origin, end=end, addresses=addresses, by_original=by_original,
                                 generated=generated, component_address=component_address,
                                 component_bytes=component_bytes, state_addresses=state_addresses)


def _remove(paths, strict):
    '''Remove only the eight known outputs and their own temporary names (never a directory tree).'''
    for path in paths:
        try:
            path.unlink(missing_ok=True)
        except OSError:
            if strict:
                raise


def _write_all(output, contents):
    '''Write every output to its .tmp name, then replace the finals in OUTPUTS order (manifest last).'''
    staged = []
    for name in OUTPUTS:
        temporary = output / (name + '.tmp')
        temporary.write_bytes(contents[name])
        staged.append((temporary, output / name))
    for temporary, final in staged:
        os.replace(temporary, final)


def _extract(args, output):
    digests = {key: _digest(f'--{key}-sha256', getattr(args, f'{key}_sha256')) for key in KEYS}
    data = {}
    for key in KEYS:
        path = getattr(args, key)
        data[key] = path.read_bytes()
        _pin(f'{METAVARS[key]} {path.name}', data[key], digests[key])
    library, library_sha256 = _library()
    try:
        bindings = json.loads(data['bindings'].decode('utf-8'), object_pairs_hook=_unique_pairs,
                              parse_constant=_no_constant)
    except ValueError as error:
        _fail(f'bindings are not strict UTF-8 JSON: {error}')
    image = data['image']
    measured = _validate(bindings, digests, image)
    functions = bindings['functions']

    # Same-run ELF placement (settled P2c current-source authority). Candidate function addresses, sizes, sections and
    # relative layout are measured; the owners must be in the force-patch section and the DE448 component in its patch
    # section. States keep their bound sections; their widths are the measured symbols' and their image bytes the linked
    # bytes. Recorded rows are provenance; containment, disjointness and offset = address - origin stay live.
    elf = _elf(data['elf'])
    placed, sizes, placed_sections, spans, state_rows = {}, {}, {}, [], {}
    for name in SUBJECTS:
        placed[name], sizes[name], placed_sections[name] = _place(elf, f'function {name}', name, measured.origin,
                                                                  measured.end)
        if name in OWNERS and placed_sections[name] != FORCE_SECTION:
            _fail(f'owner {name} is in {placed_sections[name]!r}, not the force-patch section {FORCE_SECTION}')
        spans.append((placed[name], placed[name] + sizes[name], f'function {name}'))
    component_address, component_bytes, component_section = _place(elf, f'component {DE448}', DE448,
                                                                    measured.origin, measured.end)
    if component_section != COMPONENT_SECTION:
        _fail(f'component {DE448} is in {component_section!r}, not {COMPONENT_SECTION}')
    measured.component_bytes = component_bytes
    spans.append((component_address, component_address + component_bytes, f'component {DE448}'))
    for key, symbol in STATES.items():
        row = bindings['states'][key]
        address, extent = _bind(elf, data['elf'], image, f'state {key}', symbol, row['section'], False,
                                measured.origin, measured.end)
        state_rows[key] = dict(row, address=_placed_text(row['address'], address),
                               image_offset=address - measured.origin, bound_address=row['address'],
                               bound_image_offset=row['image_offset'], bytes=extent, bound_bytes=row['bytes'])
        measured.state_addresses[key] = address
        spans.append((address, address + extent, f'state {key}'))
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        if left[1] > right[0]:
            _fail(f'same-run {left[2]} overlaps {right[2]}')
    measured.addresses, measured.component_address = placed, component_address
    sections, _names, symbols = elf
    for name in sorted(measured.generated):
        for value, _size, index in symbols.get(name, ()):
            if (0 < index < len(sections) and sections[index][2] & SHF_EXECINSTR
                    and measured.origin <= value < measured.end):
                _fail(f'original service {name} is defined in the authored image; no external body may be copied')

    try:
        source = data['source'].decode('utf-8')
    except UnicodeDecodeError as error:
        _fail(f'boot.c is not UTF-8: {error}')
    source = source.replace('\r\n', '\n').replace('\r', '\n')
    definitions = collections.Counter(_DEFINITION.findall(source))
    for name in SUBJECTS:
        if definitions[name] != 1:
            _fail(f'boot.c has {definitions[name]} generated definitions of subject {name}, expected 1')
    if definitions[DE448] != 1:
        _fail(f'boot.c has {definitions[DE448]} generated definitions of the {DE448} provider, expected 1')
    # Proves the one canonical terminated provider definition. Its text is discarded, never copied.
    library.extract(source, DE448, allowed=(DE448,))
    if definitions[REQUIRED_STOP]:
        _fail(f'boot.c defines {REQUIRED_STOP}; the existing native import must not be defined or copied')
    copied = sorted(name for name in measured.generated if definitions[name])
    if copied:
        _fail(f'boot.c defines measured external service bodies {copied}; no external body may be copied')
    bodies = {name: library.extract(source, name, allowed=SUBJECTS) for name in SUBJECTS}

    frames, calls, hashes, relocation_uses, body_equal = {}, {}, {}, {}, {}
    for name in SUBJECTS:
        body = bodies[name]
        row = functions[name]
        bound_sha = row['body_sha256']
        hashes[name] = _sha(body.encode('utf-8'))
        # Historical authored body identity and the bound frame row are provenance: the frame is measured from the
        # current body. The bound ordered direct-call sequence stays the independent semantic oracle (the owners' and
        # helpers' service and helper order); a body whose ordered calls differ refuses. Closed routes, relocation scan
        # and the measured stack below stay live.
        body_equal[name] = hashes[name] == bound_sha
        frames[name] = _frame(name, body)
        bound_calls = row['direct_calls']
        calls[name] = _calls(name, body)
        if calls[name] != bound_calls:
            _fail(f'{name}: actual direct calls {calls[name]} differ from the bound ordered call oracle {bound_calls}')
        relocation_uses[name] = len(_RELOCATION_USE.findall(body))
    used = {name: count for name, count in relocation_uses.items() if count}
    if used:
        _fail(f'RELOC/section_addresses uses {used} refused: no runtime relocation contract is admitted')

    # Closed routes. A differing measured closure fails; no symbol is appended.
    owner_services = {measured.by_original[name]['generated_name'] for name in OWNER_SERVICES}
    helper_services = {measured.by_original[name]['generated_name'] for name in HELPER_SERVICES}
    allowed = {name: set(SUBJECTS) | owner_services | {DE448} for name in OWNERS}
    allowed.update({name: set(HELPERS) | helper_services | {REQUIRED_STOP} for name in HELPERS})
    for name in SUBJECTS:
        unexpected = sorted(set(calls[name]) - allowed[name])
        if unexpected:
            _fail(f'{name}: callees {unexpected} are outside its measured closure')
    outgoing = {callee for name in SUBJECTS for callee in calls[name] if callee not in SUBJECTS}
    expected = owner_services | helper_services | {DE448, REQUIRED_STOP}
    if outgoing != expected:
        missing = sorted(expected - outgoing)
        extra = sorted(outgoing - expected)
        _fail(f'closed outgoing names differ from the bound routes: missing {missing}, extra {extra}')
    producer_helpers = {callee for name in OWNERS for callee in calls[name] if callee in HELPERS}
    if producer_helpers != set(PRODUCER_HELPERS):
        _fail(f'owners call helpers {sorted(producer_helpers)}, expected the eight {sorted(PRODUCER_HELPERS)}')
    if SCOPE_END not in calls[SCOPE_END_CALLER]:
        _fail(f'{SCOPE_END_CALLER} does not call the transitive subject {SCOPE_END}')
    de448_sites = {name: calls[name].count(DE448) for name in SUBJECTS if DE448 in calls[name]}
    if de448_sites != DE448_SITES:
        _fail(f'{DE448} call sites {de448_sites} differ from {DE448_SITES}')
    stop_sites = {name: calls[name].count(REQUIRED_STOP) for name in SUBJECTS if REQUIRED_STOP in calls[name]}
    if stop_sites != {REQUIRED_STOP_CALLER: 1}:
        _fail(f'{REQUIRED_STOP} call sites {stop_sites} are not the one complete site in {REQUIRED_STOP_CALLER}')

    # Stack: the measured deepest acyclic direct chain and the nested fixture shape (no DE448 guest frame or DE448
    # edge). The binding's direct/nested/stack rows are provenance; the runner sizes its stack from the emitted shape.
    direct, chain, memo = _stack_bound(frames, calls)
    nested_bytes, nested_tail = memo[NESTED_ROOT]
    nested = frames[NESTED_OUTER_ROOT] + nested_bytes
    stack = _align16(max(direct, nested))
    nested_chain = [NESTED_OUTER_ROOT, DE448] + list(nested_tail)

    # The one admitted do_break site: exactly one canonical call, in BREAK_OWNER, at an instruction inside its extent.
    breaks = {name: len(_BREAK_USE.findall(bodies[name])) for name in SUBJECTS}
    sites = _BREAK_SITE.findall(bodies[BREAK_OWNER])
    if {name: count for name, count in breaks.items() if count} != {BREAK_OWNER: 1} or len(sites) != 1:
        _fail(f'do_break uses {breaks} are not the one canonical admitted site in {BREAK_OWNER}')
    break_pc = int(sites[0], 0)
    if not placed[BREAK_OWNER] <= break_pc < placed[BREAK_OWNER] + sizes[BREAK_OWNER] or break_pc % 4:
        _fail(f'{BREAK_OWNER} do_break PC 0x{break_pc:08X} is not an instruction inside its same-run extent')

    # Construct every output before writing any.
    image_path = (output / IMAGE_BIN).as_posix()
    if not image_path.isascii() or not image_path.isprintable():
        _fail('fixture image path must be printable ASCII for the layout header')
    stamp = [f'// Generated by tests/{PROGRAM}; do not edit.']
    stamp += [f'// {INPUT_LABELS[key]} {digests[key]}' for key in KEYS]
    stamp.append(f'// {EXTRACTED_STATUS}: extracted fixture input, not an operation PASS.')
    header = '\n'.join(stamp) + '\n'

    owners_text = header + ('// Nine whole canonical generated owner definitions in OWNERS order, unchanged except\n'
                            '// universal-newline decoding. Include inside namespace candidate { ... }.\n\n'
                            + '\n'.join(bodies[name] for name in OWNERS))
    helpers_text = header + ('// Nine whole canonical generated actual helper definitions in HELPERS order, unchanged except\n'
                             '// universal-newline decoding. Include inside namespace actual_helpers { ... }.\n\n'
                             + '\n'.join(bodies[name] for name in HELPERS))
    declarations = header + ('// RECOMP_FUNC prototypes of the eighteen subjects (OWNERS, then HELPERS). No include guard:\n'
                             '// include before the bodies in each namespace; unused prototypes are harmless.\n'
                             + ''.join(SIGNATURE.format(name) + ';\n' for name in SUBJECTS))
    service_sites = collections.Counter(callee for name in SUBJECTS for callee in calls[name])
    extern_lines = []
    for original in ORIGINAL_SERVICES:
        row = measured.by_original[original]
        name = row['generated_name']
        route = row['route']
        extern_lines.append(EXTERN.format(name) + f' // {route} service {original}; declaration only')
    extern_lines.append(EXTERN.format(DE448) + f' // {COMPONENT_ROUTE} boundary ({COMPONENT_SECTION}); body not extracted')
    extern_lines.append(EXTERN.format(REQUIRED_STOP)
                        + f' // existing selected native import, required stop site {REQUIRED_STOP_SITE}; not copied')
    externals = ('#pragma once\n' + header
                 + '// Global extern-C RECOMP-shaped prototypes: the 76 root-measured original service spellings, the\n'
                 '// func_800DE448 component boundary and the required stop. No implementation or provider.\n'
                 + '\n'.join(extern_lines) + '\n')
    relocations = header + ('// Admitted zero-use case: the eighteen extracted bodies contain no RELOC or section_addresses\n'
                            '// use and relocation_sections is []. No relocation table is emitted; any nonempty\n'
                            '// observation is refused pending a narrow actual root map.\n')

    prefix = 'SHADOW_PRODUCER_FIXTURE_'
    chain_text = ' -> '.join(chain)
    nested_text = ' -> '.join(nested_chain)
    lines = ['#pragma once', header.rstrip('\n'),
             f'// Direct deepest chain: {chain_text} ({direct} bytes).',
             f'// Nested fixture shape: {nested_text} ({nested} bytes); {DE448} adds no simulated guest frame.',
             '// Finite fixture shape, not a game stack maximum; the 32-byte entry argument area is separate.']

    def define(name, value):
        lines.append(f'#define {name} {value}')

    define(prefix + 'IMAGE_PATH', json.dumps(image_path))
    define(prefix + 'IMAGE_ORIGIN', f'0x{measured.origin:08X}u')
    define(prefix + 'IMAGE_BYTES', f'{len(image)}u')
    define(prefix + 'OWNER_COUNT', f'{len(OWNERS)}u')
    define(prefix + 'HELPER_COUNT', f'{len(HELPERS)}u')
    define(prefix + 'SUBJECT_COUNT', f'{len(SUBJECTS)}u')
    define(prefix + 'ORIGINAL_SERVICE_COUNT', f'{len(ORIGINAL_SERVICES)}u')
    define(prefix + 'COMPONENT_BOUNDARY_COUNT', '1u')
    define(prefix + 'REQUIRED_STOP_SELECTED', '1')
    define(prefix + 'REQUIRED_STOP_SITE', f'{REQUIRED_STOP_SITE}u')
    define(prefix + 'RELOCATION_COUNT', '0u')
    define(prefix + 'DIRECT_STACK_BYTES', f'{direct}u')
    define(prefix + 'NESTED_STACK_BYTES', f'{nested}u')
    define(prefix + 'STACK_BYTES', f'{stack}u')
    define(prefix + 'INCOMING_HOME_BYTES', f'{INCOMING_HOME_BYTES}u')
    define(prefix + 'INCOMING_ARGUMENT_BYTES', f'{INCOMING_ARGUMENT_BYTES}u')
    define(prefix + 'COMPONENT_DE448_ADDRESS', f'0x{measured.component_address:08X}u')
    define(prefix + 'COMPONENT_DE448_BYTES', f'{measured.component_bytes}u')
    define(prefix + 'A5EC4_ADDRESS', f'0x{placed["func_800A5EC4"]:08X}u')
    define(prefix + 'A5EC4_BREAK_PC', f'0x{break_pc:08X}u')
    define(prefix + 'A6250_FRAME_BYTES', f'{frames[ALPHA_FRAME_OWNER]}u')
    for key in STATES:
        row = state_rows[key]
        macro = prefix + key.upper()
        address = measured.state_addresses[key]
        extent = row['bytes']
        offset = address - measured.origin
        define(macro, f'0x{address:08X}u')
        define(macro + '_BYTES', f'{extent}u')
        define(macro + '_IMAGE_OFFSET', f'0x{offset:X}u')
    for name in DATA_VIEWS:
        width = bindings['original_data_views'][name]['source_view_bytes']
        define(prefix + 'DATA_' + name, f'0x{name[2:]}u')
        define(prefix + 'DATA_' + name + '_VIEW_BYTES', f'{width}u')
    for field, offset in RECEIVER_OFFSETS:
        define(f'SHADOW_PRODUCER_RECEIVER_{field}_OFFSET', f'0x{offset:02X}u')
    define('SHADOW_PRODUCER_RECEIVER_COMPLETED_FLAG', f'0x{RECEIVER_COMPLETED:02X}u')
    define('SHADOW_PRODUCER_RECEIVER_OWNER_SLOT_SHIFT', f'{OWNER_SLOT_SHIFT}u')
    define('SHADOW_PRODUCER_LIGHT_RECORD_BYTES', f'0x{LIGHT_RECORD_BYTES:02X}u')
    for field, offset in LIGHT_OFFSETS:
        define(f'SHADOW_PRODUCER_LIGHT_{field}_OFFSET', f'0x{offset:02X}u')
    for seam, value in SEAMS:
        define(f'SHADOW_PRODUCER_SEAM_{seam}', f'{value}u')
    layout = '\n'.join(lines) + '\n'

    contents = {
        OWNERS_INC: owners_text.encode('utf-8'),
        HELPERS_INC: helpers_text.encode('utf-8'),
        DECLARATIONS_INC: declarations.encode('utf-8'),
        EXTERNALS_INC: externals.encode('utf-8'),
        LAYOUT_H: layout.encode('utf-8'),
        RELOCATIONS_INC: relocations.encode('utf-8'),
        IMAGE_BIN: image,
    }
    function_facts = {}
    for name in SUBJECTS:
        row = functions[name]
        function_facts[name] = {'role': row['role'], 'section': placed_sections[name], 'bound_section': row['section'],
                                'address': _placed_text(row['address'], placed[name]), 'bound_address': row['address'],
                                'bound_body_sha256': row['body_sha256'], 'body_equal': body_equal[name],
                                'bytes': sizes[name], 'bound_bytes': row['bytes'], 'frame_bytes': frames[name],
                                'bound_frame_bytes': row['frame_bytes'], 'body_sha256': hashes[name],
                                'direct_calls': calls[name], 'indirect_calls': 0,
                                'bound_direct_calls': row['direct_calls'],
                                'relocation_uses': relocation_uses[name]}
    service_facts = []
    for original in ORIGINAL_SERVICES:
        row = measured.by_original[original]
        service_facts.append(dict(row, call_sites=service_sites[row['generated_name']], body_copied=False))
    component = bindings['component_boundaries'][DE448]
    native = bindings['native_boundaries'][REQUIRED_STOP]
    manifest = {
        'schema': 1,
        'operation': OPERATION,
        'status': EXTRACTED_STATUS,
        'executed': False,
        'inputs': {INPUT_LABELS[key]: digests[key] for key in KEYS},
        'binding_pins': bindings['pins'],
        'library': {'name': LIBRARY.name, 'sha256': library_sha256},
        'refused_template_sha256': TEMPLATE_SHA256,
        'profile': PROFILE,
        'bound_source_inputs': bindings['source_inputs'],
        'image': {'origin': IMAGE_ORIGIN, 'bytes': len(image), 'sha256': digests['image'],
                  'raw_elf_byte_equality_asserted': False},
        'roots': list(OWNERS),
        'subjects': {'owners': list(OWNERS), 'helpers': list(HELPERS), 'transitive_helper': SCOPE_END,
                     'producer_called_helpers': list(PRODUCER_HELPERS)},
        'functions': function_facts,
        'original_services': service_facts,
        'component_boundaries': {DE448: dict(component,
                                             address=_placed_text(component['address'], measured.component_address),
                                             bound_address=component['address'], bytes=measured.component_bytes,
                                             bound_bytes=component['bytes'], call_sites=DE448_SITES,
                                             provider_definitions_in_source=1, extracted=False)},
        'native_boundaries': {REQUIRED_STOP: dict(native, caller=REQUIRED_STOP_CALLER, defined_in_source=False,
                                                  copied=False)},
        'states': state_rows,
        'original_data_views': bindings['original_data_views'],
        'relocations': {'relocation_sections': [], 'extractor_scan': {'body_count': len(SUBJECTS), 'uses': 0},
                        'root_observation': bindings['relocation_observation'], 'limit': RELOCATION_LIMIT},
        'reference_fixup_observation': dict(bindings['reference_fixup_observation'], kind='provenance_reference',
                                            self_verified=False, limit=FIXUP_LIMIT),
        'stack': {'direct_stack_bytes': direct, 'direct_deepest_chain': list(chain),
                  'nested_outer_root': NESTED_OUTER_ROOT, 'component_boundary': DE448, 'nested_root': NESTED_ROOT,
                  'maximum_nested_entries': 1, 'nested_stack_bytes': nested, 'nested_chain': nested_chain,
                  'stack_bytes': stack, 'incoming_home_bytes': INCOMING_HOME_BYTES,
                  'incoming_argument_bytes': INCOMING_ARGUMENT_BYTES, 'limit': STACK_LIMIT},
        'outputs': {name: _sha(contents[name]) for name in OUTPUTS if name != MANIFEST_JSON},
        'proof_limits': list(PROOF_LIMITS),
    }
    contents[MANIFEST_JSON] = (json.dumps(manifest, indent=2, sort_keys=True) + '\n').encode('utf-8')
    _write_all(output, contents)
    return contents


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(prog=PROGRAM,
                                     description='Extract the selected shadow producer operation fixture input.')
    for key in KEYS:
        parser.add_argument(f'--{key}-sha256', required=True, metavar='HEX')
    for key in KEYS:
        parser.add_argument(key, type=Path, metavar=METAVARS[key])
    parser.add_argument('output', type=Path, metavar='OUTPUT_DIR')
    args = parser.parse_args(argv)

    output = args.output.resolve()
    owned = [output / name for name in OUTPUTS] + [output / (name + '.tmp') for name in OUTPUTS]
    owned_names = {os.path.normcase(str(path)) for path in owned}
    for key in KEYS:
        path = getattr(args, key)
        if os.path.normcase(str(path.resolve())) in owned_names:
            print(f'{PROGRAM}: error: input {METAVARS[key]} {path} is a fixture output name; refusing before '
                  'removing anything', file=sys.stderr)
            return 2
    try:
        output.mkdir(parents=True, exist_ok=True)
        _remove(owned, strict=True)
        contents = _extract(args, output)
    except (Exception, KeyboardInterrupt) as error:
        _remove(owned, strict=False)
        print(f'{PROGRAM}: error: {error}', file=sys.stderr)
        return 1
    print(f'{PROGRAM}: wrote {len(contents)} fixture inputs to {output} ({EXTRACTED_STATUS}; executed false)')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
