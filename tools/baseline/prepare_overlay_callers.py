"""G known overlay callers (BK only): the one owned overlay_patches unit and its finite build checks.

patches/overlay_patches.c and patches/overlay_patches.h (reviewed G21 bytes less the B9-retired guest ovl_load and the
G5+CTX-retired call context, its helper and three caller replacements), installed unchanged, define the two complete
replacements defragment_overlays and the ovl_unload o32 entry veneer (file-scope assembly) in .recomp_force_patch. The
original ovl_load and the three RESTORED_ORIGINALS run again: this unit never defines or emits them, and the raw hook
refusal keeps covering the restored three. .text (L2-B-text) holds the source-local used/noinline policy
tooie_overlay_unload_policy, which only the veneer calls, the exported O11 ready policy
tooie_overlay_fresh_normal_ready, which only the native stub reentry calls (no unit code calls it), and every other
measured source static, each reached from a G root over direct local calls (_served). The unit defines no
data. The source has no conditional definitions. Its compile and link owner
(prepare_camera_bridge.prepare_image) selects the unit only in the BK pipeline.

compile_owner compiles that unit once through its guest_build_inputs row and checks the object. linked checks the
link. G's two replacements follow E's two in the one shared force section (C4, D16, E2, G2) in their measured object
order, and an explicit following tail (the model's one) follows them. G's helpers are .text symbols (L2-B-text), so G
appends no section and its component ends at E's tail. Without a following tail G owns the final all-allocated-sections
proof; otherwise the following owner does.

Every name, size, frame, order and address is measured from the actual object, link and codegen outputs. The codegen
name of the local policy is its source name suffixed with its linked address minus ORIGIN. Nothing is carried over
from an earlier image, and no prefix equality with one is asserted.

The five native services (move check/complete, unload check/prefree, O11 fresh normal publication) are typed SHN_ABS
imports bound only by
render_bridge.ld; the unload pair takes the UNLOAD_IMPORT_SLOTS_02 slots. The native owner declares and defines them;
this module implements, stubs and provides none and records only their selected source counts and provenance. Original
functions and data, including heap_free, ovl_reset_syscalls and the root-qualified cursor alias D_80117C68, stay
external reference identities. The original ovl_load (B9) and its services are not referenced by this unit at all; the
original load's rom_read_word stays the existing native ROM-PIO provider that prepare_camera_bridge restores
(BASELINE_ROM_PIO_BRIDGE); this module provides no body or slot for it.

These checks are not image qualification. The selected image stays behind the model owner's MODEL_UNQUALIFIED gate
until root binds reviewed pins; IMAGE_SHA256 below is G4 history, never an admission pin for this source.
"""
import re

import toml
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

import guest_build_inputs
import prepare_render_bridge as accepted

sha = accepted.sha

UNIT = guest_build_inputs.OVERLAY_PATCHES_UNIT
ORIGIN = 0x80801000
CEILING = 0x81000000
FORCE_SECTION = '.recomp_force_patch'
# L2-B-text: G's two helpers are symbols in the one shared ordinary .text output (with the Trot and FPS helpers);
# prepare_camera_bridge.text_linked measures that section. G appends no section after the force replacements.
HELPERS = '.text'
LAYOUT_VERSION = 3
# G's segment of the one shared force section is measured (its position from the link, its order from the object).
# B9 retired the guest ovl_load, and G5+CTX the three restored caller replacements, from this segment.

# Historical whole-image digest of the G4 (G02) C+D+E+G route. The G11/G21 sources no longer build that image, so it is
# never a prefix or an admission pin for this code; the selected image is gated by the model owner's MODEL_UNQUALIFIED
# candidate until root binds reviewed pins. It is never a hash computed from the image being checked.
UNQUALIFIED = 'OVERLAY_CALLERS_UNQUALIFIED'
IMAGE_SHA256 = '08197742d1771414efc1602f8b5a000b8b2264be43230d9c913ae6e1d29f6945'

# Maintained authored guest inputs: source authority. Their bytes are recorded (the compile row's declared input hashes,
# the image receipt inputs and the selected ensure manifest), never pinned here. The direct A7 public headers the source
# includes stay pinned below (BUILD_REFERENCE_FACTS_SOL_01; also bound by the header view manifest).
AUTHORED_INPUTS = ('patches/overlay_patches.c', 'patches/overlay_patches.h')
PUBLIC_INPUTS = (
    ('include/types.h', 'df5fc75c5cc9dd6266076e6793e2fac84598919e95812a7124374fcd5a75d0dc'),
    ('include/overlays.h', '05c1c7d4949fc7decf82d37872093b835addcda327cc0f061e2b7eb7104dd35f'),
    ('include/memory.h', '0035c5598a129f62b6febd6013f357b4b2c5f268d246d452904be71ec436c58d'),
    ('lib/ultralib/include/ultra64.h', '334dac734e99fcd8b227322092501397cfcdfb89af3529de6f81953b8feff65d'),
)

REPLACEMENTS = list(guest_build_inputs.UNITS[UNIT].force_definitions)
# The original unload identity, now the same-image o32 entry veneer in the force section, and the one source-local
# policy in the helper section that only the veneer calls.
UNLOAD = 'ovl_unload'
# The original load identity. B9 retired its guest replacement: the original body runs again, called by the original
# syscall handler. The unit never defines, emits, references or calls it (checked on the object, link and codegen).
LOAD = 'ovl_load'
POLICY = 'tooie_overlay_unload_policy'
# O11 (O11-boundary/DESIGN.md): the exported ready policy, for normal and (O11 phase 2c) alternate loads alike. Its only
# caller is native (adapters.cpp run_fresh_normal_ready, by its global name). Its only nonlocal call is its own one direct
# publication import; besides that it and the source statics it reaches make only authenticated direct local calls (GR1).
READY = 'tooie_overlay_fresh_normal_ready'
# The source veneer's nine words (overlay_patches.c): move a2,sp; addiu sp,sp,-24; sw ra,20(sp); jal policy; nop;
# lw ra,20(sp); addiu sp,sp,24; jr ra; nop. None marks the move (or/addu form) and the jal, both checked separately.
VENEER_BYTES = 36
VENEER_CALL = 12
VENEER_WORDS = (None, 0x27BDFFE8, 0xAFBF0014, None, 0x00000000, 0x8FBF0014, 0x27BD0018, 0x03E00008, 0x00000000)
# G5+CTX S3: defragment_overlays passes mode 0 to its one ovl_unload call. A finite object-shape check only: $a1 is
# zeroed (or/addu $a1,$zero,$zero or addiu $a1,$zero,0) in the jal's own delay slot, or as the last $a1 write of the
# straight-line run reaching the jal (_defrag_unload_mode_zero). Any other shape stops for root review; no fallback.
A1_ZERO_WORDS = (0x00002825, 0x00002821, 0x24050000)

