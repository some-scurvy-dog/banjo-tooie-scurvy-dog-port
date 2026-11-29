"""Finite HOST projection/live-wide object proof; no native command policy."""
import hashlib
import io
import json
import re
import sys
import toml
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import guest_build_inputs
from prepare_cpu625 import facts  # Reuse ELF facts only; this selects no CPU owner.
import guest_build_inputs

HELPER='tooie_baseline_cutscene_command'
FRAME='tooie_baseline_widescreen_frame'
TICKER_CLAIM='tooie_baseline_cutscene_ticker_claim'
TICKER_RETIRE='tooie_baseline_cutscene_ticker_retire'
HELPERS=[FRAME,HELPER,TICKER_CLAIM,TICKER_RETIRE]
# Unmeasured pins are None; the exact assertions below fail until root measures.
ROOT_PENDING=None
# Measured in the strict -fno-jump-tables live Wide object with both causes.
HOST_FRAMES={FRAME:40,HELPER:40,TICKER_CLAIM:40,TICKER_RETIRE:8}
# The HOST_FRAMES values above are historical provenance. Admission records each helper's largest addiu-sp allocation
# (positive, 8-aligned); the selected fixture readers check the generated-body frame form and the rooted stack region.
PROJECTION='func_80015D14'
MUSIC_BODIES=['func_80025ED0','func_800123BC']
MUSIC_IMPORTS={'D_80079FA0','func_80026500','func_800A7D84','func_800A7840',
               'func_800A5D1C','tooie_baseline_music_volume'}
MUSIC_ORIGINAL_ELF_SHA256='331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f'
# Historical provenance only: the two music body frames measured from the 2026-11 reviewed object. The current object's
# frames are measured (facts) and transported; this record is reported as music_frames_equal_recorded, never a gate.
MUSIC_FRAMES_RECORDED={'func_80025ED0':56,'func_800123BC':48}
# Pre-Q15/Q16/Q30 selected image was 7917a5cdbdc6abb2a9b6eafa96265e3a729501b4e7f4cad32d5c15ef012a8592.
MUSIC_SELECTED_IMAGE_SHA256='6845c8ced20a737a46324e7d388cf9c73e07d6f32d8dda8a71467bb8661f5bc8'
# Typed native imports the HOST link binds as SHN_ABS; each slot is read from the render_bridge.ld ledger.
SLOTS=guest_build_inputs.source_ledger_slots()
NATIVE_IMPORTS={name:SLOTS[name] for name in ('tooie_get_latched_widescreen_settings',
                                              'tooie_baseline_presentation_settings',
                                              'tooie_baseline_presentation_publish',
                                              'tooie_baseline_quiet_talon_trot',
                                              'tooie_baseline_trot_toggle',
                                              'tooie_baseline_first_person_aim',
                                              'tooie_baseline_music_volume')}
# Independently accepted image hashes are installed only after linked evidence.
PRE_CPU_OFF_SHA256=None
PRE_CPU_ON_SHA256='896ddc57ba43db4f5ef368d27eb9e9fc55015854ec12282cb2664d59f53c07e1'
# F cutscene caller providers (HOST && BK, automatic): the one owned guest_build_inputs unit cutscene_patches. The
# accepted read-only source and root's measured candidate object are pinned; every other value is a normalized root fact
# (CUTSCENE_BINDINGS_NORMALIZED_01) re-checked against the actual object, link, codegen and original/reference metadata.
# New function sizes differ intentionally from the original rows: original identity and candidate layout bind separately.
CUTSCENE_UNIT=guest_build_inputs.CUTSCENE_PATCHES_UNIT
CUTSCENE_SECTION='.recomp_force_patch'
CUTSCENE_SOURCE_SHA256='66532469b63c1eefbd7f0fe5ce5fd67af7dcaff738ce854aacd23e796ea05bf0'
CUTSCENE_OBJECT_SHA256='dd94c21cdb6f910cabe04921361280c09030430be7454c14d4c0f5d635a0abcb'
# The measured candidate profile. Another retained profile is measured and recorded, never claimed identical.
CUTSCENE_PROFILE={'TOOIE_BASELINE_HOST':1,'TOOIE_PLAYER_BOUNDARY':0,'TOOIE_ACTOR_PALETTE':1}
CUTSCENE_ABI_FLAGS=0x10001001
CUTSCENE_ORIGIN=0x80801000
# name: (object offset, bytes, frame bytes), in actual object order.
CUTSCENE_LAYOUT={'func_80800018_glcutDll':(0,992,40),'func_808005AC_chintroticker':(992,376,48),
                 'func_808003BC_chintroticker':(1368,44,24)}
# The declared F replacements are the catalogue's; the candidate layout above is provenance only (compile_cutscene measures).
CUTSCENE_FORCE=guest_build_inputs.UNITS[CUTSCENE_UNIT].force_definitions
assert tuple(CUTSCENE_LAYOUT)==CUTSCENE_FORCE, 'F measured layout rows are the declared replacements in object order'
CUTSCENE_CODE_BYTES=1412
CUTSCENE_ALLOCATED={'.recomp_force_patch':dict(type='SHT_PROGBITS',bytes=1412,alignment=4),
                    '.reginfo':dict(type='SHT_MIPS_REGINFO',bytes=24,alignment=4),
                    '.MIPS.abiflags':dict(type='SHT_MIPS_ABIFLAGS',bytes=24,alignment=8)}
CUTSCENE_HELPER_CALLS=(HELPER,TICKER_CLAIM,TICKER_RETIRE)
CUTSCENE_RESIDENT_DATA=('D_801275E8','D_8012762C')
CUTSCENE_TABLE='D_808008C4_chintroticker'
CUTSCENE_DATA=CUTSCENE_RESIDENT_DATA+(CUTSCENE_TABLE,)
# Every undefined object name: its (R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16) sites in .rel.recomp_force_patch.
CUTSCENE_SITES={
    'tooie_baseline_cutscene_command':(1,0,0),'D_801275E8':(0,18,22),'func_800DA298':(3,0,0),'func_800D92F4':(2,0,0),
    'func_80800000_glcutDll':(3,0,0),'func_8080000C_glcutDll':(5,0,0),'func_800FE734':(4,0,0),'func_800DA524':(4,0,0),
    'func_800C78CC':(3,0,0),'func_80090708':(1,0,0),'func_800FE844':(2,0,0),'_gcsectionDll_entrypoint_4':(2,0,0),
    'D_8012762C':(0,2,2),'func_800A8230':(2,0,0),'func_800A7990':(2,0,0),'func_800DA544':(1,0,0),'func_800D9290':(1,0,0),
    'func_800D9330':(1,0,0),'func_800EA05C':(1,0,0),'func_800DA9E4':(1,0,0),'D_808008C4_chintroticker':(0,1,2),
    'func_808004A8_chintroticker':(1,0,0),'tooie_baseline_cutscene_ticker_claim':(1,0,0),'func_800A8264':(1,0,0),
    'func_80015FA0':(1,0,0),'_gcfrontend_entrypoint_10':(1,0,0),'func_80016B30':(1,0,0),
    'func_80800530_chintroticker':(1,0,0),'func_800D9004':(2,0,0),'_glintrosyncDll_entrypoint_4':(1,0,0),
    'func_800D8FF8':(1,0,0),'tooie_baseline_cutscene_ticker_retire':(1,0,0)}
