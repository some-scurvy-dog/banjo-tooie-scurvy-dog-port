#!/usr/bin/env python3
'''Authenticate and assemble the pinned overlay-callers load/unload and O12 pressure-prefix operation fixture input.

Only the five declared products are written, into <selected build>/baseline/fixtures/overlay-callers-operation. The
script runs no compiler, test, game, generator or subprocess. Its manifest is fixture input, never an operation pass.
'''

import argparse
import hashlib
import json
import os
import re
import stat
import struct
import sys
import tempfile
import types
from dataclasses import dataclass
from pathlib import Path


CLAIM = 'EXTRACTED_LOAD_AND_PRESSURE_PREFIX_FIXTURE_INPUT_NOT_OPERATION_PASS'
BINDINGS_SCHEMA = 'overlay-callers-operation-bindings-v3'
MANIFEST_SCHEMA = 'overlay-callers-operation-fixture-manifest-v2'
FIXTURE_RELATIVE = Path('baseline', 'fixtures', 'overlay-callers-operation')
DIGEST = re.compile(r'[0-9a-f]{64}')

LAYOUT_OUTPUT = 'overlay_callers_selection_layout.h'
FUNCTIONS_OUTPUT = 'overlay_callers_functions.inc'
NATIVE_OUTPUT = 'overlay_callers_native.inc'
MANIFEST_OUTPUT = 'overlay_callers_fixture_manifest.json'
PRESSURE_OUTPUT = 'overlay_pressure_functions.inc'
# The manifest is removed before, and replaced after, the other four products.
PRODUCTS = (LAYOUT_OUTPUT, FUNCTIONS_OUTPUT, NATIVE_OUTPUT, PRESSURE_OUTPUT, MANIFEST_OUTPUT)

RECEIPT_NAME = 'MODEL_UNQUALIFIED_LINK.json'
RECEIPT_SCOPE_PREFIX = 'MODEL_UNQUALIFIED '
RECEIPT_GENERATED = ('boot.c', 'boot.bin', 'boot.elf', LAYOUT_OUTPUT)
RAW_NAME = 'funcs_13.c'
# The fixed-size output split can carry the last retained original into the next raw unit. Each original is extracted
# from its attributed unit; RAW_NAME holds every original not listed. Both load units are whole-file pinned inputs.
RAW_NEXT_NAME = 'funcs_14.c'
ORIGINAL_UNITS = {'_gsmaker_entrypoint_3': RAW_NEXT_NAME}
LOAD_UNITS = (RAW_NAME, RAW_NEXT_NAME)
# Retain the three O12 units and add the source-88 P4 provider unit.
PRESSURE_UNITS = ('funcs_6.c', 'funcs_7.c', 'funcs_8.c', 'funcs_125.c')
# Whole-byte artifacts. The selected link (RECEIPT_NAME) is admitted by its root-bound semantic identity instead.
ARTIFACTS = RECEIPT_GENERATED + LOAD_UNITS + PRESSURE_UNITS

RUNNER = 'tests/baseline_overlay_callers_operation_test.cpp'
CANONICAL_EXTRACTOR = 'tests/extract_heap_realloc.py'
THIS_EXTRACTOR = 'tests/extract_overlay_callers_operation.py'
ADAPTERS = 'src/game/adapters.cpp'
# The shared read-only receipt identity owner and the selected link's fixed kind/version.
IDENTITY_HELPER = 'tests/operation_receipt_identity.py'
LINK_IDENTITY_KIND = 'model-unqualified-link/2'
# Selected mode only: the ordinary parent composition receipt beside boot.c, whose outputs record the child link's bytes.
PARENT_NAME = 'receipt.json'
FIXED_MAINTAINED = (RUNNER, CANONICAL_EXTRACTOR, THIS_EXTRACTOR, ADAPTERS, IDENTITY_HELPER)
GUEST_PATCH_BASENAME = 'overlay_patches.c'
RUNTIME_SOURCES = ('librecomp/src/overlays.cpp', 'ultramodern/src/error_handling.cpp')
RUNTIME_HEADER_BASENAMES = ('overlays.hpp', 'sections.h', 'ultramodern.hpp')
RECOMP_HEADER = 'recomp.h'
RUNNER_SI_DOUBLES = '#ifdef BASELINE_VI_CONTROLLER_CYCLE\n// si-import: the actual __osSi*_recomp imports'
RUNNER_NATIVE_INCLUDE = '#include "overlay_callers_native.inc"\n'
RUNNER_FUNCTIONS_INCLUDE = '#include "overlay_callers_functions.inc"\n'
# O11 phase 2a F4: the ready policy's one typed call is remapped to a forwarding import-site recorder only around the
# runner's one functions include. GR1: around the same include the compiled ready policy's definition is renamed, so the
# native reentry reaches it through the runner's disclosed zero-frame ready return wrapper of the policy's own name.
PUBLISH_SERVICE = 'tooie_overlay_publish_recomp'
PUBLISH_RECORDER = 'o11_publish_boundary'
READY_SERVICE = 'tooie_overlay_fresh_normal_ready'
READY_DEFINITION = 'o11_compiled_ready_policy'
RUNNER_FUNCTIONS_BLOCK = ('#define ' + PUBLISH_SERVICE + ' ' + PUBLISH_RECORDER + '\n' +
                          '#define ' + READY_SERVICE + ' ' + READY_DEFINITION + '\n' + RUNNER_FUNCTIONS_INCLUDE +
                          '#undef ' + READY_SERVICE + '\n#undef ' + PUBLISH_SERVICE + '\n')
# The native hook call is remapped to a forwarding recorder only around the runner's one pressure include.
HOOK_SERVICE = 'baseline_overlay_boundary_refusal'
HOOK_RECORDER = 'o12_pressure_boundary_refusal'
RUNNER_PRESSURE_INCLUDE = '#include "' + PRESSURE_OUTPUT + '"\n'
RUNNER_PRESSURE_BLOCK = ('#define ' + HOOK_SERVICE + ' ' + HOOK_RECORDER + '\n' + RUNNER_PRESSURE_INCLUDE +
                         '#undef ' + HOOK_SERVICE + '\n')
# Same-run measured facts emitted at the head of FUNCTIONS_OUTPUT for the runner's ready-window stack checks (GR1): F, the
# ready policy's own machine frame (the SP at its publication is the stub caller SP - 16 - F), and D, its rooted depth
# over the source statics it calls (the lowest word the ready call may change is the stub caller SP - 16 - D).
READY_FRAME_FACT = ('// Same-run boot.elf frame of the guest ready policy, and its depth with the statics it calls.\n'
                    '#define OVERLAY_CALLERS_READY_FRAME_BYTES %du\n'
                    '#define OVERLAY_CALLERS_READY_DEPTH_BYTES %du\n')

BINDING_KEYS = ('schema', 'claim', 'artifacts', 'maintained', 'runtime', 'recomp_include', 'original_subjects',
                'private_policy', 'selected_subjects', 'chains_bytes', 'fixture_stack_bytes',
                'native_segments', 'pressure_subjects', 'pressure_chains_bytes', 'pressure_provenance',
                'pressure_interposition', 'outputs', 'limits', 'selected_link_identity')
SUBJECT_FACT_KEYS = ('body_sha256', 'body_bytes', 'address', 'bytes', 'section', 'machine_sha256', 'frame_bytes')
LIMITS = ('Component fixture input only, in two separately counted subject groups. Load group: the 17 actual subjects '
          '(four selected compiled boot.c bodies, the O11 guest ready policy among them, and thirteen retained original '
          'funcs_13.c bodies, the original ovl_load, the G5+CTX original AGE, bulk and forced callers func_8008160C, '
          'func_80081744 and func_800819B4 and the O11 phase-2a child stub _gsmaker_entrypoint_3 among them), the exact '
          'maintained adapters.cpp native closure with its pinned SI import block; ROM, storage, decoder, CRC, cache, key, '
          'hardware, entry, allocator, reset, shift '
          'and camera remain declared synthetic services for that group, the ALT template and the reset service\'s stub '
          'restoration are declared inputs, and the resource-708 cases (O11 phase 2b, case selectors only) run the fresh '
          'ALT 708 dispatch, first and under the repeated parent, and, in the separately compiled SI target, the SI '
          'import wrapper, with a declared 708 resident stub double, bulk/preparation preconditions and SI provider '
          'doubles. The ready policy\'s one '
          'typed call reaches the native service through a disclosed zero-frame import-site recorder whose modes 1-3 are '
          'deliberate fault injection. Pressure group: the 11 original O12 bodies plus the source-88 funcs_8.c C0A0 body for five finite connected '
          'AGE/heap prefix groups through the same native closure and real runtime unpublication; heap_alloc_sided, '
          'heap_free and has_free_block_after enter under disclosed definition aliases with zero-guest-frame recording '
          'wrappers, the native hook call is remapped to a forwarding recorder, the getter func_800A9F30 and reset stay '
          'declared services and the nine cache, fallback and fault callees stay fail-on-use. C0A0 forwards only in the P4 selector. Stack '
          'facts are the seven load chains and three pressure chains under the 0x400 guard, not arbitrary recursion or '
          'formal stack analysis. The MODEL_UNQUALIFIED selected-link receipt and the original ELF identity are '
          'provenance only. No O12 stopped-suffix disposition, operation, native, build, runtime, codec, general '
          'allocator, cache cascade, scheduling, storage-8MiB, snapshot, image admission, whole-G/H or player '
          'acceptance.')
BODY_HASH_CONVENTION = ('SHA256 of the UTF-8 bytes of the canonical extract() result (definition line through the closing '
                        'brace plus its one appended newline) after the whole-file byte pin, strict UTF-8 decoding and '
                        'universal-newline normalization (CRLF and CR to LF)')
NATIVE_HASH_CONVENTION = ('SHA256 of the UTF-8 bytes of adapters.cpp text after the same pin and decoding: a line segment '
                          'runs from its anchor line start through the newline ending its last line; a function segment '
                          'runs from its definition line start through its closing brace and following newline')

POLICY_SYMBOL = 'tooie_overlay_unload_policy'
POLICY_NAME = re.compile(r'tooie_overlay_unload_policy_[A-Za-z0-9_]+')
# O11 (O11-boundary/DESIGN.md): the guest ready policy is the fourth selected subject; native code calls it directly.
READY = 'tooie_overlay_fresh_normal_ready'
SELECTED_PUBLIC = ('ovl_unload', 'defragment_overlays', READY)
SELECTED_SYMBOLS = SELECTED_PUBLIC + (POLICY_SYMBOL,)
# The two original replacements must be emitted from the force-patch section, so N64Recomp replaces the original
# bodies. Every selected subject's address, size, section, frame and relative layout is measured from the same-run
# boot.elf; the binding's selected_subjects rows are recorded provenance only.
FORCE_SECTION = '.recomp_force_patch'
FORCE_MEMBERS = ('ovl_unload', 'defragment_overlays')
# The private policy's emitted name follows ROOT_PRIVATE_EMITTED_RULE.json:8 and N64Recomp elf.cpp:256-268/331/111/127:
# source name + '_%08X' % (segment-derived section ROM - minimum loaded ROM + address - section VRAM); the
# address - ORIGIN form (prepare_overlay_callers.py:45-46, :487-491) is accepted only when that LMA derivation proves it.
PRIVATE_NAME_ORIGIN = 0x80801000
PRIVATE_NAME_CEILING = 0x81000000
# The four selected subjects and the thirteen originals. G's other reached source statics (its private closure, from the
# producer's object facts in the authenticated link receipt) add to this count.
SUBJECT_COUNT = 17

