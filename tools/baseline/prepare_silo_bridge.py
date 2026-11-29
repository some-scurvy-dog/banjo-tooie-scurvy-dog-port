"""Explicit held Silo guest candidate; accepted eight-body preparer is unchanged."""
import argparse
import json
import re
import subprocess
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import prepare_render_bridge as accepted
import guest_build_inputs
import prepare_codegen_fp

sha, win = accepted.sha, accepted.win
PAIR = ['func_80101808', 'func_800DE448']
SETTERS = ['func_8008B10C', 'anctrl_setSmoothTransition']
LEAF_FUNCTIONS = ['func_800DD998']
LEAF_CALLEES = {'mlMtx_get_stack_pointer', 'func_80018BB4', 'mlMtxApply',
                'func_8010F070', 'osVirtualToPhysical'}
LIFECYCLE_FUNCTIONS = ['func_80092898', 'func_800F3880']
LIFECYCLE_CALLEES = set('_babackpack_entrypoint_9 func_800936E8 func_80093700 func_800AE020 func_800AE080 func_800E09B8 func_800AE6FC func_800DBFF8 func_800EFD24 func_80093370 func_8009337C func_80093230 func_800931AC func_80092778 func_80092864 func_80098E64 heap_free'.split())
FUNCTIONS = accepted.FUNCTIONS + SETTERS + LEAF_FUNCTIONS + LIFECYCLE_FUNCTIONS
HELPER = 'tooie_silo_preflight'
PLAYER_HELPERS = ['tooie_player_begin', 'tooie_player_bone_push', 'tooie_player_bone_pop', 'tooie_player_leaf_begin', 'tooie_player_leaf_end', 'tooie_player_end']
ACTOR_HELPERS = ['tooie_actor_palette_begin', 'tooie_actor_palette_end']
# BK pipeline helpers (BK generic owner/root/bone tag, graph, sort, attachment, shadow, native-seam policy and option-box
# text), in the player helper section; resident state is in its own .tooie_bk_state. P3c: this set is never restated. It is
# derived from its one declaration, the BK_HELPER definitions of the bk role's source (guest_build_inputs.SILO_BK_ROLE:
# bk_pipeline.c) with its declared bk_*.inc fragments expanded in place, in source order. The compiled object checks it in
# both directions: compile_objects requires the bk object to define exactly these functions in this order, and
# prepare_camera_bridge requires each in the player helper section. The one owner-count tripwire is
# tests/bk_helper_set_contract_test.py (BK_HELPER_OWNER_COUNT).
def bk_helper_definitions(root):
    """P3c: the BK helper names, in source order, from the bk role's declared guest source under root."""
    unit = guest_build_inputs.camera_role(guest_build_inputs.SILO_BK_ROLE)
    declared = sorted(Path(path).name for path in unit.local_headers if path.endswith('.inc'))
    included = []

    def expand(path):
        def include(match):
            included.append(match.group(1))
            return expand(Path(path).parent / match.group(1))
        return re.sub(r'^#include "(bk_\w+\.inc)"$', include, (Path(root) / path).read_text(encoding='utf-8'), flags=re.M)

    source = expand(unit.source)
    assert sorted(included) == declared, ('the bk role source includes exactly its declared .inc fragments', sorted(included), declared)
    definitions = re.findall(r'^BK_HELPER\b', source, re.M)
    names = re.findall(r'^BK_HELPER\s+\w+\s+(tooie_bk_\w+)\s*\(', source, re.M)
    assert names and len(names) == len(definitions) == len(set(names)), ('every BK_HELPER definition is one unique tooie_bk_ function', len(definitions), len(names))
    return names


BK_HELPERS = bk_helper_definitions(Path(__file__).resolve().parents[2])
# The text scope and traversal entry call the camera-owned predicate (camera_state.c .tooie_camera_eligibility).
BK_IMPORTS = {'func_800A89F8', 'func_800EB854', 'func_800DE2A4', 'D_80132ED0', 'D_80135450', 'D_8012C948',
              'D_8012C964', 'D_8012C968', 'D_8012C978', 'D_8012C838', 'D_8012CA11', 'D_8012CF8C',
              'D_80127674', 'D_8012D500', 'D_8012D558', 'tooie_render_bridge_state', 'tooie_camera_state',
              'tooie_camera_main_admitted'}
