"""D (BK only): the complete reviewed option-box menu, sprite, UI model and text operations of the camera image.

guest_build_inputs owns the five translation units (menu_state, menu_patches, sprite_patches, ui_model_patches,
text_patches): source, object, unit flags, include roots, declared inputs and public, force and local definitions.
prepare_camera_bridge links their objects beside the transition C objects and registers them the same way. This
module keeps only the D checks:

* compile_owner compiles each unit once from guest_build_inputs.compile_row and checks its object: exact
  definitions, private source statics, imports, placement, allocated sections, initialized PROGBITS state, and no
  indirect call, jump table or GP use.
* force_order gives D's sixteen replacements in linked order. They share the one exact .recomp_force_patch output
  section after transition C's four; prepare_camera_bridge.transition_linked checks that section.
* linked checks D's helper code as the owner-filtered last block of the shared .text output (MENU-text), then the
  layout appended after the transition C tail, in render_bridge.ld order: the bounded literals, the three states.
* bind_original_data binds the three fxdialog BSS aliases to their original overlay section.
* layout_header writes menu_selection_layout.h: the shared contract words, then the registry section tuples.

The sixteen replaced originals keep their ordinary original raw rows: never omitted, ignored, aliased or restored,
and no native hook. The BootPatch archive interposes them by name. Every original function and data item stays
external; no original table or asset is copied. A new whole image is MENU_UNQUALIFIED until root measures and
reviews it."""
import re

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

import guest_build_inputs
import prepare_render_bridge as accepted

sha = accepted.sha

MENU_STATE = guest_build_inputs.MENU_STATE_UNIT
MENU_PATCHES = guest_build_inputs.MENU_PATCHES_UNIT
SPRITE_PATCHES = guest_build_inputs.SPRITE_PATCHES_UNIT
UI_MODEL_PATCHES = guest_build_inputs.UI_MODEL_PATCHES_UNIT
TEXT_PATCHES = guest_build_inputs.TEXT_PATCHES_UNIT
UNITS = guest_build_inputs.MENU_UNITS
# Units whose private statics are measured from their own object, never declared.
MEASURED_PRIVATE = (MENU_STATE, MENU_PATCHES, SPRITE_PATCHES, UI_MODEL_PATCHES, TEXT_PATCHES)

ORIGIN = 0x80801000
CEILING = 0x81000000
FORCE_SECTION = '.recomp_force_patch'
LAYOUT_VERSION = 1

# The whole-image pin. Root replaces it with its measured, independently reviewed digest; never a hash computed
# from the image being checked.
UNQUALIFIED = 'MENU_UNQUALIFIED'
IMAGE_SHA256 = '0699b518a24a322cd3a2fd756b7f20eeee4ecd999e6b5053c555b1871bfc0c27'

# D's full replacements, units in render_bridge.ld order (menu, sprite, UI model, text).
REPLACEMENTS = [name for unit in UNITS for name in guest_build_inputs.UNITS[unit].force_definitions]

# Each unit's attributed object helper section (menu_state.h, menu_patches.c, ui_model_patches.c). A compiler-outlined
# source static of any unit is plain .text. MENU-text: render_bridge.ld places all of them in the shared ordinary .text
# output (its last five inputs: menu state, menu patches, sprite, text, then UI model); D appends no executable section
# and takes no registry slot of its own.
HELPER_SECTION = {MENU_STATE: '.tooie_menu_helpers', MENU_PATCHES: '.tooie_menu_helpers',
                  UI_MODEL_PATCHES: '.tooie_ui_helpers'}
TEXT = '.text'
# D's .text owner names: its non-force exports and the declared source statics (MEASURED_PRIVATE units declare none: theirs are measured).
TEXT_PUBLIC = tuple(name for unit in UNITS for name in guest_build_inputs.UNITS[unit].public_definitions
                    if name not in guest_build_inputs.UNITS[unit].force_definitions)
TEXT_LOCAL = frozenset(name for unit in UNITS for name in (guest_build_inputs.UNITS[unit].local_definitions or ()))
LITERALS = '.tooie_menu_literals'
# No byte cap: the linked pool is read-only data no larger than the five objects' measured .rodata inputs (equal
# constants and strings may merge), inside the image.
# Explicitly initialized port state, PROGBITS aligned 4, in linked order after the literals:
# (key, section, owner unit). Sizes are measured from the current object/link; the menu continuity size contract is the
# guest header (menu_state.h) and its native reader (issue_evidence_guest.hpp), and first-use values are fixture-owned.
STATES = (('state', '.tooie_menu_state', MENU_STATE),
          ('scope_state', '.tooie_menu_scope', MENU_PATCHES),
          ('ui_state', '.tooie_ui_state', UI_MODEL_PATCHES))

