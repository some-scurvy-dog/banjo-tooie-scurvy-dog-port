"""E guest graphics frame operation (BK only): the one owned graphics_patches unit and its finite checks.

patches/graphics_patches.c (accepted E03 bytes; L1-CODE E2 drops only the helper section attribute) defines the two
complete replacements func_800A73F4 and func_800A7840 in .recomp_force_patch, two noinline source statics in the shared
ordinary .text output and one initialized bridge-check object, its first-use flag word, in .tooie_graphics_state.

compile_owner compiles that unit once through its guest_build_inputs row. It uses the image's selected MIPS flags
and the explicit HOST/PLAYER_BOUNDARY profile, then checks the object. linked checks the link. E's two replacements
follow D's sixteen in the one shared force section, before G's (prepare_overlay_callers.py). Its bounded literals and
state follow D's tail; its two statics are .text symbols. The model owner (prepare_bk_model.py) appends after E's state
and owns the final image-end proof.

Every name, size and address is measured from the actual object, link and codegen outputs. Nothing is carried over
from an earlier image, and no prefix equality with one is asserted.

The unit calls native services through typed SHN_ABS imports in the camera linker script's ledger. This module
implements, stubs and declares none of them. Original functions and data stay external reference identities.

These checks are not image qualification. The image stays GRAPHICS_UNQUALIFIED until root binds reviewed digests.
"""
import re

import toml
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

import guest_build_inputs
import prepare_render_bridge as accepted

sha = accepted.sha

UNIT = guest_build_inputs.GRAPHICS_PATCHES_UNIT
ORIGIN = 0x80801000
CEILING = 0x81000000
FORCE_SECTION = '.recomp_force_patch'
# L1-CODE E2: E's two source statics are symbols in the one shared ordinary .text output (with the Trot, FPS and G
# helpers); prepare_camera_bridge.text_linked measures that section. E appends no helper section.
HELPERS = '.text'
LITERALS = '.tooie_graphics_literals'
STATE = '.tooie_graphics_state'
LAYOUT_VERSION = 2

# The whole-image pin. Root replaces it with its measured, independently reviewed digest; never a hash computed
# from the image being checked.
UNQUALIFIED = 'GRAPHICS_UNQUALIFIED'
IMAGE_SHA256 = '45ba7256eb7a47d17647fd1dac8b04c5f4c540aad78251c9b804180f992a04f5'

# Maintained authored guest inputs: source authority. Their bytes are recorded (the compile row's declared input hashes,
# the image receipt inputs and the selected ensure manifest), never pinned here.
AUTHORED_INPUTS = ('patches/graphics_patches.c', 'patches/graphics_services.h')
# The pinned public runtime headers the source includes (a dependency-pin contract).
ACCEPTED_INPUTS = (
    ('deps/N64ModernRuntime/ultramodern/include/ultramodern/extensions.h',
     '7e04675315affed7562609babcd731b0c154d838d264d5ef3320ff251683af9b'),
    ('deps/rt64/include/rt64_extended_gbi.h',
     '4e8ac9d75aee40aac3512a0be1dc7c72140aec0638ef9238606d8d616f285794'),
)

REPLACEMENTS = list(guest_build_inputs.UNITS[UNIT].force_definitions)
# The one static used bridge-check object, E's only guest state, at its measured extent. Its first-use behavior is the u32
# flag func_800A7840 reads at +0: clear (0) in the shipped bytes makes the first frame run the bridge identity check (and,
# under PLAYER_BOUNDARY, enable the player boundary) before setting it. Only that word's initial value is held.
STATE_SYMBOL = 'tooie_graphics_bridge_checked'
FIRST_USE_FLAG_BYTES = 4
# The compiler literal pool has no byte cap: its words and bytes are measured from this run's object (the source owns
# their values); linked() holds the linked pool to those words inside the image.

# Original core data the source declares extern. D_8007BCD0 is the existing two-word pool array and D_80127658 the
# existing three-word Gfx/Mtx/Vtx cursor storage: original identities, never guest allocations.
DATA = ('D_80127658', 'D_80127632', 'D_80127634', 'D_80127650', 'D_8007BEDA', 'D_8007BCD0', 'D_8007BCE8',
        'D_8007BCD8', 'D_8007BCE0')

