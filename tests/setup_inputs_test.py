"""Check local player input handling using temporary, synthetic files only."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import export_guest_data_syms as symbols
import generate_local


class PlayerInputs(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name) / "Local inputs \u00e9 \u99ac"
        self.folder.mkdir()

    def test_bad_rom_stops_before_any_command_or_output(self):
        rom = self.folder / "invalid.z64"
        rom.write_bytes(b"Not a game")
        output = self.folder / "logs"
        with patch.object(generate_local, "run", side_effect=AssertionError("invoked another tool")):
            with self.assertRaisesRegex(RuntimeError, "NTSC-U ROM identity mismatch"):
                generate_local.main(["--player", "--stage", "inputs", "--rom", str(rom),
                                     "--evidence", str(output)])
        self.assertFalse(output.exists())

    def test_incomplete_or_changed_local_pair_cannot_substitute(self):
        functions = b"[section]\n"
        addresses = b'{"a":[1],"b":[1]}\n'
        pins = {"functions.toml": hashlib.sha256(functions).hexdigest(),
                "addresses.json": hashlib.sha256(addresses).hexdigest()}
        functions_file = self.folder / "functions.toml"
        address_file = self.folder / "addresses.json"
        with patch.object(symbols, "reference_pins", return_value=pins):
            functions_file.write_bytes(functions.replace(b"\n", b"\r\n"))
            self.assertEqual(symbols.read_reference(self.folder, "functions.toml"), functions)
            with self.assertRaises(FileNotFoundError):
                symbols.read_reference(self.folder, "addresses.json")
            address_file.write_bytes(addresses)
            self.assertEqual(symbols.read_reference(self.folder, "addresses.json"), addresses)
            address_file.write_bytes(addresses.replace(b"\n", b"\r\n"))
            with self.assertRaises(symbols.ExportError):
                symbols.read_reference(self.folder, "addresses.json")
            functions_file.write_bytes(b"[different]\n")
            with self.assertRaises(symbols.ExportError):
                symbols.read_reference(self.folder, "functions.toml")


if __name__ == "__main__":
    unittest.main()