# The exact undefined-symbol closure of each object: original calls and data, and same-image guest names. An
# original that already has a selected guest definition (DF944, E30E0, B798C, ...) resolves to it by ordinary
# linkage; linked() records which ones did.
IMPORTS = {
    MENU_STATE: frozenset(),
    MENU_PATCHES: frozenset('''
        func_80800000_gcnewoption func_8080103C_gcnewoption gcnewoption_entrypoint_40
        _gczoombox_entrypoint_2 _gczoombox_entrypoint_28 _gczoombox_entrypoint_29 _gczoombox_entrypoint_38
        _gldbstring_entrypoint_0 _gldbstring_entrypoint_2 _gldialog_entrypoint_0 _glintrosyncDll_entrypoint_5
        _fxdialog_entrypoint_0 _fxdialog_entrypoint_1 _fxdialog_entrypoint_2 _fxdialog_entrypoint_3
        _fxdialog_entrypoint_4 func_80800E44_gczoombox func_8080156C_gczoombox
        func_800A8184 func_800A819C func_800B798C func_800B7A98 func_800B7ADC func_800B7B2C func_800B7B38
        func_800B7B8C func_800D674C func_800D8FF8 func_800DA298 func_800DF410 func_800DF41C func_800DF944
        func_800DFFA0 func_800E2554 func_800E257C func_800E30E0 func_800EFA4C func_801040D0
        B_80800290_fxdialog B_808002A0_fxdialog B_808002A4_fxdialog
        tooie_bk_state tooie_bk_menu_model_begin tooie_bk_menu_model_end tooie_bk_text_scope
        tooie_camera_main_admitted tooie_menu_frame tooie_menu_initialize tooie_menu_retire tooie_menu_enter
        tooie_menu_leave tooie_menu_occurrence tooie_menu_invalidate_active tooie_menu_identity
        tooie_menu_emitted tooie_menu_submitted tooie_menu_active'''.split()),
    SPRITE_PATCHES: frozenset('''
        func_800E42F0 func_800E1DF4 func_800E2DF0 func_800EFA4C func_80019CD4 func_800191F8 mlMtxRotRoll
        mlMtxScale_xyz mlMtxApply func_800E2180 func_800E22F0 func_800E4640 func_800AF5FC D_8012D470
        tooie_bk_state tooie_bk_set_model_matrix_group tooie_bk_pop_model_matrix_group
        tooie_menu_sprite_buffers tooie_menu_emitted'''.split()),
    UI_MODEL_PATCHES: frozenset('''
        func_800E42F0 func_800EFA4C func_800A89F8 func_800A8AF0 func_800EFD24 func_800DF830 func_800DF440
        func_800DE498 func_800E4640 widescreen_enabled tooie_bk_state tooie_menu_model_gated
        tooie_camera_main_admitted tooie_bk_menu_model_begin tooie_bk_menu_model_end'''.split()),
    TEXT_PATCHES: frozenset('''
        vector_new vector_push_back vector_free vector_size vector_begin vector_end vector_clear
        func_800B5FE4 func_800B60C0 func_800B5C10 func_800B71F4 func_800B7174 func_800B7A98 func_800D35BC
        func_800D3724 func_800DC178 func_800E7188 func_800E7694 func_800E76A4 func_800E7778 func_800E7828
        func_800E7988 func_800E79E8 func_800E7A4C D_80128180 D_801281A4 D_801281B0 D_8011A620
        tooie_bk_text_freed tooie_bk_text_pushed tooie_bk_text_enter tooie_bk_text_record
        tooie_bk_text_draw_glyph tooie_bk_text_close'''.split()),
}

