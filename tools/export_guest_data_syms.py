#!/usr/bin/env python3
"""Write guest_data.syms.toml: the original data symbols the guest patch sources reference, for N64Recomp.

usage: python3 -B -I tools/export_guest_data_syms.py --elf <decomp ELF> --selected config/selected.syms.toml
           --names config/guest_data_names.toml --out config/guest_data.syms.toml

The player symbol selector uses these same resolution rules on its selected sections. The tracked
config/guest_data_names.toml lists names only. Each absolute name takes the address of the decomp ELF symbol of
that name (or of its listed base symbol plus offset). Each overlay row takes name, rom, vram and size from the one
selected.syms.toml section of that name; its names lie at or above that section's start (the overlay's BSS follows
its loaded size). The output is local, like
selected.syms.toml, and is rewritten only when its bytes change. Exits nonzero with a one-line message when a name
is missing or ambiguous.
"""
import argparse
import hashlib
import json
import tempfile
import struct
import sys
from pathlib import Path

try:
    import tomllib
except ImportError:  # Python < 3.11: the codegen venv pins tomli
    import tomli as tomllib

SHT_SYMTAB = 2
ABSOLUTE_SECTION = '.absolute_boot_data'


class ExportError(Exception):
    pass


def elf_symbols(data):
    """Defined symbol addresses by name, from a 32-bit big-endian MIPS ELF."""
    if len(data) < 52 or data[:4] != b'\x7fELF' or data[4] != 1 or data[5] != 2:
        raise ExportError('decomp ELF is not a 32-bit big-endian ELF')
    shoff = struct.unpack_from('>I', data, 32)[0]
    shentsize, shnum, _ = struct.unpack_from('>HHH', data, 46)
    if shentsize != 40 or not shnum or shoff + 40 * shnum > len(data):
        raise ExportError('decomp ELF section header table is malformed')
    rows = [struct.unpack_from('>10I', data, shoff + 40 * index) for index in range(shnum)]
    symbols = {}
    for table in (row for row in rows if row[1] == SHT_SYMTAB):
        strings = rows[table[6]]
        for at in range(table[4], table[4] + table[5], 16):
            name_offset, value, _size, _info, _other, shndx = struct.unpack_from('>IIIBBH', data, at)
            end = data.find(b'\0', strings[4] + name_offset, strings[4] + strings[5])
            name = data[strings[4] + name_offset:end].decode('ascii', 'replace') if end >= 0 else ''
            if name and shndx != 0:
                symbols.setdefault(name, set()).add(value)
    return symbols


def reference_pins():
    lock = Path(__file__).resolve().parents[1] / 'dependencies.lock.json'
    return json.loads(lock.read_text(encoding='utf-8'))['player_original_references']


def read_reference(directory, name):
    data = (directory / name).read_bytes()
    if name == 'functions.toml':
        data = data.replace(b'\r\n', b'\n')
    if hashlib.sha256(data).hexdigest() != reference_pins()[name]:
        raise ExportError(f'original symbol reference differs from the pinned revision: {directory / name}')
    return data


def save_references(directory, dump, elf):
    # Publish the pair together. Only section/function/relocation metadata and defined symbol addresses travel.
    symbols = elf_symbols(elf.read_bytes())
    addresses = {name: sorted(values) for name, values in symbols.items()}
    directory.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=directory.parent) as temporary:
        staged = Path(temporary) / 'references'
        staged.mkdir()
        (staged / 'functions.toml').write_bytes(dump.read_bytes().replace(b'\r\n', b'\n'))
        (staged / 'addresses.json').write_bytes(
            (json.dumps(addresses, sort_keys=True, separators=(',', ':')) + '\n').encode('ascii'))
        for name in reference_pins():
            read_reference(staged, name)
        try:
            staged.rename(directory)
        except OSError:
            if not directory.is_dir():
                raise
            # Another preparation may have published the same pair first.
            for name in reference_pins():
                read_reference(directory, name)


def address(symbols, name):
    values = symbols.get(name, set())
    if len(values) != 1:
        raise ExportError(f'decomp symbol {name} is missing or has {len(values)} addresses')
    return next(iter(values))


def build(symbols, selected, names):
    absolute = []
    for row in names['absolute']:
        if isinstance(row, str):
            absolute.append((row, address(symbols, row)))
        else:
            absolute.append((row['name'], address(symbols, row['of']) + row['offset']))
    sections = [dict(name=ABSOLUTE_SECTION, vram=0, size=0, symbols=absolute)]
    for overlay in names.get('overlay', []):
        rows = [section for section in selected if section['name'] == overlay['section']]
        if len(rows) != 1:
            raise ExportError(f'selected.syms.toml has {len(rows)} sections named {overlay["section"]}')
        section = rows[0]
        members = [(name, address(symbols, name)) for name in overlay['names']]
        for name, value in members:  # at or past the section's end is that overlay's BSS
            if value < section['vram']:
                raise ExportError(f'{name} lies below section {section["name"]}')
        sections.append(dict(name=section['name'], rom=section['rom'], vram=section['vram'], size=section['size'],
                             symbols=members))
    seen = [name for section in sections for name, _ in section['symbols']]
    if len(seen) != len(set(seen)):
        raise ExportError('a data name is listed twice')
    return sections


def render(sections):
    lines = []
    for section in sections:
        lines.append('[[section]]')
        lines.append(f'name = "{section["name"]}"')
        lines += [f'{key} = {section[key]}' for key in ('rom', 'vram', 'size') if key in section]
        for name, value in section['symbols']:
            lines += ['[[section.symbols]]', f'name = "{name}"', f'vram = {value}', '']
        lines.append('')
    return '\n'.join(lines) + '\n'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--elf', type=Path)
    source.add_argument('--reference-dir', type=Path, help='local original symbol references')
    for option in ('--selected', '--names', '--out'):
        parser.add_argument(option, type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        selected = tomllib.loads(args.selected.read_text(encoding='utf-8'))['section']
        names = tomllib.loads(args.names.read_text(encoding='utf-8'))
        symbols = (elf_symbols(args.elf.read_bytes()) if args.elf else
                   {name: set(values) for name, values in json.loads(
                       read_reference(args.reference_dir, 'addresses.json')).items()})
        text = render(build(symbols, selected, names)).encode('ascii')
        if not args.out.is_file() or args.out.read_bytes() != text:
            temporary = args.out.with_name(args.out.name + '.tmp')
            temporary.write_bytes(text)
            temporary.replace(args.out)
    except (ExportError, OSError, KeyError, tomllib.TOMLDecodeError) as error:
        print(f'export_guest_data_syms: {error}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
