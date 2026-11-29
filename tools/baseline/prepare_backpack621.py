"""Finite621 helper names, the BK empty-compile validation and the BK absence proof; uses the CPU object reader.

P4c: the BK-off 621 section arms (the selected-object proof in compile_owner, linked, section_present and helpers)
are retired with the BK-off image. Under BK backpack621_owner.c compiles empty and the image links no 621 section."""
from prepare_cpu625 import facts
from elftools.elf.relocation import RelocationSection
import guest_build_inputs

HELPERS = ['tooie_backpack621_begin','tooie_backpack621_admit',
           'tooie_backpack621_bone_push','tooie_backpack621_bone_pop',
           'tooie_backpack621_leaf_begin','tooie_backpack621_leaf_end',
           'tooie_backpack621_end','tooie_backpack621_retire']
# L06b-2/L06c-3: under BK no transport, lifecycle call or label body reaches any of the eight (the set_state/
# init hooks and lifecycle calls were BK-OFF only), so the BK image links no 621 section or state; 621 stays selected.
BK_RETIRED = HELPERS
assert HELPERS[7:]==['tooie_backpack621_retire']

PRE_IMAGE_SHA256 = "e34920d5b259d17cfcf67e86b3f4f130462c3c11a5aaddf24afdd982e8977eb8"  # Accepted exact original621/NPC/HOST/CPU composition.
# Selected composition: shadow_projection.o built with TOOIE_SHADOW_COEFFICIENTS=1 and actor.o with TOOIE_HAND862=1.
SHADOW_COEFFICIENTS_IMAGE_SHA256 = "3ab2614823ac33e1d6f271aeb0ba6a34f8457efcbf5b75da6d2c4b952f7c7e7e"  # Historical quiet-only; unchanged.
TROT_TOGGLE_IMAGE_SHA256 = "2fb1ebec41abebdcdb3b3b6168e3940048c4fc090533c2b0a8ac47f8c7af79ce"

def compile_owner(root,out,run,flags,win):
    """The BK empty-compile validation; the image never links this object (L06c-3)."""
    # B2: guest_build_inputs owns this role's source, headers, object, log and BK define; under BK it compiles empty.
    row=guest_build_inputs.camera_row(root,out,guest_build_inputs.BACKPACK621_ROLE,flags,win,selection={'TOOIE_BK_PIPELINE':True})
    command=list(row.argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    record=facts(row.object)
    record['compile_argv']=[str(x) for x in command]
    record['inputs']=row.input_hashes()
    record['compiled'] = result['compiled']
    record['dependencies'] = [str(path) for path in result['dependencies']]
    assert not record['definitions'] and not record['imports']
    assert not any(name.startswith('.tooie_backpack621') for name in record['allocated_sections'])
    return record  # Never linked in the BK image.

def absent(elf):
    """L06c-3 BK link: no 621 section, and no helper or state symbol defined, imported or relocated
    (the link uses --unresolved-symbols=ignore-all, so undefined references must be refused here)."""
    forbidden=set(HELPERS)|{'tooie_backpack621_state'}
    assert not elf.get_section_by_name('.tooie_backpack621_helpers') and not elf.get_section_by_name('.tooie_backpack621_state'), 'L06c-3: BK links no backpack621 section'
    names={s.name for s in elf.get_section_by_name('.symtab').iter_symbols() if s.name}
    assert not forbidden&names, ('L06c-3: BK symbol table names a 621 helper or the state',sorted(forbidden&names))
    for sec in elf.iter_sections():
        if isinstance(sec,RelocationSection):
            table=elf.get_section(sec['sh_link'])
            assert not any(table.get_symbol(r['r_info_sym']).name in forbidden for r in sec.iter_relocations()), ('L06c-3: BK relocation to a 621 symbol',sec.name)
    return dict(selected=True,section_present=False)