# Authenticated historical identity of the eight retained original bodies (normalized CURRENT_LOAD_OPERATION_48.json).
# The current raw whole-TU pin is bound separately: a new raw pin alone cannot admit a changed original body.
# The ninth, _gsmaker_entrypoint_3 (O11 phase 2a: the resident stub after _gsmaker_entrypoint_2, which the actual
# handler's reentry looks up for the nested child), is not in that record. Its identity was measured at O11 phase-2a
# staging from the root-pinned whole-unit funcs_13.c with the canonical extract and BODY_HASH_CONVENTION (the same
# measurement reproduces the historical _gsmaker_entrypoint_2 identity) and is bound here and in the root bindings.
PHASE2A_ORIGINAL = '_gsmaker_entrypoint_3'
# G5+CTX branch U13: the original AGE, bulk and forced callers are retained raw load-group subjects again.
G5_ORIGINAL = 'func_8008160C'
G5_ORIGINALS = (G5_ORIGINAL, 'func_80081744', 'func_800819B4')
HISTORICAL_RECORD_SHA256 = '022616c60abaf2f18fb206130168b2e600ca153986220c73debb4becc7ad6354'
ORIGINAL_IDENTITY = {
    # B9: the guest load is retired and the original ovl_load runs again. Strict Root-normalized identity of the raw
    # funcs_13.c body (ROOT_B9_ORIGINAL_LOAD_FACTS.json bc9558cf; form facts ROOT_B9_ORIGINAL_LOAD_FORM_FACTS.json
    # b6671c4f: no RELOC_/section_addresses/LOOKUP_FUNC, one 104-byte stack adjustment). Not CURRENT_LOAD_OPERATION_48.
    'ovl_load': {'sha256': '23208c6d3c3b37e916ea41122164825da23a7b6e4275335851c89189bdfa3050',
                 'bytes': 13642, 'frame_bytes': 104},
    'func_80081E30': {'sha256': '2e9669d6c1323fc1ca6500bef45150f08094f5d202754a3d1e76e7a81656ac89',
                      'bytes': 1776, 'frame_bytes': 32},
    'syscall_handler': {'sha256': 'e6a6348217be604d63796d6e9aff1922f279cbefc6227a32ca94c234c44e1ad8',
                        'bytes': 5572, 'frame_bytes': 64},
    'func_80081F64': {'sha256': 'aa08dc27944d0c5591c3361b60a586399429fe02879a2efe6acdf4d5e6eabb72',
                      'bytes': 6704, 'frame_bytes': 16},
    'func_80082088': {'sha256': '62ba3154aefcd6c6b77fc2b76429419d2f0aed84a8cb2ade75388c5246f1e382',
                      'bytes': 9024, 'frame_bytes': 56},
    'ovl_relocate': {'sha256': 'c832615562f6dcaa6b1397c60c16540230dccef49901db1a1f50709ac0af9c5e',
                     'bytes': 4988, 'frame_bytes': 0},
    'func_800822C0': {'sha256': 'f9078c4ba82f44d41c37a52a5a41516bd7cd3b3434247ad09840395742b45ef9',
                      'bytes': 4907, 'frame_bytes': 0},
    'ovl_clear_bss': {'sha256': 'cdf1e6931a05135f9bc1e7c0c4c441f00d18738405cf78c24fe1075e58e688b4',
                      'bytes': 3777, 'frame_bytes': 0},
    '_gsmaker_entrypoint_2': {'sha256': '4b34652549181929d3260a5e5c416e0063beb8bb158dc8c6836a966e50a205e6',
                              'bytes': 313, 'frame_bytes': 0},
    PHASE2A_ORIGINAL: {'sha256': '72713f8ef112413294a0145b3b11b5fb80430ccf93ecedccb4c21403471d8d7d',
                       'bytes': 313, 'frame_bytes': 0},
    # Not in the historical record: measured at the G5+CTX FREE boundary from the root-pinned whole-unit funcs_13.c with
    # the canonical extract and BODY_HASH_CONVENTION (u13-probe.json fd267456: in_raw_name 1, one 0x30 stack adjustment,
    # no RELOC_/section_addresses/LOOKUP_FUNC, no hook token).
    G5_ORIGINAL: {'sha256': 'f61f772fe34aa4923deab81d777e60dc88e2f9897016e02b6683e28ec5cc416d',
                  'bytes': 7822, 'frame_bytes': 48},
    # The original bulk and forced callers (review H1), also not in the historical record. Identity from the same U13
    # probe (in_raw_name 1, no hook token); frame from one non-mutating FREE-boundary read with the canonical extract and
    # ORIGINAL_FRAME (frames-probe.json: identity equal to the probe, exactly one stack adjustment each).
    'func_80081744': {'sha256': '9c8e99f8a3142def8629aa871844f5f32ce8021ccd2d0cb7a51c7c9f930f97bb',
                      'bytes': 2305, 'frame_bytes': 32},
    'func_800819B4': {'sha256': '0bb183fa00a13c4cfd05202663129eec21844a39a3eb5220ce4f22a8632df69c',
                      'bytes': 1259, 'frame_bytes': 24},
}
ORIGINAL_SUBJECTS = tuple(ORIGINAL_IDENTITY)
HANDLER = 'syscall_handler'
HANDLER_ADJUSTMENTS = [64, 16, 16]
ORIGINAL_FRAME = re.compile(r'ctx->r29 = ADD32\(ctx->r29, -0[Xx]([0-9A-Fa-f]+)\);')
EXACT_LOOKUP = 'LOOKUP_FUNC(ctx->r8)(rdram, ctx);'

FIXTURE_STACK_BYTES = 0x400
OUTGOING_HOME_BYTES = 16
STACK_GUARD_BYTES = 16
# G5+CTX (Root R4 KEEP; review H1): age, bulk and forced are each the raw caller's actual frame plus the one unload it
# calls directly. The nested ALT chain is entered under the raw forced caller. It also bounds the nested direct unload
# inside the forced reset (raw forced frame + unload + unload = forced + unload, dominated since E30's frame >= 0).
CHAIN_NAMES = ('age', 'bulk', 'forced', 'defrag_unload', 'forced_nested_ALT_wrapper', 'fresh_handler',
               'fresh_ready')

# O12 pressure-prefix group: eleven historical O12 bodies and one source-88 P4 body from four units, disjoint from the 16 load subjects.
# Canonical SHA256 (BODY_HASH_CONVENTION), frame and ordered direct-call/hook sequence are the normalized root59
# measurements (O12_SELECTED_COMPONENT_MEASUREMENTS_59.json): independent original-emitted identity constraints beside
# the root-bound whole-unit pins. Canonical emitted byte lengths were not supplied and stay root-bound.
# Definitions emitted before these units (raw [patches] stubs and link-interposed core1 originals that keep their raw
# rows) bind all eight heap subjects in funcs_7.c. funcs_6.c holds no pressure subject; it stays bound as a whole-file
# envelope input (its artifact pin and location are still checked).
PRESSURE_HOOK_DA8 = 'hook 0x800A9DA8'
PRESSURE_HOOK_DC0 = 'hook 0x800A9DC0'
PRESSURE_HOOK_DE0 = 'hook 0x800A9DE0'
PRESSURE_HOOK_6C0 = 'hook 0x8001A6C0'
_BYTES = 'heap_bytes_allocated'
_MERGE = 'heap_merge_free_block'
_PREDICATE = 'has_free_block_after'
PRESSURE_IDENTITY = {
    # P4 metadata c5755bdb, separate from the historical original eleven O12 subjects.
    'func_8001C0A0': {
        'unit': 'funcs_8.c', 'sha256': '077684f17bce7b74ac23c013ab3ef3e22057b54249605390afe50580b59a6254',
        'frame_bytes': 40, 'sequence': ('func_8001BD30', _BYTES, _BYTES)},
    'has_free_block_after': {
        'unit': 'funcs_7.c', 'sha256': '7ba3d140884e11bc67ab448b007fda56ab696df6b6c0d6795ce564645c395f72',
        'frame_bytes': 24, 'sequence': ('find_free_block',)},
    'find_free_block': {
        'unit': 'funcs_7.c', 'sha256': 'c680b4477b719782308ec736e7d61deb72ccdf69d55f2647184d393bcb58cdb6',
        'frame_bytes': 40, 'sequence': (_BYTES, _BYTES, _BYTES, _BYTES, 'func_8001C0A0')},
    'heap_alloc_sided': {
        'unit': 'funcs_7.c', 'sha256': '32db9ae2d4ff6974896d70950d2efa0d98323d2c5daaa33216ae5c9f09e0730e',
        'frame_bytes': 48, 'sequence': (_BYTES, 'func_8001A6C0', 'func_8001BD30', 'find_free_block', 'func_800A9D90',
                                        'func_8001A6C0', 'find_free_block', _MERGE, _MERGE)},
    'heap_free': {
        'unit': 'funcs_7.c', 'sha256': 'd58eaa037e94c09fbc9846e8fc7a4aabac1b3178611fb4f61c5dfda4ec4ba552',
        'frame_bytes': 24, 'sequence': ('heap_init_empty_block',)},
    'heap_init_empty_block': {
        'unit': 'funcs_7.c', 'sha256': '59109ceb8f8e4156734436666ffd4df089cbdc3de20c2a6908cdd771372fdd30',
        'frame_bytes': 32, 'sequence': (_BYTES, _BYTES, _BYTES, _BYTES, 'heap_update_empty_block')},
    'heap_update_empty_block': {
        'unit': 'funcs_7.c', 'sha256': '5cb1031820d659d8cea46a1a4516090ed5a5af9d6dd26235084c46101a24264d',
        'frame_bytes': 24, 'sequence': (_MERGE, _MERGE)},
    'heap_merge_free_block': {
        'unit': 'funcs_7.c', 'sha256': '8be5392feccdbba917ba2299b03067228cd002b82ec84a23a82eb01c94c01583',
        'frame_bytes': 40, 'sequence': (_BYTES, _BYTES)},
    'func_8001A6C0': {
        'unit': 'funcs_7.c', 'sha256': 'bc1716f88b4ec995cfb3915df1f91e842c01fe7c9af8f9c38ff9f9e8fb1123aa',
        'frame_bytes': 24, 'sequence': (PRESSURE_HOOK_6C0, 'func_8001E5DC')},
    'heap_bytes_allocated': {
        'unit': 'funcs_7.c', 'sha256': '64b18d6e4e936840d87445615de20ea3274372164a9ec4e9a62f64827143ae3f',
        'frame_bytes': 0, 'sequence': ()},
    'func_8001BD30': {
        'unit': 'funcs_7.c', 'sha256': 'e4626e22aa8b0dac5ead898a8c23b9b3a8a6348f2e4d3940645c17a12d7f478e',
        'frame_bytes': 0, 'sequence': ()},
    'func_800A9D90': {
        'unit': 'funcs_125.c', 'sha256': '62af93d07269ae249a9826859fecc0637a9fa97de3bfbfb9d0c41f1ee7dbc400',
        'frame_bytes': 24,
        'sequence': (_PREDICATE, PRESSURE_HOOK_DA8, 'func_8008160C', _PREDICATE, PRESSURE_HOOK_DC0, 'func_800BFCC4',
                     'func_800D6E54', _PREDICATE, PRESSURE_HOOK_DE0, 'func_8008B6E0', _PREDICATE, 'func_800FFD10',
                     _PREDICATE, 'func_80100670', _PREDICATE, 'func_800D58CC', 'func_800A8168', _PREDICATE,
                     'func_800BFCC4', 'func_800D6E54', _PREDICATE, 'func_800FFD10', _PREDICATE, 'func_800B59E0',
                     _PREDICATE)},
}
PRESSURE_SUBJECTS = tuple(PRESSURE_IDENTITY)
PRESSURE_SUBJECT_COUNT = 12
UNION_SUBJECT_COUNT = 29
PRESSURE_SUBJECT_KEYS = ('unit', 'sha256', 'bytes', 'frame_bytes')
# Disclosed inclusion interposition. Only these definitions are renamed, each by a #define/#undef pair around its
# own body; every call keeps its original spelling and reaches the runner's recording service of that name.
PRESSURE_DEFINITION_ALIASES = {'has_free_block_after': 'o12_actual_has_free_block_after',
                               'heap_alloc_sided': 'o12_actual_heap_alloc_sided',
                               'heap_free': 'o12_actual_heap_free',
                               'func_8001C0A0': 'p4_actual_c0a0', 'func_8001BD30': 'p4_actual_bd30'}
PRESSURE_INTERPOSITION = {'definition_aliases': PRESSURE_DEFINITION_ALIASES,
                          'hook_remap': {HOOK_SERVICE: HOOK_RECORDER},
                          'host_wrapper_guest_frame_bytes': 0}
# A9D90's AGE call is the retained raw original load-group subject (G5+CTX branch U13). Every other direct callee
# outside the subjects is a count-and-fail-on-use runner boundary with zero expected entries.
PRESSURE_SELECTED_CALLEE = 'func_8008160C'
PRESSURE_FAIL_ON_USE = ('func_800BFCC4', 'func_800D6E54', 'func_8008B6E0', 'func_800FFD10', 'func_80100670',
                        'func_800D58CC', 'func_800A8168', 'func_800B59E0', 'func_8001E5DC')
PRESSURE_CHAIN_NAMES = ('allocator_pressure_age_unload_free', 'allocator_predicate', 'p4_direct_c0a0')
PRESSURE_ENTRY_HOME_BYTES = 16
# Provenance identities only. The original ELF machine bodies are neither read nor executed here, and original
# machine, canonical emitted and whole-unit hashes are never compared with one another.
PRESSURE_PROVENANCE = {
    'source88_p4_target_metadata_sha256': 'c5755bdbcda4f226d9dfc525682129eff861e82c7db069aa76015a4d0ec0ade4',
    'original_elf_sha256': '331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f',
    'selected_component_measurements_59_sha256': 'd956adc11a2448529a5746fad466357f6ea356e52b065dac5c2e70e2f364c61e',
    'getter_boundary_facts_59_sha256': '52b0acf5362a946898b1d0cb736e0d29eaf78b90ae8b7ad65927866fb1d130ed',
    'original_measurements_01_sha256': '548060bb3b17d7e8867b1aea76a91ef550beedef7537160049250fe99c4e7aa6',
    'original_measurements_02_sha256': '55d95f84ba0be168604c82076f528bae085025970cbc2f0c2f49b75e817c0af6',
    'geometry_assertions_sol_02_sha256': 'ed5988d93a80e936985910170417df7503984e1dc80a87c6bddb53762df647e8',
}
# In body text order: one exact hook call, or one direct call NAME(rdram, ctx); not preceded by an identifier,
# member access or call result.
PRESSURE_TOKEN = re.compile(r'\bbaseline_overlay_boundary_refusal\(rdram, ctx, (0[xX][0-9A-Fa-f]+)\);'
                            r'|(?<![\w.>)])([A-Za-z_]\w*)\(rdram, ctx\);')
PRESSURE_REFUSED_FORMS = ('RELOC_', 'section_addresses', 'LOOKUP_FUNC', 'get_function', ')(rdram', 'switch_error',
                          'do_break', 'recomp_syscall_handler', 'pause_self', 'o12_')

SHT_SYMTAB = 2
SHT_NOBITS = 8
SHF_ALLOC = 2
SHF_EXECINSTR = 4