# Maintained selected.syms reference rows (BUILD_REFERENCE_FACTS_SOL_01): reference identity only, not original-ELF
# or executable target proof. name -> (section index, vram, bytes).
REFERENCE_SYMS = 'config/selected.syms.toml'
REFERENCE_SECTIONS = {1: ('.core1', 0x01E29B60, 0x80012030, 201552), 2: ('.core2', 0x01E5AEB0, 0x800815C0, 676208)}
REFERENCE_FUNCTIONS = {
    'func_80014F58': (1, 0x80014F58, 12),
    'func_80015410': (1, 0x80015410, 32),
    'func_80015878': (1, 0x80015878, 108),
    'func_8001A270': (1, 0x8001A270, 32),
    'func_8001A4B8': (1, 0x8001A4B8, 184),
    'func_8001BD50': (1, 0x8001BD50, 92),
    'osCreateMesgQueue': (1, 0x8002E070, 44),
    'osRecvMesg': (1, 0x8002E1F0, 312),
    'osWritebackDCache': (1, 0x8002E660, 116),
    'func_800A73F4': (2, 0x800A73F4, 400),
    'func_800A7840': (2, 0x800A7840, 220),
    'func_800A7FD4': (2, 0x800A7FD4, 404),
    'func_800A8670': (2, 0x800A8670, 104),
    'func_800A89BC': (2, 0x800A89BC, 60),
    'func_800A89F8': (2, 0x800A89F8, 12),
    'func_800A8BA8': (2, 0x800A8BA8, 44),
    'func_800A8BD4': (2, 0x800A8BD4, 248),
    'func_800A8CCC': (2, 0x800A8CCC, 52),
    'func_800A9378': (2, 0x800A9378, 108),
    'func_800A9AA4': (2, 0x800A9AA4, 84),
    'func_800B7448': (2, 0x800B7448, 1348),
    'func_800C0130': (2, 0x800C0130, 120),
    'func_800C0984': (2, 0x800C0984, 168),
    'func_800C9358': (2, 0x800C9358, 180),
    'func_800C940C': (2, 0x800C940C, 120),
    'func_800D36A8': (2, 0x800D36A8, 28),
    'func_800E4628': (2, 0x800E4628, 24),
    'func_800E7EF4': (2, 0x800E7EF4, 76),
    'func_800E82EC': (2, 0x800E82EC, 1008),
    'func_800E9F20': (2, 0x800E9F20, 316),
    'func_800EA358': (2, 0x800EA358, 12),
    'func_800EB51C': (2, 0x800EB51C, 196),
    'func_800F5184': (2, 0x800F5184, 36),
    'func_800F51A8': (2, 0x800F51A8, 36),
    'func_800FA508': (2, 0x800FA508, 256),
    'func_800FFC90': (2, 0x800FFC90, 128),
}

# Plain public OS calls: the supplied public declarations and original reference names, at their direct call sites.
OS_CALLS = {'osCreateMesgQueue': 1, 'osRecvMesg': 1, 'osWritebackDCache': 2}
OS_DISPOSITION = {
    'osCreateMesgQueue': 'BaselineBootPatch CAMERA_IDENTITY+BK_PIPELINE target alias osCreateMesgQueue=osCreateMesgQueue_recomp (existing runtime (rdram,ctx) adapter; r4/r5/r6, no r2)',
    'osRecvMesg': 'BaselineBootPatch CAMERA_IDENTITY+BK_PIPELINE target alias osRecvMesg=osRecvMesg_recomp (existing runtime (rdram,ctx) adapter; r4/r5/r6, writes r2)',
    'osWritebackDCache': 'existing BaselineBootPatch camera cache binding osWritebackDCache=osWritebackDCache_recomp',
}
# Original functions the source calls (the two replaced originals are defined by this unit).
ORIGINAL_CALLS = tuple(name for name in REFERENCE_FUNCTIONS if name not in OS_CALLS and name not in REPLACEMENTS)
# Original names that resolve to selected guest definitions in this image: D's text replacement (B7448),
# graphics_rate's E7EF4 replacement, and the existing camera_emitters.c CAM_PATCH bodies of E4628 and E9F20, which
# the actual selected ELF defines as same-image STT_FUNC in .recomp_patch (neither external nor a native service).
# This is same-image owner classification only: the original public function metadata still binds their original
# behavior. Every other original call stays external.
SELECTED_ORIGINALS = ('func_800B7448', 'func_800E7EF4', 'func_800E4628', 'func_800E9F20')
EXTERNAL_CALLS = tuple(name for name in ORIGINAL_CALLS if name not in SELECTED_ORIGINALS)

# Typed native imports, bound only by render_bridge.ld: (name, ledger slot, call sites). OSEx takes four o32 words
# a0-a3; the observations take none and owner key/phase (0/1/2). Each slot is read from the ledger.
SLOTS = guest_build_inputs.source_ledger_slots()
NATIVE_IMPORTS = tuple((name, SLOTS[name], sites) for name, sites in (
    ('osExQueueDisplaylistEvent_recomp', 1),
    ('tooie_observe_sync_returned_recomp', 1),
    ('tooie_observe_frame_boundary_recomp', 3)))
# The existing fatal import; E's sites 4 (previous arm), 5 (Gfx overflow), 6 (bridge identity), 8 (Mtx overflow)
# and 9 (Vtx overflow).
REQUIRED_STOP = ('tooie_bridge_required_stop', SLOTS['tooie_bridge_required_stop'], 5)
LEDGER_RANGE = (0x8F000000, 0x8F001000)

