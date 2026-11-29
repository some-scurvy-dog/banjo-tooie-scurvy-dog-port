"""Qualify the FPS owner: the whole player update caller, five firstp replacements and one capture provider."""
import hashlib, json
from elftools.elf.elffile import ELFFile
from prepare_cpu625 import facts
import guest_build_inputs

# The aim import's slot value comes from the render_bridge.ld ledger, never restated here.
SLOTS=guest_build_inputs.source_ledger_slots()

# Six .recomp_patch replacements: five bs/firstp bodies and the whole core2 player update func_800991B0, which
# calls the capture provider directly between bakey_update and bastick_update (the retired 0x80099220 hook).
BODIES=['func_80804848_bsfirstp','func_80808E78_bsfirstp','func_808099B4_bsfirstp',
        'func_808069FC_bsfirstp','func_80806928_bsfirstp','func_800991B0']
HELPERS=['tooie_modern_fps_capture']
IMPORTS=set('func_800EA05C func_800A9CAC func_80091E80 tooie_baseline_first_person_aim '
    'func_80804488_bsfirstp func_808045FC_bsfirstp _baeggcursor_entrypoint_10 '
    'func_80801928_bsfirstp func_80801DC0_bsfirstp func_808023A0_bsfirstp '
    'func_80808DB0_bsfirstp func_80809D24_bsfirstp func_80800830_bsfirstp '
    'func_80808EF0_bsfirstp func_80802F20_bsfirstp func_80809A10_bsfirstp '
    'func_80809A7C_bsfirstp func_8080682C_bsfirstp func_808068E8_bsfirstp '
    'func_80809D94_bsfirstp func_80013728 func_800F122C func_80806AD0_bsfirstp '
    'bakey_getControllerIndex bastick_getX bastick_getY'.split())
# The original core2 callees of the whole player update func_800991B0 (A7 src/core2/1E72180.c:279-410), all
# present in config/selected.syms.toml. func_80091E80 is shared with the capture provider.
PLAYER_UPDATE_IMPORTS=set('func_800EA068 func_800DA298 func_80091E80 func_80092AB0 func_80099970 func_8009CF04 '
    'bastatetimerlist_update func_800A0DDC bakey_update bastick_update bainput_update func_8009AD78 '
    '_baduo_entrypoint_13 func_8009E83C func_8008E454 func_8009B590 _batranslate_entrypoint_4 func_8009C25C '
    'func_8009561C func_80095C94 func_8009BF34 baroll_update func_8009D088 func_80091110 baanim_update '
    'func_800A2060 func_800987CC func_80090A4C func_800951F4 _badust_entrypoint_13 func_8009C08C func_8008E6F0 '
    '_bahold_entrypoint_3 func_800A10A0 func_8009BDE4 func_800A3A80 func_800A4B08 func_80094864 '
    '_badeathmatch_entrypoint_3 _bacough_entrypoint_5 _baeggcursor_entrypoint_11 _bainvisible_entrypoint_6 '
    '_bamum_entrypoint_3 _bafpctrl_entrypoint_15 _basquash_entrypoint_4 _bashoes_entrypoint_13 func_80093448 '
    'func_800A2534 func_800D3E40 func_8008DAA8 func_8008E124 func_800A18E8 func_80091F30 func_800989E4'.split())
IMPORTS|=PLAYER_UPDATE_IMPORTS
# Frames and the literal pool are measured from the current object (no frame or pool-byte pin): the pool is one mergeable
# 4-byte constant section (.rodata.cst4) reached only by the HI16/LO16 kinds checked below, and the linked pool holds
# exactly its words (LLD may merge equal entries). Translated behavior is the first-person fixture's.
# No accepted image: the former five-body pin no longer describes this object. Every current first_person_aim
# route also selects flap_flip_landing and the HOST/BK composition, whose whole-image pin supersedes this one
# (prepare_camera_bridge.py image pin selection). A route that reaches this value refuses on the mismatch.
QUALIFIED_IMAGE_SHA256='NO-ACCEPTED-FPS-ONLY-IMAGE'
# The one admitted indirect call: func_800991B0 runs the PlayerState+0xB8 deferred callback (original
# 0x80099518 jalr $v1). Recompiled patch code dispatches a JALR through the runtime function lookup
# (N64Recomp LOOKUP_FUNC), which accepts only $ra as the link register. Every other FPS function stays
# JALR-free. The value is the byte offset of that JALR inside the function.
# Measured from the pinned-compiler modern_fps.o on 2026-11-07 (link register $ra).
QUALIFIED_JALR_OFFSETS={'func_800991B0':[880]}