# Name and unique line-start anchor of each maintained adapters.cpp global segment: a finite named declaration scope.
# Its end follows the current file (global_span): after any leading comment lines, a namespace line runs to its
# balanced closing brace and an #if line to its matching #endif; otherwise the segment is the run of top-level
# declarations (a struct/initializer/lambda initializer through its ';') that starts at the anchor and ends at the
# last declaration before the first function definition, namespace line, closing brace, preprocessor directive or
# another segment's anchor. Blank and comment lines inside the run neither end nor extend it. A declaration the
# fixture needs that sits outside these scopes fails the fixture compile, naming the symbol. Outside this finite
# boundary (unsupported): raw string literals (refused), and head forms such as alignas/decltype/sizeof-templated
# declarations, operator or defaulted-template heads or an extern "C" block directly after a run.
GLOBAL_SEGMENTS = (
    ('pending_and_registry_globals', 'namespace {\nstd::span<const SectionTableEntry> overlay_sections;\n'),
    ('si_import_block', '#ifdef BASELINE_VI_CONTROLLER_CYCLE\nnamespace {\n// std::exception from a provider (rejected '
     'transfer, access-queue failure, or completion failure after the transfer\n'),
    ('overlay_caller_data', '// Original guest data read by the selected unload and move checks; native code reads no '
     'guest call context.\n'),
    ('bulk_globals', 'std::vector<std::pair<size_t, uint32_t>> bulk_residents;\n'),
    ('sync_globals', 'std::atomic<bool> tidy_promoted{false}, active_sync{false};\n'),
    ('NormalMoveImage', 'struct NormalMoveImage {'),
    ('ListedOverlay', 'struct ListedOverlay {\n'),
    ('PrefreeRemoval', 'struct PrefreeRemoval {\n'),
    ('overlay_moves', 'unsigned overlay_moves = 0;\n'),
    ('thread_status_globals', 'namespace { std::atomic<bool> vi_prefix_checked{false};'),
    # O11 fresh normal ready window (O11-boundary/DESIGN.md): its struct and the one window pointer.
    ('fresh_normal_ready_window', 'struct FreshNormalReady {\n'),
)
EXTERN_C = 'extern "C" '
# Name and exact unique definition first line of each maintained adapters.cpp function, in output order.
FUNCTION_SEGMENTS = (
    ('overlay_interval_clear', 'void overlay_interval_clear(size_t ordinal, uint32_t text) {'),
    ('unpublish_overlay', 'void unpublish_overlay(size_t ordinal, uint32_t text) {'),
    ('overlay_move_phase', 'void overlay_move_phase(uint8_t* rdram) {'),
    ('overlay_callers_stop',
     '[[noreturn]] void overlay_callers_stop(const char* stage, uint32_t h, const char* what) {'),
    ('listed_overlay',
     'ListedOverlay listed_overlay(uint8_t* rdram, uint32_t h, int32_t cursor, const char* stage) {'),
    ('listed_overlay_image',
     'NormalMoveImage listed_overlay_image(uint8_t* rdram, uint32_t h, int32_t cursor, const ListedOverlay& listed,'),
    ('require_published_at', 'void require_published_at(const NormalMoveImage& image, uint32_t h, const char* stage) {'),
    ('require_unload_thread', 'void require_unload_thread(uint8_t* rdram, uint32_t h, const char* stage) {'),
    ('original_prefree_removal',
     'PrefreeRemoval original_prefree_removal(uint8_t* rdram, uint32_t h, const char* stage) {'),
    ('heap_pressure_snapshot', 'void heap_pressure_snapshot(uint8_t* rdram, uint32_t pc) {'),
    # E13 N1: the actual fresh-context seed initializer (thread_create_callback); the runner's n1_seed_cases call it.
    ('seed_thread_status', 'void seed_thread_status(uint8_t* rdram, recomp_context* ctx) {'),
    ('tooie_overlay_move_check_recomp',
     'extern "C" void tooie_overlay_move_check_recomp(uint8_t* rdram, recomp_context* ctx) {'),
    ('tooie_overlay_move_complete_recomp',
     'extern "C" void tooie_overlay_move_complete_recomp(uint8_t* rdram, recomp_context* ctx) {'),
    ('baseline_overlay_boundary_refusal',
     'extern "C" void baseline_overlay_boundary_refusal(uint8_t* rdram, recomp_context* ctx, uint32_t pc) {'),
    ('recomp_syscall_handler',
     'extern "C" void recomp_syscall_handler(uint8_t* rdram, recomp_context* ctx, int32_t instruction_vram) {'),
    ('tooie_overlay_unload_check_recomp',
     'extern "C" void tooie_overlay_unload_check_recomp(uint8_t* rdram, recomp_context* ctx) {'),
    ('tooie_overlay_unload_prefree_recomp',
     'extern "C" void tooie_overlay_unload_prefree_recomp(uint8_t* rdram, recomp_context* ctx) {'),
    ('run_fresh_original_handler',
     'void run_fresh_original_handler(uint8_t* rdram, recomp_context* ctx, uint32_t pc, uint32_t id, uint32_t slot,'),
    ('prepared_text_address',
     'uint32_t prepared_text_address(uint8_t* rdram, uint32_t id, uint32_t h, uint32_t slot,'),
    ('admit_alternate_reentry',
     'void admit_alternate_reentry(uint8_t* rdram, recomp_context* ctx, uint32_t id, uint32_t h, uint32_t text,'),
    ('check_normal_thunk', 'void check_normal_thunk(uint8_t* rdram, uint32_t h, uint32_t table) {'),
    ('complete_alternate_entry',
     'void complete_alternate_entry(uint8_t* rdram, recomp_context* ctx, uint32_t pc, uint32_t id, uint32_t slot,'),
    ('apply_normal_thunk_effects',
     'void apply_normal_thunk_effects(uint8_t* rdram, recomp_context* ctx, uint32_t h, uint32_t table, uint32_t slot,'),
    ('run_repeated_normal_entry',
     'void run_repeated_normal_entry(uint8_t* rdram, recomp_context* ctx, uint32_t pc, uint32_t id, uint32_t delay,'),
    # O11 boundary: the native ready window around the guest ready policy (normal and, O11 phase 2c, alternate), and
    # the typed publication service.
    ('run_fresh_normal_ready',
     'void run_fresh_normal_ready(uint8_t* rdram, recomp_context* ctx, uint32_t pc, uint32_t id, uint32_t h, uint32_t text,'),
    ('tooie_overlay_publish_recomp',
     'extern "C" void tooie_overlay_publish_recomp(uint8_t* rdram, recomp_context* ctx) {'),
    # O11-BULK-TEARDOWN: the actual A7350 and A7358 witnesses of func_800A72A4, so the connected runner can continue a
    # func_800A76F4 map change through the repeat bulk snapshot and the bulk return.
    ('baseline_stop_before_preworld_unload',
     'extern "C" void baseline_stop_before_preworld_unload(uint8_t* rdram, recomp_context* ctx) {'),
    ('baseline_bulk_returned', 'extern "C" void baseline_bulk_returned(uint8_t* rdram, recomp_context* ctx) {'),
)
NAMESPACE_GLOBALS = ('bulk_globals', 'sync_globals', 'NormalMoveImage', 'ListedOverlay', 'PrefreeRemoval',
                     'overlay_moves', 'fresh_normal_ready_window')
NATIVE_SEGMENT_NAMES = tuple(row[0] for row in GLOBAL_SEGMENTS) + tuple(row[0] for row in FUNCTION_SEGMENTS)
# O11 phase 2c: publish_first_image (the retired native ALT publication) may not return.
FORBIDDEN_NATIVE_TEXT = ('admit_fresh_resource_episode', 'check_resource_decode_return', 'quick_exit', 'publish_first_image',
                         'baseline_resource::')


class Refusal(RuntimeError):
    '''A specific readable refusal. Every refusal before the write phase leaves existing products untouched.'''


@dataclass(frozen=True)
class Roots:
    source: Path
    build: Path
    output: Path
    runtime: Path
    recomp_include: Path


def fail(message):
    raise Refusal(message)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def text_sha256(text):
    return sha256(text.encode('utf-8'))


def text_bytes(text):
    return len(text.encode('utf-8'))


def require_digest(value, label):
    if not isinstance(value, str) or not DIGEST.fullmatch(value):
        fail(f'{label} is missing, pending or not a lowercase 64-digit SHA256')
    return value


def require_count(value, label):
    if isinstance(value, bool) or not isinstance(value, int) or value < 0:
        fail(f'{label} is missing, pending or not a non-negative integer')
    return value


def require_text(value, label):
    if not isinstance(value, str) or not value:
        fail(f'{label} is missing, pending or not a nonempty string')
    return value


def require_keys(value, keys, label):
    if not isinstance(value, dict) or set(value) != set(keys):
        fail(f'{label} must be an object with exactly the keys: ' + ', '.join(keys))
    return value


def reject_duplicate_keys(pairs):
    keys = [key for key, _ in pairs]
    if len(keys) != len(set(keys)):
        fail('a JSON object repeats a key')
    return dict(pairs)


def reject_constant(name):
    fail(f'JSON constant {name} is not allowed')


def parse_json(data, label):
    try:
        return json.loads(data.decode('utf-8'), object_pairs_hook=reject_duplicate_keys, parse_constant=reject_constant)
    except (UnicodeDecodeError, ValueError, Refusal) as error:
        fail(f'{label} is not strict UTF-8 JSON: {error}')


def validate_maintained(maintained):
    if not isinstance(maintained, dict):
        fail('root binding maintained must be an object')
    missing = [path for path in FIXED_MAINTAINED if path not in maintained]
    extra = [path for path in maintained if path not in FIXED_MAINTAINED]
    if missing or len(extra) != 1 or extra[0].rsplit('/', 1)[-1] != GUEST_PATCH_BASENAME:
        fail('root binding maintained must be exactly ' + ', '.join(FIXED_MAINTAINED) +
             ' and the one maintained guest ' + GUEST_PATCH_BASENAME)
    for path, pin in maintained.items():
        require_digest(pin, f'root binding maintained.{path}')


def validate_runtime(runtime):
    if not isinstance(runtime, dict) or any(source not in runtime for source in RUNTIME_SOURCES):
        fail('root binding runtime must name ' + ' and '.join(RUNTIME_SOURCES))
    basenames = {path.rsplit('/', 1)[-1] for path in runtime}
    missing = [name for name in RUNTIME_HEADER_BASENAMES if name not in basenames]
    if missing:
        fail('root binding runtime lacks the public runtime headers ' + ', '.join(missing))
    for path, pin in runtime.items():
        require_digest(pin, f'root binding runtime.{path}')


def validate_original_subjects(subjects):
    require_keys(subjects, ORIGINAL_SUBJECTS, 'root binding original_subjects')
    for name, identity in ORIGINAL_IDENTITY.items():
        label = f'root binding original_subjects.{name}'
        fact = require_keys(subjects[name], ('sha256', 'bytes', 'frame_bytes'), label)
        require_digest(fact['sha256'], f'{label}.sha256')
        require_count(fact['bytes'], f'{label}.bytes')
        require_count(fact['frame_bytes'], f'{label}.frame_bytes')
        if fact != identity:
            fail(f'{label} differs from the authenticated bound identity')


def validate_selected_subjects(policy, subjects):
    require_keys(policy, ('stable_symbol', 'emitted_name'), 'root binding private_policy')
    if policy['stable_symbol'] != POLICY_SYMBOL:
        fail(f'root binding private_policy.stable_symbol must be {POLICY_SYMBOL}')
    if not isinstance(policy['emitted_name'], str) or not POLICY_NAME.fullmatch(policy['emitted_name']):
        fail('root binding private_policy.emitted_name is missing, pending or not a generated policy name')
    require_keys(subjects, SELECTED_SYMBOLS, 'root binding selected_subjects')
    for symbol in SELECTED_SYMBOLS:
        label = f'root binding selected_subjects.{symbol}'
        fact = require_keys(subjects[symbol], SUBJECT_FACT_KEYS, label)
        for key in ('body_sha256', 'machine_sha256'):
            require_digest(fact[key], f'{label}.{key}')
        for key in ('body_bytes', 'address', 'bytes', 'frame_bytes'):
            require_count(fact[key], f'{label}.{key}')
        require_text(fact['section'], f'{label}.section')


def validate_pressure_subjects(subjects):
    require_keys(subjects, PRESSURE_SUBJECTS, 'root binding pressure_subjects')
    for name, identity in PRESSURE_IDENTITY.items():
        label = f'root binding pressure_subjects.{name}'
        fact = require_keys(subjects[name], PRESSURE_SUBJECT_KEYS, label)
        require_text(fact['unit'], f'{label}.unit')
        require_digest(fact['sha256'], f'{label}.sha256')
        require_count(fact['bytes'], f'{label}.bytes')
        require_count(fact['frame_bytes'], f'{label}.frame_bytes')
        bound = (fact['unit'], fact['sha256'], fact['frame_bytes'])
        if bound != (identity['unit'], identity['sha256'], identity['frame_bytes']):
            fail(f'{label} differs from the bound pressure identity')


def validate_pressure_bindings(bindings):
    validate_pressure_subjects(bindings['pressure_subjects'])
    chains = require_keys(bindings['pressure_chains_bytes'], PRESSURE_CHAIN_NAMES, 'root binding pressure_chains_bytes')
    for name in PRESSURE_CHAIN_NAMES:
        require_count(chains[name], f'root binding pressure_chains_bytes.{name}')
    provenance = require_keys(bindings['pressure_provenance'], tuple(PRESSURE_PROVENANCE),
                              'root binding pressure_provenance')
    for key, expected in PRESSURE_PROVENANCE.items():
        if require_digest(provenance[key], f'root binding pressure_provenance.{key}') != expected:
            fail(f'root binding pressure_provenance.{key} is not the normalized provenance identity {expected}')
    interposition = require_keys(bindings['pressure_interposition'], tuple(PRESSURE_INTERPOSITION),
                                 'root binding pressure_interposition')
    require_count(interposition['host_wrapper_guest_frame_bytes'],
                  'root binding pressure_interposition.host_wrapper_guest_frame_bytes')
    if interposition != PRESSURE_INTERPOSITION:
        fail('root binding pressure_interposition differs from the disclosed aliases, hook remap and zero-frame wrappers')


