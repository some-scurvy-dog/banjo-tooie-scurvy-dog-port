#!/usr/bin/env python3
"""Extract the two emitted ordinary cheats/progression guest operations for their operation test.

usage: extract_ordinary_cheats.py HEAP_PATCH_C HEAP_ELF OUTPUT_INC

HEAP_PATCH_C is the receipt-bound generated heap_patch.c of full ordinary generation and HEAP_ELF its strict-linked
heap-patch-products/heap.elf. Each patch-only operation named by render_wrapper_contract.ORDINARY_OPERATIONS must:
- be defined exactly once in heap_patch.c (extract_heap_realloc.extract), make no indirect call and directly call
  exactly the imports its ordinary object contract declares;
- in heap.elf, be the sole STT_FUNC of its own executable helper section (OPERATION_SECTIONS), never .recomp_patch,
  starting at that section's address (N64Recomp strict patch mode admits only same-named original replacements in
  the patch sections).
The output holds both exact bodies, in contract order, plus the SHA-256 of the heap_patch.c bytes they came from.
"""
import hashlib
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent / 'tools'))
from render_wrapper_contract import ORDINARY_OBJECT_CONTRACTS, ORDINARY_OPERATIONS, OPERATION_SECTIONS  # noqa: E402


def extract(source, function):
    """The one complete definition of function, exactly as emitted (extract_heap_realloc.py's brace scan). Kept
    local so the shared, hash-pinned canonical extractor and its allow-list stay unchanged."""
    pattern = re.compile(r'(?m)^RECOMP_FUNC void ' + re.escape(function) +
                         r'\(uint8_t\* rdram, recomp_context\* ctx\) \{')
    matches = list(pattern.finditer(source))
    if len(matches) != 1:
        raise RuntimeError(f'expected one {function} definition, found {len(matches)}')
    start, cursor, depth = matches[0].start(), matches[0].end() - 1, 0
    while cursor < len(source):
        if source[cursor] == '{':
            depth += 1
        elif source[cursor] == '}':
            depth -= 1
            if depth == 0:
                return source[start:cursor + 1] + '\n'
        cursor += 1
    raise RuntimeError(f'unterminated {function} definition')

DIRECT_CALL = re.compile(r'\b(\w+)\(rdram,\s*ctx\);')
PATCH_SECTIONS = ('.recomp_patch', '.recomp_force_patch')


def check_sections(elf_path):
    """Refuse unless each operation is the sole function at the start of its own executable section."""
    with Path(elf_path).open('rb') as stream:
        elf = ELFFile(stream)
        symbols = list(elf.get_section_by_name('.symtab').iter_symbols())
        for name, section_name in OPERATION_SECTIONS.items():
            if section_name in PATCH_SECTIONS:
                raise RuntimeError(f'{name}: operation section is a patch section')
            indices = [index for index, section in enumerate(elf.iter_sections()) if section.name == section_name]
            if len(indices) != 1:
                raise RuntimeError(f'{name}: expected one {section_name} section, found {len(indices)}')
            section = elf.get_section(indices[0])
            members = [symbol for symbol in symbols
                       if symbol['st_info']['type'] == 'STT_FUNC' and symbol['st_shndx'] == indices[0]]
            if (section['sh_flags'] & 6) != 6 or section['sh_size'] <= 0 or [s.name for s in members] != [name]:
                raise RuntimeError(f'{name}: {section_name} is not its own executable section')
            if members[0]['st_value'] != section['sh_addr'] or members[0]['st_size'] <= 0:
                raise RuntimeError(f'{name}: operation does not start its section')


def fixture(source_bytes):
    """The fixture text for the given heap_patch.c bytes; raises on any closure drift."""
    source = source_bytes.decode('utf-8').replace('\r\n', '\n').replace('\r', '\n')
    rows = {row['stem']: row for row in ORDINARY_OBJECT_CONTRACTS}
    # OPERATION_SECTIONS also holds the session reader, which tests/extract_ordinary_session.py extracts.
    if (len(ORDINARY_OPERATIONS) != 2 or len(set(ORDINARY_OPERATIONS.values())) != 2
            or not set(ORDINARY_OPERATIONS) <= set(OPERATION_SECTIONS)):
        raise RuntimeError('ordinary cheats operation contract is not exactly two objects')
    bodies = []
    for name, stem in ORDINARY_OPERATIONS.items():
        row = rows.get(stem)
        if row is None or row['functions'] != [name]:
            raise RuntimeError(f'ordinary cheats operation row drift: {name}')
        body = extract(source, name)
        semantic = re.sub(r'//[^\n]*', '', body)
        if 'LOOKUP_FUNC(' in semantic:
            raise RuntimeError(f'{name}: emitted operation makes an indirect call')
        called = set(DIRECT_CALL.findall(semantic))
        if called != set(row['imports']):
            raise RuntimeError(f'{name}: emitted call closure drift: missing={sorted(set(row["imports"]) - called)}, '
                               f'extra={sorted(called - set(row["imports"]))}')
        bodies.append(body)
    digest = hashlib.sha256(source_bytes).hexdigest()
    return ('/* Generated by tests/extract_ordinary_cheats.py from heap_patch.c; do not edit. */\n'
            f'#define ORDINARY_CHEATS_SOURCE_SHA256 "{digest}"\n' + '\n'.join(bodies))


def main(argv):
    if len(argv) != 4:
        raise SystemExit('usage: extract_ordinary_cheats.py HEAP_PATCH_C HEAP_ELF OUTPUT_INC')
    source_path, elf_path, output = Path(argv[1]), Path(argv[2]), Path(argv[3])
    check_sections(elf_path)
    text = fixture(source_path.read_bytes())
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(text, encoding='utf-8', newline='\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv))