CUTSCENE_ORIGINAL_CALLS=tuple(name for name in CUTSCENE_SITES if name not in CUTSCENE_HELPER_CALLS+CUTSCENE_DATA)
CUTSCENE_RELOC_NAMES={2:'R_MIPS_32',4:'R_MIPS_26',5:'R_MIPS_HI16',6:'R_MIPS_LO16'}
CUTSCENE_RELOCATION_TALLY={name:{kind:count for kind,count in zip(('R_MIPS_26','R_MIPS_HI16','R_MIPS_LO16'),sites) if count}
                           for name,sites in CUTSCENE_SITES.items()}
# The nine unnamed local-section R_MIPS_26 sites (in-function J), object offsets.
CUTSCENE_LOCAL_JUMPS=(164,304,348,488,680,888,1076,1132,1228)
# Selected emitted accesses: function-relative (offset, opcode, base, rt/ft, immediate).
CUTSCENE_ACCESSES={'func_808005AC_chintroticker':((4,43,29,31,44),(8,43,29,30,40),(156,36,16,1,121),(304,49,16,2,40),
                                                  (316,57,16,0,40),(320,49,16,2,44),(328,57,16,0,44),(360,35,29,30,40),
                                                  (364,35,29,31,44))}
# Classifier: lbu actor+0x79 (above), andi 0xF0 at +160; the compare at +168 is recorded as the root fact.
CUTSCENE_CLASSIFIER=dict(load=156,mask=160,compare=168)
CUTSCENE_TIME_TAIL=('func_800D9004','_glintrosyncDll_entrypoint_4','func_800D9004','func_800D8FF8')
CUTSCENE_TIME_STORES=dict(load28=304,store28=316,load2c=320,store2c=328)
CUTSCENE_MOV_F12_F0=0x46000306
CUTSCENE_ORIGINAL_ELF_SHA256=MUSIC_ORIGINAL_ELF_SHA256
CUTSCENE_REFERENCE_SHA256='37998003f59c74676667c898ef960641f195bfdefb4b47181665e75a8aada395'
# Immutable original ELF rows: (address, size, type, ELF section index, section, section type, section address, size).
CUTSCENE_ORIGINALS={
    'func_80800018_glcutDll':(0x80800018,792,'STT_FUNC',2778,'.glcutDll','SHT_PROGBITS',0x80800000,2048),
    'func_808005AC_chintroticker':(0x808005AC,312,'STT_FUNC',1648,'.chintroticker','SHT_PROGBITS',0x80800000,2432),
    'func_808003BC_chintroticker':(0x808003BC,8,'STT_FUNC',1648,'.chintroticker','SHT_PROGBITS',0x80800000,2432),
    'D_801275E8':(0x801275E8,0,'STT_OBJECT',18,'.core2_bss','SHT_NOBITS',0x80126730,68704),
    'D_8012762C':(0x8012762C,0,'STT_OBJECT',18,'.core2_bss','SHT_NOBITS',0x80126730,68704),
    'D_808008C4_chintroticker':(0x808008C4,0,'STT_NOTYPE',1648,'.chintroticker','SHT_PROGBITS',0x80800000,2432)}
# Selected reference-context sections (index, rom, vram, size); never the ELF section indices above.
CUTSCENE_REFERENCE_SECTIONS={'.chintroticker':(414,0x0204CB80,0x80800000,0x980),'.glcutDll':(697,0x02122690,0x80800000,0x800)}
CUTSCENE_REFERENCE_FUNCTIONS={'func_808005AC_chintroticker':('.chintroticker',0x808005AC,0x138),
                              'func_808003BC_chintroticker':('.chintroticker',0x808003BC,0x8),
                              'func_80800018_glcutDll':('.glcutDll',0x80800018,0x318)}
# The source's 28-row, 4-byte view at section offset 0x8C4: a view, not an allocation extent.
CUTSCENE_TABLE_VIEW=dict(offset=0x8C4,rows=28,stride=4)

def music_data_identity(root):
    # Named original identity, not a guest literal or an invented object extent.
    path=root/'deps/banjo-tooie/build/us/banjotooie_decompressed.elf'
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()==MUSIC_ORIGINAL_ELF_SHA256
    with io.BytesIO(data) as stream:
        elf=ELFFile(stream);rows=elf.get_section_by_name('.symtab').get_symbol_by_name('D_80079FA0')
        assert rows and len(rows)==1 and rows[0]['st_value']==0x80079FA0
        assert rows[0]['st_info']['bind']=='STB_GLOBAL' and rows[0]['st_info']['type']=='STT_NOTYPE' and rows[0]['st_size']==0
        section=elf.get_section(rows[0]['st_shndx'])
        assert section.name=='.core1_bss' and section['sh_type']=='SHT_NOBITS'
    return path


