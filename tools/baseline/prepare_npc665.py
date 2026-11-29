"""NPC665 helper names, closed data imports and the BK absence proof.

P4b: the BK-off NPC665 object compile, link and checked-END proofs are retired with npc665_owner.c; the BK image links
no NPC665 section or sidecar and never calls the 0x8F000034 import. P4c: the BK-off section-presence and helper-list
arms (section_present, helpers) are retired with their last caller."""
from elftools.elf.relocation import RelocationSection

HELPERS = ['tooie_npc665_capture','tooie_npc665_retire','tooie_npc665_admit',
           'tooie_npc665_bone_push','tooie_npc665_bone_pop',
           'tooie_npc665_leaf_begin','tooie_npc665_leaf_end','tooie_npc665_end']
END = HELPERS[-1]
# L06b-3/L06c-2: under BK no hook, native thunk or guest caller reaches any of the eight, so the BK image
# links no NPC665 section or sidecar at all; NPC665 stays selected. P4b retired the BK-off owner source.
BK_RETIRED = HELPERS

# Installed only after actual composed source/ELF/provider/results acceptance.
PRE_IMAGE_SHA256 = '8a0b86b7b8f6a1ef8672d1c1d6a0b3698a50c0faff347e19f3a54104dd4fcbbb'
IMPORTS = set('''D_8007BCD0 D_8007BCD8 D_8007BCE8 D_8007BCF0 D_8007BEDA
 D_8011B910 D_80127674 D_8012B800 D_8012BE62 D_8012BE64 D_8012C820 D_8012C824
 D_8012C838 D_8012C840 D_8012C850 D_8012C948 D_8012C968 D_8012CA18 D_8012CE58
 D_8012CEC4 D_8012CF8C D_8012D500 D_8012D508 D_8012D558 D_80132ED0
 D_80135450 D_80136E70 D_80136EE0 func_800AE080 func_80104200
 func_800A89F8 func_800EB854 tooie_camera_state tooie_pre_background
 tooie_render_bridge_state'''.split())

def absent(elf):
    """L06c-2 BK link: no NPC665 section, and no helper or sidecar symbol defined, imported or relocated.
    The 0x8F000034 absolute symbol stays a linker-script constant; boot.c never calls it (L06b-1b)."""
    forbidden=set(HELPERS)|{'tooie_npc665_state'}
    assert not elf.get_section_by_name('.tooie_npc665_helpers') and not elf.get_section_by_name('.tooie_npc665_state'), 'L06c-2: BK links no NPC665 section'
    names={s.name for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
    assert not forbidden&names, ('L06c-2: BK symbol table names an NPC665 helper or the sidecar',sorted(forbidden&names))
    for sec in elf.iter_sections():
        if isinstance(sec,RelocationSection):
            table=elf.get_section(sec['sh_link'])
            assert not any(table.get_symbol(r['r_info_sym']).name in forbidden for r in sec.iter_relocations()), ('L06c-2: BK relocation to an NPC665 symbol',sec.name)
    return dict(selected=True,section_present=False)
