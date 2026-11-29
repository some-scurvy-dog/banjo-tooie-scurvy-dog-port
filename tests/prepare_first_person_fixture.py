#!/usr/bin/env python3
"""Prepare the maintained first-person operation fixture.

Candidates are the seven real translated MIPS functions of the source-owner-selected
modern_fps.o: five bs/firstp bodies, the whole player update func_800991B0 and the
capture provider. Originals are the fourteen pinned, exact base/raw extractions.
Boundary services, including the player update's 54 original callees and its one
indirect-call lookup, stay controlled doubles in the C++ test.

Modes are mutually exclusive and never fall back to one another:
  default      selected full image: --candidate-source boot.c and
               --candidate-elf boot.elf, pinned by explicit expected
               --source-sha256 and --elf-sha256 digests from separately accepted
               preparation (checked before extraction), and bound to the actual
               object and its receipt. Python only; no link, codegen or WSL.
  --translate  isolated operation04 link/codegen of the same object in the
               established WSL tool environment (fixture.elf -> fixture.c).
               Selected source/ELF paths and digests are rejected.
  --check-negative EXE
               stdlib-only CTest check: EXE --negative-swap-abi must fail exactly
               at the admitted neutral capture assertion.

Every product is written below --output. Preparation is not execution, image or
provider qualification, aiming feel or player acceptance.
"""
import argparse
import hashlib
import importlib.util
import json
import os
import re
import subprocess
import sys
from pathlib import Path

BODIES = ('func_80804848_bsfirstp', 'func_80808E78_bsfirstp', 'func_808099B4_bsfirstp',
          'func_808069FC_bsfirstp', 'func_80806928_bsfirstp')
# The whole core2 player update, which calls the capture provider directly.
CALLER = ('func_800991B0',)
# Original-paired candidates: each has a pinned base/raw original and a _candidate copy.
REPLACEMENTS = BODIES + CALLER
HELPERS = ('tooie_modern_fps_capture',)
CANDIDATES = REPLACEMENTS + HELPERS
SHARED = ('func_800F2108', 'func_808045FC_bsfirstp', 'func_80804488_bsfirstp',
          'func_8080682C_bsfirstp', 'func_808068E8_bsfirstp', 'bastick_getX', 'bastick_getY',
          'baeggcursor_entrypoint_10')
# Exact import set of the selected object row (tools/baseline/prepare_modern_fps.py).
OBJECT_IMPORTS = (
    'func_800EA05C', 'func_800A9CAC', 'func_80091E80', 'tooie_baseline_first_person_aim',
    'func_80804488_bsfirstp', 'func_808045FC_bsfirstp', '_baeggcursor_entrypoint_10',
    'func_80801928_bsfirstp', 'func_80801DC0_bsfirstp', 'func_808023A0_bsfirstp',
    'func_80808DB0_bsfirstp', 'func_80809D24_bsfirstp', 'func_80800830_bsfirstp',
    'func_80808EF0_bsfirstp', 'func_80802F20_bsfirstp', 'func_80809A10_bsfirstp',
    'func_80809A7C_bsfirstp', 'func_8080682C_bsfirstp', 'func_808068E8_bsfirstp',
    'func_80809D94_bsfirstp', 'func_80013728', 'func_800F122C', 'func_80806AD0_bsfirstp',
    'bakey_getControllerIndex', 'bastick_getX', 'bastick_getY')
# The player update's original core2 callees (A7 src/core2/1E72180.c:279-410); func_80091E80 is shared above.
CALLER_IMPORTS = (
    'func_800EA068', 'func_800DA298', 'func_80092AB0', 'func_80099970', 'func_8009CF04',
    'bastatetimerlist_update', 'func_800A0DDC', 'bakey_update', 'bastick_update', 'bainput_update',
    'func_8009AD78', '_baduo_entrypoint_13', 'func_8009E83C', 'func_8008E454', 'func_8009B590',
    '_batranslate_entrypoint_4', 'func_8009C25C', 'func_8009561C', 'func_80095C94', 'func_8009BF34',
    'baroll_update', 'func_8009D088', 'func_80091110', 'baanim_update', 'func_800A2060', 'func_800987CC',
    'func_80090A4C', 'func_800951F4', '_badust_entrypoint_13', 'func_8009C08C', 'func_8008E6F0',
    '_bahold_entrypoint_3', 'func_800A10A0', 'func_8009BDE4', 'func_800A3A80', 'func_800A4B08',
    'func_80094864', '_badeathmatch_entrypoint_3', '_bacough_entrypoint_5', '_baeggcursor_entrypoint_11',
    '_bainvisible_entrypoint_6', '_bamum_entrypoint_3', '_bafpctrl_entrypoint_15', '_basquash_entrypoint_4',
    '_bashoes_entrypoint_13', 'func_80093448', 'func_800A2534', 'func_800D3E40', 'func_8008DAA8',
    'func_8008E124', 'func_800A18E8', 'func_80091F30', 'func_800989E4')
# Boundaries reached only from the pinned original bodies.
ORIGINAL_CALLEES = ('bakey_held', 'mlAbsF', 'func_80809D6C_bsfirstp', 'func_808069BC_bsfirstp')