def compile_objects(root,out,run,flags,win):
    data_source=music_data_identity(root)
    # B2: guest_build_inputs owns the three HOST roles (sources, headers, objects, logs and their fixed HOST define,
    # authored root and -fno-jump-tables additions), in this compile order.
    rows={name:guest_build_inputs.camera_row(root,out,name,flags,win) for name in guest_build_inputs.MINIMUM_HOST_ROLES}
    records={}
    for name,row in rows.items():
        command=list(row.argv)
        # The owned producer compiles row.object and its depfile unless they are its current success; a hit runs no
        # compiler, and every music/HOST/projection validator below runs either way.
        (result,)=guest_build_inputs.produce_compiles(root,[row],run)
        record=facts(row.object)
        record['compile_argv']=[str(x) for x in command]
        record['compiled']=result['compiled']
        record['dependencies']=[str(path) for path in result['dependencies']]
        records[name]=record
    music=records['music_gain']
    (out/'MUSIC_OBJECT_UNQUALIFIED.json').write_text(json.dumps(music,indent=2)+'\n')
    with rows['music_gain'].object.open('rb') as stream:
        elf=ELFFile(stream)
        table=elf.get_section_by_name('.symtab')
        assert elf.elfclass==32 and not elf.little_endian and elf['e_machine']=='EM_MIPS'
        assert elf['e_flags']&0xF000F020==0x10001000, 'MIPS-II o32 music ABI'
        state=table.get_symbol_by_name('tooie_music_state')
        assert state and len(state)==1 and state[0]['st_size']>0
        assert state[0]['st_info']['type']=='STT_OBJECT' and state[0]['st_shndx']==elf.get_section_index('.tooie_music_state')
        assert state[0]['st_value']==0 and state[0]['st_size']==elf.get_section_by_name('.tooie_music_state')['sh_size'], 'The music state alone fills its section'
        assert all(s['st_shndx']==elf.get_section_index('.recomp_patch') for name in MUSIC_BODIES for s in table.get_symbol_by_name(name))
        # Like graphics-rate admission, retain typed ELF facts for local J relocations.
        patch_index=elf.get_section_index('.recomp_patch')
        patch=elf.get_section(patch_index)
        assert elf['e_type']=='ET_REL' and patch['sh_addr']==0
        code=patch.data()
        bounds=[]
        for name in MUSIC_BODIES:
            matches=table.get_symbol_by_name(name)
            assert matches and len(matches)==1
            fn=matches[0]
            lo=fn['st_value']
            hi=lo+fn['st_size']
            assert fn['st_info']['type']=='STT_FUNC'
            assert 0<=lo<hi<=len(code)
            assert lo%4==0 and hi%4==0
            bounds.append((lo,hi))
        # The two music bodies must not overlap.
        ordered_bounds=sorted(bounds)
        assert ordered_bounds[0][1]<=ordered_bounds[1][0]
        rels=elf.get_section_by_name('.rel.recomp_patch')
        assert rels['sh_info']==patch_index and rels['sh_link']==elf.get_section_index('.symtab')
        local_jumps=set()
        for relocation in rels.iter_relocations():
            target=table.get_symbol(relocation['r_info_sym'])
            # Only R_MIPS_26 against the unnamed section symbol is a local jump.
            if relocation['r_info_type']!=4 or target.name:
                continue
            assert target['st_info']['type']=='STT_SECTION' and target['st_info']['bind']=='STB_LOCAL'
            assert target['st_shndx']==patch_index and target['st_value']==0
            offset=relocation['r_offset']
            assert offset%4==0
            assert offset not in local_jumps
            owners=[(lo,hi) for lo,hi in bounds if lo<=offset and offset+8<=hi]
            assert len(owners)==1
            word=int.from_bytes(code[offset:offset+4],'big')
            assert word>>26==2  # Opcode 2 is J.
            destination=(word&0x03ffffff)<<2
            lo,hi=owners[0]
            assert lo<=destination and destination+4<=hi, 'Local jump crosses its function bound'
            local_jumps.add(offset)
    assert music['definitions']==MUSIC_BODIES
    assert set(music['imports'])==MUSIC_IMPORTS
    assert set(music['allocated_sections'])=={'.recomp_patch','.tooie_music_state','.reginfo','.MIPS.abiflags'}
    # Measured extent and current initializer. Field coverage is the music fixture's; the guest's _Static_assert
    # owns the layout. The initializer is transported to the image, not approved here.
    music_section=music['allocated_sections']['.tooie_music_state']
    assert music_section['type']=='SHT_PROGBITS' and music_section['alignment']==4 and music_section['bytes']>0
    assert len(bytes.fromhex(music['section_bytes']['.tooie_music_state']))==music_section['bytes']
    metadata=[row for row in music['relocations'] if row['section']=='.pdr']
    assert metadata==[dict(section='.pdr',offset=32*i,kind=2,target=name) for i,name in enumerate(MUSIC_BODIES)]
    for row in music['relocations']:
        section = row['section']
        if section == '.pdr':
            continue
        assert section == '.recomp_patch'
        kind = row['kind']
        assert kind in (4, 5, 6)
        target = row['target']

        if kind != 4:
            assert target in {'D_80079FA0', 'tooie_music_state'}, 'Exact music call/data relocation targets'
            continue
        if target:
            assert target in MUSIC_IMPORTS - {'D_80079FA0'}, 'Exact music call/data relocation targets'
            continue

        offset = row['offset']
        assert offset in local_jumps
        local_jumps.remove(offset)
    assert not local_jumps
    # The current object's measured frames in the supported o32 form (one 8-aligned prologue frame per body, as HOST);
    # consumers (the music fixture's stack window) take these measured values; the music fixture preparer applies the
    # strict all-sp-writes form check to the selected ELF bodies.
    assert set(music['frames'])==set(MUSIC_BODIES) and all(frame>0 and frame%8==0 for frame in music['frames'].values()), \
        ('Music frames outside the measured supported form; inspect MUSIC_OBJECT_UNQUALIFIED.json',music['frames'])
    music['frames_equal_recorded']=music['frames']==MUSIC_FRAMES_RECORDED
    host=records['minimum_cutscene']
    (out/'HOST_OBJECT_UNQUALIFIED.json').write_text(json.dumps(host,indent=2)+'\n')
    assert host['definitions']==HELPERS
    assert set(host['imports'])=={'set_widescreen','func_800DA298','widescreen_enabled','tooie_baseline_presentation_settings','tooie_baseline_presentation_publish'}
    assert set(host['allocated_sections'])=={'.baseline_host_helpers','.baseline_host_state','.reginfo','.MIPS.abiflags'}
    assert host['allocated_sections']['.baseline_host_state']['type']=='SHT_PROGBITS'
    assert set(host['frames'])==set(HELPERS) and all(frame>0 and frame%8==0 for frame in host['frames'].values()), \
        ('HOST frames outside the measured supported form; inspect HOST_OBJECT_UNQUALIFIED.json',host['frames'])
    metadata=[row for row in host['relocations'] if row['section']=='.pdr']
    # One aligned record relocation per HOST helper (unique slots and targets); catalogue order is not an interface.
    assert (sorted(row['target'] for row in metadata)==sorted(HELPERS) and all(row['kind']==2 and row['offset']%32==0 for row in metadata)
            and sorted(row['offset'] for row in metadata)==[32*i for i in range(len(HELPERS))]), 'HOST .pdr metadata entries'
    assert all(row['section']=='.baseline_host_helpers' and row['kind'] in (4,5,6) for row in host['relocations'] if row['section']!='.pdr')
    # Reuse the maintained G07 object validator and the actual existing contract.
    sys.path.insert(0,str(root/'tools'))
    from render_wrapper_contract import OBJECT_CONTRACTS,object_parameters
    from render_wrapper_validator import validate_heap_object
    contract=next(row for row in OBJECT_CONTRACTS if row['stem']=='native_aspect_projection')
    data,functions,calls,storage,native=object_parameters(contract)
    validate_heap_object(rows['native_aspect_projection'].object,data,functions,calls,storage=storage,native=native,aspect_literals=True)
    projection=records['native_aspect_projection']
    # The projection body's frame is measured (positive, 8-aligned o32 form, as HOST); 48 is the historical value,
    # recorded as frames_equal_recorded, never a gate.
    assert projection['definitions']==[PROJECTION] and set(projection['frames'])=={PROJECTION} and \
        all(frame>0 and frame%8==0 for frame in projection['frames'].values()), ('Projection frame form',projection['frames'])
    projection['frames_equal_recorded']=projection['frames']=={PROJECTION:48}
    assert set(projection['imports'])=={'widescreen_enabled','D_80041710','tooie_get_latched_widescreen_settings'}
    # Each role's owner-declared source and authored header; music also binds this recipe and its original data identity.
    for name,row in rows.items():
        records[name]['inputs']=row.input_hashes()
    for path in (root/'tools/baseline/prepare_minimum_host.py',data_source):
        records['music_gain']['inputs'][str(path)]=hashlib.sha256(path.read_bytes()).hexdigest()
    # The aspect validator and its contract decide the projection object's admission; an edit to either re-validates it.
    for path in (root/'tools/render_wrapper_validator.py',root/'tools/render_wrapper_contract.py'):
        records['native_aspect_projection']['inputs'][str(path)]=hashlib.sha256(path.read_bytes()).hexdigest()
    return records