# Original fxdialog BSS (A7 dialog.c B_80800290_fxdialog and its +0x10/+0x14 aliases), bound to the original
# overlay section 717 at BSS-relative offsets past its 0x290 file-backed extent, as the selected original
# relocations already use them. Never absolute 8080xxxx data, never patch BSS.
FXDIALOG_SECTION = dict(name='.fxdialog', index=717, rom=0x02128180, vram=0x80800000, size=0x290)
FXDIALOG_BSS_BYTES = 0x20
FXDIALOG_DATA = {'B_80800290_fxdialog': 0x80800290, 'B_808002A0_fxdialog': 0x808002A0,
                 'B_808002A4_fxdialog': 0x808002A4}
# Original fixed core data, absolute in data section 0 (prepare_camera_bridge's absolute list adds them).
ABSOLUTE_DATA = ('D_8011A620', 'D_80128180', 'D_801281A4', 'D_801281B0', 'D_8012D470')
# Already bound unconditionally by prepare_camera_bridge.
EXISTING_ABSOLUTE_DATA = ('widescreen_enabled',)


def _check_tables():
    """Pure consistency of the finite tables above; reads no file."""
    if set(IMPORTS) != set(UNITS) or len(set(REPLACEMENTS)) != len(REPLACEMENTS):
        raise RuntimeError('prepare_bk_menu: unit or replacement tables are inconsistent')
    if len(set(TEXT_PUBLIC)) != len(TEXT_PUBLIC) or set(TEXT_PUBLIC) & TEXT_LOCAL:
        raise RuntimeError('prepare_bk_menu: D .text owner names are not distinct')
    data = {name for names in IMPORTS.values() for name in names
            if name.startswith(('D_', 'B_')) or name in EXISTING_ABSOLUTE_DATA}
    if data != set(FXDIALOG_DATA) | set(ABSOLUTE_DATA) | set(EXISTING_ABSOLUTE_DATA):
        raise RuntimeError('prepare_bk_menu: data imports differ from their original bindings')


_check_tables()


def _frame(elf, symbol):
    """Frame bytes of one function; refuses an indirect call, a jump table (jr other than $ra) or GP use."""
    code = elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value'] + symbol['st_size']]
    words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]
    assert symbol['st_size'] > 0 and symbol['st_size'] % 4 == 0, symbol.name
    assert not any(w >> 26 == 0 and w & 63 == 9 for w in words), ('D adds no indirect JALR', symbol.name)
    assert not any(w >> 26 == 0 and w & 63 == 8 and (w >> 21 & 31) != 31 for w in words), \
        ('D has no jump table (only jr $ra)', symbol.name)
    assert not any((w >> 26 in (15, 32, 33, 35, 36, 37, 40, 41, 43)) and
                   ((w >> 16 & 31) == 28 if w >> 26 == 15 else (w >> 21 & 31) == 28) for w in words), \
        ('D GP dependency', symbol.name)
    return max((0x10000 - (w & 0xFFFF) for w in words if w >> 16 == 0x27BD and w & 0x8000), default=0)


def _local_calls(elf, functions):
    """Callees of every function of one object, in call-site address order. R_MIPS_26 resolution is
    prepare_bk_model._object_relocations': section or function symbol value plus encoded addend. A JAL reaches exactly
    one function start of this object or one named undefined global; a J stays in its function; any other or uncovered
    call form is refused."""
    members, calls, sites = {}, {s.name: [] for s in functions}, set()
    for symbol in sorted(functions, key=lambda s: s['st_value']):
        members.setdefault(symbol['st_shndx'], []).append(symbol)
    for rows in members.values():
        assert all(a['st_value'] + a['st_size'] <= b['st_value'] for a, b in zip(rows, rows[1:])), 'D object functions disjoint'
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection) or not elf.get_section(section['sh_info'])['sh_flags'] & 4:
            continue
        index, table = section['sh_info'], elf.get_section(section['sh_link'])
        code = elf.get_section(index).data()
        for item in sorted(section.iter_relocations(), key=lambda r: r['r_offset']):
            if item['r_info_type'] != 4:
                continue
            offset, target = item['r_offset'], table.get_symbol(item['r_info_sym'])
            owner = [s for s in members.get(index, ()) if s['st_value'] <= offset < s['st_value'] + s['st_size']]
            assert len(owner) == 1 and (index, offset) not in sites, ('D call inside one function', index, offset)
            word = int.from_bytes(code[offset:offset + 4], 'big')
            destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)
            if target['st_shndx'] == 'SHN_UNDEF':
                assert (word >> 26 == 3 and not word & 0x3FFFFFF and target.name
                        and target['st_info']['bind'] == 'STB_GLOBAL'), ('D import call is a named JAL', owner[0].name)
                calls[owner[0].name].append(target.name)
            elif word >> 26 == 2:
                assert (target['st_shndx'] == index and owner[0]['st_value'] <= destination
                        < owner[0]['st_value'] + owner[0]['st_size']), ('D same-function J only', owner[0].name)
            else:
                callee = [s for s in members.get(target['st_shndx'], ()) if s['st_value'] == destination]
                assert word >> 26 == 3 and len(callee) == 1, ('D JAL reaches one owned function start', owner[0].name)
                calls[owner[0].name].append(callee[0].name)
            sites.add((index, offset))
    for index, rows in members.items():
        code = elf.get_section(index).data()
        for symbol in rows:
            for offset in range(symbol['st_value'], symbol['st_value'] + symbol['st_size'], 4):
                word = int.from_bytes(code[offset:offset + 4], 'big')
                assert not (word >> 26 == 1 and (word >> 16 & 31) in (16, 17, 18, 19)), ('D branch-and-link', symbol.name)
                assert word >> 26 not in (2, 3, 29) or (index, offset) in sites, ('D uncovered call form', symbol.name, offset)
    return calls