def validate_bindings(bindings, explicit_pins):
    require_keys(bindings, BINDING_KEYS, 'root binding')
    if bindings['schema'] != BINDINGS_SCHEMA or bindings['claim'] != CLAIM:
        fail(f'root binding schema/claim must be {BINDINGS_SCHEMA} / {CLAIM}')
    artifacts = require_keys(bindings['artifacts'], ARTIFACTS, 'root binding artifacts')
    for name in ARTIFACTS:
        require_digest(artifacts[name], f'root binding artifacts.{name}')
    # The binding's artifacts table is measurement provenance; whole-artifact custody is the caller's same-run pins.
    validate_maintained(bindings['maintained'])
    validate_runtime(bindings['runtime'])
    recomp = require_keys(bindings['recomp_include'], (RECOMP_HEADER,), 'root binding recomp_include')
    require_digest(recomp[RECOMP_HEADER], f'root binding recomp_include.{RECOMP_HEADER}')
    validate_original_subjects(bindings['original_subjects'])
    validate_selected_subjects(bindings['private_policy'], bindings['selected_subjects'])
    chains = require_keys(bindings['chains_bytes'], CHAIN_NAMES, 'root binding chains_bytes')
    for name in CHAIN_NAMES:
        require_count(chains[name], f'root binding chains_bytes.{name}')
    if require_count(bindings['fixture_stack_bytes'], 'root binding fixture_stack_bytes') != FIXTURE_STACK_BYTES:
        fail(f'root binding fixture_stack_bytes must be the runner guard {FIXTURE_STACK_BYTES}')
    segments = require_keys(bindings['native_segments'], NATIVE_SEGMENT_NAMES, 'root binding native_segments')
    for name in NATIVE_SEGMENT_NAMES:
        label = f'root binding native_segments.{name}'
        segment = require_keys(segments[name], ('sha256', 'bytes'), label)
        require_digest(segment['sha256'], f'{label}.sha256')
        require_count(segment['bytes'], f'{label}.bytes')
    validate_pressure_bindings(bindings)
    # The selected link is bound by its root-measured semantic identity, never by its volatile envelope bytes.
    link_identity = require_keys(bindings['selected_link_identity'], ('kind', 'identity'),
                                 'root binding selected_link_identity')
    if link_identity['kind'] != LINK_IDENTITY_KIND:
        fail(f'root binding selected_link_identity.kind must be {LINK_IDENTITY_KIND}')
    require_digest(link_identity['identity'], 'root binding selected_link_identity.identity')
    if bindings['outputs'] != list(PRODUCTS):
        fail('root binding outputs must be exactly: ' + ', '.join(PRODUCTS))
    if bindings['limits'] != LIMITS:
        fail('root binding limits differ from the finite limits this extractor records')
    return bindings


def resolve(path, label, strict):
    try:
        return Path(path).resolve(strict=strict)
    except (OSError, RuntimeError) as error:
        fail(f'{label} {path} cannot be resolved (missing, cyclic or unreadable link): {error}')


def is_within(path, ancestor):
    return path == ancestor or ancestor in path.parents


def is_strictly_within(path, ancestor):
    return path != ancestor and ancestor in path.parents


def overlaps(first, second):
    return is_within(first, second) or is_within(second, first)


def is_link_like(info):
    reparse = getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
    return stat.S_ISLNK(info.st_mode) or bool(reparse)


def admit_roots(arguments):
    source = resolve(arguments.source_root, 'selected source root', strict=True)
    build = resolve(arguments.build_root, 'selected build root', strict=True)
    if not source.is_dir() or not build.is_dir():
        fail('selected source and build roots must be existing directories')
    build_anchor = source / 'build'
    if not is_strictly_within(build, build_anchor):
        fail(f'selected build root {build} is not strictly inside {build_anchor}')
    requested = os.path.normcase(os.path.abspath(arguments.output))
    dedicated = os.path.normcase(os.path.abspath(os.path.join(arguments.build_root, *FIXTURE_RELATIVE.parts)))
    if requested != dedicated:
        fail(f'requested output {arguments.output} is not <build root>/{FIXTURE_RELATIVE.as_posix()}')
    output = resolve(arguments.output, 'fixture output', strict=False)
    expected = build / FIXTURE_RELATIVE
    if output != expected:
        fail(f'fixture output resolves to {output}, not the dedicated {expected}')
    if is_within(source, output) or is_within(build, output) or not is_strictly_within(output, build):
        fail(f'fixture output {output} is a trust anchor, an ancestor of one, or outside the selected build root')
    for protected in ('src', 'include', 'deps'):
        if overlaps(output, source / protected):
            fail(f'fixture output {output} overlaps the protected {source / protected}')
    runtime = resolve(arguments.runtime_root, 'runtime root', strict=True)
    recomp_include = resolve(arguments.recomp_include, 'runtime recomp include directory', strict=True)
    if not runtime.is_dir() or not recomp_include.is_dir():
        fail('runtime root and recomp include must be existing directories')
    return Roots(source, build, output, runtime, recomp_include)


def admit_input_file(path, label):
    resolved = resolve(path, label, strict=True)
    if not resolved.is_file():
        fail(f'{label} {resolved} is not a regular file')
    return resolved


def bound_input(root, relative, label):
    parts = relative.split('/') if isinstance(relative, str) else []
    if not parts or any(part in ('', '.', '..') or '\\' in part or ':' in part for part in parts):
        fail(f'{label} is not a plain relative POSIX path')
    resolved = admit_input_file(root.joinpath(*parts), label)
    if not is_strictly_within(resolved, root):
        fail(f'{label} resolves to {resolved}, outside {root}')
    return resolved


def locate_inputs(arguments, roots, bindings, explicit_pins, parent_pin):
    requested = {'boot.c': arguments.source, 'boot.bin': arguments.image, 'boot.elf': arguments.elf,
                 LAYOUT_OUTPUT: arguments.layout, RECEIPT_NAME: arguments.receipt, RAW_NAME: arguments.raw_source,
                 RAW_NEXT_NAME: arguments.raw_source_next,
                 'funcs_6.c': arguments.pressure_funcs_6, 'funcs_7.c': arguments.pressure_funcs_7,
                 'funcs_8.c': arguments.pressure_funcs_8, 'funcs_125.c': arguments.pressure_funcs_125}
    if explicit_pins['funcs_8.c'] != '3f109b462e850ea673eddf1a1cafb5ec846137250e9b5d117c815d6994d56e30':
        fail('P4 provider unit differs from measured source-88 input')
    inputs = {}
    for name, path in requested.items():
        resolved = admit_input_file(path, name)
        if resolved.name != name:
            fail(f'{name} input {resolved} does not have its declared basename')
        # The link carries no whole-byte pin; check_link_identity and check_receipt admit it.
        inputs[name] = (resolved, None if name == RECEIPT_NAME else explicit_pins[name])
    selected_directory = inputs['boot.c'][0].parent
    beside = ('boot.bin', 'boot.elf', LAYOUT_OUTPUT, RECEIPT_NAME)
    if parent_pin is not None:
        # Selected mode: exactly the ordinary parent receipt.json beside the admitted boot/link files, whole-byte pinned
        # by the caller's same-run selected-ensure digest (read_pinned), never by a digest learned from the child.
        parent = admit_input_file(selected_directory / PARENT_NAME, PARENT_NAME)
        if parent.name != PARENT_NAME:
            fail(f'{PARENT_NAME} input {parent} does not have its declared basename')
        inputs[PARENT_NAME] = (parent, parent_pin)
        beside += (PARENT_NAME,)
    for name in beside:
        if inputs[name][0].parent != selected_directory:
            fail(f'{name} is not beside the selected boot.c in {selected_directory}')
    raw_directory = inputs[RAW_NAME][0].parent
    if inputs[RAW_NEXT_NAME][0].parent != raw_directory:
        fail(f'load raw unit {RAW_NEXT_NAME} is not beside the selected raw {RAW_NAME} in {raw_directory}')
    for name in PRESSURE_UNITS:
        if inputs[name][0].parent != raw_directory:
            fail(f'pressure raw unit {name} is not beside the selected raw {RAW_NAME} in {raw_directory}')
    for relative in bindings['maintained']:
        # The runner, both extractors, the identity helper, the native adapters and the guest unit are current build
        # dependencies (CMake DEPENDS). Their binding digests are provenance only; the manifest records this run's bytes.
        inputs[relative] = (bound_input(roots.source, relative, relative), None)
    for relative, pin in bindings['runtime'].items():
        inputs['runtime/' + relative] = (bound_input(roots.runtime, relative, 'runtime ' + relative), pin)
    recomp_path = bound_input(roots.recomp_include, RECOMP_HEADER, 'runtime ' + RECOMP_HEADER)
    inputs['recomp_include/' + RECOMP_HEADER] = (recomp_path, bindings['recomp_include'][RECOMP_HEADER])
    return inputs


def reject_output_overlap(roots, input_files):
    payload_directories = {path.parent for path in input_files} | {roots.runtime, roots.recomp_include}
    for path in list(input_files) + list(payload_directories):
        if overlaps(roots.output, path):
            fail(f'fixture output {roots.output} equals, contains or lies inside input {path}')


def check_this_extractor(located):
    running = resolve(__file__, 'running extractor', strict=True)
    if running != located:
        fail(f'running extractor {running} is not the pinned {located}')


def read_pinned(path, expected, label):
    try:
        data = path.read_bytes()
    except OSError as error:
        fail(f'{label} {path} cannot be read: {error}')
    actual = sha256(data)
    if actual != expected:
        fail(f'{label} {path} is {actual}, not the root-bound {expected}; root must explicitly rebind')
    return data


def read_unpinned(path, label):
    # The selected link (check_link_identity, check_receipt) and the maintained table's current build dependencies
    # (runner, both extractors, identity helper, adapters.cpp, guest unit); their binding digests are provenance.
    try:
        return path.read_bytes()
    except OSError as error:
        fail(f'{label} {path} cannot be read: {error}')


def decode_source(data, label):
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError as error:
        fail(f'{label} is not UTF-8: {error}')
    # The canonical extractor's universal-newline decoding, applied after the whole-byte pin.
    return text.replace('\r\n', '\n').replace('\r', '\n')


def load_canonical_extractor(data):
    # Executes exactly the authenticated bytes; nothing is imported through a search path.
    module = types.ModuleType('pinned_canonical_extract_heap_realloc')
    module.__file__ = CANONICAL_EXTRACTOR
    exec(compile(data, CANONICAL_EXTRACTOR, 'exec'), module.__dict__)
    extract = getattr(module, 'extract', None)
    if not callable(extract):
        fail(f'{CANONICAL_EXTRACTOR} defines no extract()')
    return extract


def load_identity_helper(data):
    # Executes exactly the authenticated bytes of the shared identity owner; nothing is imported through a search path.
    module = types.ModuleType('pinned_operation_receipt_identity')
    module.__file__ = IDENTITY_HELPER
    exec(compile(data, IDENTITY_HELPER, 'exec'), module.__dict__)
    if not callable(getattr(module, 'identity', None)) or getattr(module, 'KIND_LINK_V2', None) != LINK_IDENTITY_KIND:
        fail(f'{IDENTITY_HELPER} is not the {LINK_IDENTITY_KIND} identity owner')
    return module


def check_parent_link(parent_data, child_data):
    # Selected mode: the pinned parent's outputs must record the exact child bytes parsed afterwards. Custody only.
    parent = parse_json(parent_data, PARENT_NAME)
    outputs = parent.get('outputs') if isinstance(parent, dict) else None
    if not isinstance(outputs, dict):
        fail(f'selected parent {PARENT_NAME} has no object-valued outputs')
    if RECEIPT_NAME not in outputs:
        fail(f'selected parent {PARENT_NAME} outputs lack {RECEIPT_NAME}')
    recorded = require_digest(outputs[RECEIPT_NAME], f'selected parent {PARENT_NAME} outputs.{RECEIPT_NAME}')
    actual = sha256(child_data)
    if actual != recorded:
        fail(f'{RECEIPT_NAME} is {actual}, not the selected parent {PARENT_NAME} record {recorded}')


def check_link_identity(data, helper_data, bindings, parent_data):
    # Selected mode (parent_data): the pinned parent authenticates these child bytes before any parse; the computed typed
    # identity is recorded for the executor's comparison with the same run's selected admission, never copied into the
    # binding. Standalone mode: the computed identity must equal the reviewed root binding.
    helper = load_identity_helper(helper_data)
    if parent_data is not None:
        check_parent_link(parent_data, data)
    try:
        actual = helper.identity(LINK_IDENTITY_KIND, data, RECEIPT_NAME)
    except ValueError as error:
        fail(f'{RECEIPT_NAME} is not an admissible {LINK_IDENTITY_KIND} envelope: {error}')
    bound = bindings['selected_link_identity']['identity']
    if parent_data is None and actual != bound:
        fail(f'{RECEIPT_NAME} {LINK_IDENTITY_KIND} identity {actual} is not the reviewed standalone root binding '
             f'{bound}; root must explicitly rebind')
    return actual


def check_receipt(data, pins):
    receipt = parse_json(data, RECEIPT_NAME)
    if not isinstance(receipt, dict):
        fail(f'{RECEIPT_NAME} is not a JSON object')
    scope = receipt.get('scope')
    if not isinstance(scope, str) or not scope.startswith(RECEIPT_SCOPE_PREFIX):
        fail(f'{RECEIPT_NAME} scope is not the MODEL_UNQUALIFIED selected-link record')
    if receipt.get('image_sha256') != pins['boot.bin'] or receipt.get('elf_sha256') != pins['boot.elf']:
        fail(f'{RECEIPT_NAME} image/ELF digests differ from the pinned boot.bin/boot.elf')
    generated = receipt.get('generated')
    if not isinstance(generated, dict):
        fail(f'{RECEIPT_NAME} has no generated digest table')
    for name in RECEIPT_GENERATED:
        if generated.get(name) != pins[name]:
            fail(f'{RECEIPT_NAME} generated.{name} differs from the pinned {name}')


def check_runner_include(runner_text):
    doubles = runner_text.find(RUNNER_SI_DOUBLES)
    native = runner_text.find(RUNNER_NATIVE_INCLUDE)
    once = runner_text.count(RUNNER_SI_DOUBLES) == 1 and runner_text.count(RUNNER_NATIVE_INCLUDE) == 1
    if not once or not 0 <= doubles < native:
        fail(f'{RUNNER} does not declare the SI provider doubles exactly once before overlay_callers_native.inc')
    functions = runner_text.find(RUNNER_FUNCTIONS_INCLUDE)
    pressure = runner_text.find(RUNNER_PRESSURE_BLOCK)
    once = (runner_text.count(RUNNER_FUNCTIONS_INCLUDE) == 1 and runner_text.count(RUNNER_PRESSURE_BLOCK) == 1 and
            runner_text.count(RUNNER_PRESSURE_INCLUDE) == 1 and runner_text.count('#define ' + HOOK_SERVICE) == 1)
    if not once or not native < functions < pressure:
        fail(f'{RUNNER} does not include {FUNCTIONS_OUTPUT} once after the native input and then {PRESSURE_OUTPUT} '
             f'once inside its exact {HOOK_SERVICE} remap')
    for name in PRESSURE_DEFINITION_ALIASES:
        if '#define ' + name + ' ' in runner_text:
            fail(f'{RUNNER} renames {name} itself; its alias belongs only to {PRESSURE_OUTPUT}')
    if (runner_text.count(RUNNER_FUNCTIONS_BLOCK) != 1 or runner_text.count('#define ' + PUBLISH_SERVICE) != 1
            or runner_text.count('#define ' + READY_SERVICE) != 1):
        fail(f'{RUNNER} does not remap {PUBLISH_SERVICE} to {PUBLISH_RECORDER} and rename {READY_SERVICE} to '
             f'{READY_DEFINITION} exactly once, around its one include of {FUNCTIONS_OUTPUT} only')