def compile_owner(root,out,run,flags,win):
    unit=guest_build_inputs.MODERN_FPS_UNIT
    assert set(guest_build_inputs.definitions(unit))==set(BODIES+HELPERS)
    row=guest_build_inputs.compile_row(root,out,unit,flags,win)
    obj=row.object
    command=list(row.argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    record=facts(obj)
    record['compile_argv']=[str(x) for x in command]
    record['inputs']=row.input_hashes()
    record['inputs'].update({str(p):hashlib.sha256(p.read_bytes()).hexdigest()
        for p in (root/guest_build_inputs.OWNER,root/'tools/baseline/prepare_modern_fps.py')})
    record['compiled'] = result['compiled']
    record['dependencies'] = [str(path) for path in result['dependencies']]
    with obj.open('rb') as stream:
        elf=ELFFile(stream)
        assert elf.elfclass==32 and not elf.little_endian and elf['e_machine']=='EM_MIPS'
        # MIPS-II architecture, o32 ABI, and the n32 bit clear.
        assert elf['e_flags']&0xF0000000==0x10000000
        assert elf['e_flags']&0xF000==0x1000
        assert not elf['e_flags']&0x20
        symbols=list(elf.get_section_by_name('.symtab').iter_symbols())
        # The declared public names are the object's globals; its source statics are measured (ordinary .text).
        defined=[s for s in symbols if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
        private=sorted(s.name for s in defined if s['st_info']['bind']=='STB_LOCAL')
        assert {s.name for s in defined if s['st_info']['bind']!='STB_LOCAL'}==set(BODIES+HELPERS),record['definitions']
        assert set(record['imports'])==IMPORTS,record['imports']
        for symbol in defined:
            section=elf.get_section(symbol['st_shndx'])
            assert section.name==('.recomp_patch' if symbol.name in BODIES else '.text')
            start=symbol['st_value']-section['sh_addr']
            code=section.data()[start:start+symbol['st_size']]
            words=[int.from_bytes(code[n:n+4],'big') for n in range(0,len(code),4)]
            # SPECIAL opcode 0 with funct 9 is JALR. Only the qualified position of QUALIFIED_JALR_OFFSETS is admitted.
            jalr_offsets=[4*n for n,w in enumerate(words) if w>>26==0 and w&63==9]
            expected_jalr=QUALIFIED_JALR_OFFSETS.get(symbol.name,[])
            assert jalr_offsets==expected_jalr,('Unexpected indirect JALR',symbol.name,jalr_offsets,expected_jalr)
            # rd (bits 15..11) is the link register; the runtime lookup route requires $ra (31).
            assert all(words[offset//4]>>11&31==31 for offset in jalr_offsets),('JALR link register',symbol.name)
            # $gp is register 28: refuse LUI writing it, or LB/LH/LW/LBU/LHU/SB/SH/SW based on it.
            assert not any(w>>26==15 and (w>>16&31)==28 for w in words),'GP dependency'
            assert not any(w>>26 in [32,33,35,36,37,40,41,43] and (w>>21&31)==28 for w in words),'GP dependency'
        allowed={'.recomp_patch','.text','.data',
                 '.reginfo','.MIPS.abiflags','.rodata.cst4'}
        assert set(record['allocated_sections'])<=allowed
        assert allowed-{'.rodata.cst4'}<=set(record['allocated_sections'])
        state=elf.get_section_by_name('.data')
        assert state['sh_type']=='SHT_PROGBITS' and state['sh_flags']&7==3
        slots=[s for s in symbols if s.name=='tooie_modern_fps_scope']
        assert len(slots)==1,'one capture scope'
        slot=slots[0]
        # The scope is one initialized .data object at its measured offset and extent inside the owner's .data; the guest's
        # _Static_assert owns its field layout. Other ordinary private initialized .data objects may share the section
        # (no relocation reaches .data: see the relocation check below); the first-person fixture loads the whole linked
        # .data contribution at its linked position.
        data_index=elf.get_section_index('.data')
        assert (slot['st_info']['type']=='STT_OBJECT' and slot['st_info']['bind']=='STB_GLOBAL' and slot['st_shndx']==data_index
                and slot['st_size']>0 and slot['st_value']%4==0 and slot['st_value']+slot['st_size']<=state['sh_size']), 'capture scope inside .data'
        others=[s for s in symbols if s['st_shndx']==data_index and s['st_info']['type']=='STT_OBJECT' and s.name!='tooie_modern_fps_scope']
        assert all(s['st_info']['bind']=='STB_LOCAL' and s['st_value']+s['st_size']<=state['sh_size']
                   and (s['st_value']+s['st_size']<=slot['st_value'] or slot['st_value']+slot['st_size']<=s['st_value'])
                   for s in others), ('other .data objects are private, inside .data and clear of the scope',[s.name for s in others])
        data_facts=dict(bytes=state['sh_size'],alignment=state['sh_addralign'],scope_offset=slot['st_value'],
                        scope_bytes=slot['st_size'],private=sorted(s.name for s in others))
        pool=elf.get_section_by_name('.rodata.cst4')
        assert pool is None or (pool['sh_type']=='SHT_PROGBITS' and not pool['sh_flags']&4 and pool['sh_entsize']==4
                                and pool['sh_size']%4==0), 'FPS literals are one mergeable 4-byte constant pool'
        literals=pool.data() if pool else b''
    record['private']=private
    record['data']=data_facts
    record['literal_words']=sorted({literals[i:i+4].hex() for i in range(0,len(literals),4)})
    for r in record['relocations']:
        if r['section']=='.pdr':
            assert r['kind']==2
        else:
            assert r['section'] in ('.recomp_patch','.text')
            assert r['kind'] in (4,5,6)
    (out/'MODERN_FPS_OBJECT_UNQUALIFIED.json').write_text(json.dumps(record,indent=2)+'\n')
    return record

def linked(elf,record):
    symbols={s.name:s for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
    # L1-CODE: the capture provider is a symbol inside the one shared .text output; prepare_camera_bridge.text_linked
    # measures that section.
    text_index=elf.get_section_index('.text')
    # A6-L1: the scope is its symbol inside the shared .data output, not placed after the helper section.
    data=elf.get_section_by_name('.data')
    literals=elf.get_section_by_name('.tooie_modern_fps_literals')
    slot=symbols['tooie_modern_fps_scope']
    assert data and data['sh_type']=='SHT_PROGBITS' and slot['st_shndx']==elf.get_section_index('.data')
    offset=slot['st_value']-data['sh_addr']
    size=slot['st_size']
    assert size>0 and slot['st_value']%4==0 and 0<=offset and offset+size<=data['sh_size']
    assert all(symbols[n]['st_shndx']==elf.get_section_index('.recomp_patch') for n in BODIES)
    assert all(symbols[n]['st_shndx']==text_index and symbols[n]['st_size'] and symbols[n]['st_value']%4==0 for n in HELPERS)
    assert symbols['tooie_baseline_first_person_aim']['st_shndx']=='SHN_ABS'
    assert symbols['tooie_baseline_first_person_aim']['st_value']==SLOTS['tooie_baseline_first_person_aim']
    helpers={n:(symbols[n]['st_value'],symbols[n]['st_size']) for n in HELPERS}
    helpers_end=max(a+z for a,z in helpers.values())
    words=set(record['literal_words'])
    if words:
        content=literals.data() if literals else b''
        assert (literals and literals['sh_addr']%4==0 and not literals['sh_flags']&4 and len(content)%4==0
                and {content[i:i+4].hex() for i in range(0,len(content),4)}==words), 'FPS linked literals hold exactly the object pool words'
        end=literals['sh_addr']+len(content)
    else:
        assert not literals or not literals['sh_size']
        end=helpers_end
    assert end<=0x81000000 and slot['st_value']+size<=0x81000000
    return dict(helpers=helpers,state=slot['st_value'],state_bytes=size,helpers_end=helpers_end,literals_end=end)
