"""Verify the embedded guest in a PE or Linux x64 ELF player against its linker map."""
import argparse, hashlib, json, re, struct, sys
from pathlib import Path

import elf_binding

def digest(data): return hashlib.sha256(data).hexdigest()
def check(exe_path, map_path, guest_path, layout_path=None, fmt='pe', build=None):
    if fmt != 'pe':
        if fmt != 'elf' or build is None:
            raise ValueError("ELF embedded gate requires format elf and an explicit build root")
        return check_elf(exe_path, map_path, guest_path, layout_path, build)
    exe, mapping, guest = (Path(x) for x in (exe_path,map_path,guest_path))
    pe = exe.read_bytes()
    map_text = mapping.read_text()
    payload = guest.read_bytes()

    def need(test, why):
        if not test:
            raise ValueError(why)

    def take(offset, size):
        need(0 <= offset <= len(pe) and 0 <= size <= len(pe)-offset, "PE file span outside bounds")
        return pe[offset:offset+size]

    need(take(0, 2) == b'MZ', "DOS signature")
    nt_offset = struct.unpack('<I', take(0x3c, 4))[0]
    need(take(nt_offset, 4) == b'PE\0\0', "PE signature")

    section_count = struct.unpack('<H', take(nt_offset + 6, 2))[0]
    optional_header_size = struct.unpack('<H', take(nt_offset + 20, 2))[0]
    optional_header_offset = nt_offset + 24
    need(struct.unpack('<H', take(optional_header_offset, 2))[0] == 0x20b, "PE32+ required")
    need(optional_header_size >= 32 and 0 < section_count <= 96, "PE section/optional-header bounds")

    image_base = struct.unpack('<Q', take(optional_header_offset + 24, 8))[0]
    sections = []
    for section_index in range(section_count):
        section_header_offset = optional_header_offset + optional_header_size + section_index * 40
        section_header = take(section_header_offset, 40)
        virtual_size, rva, raw_size, raw_offset = struct.unpack_from('<IIII', section_header, 8)
        # This take() result is unused; the call refuses a raw span outside the file.
        take(raw_offset, raw_size)
        sections.append((rva, raw_size, raw_offset))

    def from_va(va, size):
        need(va >= image_base, "symbol below PE image base")
        rva = va - image_base
        matches = []
        for section_rva, section_raw_size, section_raw_offset in sections:
            if (section_rva <= rva
                    and size <= section_raw_size
                    and rva - section_rva <= section_raw_size - size):
                matches.append(section_raw_offset + rva - section_rva)
        need(len(matches) == 1, "symbol span must have exactly one file-backed section")
        return take(matches[0], size)

    addresses = {}
    owners = {}
    for name in ('baseline_boot_patch_bin', 'baseline_boot_patch_bin_size'):
        symbol_pattern = r'^\s*[0-9A-Fa-f]{4}:[0-9A-Fa-f]+\s+' + name + r'\s+([0-9A-Fa-f]{16})\s+(\S+)\s*$'
        matches = re.findall(symbol_pattern, map_text, re.M)
        need(len(matches) == 1, "map symbol must have exactly one owner: " + name)
        address, owner = matches[0]
        need(owner == 'baseline_boot_patch_bin.c.obj', "unexpected embedded symbol owner")
        addresses[name] = int(address, 16)
        owners[name] = owner

    embedded_size = struct.unpack('<Q', from_va(addresses['baseline_boot_patch_bin_size'], 8))[0]
    need(embedded_size == len(payload), "linked embedded size differs from selected guest")
    linked_payload = from_va(addresses['baseline_boot_patch_bin'], embedded_size)
    need(linked_payload == payload, "linked embedded payload differs from selected guest")

    # Converted build: the embedded bytes equal the build's guest boot.bin; no separate layout header is involved.
    state_offset = state_vram = None
    if layout_path is not None:
        layout_text = Path(layout_path).read_text()
        macro_rows = re.findall(r'^#define\s+(TOOIE_BRIDGE_\w+)\s+(0x[0-9A-Fa-f]+|[0-9]+)u\s*$', layout_text, re.M)
        macros = {name: int(value, 0) for name, value in macro_rows}
        state_offset = macros['TOOIE_BRIDGE_STATE_IMAGE_OFFSET']
        state_vram = macros['TOOIE_BRIDGE_STATE_VRAM']
        need(embedded_size == macros['TOOIE_BRIDGE_IMAGE_BYTES'], "linked size differs from selected layout")

    return {
        'status': 'PASS',
        'exe_sha256': digest(pe),
        'map_sha256': digest(mapping.read_bytes()),
        'guest_sha256': digest(payload),
        'layout_sha256': digest(Path(layout_path).read_bytes()) if layout_path is not None else None,
        'embedded_bytes': embedded_size,
        'embedded_sha256': digest(linked_payload),
        'linked_payload_equals_selected_guest': True,
        'state_offset': state_offset,
        'state_bytes': 23036,
        'state_vram': state_vram,
        'symbol_addresses': addresses,
        'symbol_owners': owners,
    }