# B4 in the BK selection: (calls, data) retired from these owners. Retired calls must be absent;
# an import may disappear only if it is one of these names; every remaining import stays closed.
BK_RETIRED = {
    'bone': ({'tooie_player_bone_push', 'tooie_player_bone_pop', 'tooie_npc665_bone_push', 'tooie_npc665_bone_pop',
              'tooie_backpack621_bone_push', 'tooie_backpack621_bone_pop'},
             {'tooie_npc665_state', 'tooie_backpack621_state'}),
    'pair': ({'baseline_npc665_end_checked', 'tooie_player_secondary_begin', 'func_80100368'},
             {'tooie_npc665_state'}),
}
# The five BK states: (section, owned object, alignment, header). Each extent is its one owned object's measured st_size.
# The shared bk_pipeline.h sizeof contracts (state layout1, shadow layout2) are checked where they are read
# (camera_registry.hpp TOOIE_BK_STATE_LINKED_BYTES, the fixtures' sizeof asserts). The header is the runtime-facing
# magic/layout discriminator ('BKP1', 'BKC1', 'BKS1' layout 2, L14-VR03 'BKT1'), and for the float producer the actual
# fixed-point identity matrix (bk_float.inc). A zero-filled suffix is not a second initializer authority.
BK_STATES = (
    ('.tooie_bk_state', 'tooie_bk_state', 4, bytes.fromhex('424b503100000001')),
    ('.tooie_bk_float', 'tooie_bk_float', 8,
     bytes.fromhex('00010000000000000000000100000000' + '00000000000100000000000000000001') + bytes(32)),
    ('.tooie_bk_cut', 'tooie_bk_cut', 4, bytes.fromhex('424b433100000001')),
    ('.tooie_bk_shadow', 'tooie_bk_shadow', 4, bytes.fromhex('424b533100000002')),
    ('.tooie_bk_text', 'tooie_bk_text', 4, bytes.fromhex('424b543100000001')),
)


def bk_state_extents(elf):
    """{owner: (address, bytes, linked bytes)} of the five BK states in the bk object or the linked image: each section
    is loaded, writable, initialized PROGBITS owned by exactly its one named object, which spans it from its start
    (st_size == sh_size), aligned, and begins with its header."""
    table = list(elf.get_section_by_name('.symtab').iter_symbols())
    extents = {}
    for section_name, owner, alignment, header in BK_STATES:
        index = elf.get_section_index(section_name)
        assert index is not None, ('BK state section', section_name)
        section = elf.get_section(index)
        objects = [s for s in table if s['st_info']['type'] == 'STT_OBJECT' and s['st_shndx'] == index]
        data = section.data()
        assert (section['sh_type'] == 'SHT_PROGBITS' and section['sh_flags'] & 7 == 3
                and [s.name for s in objects] == [owner] and objects[0]['st_value'] == section['sh_addr']
                and objects[0]['st_size'] == section['sh_size'] >= len(header)
                and section['sh_addr'] % alignment == 0 and section['sh_addralign'] >= alignment
                and data[:len(header)] == header), \
            ('BK state is its one owned initialized object with its header', section_name)
        extents[owner] = (section['sh_addr'], section['sh_size'], data)
    return extents


HELPERS = [HELPER] + PLAYER_HELPERS + ACTOR_HELPERS
GENERATED_FUNCTIONS = FUNCTIONS[:5] + PLAYER_HELPERS + ACTOR_HELPERS + FUNCTIONS[5:6] + [HELPER] + FUNCTIONS[6:8] + SETTERS + LEAF_FUNCTIONS + LIFECYCLE_FUNCTIONS
RENDER_DATA = {'D_80132ED0','D_8007BCD0','D_8007BCD8','D_8007BCE8','D_8007BCF0',
               'D_8007BEDA','D_8012C948','D_8012C838','D_8012CF8C','D_8012CEC4',
               'D_8012CA11','D_8012C968','D_8012CE58','D_80135450','D_80136EE0',
               'D_80135490','D_801354B0','D_801354DC','D_8012C960',
               'D_80124740','D_8012C820','D_8012C824','D_8012C840','D_8012C850','D_8012CA18','D_80136E70'}