def derived_private_name(elf, base, address):
    # Exact current-ELF derivation per ROOT_PRIVATE_EMITTED_RULE.json and N64Recomp elf.cpp for the STB_LOCAL STT_FUNC
    # `base` at the producer-recorded linked `address` (another object may define a static of the same name): base + '_' +
    # UPPERCASE 8-digit ROM, ROM = the section's segment-derived N64Recomp ROM + (address - section VRAM). The VRAM-origin
    # relation is only accepted when that LMA derivation proves it; the root-bound emitted name is provenance only.
    rows = [row for row in elf['symbols'].get(base, ()) if row['shndx'] != 0 and row['value'] == address]
    if len(rows) != 1 or (rows[0]['bind'], rows[0]['type']) != (0, 2) or rows[0]['shndx'] >= len(elf['sections']):
        fail(f'boot.elf has no single STB_LOCAL STT_FUNC {base} at 0x{address:08X} in an ordinary section')
    row, section = rows[0], elf['sections'][rows[0]['shndx']]
    if (not section['flags'] & SHF_ALLOC or not section['flags'] & SHF_EXECINSTR or section['kind'] == SHT_NOBITS
            or not PRIVATE_NAME_ORIGIN <= address < PRIVATE_NAME_CEILING or address % 4 or not row['size']
            or row['size'] % 4 or address < section['addr']
            or address + row['size'] > section['addr'] + section['size']):
        fail(f'boot.elf {base} 0x{address:08X} is not a word-aligned executable extent inside the image')
    if section.get('rom') is None:
        fail(f'boot.elf {base} section has no N64Recomp ROM offset')
    rom = section['rom'] + address - section['addr']
    if rom != address - PRIVATE_NAME_ORIGIN:
        fail(f'boot.elf {base} LMA relation unproved: ROM 0x{rom:08X} != VRAM 0x{address:08X} - 0x{PRIVATE_NAME_ORIGIN:08X}')
    return '%s_%08X' % (base, rom), row, section


def private_closure(receipt_data, elf):
    # G's source statics from the producer's own object facts in the authenticated link receipt (overlay_callers.helpers:
    # emitted name, source name, linked address; overlay_callers_object: measured locals, sizes, frames, local call
    # edges), each bound to the same-run boot.elf STB_LOCAL STT_FUNC at its address. Returns the policy's emitted name,
    # {emitted: source}, {emitted: machine frame}, the object's direct same-image call edges by emitted name, and
    # {emitted: (row, section)}.
    receipt = parse_json(receipt_data, RECEIPT_NAME)
    try:
        helpers = receipt['overlay_callers']['helpers']
        record = receipt['overlay_callers_object']
        source = dict(zip(helpers['names'], helpers['source_names']))
        privates = {name: source[name] for name in helpers['local_names']}
        policy = helpers['private_name']
        addresses = {name: int(helpers['addresses'][name], 16) for name in privates}
        locals_, sizes, object_frames, edges = record['locals'], record['sizes'], record['frames'], record['local_edges']
    except (KeyError, TypeError, ValueError) as error:
        fail(f'{RECEIPT_NAME} has no overlay_callers component with its object facts: {error!r}')
    if (sorted(privates.values()) != sorted(locals_) or len(set(privates.values())) != len(privates)
            or privates.get(policy) != POLICY_SYMBOL):
        fail(f'{RECEIPT_NAME} G locals are not its object statics with the unload policy among them')
    emitted, frames, located = {}, {}, {}
    for name, base in privates.items():
        derived, row, section = derived_private_name(elf, base, addresses[name])
        if derived != name:
            fail(f'{RECEIPT_NAME} G local {name} is not {derived}, derived from the same-run boot.elf')
        if row['size'] != sizes.get(base):
            fail(f'boot.elf {name} is {row["size"]} bytes, not its object size {sizes.get(base)}')
        start = section['offset'] + row['value'] - section['addr']
        code = elf['data'][start:start + row['size']]
        words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]
        adjustments = [0x10000 - (word & 0xFFFF) for word in words if word >> 16 == 0x27BD and word & 0x8000]
        frame = adjustments[0] if adjustments else 0
        if len(adjustments) > 1 or frame != object_frames[base]['frame']:
            fail(f'boot.elf {name} stack adjustments {adjustments} are not its object frame')
        emitted[base], frames[name], located[name] = name, frame, (row, section)
    calls = {}
    for kind, site, callee, _ in edges:
        if kind == 'call':
            if callee not in emitted:
                fail(f'{RECEIPT_NAME} G call edge {site} -> {callee} does not reach a G static')
            calls.setdefault(emitted.get(site, site), []).append(emitted[callee])
    return policy, privates, frames, calls, located


def closure_order(roots, calls, privates):
    # The G statics reached from the roots over the object's direct call edges, callee first; a cycle refuses.
    order, state = [], {}

    def visit(name, path):
        if state.get(name) == 'open':
            fail('G call cycle: ' + ' -> '.join(path + (name,)))
        if name in state:
            return
        state[name] = 'open'
        for callee in calls.get(name, ()):
            visit(callee, path + (name,))
        state[name] = 'done'
        if name in privates:
            order.append(name)

    for root in roots:
        visit(root, ())
    return tuple(order)


def detect_policy(generated_text, derived_name):
    if len(re.findall(r'^RECOMP_FUNC void ' + re.escape(derived_name) + r'\(', generated_text, re.M)) != 1:
        fail(f'boot.c does not define the private unload policy {derived_name} (same-run boot.elf {POLICY_SYMBOL} at its '
             'receipt address) exactly once')
    return derived_name


def original_unit(name):
    return ORIGINAL_UNITS.get(name, RAW_NAME)


def extract_subjects(extract, generated_text, raw_texts, policy, extras, privates, calls):
    selected = SELECTED_PUBLIC[:1] + (policy,) + SELECTED_PUBLIC[1:] + extras
    # B9 (review-b9set FIX): the ORIGINAL raw ovl_load runs again, so the generated guest source must not define a guest ovl_load provider;
    # otherwise this fixture would test the raw original while the runtime ran a force-patched guest copy.
    if re.search(r'^RECOMP_FUNC void ovl_load\(', generated_text, re.M):
        fail('boot.c still defines a guest ovl_load provider; B9 requires the original raw ovl_load')
    for name in G5_ORIGINALS:
        if re.search(r'^RECOMP_FUNC void ' + name + r'\(', generated_text, re.M):
            fail(f'boot.c still defines a guest {name} provider; G5+CTX requires the original raw body')
    bodies = {}
    for name in selected:
        try:
            bodies[name] = extract(generated_text, name, allowed=selected)
        except RuntimeError as error:
            fail(f'boot.c {name}: {error}')
        # Two views of one edge set: the generated body's direct calls of G statics equal the object's call edges.
        called = sorted(callee for callee in POLICY_CALL.findall(re.sub(r'//[^\n]*', '', bodies[name]))
                        if callee in privates)
        if called != sorted(calls.get(name, ())):
            fail(f'boot.c {name} calls G statics {called}, not its object edges {sorted(calls.get(name, ()))}')
    # Same order as before (selected, then ORIGINAL_SUBJECTS), so the emitted products do not depend on the split.
    for name in ORIGINAL_SUBJECTS:
        unit = original_unit(name)
        roster = tuple(n for n in ORIGINAL_SUBJECTS if original_unit(n) == unit)
        try:
            bodies[name] = extract(raw_texts[unit], name, allowed=roster)
        except RuntimeError as error:
            fail(f'{unit} {name}: {error}')
    if len(bodies) != SUBJECT_COUNT + len(extras):
        fail(f'expected {SUBJECT_COUNT} + {len(extras)} distinct subjects, found {len(bodies)}')
    return bodies


def check_body_forms(bodies):
    for name, body in bodies.items():
        if 'RELOC_' in body or 'section_addresses' in body:
            fail(f'{name} body uses RELOC_ or section_addresses')
        lookups = body.count('LOOKUP_FUNC')
        if name == HANDLER:
            if lookups != 1 or body.count(EXACT_LOOKUP) != 1:
                fail(f'{HANDLER} must contain exactly one LOOKUP_FUNC, the exact {EXACT_LOOKUP}')
        elif lookups:
            fail(f'{name} contains LOOKUP_FUNC; only {HANDLER} may')


def check_private_frames(bodies, frames):
    # Two views of one frame: each G static's generated body (and, GR1, the ready policy's) adjusts r29 by its same-run
    # machine frame (none for a leaf).
    for name, frame in frames.items():
        adjustments = [int(value, 16) for value in ORIGINAL_FRAME.findall(bodies[name])]
        if adjustments != ([frame] if frame else []):
            fail(f'boot.c {name} stack adjustments {adjustments} are not its boot.elf frame {frame}')


# B10 L-native order contract (semantic; not a body-hash pin). Every ordinary non-ALT unload's removal protocol is the one
# interposed private policy (prepare_overlay_callers.py:143-152, :670-673). In its same-run generated body, in text
# (= address) order: exactly check -> reset -> prefree -> free; every goto is forward to a label defined once in the body
# and skips no call, except an exit between check and reset (the protected return) that leaves past free; no return
# before free outside that window; no loop or switch construct (POC:183-185 also refuses JALR and jump tables).
POLICY_ORDER = ('tooie_overlay_unload_check_recomp', 'ovl_reset_syscalls', 'tooie_overlay_unload_prefree_recomp',
                'heap_free')
POLICY_LABEL = re.compile(r'(?m)^[ \t]*(L_[0-9A-Fa-f]+|after_\d+):')
POLICY_GOTO = re.compile(r'\bgoto\s+(L_[0-9A-Fa-f]+|after_\d+)\s*;')
POLICY_CALL = re.compile(r'\b([A-Za-z_]\w*)\(rdram, ctx\);')
POLICY_RETURN = re.compile(r'\breturn\s*;')
POLICY_LOOP = re.compile(r'\b(?:while|for|switch)\s*\(|\bdo\s*\{')


def contracted(name, bodies, privates, active=()):
    # Ordered direct callees of a G body with each call of a G static replaced by that static's own (the menu _services
    # contraction), and every static it went through; a cycle refuses.
    if name in active:
        fail('G private call cycle: ' + ' -> '.join(active + (name,)))
    services, through = [], set()
    for callee in POLICY_CALL.findall(re.sub(r'//[^\n]*', '', bodies[name])):
        if callee in privates:
            inner, seen = contracted(callee, bodies, privates, active + (name,))
            services += inner
            through |= seen | {callee}
        else:
            services.append(callee)
    return services, through


def check_policy_order(bodies, policy, privates):
    code = re.sub(r'//[^\n]*', '', bodies[policy])
    labels = {}
    for match in POLICY_LABEL.finditer(code):
        if match.group(1) in labels:
            fail(f'{policy} defines label {match.group(1)} twice')
        labels[match.group(1)] = match.start()
    # A call of a G static stands at its own site for every service it contracts to. Each static on that path that calls
    # anything is one straight run (no goto or loop, no return before its last call), so its services keep their order;
    # the oracle stays the independent POLICY_ORDER.
    calls = []
    for match in POLICY_CALL.finditer(code):
        if match.group(1) not in privates:
            calls.append((match.start(), match.group(1)))
            continue
        services, through = contracted(match.group(1), bodies, privates)
        for name in through | {match.group(1)}:
            inner = re.sub(r'//[^\n]*', '', bodies[name])
            sites = [m.start() for m in POLICY_CALL.finditer(inner)]
            if not sites:
                continue
            inner_labels = {m.group(1): m.start() for m in POLICY_LABEL.finditer(inner)}
            jumps = [(m.start(), m.group(1)) for m in POLICY_GOTO.finditer(inner)]
            # Only N64Recomp's forward call continuation (goto after_N past the delay-slot copy, skipping no call) is straight.
            # (inner_labels: the policy's own table `labels` above is read again by the policy goto check below.)
            if (len(re.findall(r'\bgoto\b', inner)) != len(jumps) or POLICY_LOOP.search(inner)
                    or any(not t.startswith('after_') or inner_labels.get(t, -1) <= at or any(at < c < inner_labels[t] for c in sites)
                           for at, t in jumps)
                    or any(r.start() < sites[-1] for r in POLICY_RETURN.finditer(inner))):
                fail(f'{policy} reaches G static {name}, which is not one straight run of its services')
        calls += [(match.start(), service) for service in services]
    if tuple(name for _, name in calls) != POLICY_ORDER:
        fail(f'{policy} calls {[name for _, name in calls]}, not exactly check, reset, prefree and free in order')
    check, reset, _, free = (at for at, _ in calls)
    if len(re.findall(r'\bgoto\b', code)) != len(POLICY_GOTO.findall(code)) or POLICY_LOOP.search(code):
        fail(f'{policy} has an unrecognized transfer or a loop/switch construct')
    for match in POLICY_GOTO.finditer(code):
        at, target = match.start(), labels.get(match.group(1))
        if target is None or target <= at:
            fail(f'{policy} goto {match.group(1)} is a backward path or leaves the body')
        skipped = [name for where, name in calls if at < where < target]
        if skipped and not (check < at < reset and target > free):
            fail(f'{policy} goto {match.group(1)} skips {skipped} outside the protected return')
    for match in POLICY_RETURN.finditer(code):
        if match.start() < free and not check < match.start() < reset:
            fail(f'{policy} returns before heap_free outside the protected return window')