# Normalized identities of the fourteen canonical base/raw definitions.
ORIGINAL_BODY_PINS = {
    'func_800991B0': 'aa1fbc751fec10bad9276b3c45299cffd0ff84b4091989d8aef2cdeb85f9b500',
    'bastick_getY': '71bba44f4f52be04303738adf840900c11e00fa0e8022454685dd2202656fabd',
    'bastick_getX': '8c2db98529cd825d76a74ef76b002e57ac179232080b2b875e625355da6fc38b',
    'func_800F2108': '932c62eb2903891716cf28ce3e07395a90cd6d59a202c4c5d7f64099ecd9c4fc',
    'func_808045FC_bsfirstp': '9af359284f9b2f2144e8e782a2221d22cb78fbf0553b4b92fc017388f5db62dd',
    'func_80804488_bsfirstp': '028d8c26773c1ae94a394048a4ce95340abc9dcb07848e04c86fa479454f4506',
    'func_80804848_bsfirstp': '53915217af32b6d55135188ed15dc95c709f2e4d89538372093dd70b29396a6a',
    'func_808069FC_bsfirstp': '7ec39d11ae783bc3514cd3cc80dae088bbf6bcfd091032bf7288ec5c54bb4336',
    'func_8080682C_bsfirstp': 'cd43edd2021687c4c88a8c50dc9d6d5cb904706b9a9f95da1793417399511bf7',
    'func_808068E8_bsfirstp': '254f7b8db54a6e1333a9bffdd2bc2208e705a633026b6bcb251ca212ace07ea0',
    'func_80806928_bsfirstp': '0979f41df0270924d00ca71a06ac239a5c8ba4e66e46cbc0adfeafe4aaebbbc8',
    'func_80808E78_bsfirstp': 'fc92352f9ac0f56855d0428a6fc20d02fc652886fdc0ff267b705ca5b55c798c',
    'func_808099B4_bsfirstp': 'd0f040708aa3b1c592a0288f6c2a7930df0b0a9d87a4f6d3139fe73e2bdf27c5',
    'baeggcursor_entrypoint_10': '732e5f9fbd24f299d56dd1d4c587eecbd7ddf16deaedb747f923cb6180b769ef',
}

# Literals are measured, not pinned: the object pool is one mergeable 4-byte constant section (.rodata.cst4), the receipt
# records those bytes, and the linked pool holds exactly the same set of words (LLD may merge equal entries). Their values
# are exercised by the fixture's independent behavior expectations. Source statics are measured: the candidates' same-image
# static callees (emitted base_ROMOFFSET) are extracted with them.
# The native aim import. Its absolute slot is read from root's typed-import ledger (ledger_slot), never restated here.
NATIVE_AIM = 'tooie_baseline_first_person_aim'
STATE_SECTION = '.data'
STATE_SYMBOL = 'tooie_modern_fps_scope'
# Codegen names an emitted static base_ROMOFFSET, the offset from its image's linked origin: the selected boot image
# (render_bridge.ld) or this driver's isolated --translate image (LINKER_SCRIPT).
IMAGE_ORIGIN = 0x80801000
FIXTURE_ORIGIN = 0x80E00000
LITERAL_SECTION = '.tooie_modern_fps_literals'
AUTHORED_INPUTS = ('patches/first_person_patches.c', 'patches/types/first_person_state.h',
                   'include/first_person_aim_abi.h')
ORIGINAL_SECTION_INDEX = 109
ORIGINAL_SECTION = (0x1F4BE90, 0x80800000, 0xB5E0)  # rom, ram base, size
ORIGINAL_RELOCATIONS = {(109, 0xA464), (109, 0xA468)}
ORIGINAL_RAMP_WORDS = {0x8080A464: 0x3F2AC083, 0x8080A468: 0x3EAA7EFA}
RAMP_SOURCE = 'deps/banjo-tooie/asm/nonmatchings/overlays/bs/firstp/func_80804488_bsfirstp.s'
PRODUCTS = ('candidate_fixture.inc', 'original_fixture.inc', 'fixture_functions.h',
            'fixture_facts.h', 'fixture_original_sections.h', 'fixture_custody.json')
TRANSLATE_PRODUCTS = ('fixture.ld', 'fixture.toml', 'fixture.elf', 'fixture.c', 'fixture.bin',
                      'link.log', 'codegen.log')
NEGATIVE_DIAGNOSTIC = 'FAIL modern-fps: admitted neutral capture'
# Explicit expected selected-input digests (maintained extract_menu_operation.py pattern).
DIGEST = re.compile(r'[0-9a-f]{64}')