# Same-image guest owners the unit calls or reads; linked normally, never reclassified as native.
GUEST_FUNCTIONS = ('tooie_camera_construction_begin', 'tooie_camera_construction_end', 'tooie_shadow_reset',
                   'tooie_bk_frame_begin', 'tooie_bk_branch_submitted', 'tooie_menu_submit_current',
                   'tooie_transition_submit_current')
HOST_FUNCTIONS = ('tooie_baseline_widescreen_frame',)
GUEST_DATA = ('tooie_bk_state', 'tooie_render_bridge_state', 'tooie_camera_main', 'tooie_camera_matrix')
# Linked sections known from the existing owners; the other same-image owners are measured and recorded. Transition text:
# the transition submit entry is a symbol in the shared ordinary .text output.
KNOWN_SECTIONS = {'tooie_transition_submit_current': '.text',
                  'tooie_menu_submit_current': '.text', 'func_800B7448': FORCE_SECTION,
                  'func_800E4628': '.recomp_patch', 'func_800E9F20': '.recomp_patch',
                  'tooie_bk_state': '.tooie_bk_state', 'tooie_render_bridge_state': '.tooie_render_bridge_state',
                  'tooie_camera_main': '.tooie_camera_pools'}

RELOCATION_NAMES = {4: 'R_MIPS_26', 5: 'R_MIPS_HI16', 6: 'R_MIPS_LO16'}


def expected_imports(host):
    """The exact undefined-symbol closure of the object under the HOST selection."""
    names = (set(DATA) | set(ORIGINAL_CALLS) | set(OS_CALLS) | {name for name, _, _ in NATIVE_IMPORTS}
             | {REQUIRED_STOP[0]} | set(GUEST_FUNCTIONS) | set(GUEST_DATA))
    return (names | set(HOST_FUNCTIONS)) if host else names


def _frame(elf, symbol):
    """Frame facts of one function; refuses an indirect call, a jump table (jr other than $ra) or GP use."""
    code = elf.get_section(symbol['st_shndx']).data()[symbol['st_value']:symbol['st_value'] + symbol['st_size']]
    assert symbol['st_size'] > 0 and symbol['st_size'] % 4 == 0 and len(code) == symbol['st_size'], symbol.name
    words = [int.from_bytes(code[i:i + 4], 'big') for i in range(0, len(code), 4)]
    assert not any(w >> 26 == 0 and w & 63 == 9 for w in words), ('E adds no indirect JALR', symbol.name)
    assert not any(w >> 26 == 0 and w & 63 == 8 and (w >> 21 & 31) != 31 for w in words), (
        'E has no jump table (only jr $ra)', symbol.name)
    assert not any((w >> 26 in (15, 32, 33, 35, 36, 37, 40, 41, 43, 49, 53, 57, 61)) and
                   ((w >> 16 & 31) == 28 if w >> 26 == 15 else (w >> 21 & 31) == 28) for w in words), (
        'E GP dependency', symbol.name)
    frame = max((0x10000 - (w & 0xFFFF) for w in words if w >> 16 == 0x27BD and w & 0x8000), default=0)
    saves_ra = any(w >> 26 == 43 and (w >> 21 & 31) == 29 and (w >> 16 & 31) == 31 for w in words)
    return dict(frame=frame, saves_ra=saves_ra, bytes=symbol['st_size'])


def _object_relocations(elf):
    """Named relocation targets of the object's allocated code, by kind; refuses any other kind or section."""
    tally = {}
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
                'E relocation kind/section', applied.name, target.name, kind)
            if target.name and target['st_info']['type'] != 'STT_SECTION':
                row = tally.setdefault(target.name, {})
                row[RELOCATION_NAMES[kind]] = row.get(RELOCATION_NAMES[kind], 0) + 1
    return tally