def original_frames(bodies):
    frames = {}
    for name, identity in ORIGINAL_IDENTITY.items():
        body = bodies[name]
        if text_sha256(body) != identity['sha256'] or text_bytes(body) != identity['bytes']:
            fail(f'{original_unit(name)} {name} differs from its authenticated bound body identity')
        adjustments = [int(value, 16) for value in ORIGINAL_FRAME.findall(body)]
        if name == HANDLER and adjustments != HANDLER_ADJUSTMENTS:
            fail(f'{RAW_NAME} {HANDLER} stack adjustments {adjustments} are not exactly {HANDLER_ADJUSTMENTS}')
        if name != HANDLER and len(adjustments) > 1:
            fail(f'{original_unit(name)} {name} has {len(adjustments)} stack adjustments, not at most one')
        frame = adjustments[0] if adjustments else 0
        expected = identity['frame_bytes']
        if frame != expected:
            fail(f'{original_unit(name)} {name} frame {frame} is not its bound {expected}')
        frames[name] = frame
    return frames


def selected_body_provenance(bodies, policy, facts):
    # Authored subjects: the same-run pinned boot.c body is the identity (manifest subjects{}); the root-bound
    # historical body is recorded provenance, never required.
    equal = {}
    for symbol in SELECTED_SYMBOLS:
        body = bodies[policy if symbol == POLICY_SYMBOL else symbol]
        equal[symbol] = (text_sha256(body) == facts[symbol]['body_sha256'] and
                         text_bytes(body) == facts[symbol]['body_bytes'])
    return equal


def c_string(data, table, offset, label):
    start = table['offset'] + offset
    end = data.find(b'\0', start, table['offset'] + table['size'])
    if offset >= table['size'] or end < 0:
        fail(f'boot.elf {label} is not terminated inside its string table')
    return data[start:end].decode('ascii', 'replace')


def parse_elf(data):
    if len(data) < 0x34 or data[:6] != b'\x7fELF\x01\x02':
        fail('boot.elf is not ELF32 big-endian')
    table_offset = struct.unpack_from('>I', data, 0x20)[0]
    entry_size, count, names_index = struct.unpack_from('>HHH', data, 0x2E)
    if entry_size != 40 or not count or table_offset + count * 40 > len(data) or names_index >= count:
        fail('boot.elf section header table is malformed')
    fields = ('name_offset', 'kind', 'flags', 'addr', 'offset', 'size', 'link', 'info', 'align', 'entsize')
    sections = []
    for index in range(count):
        section = dict(zip(fields, struct.unpack_from('>10I', data, table_offset + index * 40)))
        if section['kind'] != SHT_NOBITS and section['offset'] + section['size'] > len(data):
            fail(f'boot.elf section {index} lies outside the file')
        sections.append(section)
    for section in sections:
        section['name'] = c_string(data, sections[names_index], section['name_offset'], 'section name')
    # N64Recomp section ROM, literally per ROOT_PRIVATE_EMITTED_RULE.json / elf.cpp (review-fx-final FIX): owner = FIRST program header in table
    # order containing the section (:211-216/:230-235); ROM = owner p_paddr + section offset - owner p_offset (:266-268); minimum over every
    # non-NOBITS allocated non-empty section, a section in no segment fails (:256-261); subtracted (:331)
    phoff = struct.unpack_from('>I', data, 0x1C)[0]; phentsize, phnum = struct.unpack_from('>HH', data, 0x2A)
    if phentsize != 32 or phoff + 32 * phnum > len(data):
        fail('boot.elf program header table is malformed')
    segments = [struct.unpack_from('>8I', data, phoff + 32 * index) for index in range(phnum)]
    roms = []
    for section in sections:
        section['rom'] = None
        if section['kind'] != SHT_NOBITS and section['flags'] & 0x2 and section['size']:
            owner = next((g for g in segments if g[1] <= section['offset'] and section['offset'] + section['size'] <= g[1] + g[4]), None)
            if owner is None:
                fail(f"boot.elf allocated section {section['name']} is in no segment")
            section['rom'] = owner[3] + section['offset'] - owner[1]; roms.append(section['rom'])
    if not roms:
        fail('boot.elf has no loaded section')
    for section in sections:
        if section['rom'] is not None:
            section['rom'] -= min(roms)
    tables = [section for section in sections if section['kind'] == SHT_SYMTAB]
    if len(tables) != 1:
        fail(f'boot.elf has {len(tables)} symbol tables, not exactly one')
    table = tables[0]
    if table['entsize'] != 16 or table['size'] % 16 or table['link'] >= count:
        fail('boot.elf symbol table is malformed')
    strings = sections[table['link']]
    symbols = {}
    for offset in range(table['offset'], table['offset'] + table['size'], 16):
        name_offset, value, size, info, _other, index = struct.unpack_from('>IIIBBH', data, offset)
        name = c_string(data, strings, name_offset, 'symbol name')
        if name:
            symbols.setdefault(name, []).append({'value': value, 'size': size, 'shndx': index, 'bind': info >> 4, 'type': info & 0xF})
    return {'data': data, 'sections': sections, 'symbols': symbols}


def defined_symbol(elf, name):
    rows = [row for row in elf['symbols'].get(name, ()) if row['shndx'] != 0]
    if len(rows) != 1:
        fail(f'boot.elf defines {name} {len(rows)} times, not exactly once')
    row = rows[0]
    if row['shndx'] >= len(elf['sections']):
        fail(f'boot.elf {name} is not in an ordinary section')
    section = elf['sections'][row['shndx']]
    if not section['flags'] & SHF_ALLOC:
        fail(f'boot.elf {name} is not in an allocated section')
    if row['value'] < section['addr'] or row['value'] + row['size'] > section['addr'] + section['size']:
        fail(f'boot.elf {name} extent is not inside its section')
    return row, section


def machine_frame(code, symbol):
    adjustments = []
    for offset in range(0, len(code), 4):
        word = int.from_bytes(code[offset:offset + 4], 'big')
        if word >> 16 == 0x27BD and word & 0x8000:
            adjustments.append(0x10000 - (word & 0xFFFF))
    if len(adjustments) != 1:
        fail(f'boot.elf {symbol} has {len(adjustments)} negative addiu sp adjustments, not exactly one')
    return adjustments[0]


def selected_symbol_facts(elf, facts, policy_row):
    observed = {}
    for symbol in SELECTED_SYMBOLS:
        fact = facts[symbol]
        # The policy is the receipt-addressed local (derived_private_name); the three globals are defined once.
        row, section = policy_row if symbol == POLICY_SYMBOL else defined_symbol(elf, symbol)
        # Same-run placement, size, section, frame and relative layout are boot.elf's; the bound rows are recorded
        # provenance only. The two original replacements must stay in the force-patch section.
        address, size, section_name = row['value'], row['size'], section['name']
        if symbol in FORCE_MEMBERS and section_name != FORCE_SECTION:
            fail(f'boot.elf {symbol} is in {section_name}, not the force-patch section {FORCE_SECTION}')
        if section['kind'] == SHT_NOBITS or not section['flags'] & SHF_EXECINSTR:
            fail(f'boot.elf {symbol} is not in an executable section with contents')
        if not size or size % 4 or address % 4:
            fail(f'boot.elf {symbol} is not a nonempty word-aligned instruction extent')
        start = section['offset'] + address - section['addr']
        code = elf['data'][start:start + size]
        # Authored machine bytes: the same-run ELF extent is the identity; the bound hash is provenance only.
        machine = sha256(code)
        frame = machine_frame(code, symbol)
        observed[symbol] = {'address': address, 'bytes': size, 'section': section_name, 'machine_sha256': machine,
                            'frame_bytes': frame, 'bound_address': fact['address'],
                            'bound_bytes': fact['bytes'], 'bound_section': fact['section'],
                            'bound_frame_bytes': fact['frame_bytes'],
                            'machine_equal': machine == fact['machine_sha256']}
    return observed


def layout_number(layout_text, key):
    found = re.findall(r'(?m)^#define ' + key + r' (0x[0-9A-Fa-f]+|[0-9]+)u?$', layout_text)
    if len(found) != 1:
        fail(f'{LAYOUT_OUTPUT} defines {key} {len(found)} times, not exactly once as a number')
    value = found[0]
    return int(value, 16) if value[:2].lower() == '0x' else int(value, 10)


def check_layout_selected(layout_text):
    # G5+CTX: with the call context retired, the selection is the layout's only contract word read here.
    if layout_number(layout_text, 'TOOIE_OVERLAY_CALLERS_SELECTED') != 1:
        fail(f'{LAYOUT_OUTPUT} is not the selected overlay-callers layout')


def rooted(name, frames, calls, active=()):
    # Deepest frame chain from name over G's direct same-image call edges (the menu _rooted concept); a cycle refuses.
    if name in active:
        fail('G call cycle: ' + ' -> '.join(active + (name,)))
    return frames[name] + max((rooted(callee, frames, calls, active + (name,)) for callee in calls.get(name, ())),
                              default=0)


def g_edges(calls):
    # The object's local call edges (the veneer's policy call among them) plus defragment_overlays' one ovl_unload call.
    return {**calls, 'defragment_overlays': list(calls.get('defragment_overlays', ())) + ['ovl_unload']}


def case_chains(frames, calls):
    unload = rooted('ovl_unload', frames, g_edges(calls))
    # Root R4 / review H1: each raw caller's actual frame (ORIGINAL_IDENTITY, same run) plus the unload it calls directly.
    forced = frames['func_800819B4'] + unload
    return {
        'age': frames['func_8008160C'] + unload,
        'bulk': frames['func_80081744'] + unload,
        'forced': forced,
        'defrag_unload': rooted('defragment_overlays', frames, g_edges(calls)),
        'forced_nested_ALT_wrapper': forced + frames['func_80081E30'] + unload,
        'fresh_handler': frames['syscall_handler'] + OUTGOING_HOME_BYTES + frames['ovl_load'],
        # O11: after the handler has released its frame, the native reentry reserves 16 homes below the caller SP
        # and calls the ready policy. GR1: its deepest point is its rooted depth D over the statics it calls (each
        # compiled frame already holds its own outgoing homes; the external 16 are counted once, here).
        'fresh_ready': OUTGOING_HOME_BYTES + rooted(READY, frames, calls),
    }


def check_chains(chains):
    # The chains follow this run's measured frames (the binding's chains_bytes are provenance). The real limit is the
    # runner's guarded fixture stack.
    deepest = max(chains.values())
    if deepest + STACK_GUARD_BYTES > FIXTURE_STACK_BYTES:
        fail(f'deepest case chain {deepest} + {STACK_GUARD_BYTES} exceeds the {FIXTURE_STACK_BYTES}-byte fixture stack')


def extract_pressure_subjects(extract, unit_texts):
    bodies = {}
    for unit in PRESSURE_UNITS:
        roster = tuple(name for name, identity in PRESSURE_IDENTITY.items() if identity['unit'] == unit)
        for name in roster:
            try:
                bodies[name] = extract(unit_texts[unit], name, allowed=roster)
            except RuntimeError as error:
                fail(f'{unit} {name}: {error}')
    if len(bodies) != PRESSURE_SUBJECT_COUNT:
        fail(f'expected {PRESSURE_SUBJECT_COUNT} distinct pressure subjects, found {len(bodies)}')
    return {name: bodies[name] for name in PRESSURE_SUBJECTS}


def check_subject_union(load_bodies, pressure_bodies, closure):
    shared = sorted(set(load_bodies) & set(pressure_bodies))
    if shared:
        fail('pressure subjects repeat load subjects: ' + ', '.join(shared))
    union = len(set(load_bodies) | set(pressure_bodies))
    counts = (len(load_bodies), len(pressure_bodies), union)
    expected = (SUBJECT_COUNT + closure, PRESSURE_SUBJECT_COUNT, UNION_SUBJECT_COUNT + closure)
    if counts != expected:
        fail(f'subject groups are {counts}, not exactly {expected[0]} + {PRESSURE_SUBJECT_COUNT} = {expected[2]} '
             'distinct subjects')


def check_pressure_services():
    called = {token for identity in PRESSURE_IDENTITY.values() for token in identity['sequence']
              if not token.startswith('hook ')}
    outside = called - set(PRESSURE_SUBJECTS) - {PRESSURE_SELECTED_CALLEE}
    if outside != set(PRESSURE_FAIL_ON_USE):
        fail('pressure direct callees outside the subjects differ from the declared fail-on-use boundaries')


def pressure_tokens(body):
    tokens = []
    for match in PRESSURE_TOKEN.finditer(body):
        hook, call = match.group(1), match.group(2)
        tokens.append(f'hook 0x{int(hook, 16):08X}' if hook else call)
    return tokens


def check_pressure_forms(bodies):
    for name, body in bodies.items():
        for form in PRESSURE_REFUSED_FORMS:
            if form in body:
                fail(f'pressure subject {name} contains the refused form {form}')
        hooks = [token for token in pressure_tokens(body) if token.startswith('hook ')]
        if body.count(HOOK_SERVICE) != len(hooks):
            fail(f'pressure subject {name} uses {HOOK_SERVICE} outside the exact hook call form')
    for name, alias in PRESSURE_DEFINITION_ALIASES.items():
        uses = len(re.findall(r'\b' + re.escape(name) + r'\b', bodies[name]))
        if uses != 1:
            fail(f'pressure subject {name} names itself {uses} times; its {alias} alias may rename only its definition')


def check_pressure_identity(bodies, bound):
    frames = {}
    for name, identity in PRESSURE_IDENTITY.items():
        body = bodies[name]
        unit = identity['unit']
        if text_sha256(body) != identity['sha256']:
            fail(f'{unit} {name} differs from its bound canonical body identity')
        expected_bytes = bound[name]['bytes']
        if text_bytes(body) != expected_bytes:
            fail(f'{unit} {name} is {text_bytes(body)} canonical bytes, not the root-bound {expected_bytes}')
        tokens = pressure_tokens(body)
        expected_tokens = list(identity['sequence'])
        if tokens != expected_tokens:
            fail(f'{unit} {name} direct-call/hook sequence {tokens} is not the measured {expected_tokens}')
        adjustments = [int(value, 16) for value in ORIGINAL_FRAME.findall(body)]
        if len(adjustments) > 1:
            fail(f'{unit} {name} has {len(adjustments)} stack adjustments, not at most one')
        frame = adjustments[0] if adjustments else 0
        expected_frame = identity['frame_bytes']
        if frame != expected_frame:
            fail(f'{unit} {name} frame {frame} is not its measured {expected_frame}')
        frames[name] = frame
    return frames