# Isolated operation04 image: metadata tables placed at 0 for LLD strict orphans. The %08X fields are FIXTURE_ORIGIN and
# the ledger aim slot. The capture slot's extent is the object's measured .data (object_code), not a linker restatement.
LINKER_SCRIPT = '''MEMORY { fixture : ORIGIN = 0x%08X, LENGTH = 0x100000 }
tooie_baseline_first_person_aim = 0x%08X;
SECTIONS {
 .recomp_patch : { *(.recomp_patch) } >fixture
 .text : { *(.text) } >fixture
 .data ALIGN(16) : { *(.data) } >fixture
 .tooie_modern_fps_literals ALIGN(4) : { *(.rodata.cst4) } >fixture
 .forbidden : { *(.text*) *(.rodata*) *(.data*) *(.bss*) *(.sdata*) *(.sbss*) *(COMMON) } >fixture
 ASSERT(SIZEOF(.forbidden)==0,"fixture unexpected storage/code")
 .symtab 0 : { *(.symtab) }
 .strtab 0 : { *(.strtab) }
 .shstrtab 0 : { *(.shstrtab) }
 /DISCARD/ : { *(.got) *(.reginfo) *(.MIPS.abiflags) *(.MIPS.options) *(.pdr) *(.comment) *(.note.GNU-stack) *(.gnu.attributes) *(.mdebug*) }
}
'''
CANONICAL_DEFINITION = re.compile(r'^RECOMP_FUNC void (\w+)\(', re.M)
INSTRUCTION_COMMENT = re.compile(r'^\s*// 0x([0-9A-Fa-f]{8}): ', re.M)


class FixtureError(Exception):
    pass


def require(condition, *message):
    if not condition:
        raise FixtureError(' '.join(str(part) for part in message))


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def text_sha(text):
    return hashlib.sha256(text.encode('utf-8')).hexdigest()


def read(path):
    return Path(path).read_text(encoding='utf-8')


def write(out, name, text):
    (out / name).write_text(text, encoding='utf-8', newline='\n')


def existing(path, kind, label):
    require(path is not None, label, 'is required')
    path = Path(path).absolute()
    require(path.is_dir() if kind == 'dir' else path.is_file(), label, 'missing:', path)
    return path.resolve()


def rename(body, name, suffix):
    old = 'RECOMP_FUNC void ' + name + '('
    require(body.startswith(old) and body.count(old) == 1, 'canonical definition shape', name)
    return body.replace(old, 'RECOMP_FUNC void ' + name + suffix + '(', 1)


