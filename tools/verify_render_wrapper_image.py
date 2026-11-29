"""Semantic verification subordinate to the canonical codegen provenance receipt."""
from pathlib import Path
import argparse
import json
import re
from elftools.elf.elffile import ELFFile
from codegen_provenance import sha
from render_wrapper_contract import (
    ACTOR_LITERAL_SECTION, CANONICAL_BUNDLE, ORDINARY_ACTOR_BUNDLE, RENDER_STORAGE, MUSIC_STEM, music_selected,
    CAMERA_STEM, camera_selected, CUTSCENE_STEM, cutscene_selected, cheats_selected,
    ORIGINAL_ELF_SHA256, bundle_parameters, object_parameters, linked_parameters,
    restoration_rows, original_replacements_inc)
from render_wrapper_validator import validate_heap_object


def verify(directory, receipt=None, require_receipt=True, bundle=CANONICAL_BUNDLE):
    image = bundle_parameters(bundle)
    generated = Path(directory).resolve()
    raw = generated / 'heap-patch-products'
    facts_path = raw / 'module-semantic.json'
    facts = json.loads(facts_path.read_text())
    cheats_selected(image)
    if (facts.get('schema') != 1 or facts.get('definitions') != sorted({*image.replacements, *image.operations}) or
            facts.get('operation_sections') != image.operation_sections or
            facts.get('replacements') != {name:list(row) for name,row in image.replacements.items()} or
            facts.get('native_imports') != image.native_imports or
            facts.get('original_elf_sha256') != ORIGINAL_ELF_SHA256):
        raise ValueError('canonical module semantic contract changed')
    # The semantic record's restorations are the image's one complete declared restoration list, in its order.
    restorations = restoration_rows(image)
    if facts.get('restorations') != restorations:
        raise ValueError('semantic restoration rows differ from the declared image restorations')
    records = facts.get('objects', [])
    if [row.get('stem') for row in records] != [row['stem'] for row in image.objects]:
        raise ValueError('canonical object order/closure changed')
    required_outputs = {'heap-patch-products/module-semantic.json', 'heap_patch.c',
                        'render_layout.h', 'render_patch_layout.h',
                        'heap-patch-products/heap.elf', 'heap-patch-products/heap.bin',
                        'original_replacements.inc'}
    for contract, record in zip(image.objects, records):
        stem = contract['stem']
        if (record.get('source') != image.sources[stem] or record.get('functions') != contract['functions'] or
                record.get('imports') != contract['imports']):
            raise ValueError(f'object semantic identity changed: {stem}')
        path = raw / (stem + '.o')
        original = raw / (stem + '.raw.o') if stem == 'model_nodes' else path
        if sha(path) != record['sha256'] or sha(original) != record['raw_sha256']:
            raise ValueError(f'compiled object identity changed: {stem}')
        local_data, functions, calls, storage, native = object_parameters(contract)
        kwargs = dict(storage=storage, native=native, literals=stem == 'hud_projection',
                      wrapper_literals=stem == 'model_nodes',
                      aspect_literals=stem == 'native_aspect_projection',
                      actor_literals=stem == 'actor_distance',
                      counter_literals=stem == 'hud_counters',
                      egg_cursor_literals=stem == 'egg_cursor',
                      music_literals=stem == MUSIC_STEM,
                      camera_literals=stem == CAMERA_STEM,
                      cutscene_owner=stem == CUTSCENE_STEM)
        if stem == 'model_nodes':
            validate_heap_object(original, local_data, functions, calls, raw_wrapper_literal=True, **kwargs)
            required_outputs.add('heap-patch-products/model_nodes.raw.o')
        validate_heap_object(path, local_data, functions, calls, **kwargs)
        required_outputs.add('heap-patch-products/' + stem + '.o')

    with (raw / 'heap.elf').open('rb') as stream:
        elf = ELFFile(stream)
        symbol = elf.get_section_by_name('.symtab').get_symbol_by_name('tooie_family_birth_state')[0]
        alias = symbol['st_value'] + 804
        data, definitions, calls = linked_parameters(bundle)
        # Each HUD literal pool is selected by its actual image role plus both of its declared literal sections; a
        # role lacking either section, or a section without its role, is refused rather than silently unvalidated.
        roles = {row['stem'] for row in image.objects}
        declared = set(image.literal_sections)
        hud_pools = {}
        for role, pool in (('hud_projection', ('.tooie_hud_literals', '.tooie_hud_literals8')),
                           ('hud_counters', ('.tooie_counter_literals8', '.tooie_counter_literals4')),
                           ('egg_cursor', ('.tooie_egg_cursor_literals4', '.tooie_egg_cursor_literals8'))):
            present = [name in declared for name in pool]
            if (role in roles) != all(present) or any(present) != all(present):
                raise ValueError(f'HUD literal pool selection differs from the image role: {role}')
            hud_pools[role] = role in roles
        layout = validate_heap_object(raw / 'heap.elf', data, definitions, calls, linked=True,
            storage=image.storage, native=image.native_imports, literals=hud_pools['hud_projection'],
            wrapper_literals=True, aspect_literals=True, aliases={'tooie_wrapper_state': alias},
            actor_literals=ACTOR_LITERAL_SECTION in image.literal_sections,
            counter_literals=hud_pools['hud_counters'], egg_cursor_literals=hud_pools['egg_cursor'],
            music_literals=music_selected(image), camera_literals=camera_selected(image),
            cutscene_owner=cutscene_selected(image),
            extra_file_symbols=('model_nodes.c', 'player_release.c', 'native_aspect_projection.c',
                                *image.file_symbols))
        # Code first: .recomp_patch, then each patch-only cheats/progression operation's own executable section.
        code_sections = ('.recomp_patch', *image.operation_sections.values())
        sections = [elf.get_section_by_name(name) for name in
                    (*code_sections, *image.literal_sections, *image.storage)]
        if any(section is None for section in sections):
            raise ValueError('canonical linked image section absent')
        if any(segment['p_paddr'] != segment['p_vaddr'] for segment in elf.iter_segments()
               if segment['p_type'] == 'PT_LOAD'):
            raise ValueError('linked load address differs from virtual address')
        serialized_image = (raw / 'heap.bin').read_bytes()
        base = min(section['sh_addr'] for section in sections)
        end = max(section['sh_addr'] + section['sh_size'] for section in sections)
        if base != 0x80801000 or len(serialized_image) != end - base:
            raise ValueError('canonical serialized image extent changed')
        # N64Recomp elf.cpp resolves non-relocatable reference HI16/LO16
        # instructions in context.rom before writing heap.bin. Require exact
        # ELF/image equality for data; the receipt binds both complete files.
        for section in sections[len(code_sections):]:
            offset = section['sh_addr'] - base
            if serialized_image[offset:offset + section['sh_size']] != section.data():
                raise ValueError(f'serialized guest data changed: {section.name}')
    if facts.get('layout') != {name:list(value) for name,value in layout.items()} or facts.get('wrapper_alias') != alias:
        raise ValueError('fresh linked layout differs from semantic record')
    gfx, gfx_size = layout['tooie_gfx_pools']
    family, family_size = layout['tooie_family_birth_state']
    expected_layout = '#pragma once\n' + (
        f'#define TOOIE_GFX_POOLS_VRAM 0x{gfx:08X}u\n'
        f'#define TOOIE_GFX_POOLS_END_VRAM 0x{gfx + gfx_size:08X}u\n'
        f'#define TOOIE_RENDER_BIRTH_VRAM 0x{family:08X}u\n')
    expected_patch_layout = '#pragma once\n' + (
        f'#define TOOIE_RENDER_FAMILY_VRAM 0x{family:08X}u\n'
        f'#define TOOIE_RENDER_FAMILY_BYTES {family_size}u\n'
        f'#define TOOIE_RENDER_GFX_VRAM 0x{gfx:08X}u\n'
        f'#define TOOIE_RENDER_GFX_BYTES {gfx_size}u\n')
    if ((generated / 'render_layout.h').read_text() != expected_layout or
            (generated / 'render_patch_layout.h').read_text() != expected_patch_layout):
        raise ValueError('generated layout headers differ from strict ELF')
    source = (generated / 'heap_patch.c').read_text()
    emitted = re.findall(r'^RECOMP_FUNC void (\w+)\(', source, re.M)
    expected_definitions = set(image.replacements) | set(image.operations)
    if len(emitted) != len(expected_definitions) or set(emitted) != expected_definitions:
        raise ValueError('canonical replacement source definition closure changed')
    expected_source = (raw / 'heap.c').read_text()
    if cutscene_selected(image):
        # The one deterministic post-codegen pass: the ordinary glcut owner's entry stop boundary.
        from instrument_continuous import apply_ordinary_cutscene_entry_poll
        expected_source, _ = apply_ordinary_cutscene_entry_poll(expected_source, str(raw / 'heap.c'))
    if source != expected_source:
        raise ValueError('ordinary replacement source differs from strict codegen output')
    # The initializer include is required even without a receipt and must be exactly the contract formatter's LF
    # bytes for the declared restorations: comment, provider expressions, order and section identities.
    include = generated / 'original_replacements.inc'
    if not include.is_file() or include.read_bytes() != original_replacements_inc(restorations).encode('utf-8'):
        raise ValueError('generated original_replacements.inc differs from the declared restorations')

    if require_receipt:
        receipt = receipt if receipt is not None else json.loads((generated / 'codegen-receipt.json').read_text())
        if receipt.get('schema') != 1 or not isinstance(receipt.get('outputs'), dict):
            raise ValueError('canonical codegen receipt missing or unsupported')
        for name in required_outputs:
            if receipt['outputs'].get(name) != sha(generated / name):
                raise ValueError(f'canonical receipt lacks/does not bind module output: {name}')
    # Whole-corpus/program/continuation bindings remain the canonical full/replay
    # entrypoint's responsibility, after the real complete lifter.
    return dict(definitions=len(image.replacements), operations=len(image.operations), objects=len(image.objects),
                native_imports=len(image.native_imports),
                family_bytes=family_size, gfx_bytes=gfx_size, wrapper_alias=alias)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--directory', required=True)
    parser.add_argument('--bundle', choices=(CANONICAL_BUNDLE, ORDINARY_ACTOR_BUNDLE),
                        default=CANONICAL_BUNDLE)
    arguments = parser.parse_args()
    print(json.dumps(verify(arguments.directory, bundle=arguments.bundle), sort_keys=True))