def pressure_case_chains(frames, pressure_frames, calls):
    allocator = pressure_frames['heap_alloc_sided'] + pressure_frames['func_800A9D90']
    unload = rooted('ovl_unload', frames, g_edges(calls))
    free_chain = (pressure_frames['heap_free'] + pressure_frames['heap_init_empty_block'] +
                  pressure_frames['heap_update_empty_block'] + pressure_frames['heap_merge_free_block'] +
                  pressure_frames['heap_bytes_allocated'])
    predicate = (pressure_frames['has_free_block_after'] + pressure_frames['find_free_block'] +
                 pressure_frames['heap_bytes_allocated'])
    return {
        'allocator_pressure_age_unload_free': allocator + frames[PRESSURE_SELECTED_CALLEE] + unload + free_chain,
        'allocator_predicate': allocator + predicate,
        'p4_direct_c0a0': (pressure_frames['heap_alloc_sided'] + pressure_frames['find_free_block'] +
                           pressure_frames['func_8001C0A0'] +
                           max(pressure_frames['func_8001BD30'], pressure_frames['heap_bytes_allocated'])),
    }


def check_pressure_chains(chains):
    # Measured from this run's selected frames and the independent original pressure frames; the guard is the real limit.
    deepest = max(chains.values())
    if deepest + PRESSURE_ENTRY_HOME_BYTES > FIXTURE_STACK_BYTES:
        fail(f'deepest pressure chain {deepest} + {PRESSURE_ENTRY_HOME_BYTES} entry home bytes exceeds the '
             f'{FIXTURE_STACK_BYTES}-byte fixture stack')


def assemble_pressure(bodies):
    parts = ['// Actual canonical O12 pressure-prefix bodies, hashed unchanged before this disclosed inclusion\n'
             '// interposition. Only the aliased definitions are renamed; every call keeps its spelling.\n']
    for name in PRESSURE_SUBJECTS:
        alias = PRESSURE_DEFINITION_ALIASES.get(name)
        if alias:
            parts.append('#define ' + name + ' ' + alias + '\n' + bodies[name] + '#undef ' + name + '\n')
        else:
            parts.append(bodies[name])
        parts.append('\n')
    return ''.join(parts)


def line_end(text, index):
    newline = text.find('\n', index)
    return len(text) if newline < 0 else newline + 1


def conditional_end(text, start, name):
    # A preprocessor block from its opening #if line through the newline of its matching #endif line.
    depth = 0
    index = start
    while index < len(text):
        end = line_end(text, index)
        directive = text[index:end].strip()
        if directive.startswith('#if'):
            depth += 1
        elif directive.startswith('#endif'):
            depth -= 1
            if depth == 0:
                return end
        index = end
    fail(f'{ADAPTERS} {name} conditional block is unterminated')


# A top-level function definition head: no '=' before its parameter list (a lambda initializer is a declaration).
FUNCTION_HEAD = re.compile(r'[^;{}=()]*\([^;{}]*\)[^;{}=]*\{')


# Lexical forms the native scanners support: // and /* */ comments, "..." and '...' literals with backslash
# escapes, and C++14 digit separators (a ' inside a token that starts with a digit). A raw string literal is an
# explicitly unsupported form and refuses.
def digit_separator(text, index):
    start = index
    while start > 0 and (text[start - 1].isalnum() or text[start - 1] in "_.'"):
        start -= 1
    return text[start].isdigit() and index + 1 < len(text) and text[index + 1].isalnum()


def refuse_raw_string(text, index, name, label):
    start = index
    while start > 0 and (text[start - 1].isalnum() or text[start - 1] == '_'):
        start -= 1
    if text[start:index] in ('R', 'u8R', 'uR', 'UR', 'LR'):
        fail(f'{label} {name} uses a raw string literal, an unsupported native segment form')


def declaration_end(text, start, name):
    # One top-level declaration: through the newline after its ';' at brace/parenthesis depth zero (comment/string aware).
    depth = 0
    mode = 'code'
    index = start
    while index < len(text):
        char = text[index]
        pair = text[index:index + 2]
        if mode == 'line':
            if char == '\n':
                mode = 'code'
        elif mode == 'block':
            if pair == '*/':
                mode = 'code'
                index += 1
        elif mode in ('"', "'"):
            if char == '\\':
                index += 1
            elif char == mode:
                mode = 'code'
        elif pair == '//':
            mode = 'line'
            index += 1
        elif pair == '/*':
            mode = 'block'
            index += 1
        elif char == "'" and digit_separator(text, index):
            pass
        elif char in ('"', "'"):
            if char == '"':
                refuse_raw_string(text, index, name, ADAPTERS)
            mode = char
        elif char in '{(':
            depth += 1
        elif char in '})':
            depth -= 1
            if depth < 0:
                break
        elif char == ';' and depth == 0:
            return line_end(text, index)
        index += 1
    fail(f'{ADAPTERS} {name} declaration is unterminated')


def global_span(text, name, anchor):
    starts = [match.start() for match in re.finditer('(?m)^' + re.escape(anchor), text)]
    if len(starts) != 1:
        fail(f'{ADAPTERS} has {len(starts)} line-start occurrences of the {name} anchor, not exactly one')
    start = index = starts[0]
    while index < len(text):
        head = text[index:line_end(text, index)].strip()
        if head and not head.startswith('//'):
            break
        index = line_end(text, index)
    opening = text[index:line_end(text, index)].strip()
    if opening.startswith('#if'):
        return start, conditional_end(text, index, name)
    if opening.startswith('namespace'):
        brace = text.find('{', index, line_end(text, index))
        if brace < 0:
            fail(f'{ADAPTERS} {name} namespace line has no opening brace')
        return start, balanced_end(text, brace, name, ADAPTERS)
    others = tuple(other for label, other in GLOBAL_SEGMENTS if label != name)
    end, declarations = index, 0
    while index < len(text):
        stop = line_end(text, index)
        line = text[index:stop].strip()
        if not line or line.startswith('//'):
            index = stop
            continue
        if line.startswith('/*'):
            close = text.find('*/', index)
            if close < 0:
                fail(f'{ADAPTERS} {name} block comment is unterminated')
            index = line_end(text, close)
            continue
        if (line.startswith(('namespace', '}', '#')) or FUNCTION_HEAD.match(text, index)
                or (declarations and any(text.startswith(other, index) for other in others))):
            break
        index = end = declaration_end(text, index, name)
        declarations += 1
    if not declarations:
        fail(f'{ADAPTERS} {name} anchor starts no declaration run')
    return start, end


def balanced_end(text, opening, name, label):
    # The supplied comment/string-aware balanced scanner, unchanged in behavior.
    depth = 0
    mode = 'code'
    index = opening
    while index < len(text):
        char = text[index]
        pair = text[index:index + 2]
        if mode == 'line':
            if char == '\n':
                mode = 'code'
        elif mode == 'block':
            if pair == '*/':
                mode = 'code'
                index += 1
        elif mode in ('"', "'"):
            if char == '\\':
                index += 1
            elif char == mode:
                mode = 'code'
        elif pair == '//':
            mode = 'line'
            index += 1
        elif pair == '/*':
            mode = 'block'
            index += 1
        elif char == "'" and digit_separator(text, index):
            pass
        elif char in ('"', "'"):
            if char == '"':
                refuse_raw_string(text, index, name, label)
            mode = char
        elif char == '{':
            depth += 1
        elif char == '}':
            depth -= 1
            if depth == 0:
                end = index + 1
                if text[end:end + 1] == '\r':
                    end += 1
                if text[end:end + 1] == '\n':
                    end += 1
                return end
        index += 1
    fail(f'{label} {name} definition is unterminated')


def function_span(text, name, first_line, label):
    definition = re.compile(r'[^\n;{}]*\b' + re.escape(name) +
                            r'\([^;{}]*\)(?:\s+(?:noexcept|const|override))*\s*\{')
    starts = [match.start() for match in re.finditer('(?m)^' + re.escape(first_line) + '$', text)]
    matches = [match for match in (definition.match(text, start) for start in starts) if match]
    if len(matches) != 1:
        fail(f'{label} has {len(matches)} definitions of {name} at its declared first line, not exactly one')
    start = matches[0].start()
    return start, balanced_end(text, text.index('{', start, matches[0].end()), name, label)


def native_closure(adapters_text):
    spans = {}
    for name, anchor in GLOBAL_SEGMENTS:
        spans[name] = global_span(adapters_text, name, anchor)
    for name, first_line in FUNCTION_SEGMENTS:
        spans[name] = function_span(adapters_text, name, first_line, ADAPTERS)
    ordered = sorted((start, end, name) for name, (start, end) in spans.items())
    for (_, end, first), (start, _, second) in zip(ordered, ordered[1:]):
        if start < end:
            fail(f'{ADAPTERS} segments {first} and {second} overlap')
    # Segment identity is this run's adapters.cpp text; build_manifest records each digest. The binding's
    # native_segments rows are provenance only.
    return {name: adapters_text[start:end] for name, (start, end) in spans.items()}


def assemble_native(segments):
    parts = []

    def append(name):
        parts.append('// Exact maintained segment: ' + name + '\n' + segments[name] + '\n')

    for name in ('pending_and_registry_globals', 'si_import_block', 'overlay_caller_data'):
        append(name)
    parts.append('namespace {\n')
    for name in NAMESPACE_GLOBALS:
        append(name)
    parts.append('}\n')
    append('thread_status_globals')
    parts.append('namespace {\n')
    for name, first_line in FUNCTION_SEGMENTS:
        if not first_line.startswith(EXTERN_C):
            append(name)
    parts.append('}\n')
    for name, first_line in FUNCTION_SEGMENTS:
        if first_line.startswith(EXTERN_C):
            append(name)
    native_text = ''.join(parts)
    for forbidden in FORBIDDEN_NATIVE_TEXT:
        if forbidden in native_text:
            fail(f'assembled native closure contains retired or production-only {forbidden}')
    return native_text


def build_manifest(pins, bodies, order, policy, segments, symbols, frames, chains, products, pressure):
    return {
        'schema': MANIFEST_SCHEMA,
        'claim': CLAIM,
        'inputs': {label: pins[label] for label in sorted(pins)},
        'selected_link_receipt': {
            'name': RECEIPT_NAME,
            'sha256': pins[RECEIPT_NAME],
            'scope': 'MODEL_UNQUALIFIED',
            'use': 'authenticated input provenance only; grants no native, operation, build, runtime or player acceptance',
        },
        'historical_original_identity_record_sha256': HISTORICAL_RECORD_SHA256,
        'phase2a_original_identity': {
            'subject': PHASE2A_ORIGINAL,
            'basis': ('not in the historical record; measured at O11 phase-2a staging from the root-pinned whole-unit '
                      'funcs_13.c with the canonical extract and the body hash convention, and bound here'),
        },
        'g5_original_identity': {
            'subjects': list(G5_ORIGINALS),
            'basis': ('not in the historical record; measured at the G5+CTX FREE boundary (branch U13 probe, and the '
                      'frames read for the bulk and forced callers) from the root-pinned whole-unit funcs_13.c with the '
                      'canonical extract and the body hash convention, and bound here'),
        },
        'o11_interposition': {
            'import_remap': {PUBLISH_SERVICE: PUBLISH_RECORDER},
            'import_remap_scope': f'defined by {RUNNER} immediately around its one include of {FUNCTIONS_OUTPUT}',
            'recorder': ('mode 0 forwards the same RDRAM/context to the native ' + PUBLISH_SERVICE + ' and is the path '
                         'of every case; modes 1-3 are deliberate fault injection at this declared import boundary '
                         '(no forward; s0 changed after the forward and at the ready return; a2 + 0x10), not failures '
                         'of the compiled policy'),
            'ready_definition_rename': {READY_SERVICE: READY_DEFINITION},
            'ready_return_wrapper': ('the native reentry calls ' + READY_SERVICE + ', a zero-frame runner wrapper that '
                                     'forwards the same RDRAM/context to the compiled policy; mode 2 re-applies the '
                                     'changed s0 at its return, so a compiled save/restore of s0 cannot repair it'),
            'host_wrapper_guest_frame_bytes': 0,
        },
        'body_hash_convention': BODY_HASH_CONVENTION,
        'native_segment_hash_convention': NATIVE_HASH_CONVENTION,
        'private_policy': {'emitted_name': policy, 'elf_symbol': POLICY_SYMBOL,
                           'derivation': "elf_symbol + '_%08X' % (same-run boot.elf address - 0x80801000)"},
        'subjects': {name: {'source': original_unit(name) if name in ORIGINAL_IDENTITY else 'boot.c',
                            'sha256': text_sha256(bodies[name]), 'bytes': text_bytes(bodies[name])}
                     for name in order},
        'native_segments': {name: {'sha256': text_sha256(text), 'bytes': text_bytes(text)}
                            for name, text in segments.items()},
        'selected_symbols': symbols,
        'frames_bytes': frames,
        'bounded_case_chains_bytes': chains,
        'fixture_stack_bytes': FIXTURE_STACK_BYTES,
        'chain_guard': 'max(chain) + 16 <= fixture_stack_bytes',
        'subject_groups': {'load_operation': len(bodies), 'pressure_prefix': PRESSURE_SUBJECT_COUNT,
                           'distinct_union': len(bodies) + PRESSURE_SUBJECT_COUNT,
                           'private_closure': [n for n in order if n not in ORIGINAL_IDENTITY
                                               and n not in SELECTED_PUBLIC and n != policy]},
        'pressure_subjects': {name: {'source': PRESSURE_IDENTITY[name]['unit'],
                                     'sha256': text_sha256(pressure['bodies'][name]),
                                     'bytes': text_bytes(pressure['bodies'][name]),
                                     'call_hook_sequence': list(PRESSURE_IDENTITY[name]['sequence'])}
                              for name in PRESSURE_SUBJECTS},
        'pressure_identity_basis': ('canonical body SHA256, frames and ordered direct-call/hook sequences equal the '
                                    'original O12 measurements or the source-88 C0A0 receipt; units are separately bound'),
        'pressure_provenance': {'identities': dict(PRESSURE_PROVENANCE),
                                'use': ('provenance only: original ELF machine bodies are neither read nor executed '
                                        'here, and original machine, canonical emitted and whole-unit hashes are never '
                                        'compared with one another')},
        'pressure_interposition': {
            'definition_aliases': dict(PRESSURE_DEFINITION_ALIASES),
            'alias_scope': f'a #define/#undef pair around only that body in {PRESSURE_OUTPUT}, which names itself '
                           'only at its definition',
            'hook_remap': {HOOK_SERVICE: HOOK_RECORDER},
            'hook_remap_scope': f'defined by {RUNNER} immediately around its one include of {PRESSURE_OUTPUT}',
            'runner_wrappers': {
                'func_8001C0A0': 'forwards the actual caller context only in the named P4 selector; otherwise stops',
                'func_8001BD30': 'forwards unchanged; counts arguments and results only during actual C0A0',
                'has_free_block_after': 'records the r2 returned by o12_actual_has_free_block_after; no scripted result',
                'heap_free': ('pressure-active branch checks the removed list/provider frontier and forwards the same '
                              'RDRAM/context to o12_actual_heap_free; the load-script and old branches are unchanged'),
                HOOK_RECORDER: 'records the reached PC and forwards directly to the native ' + HOOK_SERVICE,
            },
            'host_wrapper_guest_frame_bytes': 0,
        },
        'pressure_service_boundaries': {
            'func_800A9F30': ('existing count-and-return getter service; the original getter and func_8001BDAC read '
                              'heap/free links only and are not executed here'),
            'ovl_reset_syscalls': 'existing declared reset service',
            PRESSURE_SELECTED_CALLEE: 'actual retained original AGE subject of the load group (raw funcs_13.c, branch U13)',
            'fail_on_use': list(PRESSURE_FAIL_ON_USE),
        },
        'pressure_frames_bytes': pressure['frames'],
        'pressure_case_chains_bytes': pressure['chains'],
        'pressure_entry_home_bytes': PRESSURE_ENTRY_HOME_BYTES,
        'pressure_chain_guard': 'max(pressure chain) + 16 <= fixture_stack_bytes',
        'products': {name: sha256(products[name]) for name in PRODUCTS[:-1]},
        'limits': LIMITS,
    }