# Accepted draw-boundaries image; the maintained player recipe has none and binds the camera image pin instead.
HONEY_REFERENCE = 'build/windows-dev/baseline/render-bridge-draw-boundaries'


def symbols(elf):
    return {s.name: s for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}


def relocations(elf):
    syms = elf.get_section_by_name('.symtab')
    return [(r['r_offset'], r['r_info_type'], syms.get_symbol(r['r_info_sym']).name)
            for sec in elf.iter_sections() if isinstance(sec, RelocationSection)
            and sec.name in {'.rel.recomp_patch', '.rel.text.silo_preflight', '.rel.silo_helper', '.rel.text.player_boundary', '.rel.player_helper', '.rel.text.actor_palette', '.rel.actor_helper'} for r in sec.iter_relocations()]


def compile_objects(root, output, run, cpu_root=False, cpu625=False, lifecycle_only=False, npc665=False, shared=False, backpack621=False, hand862=False, talon_trot_toggle=False, honey_reference=HONEY_REFERENCE, required_stop=False, player_secondary=False, secondary_admit=False, bk_pipeline=False, bridge_only=False):
    assert all(type(x) is bool for x in (cpu_root,cpu625,lifecycle_only,npc665,shared,backpack621,hand862,talon_trot_toggle,player_secondary,secondary_admit,bk_pipeline))
    # P4b: the BK-off PC[8] secondary owner (player_secondary.c) is retired; L06b-5: BK labels the split player itself.
    assert not player_secondary and not secondary_admit, 'The BK-off PC[8] secondary owner is retired'
    assert not bk_pipeline or shared, 'BK pipeline joins only the current player composition'
    assert type(required_stop) is bool and (not required_stop or (shared and cpu_root))
    assert not hand862 or (cpu_root and backpack621), 'Hand862 is compiled only into the selected actor-palette 621 composition'
    assert honey_reference is None or type(honey_reference) is str
    assert type(bridge_only) is bool and not (bridge_only and (cpu_root or shared or lifecycle_only)), 'the Honey comparison object is the standalone bridge alone'
    # B2: guest_build_inputs owns each role's source, object, log and whole command (the Silo flags, then the role's
    # additions); the expected definitions and closed imports below remain this recipe's validation.
    compiler = guest_build_inputs.guest_compiler(root)
    assert sha(compiler) == '6ac72dac3eb54eb7f807b0c4428c8a61cf73fe77d00be8aec8bc07ab94cdcf23'
    flags = guest_build_inputs.silo_flags(root, win, cpu625=cpu625, npc665=npc665, backpack621=backpack621,
                                          talon_trot_toggle=talon_trot_toggle, shared=shared, bk_pipeline=bk_pipeline)
    # The composition's boolean selections; each role reads exactly the ones it declares.
    selection = {'TOOIE_BRIDGE_REQUIRED_STOP': required_stop, 'TOOIE_ACTOR_PALETTE': cpu_root,
                 'TOOIE_PLAYER_SECONDARY': player_secondary, 'TOOIE_PLAYER_SECONDARY_ADMIT': secondary_admit,
                 'TOOIE_HAND862': hand862}
    # The selected roles in compile order, each with the definitions its object must define.
    owners = {'bridge': accepted.BRIDGE_FUNCTIONS,
              'bone': ['func_800DCF48', HELPER],
              'pair': PAIR, 'silo': SETTERS,
              'player': PLAYER_HELPERS,
              'actor': ACTOR_HELPERS,
              'leaf': LEAF_FUNCTIONS,
              'lifecycle': LIFECYCLE_FUNCTIONS}
    if bk_pipeline:
        owners['bk']=BK_HELPERS
    if cpu_root and not shared:
        owners={'actor':owners['actor'],'pair':owners['pair']}
    if shared:
        owners.pop('bridge')
    if cpu_root:
        actor_definitions=ACTOR_HELPERS[:1]
        # L06b-7: the BK image builds no actor CPU root (its DEFA0 transport is BK-off only).
        # L06b-8: nor the feather helper; BK's DD024 takes the BK list node instead.
        if not bk_pipeline:
            actor_definitions=actor_definitions+['tooie_actor_cpu_root_begin','tooie_actor_feather_leaf_id']
        actor_definitions=actor_definitions+ACTOR_HELPERS[1:]
        owners['actor']=actor_definitions
    if lifecycle_only:
        owners={'lifecycle':owners['lifecycle']}
    # Camera Honey containment compares only the Silo-off render_bridge.c object.
    if bridge_only:
        owners={'bridge':owners['bridge']}
    receipt = {}
    state={'tooie_render_bridge_state'}
    owner_data={'D_80132ED0','D_80135450','D_80136EE0'}
    expected_imports={'pair':accepted.PAIR_CALLEES|{'func_800A89F8','func_800EB854','tooie_player_begin','tooie_player_end','tooie_actor_palette_end'}|{'D_8012C948'}|owner_data|state,
                      'bone':accepted.BONE_CALLEES|{'func_80104248','func_80100368','tooie_player_bone_push','tooie_player_bone_pop'}|
                          (RENDER_DATA-{'D_80135490','D_801354B0','D_801354DC','D_8012C960','D_80124740','D_8012C820','D_8012C824','D_8012C840','D_8012C850','D_8012CA18','D_80136E70'})|state,
                      'silo':{'D_80135450'}|state,
                      'player': {'func_800AE080','func_800A89F8','func_800EB854',
                          'D_80135490','D_801354B0','D_8012C948',
                          'D_8012C838','D_8012C968','D_8012CF8C','D_8007BCD0',
                          'D_8007BEDA','D_8007BCE8','D_8007BCF0'}|state,
                      'leaf': LEAF_CALLEES|{'D_8012C960','D_8012CEC4','tooie_player_leaf_begin','tooie_player_leaf_end'},
                      'lifecycle': LIFECYCLE_CALLEES|state|({'tooie_cpu625_retire'} if cpu625 and not bk_pipeline else set()),
                      'actor': set('D_8007BCD0 D_8007BCD8 D_8007BCE8 D_8007BCF0 D_8007BEDA D_80124740 D_8012C820 D_8012C824 D_8012C838 D_8012C840 D_8012C850 D_8012C948 D_8012C968 D_8012CA18 D_8012CE58 D_8012CEC4 D_8012CF8C D_80132ED0 D_80135450 D_80136E70 D_80136EE0 func_800AE080 func_80100368 func_80104148 func_80104200'.split())|state}
    if cpu_root and not bk_pipeline:expected_imports['actor'].add('D_8012C960')  # L06b-8: feather helper only
    if cpu_root and npc665:
        expected_imports['pair'].add('func_80100368')
        if not bk_pipeline:expected_imports['actor']|={'func_80100094','func_800A89F8','func_800EB854'}  # title53 CPU-root route only
    if required_stop:expected_imports['actor'].add('tooie_bridge_required_stop')
    if npc665:
        # L06c-1/L06c-2: the BK image links no sidecar or checked END, so no BK object may name either.
        if not bk_pipeline:
            for name in ('pair','bone','silo','actor'):
                expected_imports[name].add('tooie_npc665_state')
            expected_imports['pair'].add('baseline_npc665_end_checked')
        expected_imports['bone']|={'tooie_npc665_bone_push','tooie_npc665_bone_pop'}
        expected_imports['leaf']|={'tooie_render_bridge_state','tooie_npc665_leaf_begin','tooie_npc665_leaf_end'}
    if backpack621 and not bk_pipeline:
        # L06c-3: the BK image links no 621 state or helper, so no BK object may name them (L06b-2/L06b-6).
        expected_imports['bone']|={'tooie_backpack621_state','tooie_backpack621_bone_push','tooie_backpack621_bone_pop'}
        expected_imports['leaf']|={'tooie_backpack621_state','tooie_backpack621_leaf_begin','tooie_backpack621_leaf_end'}
        expected_imports['lifecycle'].add('tooie_backpack621_retire')  # L06b-6
    if talon_trot_toggle:expected_imports['lifecycle'].add('tooie_trot_toggle_retire')
    if bk_pipeline:
        # Bone and pair call the BK helpers; bone also advances the BK traversal words directly.
        expected_imports['bone']|={'tooie_bk_state','tooie_bk_set_model_matrix_group','tooie_bk_pop_model_matrix_group'}
        expected_imports['pair']|={'tooie_bk_actor_draw_begin','tooie_bk_scope_end','tooie_bk_de448_begin','tooie_bk_de448_end'}
        # L07a: palette begin reads the current BK owner (open_group 2 when it matches). P2: it compares the published Mtx
        # base with the resident camera_state.o row (an undefined data reference resolved in this same link; not an
        # original ROM symbol or a native import).
        expected_imports['actor']|={'tooie_bk_state','tooie_camera_matrix'}
        expected_imports['bk']=set(BK_IMPORTS)
        # The leaf's BK list node supersedes the row leaf labels in this path.
        expected_imports['leaf']=LEAF_CALLEES|{'D_8012C960','D_8012CEC4','tooie_bk_list_begin','tooie_bk_list_end'}
    # B2: build this invocation's selected rows in owners order and make one producer call. The full per-object validation
    # below runs on each aligned result, hit or miss. On a failed group a later compiler object may exist before an earlier
    # validator rejects.
    rows = [(name, definitions, guest_build_inputs.silo_row(root, output, name, flags, win, selection)) for name, definitions in owners.items()]
    produced_rows = guest_build_inputs.produce_compiles(root, [row for _, _, row in rows], run)
    assert len(produced_rows) == len(rows), ('Silo producer results', len(rows), len(produced_rows))
    for (name, definitions, row), produced in zip(rows, produced_rows):
        obj = row.object
        command = list(row.argv)
        with obj.open('rb') as stream:
            elf = ELFFile(stream); syms = symbols(elf)
            assert elf.elfclass == 32 and not elf.little_endian and elf['e_machine'] == 'EM_MIPS'
            actual = [n for n,s in syms.items() if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
            assert actual == definitions, (name,actual)
            imports = {n for n,s in syms.items() if s['st_shndx']=='SHN_UNDEF'}
            if name in expected_imports and bk_pipeline and name in BK_RETIRED:
                retired_calls, retired_data = BK_RETIRED[name]
                assert imports <= expected_imports[name] and not imports & retired_calls and \
                    expected_imports[name] - imports <= retired_calls | retired_data, ('B4 closed imports', name, imports, expected_imports[name])
            elif name in expected_imports: assert imports==expected_imports[name], ('closed imports',name,imports,expected_imports[name])
            if name == 'silo': assert imports <= {'tooie_render_bridge_state','D_80135450'}|({'tooie_npc665_state'} if npc665 and not bk_pipeline else set()), imports
            if name == 'bone':
                allocated_extras = {'.text.silo_preflight'}
            elif name == 'player':
                allocated_extras = {'.text.player_boundary'}
            elif name == 'bk':
                allocated_extras = {'.text.player_boundary','.tooie_bk_state','.tooie_bk_float','.tooie_bk_cut','.tooie_bk_shadow','.tooie_bk_text'}
            elif name == 'actor':
                # Supported ordinary .data in the BK actor (the selected image's .data marker links it and selected_state_tail
                # attributes it); the carrier/BK-off routes link no ordinary actor data.
                allocated_extras = {'.text.actor_palette'} | ({'.data'} if bk_pipeline else set())
            else:
                allocated_extras = set()
            for sec in elf.iter_sections():
                assert not (sec['sh_flags']&2 and sec['sh_size'] and sec.name not in
                            {'.recomp_patch','.tooie_render_bridge_state','.reginfo','.MIPS.abiflags'} | allocated_extras), (name,sec.name)
            if name in ('player','bk'):
                text_section_name = '.text.player_boundary'
            elif name == 'actor':
                text_section_name = '.text.actor_palette'
            else:
                text_section_name = '.recomp_patch'
            text = elf.get_section_by_name(text_section_name).data()
            if name == 'bone':
                executable_sections = {'.recomp_patch', '.text.silo_preflight'}
            elif name in ('player','bk'):
                executable_sections = {'.text.player_boundary'}
            elif name == 'actor':
                executable_sections = {'.text.actor_palette'}
            else:
                executable_sections = {'.recomp_patch'}
            for sec in elf.iter_sections():
                if not (sec['sh_flags'] & 4 and sec['sh_size']): continue
                assert sec.name in executable_sections
                section_bytes=sec.data()
                for i in range(0,sec['sh_size'],4):
                    word=int.from_bytes(section_bytes[i:i+4],'big')
                    assert not (word>>26==0 and word&63 in {0x1a,0x1b,0x34,0x0d}), ('division/trap opcode',name,sec.name,i,hex(word))
            assert all(r[1] in (2,4,5,6) for r in relocations(elf)), ('executable relocation closure',name)
            ordinary_data = elf.get_section_by_name('.data')
            if ordinary_data is not None and ordinary_data['sh_size']:
                # Supported ordinary data, the same rule as C's generic owner: loaded, writable, never executable. Its
                # relocation kinds are the closure above and its references the closed imports; the linked bytes,
                # ownership and transport are the image's (selected_state_tail), never a pointer-target list here.
                assert ordinary_data['sh_type'] == 'SHT_PROGBITS' and ordinary_data['sh_flags'] & 7 == 3, ('ordinary .data', name)
            if name == 'bk':
                # The five states: owned initialized objects, measured extents, header discriminators (BK_STATES).
                bk_state_extents(elf)
                # R_MIPS_26 encodes both named JAL calls and assembler-local J branches.
                # A section-symbol J is accepted only within its exact originating function.
                for relsec in elf.iter_sections():
                    if not isinstance(relsec, RelocationSection): continue
                    relsyms = elf.get_section(relsec['sh_link'])
                    code = elf.get_section(relsec['sh_info'])
                    for rel in relsec.iter_relocations():
                        if rel['r_info_type'] != 4: continue
                        offset = rel['r_offset']
                        assert code.name == '.text.player_boundary' and offset % 4 == 0 and offset + 4 <= code['sh_size'], 'BK control relocation extent'
                        word = int.from_bytes(code.data()[offset:offset+4], 'big')
                        target = relsyms.get_symbol(rel['r_info_sym'])
                        if word >> 26 == 3:
                            assert target.name in {'func_800A89F8','func_800EB854','func_800DE2A4','tooie_bk_root_end','tooie_bk_scope_end','tooie_bk_set_model_matrix_group','tooie_bk_pop_model_matrix_group','tooie_camera_main_admitted'} and word & 0x3FFFFFF == 0, ('BK helper call closure',offset,target.name)
                        else:
                            jump_owners = []
                            for candidate in syms.values():
                                if candidate['st_info']['type'] != 'STT_FUNC':
                                    continue
                                if candidate['st_shndx'] != relsec['sh_info']:
                                    continue
                                if not (candidate['st_value'] <= offset < candidate['st_value'] + candidate['st_size']):
                                    continue
                                jump_owners.append(candidate)
                            destination = target['st_value'] + ((word & 0x3FFFFFF) << 2)

                            assert (word >> 26 == 2
                                    and target['st_info']['type'] == 'STT_SECTION'
                                    and target['st_shndx'] == relsec['sh_info']), ('BK same-function local J',offset,target.name,hex(destination))
                            assert len(jump_owners) == 1, ('BK same-function local J',offset,target.name,hex(destination))
                            if __debug__:
                                jump_owner = jump_owners[0]
                                assert (jump_owner.name in BK_HELPERS
                                        and jump_owner['st_value'] <= destination < jump_owner['st_value'] + jump_owner['st_size']), ('BK same-function local J',offset,target.name,hex(destination))
            if name == 'silo':
                assert all(int.from_bytes(text[i:i+4],'big')>>26 != 17 for i in range(0,len(text),4)), 'setter COP1'
            if name == 'pair':
                calls = [r for r in relocations(elf) if r[2]=='func_800DE448']
                assert calls and all(c[1]==4 for c in calls)
                assert all(int.from_bytes(text[c[0]:c[0]+4],'big')>>26==3 for c in calls), 'every pair boundary must use JAL'
            if name == 'bridge' and honey_reference:
                with (root/honey_reference/'bridge.o').open('rb') as old_stream:
                    old=ELFFile(old_stream)
                    assert text==old.get_section_by_name('.recomp_patch').data(), 'Honey object text changed'
                    assert relocations(elf)==relocations(old), 'Honey object relocations changed'
            frames = {}
            for function in definitions:
                symbol = syms[function]
                section=elf.get_section(symbol['st_shndx'])
                instructions = section.data()[symbol['st_value']:symbol['st_value']+symbol['st_size']]
                adjustments = [int.from_bytes(instructions[i:i+4],'big') & 0xffff
                               for i in range(0,len(instructions),4)
                               if int.from_bytes(instructions[i:i+4],'big') >> 16 == 0x27bd]
                frames[function] = max((0x10000-v for v in adjustments if v & 0x8000), default=0)
            if name == 'bone' and not npc665 and not backpack621:
                assert frames=={'func_800DCF48':48, HELPER:56}, ('exact measured object frames',frames)
                assert sha(obj)=='7356a8f35224811c6fc8f5b730988fac05a003ca1d94c852dd174b0ef4dcf8a3', 'measured bone object changed'
                helper=syms[HELPER]; assert helper['st_info']['bind']=='STB_GLOBAL'
                code=elf.get_section(helper['st_shndx']).data()[helper['st_value']:helper['st_value']+helper['st_size']]
                assert __import__('hashlib').sha256(code).hexdigest()=='eb5c7f47930974014df369080ef90cd7b731aa9d06e9724d520ff0c3fa216fd9', 'retained Silo helper body changed'
                prologues=[i for i in range(0,len(code),4) if int.from_bytes(code[i:i+4],'big')==0x27BDFFC8]
                assert prologues==[0x1C0], ('helper shrinkwrapped frame',prologues)
                calls=[r for r in relocations(elf) if r[2]==HELPER]
                assert len(calls)==1 and calls[0][1:]==(4,HELPER), ('sole direct helper JAL',calls)
            receipt[name] = dict(sha256=sha(obj), definitions=actual, imports=sorted(imports),text_bytes=len(text))
            receipt[name]['frames'] = frames
            receipt[name]['compile_argv']=[str(x) for x in command]
            receipt[name]['inputs']=row.input_hashes()
            if name == 'pair': receipt[name]['pair_boundary_JAL_sites'] = [c[0] for c in calls]
            receipt[name]['compiled']=produced['compiled']
            receipt[name]['dependencies']=[str(path) for path in produced['dependencies']]
    (output/'OBJECT_BINDING.json').write_text(json.dumps(receipt,indent=2)+'\n')
    return receipt


def main():
    if not __debug__:  # also false when PYTHONOPTIMIZE is set
        raise SystemExit('prepare_silo_bridge.py: required validation uses assert; run without -O and with PYTHONOPTIMIZE unset')
    parser=argparse.ArgumentParser();parser.add_argument('--root',type=Path,required=True);parser.add_argument('--objects',action='store_true')
    parser.add_argument('--bridge-object',action='store_true',help='Only the standalone bridge.o that camera Honey containment compares; no other owner object, no image')
    parser.add_argument('--no-prior-honey',action='store_true',help='Maintained recipe: no historical draw-boundaries image; the camera image pin binds the result');args=parser.parse_args()
    if args.bridge_object and args.objects:parser.error('--bridge-object excludes --objects')
    root=args.root.resolve();output=root/'build/windows-dev/baseline/render-bridge-silo-candidate';output.mkdir(exist_ok=True)
    # Clean pinned source and build-tree identity plus the stages' product pins; not a proof of binary origin.
    generator=root/'deps/N64Recomp-codegen/build/N64Recomp'
    if prepare_codegen_fp.verify_generator(root)['executable']!=str(generator.resolve()):
        raise ValueError(f'the original generator is not {generator}')
    def run(command,label):
        with (output/label).open('w') as log:subprocess.run(list(map(str,command)),cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
    honey_reference=None if args.no_prior_honey else HONEY_REFERENCE
    if args.objects:compile_objects(root,output,run,honey_reference=honey_reference);print('objects',sha(output/'OBJECT_BINDING.json'))
    elif args.bridge_object:compile_objects(root,output,run,honey_reference=honey_reference,bridge_only=True);print('bridge object',sha(output/'bridge.o'))


if __name__=='__main__':main()
