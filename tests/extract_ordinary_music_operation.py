#!/usr/bin/env python3
"""Extract the two actual ordinary music owners and their linked music storage layout.

func_80017404 and func_800FB968 are copied byte-exact from the receipt-bound
heap_patch.c by the canonical focused-fixture extractor, executed from its
bound source bytes under a non-main module name with this fixture's explicit
two-name roster. The strict linked heap.elf is read only for the image origin
and the two music stored objects.
"""

import hashlib
import os
import sys
import types
from pathlib import Path

from elftools.elf.elffile import ELFFile

OWNERS = ("func_80017404", "func_800FB968")
LIBRARY = Path(__file__).resolve().with_name("extract_heap_realloc.py")
LIBRARY_SHA256 = "24c6d329c79bb807a9d3ee05fd98141853608cea43cb57354705921f4b0baa47"
PATCH_ORIGIN = 0x80801000
PATCH_END = 0x81000000
# Stored symbol -> (macro stem, section, bytes, alignment, section flags, initializer SHA-256).
STORED = {
    "tooie_ordinary_jukebox_tracks": (
        "TRACKS", ".tooie_ordinary_music_tracks", 94, 2, 2,
        "c66b9baa3e53765e602531a26d551201bc455c3c758ecc2a7f99aa0d3dd4f5df"),
    "tooie_ordinary_music_applied_generation": (
        "STATE", ".tooie_ordinary_music_state", 4, 4, 3,
        "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"),
}


def canonical_extractor():
    """The bound canonical extractor, executed from its hashed bytes; its main path never runs."""
    data = LIBRARY.read_bytes()
    if hashlib.sha256(data).hexdigest() != LIBRARY_SHA256:
        raise RuntimeError("canonical focused-fixture extractor identity changed")
    module = types.ModuleType("tooie_ordinary_music_extractor")
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), "exec"), module.__dict__)
    return module


def owner_bodies(source):
    extractor = canonical_extractor()

    def owner(function):
        # This fixture's own finite roster, passed explicitly; DEFAULT_ALLOWED is never consulted.
        if function not in OWNERS:
            raise RuntimeError(f"not an ordinary music owner: {function}")
        return extractor.extract(source, function, allowed=OWNERS)

    return "\n".join(owner(function) for function in OWNERS)


def storage_layout(path):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        if elf.elfclass != 32 or elf.little_endian or elf["e_machine"] != "EM_MIPS":
            raise RuntimeError("linked patch image is not big-endian MIPS32")
        code = elf.get_section_by_name(".recomp_patch")
        if code is None or code["sh_addr"] != PATCH_ORIGIN:
            raise RuntimeError("linked patch image origin changed")
        symbols = elf.get_section_by_name(".symtab")
        lines = ["#pragma once",
                 "// Linked ordinary music storage, read from the strict heap.elf.",
                 f"#define ORDINARY_MUSIC_IMAGE_ORIGIN 0x{PATCH_ORIGIN:08X}u"]
        for name, (stem, section_name, size, alignment, flags, digest) in STORED.items():
            rows = [symbol for symbol in symbols.iter_symbols() if symbol.name == name]
            if len(rows) != 1 or not isinstance(rows[0]["st_shndx"], int):
                raise RuntimeError(f"linked music object absent or ambiguous: {name}")
            symbol = rows[0]
            section = elf.get_section(symbol["st_shndx"])
            address = symbol["st_value"]
            if (section.name != section_name or section["sh_type"] != "SHT_PROGBITS" or
                    section["sh_flags"] != flags or section["sh_size"] != size or
                    section["sh_addralign"] < alignment or section["sh_addr"] != address or
                    address % alignment or symbol["st_size"] != size or
                    symbol["st_info"]["type"] != "STT_OBJECT" or symbol["st_info"]["bind"] != "STB_GLOBAL" or
                    not (PATCH_ORIGIN <= address and address + size <= PATCH_END) or
                    hashlib.sha256(section.data()).hexdigest() != digest):
                raise RuntimeError(f"linked music object drift: {name}")
            lines += [f"#define ORDINARY_MUSIC_{stem}_VRAM 0x{address:08X}u",
                      f"#define ORDINARY_MUSIC_{stem}_BYTES {size}u"]
    return "\n".join(lines) + "\n"


def publish(path, text):
    """Replace one fixed output through its fixed sibling temporary."""
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(text, encoding="utf-8", newline="\n")
    os.replace(temporary, path)


def main() -> int:
    if len(sys.argv) != 5:
        raise SystemExit("usage: extract_ordinary_music_operation.py HEAP_PATCH_C HEAP_ELF BODY_OUTPUT LAYOUT_OUTPUT")
    source = Path(sys.argv[1]).read_text(encoding="utf-8").replace("\r\n", "\n")
    bodies = owner_bodies(source)
    layout = storage_layout(Path(sys.argv[2]))
    publish(Path(sys.argv[3]), bodies)
    publish(Path(sys.argv[4]), layout)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