def _object_facts(elf, host):
    unit = guest_build_inputs.UNITS[UNIT]
    syms = list(elf.get_section_by_name('.symtab').iter_symbols())
    functions = [s for s in syms if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF']
    binding = {s.name: s['st_info']['bind'] for s in functions}
    assert len(binding) == len(functions) and set(binding.values()) <= {'STB_GLOBAL', 'STB_LOCAL'}, binding
    definitions = sorted(name for name, bind in binding.items() if bind == 'STB_GLOBAL')
    private = sorted(name for name, bind in binding.items() if bind == 'STB_LOCAL')
    assert definitions == sorted(unit.public_definitions), ('E public definitions', definitions)
    assert unit.local_definitions is None, ('E source statics are measured from this object, never declared', private)
    placed = {s.name: elf.get_section(s['st_shndx']).name for s in functions}
    assert all(placed[name] == FORCE_SECTION for name in definitions), ('E force placement', placed)
    assert all(placed[name] == HELPERS for name in private), ('E helper placement', placed)
    imports = sorted({s.name for s in syms if s.name and s['st_shndx'] == 'SHN_UNDEF'})
    expected = expected_imports(host)
    assert set(imports) == expected, ('E import closure', sorted(set(imports) ^ expected))
    data = [s for s in syms if s['st_info']['type'] in ('STT_OBJECT', 'STT_COMMON', 'STT_TLS')
            and s['st_shndx'] != 'SHN_UNDEF']
    state = elf.get_section_by_name(STATE)
    # One data object rule: the state symbol alone fills its section at its measured extent.
    assert (state is not None and [(s.name, s['st_info']['type'], s['st_info']['bind'], s['st_value'], s['st_size'])
                                   for s in data] == [(STATE_SYMBOL, 'STT_OBJECT', 'STB_LOCAL', 0, state['sh_size'])]
            and elf.get_section(data[0]['st_shndx']).name == STATE), (
        'E adds exactly its one private state object', [s.name for s in data])
    sections = {s.name: dict(type=s['sh_type'], bytes=s['sh_size'], alignment=s['sh_addralign'], flags=s['sh_flags'])
                for s in elf.iter_sections() if s['sh_flags'] & 2 and s['sh_size']}
    literal = sorted(name for name in sections if name.startswith('.rodata'))
    required = {FORCE_SECTION, HELPERS, STATE}
    assert required <= set(sections) <= required | set(literal) | {'.reginfo', '.MIPS.abiflags'}, ('E sections', sections)
    assert not any(row['type'] == 'SHT_NOBITS' or row['flags'] & 0x400 for row in sections.values()), (
        'E has no BSS, common or TLS')
    for name in (FORCE_SECTION, HELPERS):
        assert sections[name]['type'] == 'SHT_PROGBITS' and sections[name]['flags'] & 6 == 6, ('E code section', name)
    words = []
    for name in literal:
        content = elf.get_section_by_name(name).data()
        assert (sections[name]['type'] == 'SHT_PROGBITS' and not sections[name]['flags'] & 4
                and len(content) % 4 == 0), ('E literals are not code', name)
        words += [int.from_bytes(content[i:i + 4], 'big') for i in range(0, len(content), 4)]
    literal_bytes = sum(sections[name]['bytes'] for name in literal)
    assert (state['sh_type'] == 'SHT_PROGBITS' and (state['sh_flags'] & 7) == 3 and state['sh_addralign'] == 4
            and state['sh_size'] >= FIRST_USE_FLAG_BYTES and state.data()[:FIRST_USE_FLAG_BYTES] == bytes(FIRST_USE_FLAG_BYTES)), (
        'E state is initialized PROGBITS whose first-use flag word is clear')
    relocations = _object_relocations(elf)
    for name in DATA + GUEST_DATA:
        assert relocations.get(name) and set(relocations[name]) <= {'R_MIPS_HI16', 'R_MIPS_LO16'}, (
            'E data reference is an absolute HI16/LO16 address', name, relocations.get(name))
    for name in expected - set(DATA) - set(GUEST_DATA):
        assert relocations.get(name) and set(relocations[name]) == {'R_MIPS_26'}, (
            'E call import is a direct R_MIPS_26 call', name, relocations.get(name))
    for name, _, sites in NATIVE_IMPORTS + (REQUIRED_STOP,):
        assert relocations[name] == {'R_MIPS_26': sites}, ('E absolute-import call sites', name, relocations[name])
    for name, sites in OS_CALLS.items():
        assert relocations[name] == {'R_MIPS_26': sites}, ('E public OS call sites', name, relocations[name])
    frames = {s.name: _frame(elf, s) for s in functions}
    for name in definitions:
        assert frames[name]['frame'] > 0 and frames[name]['saves_ra'], (
            'E replacement keeps its ordinary frame and $ra restoration', name, frames[name])
    force_order = [s.name for s in sorted((s for s in functions if s.name in definitions), key=lambda s: s['st_value'])]
    return dict(definitions=definitions, private=private, imports=imports, placement=placed,
                allocated_sections=sections, force_order=force_order, frames=frames,
                sizes={s.name: s['st_size'] for s in functions}, literal_bytes=literal_bytes,
                literal_words=[hex(w) for w in words], relocations=relocations)


def reference_rows(root):
    """The maintained selected.syms row of every original the unit calls or replaces: exactly one row each, in its
    supplied section, vram and size. Reference identity only; not original-ELF or executable target proof."""
    path = root / REFERENCE_SYMS
    sections = toml.loads(path.read_text())['section']
    rows = {}
    for name, (index, vram, size) in REFERENCE_FUNCTIONS.items():
        section_name, rom, section_vram, section_bytes = REFERENCE_SECTIONS[index]
        matches = [(sec, fn) for sec in sections for fn in sec.get('functions', []) if fn.get('name') == name]
        assert len(matches) == 1, ('E original reference row exactly once', name, len(matches))
        sec, fn = matches[0]
        assert ((sec.get('name'), sec.get('rom'), sec.get('vram'), sec.get('size'))
                == (section_name, rom, section_vram, section_bytes)
                and (fn.get('vram'), fn.get('size')) == (vram, size)), ('E original reference identity', name)
        rows[name] = dict(section=section_name, vram=hex(vram), bytes=size)
    return dict(path=REFERENCE_SYMS, sha256=sha(path), functions=rows,
                proof='maintained selected.syms reference identity only; not original-ELF or executable target proof')


def compile_owner(root, out, run, flags, win, host, player_boundary):
    """Produce and check the one graphics object from its guest_build_inputs row.

    Uses the image's selected MIPS flags and the explicit HOST (minimum_host) and PLAYER_BOUNDARY booleans.
    guest_build_inputs.produce_compiles compiles the row only when its object and depfile are not the producer's
    current success; every input, profile, object, custody and reference check here runs on a hit as well as a miss.
    Records the compile argv, profile and declared input hashes alongside the object facts, original reference rows
    and the producer's compiled flag and actual dependencies."""
    assert type(host) is bool and type(player_boundary) is bool, 'E explicit HOST/PLAYER_BOUNDARY booleans'
    for path, digest in ACCEPTED_INPUTS:
        assert sha(root / path) == digest, ('E pinned public runtime header bytes', path)
    profile = {'TOOIE_BASELINE_HOST': int(host), 'TOOIE_PLAYER_BOUNDARY': int(player_boundary)}
    for name, value in profile.items():
        inherited = [str(f) for f in flags if str(f).split('=')[0] in ('-D' + name, '-U' + name)]
        assert all(f == '-D%s=%d' % (name, value) for f in inherited), ('E profile conflicts with image flags', name, inherited)
    assert not any(str(f).startswith(('-fomit-frame-pointer', '-fno-omit-frame-pointer', '-momit-leaf-frame-pointer',
                                      '-mno-omit-leaf-frame-pointer')) for f in flags), 'E keeps ordinary frame compilation'
    row = guest_build_inputs.compile_row(root, out, UNIT, flags, win,
                                         selection={'TOOIE_BASELINE_HOST': host, 'TOOIE_PLAYER_BOUNDARY': player_boundary})
    argv = [str(x) for x in row.argv]
    assert (argv.count('-Dmips') == 1 and '-DTOOIE_BK_PIPELINE=1' in argv
            and all('-D%s=%d' % item in argv for item in profile.items())), ('E compile profile', argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    with row.object.open('rb') as stream:
        record = _object_facts(ELFFile(stream), host)
    inputs = row.input_hashes()
    for path, digest in ACCEPTED_INPUTS:
        assert inputs.get(str(root / path)) == digest, ('E declared input custody', path)
    for path in AUTHORED_INPUTS:
        assert inputs.get(str(root / path)) == sha(root / path), ('E declared authored input custody (same run)', path)
    record.update(sha256=sha(row.object), compile_argv=argv, inputs=inputs, compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']], profile=profile, host=host,
                  player_boundary=player_boundary, original_references=reference_rows(root))
    return {UNIT: record}


def force_order(record):
    """E's two replacements in their actual object order; G's four follow them in the shared force section."""
    return list(record['force_order'])


def linked(elf, prior_end, record, shared_force, *, owned):
    """E appended layout after D's tail (prior_end).

    Order: the bounded literals, then the state word, which ends E's own tail (L1-CODE E2: the two source statics are
    .text symbols, not an appended section). shared_force is the same-link attribution of the shared force section
    (prepare_camera_bridge.prepare_image): E's replacements are its own attributed members and span, wherever the link
    order places them; no neighbour or successor is read. The closing owner proves the whole image end."""
    host = record['host']
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    defined = {s.name: s for s in table
               if s.name and s['st_info']['bind'] != 'STB_LOCAL' and s['st_shndx'] != 'SHN_UNDEF'}
    force = force_order(record)
    measured, span = list(shared_force['members'].get(UNIT, ())), shared_force['spans'].get(UNIT)
    assert sorted(force) == sorted(REPLACEMENTS) and measured == force and span, (
        'E replacements are its own same-link force contribution, in object order', measured)
    force_index = elf.get_section_index(FORCE_SECTION)
    force_section = elf.get_section(force_index)
    ranges = []
    for name in force:
        symbol = defined.get(name)
        assert (symbol is not None and symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] == force_index
                and symbol['st_size'] == record['sizes'][name]), ('E linked force replacement', name)
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
    assert min(low for low, _ in ranges) == span[0] and max(high for _, high in ranges) <= span[0] + span[1], 'E force extent is its contribution span'
    # L1-CODE E2 (retires E's appended placement contract): the two source statics are symbols inside the shared
    # executable .text output; no address is derived from a neighbour. The literals and state follow D's tail directly.
    index = elf.get_section_index(HELPERS)
    assert index is not None, ('E linked section', HELPERS)
    section = elf.get_section(index)
    assert (section['sh_type'] == 'SHT_PROGBITS' and (section['sh_flags'] & 6) == 6 and section['sh_size'] > 0
            and section['sh_addr'] % 4 == 0), ('E helpers are in the executable .text output', HELPERS)
    names, local, addresses = [], {}, {}
    # .text also holds other owners' members; E's are the functions attributed to its own object contribution (owned: the
    # same-link map), so another owner's static of the same name is never one of them.
    for symbol in sorted(owned[UNIT]['functions'], key=lambda s: s['st_value']):
        assert symbol['st_info']['bind'] == 'STB_LOCAL', ('E .text members are its source statics', symbol.name)
        assert (symbol['st_value'] % 4 == 0 and section['sh_addr'] <= symbol['st_value']
                and symbol['st_value'] + symbol['st_size'] <= section['sh_addr'] + section['sh_size']), (
            'E helper is a word-aligned symbol inside .text', symbol.name, hex(symbol['st_value']))
        # Codegen names a local function name + '_' + uppercase 8-hex ROM (linked address - origin).
        generated = '%s_%08X' % (symbol.name, symbol['st_value'] - ORIGIN)
        assert symbol['st_size'] == record['sizes'].get(symbol.name) and generated not in names, generated
        names.append(generated)
        local[generated] = symbol.name
        addresses[generated] = hex(symbol['st_value'])
        ranges.append((symbol['st_value'], symbol['st_value'] + symbol['st_size']))
    assert sorted(local.values()) == sorted(record['private']), ('E helper membership: its measured source statics', local)
    helpers = dict(names=names, local_names=local, addresses=addresses)
    cursor = prior_end
    literals = elf.get_section_by_name(LITERALS)
    literal_record = None
    if record['literal_bytes']:
        assert (literals is not None and literals['sh_type'] == 'SHT_PROGBITS' and not literals['sh_flags'] & 4
                and 0 < literals['sh_size'] <= record['literal_bytes']
                and cursor <= literals['sh_addr'] < cursor + 8), 'E bounded literals follow the helpers'
        content = literals.data()
        measured = {int(word, 16) for word in record['literal_words']}
        assert (len(content) % 4 == 0
                and {int.from_bytes(content[i:i + 4], 'big') for i in range(0, len(content), 4)} <= measured), (
            'E linked literals hold only the measured words of this object')
        literal_record = dict(ram=literals['sh_addr'], size=literals['sh_size'], object_bytes=record['literal_bytes'])
        cursor = literals['sh_addr'] + literals['sh_size']
    else:
        assert literals is None or not literals['sh_size'], 'E has no literal pool'
    state_index = elf.get_section_index(STATE)
    assert state_index is not None, ('E state section', STATE)
    storage = elf.get_section(state_index)
    size = storage['sh_size']
    # Measured extent; only the first-use flag word's clear initial value is held (it decides the first frame's check).
    assert (storage['sh_type'] == 'SHT_PROGBITS' and (storage['sh_flags'] & 7) == 3 and size >= FIRST_USE_FLAG_BYTES
            and storage.data()[:FIRST_USE_FLAG_BYTES] == bytes(FIRST_USE_FLAG_BYTES) and storage['sh_addr'] % 4 == 0
            and cursor <= storage['sh_addr'] < cursor + 8), 'E initialized state with a clear first-use flag follows the literals'
    owners = [(s.name, s['st_info']['bind'], s['st_value'], s['st_size'])
              for s in table if s['st_info']['type'] == 'STT_OBJECT' and s['st_shndx'] == state_index]
    assert owners == [(STATE_SYMBOL, 'STB_LOCAL', storage['sh_addr'], size)], ('E state symbol spans its section', owners)
    # E's own component end. G appends after it and owns the final all-allocated-sections/image-end proof.
    end = storage['sh_addr'] + size
    assert end <= CEILING, 'E exceeds the reserved range'
    absolute = [s for s in table if s.name and s['st_shndx'] == 'SHN_ABS'
                and LEDGER_RANGE[0] <= s['st_value'] < LEDGER_RANGE[1]]
    slots = {s.name: s['st_value'] for s in absolute}
    assert len(slots) == len(absolute) and len(set(slots.values())) == len(slots), ('E native ledger collision', slots)
    for name, address, _ in NATIVE_IMPORTS + (REQUIRED_STOP,):
        assert slots.get(name) == address, ('E native import is its exact SHN_ABS ledger slot', name, slots.get(name))
        assert not any(s.name == name and isinstance(s['st_shndx'], int) for s in table), (
            'no guest definition behind an absolute import', name)
    same_image = {}
    for name in GUEST_FUNCTIONS + (HOST_FUNCTIONS if host else ()) + SELECTED_ORIGINALS + GUEST_DATA:
        symbol = defined.get(name)
        function = name not in GUEST_DATA
        assert symbol is not None and isinstance(symbol['st_shndx'], int), ('E same-image owner resolves', name)
        owner = elf.get_section(symbol['st_shndx'])
        assert (symbol['st_info']['type'] == ('STT_FUNC' if function else 'STT_OBJECT')
                and owner['sh_flags'] & 2 and bool(owner['sh_flags'] & 4) == function
                and ORIGIN <= symbol['st_value'] < end and KNOWN_SECTIONS.get(name, owner.name) == owner.name), (
            'E same-image owner kind/section', name, owner.name)
        same_image[name] = dict(section=owner.name, address=hex(symbol['st_value']))
    for name in EXTERNAL_CALLS + tuple(OS_CALLS) + DATA:
        assert not any(s.name == name and s['st_shndx'] != 'SHN_UNDEF' for s in table), (
            'E original reference stays external', name)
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
            if target.name in record['imports']:
                kind = RELOCATION_NAMES.get(item['r_info_type'], str(item['r_info_type']))
                row = tally.setdefault(target.name, {})
                row[kind] = row.get(kind, 0) + 1
    for name in record['imports']:
        assert tally.get(name) == record['relocations'][name], (
            'E linked relocation route equals the object', name, tally.get(name), record['relocations'][name])
    return dict(force=force, force_total=len(shared_force['names']), helpers=helpers, literals=literal_record,
                state=storage['sh_addr'], state_bytes=size, state_symbol=STATE_SYMBOL,
                prior_end=prior_end, image_end=end, host=host, player_boundary=record['player_boundary'],
                profile=dict(record['profile']),
                native_imports={name: hex(address) for name, address, _ in NATIVE_IMPORTS},
                required_stop=dict(address=hex(REQUIRED_STOP[1]), sites=REQUIRED_STOP[2]),
                ledger={name: hex(value) for name, value in sorted(slots.items())},
                same_image=same_image, external=sorted(EXTERNAL_CALLS + tuple(OS_CALLS) + DATA),
                relocations=tally)


def tables(graphics, text, text_table):
    """L1-CODE E2: E's two source statics are rows of the one authenticated shared .text table (prepare_camera_bridge
    text_table), each exactly once at its linked offset from the .text output under its ROM-suffixed codegen name. E
    emits no table of its own and filters the .text locals to its own (G's policy is another owner's)."""
    part = graphics['helpers']
    members = {row['name']: row for row in text_table['members']}
    assert text_table['section'] == HELPERS and text_table['index'] == text['index'], ('E helper table is .text', text_table['section'])
    for name in part['names']:
        row = members.get(name)
        assert row is not None and int(part['addresses'][name], 16) - text['ram'] == row['offset'], (
            'E helper is a .text table member at its linked offset', name, row)
    own = {name: source for name, source in text_table.get('local_names', {}).items() if name in part['local_names']}
    assert own == part['local_names'], ('E: its source statics are .text locals by their ROM-suffixed names', own)
    return dict(helpers=dict(section=HELPERS, names=list(part['names'])))


def _providers(text, name):
    return len(re.findall(r'^RECOMP_FUNC void %s\(' % re.escape(name), text, re.M))


def _body(text, name):
    assert _providers(text, name) == 1, ('E generated provider exactly once', name)
    # The pinned code generator ends a function with a column-zero '}' or ';}' (a final empty statement).
    match = re.search(r'^RECOMP_FUNC void %s\([^)]*\)\s*\{\n(.*?)^;?\}' % re.escape(name), text, re.M | re.S)
    assert match, ('E generated body', name)
    return match[1]


def generated(out, text, graphics):
    """Generated call routes of the four E functions.

    Checks exact absolute-import sites with no provider body, one generated provider per same-image owner and no
    copied original body. Records the measured OS call names."""
    funcs = (out / 'funcs.h').read_text()
    overlay = (out / 'recomp_overlays.inl').read_text()
    calls = {}
    for name in graphics['force'] + graphics['helpers']['names']:
        for callee in re.findall(r'\b(\w+)\(rdram, ctx\);', _body(text, name)):
            calls[callee] = calls.get(callee, 0) + 1
    for name, _, sites in NATIVE_IMPORTS + (REQUIRED_STOP,):
        assert calls.get(name, 0) == sites, ('E generated absolute-import call sites', name, calls.get(name, 0))
        assert _providers(text, name) == 0 and name not in funcs and name not in overlay, (
            'no generated provider behind an absolute import', name)
    for name in GUEST_FUNCTIONS + (HOST_FUNCTIONS if graphics['host'] else ()) + SELECTED_ORIGINALS:
        assert calls.get(name, 0) >= 1 and _providers(text, name) == 1, ('E same-image call and provider', name)
    assert graphics['host'] or not any(calls.get(name) for name in HOST_FUNCTIONS), 'HOST OFF has no widescreen call'
    for name in EXTERNAL_CALLS:
        assert _providers(text, name) == 0, ('E original stays external; no copied body', name)
    routes = {}
    for name, sites in OS_CALLS.items():
        plain, suffixed = calls.get(name, 0), calls.get(name + '_recomp', 0)
        assert plain + suffixed == sites and not (plain and suffixed), ('E public OS call route', name, plain, suffixed)
        assert _providers(text, name) == 0 and _providers(text, name + '_recomp') == 0, (
            'no duplicate OS implementation in the image', name)
        routes[name] = dict(generated_call=name if plain else name + '_recomp', sites=sites,
                            disposition=OS_DISPOSITION[name])
    return dict(calls=dict(sorted(calls.items())), os_routes=routes)


def registry_rows(out, graphics):
    """E's generated registry rows: each name exactly once, in its section slot, with no alias or restoration row."""
    hpp = (out / 'camera_registry_data.hpp').read_text()
    force = re.search(r'^#define TOOIE_TRANSITION_FORCE_SECTION (\d+)u$', (out / 'transition_selection_layout.h').read_text(), re.M)
    helper = re.search(r'^#define TOOIE_GRAPHICS_TEXT_SECTION (\d+)u$', (out / 'graphics_selection_layout.h').read_text(), re.M)
    assert force and helper, 'E registry slots are generated'
    rows = {}
    for name, slot in ([(n, int(force[1])) for n in graphics['force']]
                       + [(n, int(helper[1])) for n in graphics['helpers']['names']]):
        found = re.findall(r'baseline_boot_patch_registry::%s,([^}]*)\}' % re.escape(name), hpp)
        assert found == [str(slot)], ('E registry row: once in its slot, no alias or restoration row', name, found)
        rows[name] = slot
    return dict(force_section=int(force[1]), helpers_section=int(helper[1]), rows=rows)


def data_identity(data):
    """Each original core data name has exactly its one existing absolute owner in the data reference syms."""
    rows = {}
    for name in DATA:
        address = int(name[2:], 16)
        owners = [x for sec in data['section'] for x in sec.get('symbols', []) if x['name'] == name or x['vram'] == address]
        assert owners == [dict(name=name, vram=address)], ('E original core data keeps one identity', name, owners)
        rows[name] = hex(address)
    return rows


def layout_header(graphics, registry_section):
    """graphics_selection_layout.h: generated metadata, never guest fields.

    The shared contract words come first and are zero when unselected. The measured tuple, ranges and extents that
    camera_registry.hpp validates follow when selected."""
    selected = bool(graphics)
    lines = ['#pragma once',
             '#define TOOIE_GRAPHICS_SELECTED %du' % int(selected),
             '#define TOOIE_GRAPHICS_LAYOUT_VERSION %du' % LAYOUT_VERSION,
             '#define TOOIE_GRAPHICS_HOST %du' % (graphics['profile']['TOOIE_BASELINE_HOST'] if selected else 0),
             '#define TOOIE_GRAPHICS_PLAYER_BOUNDARY %du' % (graphics['profile']['TOOIE_PLAYER_BOUNDARY'] if selected else 0),
             '#define TOOIE_GRAPHICS_FORCE_FUNCS %du' % (len(graphics['force']) if selected else 0),
             '#define TOOIE_GRAPHICS_HELPERS_FUNCS %du' % (len(graphics['helpers']['names']) if selected else 0),
             '#define TOOIE_GRAPHICS_HELPERS_LOCALS %du' % (len(graphics['helpers']['local_names']) if selected else 0),
             '#define TOOIE_GRAPHICS_STATE 0x%08Xu' % (graphics['state'] if selected else 0),
             '#define TOOIE_GRAPHICS_STATE_BYTES %du' % (graphics['state_bytes'] if selected else 0)]
    if selected:
        # L1-CODE E2: E's statics are rows of the generic .text registry section; only its slot is restated (registry_rows).
        lines.append('#define TOOIE_GRAPHICS_TEXT_SECTION %du' % registry_section)
        literals = graphics['literals'] or dict(ram=0, size=0)
        lines.append('#define TOOIE_GRAPHICS_LITERALS 0x%08Xu' % literals['ram'])
        lines.append('#define TOOIE_GRAPHICS_LITERALS_BYTES %du' % literals['size'])
        lines.append('#define TOOIE_GRAPHICS_PRIOR_END 0x%08Xu' % graphics['prior_end'])
        lines.append('#define TOOIE_GRAPHICS_IMAGE_END 0x%08Xu' % graphics['image_end'])
    return '\n'.join(lines) + '\n'
