"""Strict validation of the canonical finite rendering replacement image."""

import hashlib

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from render_wrapper_contract import CALLEES, HEAP_DATA, HUD_LITERAL_OBJECTS
from render_wrapper_contract import (
    ACTOR_DISTANCE_LITERALS, ACTOR_DISTANCE_LITERAL_REFERENCES, ACTOR_DISTANCE_OWNER_BYTES,
    ACTOR_DISTANCE_QUERY_OFFSETS, ACTOR_LITERAL_SECTION)
from render_wrapper_contract import (
    MUSIC_LITERAL_REFERENCES, MUSIC_LITERAL_SECTION, MUSIC_LITERALS, MUSIC_OWNER_BYTES, MUSIC_QUERY_SITES,
    MUSIC_STORAGE_INITIALIZERS)
from render_wrapper_contract import (
    CAMERA_DATA_REFERENCES, CAMERA_IMPORT, CAMERA_LITERAL_REFERENCES, CAMERA_LITERAL_SECTION, CAMERA_LITERAL_SHA256,
    CAMERA_LITERALS, CAMERA_OWNER_BYTES, CAMERA_QUERY_SITES)
from render_wrapper_contract import (
    CUTSCENE_DATA_REFERENCES, CUTSCENE_IMPORT, CUTSCENE_NATIVE_CALLS, CUTSCENE_ORIGINAL_DATA, CUTSCENE_OWNER_BYTES,
    CUTSCENE_QUERY_SITES, CUTSCENE_RAW_WIDE_QUERY)
from render_wrapper_contract import CHEATS_OPERATION_IMPORTS, OPERATION_DATA, OPERATION_SECTIONS, OPERATION_TRANSPORTS
from render_wrapper_contract import OPERATION_DATA_EXTENTS, OPERATION_DATA_KINDS



# MIPS III store opcodes (R25: every encoding, not only the ones clang emits): SB, SH, SWL, SW, SDL, SDR, SWR, SC,
# SWC1, SWC2, SCD, SDC1, SDC2, SD. A non-sp store of any of them is refused unless it is a declared store_byte SB.
_STORE_OPCODES = frozenset((40, 41, 42, 43, 44, 45, 46, 56, 57, 58, 60, 61, 62, 63))
# Opcodes this rule does not model (CACHE, the reserved 59, MIPS IV COP1X and the unused 28..31 and 52/53 slots are not
# all among them; these are the ones whose memory effect is undeclared): refused anywhere in a declared-data operation.
_UNSUPPORTED_OPCODES = frozenset((19, 28, 29, 30, 31, 47, 59))
# O15c: the one admitted instruction class of each declared datum's access kind (render_wrapper_contract
# OPERATION_DATA_KINDS) with its access width. A table is a word table read by LW at a constant entry offset; a
# store_byte is a declared original byte written by SB and never read by its operation.
_KIND_OPCODES = {'byte': (frozenset((32, 36)), 1),      # LB, LBU
                 'half': (frozenset((33, 37)), 2),      # LH, LHU
                 'word': (frozenset((35,)), 4),         # LW
                 'table': (frozenset((35,)), 4),        # LW
                 'store_byte': (frozenset((40,)), 1)}   # SB
_LUI = 15
_SP = 29

# O15b (R24): base provenance of a relocated data access. MIPS II control transfers by kind; COP1 BC1x is opcode 17,
# rs 8.
_COND_BRANCHES = frozenset((4, 5, 6, 7))          # BEQ BNE BLEZ BGTZ
_LIKELY_BRANCHES = frozenset((20, 21, 22, 23))    # BEQL BNEL BLEZL BGTZL
_ALL_GPRS = frozenset(range(1, 32))
# O15c: the o32 registers a call preserves (s0-s7, sp, fp). A non-leaf operation may keep a relocated base in one of
# them across a call to an original callee, which saves and restores it like any o32 callee; every other register is
# unknown after the call.
_CALL_PRESERVED = frozenset((16, 17, 18, 19, 20, 21, 22, 23, 29, 30))


def _gpr_writes(word):
    """The GPRs one MIPS II instruction writes (r0 excluded). An encoding this rule does not know writes every GPR, so
    an unknown instruction can never preserve a relocated base."""
    opcode, rs, rt, rd = word >> 26, (word >> 21) & 31, (word >> 16) & 31, (word >> 11) & 31
    if opcode == 0:
        function = word & 63
        # JR, SYSCALL, BREAK, SYNC, MTHI, MTLO, MULT(U), DIV(U) and the traps write no GPR; every other SPECIAL writes rd.
        written = set() if function in (8, 12, 13, 15, 17, 19, 24, 25, 26, 27) or 48 <= function <= 54 else {rd}
    elif opcode == 1:
        written = {31} if rt in (16, 17, 18, 19) else set()   # REGIMM: only the and-link forms write ra
    elif opcode == 3:
        written = {31}                                         # JAL
    elif opcode in (2, 4, 5, 6, 7, 20, 21, 22, 23) or 40 <= opcode <= 47 or opcode in (49, 50, 51, 53, 54, 57, 58, 61, 62, 63):
        written = set()   # J, branches, stores, CACHE, LWC1/LWC2/PREF/LDC1/LDC2, SWC1/SWC2/SDC1/SDC2/SD
    elif 8 <= opcode <= 15 or 24 <= opcode <= 27 or 32 <= opcode <= 39 or opcode in (48, 52, 55, 56, 60):
        written = {rt}    # immediate ALU and LUI, DADDI(U)/LDL/LDR, loads, LL/LLD/LD, SC/SCD
    elif opcode in (16, 17, 18):
        written = {rt} if rs in (0, 1, 2) else set()          # MFCz/DMFCz/CFCz write rt; MTCz/CTCz/branches/ops none
    else:
        return _ALL_GPRS
    return frozenset(written - {0})


def _gpr_reads(word):
    """The GPRs one MIPS III instruction reads (r0 excluded), conservatively: every encoding names at most its rs and rt
    fields as sources, except J/JAL and LUI (none) and the loads (rs only, plus rt for LWL/LWR/LDL/LDR, which merge).
    Over-reporting a read can only refuse more."""
    opcode, rs, rt = word >> 26, (word >> 21) & 31, (word >> 16) & 31
    if opcode in (2, 3, 15):
        reads = set()
    elif opcode == 1 or opcode in (6, 7, 22, 23) or 8 <= opcode <= 14 or 24 <= opcode <= 25:
        reads = {rs}
    elif opcode in (16, 17, 18):
        reads = {rt} if rs in (4, 5, 6) else set()            # MTCz/DMTCz/CTCz read rt; the rest name no GPR source
    elif opcode in (34, 38, 26, 27):
        reads = {rs, rt}                                      # LWL, LWR, LDL, LDR merge into rt
    elif 32 <= opcode <= 39 or opcode in (48, 49, 50, 51, 52, 53, 54, 55):
        reads = {rs}                                          # loads, LL/LLD, coprocessor loads and PREF
    else:
        reads = {rs, rt}                                      # SPECIAL, branches, stores, COPz moves, everything else
    return frozenset(reads - {0})


