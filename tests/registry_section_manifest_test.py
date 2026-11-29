#!/usr/bin/env python3
"""P3-rem focused test: the camera registry's section layout and the shared force section's replacement lists derive from
the generator's declarations, and camera_registry.hpp validates against them instead of restating them.

Executes prepare_camera_bridge.registry_slots / force_groups / section_manifest / force_extent_rows on synthetic inputs, with
the refusals that keep every value derived: an undeclared, missing, duplicated, reordered or mis-sectioned name is refused.
Everything else is a source fact about the generator and camera_registry.hpp. No generation, build or game. Needs the
.venv-codegen packages (the generator imports toml and pyelftools).

    .venv-codegen/bin/python -I tests/registry_section_manifest_test.py <repo>
"""
import argparse
import importlib.util
import re
import sys
from pathlib import Path


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


def refused(call, why):
    try:
        call()
    except AssertionError:
        return
    need(False, why + ' is refused')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('repo', type=Path)
    repo = parser.parse_args().repo.resolve()
    sys.dont_write_bytecode = True
    tools = repo / 'tools/baseline'
    sys.path.insert(0, str(tools))
    spec = importlib.util.spec_from_file_location('prepare_camera_bridge_under_test', tools / 'prepare_camera_bridge.py')
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)

    # 1. registry_slots: every appended slot, and the section count, from the one ordered declaration.
    everything = dict.fromkeys(m.REGISTRY_ORDER, True)
    slots, count = m.registry_slots(everything)
    need(count == 5 + len(m.REGISTRY_ORDER) and [slots[key] for key in m.REGISTRY_ORDER] == list(range(5, count)),
         'every owner section takes the next slot after the five shared ones')
    partial = dict(everything, host=None, text=False)
    slots2, count2 = m.registry_slots(partial)
    need(count2 == count - 2 and {slots2[key] for key in ('host', 'text', 'transition.force')} == {slots['host']} and
         slots2['transition.eligibility'] == slots['transition.eligibility'] - 2, 'an absent owner takes no slot and holds the slot it would hold')
    refused(lambda: m.registry_slots({key: True for key in m.REGISTRY_ORDER[1:]}), 'a missing registry section key')
    refused(lambda: m.registry_slots(dict(everything, extra=True)), 'an undeclared registry section key')

    # 2. force_groups: each owner's measured names are exactly its catalogue declaration and one consecutive segment;
    #    position, count and owner order are read from the section, never declared.
    owners = ['unit_%d' % i for i in range(5)]
    sizes = dict(zip(owners, (2, 3, 1, 0, 2)))
    declared = {owner: ['%s_f%d' % (owner, i) for i in range(sizes[owner])] for owner in owners}
    force = [name for owner in owners for name in declared[owner]]

    def groups(**changes):
        rows = [(owner, declared[owner], declared[owner]) for owner in owners]
        for owner, (decl, meas) in changes.items():
            rows[owners.index(owner)] = (owner, decl, meas)
        return rows

    result = m.force_groups(force, groups())
    need(result == [(o, sum(sizes[p] for p in owners[:i]), sizes[o]) for i, o in enumerate(owners) if sizes[o]],
         'force_groups returns each owner\'s measured consecutive segment in section order')
    need(m.force_groups(force, groups()[::-1]) == result, 'owner order is measured from the section, not declared')
    grown = dict(declared, unit_1=declared['unit_1'] + ['unit_1_added'])
    grown_force = [name for owner in owners for name in grown[owner]]
    need(m.force_groups(grown_force, [(o, grown[o], grown[o]) for o in owners])[2] == ('unit_2', 6, 1),
         'one added declared replacement moves every later owner by measurement alone')
    reordered = list(reversed(declared['unit_1']))
    refused(lambda: m.force_groups(force, groups(unit_1=(declared['unit_1'], declared['unit_1'][:-1]))), 'a measured owner missing a declared replacement')
    refused(lambda: m.force_groups(force, groups(unit_1=(declared['unit_1'][:-1], declared['unit_1']))), 'a measured replacement the owner does not declare')
    refused(lambda: m.force_groups(force, groups(unit_1=(declared['unit_1'] + declared['unit_1'][:1], declared['unit_1'] + declared['unit_1'][:1]))),
            'a replacement counted twice')
    refused(lambda: m.force_groups(force, groups(unit_1=(reordered, reordered))), 'an owner segment that is not in the section\'s link order')
    refused(lambda: m.force_groups(force, groups(unit_0=(declared['unit_0'], declared['unit_0'][:1]),
                                                 unit_1=(declared['unit_1'], declared['unit_0'][1:] + declared['unit_1']))),
            'a provider measured in the wrong owner')
    refused(lambda: m.force_groups(force + ['stray_replacement'], groups()), 'a section replacement with no declared owner')
    refused(lambda: m.force_groups(force[:-1], groups()), 'a declared replacement the section lacks')

    # 3. section_manifest: every section holds exactly its generated slot providers, so its count follows.
    tuples = [(0, 0x80801000, 0x100, 1, 2, 7), (0x100, 0x80801100, 0x20, 2, 1, 0)]
    members = [['a', 'b'], ['c']]
    expected = [('b', 0), ('a', 0), ('c', 1)]
    rows = m.section_manifest(tuples, members, expected, ['s0', 's1'])
    need(rows == ['    {"s0",0x0u,0x80801000u,0x100u,0x1u,0x2u,0x7u},', '    {"s1",0x100u,0x80801100u,0x20u,0x2u,0x1u,0x0u},'],
         'section_manifest rows are {label, rom, ram, size, index, funcs, relocs}')
    refused(lambda: m.section_manifest(tuples, [['a'], ['c']], expected, ['s0', 's1']), 'a section missing a generated provider')
    refused(lambda: m.section_manifest(tuples, [['a', 'b'], ['c', 'x']], expected, ['s0', 's1']), 'a section holding an ungenerated provider')
    refused(lambda: m.section_manifest(tuples, members, expected + [('d', 1)], ['s0', 's1']), 'a generated provider no section holds')
    refused(lambda: m.section_manifest([tuples[0], (0x100, 0x80801100, 0x20, 2, 2, 0)], members, expected, ['s0', 's1']),
            'a tuple whose provider count differs from the section\'s providers')
    refused(lambda: m.section_manifest(tuples, members, expected, ['s0']), 'a section without a label')

    # 4. force_extent_rows: one owner's replacements are consecutive generated rows of the shared force slot.
    names = ['x%d' % i for i in range(6)]
    owner_rows = [('transition_patches', 0, 2), ('menu_patches', 2, 4), ('graphics_patches', 6, 0)]
    table = [('pre', 0)] + [(name, 3) for name in names]
    spans = {'transition_patches': (0x80900000, 32), 'menu_patches': (0x80900020, 64)}
    extents = m.force_extent_rows(names, owner_rows, table, 3, spans)
    need(extents == ['    {"transition_patches",1u,2u,0x80900000u,32u},', '    {"menu_patches",3u,4u,0x80900020u,64u},'],
         'force_extent_rows indexes camera_expected_patches with each owner\'s measured contribution span; an empty owner has no row')
    refused(lambda: m.force_extent_rows(names, owner_rows, table[:5] + [('gap', 0)] + table[5:], 3, spans), 'an owner whose rows are not consecutive')
    refused(lambda: m.force_extent_rows(names, owner_rows, table, 4, spans), 'an owner row outside the shared force slot')
    refused(lambda: m.force_extent_rows(names, owner_rows, table, 3, {'transition_patches': spans['transition_patches']}),
            'an owner row without its measured contribution span')

    # 5. The new rows are invisible to every other reader of camera_registry_data.hpp: the L06a count regex (one row per
    #    provider) and the owner preparers' "each name exactly once" search.
    count_row = re.compile(r'^    \{baseline_boot_patch_registry::[A-Za-z_][A-Za-z0-9_]*,[0-9]+\},$')
    name_row = re.compile(r'baseline_boot_patch_registry::[A-Za-z_]\w*,')
    need(not any(count_row.match(line) or name_row.search(line) for line in rows + extents), 'manifest and force rows are not counted as providers')

    # 6. Source facts: camera_registry.hpp restates no section count, slot, identity list or force count.
    text = lambda p: p.read_text(encoding='utf-8')
    registry = text(repo / 'src/game/camera_registry.hpp')
    generator = text(tools / 'prepare_camera_bridge.py')
    for gone in ('expected_section_count', 'bk_shared_sections', 'camera_shadow_helper_count', 'identities[]', '_providers[]',
                 'num_funcs!=3', 'num_funcs!=4', 'num_funcs != 3', 'num_funcs != 4'):
        need(gone not in registry, 'camera_registry.hpp still contains the handwritten %r' % gone)
    for restated, why in ((r'FORCE_FUNCS\s*==\s*[1-9]', 'a force owner count'), (r'HELPERS_FUNCS\s*(?:==|>=)\s*\d', 'a helper section count'),
                          (r'HELPERS_LOCALS\s*==\s*\d', 'a local helper count'), (r'SHADOW_HELPERS\s*==\s*\d', 'the shadow helper count'),
                          (r'FORCE_FUNCS\s*==\s*\d+u\s*\+', 'a partial force sum'), (r'_SECTION\s*\+\s*\d', 'section slot arithmetic'),
                          (r'FORCE_SECTION\s*\+\s*\d', 'section slot arithmetic')):
        need(not re.search(restated, registry), 'camera_registry.hpp restates ' + why)
    need('enum class CameraForceOwner' not in registry and not hasattr(m, 'FORCE_OWNERS'),
         'no canonical force-owner family list: owners are the catalogue units the link measures')
    need('struct CameraSectionExpected { const char* label; uint32_t rom,ram,size,index,funcs,relocs; };' in registry and
         'struct CameraForceExtent { const char* owner; uint32_t first,count,ram,bytes; };' in registry and
         'camera_sections[] = {' in generator and 'camera_force_extents[] = {' in generator and
         'static constexpr CameraSectionExpected camera_sections[]' in generator and 'static constexpr CameraForceExtent camera_force_extents[]' in generator,
         'the generated table types are the ones camera_registry.hpp declares')
    layout_checks = re.findall(r'^CAMERA_LAYOUT_SECTION\(', registry, re.M)
    need(set(m.GENERIC_REGISTRY_KEYS) <= set(m.REGISTRY_ORDER) and
         len(layout_checks) == len(m.REGISTRY_ORDER) - len(m.GENERIC_REGISTRY_KEYS),
         'every registry section the generator orders, except the generic ones, has its layout header proved against the manifest')
    for gone in ('TOOIE_TROT_SECTION', 'TOOIE_MODERN_FPS_SECTION', 'TOOIE_TROT_HELPERS', 'TOOIE_MODERN_FPS_HELPERS',
                 '.tooie_trot_helpers', '.tooie_modern_fps_helpers',
                 'TOOIE_GRAPHICS_HELPERS_SECTION', 'TOOIE_GRAPHICS_HELPERS_RAM', 'TOOIE_OVERLAY_CALLERS_HELPERS_SECTION',
                 'TOOIE_OVERLAY_CALLERS_HELPERS_RAM', '.tooie_graphics_helpers', '.tooie_overlay_helpers',
                 'TOOIE_TRANSITION_HELPERS_SECTION', 'TOOIE_TRANSITION_HELPERS_RAM', '.tooie_transition_helpers',
                 'TOOIE_MODEL_HELPERS_SECTION', '.tooie_model_helpers', 'TOOIE_MENU_HELPERS_SECTION', 'TOOIE_UI_HELPERS_SECTION',
                 'TOOIE_UI_HELPERS_RAM', '.tooie_menu_helpers', '.tooie_ui_helpers'):
        need(gone not in registry and gone not in generator, 'L1-CODE retired %r is still named' % gone)
    need(registry.index('#include "camera_registry_data.hpp"') < registry.index('#ifndef TOOIE_REGISTRY_SECTION_MANIFEST') <
         registry.index('constexpr size_t camera_patch_count=') and "'#define TOOIE_REGISTRY_SECTION_MANIFEST 1'" in generator,
         'a data header without the manifest is refused by name, right after it is included')
    need('for(const auto& extent:camera_force_extents)\n        camera_validate_force_extent(extent,sections[TOOIE_TRANSITION_FORCE_SECTION]);' in registry
         and 'camera_validate_force_extent(CameraForceOwner::' not in registry, 'every measured force owner validates through one generic loop')
    need('for(size_t s=0;s<std::size(camera_sections);++s)' in registry and 'std::size(sections)!=std::size(camera_sections)' in registry,
         'registration validates the whole section table against the manifest')
    for call in ('registry_slots(registry_present)', 'force_groups(shared_force_names,', 'section_manifest(tuples,members,expected_rows,',
                 "force_extent_rows(force,transition['force']['owners'],expected_rows,"):
        need(call in generator, 'write_registry_header derives its layout through ' + call)
    for gone in ('bk_shared_sections', 'tuples[-2-tail]', 'tuples[-1-tail]', ':section=6', ':section=5'):
        need(gone not in generator, 'the generator still computes a slot by %r' % gone)
    print('registry_section_manifest: ok (derived layout and force owners; synthetic refusals; source facts)')


if __name__ == '__main__':
    main()
