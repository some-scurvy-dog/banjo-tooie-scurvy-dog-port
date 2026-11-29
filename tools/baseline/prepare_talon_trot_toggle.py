"""Component-qualified four Trot replacements and two guest owner helpers."""
import hashlib
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from prepare_cpu625 import facts
import guest_build_inputs
# The toggle import's slot value comes from the render_bridge.ld ledger, never restated here.
SLOTS = guest_build_inputs.source_ledger_slots()
BODIES = ["bs_setState", "bainput_update", "func_80800710_bsbtrot", "func_800F86D8"]
HELPERS = ["tooie_trot_toggle_retire", "tooie_trot_toggle_move"]
EXPORTS = set(BODIES + HELPERS)
IMPORTS = {"tooie_baseline_trot_toggle", "func_8009CAAC", "func_8009CAF8",
    "func_8009CA70", "func_8008E39C", "bakey_released", "bakey_pressed",
    "func_800D8FF8", "func_800F0E00", "bainput_enable", "func_800F46D8", "D_80135490"}

def inspect_object(path):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        assert elf.elfclass == 32 and not elf.little_endian and elf["e_machine"] == "EM_MIPS"
        flags = elf["e_flags"]
        assert flags & 0xF0000000 == 0x10000000 and flags & 0xF000 == 0x1000
        assert not flags & 0x20
        symbols = list(elf.get_section_by_name(".symtab").iter_symbols())
        defined = [s for s in symbols if s["st_info"]["type"] == "STT_FUNC" and s["st_shndx"] != "SHN_UNDEF"]
        # The declared public names are the object's globals; its source statics are measured (ordinary .text).
        definitions = {s.name for s in defined if s["st_info"]["bind"] != "STB_LOCAL"}
        private = sorted(s.name for s in defined if s["st_info"]["bind"] == "STB_LOCAL")
        imports = {s.name for s in symbols if s.name and s["st_shndx"] == "SHN_UNDEF"}
        assert definitions == EXPORTS, definitions
        assert imports == IMPORTS, imports
        allocated = {s.name for s in elf.iter_sections() if s["sh_flags"] & 2 and s["sh_size"]}
        assert allocated == {".recomp_patch", ".text", ".data", ".reginfo", ".MIPS.abiflags"}, allocated
        state = elf.get_section_by_name(".data")
        assert state["sh_type"] == "SHT_PROGBITS" and state["sh_flags"] & 7 == 3
        functions = {}

        for symbol in defined:
            expected_section = ".recomp_patch" if symbol.name in BODIES else ".text"
            assert elf.get_section(symbol["st_shndx"]).name == expected_section, symbol.name
            code = elf.get_section(symbol["st_shndx"]).data()
            start, size = symbol["st_value"], symbol["st_size"]
            words = [int.from_bytes(code[i:i+4], "big") for i in range(start, start+size, 4)]
            frames = [0x10000 - (w & 0xFFFF) for w in words
                      if w >> 16 == 0x27BD and w & 0x8000]
            assert len(frames) <= 1 and all(0 < f <= 512 and f % 8 == 0 for f in frames)
            functions[symbol.name] = {"offset": start, "size": size, "frame_bytes": frames[0] if frames else 0, "section": elf.get_section(symbol["st_shndx"]).name}
        relocations = []
        for section in elf.iter_sections():
            if not isinstance(section, RelocationSection):
                continue
            table = elf.get_section(section["sh_link"])
            for relocation in section.iter_relocations():
                target = table.get_symbol(relocation["r_info_sym"])
                relocations.append({"section": section.name, "offset": relocation["r_offset"],
                    "kind": relocation["r_info_type"], "symbol": target.name})
        return {"elf_flags": flags, "definitions": sorted(definitions), "imports": sorted(imports),
                "allocated_sections": sorted(allocated), "functions": functions, "private": private, "relocations": relocations}


def compile_owner(root, out, run, flags, win):
    # B2: guest_build_inputs owns this role's source, object, log and its declared A7 src root.
    row = guest_build_inputs.camera_row(root, out, guest_build_inputs.TALON_TROT_TOGGLE_ROLE, flags, win)
    obj = row.object
    command = list(row.argv)
    (result,) = guest_build_inputs.produce_compiles(root, [row], run)
    record = facts(obj)
    record["object_contract"] = inspect_object(obj)
    record["compile_argv"] = [str(x) for x in command]
    record["inputs"] = row.input_hashes()
    record["inputs"][str(Path(__file__))] = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
    record["compiled"] = result["compiled"]
    record["dependencies"] = [str(path) for path in result["dependencies"]]
    return record


def linked(elf):
    symbols = {s.name: s for s in elf.get_section_by_name(".symtab").iter_symbols() if s.name}
    text_index = elf.get_section_index(".text")
    data = elf.get_section_by_name(".data")
    patch_index = elf.get_section_index(".recomp_patch")
    # A6-L1: the slot is its symbol inside the shared .data output; no placement is derived from a neighbour.
    # L1-CODE: the helpers are symbols inside the one shared .text output; prepare_camera_bridge.text_linked measures it.
    slot = symbols["tooie_trot_toggle_slot"]
    assert data and data["sh_type"] == "SHT_PROGBITS" and slot["st_shndx"] == elf.get_section_index(".data")
    offset = slot["st_value"] - data["sh_addr"]
    # Measured extent: the guest's struct TrotToggleSlot (owner, last_current, phase) owns the layout and the fixture loads
    # the linked initializer; no size or value is restated here.
    size = slot["st_size"]
    assert size > 0 and slot["st_value"] % 4 == 0 and 0 <= offset and offset + size <= data["sh_size"]
    assert all(symbols[n]["st_shndx"] == patch_index and symbols[n]["st_size"] for n in BODIES)
    assert all(symbols[n]["st_shndx"] == text_index and symbols[n]["st_size"]
               and symbols[n]["st_value"] % 4 == 0 for n in HELPERS)
    assert symbols["tooie_baseline_trot_toggle"]["st_value"] == SLOTS["tooie_baseline_trot_toggle"]
    assert slot["st_value"] + size <= 0x81000000
    helpers = {n: (symbols[n]["st_value"], symbols[n]["st_size"]) for n in HELPERS}
    return dict(helpers=helpers, slot_address=slot["st_value"], slot_size=size,
        helpers_end=max(a + z for a, z in helpers.values()))