def check_elf(exe_path, map_path, guest_path, layout_path, build_path):
    need = elf_binding.need
    exe, mapping, guest = (Path(x) for x in (exe_path, map_path, guest_path))
    build = Path(build_path).resolve()
    if layout_path is None:
        for path in (exe, mapping, guest):
            need(path.resolve().is_relative_to(build), "ELF player, map and guest must be in this build")
    payload = guest.read_bytes()
    elf = elf_binding.Elf(exe); gmap = elf_binding.GnuMap(mapping, build); gmap.bind(elf, exe)
    # The single compiled owner comes from this build's compile database, never a basename guess.
    source = (build/'baseline'/'baseline_boot_patch_bin.c').resolve()
    rows = [r for r in json.loads((build/'compile_commands.json').read_text()) if (Path(r['directory'])/r['file']).resolve() == source]
    need(len(rows) == 1, "embedded payload must have exactly one compiled owner")
    compiled = elf_binding.compile_command(rows[0], build)
    owner = ((build/compiled['output']).resolve(), None)
    addresses, owners, spans = {}, {}, {}
    for name, expected in (('baseline_boot_patch_bin', len(payload)), ('baseline_boot_patch_bin_size', 8)):
        symbol, linked_owner, data = elf_binding.bound_symbol(elf, gmap, name, elf_binding.STT_OBJECT, False)
        need(linked_owner == owner, "unexpected embedded symbol owner")
        need(symbol['size'] == expected, "linked embedded symbol size differs from selected guest: "+name)
        elf.unrelocated(symbol)
        addresses[name], owners[name], spans[name] = symbol['value'], elf_binding.owner_text(owner, build), data
    size = struct.unpack('<Q', spans['baseline_boot_patch_bin_size'])[0]
    need(size == len(payload), "linked embedded size differs from selected guest")
    linked = spans['baseline_boot_patch_bin']
    need(linked == payload, "linked embedded payload differs from selected guest")
    # Only historical builds supplied a separate bridge-state layout.
    layout_digest = offset = state_bytes = vram = None
    if layout_path is not None:
        layout = Path(layout_path)
        found = re.findall(r'^#define\s+(TOOIE_BRIDGE_\w+)\s+(0x[0-9A-Fa-f]+|[0-9]+)u\s*$', layout.read_text(), re.M)
        need(len({name for name, _ in found}) == len(found), "selected layout macro is duplicated")
        macros = {name: int(value, 0) for name, value in found}
        offset = macros['TOOIE_BRIDGE_STATE_IMAGE_OFFSET']
        vram = macros['TOOIE_BRIDGE_STATE_VRAM']
        state_bytes = 23036
        need(size == macros['TOOIE_BRIDGE_IMAGE_BYTES'], "linked size differs from selected layout")
        need(offset <= size and size - offset >= state_bytes, "selected layout state span outside image")
        need(vram == 0x80801000 + offset and vram + state_bytes <= 0x81000000, "selected layout VRAM extent")
        layout_digest = digest(layout.read_bytes())
    return {
        'status': 'PASS', 'format': 'elf',
        'exe_sha256': digest(elf.data), 'map_sha256': digest(mapping.read_bytes()),
        'guest_sha256': digest(payload), 'layout_sha256': layout_digest,
        'embedded_bytes': size, 'embedded_sha256': digest(linked),
        'linked_payload_equals_selected_guest': True,
        'state_offset': offset, 'state_bytes': state_bytes, 'state_vram': vram,
        'symbol_addresses': addresses, 'symbol_owners': owners,
    }

if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('exe')
    parser.add_argument('map')
    parser.add_argument('guest')
    parser.add_argument('layout', nargs='?', help='Explicit bridge layout for historical builds only')
    parser.add_argument('--format', choices=('pe', 'elf'), default='pe')
    parser.add_argument('--build')
    args = parser.parse_args()
    try:
        receipt = check(args.exe, args.map, args.guest, args.layout, args.format, args.build)
        print(json.dumps(receipt))
    except (OSError, ValueError, KeyError, struct.error) as error:
        print(json.dumps({'status': 'FAIL', 'error': str(error)}))
        sys.exit(1)
