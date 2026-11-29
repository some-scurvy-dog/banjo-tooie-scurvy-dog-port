#!/usr/bin/env python3
"""L11 phase 2 focused test: restoration rows are generated from selected.syms-shaped rows with the maintained
owners' names, and map to exactly the numbers the retained literal branches in native_registration.cpp use. P3: the
native row total is the generator's declaration-derived TOOIE_REGISTRY_RESTORED_ROWS, never feature arithmetic.

The synthetic sections carry the U2-confirmed shape (section identity, one row per name, extent, overlay ID,
function count); this proves the generator's mapping and the source contract, not the local selected.syms
values (U2) or registration at runtime. No generation, build or game. Needs the .venv-codegen packages.

    .venv-codegen/bin/python -I tests/registry_restoration_rows_test.py <repo>
"""
import argparse
import importlib.util
import itertools
import re
import sys
from pathlib import Path


def need(ok, why):
    if not ok:
        raise SystemExit('FAIL: ' + why)


def functions(base, rows, total):
    named = [dict(name=n, vram=base + o, size=s) for n, o, s in rows]
    filler = [dict(name='func_%08X' % (base + 0x2000 + 0x10 * i), vram=base + 0x2000 + 0x10 * i, size=4)
              for i in range(total - len(named))]
    return named + filler


def sections():
    return {
        '.boot': dict(name='.boot', rom=0x1000, vram=0x80000400, size=0x6000,
                      functions=functions(0x80000400, [('boot_osInitialize', 0x12F0, 0x2A8)], 4)),
        '.core1': dict(name='.core1', rom=0x01E29B60, vram=0x80012030, size=0x31350,
                       functions=functions(0x80012030, [('tooie_core1_osInitialize', 0x1B780, 0x2A8),
                                                        ('rom_read_word', 0xC1E0, 0x8C), ('heap_realloc', 0x91D8, 0x180)], 8)),
        '.chhoneycarrier': dict(name='.chhoneycarrier', rom=0x02063630, vram=0x80800000, size=0x440,
                                functions=functions(0x80800000, [('func_80800380_chhoneycarrier', 0x380, 0x3C)], 6)),
        '.bsbtrot': dict(name='.bsbtrot', rom=0x01F14F50, vram=0x80800000, size=0x2F30,
                         functions=functions(0x80800000, [('func_808000DC_bsbtrot', 0xDC, 0x44),
                                                          ('func_80800710_bsbtrot', 0x710, 0x4C)], 83)),
    }