# Original core data the source declares extern, each bound once to its root-qualified absolute address: loaded count,
# loaded list, defrag busy flag and the defrag cursor. D_80117C68 is the integration alias of the original signed32
# function-local cursor (.data+8, four bytes, initial 0). None is ever copied into patch data.
DATA = ('D_80117C60', 'D_80126738', 'D_80126CBC', 'D_80117C68')

# Maintained selected.syms reference rows (BUILD_REFERENCE_FACTS_SOL_01): reference identity only, not original-ELF
# or executable target proof. name -> (section index, vram, bytes).
REFERENCE_SYMS = 'config/selected.syms.toml'
REFERENCE_SECTIONS = {1: ('.core1', 0x01E29B60, 0x80012030, 201552), 2: ('.core2', 0x01E5AEB0, 0x800815C0, 676208)}
REFERENCE_FUNCTIONS = {
    'defrag': (1, 0x8001BAFC, 92),
    'is_prev_free': (1, 0x8001BB58, 68),
    'ovl_unload': (2, 0x800819E4, 172),
    'defragment_overlays': (2, 0x80081BEC, 316),
    'ovl_shift': (2, 0x80082494, 164),
    # The private policy's allocator free and reset hasm (UNLOAD_BUILD_REFERENCE_FACTS_SOL_01).
    'heap_free': (1, 0x8001B084, 68),
    'ovl_reset_syscalls': (2, 0x80082428, 108),
}
# Original functions the replacements and the private policy call: defrag, is_prev_free, shift, the allocator free and
# the reset hasm (5). ovl_unload keeps its ordinary selected reference row for its original identity, but its body is
# now the same-image force veneer, never an external call. The original ovl_load (B9) and the three G5+CTX restored
# originals have no row here: the unit neither replaces nor calls them.
ORIGINAL_CALLS = tuple(name for name in REFERENCE_FUNCTIONS if name not in REPLACEMENTS)
# Original wrapper routes left in place (one-call bulk wrapper, ALT unload wrapper); neither is emitted here.
ORIGINAL_WRAPPERS = ('func_80081724', 'func_80081E30')
# G5+CTX: the AGE, bulk and forced callers run as raw originals again and reach the ovl_unload veneer. They are never
# replaced, emitted or defined here; prepare_camera_bridge keeps them under its raw omitted/ignored, native
# hook/instruction, presence/unchanged and ordinary-row refusals (S1).
RESTORED_ORIGINALS = ('func_8008160C', 'func_80081744', 'func_800819B4')
assert not set(RESTORED_ORIGINALS) & (set(REPLACEMENTS) | set(REFERENCE_FUNCTIONS) | set(ORIGINAL_WRAPPERS)), (
    'G5+CTX restored originals are disjoint from the replacements, reference rows and wrappers', RESTORED_ORIGINALS)

# The whole named SHN_ABS ledger of render_bridge.ld, read from the script itself: across render_bridge.ld and heap.ld
# each name has one slot and each slot one name (guest_build_inputs.ledger_slots). The link must define exactly these.
SLOTS = guest_build_inputs.source_ledger_slots()
# Typed native imports bound only by render_bridge.ld: (name, ledger slot, call sites, o32 argument words). The move
# check consumes a0 and the move completion a0-a3; the unload check consumes a0 header and a1 mode and the unload
# prefree a0 header (overlay_patches.h, UNLOAD_IMPORT_SLOTS_02). None returns a payload. Each slot comes from SLOTS.
NATIVE_IMPORTS = tuple((name, SLOTS[name], sites, words) for name, sites, words in (
    ('tooie_overlay_move_check_recomp', 1, 1),
    ('tooie_overlay_move_complete_recomp', 1, 4),
    ('tooie_overlay_unload_check_recomp', 1, 2),
    ('tooie_overlay_unload_prefree_recomp', 1, 1),
    ('tooie_overlay_publish_recomp', 1, 3)))
LEDGER_RANGE = (0x8F000000, 0x8F001000)
# The one source owner of each external call: the move pair from defragment_overlays; the unload pair, the reset hasm
# and the allocator free from the private policy. Each has exactly one call site, in that owner or in a source static
# that only that owner reaches (_served) (B9: the guest load and its heap_free call are gone).
CALL_OWNERS = {'tooie_overlay_move_check_recomp': 'defragment_overlays',
               'tooie_overlay_move_complete_recomp': 'defragment_overlays',
               'tooie_overlay_unload_check_recomp': POLICY,
               'ovl_reset_syscalls': POLICY,
               'tooie_overlay_unload_prefree_recomp': POLICY,
               'heap_free': POLICY,
               'tooie_overlay_publish_recomp': READY}
# The exact undefined closure: 5 original function targets, 4 original data words and 5 typed native imports.
assert (len(ORIGINAL_CALLS), len(DATA), len(NATIVE_IMPORTS)) == (5, 4, 5), 'G import closure is 14 names'
# Selected native service declarations, read for counts and provenance only: never pinned here and never a body. The
# native implementation is no guest input and is not read here: native compilation, link, registration and the
# provider stay root proof.
NATIVE_DECLARATIONS = ('src/game/adapters.h', 'patches/minimum-host/minimum_host_imports.h')

# Selected raw: the two inherited ovl_unload rows (entry refusal, prefree) that prepare_raw proves exactly and retires,
# and the G raw receipt fields recording that retirement.
RETIRED_UNLOAD_ROWS = ((0x800819E4, 'baseline_overlay_boundary_refusal(rdram, ctx, 0x800819E4);'),
                       (0x80081A74, 'baseline_alternate_before_free(rdram, ctx);'))
RAW_RECEIPT_KEYS = ('overlay_callers', 'overlay_replacements', 'bk_retired_defrag_hook_pcs',
                    'defrag_reference_inverse_pcs', 'bk_retired_unload_hook_pcs', 'unload_reference_inverse_pcs',
                    'overlay_retained_unload_hook_pcs')

RELOCATION_NAMES = {4: 'R_MIPS_26', 5: 'R_MIPS_HI16', 6: 'R_MIPS_LO16'}


def expected_imports():
    """The exact undefined-symbol closure of the object."""
    return set(DATA) | set(ORIGINAL_CALLS) | {name for name, _, _, _ in NATIVE_IMPORTS}