def linked(elf,prior_end,projection):
    table=elf.get_section_by_name('.symtab');symbols={s.name:s for s in table.iter_symbols() if s.name}
    section=elf.get_section_by_name('.baseline_host_helpers');state=elf.get_section_by_name('.baseline_host_state');literals=elf.get_section_by_name('.baseline_g07_literals')
    music=elf.get_section_by_name('.tooie_music_state')
    assert section and state and literals and state['sh_type']=='SHT_PROGBITS'
    assert music and music['sh_type']=='SHT_PROGBITS' and music['sh_flags']&7==3 and music['sh_size']>0
    assert music['sh_addr']==((prior_end+3)&~3) and section['sh_addr']==((music['sh_addr']+music['sh_size']+3)&~3)
    assert symbols['tooie_music_state']['st_shndx']==elf.get_section_index(music.name) and symbols['tooie_music_state']['st_value']==music['sh_addr'] and symbols['tooie_music_state']['st_size']==music['sh_size']
    assert all(symbols[name]['st_shndx']==elf.get_section_index('.recomp_patch') for name in MUSIC_BODIES)
    # HOST's first use (generation 0 = not yet claimed) is consumed from the linked image by the cutscene and widescreen
    # operation fixtures; here only its measured extent, writability and placement.
    assert state['sh_size']>0 and state['sh_flags']&7==3 and state['sh_addr']==section['sh_addr']+section['sh_size']
    # G07: func_80015D14's binary64 aspect scales, read by typed HI16/LO16 LDC1 loads. Their values and supported HI16/LO16 uses (not pool count, order or names) are the
    # object-stage native_aspect_projection contract above (validate_heap_object aspect_literals). The linked pool carries
    # exactly those 8-byte entries at its measured extent; it is a constant pool, not state, and no width is restated.
    pool=bytes.fromhex(projection['section_bytes']['.rodata.cst8']);content=literals.data()
    entries=lambda data:{data[i:i+8] for i in range(0,len(data),8)}
    assert literals['sh_type']=='SHT_PROGBITS' and not literals['sh_flags']&5 and 0<len(content)<=len(pool) and len(content)%8==0 and entries(content)==entries(pool), 'G07 linked literals are the projection object pool'
    assert literals['sh_addr']%8==0 and literals['sh_addr']>=state['sh_addr']+state['sh_size']
    assert literals['sh_addr']+len(content)<=0x81000000
    assert all(symbols[name]['st_shndx']==elf.get_section_index(section.name) and symbols[name]['st_size']>0 for name in HELPERS)
    assert symbols[PROJECTION]['st_shndx']==elf.get_section_index('.recomp_patch')
    assert {name:symbols[name]['st_value'] for name in NATIVE_IMPORTS}==NATIVE_IMPORTS
    assert all(symbols[name]['st_shndx']=='SHN_ABS' for name in NATIVE_IMPORTS)
    return dict(rom=section['sh_addr']-0x80801000,ram=section['sh_addr'],size=section['sh_size'],index=elf.get_section_index(section.name),
                state=state['sh_addr'],state_bytes=state['sh_size'],music_state=music['sh_addr'],music_bytes=music['sh_size'],literals=literals['sh_addr'],literal_bytes=len(content),image_end=literals['sh_addr']+len(content))


def cutscene_force_order(record):
    """F's three replacements in their actual object order; they follow the model's one and its geometry five and close
    the force section."""
    return list(record['force_order'])


