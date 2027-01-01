"""Check in-place ELF guest binding using a synthetic read-only data segment."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import package_player as package


PAYLOAD = b"baseline_boot_patch_bin"
SIZE = PAYLOAD + b"_size"
OBJECT = "CMakeFiles/TooieBaseline.dir/baseline/baseline_boot_patch_bin.c.o"
PLAYER = "baseline/player-bin/BanjoTooieScurvyDogPort"


def data_elf(guest):
    """ELF64 header, one read-only LOAD, two global objects, no code or entry point."""
    data = guest + struct.pack("<Q", len(guest))
    strings = b"\0.rodata\0.symtab\0.strtab\0" + PAYLOAD + b"\0" + SIZE + b"\0"
    symbols = bytearray(24)  # reserved symbol zero
    for name, offset, size in ((PAYLOAD, 0, len(guest)), (SIZE, len(guest), 8)):
        symbols.extend(struct.pack("<IBBHQQ", strings.index(name), 0x11, 0, 1, 0x1000 + offset, size))
    data_offset = 64 + 56
    symbols_offset = data_offset + len(data)
    strings_offset = symbols_offset + len(symbols)
    section_offset = strings_offset + len(strings)
    ident = b"\x7fELF\x02\x01\x01"
    header = struct.pack("<16sHHIQQQIHHHHHH", ident, 2, 62, 1, 0, 64, section_offset, 0, 64, 56, 1, 64, 4, 3)
    segment = struct.pack("<IIQQQQQQ", 1, 4, data_offset, 0x1000, 0, len(data), len(data), 8)
    sections = bytearray(64)
    for name, kind, flags, address, offset, size, link, info, alignment, entry_size in (
        (b".rodata", 1, 2, 0x1000, data_offset, len(data), 0, 0, 8, 0),
        (b".symtab", 2, 0, 0, symbols_offset, len(symbols), 3, 1, 8, 24),
        (b".strtab", 3, 0, 0, strings_offset, len(strings), 0, 0, 1, 0),
    ):
        sections.extend(struct.pack("<IIQQQQIIQQ", strings.index(name), kind, flags, address,
                                    offset, size, link, info, alignment, entry_size))
    return header + segment + data + symbols + strings + sections


class GuestBinding(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.build = Path(directory.name).resolve()
        self.exe = self.build / PLAYER
        self.mapping = self.exe.with_name("TooieBaseline.map")
        self.guest = self.build / "guest/patch/boot.bin"
        self.exe.parent.mkdir(parents=True)
        self.guest.parent.mkdir(parents=True)
        self.payload = b"guest123" * 2880
        self.guest.write_bytes(self.payload)
        self.exe.write_bytes(data_elf(self.payload))
        self.map_text = f"""
Linker script and memory map
.rodata 0x1000 0x{len(self.payload)+8:x}
 .rodata 0x1000 0x{len(self.payload)+8:x} {OBJECT}
                0x1000 {PAYLOAD.decode()}
                0x{0x1000+len(self.payload):x} {SIZE.decode()}
OUTPUT({PLAYER} elf64-x86-64)
Cross Reference Table
Symbol File
{PAYLOAD.decode()} {OBJECT}
{SIZE.decode()} {OBJECT}
"""
        self.mapping.write_text(self.map_text)
        (self.build / "CMakeCache.txt").write_text(
            f"CMAKE_HOME_DIRECTORY:INTERNAL={package.ROOT}\nCMAKE_CACHEFILE_DIR:INTERNAL={self.build}\n"
            "CMAKE_GENERATOR:INTERNAL=Ninja\nTOOIE_BASELINE:BOOL=ON\n", encoding="utf-8")
        source = "baseline/baseline_boot_patch_bin.c"
        row = {"directory": str(self.build), "file": source, "command": f"gcc -o {OBJECT} -c {source}"}
        (self.build / "compile_commands.json").write_text(json.dumps([row]))

    def test_current_player(self):
        result = package.check_elf_player(self.build)
        self.assertEqual(result["embedded_sha256"], package.digest(self.guest))
        self.assertEqual(result["embedded_bytes"], len(self.payload))
        self.assertEqual(set(result["symbol_owners"].values()), {OBJECT})
        for key in ("state_offset", "state_bytes", "state_vram", "layout_sha256"):
            self.assertIsNone(result[key])

    def test_current_commands(self):
        tools = package.ROOT / "tools"
        commands = [
            [tools / "package_player.py", "check-elf", "--build-dir", self.build],
            [tools / "baseline/verify_guest_binding.py", self.exe, self.mapping, self.guest,
             "--format", "elf", "--build", self.build],
        ]
        for command in commands:
            with self.subTest(command=command):
                output = subprocess.check_output([sys.executable, "-B", *command], text=True, timeout=15)
                self.assertEqual(json.loads(output), package.check_elf_player(self.build))
        self.assertFalse((self.build / package.RECEIPT_NAME).exists())

    def test_wrong_compiler_owner(self):
        database = self.build / "compile_commands.json"
        rows = json.loads(database.read_text())
        database.write_text(json.dumps(rows * 2))
        with self.assertRaisesRegex(ValueError, "one compiled owner"):
            package.check_elf_player(self.build)
        database.write_text(json.dumps(rows).replace(OBJECT, "../other/" + OBJECT))
        with self.assertRaisesRegex(ValueError, "outside build root"):
            package.check_elf_player(self.build)

    def test_wrong_image_or_size(self):
        self.guest.write_bytes(b"!" + self.payload[1:])
        with self.assertRaisesRegex(ValueError, "embedded payload differs"):
            package.check_elf_player(self.build)
        self.guest.write_bytes(self.payload[:-1])
        with self.assertRaisesRegex(ValueError, "symbol size differs"):
            package.check_elf_player(self.build)

    def test_foreign_map(self):
        for old, new, reason in (
            (PLAYER, "../other/player", "different executable"),
            (OBJECT, "../other/" + OBJECT, "unexpected embedded symbol owner"),
            (".rodata 0x1000", ".rodata 0x1010", "allocation layout"),
        ):
            with self.subTest(reason=reason):
                self.mapping.write_text(self.map_text.replace(old, new))
                with self.assertRaisesRegex(ValueError, reason):
                    package.check_elf_player(self.build)

    def test_explicit_historical_layout(self):
        layout = self.build / "layout.h"
        text = (f"#define TOOIE_BRIDGE_IMAGE_BYTES {len(self.payload)}u\n"
                "#define TOOIE_BRIDGE_STATE_IMAGE_OFFSET 4u\n#define TOOIE_BRIDGE_STATE_VRAM 0x80801004u\n")
        layout.write_text(text)

        def check():
            return package.guest_gate.check(self.exe, self.mapping, self.guest, layout, fmt="elf", build=self.build)

        self.assertEqual(check()["state_bytes"], 23036)
        for candidate, reason in ((text + text, "duplicated"), (text.replace("4u", "5u"), "outside image"),
                                  (text.replace("0x80801004", "0x80801008"), "VRAM extent")):
            layout.write_text(candidate)
            with self.assertRaisesRegex(ValueError, reason):
                check()


if __name__ == "__main__":
    unittest.main()