def load_extractor(root):
    path = root / 'tests' / 'extract_heap_realloc.py'
    require(path.is_file() and Path(__file__).resolve().parent == path.parent.resolve(),
            'run the maintained driver from --root/tests beside the canonical extractor')
    spec = importlib.util.spec_from_file_location('first_person_extract', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module, path


def ledger_slot(root, name):
    """name's absolute slot in root's typed-import ledger (tools/baseline/guest_build_inputs.ledger_slots)."""
    path = root / 'tools' / 'baseline' / 'guest_build_inputs.py'
    require(path.is_file(), 'typed-import ledger owner missing:', path)
    spec = importlib.util.spec_from_file_location('first_person_ledger', path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    slots = module.ledger_slots(root)
    require(name in slots, 'typed-import ledger has no', name)
    return slots[name]


def comparable(text):
    """One comparison form for Windows, WSL and POSIX spellings of a path."""
    value = str(text).replace('\\', '/')
    drive = re.match(r'([A-Za-z]):/(.*)$', value)
    if drive:
        value = '/mnt/%s/%s' % (drive[1].lower(), drive[2])
    if re.match(r'/mnt/[a-z]/', value):
        value = value.casefold()  # Windows drive paths are case-insensitive.
    return value


def check_record(record, obj):
    require(isinstance(record, dict) and record.get('sha256') == sha(obj),
            'actual object/receipt SHA mismatch')
    definitions = record.get('definitions')
    private = record.get('private')
    # Globals-only: the declared public names are the seven candidates; the measured statics are not declared.
    require(isinstance(definitions, (list, dict)) and isinstance(private, list)
            and sorted(set(definitions) - set(private)) == sorted(CANDIDATES) and not set(private) & set(CANDIDATES),
            'object receipt definitions', definitions, private)
    imports = record.get('imports')
    require(isinstance(imports, (list, dict)) and set(imports) == set(OBJECT_IMPORTS + CALLER_IMPORTS),
            'object receipt imports', imports)
    literals = (record.get('section_bytes') or {}).get('.rodata.cst4')
    require(isinstance(literals, str) and literals and len(literals) % 8 == 0, 'object receipt literal pool', literals)
    return bytes.fromhex(literals)


def recorded_inputs(record, bases, root):
    """Bind the receipt to the current authored inputs under the explicit root."""
    inputs = record.get('inputs')
    require(isinstance(inputs, dict), 'object receipt has no input identities')
    identities = {}
    for relative in AUTHORED_INPUTS:
        current = root / relative
        require(current.is_file(), 'current authored input missing:', current)
        targets = {relative} | {comparable(str(base) + '/' + relative) for base in bases}
        rows = [(key, value) for key, value in inputs.items() if comparable(key) in targets]
        require(len(rows) == 1, 'object receipt must identify', relative,
                'exactly once under --root; found', [key for key, _ in rows])
        digest = sha(current)
        require(rows[0][1] == digest, 'object receipt is stale for', relative, rows[0][1], '!=', digest)
        identities[relative] = {'recorded_as': rows[0][0], 'sha256': digest}
    return identities


def section_for(name):
    return '.recomp_patch' if name in REPLACEMENTS else '.text'


def symbol_table(elf, label):
    table = elf.get_section_by_name('.symtab')
    require(table is not None, label, 'has no .symtab')
    return list(table.iter_symbols())


def is_defined(symbol):
    return symbol['st_shndx'] not in ('SHN_UNDEF', 'SHN_ABS', 'SHN_COMMON')


def check_mips(elf, label):
    require(elf.elfclass == 32 and not elf.little_endian and elf['e_machine'] == 'EM_MIPS',
            label, 'is not MIPS32 big-endian')


def function_bytes(elf, symbols, name, label):
    rows = [s for s in symbols if s.name == name and is_defined(s)]
    require(len(rows) == 1, label, 'must define', name, 'once; found', len(rows))
    symbol = rows[0]
    section = elf.get_section(symbol['st_shndx'])
    require(section.name == section_for(name), label, name, 'is in', section.name)
    start = symbol['st_value'] - section['sh_addr']
    size = symbol['st_size']
    data = section.data()[start:start + size]
    require(size > 0 and size % 4 == 0 and len(data) == size, label, 'function extent', name)
    return symbol, start, data


def check_state(elf, symbols, label):
    """The capture slot at its measured extent inside .data; returns its address (object: offset in the object's .data;
    ELF: linked address) and current initializer bytes. The owner's .data may also hold ordinary private initialized
    state (tools/baseline/prepare_modern_fps.py admits it); the fixture carries all of it (owner_data)."""
    slots = [s for s in symbols if s.name == STATE_SYMBOL]
    require(len(slots) == 1 and slots[0]['st_size'] > 0 and slots[0]['st_value'] % 4 == 0 and
            isinstance(slots[0]['st_shndx'], int), label, 'capture slot symbol')
    size = slots[0]['st_size']
    state = elf.get_section(slots[0]['st_shndx'])
    offset = slots[0]['st_value'] - state['sh_addr']  # 0-based in the object; shared .data in boot.elf
    require(state.name == STATE_SECTION and state['sh_type'] == 'SHT_PROGBITS' and
            0 <= offset and offset + size <= state['sh_size'], label, 'capture slot inside', STATE_SECTION)
    return slots[0]['st_value'], state.data()[offset:offset + size]


def owner_data(elf, symbols):
    """The object's whole initialized .data (scope and any private state) and the scope's offset in it. No relocation may
    reach .data, so its bytes are exactly the linked initializer."""
    data = elf.get_section_by_name(STATE_SECTION)
    require(data is not None and data['sh_type'] == 'SHT_PROGBITS' and data['sh_size'] > 0, 'object has no initialized', STATE_SECTION)
    index = elf.get_section_index(STATE_SECTION)
    for section in elf.iter_sections():
        require(not (section['sh_type'] in ('SHT_REL', 'SHT_RELA') and section['sh_info'] == index),
                'object', STATE_SECTION, 'has relocations; only plain initialized state is supported')
    offset, _ = check_state(elf, symbols, 'object')
    return data.data(), offset - data['sh_addr']


def object_code(obj):
    """Read the seven real functions and their relocated words from the actual object."""
    from elftools.elf.elffile import ELFFile
    with obj.open('rb') as stream:
        elf = ELFFile(stream)
        check_mips(elf, 'object')
        require(elf['e_type'] == 'ET_REL', 'object must be relocatable')
        symbols = symbol_table(elf, 'object')
        functions = sorted(s.name for s in symbols if s['st_info']['type'] == 'STT_FUNC' and is_defined(s)
                           and s['st_info']['bind'] != 'STB_LOCAL')
        require(functions == sorted(CANDIDATES), 'object definitions', functions)
        code = {}
        for name in CANDIDATES:
            symbol, start, data = function_bytes(elf, symbols, name, 'object')
            relocated = set()
            for section in elf.iter_sections():
                if section['sh_type'] in ('SHT_REL', 'SHT_RELA') and section['sh_info'] == symbol['st_shndx']:
                    relocated.update(r['r_offset'] - start for r in section.iter_relocations())
            code[name] = (data, relocated)
        data, scope_offset = owner_data(elf, symbols)
        literals = elf.get_section_by_name('.rodata.cst4')
        require(literals is not None and literals['sh_type'] == 'SHT_PROGBITS' and not literals['sh_flags'] & 4
                and literals['sh_entsize'] == 4 and literals['sh_size'] > 0 and literals['sh_size'] % 4 == 0,
                'object literal pool is one mergeable 4-byte constant section')
        pool = literals.data()
        natives = [s for s in symbols if s.name == NATIVE_AIM]
        require(len(natives) == 1 and natives[0]['st_shndx'] == 'SHN_UNDEF', 'object native aim import')
    return code, pool, (data, scope_offset)


def linked_facts(elf_path, code, pool, owner, aim, origin):
    """Bind the candidate ELF to the actual object; read slot/literal/native facts and the image's emitted source statics
    (base_ROMOFFSET -> linked address, size). aim is the ledger aim slot; pool is the object's literal pool bytes; owner is
    the object's whole .data and the scope's offset in it; origin is the ELF's linked image origin (IMAGE_ORIGIN selected,
    FIXTURE_ORIGIN isolated), the base of each static's ROM offset. The owner's .data contribution is located from the
    linked scope minus its object offset and must hold exactly the object's bytes inside the linked .data."""
    from elftools.elf.elffile import ELFFile
    with elf_path.open('rb') as stream:
        elf = ELFFile(stream)
        check_mips(elf, 'candidate ELF')
        symbols = symbol_table(elf, 'candidate ELF')
        functions = {}
        for name in CANDIDATES:
            symbol, _, data = function_bytes(elf, symbols, name, 'candidate ELF')
            expected, relocated = code[name]
            require(len(data) == len(expected), 'linked', name, 'size differs from the actual object')
            for offset in range(0, len(data), 4):
                if offset not in relocated:
                    require(data[offset:offset + 4] == expected[offset:offset + 4], 'linked', name,
                            'instruction at +0x%X differs from the actual object' % offset)
            functions[name] = (symbol['st_value'], symbol['st_size'])
        slot, state = check_state(elf, symbols, 'candidate ELF')
        owner_bytes, scope_offset = owner
        data_address = slot - scope_offset
        linked_data = elf.get_section_by_name(STATE_SECTION)
        start = data_address - linked_data['sh_addr']
        require(data_address % 4 == 0 and 0 <= start and start + len(owner_bytes) <= linked_data['sh_size'],
                'owner .data contribution lies inside the linked', STATE_SECTION)
        require(linked_data.data()[start:start + len(owner_bytes)] == owner_bytes,
                'linked owner .data differs from the object initializer')
        literals = elf.get_section_by_name(LITERAL_SECTION)
        require(literals is not None, 'candidate ELF has no', LITERAL_SECTION)
        linked = literals.data()
        words = lambda data: {data[i:i + 4] for i in range(0, len(data), 4)}
        require(not literals['sh_flags'] & 4 and literals['sh_addr'] % 4 == 0 and 0 < len(linked) <= len(pool)
                and len(linked) % 4 == 0 and words(linked) == words(pool),
                'linked literals hold exactly the object pool words', linked.hex(), pool.hex())
        statics = {'%s_%08X' % (s.name, s['st_value'] - origin): (s['st_value'], s['st_size']) for s in symbols
                   if s['st_info']['type'] == 'STT_FUNC' and s['st_info']['bind'] == 'STB_LOCAL' and is_defined(s)
                   and s['st_value'] >= origin and elf.get_section(s['st_shndx']).name == '.text'}
        natives = [s for s in symbols if s.name == NATIVE_AIM]
        require(len(natives) == 1 and natives[0]['st_shndx'] == 'SHN_ABS' and natives[0]['st_value'] == aim,
                'native aim import must be its absolute ledger slot', hex(aim))
        return {'functions': functions, 'statics': statics, 'slot': slot, 'literal_address': literals['sh_addr'],
                'literals': linked, 'state': state, 'data_address': data_address, 'data': owner_bytes}


def candidate_text(source, extractor, functions, statics, isolated):
    """The seven candidates and, transitively, the same-image source statics their bodies call (the Trot fixture's
    mechanism): an emitted static is base + '_' + its ROM offset, so each call edge names exactly one linked static."""
    text = read(source)
    definitions = CANONICAL_DEFINITION.findall(text)
    for name in CANDIDATES:
        require(definitions.count(name) == 1, 'candidate source must define', name, 'exactly once')
    allowed = CANDIDATES + tuple(sorted(statics))
    names, todo = list(CANDIDATES), list(CANDIDATES)
    while todo:
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', extractor.extract(text, todo.pop(), allowed=allowed)):
            if callee in statics and callee not in names:
                names.append(callee)
                todo.append(callee)
    reached = tuple(name for name in names if name in statics)
    if isolated:
        require(sorted(definitions) == sorted(CANDIDATES + reached),
                'isolated fixture.c must define the seven candidates and their reached statics', definitions)
    require(NATIVE_AIM not in definitions, 'native aim import must have no generated provider body')
    bodies = []
    for name in names:
        body = extractor.extract(text, name, allowed=allowed)
        start, size = functions[name] if name in functions else statics[name]
        addresses = [int(value, 16) for value in INSTRUCTION_COMMENT.findall(body)]
        require(addresses and min(addresses) == start and max(addresses) + 4 <= start + size,
                'candidate source and ELF disagree for', name, '(stale or mismatched pair)')
        bodies.append(rename(body, name, '_candidate') if name in REPLACEMENTS else body)
    return '\n'.join(bodies), reached


def originals(raw, extractor):
    require(set(ORIGINAL_BODY_PINS) == set(REPLACEMENTS + SHARED), 'fourteen original pins required')
    found = {name: [] for name in ORIGINAL_BODY_PINS}
    for path in sorted(raw.glob('funcs_*.c')):
        text = read(path)
        for name in sorted(set(CANONICAL_DEFINITION.findall(text)) & set(found)):
            body = extractor.extract(text, name, allowed=tuple(ORIGINAL_BODY_PINS))
            digest = text_sha(body)
            require(digest == ORIGINAL_BODY_PINS[name], 'original drift', name, digest)
            found[name].append((path, body))
    for name, rows in found.items():
        require(len(rows) == 1, 'original absent/duplicate', name, [str(path) for path, _ in rows])
    text = '\n'.join(rename(found[name][0][1], name, '_original') for name in REPLACEMENTS + SHARED)
    custody = {name: {'source': str(found[name][0][0]), 'source_sha256': sha(found[name][0][0]),
                      'body_sha256': ORIGINAL_BODY_PINS[name]} for name in REPLACEMENTS + SHARED}
    return text, custody


def original_sections(original_text, raw, root):
    # Ramp constants relocate through the actual original overlay index, not a guessed base.
    relocations = {(int(index), int(offset, 16)) for index, offset in re.findall(
        r'RELOC_(?:HI|LO)16\((\d+),\s*(0[Xx][0-9a-fA-F]+)\)', original_text)}
    require(relocations == ORIGINAL_RELOCATIONS, 'original ramp relocations', sorted(relocations))
    registry = raw / 'recomp_overlays.inl'
    require(registry.is_file(), 'original overlay registry missing:', registry)
    rows = [(int(rom, 16), int(ram, 16), int(size, 16)) for rom, ram, size, index in re.findall(
        r'\{ \.rom_addr = (0x\w+), \.ram_addr = (0x\w+), \.size = (0x\w+),[^\n]*?\.index = (\d+) \}',
        read(registry)) if int(index) == ORIGINAL_SECTION_INDEX]
    require(rows == [ORIGINAL_SECTION], 'original overlay owner', rows)
    rom, base, size = ORIGINAL_SECTION
    ramp_source = root / RAMP_SOURCE
    require(ramp_source.is_file(), 'original ramp scalar source missing:', ramp_source)
    ramp_words = {int(address, 16): int(bits, 16) for address, bits in re.findall(
        r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/ \.float', read(ramp_source))}
    require(ramp_words == ORIGINAL_RAMP_WORDS, 'original ramp scalar words', ramp_words)
    require(all(base + offset in ramp_words and offset + 4 <= size for _, offset in relocations),
            'ramp relocation outside the original section')
    header = '#pragma once\n#define FPS_ORIGINAL_SECTION_COUNT %du\n' % (ORIGINAL_SECTION_INDEX + 1)
    header += '#define FPS_ORIGINAL_SECTION_INDEX %du\n#define FPS_ORIGINAL_SECTION_BASE 0x%08Xu\n' % (
        ORIGINAL_SECTION_INDEX, base)
    header += 'static constexpr uint32_t fps_ramp_addresses[]={' + ','.join(
        '0x%08Xu' % address for address in ramp_words) + '};\n'
    header += 'static constexpr uint32_t fps_ramp_words[]={' + ','.join(
        '0x%08Xu' % bits for bits in ramp_words.values()) + '};\n'
    custody = {'registry': str(registry), 'registry_sha256': sha(registry),
               'ramp_source': str(ramp_source), 'ramp_source_sha256': sha(ramp_source),
               'section': {'index': ORIGINAL_SECTION_INDEX, 'rom': hex(rom), 'base': hex(base), 'size': hex(size)},
               'ramp_words': {hex(address): hex(bits) for address, bits in ramp_words.items()}}
    return header, custody


def translate(root, obj, out, aim):
    """Optional isolated operation04 link/codegen of the actual object (WSL only); aim is the ledger aim slot."""
    require(os.name != 'nt', 'run --translate in the established WSL tool environment')
    lld = root / 'deps/LLVM-19.1.3-Windows-X64/bin/ld.lld.exe'
    recompiler = root / 'deps/N64Recomp-codegen/build/N64Recomp'
    reference = root / 'config/selected.syms.toml'
    for path in (lld, recompiler, reference):
        require(path.is_file(), 'translate tool/input missing:', path)
    write(out, 'fixture.ld', LINKER_SCRIPT % (FIXTURE_ORIGIN, aim))
    # Linux codegen paths; the Windows LLD build is reached through WSL interop.
    quote = lambda path: json.dumps(str(path).replace('\\', '/'))
    config = ('[input]\nelf_path = ' + quote(out / 'fixture.elf') + '\noutput_func_path = ' + quote(out) + '\n'
              'single_file_output = true\nstrict_patch_mode = true\nuse_absolute_symbols = true\n'
              'unpaired_lo16_warnings = false\n'
              'func_reference_syms_file = ' + quote(reference) + '\n'
              'output_binary_path = ' + quote(out / 'fixture.bin') + '\n'
              'recomp_include = ' + json.dumps('#include "recomp.h"\n#include "fixture_functions.h"') + '\n')
    write(out, 'fixture.toml', config)
    win = lambda path: subprocess.check_output(['wslpath', '-w', str(path)], text=True).strip()
    link = [str(lld), '-m', 'elf32btsmip', '-T', win(out / 'fixture.ld'), '--unresolved-symbols=ignore-all',
            '--emit-relocs', '--orphan-handling=error', win(obj), '-o', win(out / 'fixture.elf')]
    codegen = [str(recompiler), str(out / 'fixture.toml')]
    for command, log in ((link, 'link.log'), (codegen, 'codegen.log')):
        with (out / log).open('w', encoding='utf-8') as stream:
            status = subprocess.run(command, stdout=stream, stderr=subprocess.STDOUT).returncode
        require(status == 0, command[0], 'failed with', status, '; see', out / log)
    # The isolated generator writes fixture.c for fixture.elf.
    source, elf = out / 'fixture.c', out / 'fixture.elf'
    require(source.is_file() and elf.is_file(), 'isolated translate produced no fixture.c/fixture.elf')
    return source, elf, {'link': link, 'codegen': codegen}


def prepare(args):
    root_given = existing(args.root, 'dir', '--root')
    root = root_given.resolve()
    obj = existing(args.object, 'file', '--object')
    record_path = existing(args.object_record, 'file', '--object-record')
    raw = existing(args.originals, 'dir', '--originals')
    require(raw.name == 'raw' and raw.parent.name == 'baseline', 'originals must be the protected baseline/raw')
    out = args.output.absolute()
    if args.translate:
        require(args.candidate_source is None and args.candidate_elf is None and
                args.source_sha256 is None and args.elf_sha256 is None,
                '--translate builds its own isolated candidate; do not pass selected source/ELF or their digests')
        mode = 'isolated-translate'
    else:
        source = existing(args.candidate_source, 'file', '--candidate-source (no isolated fallback)')
        elf = existing(args.candidate_elf, 'file', '--candidate-elf (no isolated fallback)')
        require(source.parent == elf.parent == obj.parent == record_path.parent,
                'selected source, ELF, object and receipt must share the selected bridge directory')
        for flag, digest in (('--source-sha256', args.source_sha256), ('--elf-sha256', args.elf_sha256)):
            require(digest is not None and DIGEST.fullmatch(digest), flag,
                    'requires a lowercase 64-digit hex digest from separately accepted preparation')
        mode = 'selected-full-image'
    require(out.resolve() not in (root, raw, obj.parent, record_path.parent),
            'output must be a private fixture directory')
    out.mkdir(parents=True, exist_ok=True)
    for name in PRODUCTS + TRANSLATE_PRODUCTS:
        (out / name).unlink(missing_ok=True)
    if not args.translate:
        # Expected digests come only from root's accepted pins; never learned from these inputs.
        for label, path, expected in (('--candidate-source', source, args.source_sha256),
                                      ('--candidate-elf', elf, args.elf_sha256)):
            actual = sha(path)
            require(actual == expected, label, 'SHA-256 mismatch:', actual, '!= expected', expected)

    extractor, extractor_path = load_extractor(root)
    aim = ledger_slot(root, NATIVE_AIM)
    record = json.loads(read(record_path))
    record_pool = check_record(record, obj)
    inputs = recorded_inputs(record, (root_given, args.root.absolute(), root), root)
    code, pool, owner = object_code(obj)
    require(record_pool == pool, 'object receipt literal pool is the object\'s')
    original_text, original_custody = originals(raw, extractor)
    section_header, section_custody = original_sections(original_text, raw, root)
    commands = None
    if args.translate:
        source, elf, commands = translate(root, obj, out, aim)
    facts = linked_facts(elf, code, pool, owner, aim, FIXTURE_ORIGIN if args.translate else IMAGE_ORIGIN)
    candidate, reached = candidate_text(source, extractor, facts['functions'], facts['statics'], args.translate)

    names = set(OBJECT_IMPORTS + CALLER_IMPORTS + ORIGINAL_CALLEES + CANDIDATES + SHARED + reached)
    names |= {name + '_original' for name in REPLACEMENTS + SHARED}
    names |= {name + '_candidate' for name in REPLACEMENTS}
    fixture_facts = '#pragma once\n#define FPS_SLOT 0x%08Xu\n' % facts['slot']
    # The measured capture slot and its current linked initializer: the runner's first-use scope state.
    fixture_facts += '#define FPS_SLOT_BYTES %du\n' % len(facts['state'])
    fixture_facts += 'static constexpr uint8_t fps_slot_initial[]={' + ','.join(
        '0x%02X' % value for value in facts['state']) + '};\n'
    # The owner's whole linked .data contribution (scope plus any private initialized state) at its linked position.
    fixture_facts += '#define FPS_DATA_ADDRESS 0x%08Xu\n#define FPS_DATA_BYTES %du\n' % (facts['data_address'], len(facts['data']))
    fixture_facts += 'static constexpr uint8_t fps_data_initial[]={' + ','.join(
        '0x%02X' % value for value in facts['data']) + '};\n'
    fixture_facts += '#define FPS_LITERAL_ADDRESS 0x%08Xu\n' % facts['literal_address']
    fixture_facts += 'static constexpr uint8_t fps_literal_bytes[]={' + ','.join(
        '0x%02X' % value for value in facts['literals']) + '};\n'
    write(out, 'candidate_fixture.inc', candidate)
    write(out, 'original_fixture.inc', original_text)
    write(out, 'fixture_original_sections.h', section_header)
    write(out, 'fixture_facts.h', fixture_facts)
    write(out, 'fixture_functions.h', '#pragma once\nextern "C" {\n' + ''.join(
        'void ' + name + '(uint8_t*,recomp_context*);\n' for name in sorted(names)) + '}\n')

    written = [name for name in PRODUCTS if name != 'fixture_custody.json']
    if args.translate:
        written += [name for name in TRANSLATE_PRODUCTS if (out / name).is_file()]
    custody = {
        'status': 'FIXTURE_PREPARED_NOT_EXECUTED',
        'mode': mode,
        'root': str(root),
        'object': {'path': str(obj), 'sha256': sha(obj), 'receipt': str(record_path),
                   'receipt_sha256': sha(record_path), 'frames': record.get('frames'),
                   'compile_argv': record.get('compile_argv'), 'authored_inputs': inputs,
                   'input_literal_hex': pool.hex(), 'private': record.get('private')},
        'candidate': {'source': str(source), 'source_sha256': sha(source),
                      'expected_source_sha256': args.source_sha256, 'elf': str(elf),
                      'elf_sha256': sha(elf), 'expected_elf_sha256': args.elf_sha256,
                      'slot': hex(facts['slot']),
                      'owner_data': {'address': hex(facts['data_address']), 'bytes': len(facts['data']),
                                     'scope_offset': facts['slot'] - facts['data_address']},
                      'literal_address': hex(facts['literal_address']),
                      'linked_literal_hex': facts['literals'].hex(),
                      'statics': list(reached),
                      'native_aim': hex(aim),
                      'functions': {name: {'address': hex(start), 'size': size}
                                    for name, (start, size) in facts['functions'].items()}},
        'commands': commands,
        'originals': {'directory': str(raw), 'bodies': original_custody, **section_custody},
        'extractor': {'path': str(extractor_path), 'sha256': sha(extractor_path)},
        'outputs': {name: sha(out / name) for name in written},
        'limits': 'Fixture preparation only: not execution, full-image/provider qualification, '
                  'aiming feel or player acceptance.',
    }
    write(out, 'fixture_custody.json', json.dumps(custody, indent=2) + '\n')
    print(json.dumps({'status': custody['status'], 'mode': mode, 'originals': len(original_custody),
                      'candidates': len(CANDIDATES)}))


def check_negative(executable):
    """Pass only when --negative-swap-abi is detected at the intended assertion."""
    if not executable.is_file():
        print('FAIL first-person negative check: executable missing: %s' % executable, file=sys.stderr)
        return 1
    try:
        result = subprocess.run([str(executable), '--negative-swap-abi'], stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as error:
        print('FAIL first-person negative check: %s' % error, file=sys.stderr)
        return 1
    stdout = result.stdout.decode('utf-8', 'replace')
    stderr = result.stderr.decode('utf-8', 'replace')
    lines = [line.strip() for line in stderr.splitlines() if line.strip()]
    if result.returncode == 1 and lines == [NEGATIVE_DIAGNOSTIC] and not stdout.strip():
        print('PASS first-person negative-swap-abi: swapped native words rejected at admitted neutral capture')
        return 0
    print('FAIL first-person negative check: exit=%r stdout=%r stderr=%r' % (result.returncode, stdout, stderr),
          file=sys.stderr)
    return 1


def parse(argv):
    parser = argparse.ArgumentParser(description='Prepare the first-person operation fixture.')
    parser.add_argument('--root', type=Path, required=True, help='repository source root')
    parser.add_argument('--object', type=Path, required=True, help='actual selected modern_fps.o')
    parser.add_argument('--object-record', type=Path, required=True, help='MODERN_FPS_OBJECT_UNQUALIFIED.json')
    parser.add_argument('--originals', type=Path, required=True, help='protected baseline/raw directory')
    parser.add_argument('--output', type=Path, required=True, help='private fixture build directory')
    parser.add_argument('--candidate-source', type=Path, help='selected full-image boot.c')
    parser.add_argument('--candidate-elf', type=Path, help='matching selected full-image boot.elf')
    parser.add_argument('--source-sha256', help='accepted expected SHA-256 of --candidate-source (selected mode)')
    parser.add_argument('--elf-sha256', help='accepted expected SHA-256 of --candidate-elf (selected mode)')
    parser.add_argument('--translate', action='store_true',
                        help='isolated link/codegen of --object in WSL instead of the selected image')
    return parser.parse_args(argv)


def main(argv=None):
    argv = sys.argv[1:] if argv is None else list(argv)
    if '--check-negative' in argv:
        if len(argv) != 2 or argv[0] != '--check-negative':
            print('usage: prepare_first_person_fixture.py --check-negative EXE', file=sys.stderr)
            return 2
        return check_negative(Path(argv[1]))
    args = parse(argv)
    try:
        prepare(args)
    except FixtureError as error:
        print('FAIL first-person fixture: %s' % error, file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