def _control(word, offset, origin):
    """(kind, section-relative target) of the control transfer at offset; (None, None) for straight-line code."""
    opcode, rs, rt = word >> 26, (word >> 21) & 31, (word >> 16) & 31
    branch_target = offset + 4 + (((word & 0xFFFF) ^ 0x8000) - 0x8000) * 4
    if opcode in _COND_BRANCHES or (opcode == 1 and rt in (0, 1, 16, 17)) or (opcode == 17 and rs == 8 and not rt & 2):
        return 'cond', branch_target
    if opcode in _LIKELY_BRANCHES or (opcode == 1 and rt in (2, 3, 18, 19)) or (opcode == 17 and rs == 8 and rt & 2):
        return 'likely', branch_target
    if opcode == 2:
        return 'jump', (((origin + offset + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)) - origin
    if opcode == 3 or (opcode == 0 and word & 63 == 9):
        return 'call', None
    if opcode == 0 and word & 63 == 8:
        return 'exit', None
    return None, None


def _flow_graph(code, origin=0):
    """The control-flow graph of one operation section, one node per instruction offset: (words, successors, clobbers,
    exits). A delay slot executes before its transfer (a likely branch's slot only when taken); a call's slot is in
    clobbers (only _CALL_PRESERVED registers survive it); exits are the nodes after which control leaves the section (a
    jr slot, a jump out, the end of the code). A branch leaving the section, a transfer without a delay slot and a
    transfer target inside a delay slot are refused."""
    size = len(code)
    words = [int.from_bytes(code[index:index + 4], 'big') for index in range(0, size, 4)]
    successors, slots, targets, clobbers, exits = {}, set(), set(), set(), set()
    for offset in range(0, size, 4):
        if offset in slots:
            continue
        kind, target = _control(words[offset // 4], offset, origin)
        if kind is None:
            successors[offset] = [offset + 4]
            continue
        slot = offset + 4
        if slot >= size:
            raise ValueError(f'reader control transfer without a delay slot at +{offset:#x}')
        slots.add(slot)
        inside = target is not None and 0 <= target < size and target % 4 == 0
        if kind in ('cond', 'likely') and not inside:
            raise ValueError(f'reader branch leaves its section at +{offset:#x}')
        if inside:
            targets.add(target)
        if kind == 'cond':
            successors[offset], successors[slot] = [slot], [target, offset + 8]
        elif kind == 'likely':
            successors[offset], successors[slot] = [slot, offset + 8], [target]
        elif kind == 'jump':
            successors[offset], successors[slot] = [slot], [target] if inside else []
        elif kind == 'exit':
            successors[offset], successors[slot] = [slot], []
        else:
            successors[offset], successors[slot] = [slot], [offset + 8]
            clobbers.add(slot)
    if targets & slots:
        raise ValueError('reader transfer targets a delay slot')
    for offset, following in successors.items():
        if not following or any(not 0 <= node < size for node in following):
            exits.add(offset)
    return words, successors, clobbers, exits


def _relocated_bases(code, highs, origin=0):
    """Must-reach analysis of one operation section over _flow_graph: for each reachable instruction offset, the registers
    that hold, on every path from the entry, the result of one HI16-relocated LUI, as register -> (symbol, LUI
    immediate). A call keeps only the _CALL_PRESERVED registers after its slot; an unknown encoding clobbers every
    register. Unreachable offsets are absent."""
    size = len(code)
    words, successors, clobbers, _ = _flow_graph(code, origin)
    lui = {offset: (symbol, words[offset // 4] & 0xFFFF, rt) for offset, symbol, _, _, rt in highs
           if 0 <= offset < size and offset % 4 == 0}
    state, work = {0: {}}, [0] if size else []
    while work:
        offset = work.pop()
        out = dict(state[offset])
        for register in _gpr_writes(words[offset // 4]):
            out.pop(register, None)
        if offset in lui:
            symbol, immediate, rt = lui[offset]
            out[rt] = (symbol, immediate)
        if offset in clobbers:
            out = {register: value for register, value in out.items() if register in _CALL_PRESERVED}
        for following in successors[offset]:
            if not 0 <= following < size:
                continue
            if following not in state:
                state[following] = dict(out)
                work.append(following)
                continue
            merged = {register: value for register, value in state[following].items() if out.get(register) == value}
            if merged != state[following]:
                state[following] = merged
                work.append(following)
    return state


def _possible_bases(code, highs, origin=0):
    """R25 FU1: may-hold analysis of one operation section over _flow_graph, the union counterpart of _relocated_bases:
    for each reachable instruction offset, the registers that hold the result of a HI16-relocated LUI on ANY path from
    the entry, as register -> frozenset of symbols. An instruction's known writes remove a register; nothing else does
    (a call does not, and an encoding this rule cannot model is refused before this is used), so the state only
    over-approximates. It decides the escape rule, which must hold on every path; _relocated_bases (must-hold) decides
    which declared access a LO16 is."""
    size = len(code)
    words, successors, _, _ = _flow_graph(code, origin)
    lui = {offset: (symbol, rt) for offset, symbol, _, _, rt in highs if 0 <= offset < size and offset % 4 == 0}
    state, work = {0: {}}, [0] if size else []
    while work:
        offset = work.pop()
        out = dict(state[offset])
        written = _gpr_writes(words[offset // 4])
        # An encoding _gpr_writes does not know reports every GPR written; for a may-hold state that would forget bases,
        # so it removes nothing (every such encoding is refused before this state is used, R25 FU1 self-audit).
        for register in (() if written is _ALL_GPRS else written):
            out.pop(register, None)
        if offset in lui:
            symbol, rt = lui[offset]
            out[rt] = frozenset((symbol,))
        for following in successors[offset]:
            if not 0 <= following < size:
                continue
            merged = dict(state.get(following, {}))
            for register, symbols in out.items():
                merged[register] = merged.get(register, frozenset()) | symbols
            if following not in state or merged != state[following]:
                state[following] = merged
                work.append(following)
    return state


def _check_reader_only(name, code, highs, lows, declared, kinds=None, extents=None, addresses=None, origin=0):
    """A declared-data operation (the session reader and, since O15c, the Practice operation) may access its declared
    original data only by each datum's declared kind (`kinds`, the contract's OPERATION_DATA_KINDS).

    Each declared-data HI16 relocation must sit on LUI with rs=0. Each declared-data LO16 relocation must sit on the
    kind's one instruction class: LB/LBU for a byte, LH/LHU for a half, LW for a word or a table, SB for a store_byte
    (_KIND_OPCODES). So a loaded datum is never stored, a stored datum is never loaded, and a LO16 on any other
    instruction (an address computation, the start of a computed index) fails closed. The access's base register must
    hold, on every path that reaches it, the result of a LUI HI16 of the same symbol with no intervening write
    (R24: _relocated_bases; a clobbered or bypassed base refuses; across a call only s0-s7, sp and fp survive). Both
    heap recipes link with --unresolved-symbols=ignore-all and --emit-relocs and no syms.ld, so in the raw object and
    in the linked image alike the reference stays SHN_UNDEF and the HI16/LO16 immediates hold only the relocation
    addend (the symbol's value is 0); N64Recomp binds the address later from data.syms.toml, written from the same
    reference map passed here as `addresses`. So the paired addend (HI16 << 16 plus the signed LO16) must lie inside the
    symbol's declared extent (`extents`, the contract's OPERATION_DATA_EXTENTS) aligned to the access width: a scalar's
    extent is its width, so its addend is 0; a table's addend is k * 4 for an entry k of its reviewed extent. The symbol
    must have a reference map row; every HI16 immediate is 0 (every reviewed extent is below 0x8000). R25: a register
    that may hold a relocated LUI base on ANY path (R25 FU1: _possible_bases, the union at each join) may be read only
    as the base of one of that symbol's declared LO16 accesses, whose base must hold that symbol on EVERY path; any
    other read of it (an unrelocated access through it, an address computation from it, storing it) fails closed, so no
    access reaches declared data except through its declared kind. Reads through registers holding game pointers (the
    player-state pointer read at PlayerState+0x120) carry no relocated base and are unaffected. An encoding whose memory
    effect this rule does not model (CACHE and the reserved or unused opcodes) is refused anywhere. This applies to relocated references only: accesses through game pointers the
    operation computed itself carry no relocation and are not constrained here, except that they may not store. Every
    declared symbol is accessed at least once. Every store in the operation uses $sp as its base (its own frame only),
    except exactly the SB instructions that carry a declared store_byte LO16 relocation. Anything else fails closed. No
    ELF row size is read here: data rows may be zero-sized labels, and every extent is the contract's reviewed one.
    """
    if kinds is None or extents is None or addresses is None:
        raise ValueError(f'reader check needs the declared kinds, extents and the reference map: {name}')
    if set(kinds) != set(declared) or set(extents) != set(declared) or any(kind not in _KIND_OPCODES
                                                                         for kind in kinds.values()):
        raise ValueError(f'reader declared kinds or extents differ from its declared data: {name}')
    for offset, symbol, opcode, rs, rt in highs:
        if opcode != _LUI or rs != 0:
            raise ValueError(f'reader data HI16 is not LUI: {name} {symbol} +{offset:#x}')
        # Every reviewed extent is below 0x8000 bytes, so every admitted addend has a zero HI16 half (O15c: this keeps
        # the retired raw-object rule for HI16, now in the raw object and the linked image alike).
        if int.from_bytes(code[offset + 2:offset + 4], 'big') != 0:
            raise ValueError(f'reader data HI16 carries an addend: {name} {symbol} +{offset:#x}')
    bases = _relocated_bases(code, highs, origin)
    declared_stores = set()
    for offset, symbol, opcode, base in lows:
        opcodes, width = _KIND_OPCODES[kinds[symbol]]
        if opcode not in opcodes:
            raise ValueError(f'reader data LO16 is not a {kinds[symbol]} access: {name} {symbol} +{offset:#x} '
                             f'opcode {opcode}')
        reaching = bases.get(offset, {}).get(base) if base != 0 else None
        if reaching is None or reaching[0] != symbol:
            raise ValueError(f'reader data LO16 lacks its same-base LUI HI16: {name} {symbol} +{offset:#x}')
        low = int.from_bytes(code[offset + 2:offset + 4], 'big')
        addend = (((reaching[1] << 16) + ((low ^ 0x8000) - 0x8000) + 0x80000000) & 0xFFFFFFFF) - 0x80000000
        if extents[symbol] < width or extents[symbol] % width or not 0 <= addend <= extents[symbol] - width \
                or addend % width:
            raise ValueError(f'reader data relocation addend leaves the declared extent: {name} {symbol} '
                             f'+{offset:#x} addend {addend} extent {extents[symbol]}')
        address = addresses.get(symbol)
        if (not isinstance(address, int) or not 0x80000000 <= address <= 0xFFFFFFFF - extents[symbol] + 1
                or address % width):
            raise ValueError(f'reader data symbol has no reference map row: {name} {symbol} +{offset:#x}')
        if kinds[symbol] == 'store_byte':
            declared_stores.add(offset)
    accesses = {offset: base for offset, _, _, base in lows}
    words = [int.from_bytes(code[index:index + 4], 'big') for index in range(0, len(code), 4)]
    for offset in bases:
        word = words[offset // 4]
        if word >> 26 in _UNSUPPORTED_OPCODES:
            raise ValueError(f'reader encoding not modelled: {name} +{offset:#x} opcode {word >> 26}')
    possible = _possible_bases(code, highs, origin)
    for offset, live in possible.items():
        word = words[offset // 4]
        for register in _gpr_reads(word) & set(live):
            stored = word >> 26 in _STORE_OPCODES and (word >> 16) & 31 == register
            if accesses.get(offset) != register or stored:
                raise ValueError(f'reader uses a declared-data base other than by its relocated access: {name} '
                                 f'+{offset:#x} register {register}')
    read = {symbol for _, symbol, _, _ in lows}
    if set(declared) - read:
        raise ValueError(f'reader does not read every declared symbol: {name} {sorted(set(declared) - read)}')
    for index in range(0, len(code), 4):
        word = int.from_bytes(code[index:index + 4], 'big')
        if word >> 26 in _STORE_OPCODES and (word >> 21) & 31 != _SP and index not in declared_stores:
            raise ValueError(f'reader stores through a non-stack base: {name} +{index:#x}')

def _owner_at(owners, offset):
    """The declared owner whose measured code extent holds a code offset, else None."""
    return next((name for name, (begin, size) in owners.items() if begin <= offset < begin + size), None)


def _names_gp(word):
    """Whether one MIPS instruction word names GP in a GPR operand field (the image-wide rule at the end of
    validate_heap_object, applied to each cheats/progression operation section)."""
    opcode, rs, rt = word >> 26, (word >> 21) & 31, (word >> 16) & 31
    if opcode in {2, 3}:
        gprs = set()
    elif opcode in {49, 53, 57, 61}:
        gprs = {rs}
    elif opcode == 17 and rs in {0, 1, 2, 4, 5, 6}:
        gprs = {rt}
    elif opcode == 17 and rs in {8, 16, 17, 20, 21}:
        gprs = set()
    else:
        gprs = {rs, rt} | ({(word >> 11) & 31} if opcode == 0 else set())
    return 28 in gprs


def _is_indirect_or_link_branch(word):
    """JALR, a JR other than jr ra, or a REGIMM branch-and-link."""
    opcode, function = word >> 26, word & 63
    return ((opcode == 0 and (function == 9 or (function == 8 and ((word >> 21) & 31) != 31))) or
            (opcode == 1 and ((word >> 16) & 31) in {16, 17, 18, 19}))


def validate_heap_object(path, data=HEAP_DATA, functions=('heap_realloc',), callees=CALLEES,
                         linked=False, storage=None, native=None, literals=False,
                         wrapper_literals=False, aliases=None, extra_file_symbols=(), aspect_literals=False,
                         raw_wrapper_literal=False, actor_literals=False, counter_literals=False,
                         egg_cursor_literals=False, music_literals=False, camera_literals=False,
                         cutscene_owner=False):
    # LLD always creates two unused MIPS GOT header entries. Discard them only
    # after proving only the two named objects add data, with no GOT/GP dependency.
    with path.open('rb') as stream:
        elf = ELFFile(stream)
        if elf.elfclass != 32 or elf.little_endian or elf['e_machine'] != 'EM_MIPS' or not elf['e_flags'] & 0x1000:
            raise ValueError('patch object is not big-endian MIPS32')
        symbols = elf.get_section_by_name('.symtab')
        named = {symbol.name: symbol for symbol in symbols.iter_symbols() if symbol.name}
        storage, native, aliases = storage or {}, native or {}, aliases or {}
        stored = {row[0] for row in storage.values()}
        defined_objects = {name for name, symbol in named.items()
                           if symbol['st_info']['type'] == 'STT_OBJECT' and symbol['st_shndx'] != 'SHN_UNDEF'}
        if defined_objects != stored:
            raise ValueError(f'patch object definition drift: {sorted(defined_objects)}')
        imports = {symbol.name for symbol in symbols.iter_symbols()
                   if symbol.name and symbol['st_shndx'] == 'SHN_UNDEF'}
        allowed = set(callees) | set(data) | set(functions)
        expected_imports = allowed - stored - set(functions) - (set(native) | set(aliases) if linked else set())
        if imports != expected_imports:
            raise ValueError(f'patch import drift: missing={sorted(expected_imports-imports)}, extra={sorted(imports-expected_imports)}')
        definitions = [symbol.name for symbol in symbols.iter_symbols()
                       if symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] not in {'SHN_UNDEF', 'SHN_ABS'}]
        if set(definitions) != set(functions) or len(definitions) != len(functions):
            raise ValueError(f'patch function drift: {definitions}')
        code_index = next((index for index, section in enumerate(elf.iter_sections())
                           if section.name == '.recomp_patch'), None)
        # A raw cheats/progression object defines only its patch-only operation, in its own section, so it has no
        # .recomp_patch section at all. Every other object (and every linked image) must have one.
        if code_index is None and (linked or not functions or set(functions) - set(OPERATION_SECTIONS)):
            raise ValueError('missing patch code section')
        code = elf.get_section(code_index).data() if code_index is not None else b''
        origin = elf.get_section(code_index)['sh_addr'] if linked and code_index is not None else 0
        references = set()
        allowed_sections = {'.recomp_patch', *storage} | (set() if linked else {'.reginfo', '.MIPS.abiflags'})
        # Patch-only cheats/progression operations (exactly the declared names in OPERATION_SECTIONS): each is the
        # sole global function at the start of its own executable section, never .recomp_patch (N64Recomp strict
        # patch mode admits only same-named original replacements there). An operation section without its declared
        # operation is not admitted, so the runtime-data check below refuses it. Its relocations are checked below.
        operation_code = {}
        for name in functions:
            if name not in OPERATION_SECTIONS:
                continue
            section_name = OPERATION_SECTIONS[name]
            indices = [index for index, section in enumerate(elf.iter_sections()) if section.name == section_name]
            if len(indices) != 1:
                raise ValueError(f'cheats operation section drift: {section_name}')
            operation = elf.get_section(indices[0])
            operation_origin = operation['sh_addr'] if linked else 0
            entry = named[name]
            members = [symbol.name for symbol in symbols.iter_symbols()
                       if symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] == indices[0]]
            if (operation['sh_type'] != 'SHT_PROGBITS' or operation['sh_flags'] != 6 or
                    operation['sh_size'] <= 0 or operation['sh_size'] % 4 or members != [name] or
                    entry['st_info']['bind'] != 'STB_GLOBAL' or entry['st_value'] != operation_origin or
                    entry['st_size'] <= 0 or entry['st_size'] % 4 or entry['st_size'] > operation['sh_size'] or
                    operation['sh_size'] - entry['st_size'] >= 16):
                raise ValueError(f'cheats operation definition drift: {name}')
            if linked and not 0x80801000 <= operation_origin < operation_origin + operation['sh_size'] <= 0x81000000:
                raise ValueError(f'cheats operation outside reserved image: {name}')
            operation_code[indices[0]] = (name, operation.data(), operation_origin)
            allowed_sections.add(section_name)
        wrapper_index = None
        wrapper_names, wrapper_refs = set(), []
        aspect_offsets, aspect_refs, aspect_data = {}, [], b''
        aspect_query_refs = 0
        aspect_index = None
        if wrapper_literals:
            wrapper_name = '.tooie_wrapper_literals' if linked else '.rodata.cst8'
            wrapper = elf.get_section_by_name(wrapper_name)
            if (wrapper is None or
                    wrapper['sh_type'] != 'SHT_PROGBITS' or
                    wrapper['sh_flags'] != 18 or
                    wrapper['sh_size'] != 8 or
                    wrapper['sh_addralign'] != 8 or
                    wrapper['sh_entsize'] != 8 or
                    wrapper.data() != bytes.fromhex('40f0000000000000')):
                raise ValueError('wrapper literal section drift')
            allowed_sections.add(wrapper_name)
            if raw_wrapper_literal and linked:
                raise ValueError('raw wrapper literal is only an object-stage contract')
            wrapper_symbol = '$CPI0_0' if raw_wrapper_literal else '$WRP0_0'
            wrapper_names = {wrapper_symbol}
            wrapper_indices = [index for index, section in enumerate(elf.iter_sections())
                               if section.name == wrapper_name]
            if len(wrapper_indices) != 1:
                raise ValueError('wrapper literal section drift')
            wrapper_index = wrapper_indices[0]
            symbol = next((candidate for candidate in symbols.iter_symbols()
                           if candidate.name == wrapper_symbol and candidate['st_shndx'] == wrapper_index), None)
            if (symbol is None or
                    (symbol['st_info']['bind'], symbol['st_info']['type'],
                     symbol['st_other']['visibility'], symbol['st_size']) !=
                    ('STB_LOCAL', 'STT_NOTYPE', 'STV_DEFAULT', 0) or
                    not isinstance(symbol['st_shndx'], int) or
                    elf.get_section(symbol['st_shndx']).name != wrapper_name or
                    symbol['st_value'] != wrapper['sh_addr']):
                raise ValueError('wrapper literal symbol drift')
            wrapper_definitions = {symbol.name for symbol in symbols.iter_symbols()
                                   if isinstance(symbol['st_shndx'], int) and
                                   elf.get_section(symbol['st_shndx']).name == wrapper_name and
                                   symbol['st_info']['type'] != 'STT_SECTION'}
            if wrapper_definitions != wrapper_names:
                raise ValueError('wrapper literal definition closure drift')
            if linked and not 0x80801000 <= wrapper['sh_addr'] < wrapper['sh_addr'] + 8 <= 0x81000000:
                raise ValueError('wrapper literal outside reserved image')
        if aspect_literals:
            aspect_name = '.tooie_aspect_literals' if linked else '.rodata.cst8'
            aspect = elf.get_section_by_name(aspect_name)
            # G07: func_80015D14's mergeable binary64 pool. Its extent, entry order and compiler-local names are measured
            # by section/offset identity at the object stage and HOST link (the canonical heap link still asserts 24 bytes in
            # patches/game/heap.ld: a recorded remaining restriction); the three exact scales are checked at the relocation targets
            # below. Which settings branch loads which scale is not decided here (executed aspect-result semantics).
            if (aspect is None or
                    aspect['sh_type'] != 'SHT_PROGBITS' or
                    aspect['sh_flags'] != 18 or
                    aspect['sh_size'] <= 0 or aspect['sh_size'] % 8 or
                    aspect['sh_addralign'] != 8 or
                    aspect['sh_entsize'] != 8):
                raise ValueError('aspect literal section drift')
            allowed_sections.add(aspect_name)
            aspect_indices = [i for i,section in enumerate(elf.iter_sections()) if section.name == aspect_name]
            if len(aspect_indices) != 1:
                raise ValueError('aspect literal section drift')
            aspect_index, aspect_data = aspect_indices[0], aspect.data()
            aspect_symbols = [symbol for symbol in symbols.iter_symbols()
                              if symbol['st_shndx'] == aspect_index and symbol['st_info']['type'] != 'STT_SECTION']
            if (not aspect_symbols or not all(symbol.name for symbol in aspect_symbols) or
                    len({symbol.name for symbol in aspect_symbols}) != len(aspect_symbols)):
                raise ValueError('aspect literal definition closure drift')
            for symbol in aspect_symbols:
                offset = symbol['st_value'] - aspect['sh_addr']
                if ((symbol['st_info']['bind'], symbol['st_info']['type'],
                     symbol['st_other']['visibility'], symbol['st_size']) !=
                        ('STB_LOCAL', 'STT_NOTYPE', 'STV_DEFAULT', 0) or
                        offset < 0 or offset % 8 or offset >= aspect['sh_size']):
                    raise ValueError('aspect literal symbol drift')
                aspect_offsets[symbol.name] = offset
            if linked and not 0x80801000 <= aspect['sh_addr'] < aspect['sh_addr'] + aspect['sh_size'] <= 0x81000000:
                raise ValueError('aspect literals outside reserved image')
        # Ordinary actor_distance only: the measured 4-byte 29999.0f pool, its one
        # section-local $CPI0_0 (the same name also occurs in HUD/aspect pools)
        # and the 312-byte owner extent that anchors the site offsets below.
        actor_index, actor_begin = None, None
        actor_refs, actor_query_offsets = [], []
        if actor_literals:
            actor_name = ACTOR_LITERAL_SECTION if linked else '.rodata.cst4'
            actor = elf.get_section_by_name(actor_name)
            if (actor is None or
                    actor['sh_type'] != 'SHT_PROGBITS' or
                    actor['sh_flags'] != 18 or
                    actor['sh_size'] != 4 or
                    actor['sh_addralign'] != 4 or
                    actor['sh_entsize'] != 4 or
                    actor.data() != ACTOR_DISTANCE_LITERALS):
                raise ValueError('actor literal section drift')
            allowed_sections.add(actor_name)
            actor_index = next(i for i, section in enumerate(elf.iter_sections()) if section.name == actor_name)
            actor_symbols = [symbol for symbol in symbols.iter_symbols()
                             if symbol['st_shndx'] == actor_index and symbol['st_info']['type'] != 'STT_SECTION']
            if ([symbol.name for symbol in actor_symbols] != ['$CPI0_0'] or
                    (actor_symbols[0]['st_info']['bind'], actor_symbols[0]['st_info']['type'],
                     actor_symbols[0]['st_other']['visibility'], actor_symbols[0]['st_size'],
                     actor_symbols[0]['st_value']) !=
                    ('STB_LOCAL', 'STT_NOTYPE', 'STV_DEFAULT', 0, actor['sh_addr'])):
                raise ValueError('actor literal symbol drift')
            owner = named.get('func_80101970')
            if (owner is None or
                    owner['st_info']['type'] != 'STT_FUNC' or
                    owner['st_shndx'] != code_index or
                    owner['st_size'] != ACTOR_DISTANCE_OWNER_BYTES):
                raise ValueError('actor owner extent drift')
            actor_begin = owner['st_value'] - origin
            if actor_begin < 0 or actor_begin % 4 or actor_begin + ACTOR_DISTANCE_OWNER_BYTES > len(code):
                raise ValueError('actor owner extent drift')
            if linked and not 0x80801000 <= actor['sh_addr'] < actor['sh_addr'] + 4 <= 0x81000000:
                raise ValueError('actor literals outside reserved image')
        # F23 HUD owners: every measured pool of each selected object (literals: hud_projection, counter_literals:
        # hud_counters, egg_cursor_literals: egg_cursor), by its one actual section of that name and its section-local
        # symbols. $CPI names repeat across pools, objects and linked sections, so no pool symbol is looked up by name
        # alone. A selector admits its pools only with its declared owner functions and native query imports.
        hud_selected = [stem for stem, selected in (('hud_projection', literals), ('hud_counters', counter_literals),
                                                     ('egg_cursor', egg_cursor_literals)) if selected]
        hud_owners, hud_pools, hud_pool_refs = {}, {}, {}
        hud_queries, hud_query_refs, hud_query_names = [], [], set()
        for stem in hud_selected:
            hud = HUD_LITERAL_OBJECTS[stem]
            if (not {owner_name for owner_name, _ in hud.owners} <= set(functions) or
                    not {query for _, _, query in hud.queries} <= set(callees)):
                raise ValueError(f'HUD literal owner/import closure drift: {stem}')
            for owner_name, owner_size in hud.owners:
                owner_symbols = [symbol for symbol in symbols.iter_symbols()
                                 if symbol.name == owner_name and symbol['st_info']['type'] == 'STT_FUNC']
                begin = owner_symbols[0]['st_value'] - origin if len(owner_symbols) == 1 else -1
                if (len(owner_symbols) != 1 or owner_symbols[0]['st_shndx'] != code_index or
                        owner_symbols[0]['st_size'] != owner_size or
                        begin < 0 or begin % 4 or begin + owner_size > len(code)):
                    raise ValueError(f'HUD literal owner extent drift: {owner_name}')
                hud_owners[owner_name] = (begin, owner_size)
            for pool in hud.pools:
                shape = pool.linked if linked else pool.raw
                indices = [index for index, section in enumerate(elf.iter_sections())
                           if section.name == shape.section]
                if (len(indices) != 1 or indices[0] in hud_pools or
                        indices[0] in {actor_index, aspect_index, wrapper_index}):
                    raise ValueError(f'HUD literal section drift: {shape.section}')
                pool_index, pool_section = indices[0], elf.get_section(indices[0])
                if (pool_section['sh_type'] != 'SHT_PROGBITS' or pool_section['sh_flags'] != 18 or
                        pool_section['sh_size'] != shape.size or pool_section['sh_addralign'] != shape.alignment or
                        pool_section['sh_entsize'] != shape.entry_size or
                        hashlib.sha256(pool_section.data()).hexdigest() != shape.sha256):
                    raise ValueError(f'HUD literal section drift: {shape.section}')
                pool_symbols = [symbol for symbol in symbols.iter_symbols()
                                if symbol['st_shndx'] == pool_index and symbol['st_info']['type'] != 'STT_SECTION']
                if (sorted((symbol.name, symbol['st_value'] - pool_section['sh_addr']) for symbol in pool_symbols) !=
                        sorted(shape.symbols) or
                        any((symbol['st_info']['bind'], symbol['st_info']['type'], symbol['st_other']['visibility'],
                             symbol['st_other'].get('local'), symbol['st_size']) !=
                            ('STB_LOCAL', 'STT_NOTYPE', 'STV_DEFAULT', 0, 0) for symbol in pool_symbols)):
                    raise ValueError(f'HUD literal symbol drift: {shape.section}')
                if linked and not (0x80801000 <= pool_section['sh_addr'] <
                                   pool_section['sh_addr'] + shape.size <= 0x81000000):
                    raise ValueError(f'HUD literals outside reserved image: {shape.section}')
                pool_offsets = dict(shape.symbols)
                allowed_sections.add(shape.section)
                hud_pools[pool_index] = sorted((owner_name, offset, kind, name, pool_offsets[name])
                                               for owner_name, pairs in pool.references for hi, lo, name in pairs
                                               for offset, kind in ((hi, 5), (lo, 6)))
                hud_pool_refs[pool_index] = []
            hud_queries.extend(hud.queries)
            hud_query_names.update(query for _, _, query in hud.queries)
        music_index, music_owners, music_refs, music_queries = None, {}, [], []
        if music_literals:
            # The measured music pool holds exactly its three known f32 words, each at its own symbol's distinct aligned
            # offset. Linking may permute entries, so offsets are read, never pinned; owners keep measured extents.
            pool_name = MUSIC_LITERAL_SECTION if linked else '.rodata.cst4'
            pools = [index for index, section in enumerate(elf.iter_sections()) if section.name == pool_name]
            pool = elf.get_section(pools[0]) if len(pools) == 1 else None
            if (pool is None or pool['sh_type'] != 'SHT_PROGBITS' or pool['sh_size'] != 4 * len(MUSIC_LITERALS) or
                    ((pool['sh_flags'] != 18 or pool['sh_entsize'] != 4 or pool['sh_addralign'] != 4) if not linked else
                     ((pool['sh_flags'] & 7) != 2 or pool['sh_addralign'] < 4 or pool['sh_addr'] % 4 or
                      not 0x80801000 <= pool['sh_addr'] < pool['sh_addr'] + pool['sh_size'] <= 0x81000000))):
                raise ValueError('music literal pool drift')
            music_index = pools[0]
            pool_bytes = pool.data()
            offsets = {}
            for entry in symbols.iter_symbols():
                if entry['st_shndx'] != music_index or entry['st_info']['type'] == 'STT_SECTION':
                    continue
                offset = entry['st_value'] - pool['sh_addr']
                if (entry.name not in MUSIC_LITERALS or entry.name in offsets or
                        (entry['st_info']['bind'], entry['st_info']['type'], entry['st_size']) !=
                        ('STB_LOCAL', 'STT_NOTYPE', 0) or
                        offset < 0 or offset % 4 or offset + 4 > len(pool_bytes) or
                        int.from_bytes(pool_bytes[offset:offset+4], 'big') != MUSIC_LITERALS[entry.name]):
                    raise ValueError(f'music literal symbol drift: {entry.name}')
                offsets[entry.name] = offset
            words = sorted(int.from_bytes(pool_bytes[i:i+4], 'big') for i in range(0, len(pool_bytes), 4))
            if (set(offsets) != set(MUSIC_LITERALS) or len(set(offsets.values())) != len(offsets) or
                    words != sorted(MUSIC_LITERALS.values())):
                raise ValueError('music literal pool contents drift')
            for owner, size in MUSIC_OWNER_BYTES.items():
                entry = named.get(owner)
                begin = entry['st_value'] - origin if entry is not None else -1
                if (entry is None or entry['st_size'] != size or entry['st_shndx'] != code_index or
                        begin < 0 or begin % 4 or begin + size > len(code)):
                    raise ValueError(f'music owner extent drift: {owner}')
                music_owners[owner] = (begin, size)
            if music_owners['func_800FB968'][0] != music_owners['func_80017404'][0] + MUSIC_OWNER_BYTES['func_80017404']:
                raise ValueError('music owner order drift')
            allowed_sections.add(pool_name)
        # Ordinary camera only: the measured one-word 45.0f pool under its one section-local $CPI0_0. The actor pool's
        # symbol has the same name, so this one is admitted only by its own section index and its declared owner.
        camera_index, camera_owners, camera_refs, camera_data_refs, camera_queries = None, {}, [], [], []
        if camera_literals:
            camera_name = CAMERA_LITERAL_SECTION if linked else '.rodata.cst4'
            camera_pools = [index for index, section in enumerate(elf.iter_sections()) if section.name == camera_name]
            camera_pool = elf.get_section(camera_pools[0]) if len(camera_pools) == 1 else None
            if (camera_pool is None or
                    camera_pools[0] in {*hud_pools, aspect_index, actor_index, wrapper_index, music_index} or
                    camera_pool['sh_type'] != 'SHT_PROGBITS' or camera_pool['sh_size'] != 4 * len(CAMERA_LITERALS) or
                    hashlib.sha256(camera_pool.data()).hexdigest() != CAMERA_LITERAL_SHA256 or
                    ((camera_pool['sh_flags'] != 18 or camera_pool['sh_entsize'] != 4 or
                      camera_pool['sh_addralign'] != 4) if not linked else
                     ((camera_pool['sh_flags'] & 7) != 2 or camera_pool['sh_addralign'] < 4 or
                      camera_pool['sh_addr'] % 4 or
                      not 0x80801000 <= camera_pool['sh_addr'] <
                      camera_pool['sh_addr'] + camera_pool['sh_size'] <= 0x81000000))):
                raise ValueError('camera literal pool drift')
            camera_index = camera_pools[0]
            camera_bytes = camera_pool.data()
            camera_symbols = [entry for entry in symbols.iter_symbols()
                              if entry['st_shndx'] == camera_index and entry['st_info']['type'] != 'STT_SECTION']
            if (sorted((entry.name, entry['st_value'] - camera_pool['sh_addr']) for entry in camera_symbols) !=
                    sorted((name, 4 * position) for position, name in enumerate(CAMERA_LITERALS)) or
                    any((entry['st_info']['bind'], entry['st_info']['type'], entry['st_other']['visibility'],
                         entry['st_size']) != ('STB_LOCAL', 'STT_NOTYPE', 'STV_DEFAULT', 0) or
                        int.from_bytes(camera_bytes[entry['st_value'] - camera_pool['sh_addr']:][:4], 'big') !=
                        CAMERA_LITERALS[entry.name]
                        for entry in camera_symbols)):
                raise ValueError('camera literal symbol drift')
            for owner, size in CAMERA_OWNER_BYTES.items():
                entries = [entry for entry in symbols.iter_symbols()
                           if entry.name == owner and entry['st_info']['type'] == 'STT_FUNC']
                begin = entries[0]['st_value'] - origin if len(entries) == 1 else -1
                if (len(entries) != 1 or entries[0]['st_shndx'] != code_index or entries[0]['st_size'] != size or
                        entries[0]['st_info']['bind'] != 'STB_GLOBAL' or begin < 0 or begin % 4 or
                        begin + size > len(code) or (not linked and len(code) != size)):
                    raise ValueError(f'camera owner extent drift: {owner}')
                camera_owners[owner] = (begin, size)
            if (not set(CAMERA_OWNER_BYTES) <= set(functions) or not set(CAMERA_IMPORT) <= set(callees) or
                    not set(CAMERA_IMPORT) <= set(native) or
                    not {row[3] for row in CAMERA_DATA_REFERENCES} <= set(data)):
                raise ValueError('camera owner/import closure drift')
            allowed_sections.add(camera_name)
        # Ordinary cutscene only: the whole glcut dispatcher adds code alone (no literal pool, data or storage), so it
        # is admitted by its one measured owner extent. Its native transport sites, including the shared raw HUD wide
        # getter it also calls, and its original data references are owner-relative measured facts.
        cutscene_owners, cutscene_queries, cutscene_data_refs = {}, [], []
        if cutscene_owner:
            for owner, size in CUTSCENE_OWNER_BYTES.items():
                entries = [entry for entry in symbols.iter_symbols()
                           if entry.name == owner and entry['st_info']['type'] == 'STT_FUNC']
                begin = entries[0]['st_value'] - origin if len(entries) == 1 else -1
                if (len(entries) != 1 or entries[0]['st_shndx'] != code_index or entries[0]['st_size'] != size or
                        entries[0]['st_info']['bind'] != 'STB_GLOBAL' or begin < 0 or begin % 4 or
                        begin + size > len(code) or (not linked and len(code) != size)):
                    raise ValueError(f'cutscene owner extent drift: {owner}')
                cutscene_owners[owner] = (begin, size)
            if (not set(CUTSCENE_OWNER_BYTES) <= set(functions) or not set(CUTSCENE_NATIVE_CALLS) <= set(callees) or
                    not set(CUTSCENE_NATIVE_CALLS) <= set(native) or not set(CUTSCENE_ORIGINAL_DATA) <= set(data)):
                raise ValueError('cutscene owner/import closure drift')
        # Every assembler pool symbol lies in an admitted pool and every admitted section name is one actual section.
        pool_indices = {*hud_pools, aspect_index, actor_index, wrapper_index, music_index, camera_index} - {None}
        if any(symbol.name.startswith(('$CPI', '$WRP')) and symbol['st_shndx'] not in pool_indices
               for symbol in symbols.iter_symbols()):
            raise ValueError('literal pool symbol outside an admitted pool')
        admitted = [section.name for section in elf.iter_sections() if section.name in allowed_sections]
        if len(admitted) != len(set(admitted)):
            raise ValueError('admitted section name collision')
        for section_name, (name, size, alignment) in storage.items():
            section, symbol = elf.get_section_by_name(section_name), named[name]
            if name in MUSIC_STORAGE_INITIALIZERS:
                # Music storage only: readonly track table or writable all-zero token, exact flags/bytes/alignment.
                flags, digest = MUSIC_STORAGE_INITIALIZERS[name]
                if (section is None or section['sh_type'] != 'SHT_PROGBITS' or section['sh_flags'] != flags or
                        section['sh_size'] != size or
                        (section['sh_addralign'] < alignment or section['sh_addr'] % alignment if linked else
                         section['sh_addralign'] != alignment) or
                        symbol['st_size'] != size or
                        (symbol['st_info']['bind'], symbol['st_info']['type']) != ('STB_GLOBAL', 'STT_OBJECT') or
                        elf.get_section(symbol['st_shndx']).name != section_name or
                        symbol['st_value'] != section['sh_addr'] or
                        hashlib.sha256(section.data()).hexdigest() != digest):
                    raise ValueError(f'serialized music object drift: {name}')
                if linked and not 0x80801000 <= section['sh_addr'] < section['sh_addr'] + size <= 0x81000000:
                    raise ValueError(f'serialized object outside reserved range: {name}')
                continue
            if (section is None or
                    section['sh_type'] != 'SHT_PROGBITS' or
                    section['sh_flags'] != 3 or
                    section['sh_size'] != size or
                    section['sh_addralign'] < alignment or
                    symbol['st_size'] != size or
                    elf.get_section(symbol['st_shndx']).name != section_name or
                    symbol['st_value'] != section['sh_addr']):
                raise ValueError(f'serialized object drift: {name}')
            expected = bytes(size) if name == 'tooie_gfx_pools' else bytes(800) + b'\0\0\0\1'
            if name == 'tooie_family_birth_state' and size == 1168:
                suffix = bytearray(364)
                suffix[288:296] = bytes.fromhex('0000000100000001')
                expected += suffix
            if section.data() != expected:
                raise ValueError(f'serialized initializer drift: {name}')
            if linked and not 0x80801000 <= section['sh_addr'] < section['sh_addr'] + size <= 0x81000000:
                raise ValueError(f'serialized object outside reserved range: {name}')
        if linked:
            for symbol in symbols.iter_symbols():
                if symbol['st_shndx'] != 'SHN_ABS':
                    continue
                identity = (symbol['st_info']['bind'], symbol['st_info']['type'], symbol['st_other']['visibility'], symbol['st_value'], symbol['st_size'])
                if symbol.name in native:
                    expected = ('STB_GLOBAL', 'STT_NOTYPE', 'STV_DEFAULT', native[symbol.name], 0)
                elif symbol.name in aliases:
                    expected = ('STB_GLOBAL', 'STT_NOTYPE', 'STV_DEFAULT', aliases[symbol.name], 0)
                elif symbol.name == '_gp':
                    expected = ('STB_LOCAL', 'STT_NOTYPE', 'STV_HIDDEN', 0, 0)
                elif symbol.name in {'heap.c', 'initialize.c', 'graphics_buffers.c', 'family.c', 'hud_projection.c', *extra_file_symbols}:
                    expected = ('STB_LOCAL', 'STT_FILE', 'STV_DEFAULT', 0, 0)
                else:
                    raise ValueError(f'unexpected absolute symbol: {symbol.name}')
                if identity != expected:
                    raise ValueError(f'absolute symbol drift: {symbol.name}')
            if any(name not in named or named[name]['st_shndx'] != 'SHN_ABS' for name in native):
                raise ValueError('missing absolute native import')
            if any(name not in named or named[name]['st_shndx'] != 'SHN_ABS' for name in aliases):
                raise ValueError('missing absolute object alias')
        # R13: every admitted reading operation is checked exactly once after traversal, even when its relocation
        # section is absent (then with no collected relocations, so the all-declared-bytes rule refuses it).
        reader_relocations = {index: ([], []) for index, (operation, _, _) in operation_code.items() if operation in OPERATION_DATA}
        for section in elf.iter_sections():
            if section.name.startswith('.got') or (section['sh_flags'] & 2 and section['sh_size'] and
                    section.name not in allowed_sections):
                raise ValueError(f'patch defines runtime data: {section.name}')
            if isinstance(section, RelocationSection) and section['sh_info'] in operation_code:
                # A patch-only operation's own code relocations, relative to its own section. Only J/JAL to its
                # declared original callees and to its own native transports, or local jumps inside the section, plus,
                # for a reading operation (OPERATION_DATA: the session reader), HI16/LO16 pairs to its declared original
                # data. No other data, literal or storage reference (kinds 5/6) exists in these integer-only objects.
                operation_name, operation_bytes, operation_origin = operation_code[section['sh_info']]
                table = elf.get_section(section['sh_link'])
                # (offset, symbol, opcode, rs, rt) HI16 and (offset, symbol, opcode, base) LO16 declared-data rows.
                data_highs, data_lows = reader_relocations.get(section['sh_info'], ([], []))
                for relocation in section.iter_relocations():
                    symbol = table.get_symbol(relocation['r_info_sym'])
                    name, kind = symbol.name, relocation['r_info_type']
                    offset = relocation['r_offset'] - operation_origin
                    if offset < 0 or offset % 4 or offset + 4 > len(operation_bytes):
                        raise ValueError(f'cheats operation relocation outside its section: {operation_name}')
                    word = int.from_bytes(operation_bytes[offset:offset+4], 'big')
                    references.add((name, kind))
                    if name in CUTSCENE_IMPORT:
                        raise ValueError(f'cutscene-exclusive transport referenced outside the glcut owner: {name}')
                    if (kind == 4 and symbol['st_info']['type'] == 'STT_SECTION' and
                            symbol['st_shndx'] == section['sh_info']):
                        target = (word & 0x03FFFFFF) << 2
                        if linked:
                            target |= (operation_origin + offset + 4) & 0xF0000000
                        if not operation_origin <= target < operation_origin + len(operation_bytes):
                            raise ValueError(f'cheats operation local jump leaves its section: {operation_name}')
                        continue
                    if kind in (5, 6) and name in OPERATION_DATA.get(operation_name, ()):
                        # A declared original datum: an absolute HI16/LO16 reference to an undefined reference
                        # symbol, never storage, never a callee. Its addend (raw and linked alike: the immediates
                        # hold only the addend) is checked against the datum's access kind and reviewed extent by
                        # _check_reader_only (O15c: a table entry's LO16 addend is k * 4; every HI16 addend is 0).
                        if name not in data or name in stored or symbol['st_shndx'] != 'SHN_UNDEF':
                            raise ValueError(f'unsupported operation data relocation: {operation_name} {name} type {kind}')
                        if kind == 5:
                            data_highs.append((offset, name, word >> 26, (word >> 21) & 31, (word >> 16) & 31))
                        else:
                            data_lows.append((offset, name, word >> 26, (word >> 21) & 31))
                        continue
                    if (kind != 4 or word >> 26 not in (2, 3) or name in data or name in stored or
                            name not in set(callees) - set(functions) or
                            (name in CHEATS_OPERATION_IMPORTS and name not in OPERATION_TRANSPORTS[operation_name])):
                        raise ValueError(f'unsupported cheats operation relocation: {operation_name} {name} type {kind}')
                    if linked and name in native:
                        target = ((operation_origin + offset + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
                        if target != native[name]:
                            raise ValueError(f'native jump target drift: {name}')
                continue
            if isinstance(section, RelocationSection) and section['sh_info'] != code_index:
                target = elf.get_section(section['sh_info']).name
                table = elf.get_section(section['sh_link'])
                if (linked or
                        target != '.pdr' or
                        any(relocation['r_info_type'] != 2 or
                            table.get_symbol(relocation['r_info_sym']).name not in functions
                            for relocation in section.iter_relocations())):
                    raise ValueError(f'unexpected non-code relocation: {section.name}')
            if isinstance(section, RelocationSection) and section['sh_info'] == code_index:
                table = elf.get_section(section['sh_link'])
                for relocation in section.iter_relocations():
                    symbol = table.get_symbol(relocation['r_info_sym'])
                    name, kind = symbol.name, relocation['r_info_type']
                    references.add((name, kind))
                    cutscene_at = _owner_at(cutscene_owners, relocation['r_offset'] - origin)
                    # The six cutscene-exclusive transports exist only for the glcut owner: any reference outside its
                    # measured extent (or in an image without the role) is refused, raw and linked alike.
                    if name in CUTSCENE_IMPORT and cutscene_at is None:
                        raise ValueError(f'cutscene-exclusive transport referenced outside the glcut owner: {name}')
                    if name in CHEATS_OPERATION_IMPORTS:
                        raise ValueError(f'cheats native transport referenced outside its operation: {name}')
                    if aspect_literals and name == 'tooie_get_latched_widescreen_settings' and kind == 4:
                        aspect_query_refs += 1
                    if actor_literals and name == 'tooie_get_latched_actor_distance' and kind == 4:
                        actor_query_offsets.append(relocation['r_offset'] - origin - actor_begin)
                    # Only the glcut owner's own raw wide getter call is exempt from HUD owner attribution (it is a
                    # measured cutscene site below); every other HUD query inside glcut is attributed and refused.
                    if (name in hud_query_names and kind == 4 and
                            not (cutscene_at is not None and name == CUTSCENE_RAW_WIDE_QUERY)):
                        offset = relocation['r_offset'] - origin
                        hud_owner = _owner_at(hud_owners, offset)
                        if (hud_owner is None or offset % 4 or
                                int.from_bytes(code[offset:offset+4], 'big') >> 26 != 3 or
                                (symbol['st_shndx'], symbol['st_info']['type'], symbol['st_info']['bind']) !=
                                ('SHN_ABS' if linked else 'SHN_UNDEF', 'STT_NOTYPE', 'STB_GLOBAL')):
                            raise ValueError(f'HUD native query site drift: {name}')
                        hud_query_refs.append((hud_owner, offset - hud_owners[hud_owner][0], name))
                    if music_literals and kind == 4 and name in {query for _, _, query in MUSIC_QUERY_SITES}:
                        offset = relocation['r_offset'] - origin
                        music_owner = _owner_at(music_owners, offset)
                        if (music_owner is None or offset % 4 or
                                int.from_bytes(code[offset:offset+4], 'big') >> 26 != 3 or
                                (symbol['st_shndx'], symbol['st_info']['type'], symbol['st_info']['bind']) !=
                                ('SHN_ABS' if linked else 'SHN_UNDEF', 'STT_NOTYPE', 'STB_GLOBAL')):
                            raise ValueError(f'music native query site drift: {name}')
                        music_queries.append((music_owner, offset - music_owners[music_owner][0], name))
                    if camera_literals and kind == 4 and name in CAMERA_IMPORT:
                        offset = relocation['r_offset'] - origin
                        camera_owner = _owner_at(camera_owners, offset)
                        if (camera_owner is None or offset % 4 or
                                int.from_bytes(code[offset:offset+4], 'big') >> 26 != 3 or
                                (symbol['st_shndx'], symbol['st_info']['type'], symbol['st_info']['bind']) !=
                                ('SHN_ABS' if linked else 'SHN_UNDEF', 'STT_NOTYPE', 'STB_GLOBAL')):
                            raise ValueError(f'camera native query site drift: {name}')
                        camera_queries.append((camera_owner, offset - camera_owners[camera_owner][0], name))
                    if camera_literals and kind in {5, 6} and name in {row[3] for row in CAMERA_DATA_REFERENCES}:
                        offset = relocation['r_offset'] - origin
                        camera_owner = _owner_at(camera_owners, offset)
                        if (camera_owner is None or offset % 4 or symbol['st_shndx'] != 'SHN_UNDEF' or
                                (not linked and int.from_bytes(code[offset+2:offset+4], 'big') != 0)):
                            raise ValueError(f'camera original data reference drift: {name}')
                        camera_data_refs.append((camera_owner, offset - camera_owners[camera_owner][0], kind, name))
                    if cutscene_at is not None and kind == 4 and name in CUTSCENE_NATIVE_CALLS:
                        offset = relocation['r_offset'] - origin
                        if (offset % 4 or int.from_bytes(code[offset:offset+4], 'big') >> 26 != 3 or
                                (symbol['st_shndx'], symbol['st_info']['type'], symbol['st_info']['bind']) !=
                                ('SHN_ABS' if linked else 'SHN_UNDEF', 'STT_NOTYPE', 'STB_GLOBAL')):
                            raise ValueError(f'cutscene native transport site drift: {name}')
                        cutscene_queries.append((cutscene_at, offset - cutscene_owners[cutscene_at][0], name))
                    if cutscene_at is not None and kind in {5, 6} and name in CUTSCENE_ORIGINAL_DATA:
                        offset = relocation['r_offset'] - origin
                        if offset % 4 or symbol['st_shndx'] != 'SHN_UNDEF':
                            raise ValueError(f'cutscene original data reference drift: {name}')
                        cutscene_data_refs.append((cutscene_at, offset - cutscene_owners[cutscene_at][0], kind, name))
                    if linked and name in native:
                        offset = relocation['r_offset'] - origin
                        word = int.from_bytes(code[offset:offset+4], 'big')
                        target = ((origin + offset + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
                        if target != native[name]:
                            raise ValueError(f'native jump target drift: {name}')
                    if actor_literals and symbol['st_shndx'] == actor_index:
                        if name != '$CPI0_0' or kind not in {5, 6}:
                            raise ValueError('actor literal relocation drift')
                        actor_refs.append((relocation['r_offset'] - origin - actor_begin, kind))
                    elif aspect_literals and symbol['st_shndx'] == aspect_index:
                        # Supported target: a named pool entry at its section offset, by HI16/LO16 with no
                        # object-stage addend (the immediate is zero), from a word-aligned code site.
                        offset = relocation['r_offset'] - origin
                        if (name not in aspect_offsets or kind not in {5,6} or offset % 4 or
                                (not linked and int.from_bytes(code[offset+2:offset+4], 'big') != 0)):
                            raise ValueError('aspect literal relocation drift')
                        aspect_refs.append((aspect_offsets[name],kind))
                    elif symbol['st_shndx'] in hud_pools:
                        offset = relocation['r_offset'] - origin
                        hud_owner = _owner_at(hud_owners, offset)
                        if hud_owner is None:
                            raise ValueError(f'HUD literal reference outside its declared owner: {name}')
                        hud_pool_refs[symbol['st_shndx']].append(
                            (hud_owner, offset - hud_owners[hud_owner][0], kind, name,
                             symbol['st_value'] - elf.get_section(symbol['st_shndx'])['sh_addr']))
                    elif wrapper_literals and symbol['st_shndx'] == wrapper_index:
                        if name not in wrapper_names or kind not in {5,6}:
                            raise ValueError('wrapper literal relocation type drift')
                        wrapper_refs.append((name,kind))
                    elif music_literals and symbol['st_shndx'] == music_index:
                        offset = relocation['r_offset'] - origin
                        music_owner = _owner_at(music_owners, offset)
                        if (music_owner is None or name not in MUSIC_LITERALS or kind not in {5, 6} or
                                (not linked and int.from_bytes(code[offset+2:offset+4], 'big') != 0)):
                            raise ValueError('music literal relocation drift')
                        music_refs.append((music_owner, offset - music_owners[music_owner][0], kind, name))
                    elif camera_literals and symbol['st_shndx'] == camera_index:
                        offset = relocation['r_offset'] - origin
                        camera_owner = _owner_at(camera_owners, offset)
                        if (camera_owner is None or name not in CAMERA_LITERALS or kind not in {5, 6} or
                                (not linked and int.from_bytes(code[offset+2:offset+4], 'big') != 0)):
                            raise ValueError('camera literal relocation drift')
                        camera_refs.append((camera_owner, offset - camera_owners[camera_owner][0], kind, name))
                    elif kind == 4 and symbol['st_info']['type'] == 'STT_SECTION' and symbol['st_shndx'] == code_index:
                        offset = relocation['r_offset'] - origin
                        word = int.from_bytes(code[offset:offset+4], 'big')
                        target = (word & 0x03FFFFFF) << 2
                        if linked:
                            target |= (origin + offset + 4) & 0xF0000000
                        if not origin <= target < origin + len(code):
                            raise ValueError('local jump leaves the patch image')
                    elif (name not in allowed | stored or
                          kind not in {4,5,6} or
                          (kind == 4 and name not in set(callees) | set(functions)) or
                          (name in native and kind != 4)):
                        raise ValueError(f'unsupported patch relocation: {name} type {kind}')
        for index, (data_highs, data_lows) in reader_relocations.items():
            operation_name, operation_bytes, operation_origin = operation_code[index]
            _check_reader_only(operation_name, operation_bytes, data_highs, data_lows, OPERATION_DATA[operation_name],
                               kinds=OPERATION_DATA_KINDS.get(operation_name),
                               extents=OPERATION_DATA_EXTENTS.get(operation_name), addresses=data,
                               origin=operation_origin)
        if (any((name, kind) not in references for name in stored for kind in (5, 6)) or
                any((name, 4) not in references for name in native)):
            raise ValueError('missing serialized-object/native code relocation')
        if music_literals and (sorted(music_refs) != sorted(MUSIC_LITERAL_REFERENCES) or
                               sorted(music_queries) != sorted(MUSIC_QUERY_SITES)):
            raise ValueError('music literal/native query site drift')
        if camera_literals and (sorted(camera_refs) != sorted(CAMERA_LITERAL_REFERENCES) or
                                sorted(camera_data_refs) != sorted(CAMERA_DATA_REFERENCES) or
                                sorted(camera_queries) != sorted(CAMERA_QUERY_SITES)):
            raise ValueError('camera literal/data/native query site drift')
        if cutscene_owner and (sorted(cutscene_queries) != sorted(CUTSCENE_QUERY_SITES) or
                               sorted(cutscene_data_refs) != sorted(CUTSCENE_DATA_REFERENCES)):
            raise ValueError('cutscene native transport/data reference site drift')
        if any(sorted(hud_pool_refs[index]) != expected for index, expected in hud_pools.items()):
            raise ValueError('HUD literal relocation multiplicity drift')
        if sorted(hud_query_refs) != sorted(hud_queries):
            raise ValueError('HUD native query site drift')
        if wrapper_literals and sorted(wrapper_refs) != sorted((name,kind) for name in wrapper_names for kind in (5,6)):
            raise ValueError('wrapper literal relocation multiplicity drift')
        if aspect_literals:
            # Each relocated entry has a HI16 and a LO16 (repeated use is supported); the binary64 values at the relocated targets are exactly
            # func_80015D14's three scales (21:9 keeps its 0x1.5000000000001p+0 ulp, never 21/16).
            targets = {offset for offset, _ in aspect_refs}
            if not targets or any({(offset, 5), (offset, 6)} - set(aspect_refs) for offset in targets):
                raise ValueError('aspect literal relocation multiplicity drift')
            if {aspect_data[offset:offset+8] for offset in targets} != {
                    bytes.fromhex('3ff5000000000001'), bytes.fromhex('3ff5800000000000'), bytes.fromhex('4000000000000000')}:
                raise ValueError('aspect literal value drift')
        if actor_literals and sorted(actor_refs) != sorted(ACTOR_DISTANCE_LITERAL_REFERENCES):
            raise ValueError('actor literal relocation drift')
        if actor_literals and sorted(actor_query_offsets) != sorted(ACTOR_DISTANCE_QUERY_OFFSETS):
            raise ValueError('actor preference query site drift')
        if aspect_literals:
            if aspect_query_refs != 1:
                raise ValueError('aspect pure query call multiplicity drift')
            projection = named['func_80015D14']
            begin = projection['st_value'] - origin
            end = begin + projection['st_size']
            if begin < 0 or begin % 4 or end > len(code) or end <= begin or end % 4:
                raise ValueError('aspect function extent drift')
            for offset in range(begin, end, 4):
                word = int.from_bytes(code[offset:offset+4], 'big')
                opcode, function = word >> 26, word & 63
                if ((opcode == 0 and
                     (function == 9 or (function == 8 and ((word >> 21) & 31) != 31))) or
                        (opcode == 1 and ((word >> 16) & 31) in {16,17,18,19})):
                    raise ValueError('aspect defines an indirect/branch-link call')
        for offset in range(0, len(code), 4):
            word = int.from_bytes(code[offset:offset+4], 'big')
            opcode, rs, rt = word >> 26, (word >> 21) & 31, (word >> 16) & 31
            # Only GPR operand fields can name GP (Rabbitizer operand descriptors): LWC1/LDC1/SWC1/SDC1 read base GPR rs
            # and their rt field is FPR ft; COP1 MFC1/DMFC1/CFC1/MTC1/DMTC1/CTC1 transfer GPR rt (fs/control is not a
            # GPR); BC1 (cc/nd/tf) and S/D/W/L arithmetic name no GPR. J/JAL stay exempt; every other encoding, including
            # reserved or unsupported COP1 forms, keeps the conservative rs/rt (and SPECIAL rd) check.
            if opcode in {2, 3}:
                gprs = set()
            elif opcode in {49, 53, 57, 61}:
                gprs = {rs}
            elif opcode == 17 and rs in {0, 1, 2, 4, 5, 6}:
                gprs = {rt}
            elif opcode == 17 and rs in {8, 16, 17, 20, 21}:
                gprs = set()
            else:
                gprs = {rs, rt} | ({(word >> 11) & 31} if opcode == 0 else set())
            if 28 in gprs:
                raise ValueError(f'patch uses GP at code offset {offset:04X}')
        # Each cheats/progression operation section: no indirect call or branch-and-link, and no GP use.
        for operation_name, operation_bytes, _ in operation_code.values():
            for offset in range(0, len(operation_bytes), 4):
                word = int.from_bytes(operation_bytes[offset:offset+4], 'big')
                if _is_indirect_or_link_branch(word):
                    raise ValueError(f'cheats operation defines an indirect/branch-link call: {operation_name}')
                if _names_gp(word):
                    raise ValueError(f'cheats operation uses GP at offset {offset:04X}: {operation_name}')
        return {name: (named[name]['st_value'], size) for name, size, _ in storage.values()}