def _frame(elf, symbol):
    """Frame facts of one function; refuses an indirect call, a jump table (jr other than $ra) or GP use."""
    code = elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value'] + symbol['st_size']]
    assert symbol['st_size'] > 0 and symbol['st_size'] % 4 == 0 and len(code) == symbol['st_size'], symbol.name
    words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]
    assert not any(w >> 26 == 0 and w & 63 == 9 for w in words), ('G adds no indirect JALR', symbol.name)
    assert not any(w >> 26 == 0 and w & 63 == 8 and (w >> 21 & 31) != 31 for w in words), (
        'G has no jump table (only jr $ra)', symbol.name)
    assert not any((w >> 26 in (15, 32, 33, 35, 36, 37, 40, 41, 43, 49, 53, 57, 61)) and
                   ((w >> 16 & 31) == 28 if w >> 26 == 15 else (w >> 21 & 31) == 28) for w in words), (
        'G GP dependency', symbol.name)
    frame = max((0x10000 - (w & 0xFFFF) for w in words if w >> 16 == 0x27BD and w & 0x8000), default=0)
    saves_ra = any(w >> 26 == 43 and (w >> 21 & 31) == 29 and (w >> 16 & 31) == 31 for w in words)
    return dict(frame=frame, saves_ra=saves_ra, bytes=symbol['st_size'], calls=any(w >> 26 == 3 for w in words))


def _site(functions, section_index, offset):
    """The one object function whose byte range holds a relocation site."""
    owners = [s for s in functions
              if s['st_shndx'] == section_index and s['st_value'] <= offset < s['st_value'] + s['st_size']]
    assert len(owners) == 1, ('G relocation site lies in exactly one function', section_index, hex(offset),
                              [s.name for s in owners])
    return owners[0]


def _local_edge(applied, applied_index, item, target, functions, site):
    """Classify one relocation against a local or section symbol.

    Only a direct R_MIPS_26 is admitted: a J that stays inside its own function, the veneer's one JAL to the exact entry
    of the source-local policy, or a JAL from another G function (the ready policy among them, GR1) to the exact entry of
    another measured source static. The policy has no other caller and the veneer no other callee. Anything else stops
    with its facts for root review."""
    kind = RELOCATION_NAMES[item['r_info_type']]
    offset = item['r_offset']
    word = int.from_bytes(applied.data()[offset:offset + 4], 'big')
    assert kind == 'R_MIPS_26' and isinstance(target['st_shndx'], int), (
        'G local relocation is only a direct R_MIPS_26', site.name, target.name, kind)
    destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
    low = site['st_value']
    high = low + site['st_size']
    if word >> 26 == 2 and target['st_shndx'] == applied_index and low <= destination < high:
        return ('jump', site.name, site.name, offset - low)
    callees = [s for s in functions if s['st_shndx'] == target['st_shndx'] and s['st_value'] == destination]
    # GR1: the ready policy may call a source static like any other G root. Its whole reached subtree is then held to
    # local calls only, and the one publication stays READY's own direct call (_object_facts, generated); the operation
    # fixture measures its rooted depth separately from its own frame.
    assert (word >> 26 == 3 and len(callees) == 1 and callees[0]['st_info']['bind'] == 'STB_LOCAL'
            and (site.name == UNLOAD) == (callees[0].name == POLICY)), (
        'G local R_MIPS_26 is a same-function J, the veneer call of the private policy or a non-veneer call '
        'of another source static', site.name, [s.name for s in callees], hex(word))
    return ('call', site.name, callees[0].name, offset - low)