def assemble_products(contents, bindings):
    pins = {label: sha256(data) for label, data in contents.items()}
    # One read of each input: the same child buffer is parent-authenticated (selected) before both parses below.
    link_identity = check_link_identity(contents[RECEIPT_NAME], contents[IDENTITY_HELPER], bindings,
                                        contents.get(PARENT_NAME))
    check_receipt(contents[RECEIPT_NAME], pins)
    check_runner_include(decode_source(contents[RUNNER], RUNNER))
    extract = load_canonical_extractor(contents[CANONICAL_EXTRACTOR])
    generated_text = decode_source(contents['boot.c'], 'boot.c')
    raw_texts = {unit: decode_source(contents[unit], unit) for unit in LOAD_UNITS}
    elf = parse_elf(contents['boot.elf'])
    policy, privates, private_frames, calls, located = private_closure(contents[RECEIPT_NAME], elf)
    detect_policy(generated_text, policy)
    # GR1: the ready policy may call G statics (the producer holds its whole subtree to local calls and its one direct
    # publication); its own frame F and rooted depth D are measured below and published separately.
    extras = tuple(name for name in closure_order(SELECTED_PUBLIC, calls, privates) if name != policy)
    if set(extras) | {policy} != set(privates):
        fail(f'G statics {sorted(set(privates) - set(extras) - {policy})} are not reached from {list(SELECTED_PUBLIC)}')
    bodies = extract_subjects(extract, generated_text, raw_texts, policy, extras, privates, calls)
    check_body_forms(bodies)
    check_private_frames(bodies, private_frames)
    check_policy_order(bodies, policy, privates)
    frames = original_frames(bodies)
    body_equal = selected_body_provenance(bodies, policy, bindings['selected_subjects'])
    symbols = selected_symbol_facts(elf, bindings['selected_subjects'], located[policy])
    for symbol in SELECTED_SYMBOLS:
        symbols[symbol]['body_equal'] = body_equal[symbol]
    symbols[POLICY_SYMBOL]['bound_emitted_name'] = bindings['private_policy']['emitted_name']
    for symbol, fact in symbols.items():
        frames[policy if symbol == POLICY_SYMBOL else symbol] = fact['frame_bytes']
    frames.update({name: private_frames[name] for name in extras})
    # GR1: F, the ready policy's own one-adjustment machine frame, is also its generated body's one r29 adjustment; D is
    # the deepest simultaneous ready-plus-static frame sum over the object's direct local calls (the extras' frames above).
    check_private_frames(bodies, {READY: frames[READY]})
    ready_depth = rooted(READY, frames, calls)
    chains = case_chains(frames, calls)
    check_chains(chains)
    check_layout_selected(decode_source(contents[LAYOUT_OUTPUT], LAYOUT_OUTPUT))
    segments = native_closure(decode_source(contents[ADAPTERS], ADAPTERS))
    # The private closure callee first, then the private policy before its ovl_unload veneer: each G body is defined
    # before its first caller in the one included output.
    order = extras + (policy,) + tuple(name for name in bodies if name != policy and name not in extras)
    check_pressure_services()
    pressure_texts = {unit: decode_source(contents[unit], unit) for unit in PRESSURE_UNITS}
    pressure_bodies = extract_pressure_subjects(extract, pressure_texts)
    check_subject_union(bodies, pressure_bodies, len(extras))
    check_pressure_forms(pressure_bodies)
    pressure_frames = check_pressure_identity(pressure_bodies, bindings['pressure_subjects'])
    pressure_chains = pressure_case_chains(frames, pressure_frames, calls)
    check_pressure_chains(pressure_chains)
    if pressure_chains['p4_direct_c0a0'] != bindings['pressure_chains_bytes']['p4_direct_c0a0']:
        fail('P4 direct stack chain differs from the bound case')
    pressure = {'bodies': pressure_bodies, 'frames': pressure_frames, 'chains': pressure_chains}
    products = {
        LAYOUT_OUTPUT: contents[LAYOUT_OUTPUT],
        FUNCTIONS_OUTPUT: (READY_FRAME_FACT % (frames[READY], ready_depth) +
                           '\n'.join(bodies[name] for name in order)).encode('utf-8'),
        NATIVE_OUTPUT: assemble_native(segments).encode('utf-8'),
        PRESSURE_OUTPUT: assemble_pressure(pressure_bodies).encode('utf-8'),
    }
    manifest = build_manifest(pins, bodies, order, policy, segments, symbols, frames, chains, products, pressure)
    # The actual envelope digest (selected_link_receipt.sha256) stays provenance only; the admitted identity is beside it.
    manifest['selected_link_receipt'].update(identity_kind=LINK_IDENTITY_KIND, identity=link_identity)
    manifest['ready_window_bytes'] = {'external_home': OUTGOING_HOME_BYTES, 'frame': frames[READY], 'depth': ready_depth}
    products[MANIFEST_OUTPUT] = (json.dumps(manifest, indent=2) + '\n').encode('utf-8')
    return products


def prepare_output_directory(output):
    if not os.path.lexists(output):
        try:
            output.mkdir(parents=True)
        except OSError as error:
            fail(f'cannot create fixture output {output}: {error}')
    info = os.lstat(output)
    if is_link_like(info) or not stat.S_ISDIR(info.st_mode):
        fail(f'fixture output {output} is not a plain directory')
    if resolve(output, 'fixture output', strict=True) != output:
        fail(f'fixture output {output} no longer resolves to itself')


def admit_product(output, name, input_files):
    destination = output / name
    if not os.path.lexists(destination):
        return destination
    info = os.lstat(destination)
    if is_link_like(info) or not stat.S_ISREG(info.st_mode):
        fail(f'existing fixture product {destination} is not a plain regular file')
    if resolve(destination, 'fixture product', strict=True) != destination:
        fail(f'existing fixture product {destination} aliases another path')
    for path in input_files:
        if os.path.samefile(destination, path):
            fail(f'existing fixture product {destination} is the same file as input {path}')
    return destination


def reject_product_peer_aliases(destinations):
    # Two existing declared products must not share one file identity, for example as hard links to each other.
    existing = [destinations[name] for name in PRODUCTS if os.path.lexists(destinations[name])]
    for index, first in enumerate(existing):
        for second in existing[index + 1:]:
            if os.path.samefile(first, second):
                fail(f'existing fixture products {first} and {second} are the same file')


def write_products(output, products, input_files):
    prepare_output_directory(output)
    destinations = {name: admit_product(output, name, input_files) for name in PRODUCTS}
    # Before any temporary creation, manifest invalidation or replacement.
    reject_product_peer_aliases(destinations)
    temporaries = {}
    try:
        for name in PRODUCTS:
            descriptor, path = tempfile.mkstemp(prefix='.' + name + '.', suffix='.tmp', dir=output)
            temporaries[name] = Path(path)
            with os.fdopen(descriptor, 'wb') as handle:
                handle.write(products[name])
                handle.flush()
                os.fsync(handle.fileno())
            if temporaries[name].resolve(strict=True).parent != output:
                fail(f'temporary {temporaries[name]} is not inside the fixture output')
        if os.path.lexists(destinations[MANIFEST_OUTPUT]):
            destinations[MANIFEST_OUTPUT].unlink()
        for name in PRODUCTS:
            os.replace(temporaries[name], destinations[name])
            del temporaries[name]
    except OSError as error:
        fail(f'writing fixture products into {output} failed: {error}')
    finally:
        for temporary in temporaries.values():
            try:
                temporary.unlink()
            except FileNotFoundError:
                pass


def run(arguments):
    explicit_pins = {'boot.c': require_digest(arguments.source_sha256, '--source-sha256'),
                     'boot.bin': require_digest(arguments.image_sha256, '--image-sha256'),
                     'boot.elf': require_digest(arguments.elf_sha256, '--elf-sha256')}
    supplied = arguments.artifact_sha256 or []
    expected_names = [name for name in ARTIFACTS if name not in explicit_pins]
    if sorted(name for name, _ in supplied) != sorted(expected_names):
        fail('--artifact-sha256 must name exactly ' + ', '.join(expected_names) + ' once each')
    for name, digest in supplied:
        explicit_pins[name] = require_digest(digest, f'--artifact-sha256 {name}')
    bindings_pin = require_digest(arguments.bindings_sha256, '--bindings-sha256')
    # Selected mode is exactly the presence of the caller's same-run parent digest; absent, the standalone binding rules.
    parent_pin = (None if arguments.selected_parent_sha256 is None
                  else require_digest(arguments.selected_parent_sha256, '--selected-parent-sha256'))
    roots = admit_roots(arguments)
    bindings_path = admit_input_file(arguments.bindings, 'root binding')
    bindings_data = read_pinned(bindings_path, bindings_pin, 'root binding')
    bindings = validate_bindings(parse_json(bindings_data, 'root binding'), explicit_pins)
    inputs = locate_inputs(arguments, roots, bindings, explicit_pins, parent_pin)
    inputs['root_binding'] = (bindings_path, bindings_pin)
    input_files = [path for path, _ in inputs.values()]
    reject_output_overlap(roots, input_files)
    check_this_extractor(inputs[THIS_EXTRACTOR][0])
    contents = {label: read_unpinned(path, label) if pin is None else read_pinned(path, pin, label)
                for label, (path, pin) in inputs.items()}
    products = assemble_products(contents, bindings)
    write_products(roots.output, products, input_files)


def parse_arguments(argv):
    parser = argparse.ArgumentParser(allow_abbrev=False,
                                     description='Assemble the pinned overlay-callers operation fixture input.')
    parser.add_argument('--source-root', required=True, help='selected source root (CMAKE_SOURCE_DIR)')
    parser.add_argument('--build-root', required=True, help='selected build root (CMAKE_BINARY_DIR)')
    parser.add_argument('--runtime-root', required=True, help='N64ModernRuntime root (RUNTIME_ROOT)')
    parser.add_argument('--recomp-include', required=True, help='directory of the runtime recomp.h')
    parser.add_argument('--source-sha256', required=True)
    parser.add_argument('--image-sha256', required=True)
    parser.add_argument('--elf-sha256', required=True)
    parser.add_argument('--bindings-sha256', required=True)
    parser.add_argument('--artifact-sha256', nargs=2, action='append', metavar=('NAME', 'SHA256'),
                        help='same-run selected-ensure digest of one whole-byte artifact (layout header, raw units)')
    parser.add_argument('--layout', required=True, help='selected overlay_callers_selection_layout.h')
    parser.add_argument('--receipt', required=True, help='selected final MODEL_UNQUALIFIED_LINK.json')
    parser.add_argument('--selected-parent-sha256', default=None,
                        help='same-run selected-ensure digest of the parent receipt.json beside boot.c (selected mode)')
    parser.add_argument('--raw-source', required=True, help='selected raw funcs_13.c')
    parser.add_argument('--raw-source-next', required=True, help='selected raw funcs_14.c (load overflow unit)')
    parser.add_argument('--pressure-funcs-6', required=True, help='selected raw funcs_6.c (pressure unit)')
    parser.add_argument('--pressure-funcs-7', required=True, help='selected raw funcs_7.c (pressure unit)')
    parser.add_argument('--pressure-funcs-8', required=True, help='selected raw funcs_8.c (P4 provider unit)')
    parser.add_argument('--pressure-funcs-125', required=True, help='selected raw funcs_125.c (pressure unit)')
    parser.add_argument('source', help='selected boot.c')
    parser.add_argument('image', help='selected boot.bin')
    parser.add_argument('elf', help='selected boot.elf')
    parser.add_argument('bindings', help='root-bound tests/overlay_callers_operation_bindings.json')
    parser.add_argument('output', help='<build root>/baseline/fixtures/overlay-callers-operation')
    return parser.parse_args(argv)


def main(argv=None):
    arguments = parse_arguments(argv)
    try:
        run(arguments)
    except Refusal as error:
        print(f'extract_overlay_callers_operation: refused: {error}', file=sys.stderr)
        return 1
    print(f'extract_overlay_callers_operation: assembled {len(PRODUCTS)} fixture input products; {CLAIM}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