def _object_facts(elf, unit_id):
    unit = guest_build_inputs.UNITS[unit_id]
    helper = HELPER_SECTION.get(unit_id)
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    binding = {s.name: s['st_info']['bind'] for s in functions}
    assert len(binding) == len(functions) and set(binding.values()) <= {'STB_GLOBAL', 'STB_LOCAL'}, (unit_id, binding)
    definitions = [s.name for s in functions if binding[s.name] == 'STB_GLOBAL']
    private = [s.name for s in functions if binding[s.name] == 'STB_LOCAL']
    imports = {s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'}
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert sorted(definitions) == sorted(unit.public_definitions), (unit_id, definitions)
    if unit_id in MEASURED_PRIVATE:
        assert unit.local_definitions is None, ('D privates are measured from their own object', unit_id)
    else:
        assert set(private) <= unit.local_definitions, ('D private helpers stay the source statics', unit_id, private)
    assert imports == IMPORTS[unit_id], (unit_id, sorted(imports ^ IMPORTS[unit_id]))
    for name, section in placed.items():
        if name in unit.force_definitions:
            allowed = {FORCE_SECTION}
        elif binding[name] == 'STB_GLOBAL':
            allowed = {helper}
        else:
            allowed = {helper, '.text'}
        assert section in allowed, ('D placement', unit_id, name, section)
    data = [s for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
            and s['st_shndx'] != 'SHN_UNDEF']
    assert all(s['st_info']['type'] == 'STT_OBJECT' and s['st_info']['bind'] == 'STB_LOCAL'
               and s['st_shndx'] != 'SHN_COMMON' for s in data), ('D state stays private initialized data', unit_id)
    sections = {s.name: {'type': s['sh_type'], 'bytes': s['sh_size'], 'alignment': s['sh_addralign'],
                         'flags': s['sh_flags']}
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    literal = {name for name in sections if name.startswith('.rodata')}
    required = (({FORCE_SECTION} if unit.force_definitions else set()) | ({helper} if helper else set())
                | {section for _, section, owner in STATES if owner == unit_id})
    assert required <= set(sections) <= required | literal | {'.text', '.reginfo', '.MIPS.abiflags'}, (unit_id, sections)
    assert not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values()), \
        ('D has no BSS, common or TLS', unit_id)
    assert not any(sections[name]['flags'] & 4 for name in literal), ('D literals are not code', unit_id)
    for _, section_name, owner in STATES:
        if owner != unit_id:
            continue
        state = elf.get_section_by_name(section_name)
        assert (state['sh_type'] == 'SHT_PROGBITS' and (state['sh_flags'] & 7) == 3 and state['sh_addralign'] == 4
                and state['sh_size'] > 0), \
            ('D initialized PROGBITS state', unit_id, section_name)
    force_order = [s.name for s in sorted((s for s in functions if s.name in unit.force_definitions),
                                          key=lambda s: s['st_value'])]
    rom_data = 0
    for section in elf.iter_sections():
        if not isinstance(section, RelocationSection):
            continue
        table = elf.get_section(section['sh_link'])
        for item in section.iter_relocations():
            target = table.get_symbol(item['r_info_sym'])
            if target.name in FXDIALOG_DATA:
                assert item['r_info_type'] in (5, 6) and target['st_shndx'] == 'SHN_UNDEF', \
                    ('ROM-qualified original fxdialog data reference', unit_id, target.name)
                rom_data += 1
    return dict(definitions=definitions, private=private, imports=sorted(imports), placement=placed,
                allocated_sections=sections, force_order=force_order,
                frames={symbol.name: _frame(elf, symbol) for symbol in functions},
                literal_bytes=sum(sections[name]['bytes'] for name in literal), rom_data_relocations=rom_data,
                **({'local_calls': _local_calls(elf, functions)} if unit_id in MEASURED_PRIVATE else {}))


def compile_owner(root, out, run, flags, win):
    """Produce and check the five D objects, each from its guest_build_inputs row, with the image's selected MIPS
    flags, one unit at a time in UNITS order. guest_build_inputs.produce_compiles compiles a row only when its object
    and depfile are not the producer's current success; _object_facts checks each object on a hit as well as a miss,
    before the next unit is produced. Records definitions, private helpers, imports, placement, sections, frames, the
    compile argv, the owner's declared source/header hashes and the producer's compiled flag and actual dependencies."""
    records = {}
    for unit_id in UNITS:
        row = guest_build_inputs.compile_row(root, out, unit_id, flags, win)
        (result,) = guest_build_inputs.produce_compiles(root, [row], run)
        with row.object.open('rb') as stream:
            record = _object_facts(ELFFile(stream), unit_id)
        record.update(sha256=sha(row.object), compile_argv=[str(x) for x in row.argv], inputs=row.input_hashes(),
                      compiled=result['compiled'], dependencies=[str(path) for path in result['dependencies']])
        records[unit_id] = record
    return records


def force_order(records):
    """D's sixteen replacements in linked order: units in render_bridge.ld order, each in its object order."""
    return [name for unit in UNITS for name in records[unit]['force_order']]


def linked(elf, prior_end, records, owned):
    """MENU-text: D's helper code is the shared .text output's members attributed to the D objects' contributions (owned:
    prepare_camera_bridge.owned_functions, from the same-link map); then the layout appended after the transition C
    tail (prior_end): the bounded literals, then the three initialized states. Every name, size and address is read from
    this link; no address is derived from a neighbour or from a position in .text."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    result = {}
    index = elf.get_section_index(TEXT)
    assert index is not None, ('D linked section', TEXT)
    section = elf.get_section(index)
    assert (section['sh_type'] == 'SHT_PROGBITS' and (section['sh_flags'] & 6) == 6 and section['sh_size'] > 0
            and section['sh_addr'] + section['sh_size'] <= prior_end), ('D helpers are in .text before the C tail', TEXT)
    private = [name for unit in UNITS for name in records[unit]['private']]
    owner = {(s.name, s['st_value']): unit for unit in UNITS for s in owned[unit]['functions']}
    members = sorted((s for unit in UNITS for s in owned[unit]['functions']), key=lambda s: s['st_value'])
    assert members, 'D helpers are attributed .text members of the D objects'
    names, local, addresses, units = [], {}, {}, {unit: [] for unit in UNITS}
    for symbol in members:
        assert (symbol['st_size'] > 0 and symbol['st_value'] % 4 == 0 and section['sh_addr'] <= symbol['st_value']
                and symbol['st_value'] + symbol['st_size'] <= section['sh_addr'] + section['sh_size']), symbol.name
        generated = symbol.name
        if symbol['st_info']['bind'] == 'STB_LOCAL':
            # Codegen names a local function name + '_' + uppercase 8-hex ROM (linked address - origin).
            generated = '%s_%08X' % (symbol.name, symbol['st_value'] - ORIGIN)
            local[generated] = symbol.name
        assert generated not in names, generated
        names.append(generated)
        addresses[generated] = symbol['st_value']
        units[owner[(symbol.name, symbol['st_value'])]].append(generated)
    assert all(a['st_value'] + a['st_size'] <= b['st_value'] for a, b in zip(members, members[1:])), 'D pairwise disjoint'
    assert sorted(set(names) - set(local)) == sorted(TEXT_PUBLIC), (TEXT, names)
    assert sorted(local.values()) == sorted(private), (TEXT, local)
    result['helpers'] = dict(names=names, local_names=local, addresses=addresses, units=units, index=index,
                             start=members[0]['st_value'], end=members[-1]['st_value'] + members[-1]['st_size'],
                             ranges=[extent for unit in UNITS for extent in owned[unit]['ranges']])
    cursor = prior_end
    literal_bytes = sum(records[unit]['literal_bytes'] for unit in UNITS)
    literals = elf.get_section_by_name(LITERALS)
    result['literals'] = None
    if literal_bytes:
        assert (literals and literals['sh_type'] == 'SHT_PROGBITS' and not literals['sh_flags'] & 4
                and 0 < literals['sh_size'] <= literal_bytes
                and cursor <= literals['sh_addr'] < cursor + 8), 'D bounded literals'
        result['literals'] = dict(ram=literals['sh_addr'], size=literals['sh_size'], object_bytes=literal_bytes)
        cursor = literals['sh_addr'] + literals['sh_size']
    else:
        assert not literals or not literals['sh_size'], 'D has no literal pool'
    sizes = {}
    for key, section_name, _ in STATES:
        index = elf.get_section_index(section_name)
        assert index is not None, ('D state section', section_name)
        storage = elf.get_section(index)
        size = sizes[key] = storage['sh_size']
        assert (storage['sh_type'] == 'SHT_PROGBITS' and (storage['sh_flags'] & 7) == 3 and size > 0), \
            ('D initialized writable state', section_name)
        assert storage['sh_addr'] % 4 == 0 and cursor <= storage['sh_addr'] < cursor + 8, ('D state order', section_name)
        owners = [s for s in table if s['st_info']['type'] == 'STT_OBJECT' and s['st_shndx'] == index]
        assert (owners and min(s['st_value'] for s in owners) == storage['sh_addr']
                and max(s['st_value'] + s['st_size'] for s in owners) == storage['sh_addr'] + size), \
            ('D state symbols span exactly the state', section_name)
        result[key] = storage['sh_addr']
        cursor = storage['sh_addr'] + size
    assert cursor <= CEILING, 'D exceeds the reserved range'
    for unit in UNITS:
        for name in records[unit]['imports']:
            if name.startswith('tooie_'):
                assert name in defined and isinstance(defined[name]['st_shndx'], int), \
                    ('D same-image guest name resolves', name)
            elif name in FXDIALOG_DATA or name in ABSOLUTE_DATA or name in EXISTING_ABSOLUTE_DATA:
                assert name not in defined, ('D original data stays external', name)
    predicate = defined.get('tooie_camera_main_admitted')
    assert predicate and elf.get_section(predicate['st_shndx']).name == '.tooie_camera_eligibility', \
        'D calls the actual camera predicate owner'
    overrides = sorted({name for unit in UNITS for name in records[unit]['imports']
                        if not name.startswith('tooie_') and name in defined})
    assert all(defined[name]['st_info']['type'] == 'STT_FUNC' and isinstance(defined[name]['st_shndx'], int)
               for name in overrides), ('D original calls resolve to selected guest definitions', overrides)
    rom_data = 0
    for section_name in [FORCE_SECTION, TEXT]:
        rel = elf.get_section_by_name('.rel' + section_name)
        if not rel:
            continue
        symtab = elf.get_section(rel['sh_link'])
        for item in rel.iter_relocations():
            # MENU-text: .text is shared; only relocation sites inside D's helper extent are this owner's.
            if section_name == TEXT and not any(low <= item['r_offset'] < high for low, high in result['helpers']['ranges']):
                continue
            target = symtab.get_symbol(item['r_info_sym'])
            if target.name in FXDIALOG_DATA:
                assert item['r_info_type'] in (5, 6) and target['st_shndx'] == 'SHN_UNDEF', \
                    ('ROM-qualified original fxdialog data reference', target.name)
                rom_data += 1
    expected = sum(records[unit]['rom_data_relocations'] for unit in UNITS)
    assert expected > 0 and rom_data == expected, ('fxdialog data references stay original imports', rom_data, expected)
    result.update(force=force_order(records), prior_end=prior_end, image_end=cursor,
                  state_bytes=sizes['state'], scope_bytes=sizes['scope_state'], ui_state_bytes=sizes['ui_state'],
                  rom_data_relocations=rom_data, guest_overrides=overrides)
    return result


def bind_original_data(data, reference):
    """Bind the three fxdialog BSS aliases to the original overlay section 717 in the codegen data symbols. They
    never become absolute section-0 globals and no patch BSS duplicates them. `reference` is the selected
    reference section list (config/selected.syms.toml)."""
    identity = FXDIALOG_SECTION
    matches = [(index, section) for index, section in enumerate(reference)
               if section['name'] == identity['name'] or section.get('rom') == identity['rom']]
    assert (len(matches) == 1 and matches[0][0] == identity['index']
            and all(matches[0][1][k] == identity[k] for k in ('name', 'rom', 'vram', 'size'))), \
        ('D fxdialog reference section', [(i, s['name']) for i, s in matches])
    bss = identity['vram'] + identity['size']
    for name, address in FXDIALOG_DATA.items():
        assert bss <= address < bss + FXDIALOG_BSS_BYTES, ('fxdialog BSS-relative offset', name)
        assert not any(x['name'] == name for sec in data['section'] for x in sec.get('symbols', [])), \
            ('D duplicate fxdialog data owner', name)
        assert not any(x['vram'] == address for x in data['section'][0].get('symbols', [])), \
            ('D absolute fxdialog data conflict', name)
    owners = [sec for sec in data['section'] if sec.get('name') == identity['name'] or sec.get('rom') == identity['rom']]
    assert len(owners) <= 1 and data['section'][0] not in owners, 'D unique ROM-qualified fxdialog section'
    rows = [dict(name=name, vram=address) for name, address in FXDIALOG_DATA.items()]
    if owners:
        assert all(owners[0].get(k) == identity[k] for k in ('name', 'rom', 'vram', 'size')), \
            ('D conflicting fxdialog section', owners[0])
        owners[0].setdefault('symbols', []).extend(rows)
    else:
        data['section'].append(dict(name=identity['name'], rom=identity['rom'], vram=identity['vram'],
                                    size=identity['size'], symbols=rows))


def layout_header(menu, registry_section):
    """menu_selection_layout.h. The shared contract words come first; unselected addresses and sizes are zero.
    The measured section tuples, counts and extents that camera_registry.hpp validates follow when selected."""
    sizes = dict(state=menu['state_bytes'], scope_state=menu['scope_bytes'], ui_state=menu['ui_state_bytes']) if menu else {}
    lines = ['#pragma once',
             '#define TOOIE_MENU_SELECTED %du' % int(bool(menu)),
             '#define TOOIE_MENU_LAYOUT_VERSION %du' % LAYOUT_VERSION]
    for address, size, key in (('TOOIE_MENU_STATE', 'TOOIE_MENU_STATE_BYTES', 'state'),
                               ('TOOIE_MENU_SCOPE_STATE', 'TOOIE_MENU_SCOPE_BYTES', 'scope_state'),
                               ('TOOIE_UI_STATE', 'TOOIE_UI_STATE_BYTES', 'ui_state')):
        lines.append('#define %s 0x%08Xu' % (address, menu[key] if menu else 0))
        lines.append('#define %s %du' % (size, sizes[key] if menu else 0))
    lines.append('#define TOOIE_MENU_FORCE_FUNCS %du' % (len(menu['force']) if menu else 0))
    if menu:
        # MENU-text: D's helpers are rows of the generic .text registry slot (registry_section); START/END are the
        # owner's member extent in .text, not a section tuple.
        part = menu['helpers']
        lines.append('#define TOOIE_MENU_TEXT_START 0x%08Xu' % part['start'])
        lines.append('#define TOOIE_MENU_TEXT_END 0x%08Xu' % part['end'])
        lines.append('#define TOOIE_MENU_TEXT_FUNCS %du' % len(part['names']))
        lines.append('#define TOOIE_MENU_TEXT_LOCALS %du' % len(part['local_names']))
        lines.append('#define TOOIE_MENU_TEXT_SECTION %du' % registry_section)
        literals = menu['literals'] or dict(ram=0, size=0)
        lines.append('#define TOOIE_MENU_LITERALS 0x%08Xu' % literals['ram'])
        lines.append('#define TOOIE_MENU_LITERALS_BYTES %du' % literals['size'])
        lines.append('#define TOOIE_MENU_PRIOR_END 0x%08Xu' % menu['prior_end'])
        lines.append('#define TOOIE_MENU_IMAGE_END 0x%08Xu' % menu['image_end'])
    return '\n'.join(lines) + '\n'