def _veneer_words(code):
    """The source-authenticated ovl_unload o32 entry veneer (overlay_patches.c): nine words, frame 24, RA at +20.

    Word 0 is move a2,sp (or/addu with zero) and word 3 the jal, whose target is checked through its relocation or
    link; every other word is fixed. A finite source-shape check, not a general MIPS verifier."""
    assert len(code) == VENEER_BYTES, ('G veneer bytes', len(code))
    words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, VENEER_BYTES, 4)]
    move = words[0]
    assert (move >> 26 == 0 and move & 63 in (0x21, 0x25) and (move >> 6 & 31) == 0 and (move >> 11 & 31) == 6
            and sorted(((move >> 21) & 31, (move >> 16) & 31)) == [0, 29]), (
        'G veneer captures the incoming SP in a2', hex(move))
    assert words[VENEER_CALL // 4] >> 26 == 3, ('G veneer calls with one jal', hex(words[VENEER_CALL // 4]))
    assert all(fixed is None or word == fixed for word, fixed in zip(words, VENEER_WORDS)), (
        'G veneer shape', [hex(word) for word in words])
    return words


def _object_relocations(elf, functions):
    """Relocations of the object's allocated code; refuses any other kind or section.

    Named targets are tallied by kind and, for direct calls, by calling function. Local and section targets are
    classified one by one (_local_edge)."""
    tally, call_sites, edges = {}, {}, []
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        applied = elf.get_section(section['sh_info'])
        if not applied['sh_flags'] & 2:
            continue  # non-allocated metadata, discarded by the link
        table = elf.get_section(section['sh_link'])
        for item in section.iter_relocations():
            target = table.get_symbol(item['r_info_sym'])
            kind = item['r_info_type']
            assert applied.name in (FORCE_SECTION, HELPERS) and kind in RELOCATION_NAMES, (
                'G relocation kind/section', applied.name, target.name, kind)
            site = _site(functions, section['sh_info'], item['r_offset'])
            if target['st_info']['type'] == 'STT_SECTION' or target['st_info']['bind'] == 'STB_LOCAL':
                edges.append(_local_edge(applied, section['sh_info'], item, target, functions, site))
                continue
            assert target.name, ('G relocation target is named', site.name, kind)
            row = tally.setdefault(target.name, {})
            row[RELOCATION_NAMES[kind]] = row.get(RELOCATION_NAMES[kind], 0) + 1
            if RELOCATION_NAMES[kind] == 'R_MIPS_26':
                owners = call_sites.setdefault(target.name, {})
                owners[site.name] = owners.get(site.name, 0) + 1
    return tally, call_sites, edges


def _defrag_unload_mode_zero(elf, functions):
    """G5+CTX S3 (A1_ZERO_WORDS): the one direct ovl_unload call of defragment_overlays passes mode 0. A finite
    object-shape check, not a general MIPS verifier. Either the jal's own (always executed) delay slot holds an
    A1_ZERO_WORDS form, or, with a delay slot that writes no $a1 and a jal that is no branch target, the last $a1 write
    of the straight-line run reaching the jal is an A1_ZERO_WORDS form with no transfer or branch/jump target between it
    and the jal, and it is not in the delay slot of a preceding transfer other than a non-likely conditional branch (a
    branch-likely's slot is nullified on the fall-through path; a call's callee may clobber $a1). Any other shape stops
    for root review; there is no fallback."""
    owner = next(s for s in functions if s.name == 'defragment_overlays')
    low, high = owner['st_value'], owner['st_value'] + owner['st_size']
    code = elf.get_section(owner['st_shndx']).data()[low:high]
    words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]
    sites, targets = [], set()
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection) or section['sh_info'] != owner['st_shndx']:
            continue
        table = elf.get_section(section['sh_link'])
        for item in section.iter_relocations():
            if not (RELOCATION_NAMES.get(item['r_info_type']) == 'R_MIPS_26' and low <= item['r_offset'] < high):
                continue
            target, word = table.get_symbol(item['r_info_sym']), words[(item['r_offset'] - low) // 4]
            if target.name == UNLOAD:
                sites.append(item['r_offset'] - low)
            elif word >> 26 == 2 and target['st_shndx'] == owner['st_shndx']:
                targets.add(target['st_value'] + ((word & 0x3FFFFFF) << 2) - low)
    assert len(sites) == 1, ('G5+CTX: defragment_overlays makes exactly one ovl_unload call', sites)

    def branches(word):
        # 16-bit-displacement branches: BEQ/BNE/BLEZ/BGTZ and their likely forms, REGIMM BLTZ/BGEZ(L)(AL), COPz BC.
        op = word >> 26
        return (op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and (word >> 16 & 31) in (0, 1, 2, 3, 16, 17, 18, 19))
                or (op in (16, 17, 18) and (word >> 21 & 31) == 8))

    def always_executes_delay(word):
        # A non-likely conditional branch: its delay slot runs on both paths, the fall-through one included.
        op = word >> 26
        return (op in (4, 5, 6, 7) or (op == 1 and (word >> 16 & 31) in (0, 1))
                or (op in (16, 17, 18) and (word >> 21 & 31) == 8 and not word >> 17 & 1))

    def writes_a1(word):
        op = word >> 26
        if op == 0:
            return (word >> 11 & 31) == 5
        if op in (8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 32, 33, 34, 35, 36, 37, 38, 39, 48, 52, 55, 56):
            return (word >> 16 & 31) == 5
        return op in (16, 17, 18) and (word >> 21 & 31) in (0, 1, 2) and (word >> 16 & 31) == 5

    def transfers(word):
        op = word >> 26
        return branches(word) or op in (1, 2, 3) or (op == 0 and word & 63 in (8, 9))

    for index, word in enumerate(words):
        if branches(word):
            displacement = word & 0xFFFF
            targets.add(4 * index + 4 + ((displacement - 0x10000 if displacement & 0x8000 else displacement) << 2))
    at = sites[0]
    delay = words[at // 4 + 1] if at // 4 + 1 < len(words) else None
    zero = at + 4 if delay in A1_ZERO_WORDS else None
    if zero is None and delay is not None and not writes_a1(delay) and at not in targets:
        for offset in range(at - 4, -4, -4):
            word = words[offset // 4]
            if offset + 4 in targets or transfers(word):
                break
            if writes_a1(word):
                # A writer in the delay slot of a preceding branch-likely, call or jump is not proved by this
                # straight-line form: refuse, never infer zero.
                before = words[offset // 4 - 1] if offset >= 4 else None
                proved = before is None or not transfers(before) or always_executes_delay(before)
                zero = offset if word in A1_ZERO_WORDS and proved else None
                break
    assert zero is not None, (
        'G5+CTX S3: defragment_overlays ovl_unload mode is not a finite a1-zero form; stop for root review',
        hex(at), None if delay is None else hex(delay))
    return dict(call_offset=at, mode=0, zero_offset=zero)


def _served(roots, edges):
    """Per G root (each global function and the private policy), the source statics it reaches over the object's direct
    local calls, callee first, never through the policy (the veneer's own callee). A call cycle refuses."""
    calls = {}
    for kind, site, callee, _ in edges:
        if kind == 'call' and callee != POLICY:
            calls.setdefault(site, []).append(callee)
    served = {}
    for root in roots:
        order, state = [], {}

        def visit(name, path):
            assert state.get(name) != 'open', ('G local call cycle', path + (name,))
            if name in state:
                return
            state[name] = 'open'
            for callee in calls.get(name, ()):
                visit(callee, path + (name,))
            state[name] = 'done'
            order.append(name)

        visit(root, ())
        served[root] = order[:-1]
    return served


def _object_facts(elf):
    unit = guest_build_inputs.UNITS[UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    binding = {s.name: s['st_info']['bind'] for s in functions}
    global_names = sorted(name for name, bind in binding.items() if bind == 'STB_GLOBAL')
    local_names = sorted(name for name, bind in binding.items() if bind == 'STB_LOCAL')
    assert len(binding) == len(functions) and set(binding.values()) <= {'STB_GLOBAL', 'STB_LOCAL'}, (
        'G functions are global or source-local statics', binding)
    # The three globals are the declared public names. The source statics are measured from this object (no declared
    # roster): the veneer's unload policy among them, every other one reached from a G root (_served below); the overlay
    # operation fixture extracts that private closure from this record.
    assert (global_names == sorted(unit.public_definitions) and unit.local_definitions is None
            and POLICY in local_names), (
        'G defines its three global functions and its measured source statics, the unload policy among them',
        global_names, local_names)
    assert (UNLOAD in REPLACEMENTS and LOAD not in REPLACEMENTS and not {POLICY, READY} & set(REPLACEMENTS)
            and not set(RESTORED_ORIGINALS) & set(binding)), (
        'G force membership: defragment_overlays and the ovl_unload veneer; never ovl_load (B9) or a G5+CTX restored '
        'original', REPLACEMENTS)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert (sorted(name for name in placed if placed[name] == FORCE_SECTION) == sorted(REPLACEMENTS)
            and sorted(name for name in placed if placed[name] == HELPERS) == sorted([READY] + local_names)
            and set(placed.values()) == {FORCE_SECTION, HELPERS}), ('G force/helper placement', placed)
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    expected = expected_imports()
    assert set(imports) == expected, ('G import closure', sorted(set(imports) ^ expected))
    data = [s for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
            and s['st_shndx'] != 'SHN_UNDEF']
    assert not data, ('G5+CTX: G defines no guest data object (the call context is retired)', [s.name for s in data])
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    required = {FORCE_SECTION, HELPERS}
    assert required <= set(sections) <= required | {'.reginfo', '.MIPS.abiflags'}, (
        'G allocated sections: no literal pool, data or BSS', sections)
    for name in (FORCE_SECTION, HELPERS):
        assert sections[name]['type'] == 'SHT_PROGBITS' and sections[name]['flags'] & 6 == 6, ('G code section', name)
    relocations, call_sites, edges = _object_relocations(elf, functions)
    assert set(relocations) <= expected | {UNLOAD}, ('G relocation targets', sorted(relocations))
    for name in DATA:
        assert relocations.get(name) and set(relocations[name]) <= {'R_MIPS_HI16', 'R_MIPS_LO16'}, (
            'G data reference is an absolute HI16/LO16 address', name, relocations.get(name))
    for name in ORIGINAL_CALLS + (UNLOAD,):
        assert relocations.get(name) and set(relocations[name]) == {'R_MIPS_26'}, (
            'G call is a direct R_MIPS_26 call', name, relocations.get(name))
    for name, _, sites, _ in NATIVE_IMPORTS:
        assert relocations.get(name) == {'R_MIPS_26': sites}, ('G absolute-import call sites', name, relocations.get(name))
    served = _served(global_names + [POLICY], edges)
    owners = {}
    for root, members in served.items():
        for name in (root, *members):
            owners.setdefault(name, set()).add(root)
    assert set(owners) - set(global_names) == set(local_names), (
        'G: every source static is the policy or is reached from a G root', sorted(set(local_names) - set(owners)))
    for name, owner in CALL_OWNERS.items():
        sites = call_sites.get(name, {})
        assert len(sites) == 1 and list(sites.values()) == [1] and owners.get(next(iter(sites))) == {owner}, (
            'G call has one site in its exact source owner or a static only that owner reaches', name, sites)
    assert LOAD not in relocations, ('G: no unit function references ovl_load', relocations.get(LOAD))
    assert READY not in relocations, ('G: no unit function references the native-only ready policy', relocations.get(READY))
    # GR1: across the ready policy and every source static it reaches, the only nonlocal call site is READY's own one
    # direct publication. A publication delegated to a reached static, or any other external call from that subtree (an
    # original, a native import or the same-image ovl_unload), refuses here; its local calls are the edges above.
    ready_tree = {READY, *served[READY]}
    outgoing = {name: {site: count for site, count in own.items() if site in ready_tree}
                for name, own in call_sites.items()}
    assert {name: own for name, own in outgoing.items() if own} == {'tooie_overlay_publish_recomp': {READY: 1}}, (
        'G: the ready policy and the statics it reaches make exactly READY\'s own one direct publication call',
        call_sites, sorted(ready_tree))
    assert call_sites.get(UNLOAD) == {'defragment_overlays': 1}, (
        'G5+CTX: defragment_overlays alone calls ovl_unload in this unit, once', call_sites.get(UNLOAD))
    defrag_unload = _defrag_unload_mode_zero(elf, functions)
    calls = [edge for edge in edges if edge[0] == 'call']
    assert [edge for edge in calls if edge[1] == UNLOAD or edge[2] == POLICY] == [('call', UNLOAD, POLICY, VENEER_CALL)], (
        'G: the veneer jal is its one call and the one direct call of the private policy', edges)
    frames = {s.name: _frame(elf, s) for s in functions}
    for name, frame in frames.items():
        # o32: a function that issues a JAL keeps its frame and restores $ra; a leaf source static needs neither.
        assert not frame['calls'] or (frame['frame'] > 0 and frame['saves_ra']), (
            'G calling function keeps its ordinary frame and $ra restoration', name, frame)
    veneer = next(s for s in functions if s.name == UNLOAD)
    code = elf.get_section(veneer['st_shndx']).data()[veneer['st_value']:veneer['st_value'] + veneer['st_size']]
    _veneer_words(code)
    assert frames[UNLOAD] == dict(frame=24, saves_ra=True, bytes=VENEER_BYTES, calls=True), (
        'G veneer keeps its source frame 24 with RA at +20', frames[UNLOAD])
    force_order = [s.name for s in sorted((s for s in functions if s.name in REPLACEMENTS), key=lambda s: s['st_value'])]
    helper_order = [s.name for s in sorted((s for s in functions if placed[s.name] == HELPERS),
                                           key=lambda s: s['st_value'])]
    return dict(definitions=global_names, locals=local_names, imports=imports, placement=placed,
                allocated_sections=sections, force_order=force_order, helper_order=helper_order, frames=frames,
                sizes={s.name: s['st_size'] for s in functions}, relocations=relocations, call_sites=call_sites,
                local_edges=[list(edge) for edge in edges], served=served,
                veneer=dict(symbol=UNLOAD, bytes=VENEER_BYTES, frame=24, ra_offset=20, call_offset=VENEER_CALL,
                            callee=POLICY),
                defrag_unload=defrag_unload)


def reference_rows(root):
    """The maintained selected.syms row of every original the unit calls or replaces: exactly one row each, in its
    supplied section, vram and size. Reference identity only; not original-ELF or executable target proof."""
    path = root / REFERENCE_SYMS
    sections = toml.loads(path.read_text())['section']
    rows = {}
    for name, (index, vram, size) in REFERENCE_FUNCTIONS.items():
        section_name, rom, section_vram, section_bytes = REFERENCE_SECTIONS[index]
        matches = [(sec, fn) for sec in sections for fn in sec.get('functions', []) if fn.get('name') == name]
        assert len(matches) == 1, ('G original reference row exactly once', name, len(matches))
        sec, fn = matches[0]
        assert ((sec.get('name'), sec.get('rom'), sec.get('vram'), sec.get('size'))
                == (section_name, rom, section_vram, section_bytes)
                and (fn.get('vram'), fn.get('size')) == (vram, size)), ('G original reference identity', name)
        rows[name] = dict(section=section_name, vram=hex(vram), bytes=size)
    return dict(path=REFERENCE_SYMS, sha256=sha(path), functions=rows,
                proof='maintained selected.syms reference identity only; not original-ELF or executable target proof')


def compile_owner(root, out, run, flags, win):
    """Produce and check the one overlay-caller object from its guest_build_inputs row.

    Uses the image's selected MIPS2 big-endian o32 flags and the unit's fixed transition C/D profile.
    guest_build_inputs.produce_compiles compiles the row only when its object and depfile are not the producer's
    current success; every input, profile, object, custody, reference and native-service check here runs on a hit as
    well as a miss. Records the compile argv, profile and declared input hashes alongside the object facts, original
    reference rows, native-service facts and the producer's compiled flag and actual dependencies."""
    # Both typed-import scripts under root agree, and root's selected script is the ledger SLOTS was read from.
    slots = guest_build_inputs.ledger_slots(root)
    if slots != SLOTS:
        raise guest_build_inputs.GuestInputError(
            f'render_bridge.ld under {root} differs from SLOTS: {sorted(set(slots.items()) ^ set(SLOTS.items()))}')
    assert not any(str(f).startswith(('-fomit-frame-pointer', '-fno-omit-frame-pointer', '-momit-leaf-frame-pointer',
                                      '-mno-omit-leaf-frame-pointer')) for f in flags), 'G keeps ordinary frame compilation'
    unit = guest_build_inputs.UNITS[UNIT]
    row = guest_build_inputs.compile_row(root, out, UNIT, flags, win, selection={})
    argv = [str(x) for x in row.argv]
    assert (all(flag in argv for flag in ('-EB', '-mips2', '-mabi=32') + unit.fixed_flags)
            and not any(flag in ('-DTOOIE_BK_PIPELINE=0', '-UTOOIE_BK_PIPELINE') for flag in argv)), (
        'G compile profile: selected MIPS2 big-endian o32 BK flags', argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    with row.object.open('rb') as stream:
        record = _object_facts(ELFFile(stream))
    inputs = row.input_hashes()
    view = root / guest_build_inputs.DEPS / guest_build_inputs.PATCH_HEADERS['directory']
    for path in AUTHORED_INPUTS:
        assert inputs.get(str(root / path)) == sha(root / path), ('G declared authored input custody (same run)', path)
    for path, digest in PUBLIC_INPUTS:
        assert inputs.get(str(view / path)) == digest, ('G declared A7 public header custody', path)
    record.update(sha256=sha(row.object), compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']],
                  profile=dict(fixed_flags=list(unit.fixed_flags), includes=[list(item) for item in unit.includes]),
                  original_references=reference_rows(root), native_services=native_services(root))
    return {UNIT: record}


def native_services(root):
    """Selected native service declarations of the five typed services: counts and provenance only.

    Each service has exactly one matching prototype in each declaration header. These headers are read, never pinned
    here; a declaration is never a body. The native implementation is no guest input and is not read: native
    compilation, link, registration and provider presence stay root proof."""
    services = {}
    for name, _, _, _ in NATIVE_IMPORTS:
        declarations = {}
        for path in NATIVE_DECLARATIONS:
            prototype = r'^void %s\(uint8_t\*,\s*recomp_context\*\);' % re.escape(name)
            count = len(re.findall(prototype, (root / path).read_text(), re.M))
            assert count == 1, ('G native service has exactly one matching prototype', path, name, count)
            declarations[path] = count
        services[name] = dict(declarations=declarations)
    return dict(services=services,
                sha256={path: sha(root / path) for path in NATIVE_DECLARATIONS},
                proof='selected native declaration counts and provenance only; the native implementation is no guest '
                      'input; native link and providers stay root proof')


def selection_cross_check(raw, callers):
    """The selected raw retirement and the connected G component agree; neither is admitted alone.

    The raw receipt retired both inherited defrag rows and exactly both inherited ovl_unload rows and retains none;
    the link holds both replacements (the raw rows of the original ovl_load and of the three G5+CTX restored originals
    stay ordinary; nothing is retired for them), the helpers (the native-only O11 ready policy and the measured source
    statics, the local unload policy among them) and all five typed native imports."""
    retired = [hex(pc) for pc, _ in RETIRED_UNLOAD_ROWS]
    facts = {key: raw.get(key) for key in RAW_RECEIPT_KEYS}
    assert (facts['overlay_callers'] is True and facts['overlay_replacements'] == list(REPLACEMENTS)
            and len(facts['bk_retired_defrag_hook_pcs'] or []) == 2
            and facts['bk_retired_unload_hook_pcs'] == retired and facts['unload_reference_inverse_pcs'] == retired
            and facts['overlay_retained_unload_hook_pcs'] == []), ('G raw retirement', facts)
    helpers = callers['helpers']
    assert (sorted(callers['force']) == sorted(REPLACEMENTS) and READY in helpers['names']
            and helpers['private_name'] in helpers['local_names']
            and sorted(helpers['local_names']) == sorted(name for name in helpers['names'] if name != READY)
            and sorted(callers['native_imports']) == sorted(name for name, _, _, _ in NATIVE_IMPORTS)), (
        'G connected image: two replacements, the ready policy, its measured statics (the local policy among them) and '
        'five native imports', callers['force'])
    return dict(raw=facts, force=list(callers['force']), helpers=list(helpers['names']))


def local_codegen_name(name, address):
    """N64Recomp's provider name of a source-local function: its source name suffixed with its ROM offset, the linked
    address minus the image ORIGIN, as for the model's private helpers. Derived from the link, never assumed."""
    assert ORIGIN <= address < CEILING, ('G local function inside the image', name, hex(address))
    return '%s_%08X' % (name, address - ORIGIN)


def force_order(record):
    """G's two replacements in their actual object order (the assembly veneer may precede the C body; this measured
    record, never the REPLACEMENTS tuple, is the order). They follow E's two in the shared force section, before any
    explicit following tail."""
    return list(record['force_order'])


def linked(elf, prior_end, record, shared_force, closes_image=False, *, owned):
    """G appended layout after E's own tail (prior_end).

    Order: the helper members (the ready policy and every measured source static, the local unload policy among them,
    in object order), which end G's own component. shared_force is the same-link attribution of the shared force section
    (prepare_camera_bridge.prepare_image): G's two (defragment_overlays and the ovl_unload veneer) are its own attributed
    members and span, in measured object order, wherever the link order places them. closes_image is the caller's
    selection fact that no later appended owner follows G; then G proves the whole image end."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = force_order(record)
    measured, span = list(shared_force['members'].get(UNIT, ())), shared_force['spans'].get(UNIT)
    assert sorted(force) == sorted(REPLACEMENTS) and measured == force and span, (
        'G replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    ranges = []
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] == force_index
                and symbol['st_size'] == record['sizes'][name]), ('G linked force replacement', name)
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
    assert ranges == sorted(ranges) and ranges[0][0] == span[0] and ranges[-1][1] <= span[0] + span[1], (
        'G replacements keep their object order inside their contribution span', ranges)
    # L2-B-text (retires G5 S7's placement contract): the helpers are symbols inside the shared executable .text output;
    # no address is derived from a neighbour. Membership, order, binding, size, alignment and containment follow.
    index = elf.get_section_index(HELPERS)
    assert index is not None, ('G linked section', HELPERS)
    section = elf.get_section(index)
    assert (section['sh_type'] == 'SHT_PROGBITS' and (section['sh_flags'] & 6) == 6 and section['sh_size'] > 0
            and section['sh_addr'] % 4 == 0), ('G helpers are in the executable .text output', HELPERS)
    # .text also holds other owners' members, possibly a static of one of G's names; G's are the functions attributed to
    # its own object contribution (owned: the same-link map), in object order: the ready policy global and every source
    # static (the unload policy among them) local, each static under its ROM-suffixed codegen name.
    members = sorted(owned[UNIT]['functions'], key=lambda s: s['st_value'])
    assert ([s.name for s in members] == record['helper_order']
            and all(s['st_info']['bind'] == ('STB_GLOBAL' if s.name == READY else 'STB_LOCAL')
                    and s['st_size'] == record['sizes'][s.name] for s in members)), (
        'G .text members are its object helpers in object order: the ready policy global, every source static local',
        [(s.name, s['st_info']['bind'], s['st_size']) for s in members])
    assert all(s['st_value'] % 4 == 0 and section['sh_addr'] <= s['st_value']
               and s['st_value'] + s['st_size'] <= section['sh_addr'] + section['sh_size'] for s in members), (
        'G helpers are word-aligned symbols inside .text', [(s.name, hex(s['st_value'])) for s in members])
    codegen = {}
    for symbol in members:
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
        codegen[symbol.name] = symbol.name if symbol.name == READY else local_codegen_name(symbol.name, symbol['st_value'])
    policy = next(s for s in members if s.name == POLICY)
    helpers = dict(names=[codegen[s.name] for s in members], source_names=[s.name for s in members],
                   local_names=[codegen[s.name] for s in members if s.name != READY], private_name=codegen[POLICY],
                   addresses={codegen[s.name]: hex(s['st_value']) for s in members})
    # The linked veneer keeps its source shape, and its one jal reaches the private policy entry.
    veneer = defined[UNLOAD]
    veneer_offset = veneer['st_value'] - force_section['sh_addr']
    words = _veneer_words(force_section.data()[veneer_offset:veneer_offset + veneer['st_size']])
    call_pc = veneer['st_value'] + VENEER_CALL
    reached = ((call_pc + 4) & 0xF0000000) | ((words[VENEER_CALL // 4] & 0x3FFFFFF) << 2)
    assert reached == policy['st_value'], ('G linked veneer jal reaches the private policy', hex(reached))
    # L2-B-text: G appends no section, so its component is empty and ends where E's does.
    end = prior_end
    assert end <= CEILING, 'G exceeds the reserved range'
    # When no later appended owner follows (closes_image), G closes the image: every allocated section ends at or before
    # its end. Otherwise G's end is only its own component end; the closing owner proves the final extent.
    if closes_image:
        for other in elf.iter_sections():
            if other['sh_flags'] & 2 and other['sh_size']:
                assert other['sh_addr'] + other['sh_size'] <= end, ('G closes the image', other.name)
    absolute = [s for s in table if s.name and s['st_shndx'] == 'SHN_ABS'
                and LEDGER_RANGE[0] <= s['st_value'] < LEDGER_RANGE[1]]
    slots = {s.name: s['st_value'] for s in absolute}
    assert len(slots) == len(absolute) and len(set(slots.values())) == len(slots), ('G native ledger collision', slots)
    assert slots == SLOTS, ('G linked SHN_ABS ledger is exactly the render_bridge.ld ledger',
                            sorted(set(slots.items()) ^ set(SLOTS.items())))
    for name, address, _, _ in NATIVE_IMPORTS:
        assert slots.get(name) == address, ('G native import is its exact SHN_ABS ledger slot', name, slots.get(name))
        assert not any(s.name == name and isinstance(s['st_shndx'], int) for s in table), (
            'no guest definition behind an absolute import', name)
    for name in ORIGINAL_CALLS + DATA + ORIGINAL_WRAPPERS + RESTORED_ORIGINALS + (LOAD,):
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'G original reference stays external; the guest image never defines ovl_load (B9) or a restored original', name)
    # Every external route of the object plus the same-image ovl_unload call, over both force ranges and both helper
    # ranges, equals the object's own relocation tally.
    routed = set(record['imports']) | {UNLOAD}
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
            if target.name in routed:
                kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
                row = tally.setdefault(target.name, {})
                row[kind] = row.get(kind, 0) + 1
    for name in sorted(routed):
        assert tally.get(name) == record['relocations'][name], (
            'G linked relocation route equals the object', name, tally.get(name), record['relocations'][name])
    return dict(force=force, force_total=len(shared_force['names']), closes_image=closes_image, helpers=helpers,
                veneer=dict(symbol=UNLOAD, address=hex(veneer['st_value']), bytes=veneer['st_size'],
                            frame=record['frames'][UNLOAD]['frame'], policy=hex(policy['st_value'])),
                frames=record['frames'], local_edges=record['local_edges'], served=record['served'],
                prior_end=prior_end, image_end=end,
                native_imports={name: dict(address=hex(address), sites=sites, argument_words=words)
                                for name, address, sites, words in NATIVE_IMPORTS},
                ledger={name: hex(value) for name, value in sorted(slots.items())},
                external=sorted(ORIGINAL_CALLS + DATA), relocations=tally)


def tables(callers, text, text_table):
    """L2-B-text: G's helpers are rows of the one authenticated shared .text table (prepare_camera_bridge text_table),
    each exactly once at its linked offset from the .text output, its source statics under their ROM-suffixed codegen
    names. G emits no table of its own. .text also holds other owners' locals: G filters to its own and never assumes
    they are the only ones."""
    part = callers['helpers']
    members = {row['name']: row for row in text_table['members']}
    assert text_table['section'] == HELPERS and text_table['index'] == text['index'], ('G helper table is .text', text_table['section'])
    for name in part['names']:
        row = members.get(name)
        assert row is not None and int(part['addresses'][name], 16) - text['ram'] == row['offset'], (
            'G helper is a .text table member at its linked offset', name, row)
    own = {name: source for name, source in text_table.get('local_names', {}).items() if name in part['local_names']}
    assert (own == {name: source for name, source in zip(part['names'], part['source_names'])
                    if name in part['local_names']} and own.get(part['private_name']) == POLICY), (
        'G: its source statics, the unload policy among them, are .text locals by their ROM-suffixed names', own)
    return dict(helpers=dict(section=HELPERS, names=list(part['names'])))


def _providers(text, name):
    return len(re.findall(r'^RECOMP_FUNC void %s\(' % re.escape(name), text, re.M))


def _body(text, name):
    assert _providers(text, name) == 1, ('G generated provider exactly once', name)
    # The pinned code generator ends a function with a column-zero '}' or ';}' (a final empty statement).
    match = re.search(r'^RECOMP_FUNC void %s\([^)]*\)\s*\{\n(.*?)^;?\}' % re.escape(name), text, re.M | re.S)
    assert match, ('G generated body', name)
    return match[1]


def _callers_of(by_caller, callee):
    """Generated call sites of one callee, by calling G function."""
    return {name: own[callee] for name, own in by_caller.items() if callee in own}


def generated(out, text, callers):
    """Generated call routes of the G functions.

    The two force bodies and every helper each have exactly one provider. defragment_overlays is the only caller of
    ovl_unload in this unit, ovl_unload is the only caller of the private policy, and the policy with the statics it
    serves calls the unload check, reset, prefree and free exactly once each. Each external call has one generated site,
    in its source owner or a static only that owner reaches (callers['served'], measured on the object). No G function
    calls ovl_load and no ovl_load provider is emitted: the original load (B9) stays the raw original. Every absolute import
    keeps its exact sites and has no provider; the original calls stay external and no original wrapper, load, reset,
    allocator, ROM, decoder, CRC or BSS body is copied."""
    funcs = (out / 'funcs.h').read_text()
    overlay = (out / 'recomp_overlays.inl').read_text()
    helpers = callers['helpers']
    policy = helpers['private_name']
    codegen = dict(zip(helpers['source_names'], helpers['names']))
    statics = set(helpers['local_names'])
    owners = {}
    for root, members in callers['served'].items():
        for name in (root, *members):
            owners.setdefault(codegen.get(name, name), set()).add(policy if root == POLICY else root)
    calls, by_caller = {}, {}
    for name in callers['force'] + helpers['names']:
        own = by_caller.setdefault(name, {})
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', _body(text, name)):
            calls[callee] = calls.get(callee, 0) + 1
            own[callee] = own.get(callee, 0) + 1
    for name, _, sites, _ in NATIVE_IMPORTS:
        assert calls.get(name, 0) == sites, ('G generated absolute-import call sites', name, calls.get(name, 0))
        assert _providers(text, name) == 0 and name not in funcs and name not in overlay, (
            'no generated provider behind an absolute import', name)
    for name, owner in CALL_OWNERS.items():
        expected_owner = policy if owner == POLICY else owner
        sites = _callers_of(by_caller, name)
        assert len(sites) == 1 and list(sites.values()) == [1] and owners.get(next(iter(sites))) == {expected_owner}, (
            'G generated call has one site in its exact source owner or a static only that owner reaches', name, sites)
    assert _callers_of(by_caller, LOAD) == {}, ('G generated: no G function calls ovl_load', _callers_of(by_caller, LOAD))
    assert _providers(text, UNLOAD) == 1 and _callers_of(by_caller, UNLOAD) == {'defragment_overlays': 1}, (
        'G5+CTX: defragment_overlays is the only G caller of the same-image ovl_unload', _callers_of(by_caller, UNLOAD))
    assert _callers_of(by_caller, policy) == {UNLOAD: 1}, (
        'G: ovl_unload is the only caller of the private policy', _callers_of(by_caller, policy))
    services = {}
    for name in [policy] + [codegen[s] for s in callers['served'][POLICY]]:
        for callee, count in by_caller[name].items():
            if callee not in statics:
                services[callee] = services.get(callee, 0) + count
    assert services == {name: 1 for name, owner in CALL_OWNERS.items() if owner == POLICY}, (
        'G private policy and the statics it serves call exactly check, reset, prefree and free', services)
    # O11: the ready policy has exactly one generated provider, no generated caller (its one caller is native) and
    # (GR1) exactly its one direct publication call beside its measured direct local calls; every static it reaches
    # makes only its measured local calls (no nonlocal callee), so the publication cannot be delegated.
    assert _providers(text, READY) == 1 and _callers_of(by_caller, READY) == {}, (
        'G: one generated ready policy provider, no generated caller', _callers_of(by_caller, READY))
    measured = {}
    for kind, site, callee, _ in callers['local_edges']:
        if kind == 'call' and site in (READY, *callers['served'][READY]):
            own = measured.setdefault(codegen[site], {})
            own[codegen[callee]] = own.get(codegen[callee], 0) + 1
    for name in (READY, *(codegen[s] for s in callers['served'][READY])):
        expected = dict(measured.get(name, {}))
        if name == READY:
            expected['tooie_overlay_publish_recomp'] = 1
        assert by_caller[name] == expected, (
            'G: the generated ready policy makes its one direct publication call and its measured local calls only; each '
            'static it reaches makes its measured local calls only', name, by_caller[name], expected)
    for name in ORIGINAL_CALLS:
        assert calls.get(name, 0) >= 1 and _providers(text, name) == 0, ('G original call stays external; no copied body', name)
    for name in ORIGINAL_WRAPPERS + RESTORED_ORIGINALS + (LOAD,):
        assert _providers(text, name) == 0, ('G keeps the original wrapper/load/restored route; no emitted body', name)
    return dict(calls=dict(sorted(calls.items())),
                callers={name: dict(sorted(own.items())) for name, own in sorted(by_caller.items())})


def registry_rows(out, callers):
    """G's generated registry rows: each name exactly once in its section slot, with no alias or restoration row, and no
    row for a restored original."""
    hpp = (out / 'camera_registry_data.hpp').read_text()
    force = re.search(r'^#define TOOIE_TRANSITION_FORCE_SECTION (\d+)u$', (out / 'transition_selection_layout.h').read_text(), re.M)
    helper = re.search(r'^#define TOOIE_OVERLAY_CALLERS_TEXT_SECTION (\d+)u$',
                       (out / 'overlay_callers_selection_layout.h').read_text(), re.M)
    assert force and helper, 'G registry slots are generated'
    rows = {}
    for name, slot in ([(n, int(force[1])) for n in callers['force']]
                       + [(n, int(helper[1])) for n in callers['helpers']['names']]):
        found = re.findall(r'baseline_boot_patch_registry::%s,([^}]*)\}' % re.escape(name), hpp)
        assert found == [str(slot)], ('G registry row: once in its slot, no alias or restoration row', name, found)
        rows[name] = slot
    for name in RESTORED_ORIGINALS:
        assert 'baseline_boot_patch_registry::%s' % name not in hpp, ('G5+CTX restored original has no registry row', name)
    for name, _, _, _ in NATIVE_IMPORTS:
        assert 'baseline_boot_patch_registry::%s' % name not in hpp, ('G absolute import has no registry row', name)
    return dict(force_section=int(force[1]), helpers_section=int(helper[1]), rows=rows)


def data_identity(data):
    """Each original overlay data name has exactly its one absolute owner in the data reference syms."""
    rows = {}
    for name in DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('G original data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def layout_header(callers, registry_section):
    """overlay_callers_selection_layout.h: generated metadata, never guest fields.

    The native contract word (selection) comes first. Outside the BK selection every value is
    zero, no G object, section, state, call or provider exists, and the private policy name macro is not emitted."""
    selected = bool(callers)
    part = callers['helpers'] if selected else dict(names=[], local_names=[])
    lines = ['#pragma once',
             '#define TOOIE_OVERLAY_CALLERS_SELECTED %du' % int(selected),
             '#define TOOIE_OVERLAY_CALLERS_LAYOUT_VERSION %du' % LAYOUT_VERSION,
             '#define TOOIE_OVERLAY_CALLERS_FORCE_FUNCS %du' % (len(callers['force']) if selected else 0),
             '#define TOOIE_OVERLAY_CALLERS_HELPERS_FUNCS %du' % len(part['names']),
             '#define TOOIE_OVERLAY_CALLERS_HELPERS_LOCALS %du' % len(part['local_names'])]
    # L2-B-text: G's helpers are rows of the generic .text registry section; only its slot is restated (registry_rows).
    lines.append('#define TOOIE_OVERLAY_CALLERS_TEXT_SECTION %du' % (registry_section if selected else 0))
    lines.append('#define TOOIE_OVERLAY_CALLERS_PRIOR_END 0x%08Xu' % (callers['prior_end'] if selected else 0))
    lines.append('#define TOOIE_OVERLAY_CALLERS_IMAGE_END 0x%08Xu' % (callers['image_end'] if selected else 0))
    # The generated codegen name of the one source-local policy, for the native identity check; selected only.
    if selected:
        lines.append('#define TOOIE_OVERLAY_UNLOAD_POLICY %s' % part['private_name'])
    return '\n'.join(lines) + '\n'