def cutscene_references(root,reference_path):
    """F: re-attest the immutable original ELF rows and the selected reference rows (metadata only, no bodies)."""
    path=root/'deps/banjo-tooie/build/us/banjotooie_decompressed.elf'
    data=path.read_bytes()
    assert hashlib.sha256(data).hexdigest()==CUTSCENE_ORIGINAL_ELF_SHA256, 'F original ELF identity'
    assert hashlib.sha256(reference_path.read_bytes()).hexdigest()==CUTSCENE_REFERENCE_SHA256, 'F selected reference identity'
    originals={}
    with io.BytesIO(data) as stream:
        elf=ELFFile(stream);table=elf.get_section_by_name('.symtab')
        for name,(address,size,kind,index,section_name,section_type,section_address,section_size) in CUTSCENE_ORIGINALS.items():
            rows=table.get_symbol_by_name(name)
            assert rows and len(rows)==1,('F original symbol row',name)
            row=rows[0]
            assert (row['st_value']==address and row['st_size']==size and row['st_info']['type']==kind
                    and row['st_info']['bind']=='STB_GLOBAL' and row['st_shndx']==index),('F original symbol identity',name)
            section=elf.get_section(index)
            assert (section.name==section_name and section['sh_type']==section_type and section['sh_addr']==section_address
                    and section['sh_size']==section_size and section_address<=address<section_address+section_size),('F original section identity',name)
            originals[name]=dict(address=hex(address),size=size,type=kind,elf_section=section_name,offset=hex(address-section_address))
    sections=toml.loads(reference_path.read_text())['section']
    reference={}
    for name,(index,rom,vram,size) in CUTSCENE_REFERENCE_SECTIONS.items():
        matches=[position for position,section in enumerate(sections) if section.get('name')==name or section.get('rom')==rom]
        assert (matches==[index] and (sections[index].get('rom'),sections[index].get('vram'),sections[index].get('size'))==(rom,vram,size)),('F reference section',name,matches)
        reference[name]=dict(index=index,rom=hex(rom),vram=hex(vram),size=size)
    functions={}
    for name,(section_name,vram,size) in CUTSCENE_REFERENCE_FUNCTIONS.items():
        index=CUTSCENE_REFERENCE_SECTIONS[section_name][0]
        rows=[(position,fn) for position,section in enumerate(sections) for fn in section.get('functions',[]) if fn.get('name')==name]
        assert (len(rows)==1 and rows[0][0]==index and rows[0][1].get('vram')==vram and rows[0][1].get('size')==size),('F reference function row',name)
        functions[name]=dict(section_index=index,vram=hex(vram),size=size)
    index,rom,vram,size=CUTSCENE_REFERENCE_SECTIONS[CUTSCENE_ORIGINALS[CUTSCENE_TABLE][4]]
    view=CUTSCENE_TABLE_VIEW['rows']*CUTSCENE_TABLE_VIEW['stride']
    assert (CUTSCENE_ORIGINALS[CUTSCENE_TABLE][0]-vram==CUTSCENE_TABLE_VIEW['offset']
            and CUTSCENE_TABLE_VIEW['offset']+view<=size), 'F ticker table source view lies inside its reference section'
    return dict(original_elf_sha256=CUTSCENE_ORIGINAL_ELF_SHA256,reference_sha256=CUTSCENE_REFERENCE_SHA256,originals=originals,
                reference_sections=reference,reference_functions=functions,
                table=dict(name=CUTSCENE_TABLE,reference_index=index,offset=hex(CUTSCENE_TABLE_VIEW['offset']),view_bytes=view,
                           allocation_extent_claim=False))