def overlay_ids():
    ids = ['*'] * 885
    ids[29], ids[438] = '.bsbtrot', '.chhoneycarrier'
    return ids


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

    # 1. Owner names: the boot row is boot_osInitialize, as prepare_boot_heap and the raw condition say. A restored provider
    #    is raw-ignored; a link-interposed one keeps its raw row, so the raw condition does not ignore it.
    need(m.boot_owner.FUNCTIONS == ['boot_osInitialize', 'tooie_core1_osInitialize', 'heap_realloc'], 'boot/heap owner names')
    raw_condition = m.toml.loads((tools / 'baseline_raw_condition.toml').read_text(encoding='utf-8'))
    raw_ignored = set(raw_condition['patches']['ignored'])
    for name in m.boot_owner.FUNCTIONS + [m.ROM_PIO_PROVIDER]:
        need((name in raw_ignored) == (name not in m.CONVERGED),
             'restored providers are raw-ignored and interposed ones are not: ' + name)

    # 2. Generated rows, exactly. P4c: the generator is BK-only (L08b), so no Honey restoration row is written. A
    #    link-interposed original keeps its raw row, so it has no restoration row and no guard lines.
    lines = m.restoration_lines(sections(), overlay_ids())
    def generated(guard, provider, row):
        if provider in m.CONVERGED:
            return []
        if guard:
            return [guard, row, '#endif']
        return [row]
    expected = ['#define TOOIE_REGISTRY_GENERATED_RESTORATIONS 1', 'static CameraAlias camera_base_restored[] = {']
    expected += generated(None, 'boot_osInitialize',
                          '    {baseline_boot_patch_registry::boot_osInitialize,0x1000u,0x80000400u,0x6000u,0x12F0u,0x2A8u},')
    expected += generated(None, 'tooie_core1_osInitialize',
                          '    {baseline_boot_patch_registry::tooie_core1_osInitialize,0x1E29B60u,0x80012030u,0x31350u,0x1B780u,0x2A8u},')
    expected += generated('#ifdef BASELINE_ROM_PIO_BRIDGE', 'rom_read_word',
                          '    {::rom_read_word,0x1E29B60u,0x80012030u,0x31350u,0xC1E0u,0x8Cu},')
    expected += generated('#if BASELINE_HEAP_PATCH', 'heap_realloc',
                          '    {baseline_boot_patch_registry::heap_realloc,0x1E29B60u,0x80012030u,0x31350u,0x91D8u,0x180u},')
    expected += ['};', 'static CameraOverlayAlias camera_overlay_restored[] = {']
    expected += generated('#if BASELINE_QUIET_TROT', 'func_808000DC_bsbtrot',
                          '    {baseline_boot_patch_registry::func_808000DC_bsbtrot,29u,0x1F14F50u,0x80800000u,0x2F30u,0xDCu,0x44u,83u},')
    expected += generated('#if BASELINE_TROT_TOGGLE', 'func_80800710_bsbtrot',
                          '    {baseline_boot_patch_registry::func_80800710_bsbtrot,29u,0x1F14F50u,0x80800000u,0x2F30u,0x710u,0x4Cu,83u},')
    need(lines == expected, 'generated restoration rows:\n' + '\n'.join(lines))

    # 3. B4-adapters (R26.2): the camera-OFF literal branches of native_registration.cpp, formerly kept as "legacy custody", are retired. The
    #    generated rows above are the only source of the restoration numbers: the numbers the literals used are pinned here by value in
    #    the generated rows, and every retired literal must be absent from the source.
    registration = (repo / 'src/main/native_registration.cpp').read_text(encoding='utf-8')
    for literal in ('0x800016F0 - 0x80000400', '.func = boot_osInitialize, .offset = offset, .rom_size = 0x2A8',
                    '.func = tooie_core1_osInitialize, .offset = 0x8002D7B0 - 0x80012030, .rom_size = 0x2A8',
                    '.func = rom_read_word, .offset = 0xC1E0, .rom_size = 0x8C', '.func = heap_realloc, .offset = 0x91D8, .rom_size = 0x180',
                    'ids[438] != 433', 'honey.rom_addr != 0x02063630 || honey.ram_addr != 0x80800000', 'honey.size != 0x440',
                    'honey.num_funcs != 5', '.offset = 0x380, .rom_size = 0x3C', 'ids[29] != 30', 'trot.rom_addr != 0x01F14F50',
                    'trot.size != 0x2F30', '(BASELINE_TROT_TOGGLE ? 81 : 82)', 'trot_entries.size() != 83',
                    '.offset = 0xDC, .rom_size = 0x44', '.offset=0x710, .rom_size=0x4C'):
        need(literal not in registration, 'retired camera-OFF literal absent: ' + literal)
    for name, numbers in (('boot_osInitialize,', '0x12F0u,0x2A8u},'), ('tooie_core1_osInitialize,', '0x1B780u,0x2A8u},'),
                          ('::rom_read_word,', '0xC1E0u,0x8Cu},'), ('heap_realloc,', '0x91D8u,0x180u},'),
                          ('func_808000DC_bsbtrot,', '0xDCu,0x44u,83u},'), ('func_80800710_bsbtrot,', '0x710u,0x4Cu,83u},')):
        provider = name.lstrip(':').rstrip(',')
        expected_rows = 0 if provider in m.CONVERGED else 1
        need(sum(1 for row in lines if name in row and row.endswith(numbers)) == expected_rows,
             'the generated row carries the number the retired literal used, unless its original is interposed: ' + name + numbers)
    need(0x800016F0 - 0x80000400 == 0x12F0 and 0x8002D7B0 - 0x80012030 == 0x1B780, 'the former literal offsets equal the generated offsets')
    need(6 - 1 == 5 and 83 - 1 == 82 and 83 - 2 == 81, 'selected.syms counts minus omitted equal the former literal raw counts')

    # 4. Refusals: the base and overlay restoration installers are retired, so the generator refuses a restored member of
    #    either family with an explicit ValueError (not an assert; python -O cannot disable it). The former duplicate and
    #    extent asserts guarded rows that no family can now emit. Each base member, and the overlay pair, runs on
    #    with_restored, which temporarily rebinds the loaded module's CONVERGED without those providers and restores it
    #    in finally; the live declaration is checked to interpose them and emit no row for them.
    missing = overlay_ids(); missing[29] = '*'  # P4c: the bsbtrot rows read ID 29; Honey (438) has no row
    base_family = 'retired base restoration family has a restored provider'
    overlay_family = 'retired overlay restoration family has a restored provider'
    cases = tuple(('restored provider of the retired base family: ' + name, [name], (sections(), overlay_ids()), base_family)
                  for name in m.boot_owner.FUNCTIONS + [m.ROM_PIO_PROVIDER]) + \
            (('restored provider of the retired overlay family', ['func_808000DC_bsbtrot', 'func_80800710_bsbtrot'],
              (sections(), missing), overlay_family),)
    def with_restored(names, step):
        # Fixture declaration: temporarily rebinds the loaded module's CONVERGED to the live set minus the named providers,
        # runs one generator step, and restores the original binding in finally.
        saved = m.CONVERGED
        m.CONVERGED = frozenset(saved - set(names))
        try:
            return step()
        finally:
            m.CONVERGED = saved
    for label, providers, args, message in cases:
        need(all(provider in m.CONVERGED for provider in providers), label + ': the live declaration interposes it')
        live = m.restoration_lines(*args)
        need(not any('::%s,' % provider in line for line in live for provider in providers),
             label + ': an interposed provider has no row')
        try:
            with_restored(providers, lambda: m.restoration_lines(*args))
        except ValueError as error:
            need(message in str(error), label + ': refused for its retired family: ' + str(error))
            continue
        need(False, label + ' refused')

    # 5. Source contract: the camera path consumes the rows; L06a counting ignores them.
    registry = (repo / 'src/game/camera_registry.hpp').read_text(encoding='utf-8')
    need('#if defined(TOOIE_REGISTRY_GENERATED_RESTORATIONS)' in registry, 'generated restoration declaration consumer')
    need('camera_restore_base' not in registry + registration and 'core1_entries' not in registration and
         'native_provider' not in registry,
         'the base restoration installer, its core1 rebuild and the native-provider exception are retired')
    need('camera_restore_overlays' not in registry + registration and
         not re.search(r'section\.index[ \t]*!=[ \t]*ordinal', registry),
         'the overlay restoration installer and its ordinal check are retired with the last overlay restoration row')
    # The base family is retired: every base provider is link-interposed and keeps its raw row.
    need(all(provider in m.CONVERGED for provider in m.boot_owner.FUNCTIONS + [m.ROM_PIO_PROVIDER]),
         'every base restoration provider is link-interposed (the base installer is retired)')
    need("raise ValueError(('retired base restoration family has a restored provider',sorted(restorable)))" in
         (tools / 'prepare_camera_bridge.py').read_text(encoding='utf-8'),
         'the generator refuses a restorable base provider with an explicit raise')
    overlay_providers = ('func_808000DC_bsbtrot', 'func_80800710_bsbtrot')
    need(all(provider in m.CONVERGED for provider in overlay_providers),
         'every overlay restoration provider is link-interposed (the overlay installer is retired)')
    # The camera alias family is retired with its installer: its eight former members are link-interposed, the generator
    # emits no alias row and refuses one for a non-interposed original (executed here with each member removed from the
    # live declaration), and the native registry neither installs nor accepts alias rows.
    alias_members = ('ncpod_entrypoint_12', 'ncpod_entrypoint_14', 'func_80804848_bsfirstp', 'func_80808E78_bsfirstp',
                     'func_808099B4_bsfirstp', 'func_808069FC_bsfirstp', 'func_80806928_bsfirstp', 'bsbflip_update')
    need(all(name in m.CONVERGED for name in alias_members), 'every former camera alias member is link-interposed')
    need(m.interposed_alias_rows([{'name': name} for name in alias_members]) == [], 'interposed originals take no alias row')
    for name in alias_members:
        try:
            with_restored([name], lambda: m.interposed_alias_rows([{'name': name}]))
        except ValueError as error:
            need('retired camera alias family has a restored original' in str(error) and name in str(error),
                 'a non-interposed ' + name + ' is refused: ' + str(error))
            continue
        need(False, 'a non-interposed ' + name + ' is refused')
    need('camera_register_aliases' not in registry + registration,
         'the camera alias installer is retired with the last alias row')
    need('static_assert(std::size(camera_aliases)==0,' in registry, 'a camera alias row does not compile')
    need('camera_validate_resident_patches();' in registry and 'original_aliases=' not in registry,
         'published sections recheck the patch-address lookups; no alias lookup or alias log remains')
    # B4-adapters (R26.2): the five sites that were `#if BASELINE_CAMERA_IDENTITY && defined(TOOIE_REGISTRY_GENERATED_RESTORATIONS)` ... `#else` <legacy
    # literals> ... `#endif` are gone, and with both installers retired no generated restoration call remains. camera_registry.hpp still
    # refuses a registry header without the generated restoration declaration (#error).
    need('#if !defined(TOOIE_REGISTRY_GENERATED_RESTORATIONS) || !defined(TOOIE_REGISTRY_RESTORED_ROWS)\n#error' in registry,
         'a registry header without the generated restoration declaration is refused at compile time')
    need('BASELINE_CAMERA_IDENTITY && defined(TOOIE_REGISTRY_GENERATED_RESTORATIONS)' not in registration and
         '#if !BASELINE_CAMERA_IDENTITY' not in registration, 'the camera-OFF restoration conditionals are retired')
    l06a = re.compile(r'^    \{baseline_boot_patch_registry::[A-Za-z_][A-Za-z0-9_]*,[0-9]+\},$')
    need(not any(l06a.match(line) for line in lines), 'restoration rows are not counted as providers (L06a)')
    # 6. P3: camera_registry.hpp compares the compiled restoration row total with the generator's
    #    declaration-derived TOOIE_REGISTRY_RESTORED_ROWS (no feature-arithmetic count). Executed over the generated
    #    rows: the generator's own selection (registry_row_guards) keeps exactly the rows a matching native selection
    #    compiles, and any single native guard that differs from it changes the compiled total, which is refused.
    need(re.search(r'static_assert\(std::size\(camera_aliases\)\+std::size\(camera_core2_aliases\)\+std::size\(camera_base_restored\)\+\s*'
                   r'std::size\(camera_overlay_restored\)==TOOIE_REGISTRY_RESTORED_ROWS,', registry), 'P3 compile-time row total present')
    need('camera_base_restored_selected' not in registry and 'camera_overlay_restored_selected' not in registry and
         'core2_restored' not in registration, 'no feature-arithmetic restoration row count remains')
    generator = (tools / 'prepare_camera_bridge.py').read_text(encoding='utf-8')
    need("'#define TOOIE_REGISTRY_RESTORED_ROWS %du'%len(restored)" in generator and
         "restorable=set(base_restored)-CONVERGED" in generator and
         "sorted(set(restored)-restorable)==sorted(omitted)" in generator,
         'the generator emits the total of the rows equal to the raw omission declaration')
    def python_boolean(expr):
        return re.sub(r'!(?!=)', ' not ', expr.replace('||', ' or ').replace('&&', ' and '))
    def kept(rows, values, defined):
        count, active = 0, True
        for line in rows:
            if line.startswith('#ifdef '):
                active = line.split()[1] in defined
            elif line.startswith('#if '):
                active = bool(eval(python_boolean(line[4:]), {'__builtins__': {}}, values))
            elif line == '#endif':
                active = True
            elif line.startswith('    {'):
                count += active
        return count
    rows = lines[1:]
    # Each native guard wraps one provider's row; an interposed provider has no row, so its guard is not emitted.
    guard_provider = {'#ifdef BASELINE_ROM_PIO_BRIDGE': m.ROM_PIO_PROVIDER, '#if BASELINE_HEAP_PATCH': 'heap_realloc',
                      '#if BASELINE_QUIET_TROT': 'func_808000DC_bsbtrot', '#if BASELINE_TROT_TOGGLE': 'func_80800710_bsbtrot'}
    natives = {'#ifdef BASELINE_ROM_PIO_BRIDGE': 'BASELINE_ROM_PIO_BRIDGE', '#if BASELINE_HEAP_PATCH': 'BASELINE_HEAP_PATCH',
               '#if BASELINE_QUIET_TROT': 'BASELINE_QUIET_TROT', '#if BASELINE_TROT_TOGGLE': 'BASELINE_TROT_TOGGLE'}
    natives = {guard: define for guard, define in natives.items() if guard_provider[guard] not in m.CONVERGED}
    need({line for line in rows if line.startswith('#if')} == set(natives), 'restoration rows carry exactly the declared native guards')
    for quiet, trot in itertools.product((False, True), repeat=2):
        guards = m.registry_row_guards(quiet, trot)
        need(all(guards[g] for g in ('#if BASELINE_RENDER_SILO', '#ifdef BASELINE_ROM_PIO_BRIDGE', '#if BASELINE_HEAP_PATCH')),
             'Silo, ROM-PIO and heap rows are always selected in the camera composition')
        total = len(m.selected_restoration_rows(rows, guards))
        matching = {natives[g]: int(bool(guards[g])) for g in natives}
        defined = {'BASELINE_ROM_PIO_BRIDGE'} if matching.pop('BASELINE_ROM_PIO_BRIDGE', 0) else set()
        need(kept(rows, matching, defined) == total, 'matching native guards compile the declared total %r' % ((quiet, trot),))
        for flipped in natives.values():
            values, flip_defined = dict(matching), set(defined)
            if flipped == 'BASELINE_ROM_PIO_BRIDGE':
                flip_defined ^= {flipped}
            else:
                values[flipped] ^= 1
            need(kept(rows, values, flip_defined) != total,
                 'a native %s differing from the selection changes the total %r' % (flipped, (quiet, trot)))
    synthetic_row = '    {baseline_boot_patch_registry::tooie_synthetic,0x0u,0x0u,0x10u,0x0u,0x4u},'
    for bad in (['#if BASELINE_OTHER', synthetic_row, '#endif'], ['#if BASELINE_QUIET_TROT', synthetic_row],
                ['#if BASELINE_QUIET_TROT', '#if BASELINE_TROT_TOGGLE', '#endif', '#endif'], ['#endif']):
        try:
            m.selected_restoration_rows(bad, m.registry_row_guards(True, True))
        except AssertionError:
            continue
        need(False, 'an undeclared, nested, unterminated or unpaired restoration guard is refused: %r' % bad)
    # 7. L08b: under BK the generator emits no Honey row. P4c: BK is the only form, so the former bk=True call is the
    #    call above and the BK-off bk parameter is retired.
    overlay_rows = lines[lines.index('static CameraOverlayAlias camera_overlay_restored[] = {') + 1:]
    need(not any(row.startswith('    {') for row in overlay_rows), 'the retired overlay family emits no row')
    need(not any('func_80800380_chhoneycarrier' in line for line in overlay_rows), 'BK overlay rows omit Honey')
    try:
        m.restoration_lines(sections(), overlay_ids(), bk=False)
    except TypeError:
        pass
    else:
        need(False, 'the retired BK-off restoration selection is refused')
    # 8. The section0 (.recomp_patch) providers are exactly the guest-provided restored originals plus the link-interposed
    #    originals, checked by the generator and again at registration; no camera section0 or alias count is stated natively.
    need("section0_providers=(set(restored)|set(interposed))-{ROM_PIO_PROVIDER}" in generator and
         "replacements==sorted(section0_providers)" in generator and
         'void camera_validate_restoration_providers(' in registry and 'camera_validate_restoration_providers(sections[0]);' in registry and
         'camera_pre_replacement_count' not in registry + registration and 'expected_alias_count' not in registry and
         'camera_alias_section_count' not in registry, 'section0 replacements and alias sections derive from the generated rows')
    print('registry_restoration_rows: ok (generator mapping and source contract; no runtime registration claim)')


if __name__ == '__main__':
    main()
