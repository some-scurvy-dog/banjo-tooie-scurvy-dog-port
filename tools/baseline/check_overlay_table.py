#!/usr/bin/env python3
"""Configure check: the generated overlay section table is strictly ROM-ascending.

The runtime's init_overlays sorts the generated section_table in place by ROM address, and the generated
overlay ID table names positions in that table. Sorting keys that are already strictly ascending moves no row,
so every ID keeps naming its section. Equal or descending ROM addresses could be permuted, so they are refused.
Standard library only; reads the table text and never writes.

    python -I tools/baseline/check_overlay_table.py <raw>/recomp_overlays.inl
"""
import re
import sys
from pathlib import Path

# One N64Recomp section_table row per line. Function rows start "{ .func =" and relocation rows "{ .offset =",
# so this anchor matches section rows only.
ROW = re.compile(r'^    \{ \.rom_addr = 0x([0-9A-F]{8}), \.ram_addr = ', re.M)


def main():
    if len(sys.argv) != 2:
        sys.exit('usage: check_overlay_table.py RECOMP_OVERLAYS_INL')
    path = Path(sys.argv[1])
    roms = [int(value, 16) for value in ROW.findall(path.read_text(encoding='utf-8'))]
    if not roms:
        sys.exit(f'no section_table rows parsed from {path}')
    for row in range(1, len(roms)):
        if roms[row] <= roms[row - 1]:
            sys.exit(f'overlay section_table is not strictly ROM-ascending at row {row}: '
                     f'0x{roms[row - 1]:08X} then 0x{roms[row]:08X}')
    print(f'overlay section_table: {len(roms)} rows, strictly ROM-ascending')


if __name__ == '__main__':
    main()
