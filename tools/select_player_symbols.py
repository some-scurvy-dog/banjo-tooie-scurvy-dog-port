"""Select the original function, overlay and data symbols used to build the Tooie player."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

import toml
try:
    import tomllib
except ImportError:
    import tomli as tomllib

from export_guest_data_syms import build as resolve_data_sections
from export_guest_data_syms import read_reference, render as render_data_sections, save_references


def select_sections(sections, names, adjustments, overlays):
    """Apply the same original section selection, boundary corrections and o32 name choices on both routes."""
    wanted = set(names)
    if len(wanted) != len(names):
        raise ValueError('duplicate coverage section')
    selected = [section for section in sections if section['name'] in wanted]
    missing = wanted - {section['name'] for section in selected}
    if missing or len(selected) != len(wanted):
        raise ValueError(f'missing or duplicated original sections; missing: {sorted(missing)}')
    for adj in adjustments:
        matches = [func for section in selected for func in section['functions'] if func['name'] == adj['function']]
        if matches:
            if len(matches) != 1 or matches[0]['size'] != adj['original_size']:
                raise ValueError(f'boundary drift: {adj["function"]}')
            matches[0]['size'] = adj['size']
        else:
            if adj['original_size'] != 0:
                raise ValueError(f'missing boundary: {adj["function"]}')
            section = next(section for section in selected if section['name'] == adj['section'])
            section['functions'].append(dict(name=adj['function'], vram=adj['vram'], size=adj['size']))

    renames = []
    for section in selected:
        if section['name'] not in {'.boot', '.core1', '.core2'}:
            section.setdefault('relocs', [])
        for func in section['functions']:
            original = func['name']
            if original == 'wait_one_frame':
                if func['vram'] != 0x80015778:
                    raise ValueError('wait_one_frame address drift')
                func['name'] = 'tooie_wait_one_frame'
                reason = 'Guest/runtime name collision'
            elif original == 'osInitialize' and func['vram'] == 0x8002D7B0:
                func['name'] = 'tooie_core1_osInitialize'
                reason = 'Distinct core1 FINALROM/J instance'
            else:
                continue
            renames.append(dict(original=original, native_name=func['name'], vram=func['vram'], reason=reason))
    if len(renames) != 2:
        raise ValueError(f'expected two renames: {renames}')
    if len(overlays) != 884:
        raise ValueError(f'expected 884 overlay slots, found {len(overlays)}')
    slots = ['*']
    for row in overlays:
        name = '.' + row['name'] if row.get('name') else '*'
        slots.append(name if name in wanted and not row.get('empty') else '*')
    if slots[350] != '.chweldarbossfireball' or slots[679] != '.gcstatusDll':
        raise ValueError('overlay slot drift')
    return selected, renames, slots


def create_references(elf, generator, overlays, destination, logs):
    if not elf.is_file():
        raise FileNotFoundError(f'supply original references in {destination} or a matching --reference-elf')
    with tempfile.TemporaryDirectory() as temporary:
        work = Path(temporary)
        relocatable = work / 'relocatable-sections.txt'
        relocatable.write_text(''.join(f'.{row["name"]}\n' for row in overlays
                                       if row.get('name') and not row.get('empty')), encoding='utf-8', newline='\n')
        config = work / 'original-elf.toml'
        settings = dict(entrypoint=0x80000400, elf_path=elf.resolve().as_posix(), output_func_path='direct-output',
                        relocatable_sections_path=relocatable.name, bss_section_suffix='_bss')
        config.write_text(toml.dumps({'input': settings}), encoding='utf-8', newline='\n')
        with (logs / 'dump-context.log').open('x', encoding='utf-8') as log:
            subprocess.run([generator.resolve(), config, '--dump-context'], cwd=work, stdout=log,
                           stderr=subprocess.STDOUT, check=True)
        save_references(destination, work / 'dump.toml', elf)


def write_changed(path, data):
    if path.is_symlink():
        raise ValueError(f'refusing to replace a symbolic link: {path}')
    if path.is_file() and path.read_bytes() == data:
        return
    output = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    temporary = Path(output.name)
    try:
        with output:
            output.write(data)
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--overlays', type=Path, required=True)
    parser.add_argument('--reference-dir', type=Path, required=True)
    parser.add_argument('--reference-elf', type=Path, required=True)
    parser.add_argument('--n64recomp', type=Path, required=True)
    parser.add_argument('--evidence', type=Path, required=True)
    args = parser.parse_args()
    config = Path(__file__).resolve().parents[1] / 'config'
    overlays = tomllib.loads(args.overlays.read_text(encoding='utf-8'))['overlay']
    if not args.reference_dir.exists():
        create_references(args.reference_elf, args.n64recomp, overlays, args.reference_dir, args.evidence)
    sections = tomllib.loads(read_reference(args.reference_dir, 'functions.toml').decode('utf-8'))['section']
    addresses = json.loads(read_reference(args.reference_dir, 'addresses.json'))
    coverage = json.loads((config / 'startup_coverage.json').read_text(encoding='utf-8'))
    adjustments = json.loads((config / 'boundary_adjustments.json').read_text(encoding='utf-8'))
    names = tomllib.loads((config / 'guest_data_names.toml').read_text(encoding='utf-8'))
    selected, _, slots = select_sections(sections, [row['name'] for row in coverage['sections']], adjustments, overlays)
    data = resolve_data_sections({name: set(values) for name, values in addresses.items()}, selected, names)
    write_changed(config / 'selected.syms.toml', toml.dumps({'section': selected}).encode('utf-8'))
    write_changed(config / 'overlay-ids.txt', ('\n'.join(slots) + '\n').encode('utf-8'))
    write_changed(config / 'guest_data.syms.toml', render_data_sections(data).encode('ascii'))
    print(f'Prepared symbols for {len(selected)} sections and {len(slots) - 1} overlay slots.')


if __name__ == '__main__':
    main()