def compile_cutscene(root,out,run,flags,win,*,player_boundary,actor_palette):
    """F (HOST && BK): produce the owned cutscene_patches unit through its guest_build_inputs row and prove the finite
    object facts. guest_build_inputs.produce_compiles compiles the row only when its object and depfile are not the
    producer's current success; the source/profile checks, the record and every object check run on a hit as well as a
    miss. The honest unqualified object record is written before any assertion."""
    assert type(player_boundary) is bool and type(actor_palette) is bool
    unit=guest_build_inputs.UNITS[CUTSCENE_UNIT]
    assert set(unit.public_definitions)==set(CUTSCENE_FORCE) and not unit.local_definitions, 'F unit exports only its declared force replacements'
    assert len(CUTSCENE_ORIGINAL_CALLS)==26 and len(CUTSCENE_SITES)==32
    assert [sum(sites[i] for sites in CUTSCENE_SITES.values()) for i in range(3)]==[60-len(CUTSCENE_LOCAL_JUMPS),21,26], 'F 60 R26 (9 local), 21 HI16, 26 LO16'
    selection={'TOOIE_BASELINE_HOST':True,'TOOIE_PLAYER_BOUNDARY':player_boundary,'TOOIE_ACTOR_PALETTE':actor_palette}
    row=guest_build_inputs.compile_row(root,out,CUTSCENE_UNIT,flags,win,selection=selection)
    # Source authority: CUTSCENE_SOURCE_SHA256 is history; the measured digest is recorded below, never an admission pin.
    source_sha256=hashlib.sha256(row.source.read_bytes()).hexdigest()
    (result,)=guest_build_inputs.produce_compiles(root,[row],run)
    record=facts(row.object)
    profile={name:int(value) for name,value in selection.items()}
    record.update(unit=CUTSCENE_UNIT,source=str(row.source),source_sha256=source_sha256,compile_argv=[str(x) for x in row.argv],
                  profile=profile,inputs=row.input_hashes(),compiled=result['compiled'],
                  dependencies=[str(path) for path in result['dependencies']])
    (out/'CUTSCENE_OBJECT_UNQUALIFIED.json').write_text(json.dumps(record,indent=2)+'\n')
    # CUTSCENE_OBJECT_SHA256 is history (the measured object digest is recorded); never an admission pin.
    imports=set(CUTSCENE_SITES)
    assert sorted(record['definitions'])==sorted(CUTSCENE_FORCE), ('F global definitions',record['definitions'])
    assert set(record['imports'])==imports, ('F undefined closure',sorted(set(record['imports'])^imports))
    # F geometry is measured from the current object (MASTER4_E1_PRODUCER_RULING). CUTSCENE_LAYOUT, CUTSCENE_CODE_BYTES,
    # CUTSCENE_LOCAL_JUMPS, CUTSCENE_ACCESSES, CUTSCENE_CLASSIFIER and CUTSCENE_TIME_STORES describe an earlier build and are
    # recorded as provenance only. Executable stack safety is the selected extractor's generated-body frame analysis,
    # measured call depth and fixture stack window.
    allocated=record['allocated_sections']
    assert (set(allocated)==set(CUTSCENE_ALLOCATED)
            and all({k:v for k,v in allocated[name].items() if name!=CUTSCENE_SECTION or k not in ('bytes','alignment')}
                    =={k:v for k,v in CUTSCENE_ALLOCATED[name].items() if name!=CUTSCENE_SECTION or k not in ('bytes','alignment')} for name in allocated)
            and allocated[CUTSCENE_SECTION]['bytes']>0 and allocated[CUTSCENE_SECTION]['bytes']%4==0
            and allocated[CUTSCENE_SECTION]['alignment']>=4
            and allocated[CUTSCENE_SECTION]['alignment']&(allocated[CUTSCENE_SECTION]['alignment']-1)==0), ('F allocated closure is code only',allocated)
    code_bytes=allocated[CUTSCENE_SECTION]['bytes']
    # The force-section alignment is measured (a declared function alignment may raise it); 4 is the historical value.
    code_alignment=allocated[CUTSCENE_SECTION]['alignment']
    assert set(record['frames'])==set(CUTSCENE_FORCE) and all(frame>0 and frame%8==0 for frame in record['frames'].values()), \
        ('F frames (measured o32 form)',record['frames'])
    with row.object.open('rb') as stream:
        elf=ELFFile(stream)
        assert (elf.elfclass==32 and not elf.little_endian and elf['e_machine']=='EM_MIPS' and elf['e_type']=='ET_REL'
                and elf['e_flags']==CUTSCENE_ABI_FLAGS), 'F MIPS-II big-endian o32 object ABI'
        index=elf.get_section_index(CUTSCENE_SECTION);section=elf.get_section(index)
        assert (section['sh_type']=='SHT_PROGBITS' and section['sh_flags']&7==6 and section['sh_addr']==0
                and section['sh_size']==code_bytes and section['sh_addralign']==code_alignment), 'F force code extent'
        code=section.data();table=elf.get_section_by_name('.symtab');symbols=list(table.iter_symbols())
        functions=sorted((s for s in symbols if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF'),key=lambda s:s['st_value'])
        # Current rows: exactly the declared replacements by name, global in the force section, word-aligned, non-empty,
        # inside the code extent and pairwise nonoverlapping, in their actual object order.
        assert (sorted(s.name for s in functions)==sorted(CUTSCENE_FORCE)
                and all(s['st_info']['bind']=='STB_GLOBAL' and s['st_shndx']==index and s['st_value']%4==0 and s['st_size']>0
                        and s['st_size']%4==0 and s['st_value']+s['st_size']<=code_bytes for s in functions)
                and all(a['st_value']+a['st_size']<=b['st_value'] for a,b in zip(functions,functions[1:]))), 'F three global force functions: current extents'
        assert not any(s['st_info']['type'] in ('STT_OBJECT','STT_COMMON','STT_TLS') and s['st_shndx']!='SHN_UNDEF' for s in symbols), 'F defines no data'
        bounds={s.name:(s['st_value'],s['st_value']+s['st_size']) for s in functions}
        def owner(offset,width):
            found=[name for name,(lo,hi) in bounds.items() if lo<=offset and offset+width<=hi]
            assert len(found)==1,('F relocation owner',offset)
            return found[0]
        def word(offset):
            return int.from_bytes(code[offset:offset+4],'big')
        assert sorted(s.name for s in elf.iter_sections() if isinstance(s,RelocationSection))==['.rel.pdr','.rel'+CUTSCENE_SECTION], 'F relocation sections'
        rel=elf.get_section_by_name('.rel'+CUTSCENE_SECTION)
        assert rel['sh_info']==index and rel['sh_link']==elf.get_section_index('.symtab')
        tally={};calls={name:{} for name in CUTSCENE_FORCE};sites=[];local=[]
        for item in rel.iter_relocations():
            target=table.get_symbol(item['r_info_sym']);kind=item['r_info_type'];offset=item['r_offset']
            assert kind in (4,5,6) and offset%4==0, ('F force relocation kind',kind,offset)
            function=owner(offset,4)
            if not target.name:
                # The only unnamed site is an in-function J against the force section's own STT_SECTION symbol.
                assert (kind==4 and target['st_info']['type']=='STT_SECTION' and target['st_info']['bind']=='STB_LOCAL'
                        and target['st_shndx']==index and target['st_value']==0), ('F unnamed local route',offset)
                owner(offset,8)
                assert word(offset)>>26==2, ('F local route is J',offset)
                destination=(word(offset)&0x03FFFFFF)<<2;lo,hi=bounds[function]
                assert lo<=destination and destination+4<=hi, ('F local jump stays inside its function',offset)
                local.append(offset)
                continue
            assert target['st_shndx']=='SHN_UNDEF' and target.name in imports, ('F named relocation target stays external',target.name)
            assert (kind!=4)==(target.name in CUTSCENE_DATA), ('F calls are R_MIPS_26; data is HI16/LO16',target.name,kind)
            counts=tally.setdefault(target.name,{});counts[CUTSCENE_RELOC_NAMES[kind]]=counts.get(CUTSCENE_RELOC_NAMES[kind],0)+1
            if kind==4:
                assert word(offset)>>26 in (2,3), ('F direct J/JAL call',target.name,offset)
                calls[function][target.name]=calls[function].get(target.name,0)+1
            sites.append((offset,kind,target.name,function))
        # Every unnamed local route was checked above as a J whose destination stays inside its own current function;
        # their object offsets are current geometry (CUTSCENE_LOCAL_JUMPS is provenance).
        # Calls keep exact per-callee R_MIPS_26 counts (the stated call-tally scope limit). Each original data target keeps
        # its HI16 and LO16 kinds (owners are checked below); its per-kind counts are encoding-site provenance (CUTSCENE_SITES).
        calls_only=lambda t:{n:k for n,k in t.items() if n not in CUTSCENE_DATA}
        assert (calls_only(tally)==calls_only(CUTSCENE_RELOCATION_TALLY)
                and all(set(tally.get(n,{}))=={'R_MIPS_HI16','R_MIPS_LO16'} for n in CUTSCENE_DATA)), ('F relocation kinds/counts',tally)
        glcut,ticker,destroy=CUTSCENE_FORCE
        notifications={glcut:HELPER,ticker:TICKER_CLAIM,destroy:TICKER_RETIRE}
        assert all({n:c for n,c in calls[f].items() if n in CUTSCENE_HELPER_CALLS}=={h:1} for f,h in notifications.items()), 'F one guest notification per provider'
        assert all(function==glcut for _,_,name,function in sites if name in CUTSCENE_RESIDENT_DATA), 'F resident cutscene data only in the glcut provider'
        assert all(function==ticker for _,_,name,function in sites if name==CUTSCENE_TABLE), 'F ticker table only in the ticker provider'
        pdr=elf.get_section_by_name('.rel.pdr');metadata=elf.get_section(pdr['sh_info'])
        assert metadata.name=='.pdr' and not metadata['sh_flags']&2, 'F .pdr is discarded non-allocated metadata'
        entries=[(i['r_offset'],i['r_info_type'],table.get_symbol(i['r_info_sym']).name) for i in pdr.iter_relocations()]
        # One aligned, in-range record relocation per provider (unique slots and targets); catalogue order is not an interface.
        assert (sorted(name for _,_,name in entries)==sorted(CUTSCENE_FORCE) and len({offset for offset,_,_ in entries})==len(entries)
                and all(kind==2 and offset%32==0 and offset+32<=metadata['sh_size'] for offset,kind,_ in entries)), 'F .pdr metadata entries'
        lo,hi=bounds[ticker]
        def accesses(opcode,immediate):
            """the ticker's emitted accesses with this opcode and 16-bit immediate, inside its current range"""
            return [o for o in range(lo,hi,4) if word(o)>>26==opcode and word(o)&0xFFFF==immediate]
        # Classifier: the one lbu of actor+0x79, then an andi 0xF0 of its loaded register; the ticker claim precedes the read.
        load=accesses(36,0x79)
        assert len(load)==1, ('F classifier reads actor+0x79 once',len(load))
        actor,loaded=word(load[0])>>21&31,word(load[0])>>16&31
        mask=[o for o in range(load[0]+4,hi,4) if word(o)>>26==12 and word(o)&0xFFFF==0xF0 and word(o)>>21&31==loaded]
        assert mask, 'F classifier extracts the high nibble of actor+0x79'
        claim=[offset for offset,_,name,_ in sites if name==TICKER_CLAIM]
        assert len(claim)==1 and claim[0]+4<load[0], 'F ticker claim (and its delay slot) precedes the classifier read'
        tail=[(offset,name) for offset,kind,name,function in sorted(sites) if function==ticker and name in CUTSCENE_TIME_TAIL]
        assert [name for _,name in tail]==list(CUTSCENE_TIME_TAIL), ('F time-tail call order',tail)
        first,sync,second,last=[offset for offset,_ in tail]
        assert any(word(offset)==CUTSCENE_MOV_F12_F0 for offset in range(first+4,sync+8,4)), 'F first D9004 result moves f0 to f12 for glintrosync'
        # Actor time fields +0x28/+0x2C: one LWC1 and one SWC1 each on the actor register; each store writes the f0 result.
        on_actor=lambda opcode,immediate:[o for o in accesses(opcode,immediate) if word(o)>>21&31==actor]
        load28,store28,load2c,store2c=on_actor(49,0x28),on_actor(57,0x28),on_actor(49,0x2C),on_actor(57,0x2C)
        assert all(len(x)==1 for x in (load28,store28,load2c,store2c)), 'F one actor +0x28/+0x2C time load and store'
        assert all(word(x[0])>>16&31==0 for x in (store28,store2c)), 'F time stores write the f0 result'
        assert (second<load28[0]<last and last+4==store28[0]
                and last<load2c[0]<store2c[0]), 'F +0x28 store in the D8FF8 JAL delay slot, then the +0x2C update'
    record.update(force_order=[s.name for s in functions],sizes={s.name:s['st_size'] for s in functions},
                  offsets={s.name:s['st_value'] for s in functions},code_bytes=code_bytes,code_alignment=code_alignment,
                  relocation_tally=tally,calls=calls,local_jumps=sorted(local),
                  emitted=dict(classifier=dict(load='lbu actor+0x79',mask='andi 0xF0',offsets=dict(load=load[0]-lo,mask=mask[0]-lo)),
                               time_tail=list(CUTSCENE_TIME_TAIL),
                               stores=dict(load28=load28[0]-lo,store28=store28[0]-lo,load2c=load2c[0]-lo,store2c=store2c[0]-lo)),
                  provenance=dict(layout={n:list(v) for n,v in CUTSCENE_LAYOUT.items()},code_bytes=CUTSCENE_CODE_BYTES,
                                  local_jumps=list(CUTSCENE_LOCAL_JUMPS),classifier=dict(CUTSCENE_CLASSIFIER),stores=dict(CUTSCENE_TIME_STORES)))
    return {CUTSCENE_UNIT:record}


def cutscene_linked(elf,record,shared_force):
    """F's three replacements are the cutscene unit's own same-link contribution to the shared force section (shared_force,
    prepare_camera_bridge.prepare_image), at their object placement, wherever the link order places it. F adds no private
    section, so the model's helper/literal tail remains the image end."""
    table=list(elf.get_section_by_name('.symtab').iter_symbols())
    defined={s.name:s for s in table if s.name and s['st_info']['bind']!='STB_LOCAL' and s['st_shndx']!='SHN_UNDEF'}
    force=cutscene_force_order(record)
    measured,span=list(shared_force['members'].get(CUTSCENE_UNIT,())),shared_force['spans'].get(CUTSCENE_UNIT)
    assert sorted(force)==sorted(CUTSCENE_FORCE) and measured==force and span, ('F replacements are its own same-link force contribution',measured)
    index=elf.get_section_index(CUTSCENE_SECTION);section=elf.get_section(index)
    # The selected input's actual map span is the base/extent; each linked replacement is span base + its object offset.
    base,extent=span[0],span[1]
    for name in force:
        lo,size=record['offsets'][name],record['sizes'][name];symbol=defined.get(name)
        assert (symbol is not None and symbol['st_info']['type']=='STT_FUNC' and symbol['st_shndx']==index
                and symbol['st_size']==size and symbol['st_value']==base+lo), ('F linked replacement keeps its object placement',name)
    assert (base%record['code_alignment']==0 and section['sh_addr']<=base and base+extent<=section['sh_addr']+section['sh_size']
            and record['code_bytes']==extent), 'F code is its contribution span in the shared force section'
    helpers=elf.get_section_index('.baseline_host_helpers');same_image={}
    for name in CUTSCENE_HELPER_CALLS:
        symbol=defined.get(name)
        assert symbol is not None and symbol['st_info']['type']=='STT_FUNC' and symbol['st_shndx']==helpers, ('F same-image HOST helper',name)
        same_image[name]=hex(symbol['st_value'])
    for name in CUTSCENE_ORIGINAL_CALLS+CUTSCENE_DATA:
        assert not any(s.name==name and s['st_shndx']!='SHN_UNDEF' for s in table), ('F original reference stays external',name)
    rel=elf.get_section_by_name('.rel'+CUTSCENE_SECTION)
    assert rel is not None, 'F linked force relocations are emitted'
    symtab=elf.get_section(rel['sh_link']);tally={}
    for item in rel.iter_relocations():
        if not base<=item['r_offset']<base+extent:
            continue
        target=symtab.get_symbol(item['r_info_sym'])
        if target.name in CUTSCENE_SITES:
            kind=CUTSCENE_RELOC_NAMES.get(item['r_info_type'],str(item['r_info_type']))
            counts=tally.setdefault(target.name,{});counts[kind]=counts.get(kind,0)+1
    assert tally==record['relocation_tally'], ('F linked relocation routes equal the object',tally)
    return dict(unit=CUTSCENE_UNIT,source=record['source'],source_sha256=record['source_sha256'],object_sha256=record['sha256'],
                compile_argv=record['compile_argv'],profile=dict(record['profile']),force=force,force_total=len(shared_force['names']),
                rom=base-CUTSCENE_ORIGIN,ram=base,size=extent,offsets=dict(record['offsets']),
                sizes=dict(record['sizes']),frames=dict(record['frames']),same_image=same_image,
                external=sorted(CUTSCENE_ORIGINAL_CALLS+CUTSCENE_DATA),relocations=tally,calls=record['calls'],
                local_jumps=record['local_jumps'],emitted=record['emitted'],
                unqualified=dict(operation='no actual cutscene operation claim',image='connected MODEL_UNQUALIFIED image'))


def cutscene_generated(out,text,cutscene):
    """F generated providers: exactly the three, each with its same-image helper and original callee routes (counts equal
    the object's R_MIPS_26 sites); no emitted original copy and no remaining legacy native transport."""
    funcs=(out/'funcs.h').read_text();overlays=(out/'recomp_overlays.inl').read_text()
    heads=[(match.start(),match[1]) for match in re.finditer(r'^RECOMP_FUNC void (\w+)\(',text,re.M)]
    names=[name for _,name in heads]
    assert all(names.count(name)==1 for name in CUTSCENE_FORCE+CUTSCENE_HELPER_CALLS), 'F providers and HOST helpers are generated once'
    assert not set(names)&set(CUTSCENE_ORIGINAL_CALLS+CUTSCENE_DATA), 'F emits no original copy'
    routes={}
    for position,(start,name) in enumerate(heads):
        if name not in CUTSCENE_FORCE:
            continue
        body=text[start:heads[position+1][0] if position+1<len(heads) else len(text)]
        found={target:len(re.findall(r'(?<!\w)%s\(rdram, ctx\);'%re.escape(target),body)) for target in cutscene['calls'][name]}
        assert found==cutscene['calls'][name], ('F generated call routes equal the object',name,found)
        routes[name]=found
    legacy=re.compile(r'(?<!\w)baseline_cutscene_(?:command|ticker_update|ticker_destroy)\(')
    assert not any(legacy.search(content) for content in (text,funcs,overlays)), 'F: no legacy native cutscene transport remains'
    return dict(providers=list(CUTSCENE_FORCE),calls=routes,legacy_transports=0)


def bind_cutscene_data(data,reference):
    """Bind the ticker table once, ROM-qualified in its selected reference section (never section 0, never defined or
    copied), and check the two resident names keep exactly one absolute row each. reference is selected.syms.toml."""
    section_name=CUTSCENE_ORIGINALS[CUTSCENE_TABLE][4]
    index,rom,vram,size=CUTSCENE_REFERENCE_SECTIONS[section_name]
    matches=[(position,section) for position,section in enumerate(reference) if section.get('name')==section_name or section.get('rom')==rom]
    assert (len(matches)==1 and matches[0][0]==index
            and (matches[0][1].get('rom'),matches[0][1].get('vram'),matches[0][1].get('size'))==(rom,vram,size)), (
        'F ticker reference section',[(position,section.get('name')) for position,section in matches])
    identity=dict(name=matches[0][1]['name'],rom=rom,vram=vram,size=size)
    address=CUTSCENE_ORIGINALS[CUTSCENE_TABLE][0];offset=address-vram
    view=CUTSCENE_TABLE_VIEW['rows']*CUTSCENE_TABLE_VIEW['stride']
    assert offset==CUTSCENE_TABLE_VIEW['offset'] and offset+view<=size, 'F ticker table view inside its section'
    assert not any(x['name']==CUTSCENE_TABLE for section in data['section'] for x in section.get('symbols',[])), 'F duplicate ticker table owner'
    assert not any(x['vram']==address for x in data['section'][0].get('symbols',[])), 'F ticker table is never an absolute section-0 row'
    owners=[section for section in data['section'] if section.get('name')==identity['name'] or section.get('rom')==rom]
    assert len(owners)<=1 and not any(owner is data['section'][0] for owner in owners), 'F unique ROM-qualified ticker section'
    row=dict(name=CUTSCENE_TABLE,vram=address)
    if owners:
        assert all(owners[0].get(key)==value for key,value in identity.items()), ('F conflicting ticker section',owners[0])
        assert not any(x['vram']==address for x in owners[0].get('symbols',[])), 'F conflicting ticker table address'
        owners[0].setdefault('symbols',[]).append(row)
    else:
        data['section'].append(dict(identity,symbols=[row]))
    resident={}
    for name in CUTSCENE_RESIDENT_DATA:
        value=CUTSCENE_ORIGINALS[name][0]
        rows=[(position,x) for position,section in enumerate(data['section']) for x in section.get('symbols',[])
              if x['name']==name or x['vram']==value]
        assert rows==[(0,dict(name=name,vram=value))], ('F resident data keeps one absolute identity',name,rows)
        resident[name]=hex(value)
    return dict(table=dict(name=CUTSCENE_TABLE,section=identity['name'],reference_index=index,rom=hex(rom),vram=hex(address),
                           offset=hex(offset),view_bytes=view,allocation_extent_claim=False),resident=resident)


def cutscene_registry_rows(out,cutscene):
    """F's generated registry rows: each name exactly once in the existing shared force slot; no alias/restoration row."""
    hpp=(out/'camera_registry_data.hpp').read_text()
    force=re.search(r'^#define TOOIE_TRANSITION_FORCE_SECTION (\d+)u$',(out/'transition_selection_layout.h').read_text(),re.M)
    slot=re.search(r'^#define TOOIE_MINIMUM_HOST_CUTSCENE_FORCE_SECTION (\d+)u$',(out/'minimum_host_selection_layout.h').read_text(),re.M)
    assert force and slot and force[1]==slot[1], 'F binds to the existing shared force registry slot'
    rows={}
    for name in cutscene['force']:
        found=re.findall(r'baseline_boot_patch_registry::%s,([^}]*)\}'%re.escape(name),hpp)
        assert found==[force[1]], ('F registry row: once in the shared force slot, no alias or restoration row',name,found)
        rows[name]=int(force[1])
    return dict(force_section=int(force[1]),rows=rows)


def cutscene_inputs(root,objects):
    """F declared inputs: the unit's source/headers plus its owner, hook, native transport, ABI, registry, linker and HOST
    policy files and the guest input provenance."""
    paths=[root/name for name in ('tools/baseline/prepare_minimum_host.py','tools/baseline/minimum_host_hooks.py',
                                   'src/game/minimum_cutscene_thunks.hpp','src/game/adapters.h',
                                   'src/game/camera_registry.hpp','patches/camera/render_bridge.ld',
                                   'patches/minimum_cutscene.c','include/minimum_presentation_abi.h')]
    result=dict(objects[CUTSCENE_UNIT]['inputs'])
    result.update({str(path):hashlib.sha256(path.read_bytes()).hexdigest() for path in paths})
    result.update(guest_build_inputs.provenance(root))
    return result
