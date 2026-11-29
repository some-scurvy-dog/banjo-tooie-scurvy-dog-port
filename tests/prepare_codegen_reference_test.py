import tempfile
import unittest
from pathlib import Path

import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from prepare_codegen import compare_reference, generated_registry_count, generated_registry_coverage
from render_wrapper_contract import ORDINARY_ACTOR_BUNDLE, bundle_parameters, restoration_rows


class ReferenceComparisonTest(unittest.TestCase):
    def test_only_crlf_is_normalized_and_reported(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            generated = root / "generated"
            retained = root / "retained"
            generated.mkdir()
            retained.mkdir()
            (generated / "funcs_1.c").write_bytes(b"one\ntwo\n")
            (retained / "funcs_1.c").write_bytes(b"one\r\ntwo\r\n")

            result = compare_reference(generated, retained)

            self.assertEqual(result["changed"], [])
            self.assertEqual(result["normalized_line_endings"], ["funcs_1.c"])

    def test_content_drift_still_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            generated = root / "generated"
            retained = root / "retained"
            generated.mkdir()
            retained.mkdir()
            (generated / "funcs_1.c").write_bytes(b"one\nchanged\n")
            (retained / "funcs_1.c").write_bytes(b"one\r\ntwo\r\n")

            with self.assertRaisesRegex(RuntimeError, "funcs_1.c"):
                compare_reference(generated, retained)

    def test_binary_crlf_bytes_are_not_normalized(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            generated = root / "generated"
            retained = root / "retained"
            generated.mkdir()
            retained.mkdir()
            (generated / "fixture.bin").write_bytes(b"one\ntwo\n")
            (retained / "fixture.bin").write_bytes(b"one\r\ntwo\r\n")

            with self.assertRaisesRegex(RuntimeError, "fixture.bin"):
                compare_reference(generated, retained)


# The pinned N64Recomp emitter's exact recomp_overlays.inl line formats (codegen main.cpp), as the same format
# strings. Text built from them is a synthetic maintained test fixture, not a generated or original payload.
FUNC_ARRAY_LINE = "static FuncEntry {}[] = {{\n"
FUNC_ENTRY_LINE = "    {{ .func = {}, .offset = 0x{:08X}, .rom_size = 0x{:08X} }},\n"
SECTION_ROW_LINE = ("    {{ .rom_addr = 0x{0:08X}, .ram_addr = 0x{1:08X}, .size = 0x{2:08X}, .funcs = {3}, "
                    ".num_funcs = ARRLEN({3}), .relocs = {4}, .num_relocs = {5}, .index = {6} }},\n")
SECTION_TABLE_LINE = "static SectionTableEntry section_table[] = {\n"
ARRAY_END_LINE = "};\n"
# The full ordinary image's seven original sections (Root's normalized ROM, RAM base and extent) in ROM order, each
# with a synthetic emitter section index that never equals the row's table position.
SECTIONS = (
    (11, "boot", 4096, 2147484672, 16608),
    (12, "core1", 31628128, 2147557424, 201552),
    (13, "core2", 31829680, 2148013504, 676208),
    (300, "babackpack", 32874352, 2155872256, 1904),
    (400, "baeggcursor", 32907248, 2155872256, 1696),
    (450, "glcutDll", 34743952, 2155872256, 2048),
    (500, "scinfobar", 35065840, 2155872256, 3520),
)
# The actual accepted declaration: every restoration of the full ordinary bundle.
RESTORATIONS = restoration_rows(bundle_parameters(ORDINARY_ACTOR_BUNDLE))


def emitted_registry(sections=SECTIONS, extra_entries=(), named_arrays=None):
    """recomp_overlays.inl text: per section one ordinary nonreplacement entry at offset 0, then any extra
    (section, func, offset) entries; named_arrays optionally makes a section row name another array."""
    text = '#include "recomp.h"\n#include "boot_hooks.h"\n#include "funcs.h"\n#include "librecomp/sections.h"\n\n'
    table = SECTION_TABLE_LINE
    for index, name, rom, ram, size in sections:
        array = f"section_{index}_{name}_funcs"
        text += FUNC_ARRAY_LINE.format(array)
        text += FUNC_ENTRY_LINE.format(f"generated_{name}_entry", 0, 0x10)
        for section, func, offset in extra_entries:
            if section == name:
                text += FUNC_ENTRY_LINE.format(func, offset, 0x10)
        text += ARRAY_END_LINE
        row_array = (named_arrays or {}).get(name, array)
        table += SECTION_ROW_LINE.format(rom, ram, size, row_array, "nullptr", "0", index)
    return text + table + ARRAY_END_LINE + "const size_t num_sections = 501;\n"


class RegistryCountTest(unittest.TestCase):
    def write_registry(self, directory, **mutation):
        path = Path(directory) / "recomp_overlays.inl"
        path.write_text(emitted_registry(**mutation))
        return path

    def test_counts_emitted_entries_plus_proven_full_ordinary_restorations(self):
        self.assertEqual(len(RESTORATIONS), 23)
        self.assertEqual({(row["section_rom"], row["section_ram"], row["section_size"]) for row in RESTORATIONS},
                         {(rom, ram, size) for _index, _name, rom, ram, size in SECTIONS})
        self.assertTrue(all(position != row[0] for position, row in enumerate(SECTIONS)))
        with tempfile.TemporaryDirectory() as directory:
            path = self.write_registry(directory)

            self.assertEqual(generated_registry_count(path, len(SECTIONS)), len(SECTIONS) + len(RESTORATIONS))

    def test_each_restoration_joins_the_array_of_its_original_section_rom(self):
        arrays_by_rom = {rom: f"section_{index}_{name}_funcs" for index, name, rom, _ram, _size in SECTIONS}
        with tempfile.TemporaryDirectory() as directory:
            count, restored = generated_registry_coverage(
                self.write_registry(directory), len(SECTIONS), RESTORATIONS)
        self.assertEqual(count, len(SECTIONS) + len(RESTORATIONS))
        self.assertEqual([row["provider"] for row in restored], [row["provider"] for row in RESTORATIONS])
        self.assertEqual([row["generated_array"] for row in restored],
                         [arrays_by_rom[row["section_rom"]] for row in RESTORATIONS])
        alias = next(row for row in restored if row["provider"] == "tooie_core1_osInitialize")
        self.assertEqual((alias["original_symbol"], alias["generated_array"]), ("osInitialize", "section_12_core1_funcs"))

    def test_refuses_wrong_association_identity_provider_or_offset(self):
        boot = next(row for row in RESTORATIONS if row["section"] == ".boot")
        cases = (
            ("exactly once", dict(named_arrays={"core2": "section_12_core1_funcs"})),
            ("matches 2 generated sections", dict(sections=tuple(
                (index, name, 32874352 if name == "baeggcursor" else rom, ram, size)
                for index, name, rom, ram, size in SECTIONS))),
            ("RAM/extent differs", dict(sections=tuple(
                (index, name, rom, ram, size + 4 if name == "scinfobar" else size)
                for index, name, rom, ram, size in SECTIONS))),
            ("already registered: heap_realloc", dict(extra_entries=(("core1", "heap_realloc", 0x20),))),
            (f"{boot['provider']} offset 0x{boot['offset']:X} is already registered",
             dict(extra_entries=(("boot", "generated_boot_shadow", boot["offset"]),))),
        )
        with tempfile.TemporaryDirectory() as directory:
            for refusal, mutation in cases:
                with self.subTest(refusal=refusal):
                    path = self.write_registry(directory, **mutation)
                    with self.assertRaisesRegex(RuntimeError, refusal):
                        generated_registry_coverage(path, len(SECTIONS), RESTORATIONS)

    def test_format_drift_fails_closed(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "recomp_overlays.inl"
            path.write_text(
                "static FuncEntry section_0_boot_funcs[] = {\n"
                "    { .func = first, .offset = 0, .rom_size = 0x10 },\n"
                "};\n")

            with self.assertRaisesRegex(RuntimeError, "FuncEntry format drift"):
                generated_registry_count(path, 1)


if __name__ == "__main__":
    unittest.main()
