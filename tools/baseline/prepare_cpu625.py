"""CPU625 helper names, the shared ELF facts reader and the BK absence proof for the maintained camera composition.

P4b: the BK-off CPU625 object compile and link proofs are retired with cpu625.c; the BK image links no CPU625 section.
P4c: the BK-off section-presence and helper-list arms (section_present, helpers) are retired with their last caller."""
import hashlib
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HELPERS=['tooie_cpu625_begin','tooie_cpu625_admit','tooie_cpu625_end','tooie_cpu625_retire']
# N3 (the retired ckpack copy storage): the fallback-shadow attachment owner. absent() still refuses both names.
ATTACH_HELPERS=['tooie_cpu625_attach_begin','tooie_cpu625_attach_end']
# Installed only after independent actual source/ELF/registry/byte acceptance.
PRE_IMAGE_SHA256='63a564aa2af9a69424ef9154965da92488a81aa3d405671fbb633074dbf4761c'

# L06b-4/L06c-4: under BK no hook (P4b retired the BK-off rows), installed native thunk or lifecycle call (L06b-6)
# reaches any of the four, so the BK image links no CPU625 section or 464-byte state; CPU625 stays selected.
BK_RETIRED=HELPERS
assert HELPERS[3:]==['tooie_cpu625_retire']

def facts(path):
    with path.open('rb') as stream:
        elf=ELFFile(stream)
        table=elf.get_section_by_name('.symtab')
        symbols={s.name:s for s in table.iter_symbols() if s.name}
        definitions=[s.name for s in table.iter_symbols() if s['st_info']['type']=='STT_FUNC' and s['st_shndx']!='SHN_UNDEF']
        imports={s.name for s in table.iter_symbols() if s.name and s['st_shndx']=='SHN_UNDEF'}
        sections={s.name:s for s in elf.iter_sections() if s['sh_flags']&2 and s['sh_size']}
        frames={}
        for name in definitions:
            symbol=symbols[name]
            section=elf.get_section(symbol['st_shndx'])
            offset=symbol['st_value']-section['sh_addr']
            code=section.data()[offset:offset+symbol['st_size']]
            words=[int.from_bytes(code[i:i+4],'big') for i in range(0,len(code),4)]
            # addiu $sp,$sp,-size: upper halfword 0x27bd, bit 15 marks the negative immediate.
            stack_allocations=[65536-(w&65535) for w in words if w>>16==0x27bd and w&0x8000]
            frames[name]=max(stack_allocations,default=0)
        relocations=[]
        for sec in elf.iter_sections():
            if not isinstance(sec,RelocationSection):continue
            linked=elf.get_section(sec['sh_link'])
            for item in sec.iter_relocations():
                relocations.append(dict(
                    section=elf.get_section(sec['sh_info']).name,
                    offset=item['r_offset'],
                    kind=item['r_info_type'],
                    target=linked.get_symbol(item['r_info_sym']).name,
                ))
        sha256=hashlib.sha256(path.read_bytes()).hexdigest()
        sorted_imports=sorted(imports)
        allocated_sections={name:dict(type=s['sh_type'],bytes=s['sh_size'],alignment=s['sh_addralign']) for name,s in sections.items()}
        section_bytes={name:s.data().hex() for name,s in sections.items()}
        return dict(
            sha256=sha256,
            definitions=definitions,
            imports=sorted_imports,
            frames=frames,
            allocated_sections=allocated_sections,
            relocations=relocations,
            section_bytes=section_bytes,
        )

def absent(elf):
    """L06c-4 BK link: no CPU625 section, and no helper or state symbol defined, imported or relocated
    (the link uses --unresolved-symbols=ignore-all, so undefined references must be refused here)."""
    forbidden=set(HELPERS)|set(ATTACH_HELPERS)|{'tooie_cpu625_state'}
    assert not elf.get_section_by_name('.tooie_cpu625_helpers') and not elf.get_section_by_name('.tooie_cpu625_state'), 'L06c-4: BK links no CPU625 section'
    names={s.name for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
    assert not forbidden&names, ('L06c-4: BK symbol table names a CPU625 helper or the state',sorted(forbidden&names))
    for sec in elf.iter_sections():
        if isinstance(sec,RelocationSection):
            table=elf.get_section(sec['sh_link'])
            assert not any(table.get_symbol(r['r_info_sym']).name in forbidden for r in sec.iter_relocations()), ('L06c-4: BK relocation to a CPU625 symbol',sec.name)
    return dict(selected=True,section_present=False)
