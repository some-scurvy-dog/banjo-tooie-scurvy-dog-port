#!/usr/bin/env python3
"""Prepare the replay-cadence (demo timing) operation fixture (O22).

Copies five translated guest bodies out of the pinned selected boot.c with the canonical extractor: the three helpers
(tooie_demo_begin, tooie_demo_record, tooie_demo_wait) and the two whole guest owners (func_800151BC, the frame-end
wait, and func_8001608C, the controller update). Each body's translated instruction comments are bound to its symbol
in the pinned MIPS ELF. The two owners are renamed *_candidate.

It also copies the two pinned ORIGINAL owners out of the protected base raw (build/.../baseline/raw, never the
selected camera raw, which omits them) and renames them *_original. Each original body is pinned by SHA-256. The base
raw original func_800151BC carries its three base-raw rows (first-sync entry, 0x800151E4 promotion, 0x800153CC yield
refusal); the fixture's doubles record them. Only that exact original refusal event is normalized for comparison;
the candidate has no refusal import. Original body pins and inherited-row checks remain unchanged.

Every call target of every copied body is checked against an exact closed set, so the test defines a double for each.
Generated products go only to OUTPUT.

The --source-sha256 and --elf-sha256 digests are the root's expected inputs. This script never relearns a hash and
never adapts to observed output. Every unexpected detail fails explicitly.

usage: prepare_baseline_demo_timing_fixture.py --root DIR --source BOOT_C --elf ELF
           --source-sha256 HEX --elf-sha256 HEX --base-raw DIR --output DIR
"""

import argparse
import hashlib
import importlib.util
import json
import os
import re
import struct
from collections import Counter
from pathlib import Path

HELPERS = ("tooie_demo_begin", "tooie_demo_record", "tooie_demo_wait")
OWNERS = ("func_800151BC", "func_8001608C")
HELPER_SECTION = ".tooie_demo_timing_helpers"
OWNER_SECTION = ".recomp_patch"
STATE_SECTION = ".tooie_demo_timing_state"
STATE_SYMBOL = "tooie_demo_timing_state"
# pending (+0) and active (+4): the two words the helpers access (demo_timing.h).
STATE_FIELD_BYTES = 8
RDRAM_BASE = 0x80000000
RDRAM_BYTES = 16 * 1024 * 1024

# Exact call targets of each copied body. The selected image calls original OS functions by their plain guest names;
# the base raw calls the runtime's *_recomp adapters. The test defines one recording double for both spellings.
CANDIDATE_CALLS = {
    "func_800151BC": frozenset("""osSetThreadPri func_80013500 func_80013488 osRecvMesg func_80015184 osViBlack func_80014F38
        osViSwapBuffer osDpGetStatus osViGetCurrentFramebuffer osViGetNextFramebuffer func_800134C4 func_80013474
        func_80081D28 osYieldThread tooie_demo_wait tooie_first_sync_enter_recomp tooie_first_sync_promotion_recomp""".split()),
    "func_8001608C": frozenset("""osGetThreadPri osSetThreadPri func_800A9CAC _glrecord_entrypoint_0 func_800A9CDC func_800D8FA0
        func_800DC0C0 func_80015D60 tooie_demo_begin tooie_demo_record""".split()),
}
ORIGINAL_CALLS = {
    "func_800151BC": frozenset("""baseline_first_sync_enter baseline_first_sync_promotion baseline_overlay_boundary_refusal
        func_80013474 func_80013488 func_800134C4 func_80013500 func_80014F38 func_80015184 func_80081D28
        osDpGetStatus_recomp osRecvMesg_recomp osSetThreadPri_recomp osViBlack_recomp osViGetCurrentFramebuffer_recomp
        osViGetNextFramebuffer_recomp osViSwapBuffer_recomp osYieldThread_recomp""".split()),
    "func_8001608C": frozenset("""_glrecord_entrypoint_0 func_80015D60 func_800A9CAC func_800A9CDC func_800D8FA0 func_800DC0C0
        osGetThreadPri_recomp osSetThreadPri_recomp""".split()),
}
# The base raw original bodies (canonical extractor text, LF), pinned. The base raw is not changed by O22.
ORIGINAL_BODY_PINS = {
    "func_800151BC": "942a60a0583773b2df972edeb618ba65ce1628f89de84483959831eaf22c17b3",
    "func_8001608C": "f392379af8f90b903a9c91b6ad9599a5da52affa26c1f9ca3f8f8dae5ab0ae22",
}
# The three base-raw rows the original func_800151BC carries, each directly before its instruction comment.
ORIGINAL_ROWS = (("baseline_first_sync_enter(rdram, ctx);", 0x800151BC),
                 ("baseline_first_sync_promotion(rdram, ctx);", 0x800151E4),
                 ("baseline_overlay_boundary_refusal(rdram, ctx, 0x800153CC);", 0x800153CC))

HELPERS_INC = "demo_timing_helpers.inc"
BODIES_INC = "demo_timing_bodies.inc"
ORIGINALS_INC = "demo_timing_originals.inc"
CONFIG_H = "demo_timing_fixture_config.h"
CUSTODY_JSON = "demo_timing_custody.json"
OUTPUTS = (HELPERS_INC, BODIES_INC, ORIGINALS_INC, CONFIG_H, CUSTODY_JSON)
LEGACY_OUTPUTS = ("demo_timing_thunks.inc",)

EM_MIPS = 8
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_NOBITS = 8
SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHF_EXECINSTR = 0x4
STT_OBJECT = 1
STT_FUNC = 2
STT_SECTION = 3
STB_GLOBAL = 1
STV_DEFAULT = 0

_DIGEST = re.compile(r"[0-9a-f]{64}")
# N64Recomp precedes each translated instruction with "// 0xVVVVVVVV: <disassembly>".
_INSTRUCTION_COMMENT = re.compile(r"(?m)^[ \t]*// 0x([0-9A-Fa-f]{8}):")
_CALL = re.compile(r"\b([A-Za-z_]\w*)\s*\(\s*rdram\b")
_INDIRECT = re.compile(r"LOOKUP_FUNC|\)\s*\(\s*rdram\b")
_GP = re.compile(r"ctx->r28\b")
_CANONICAL = re.compile(r"(?m)^RECOMP_FUNC void (\w+)\(uint8_t\* rdram, recomp_context\* ctx\) \{")


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _hex(value: int) -> str:
    return f"0x{value:08X}"


def _read(label: str, path: Path) -> bytes:
    if not path.is_file():
        raise RuntimeError(f"missing {label}: {path}")
    return path.read_bytes()


def _pin(label: str, data: bytes, expected: str) -> None:
    actual = _sha256(data)
    if actual != expected:
        raise RuntimeError(
            f"{label} SHA256 {actual} differs from the expected {expected}; "
            "stale input (expected identities are supplied, never relearned)")


def _text(data: bytes) -> str:
    # Same universal-newline decoding as extract_heap_realloc.main.
    return data.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")


def _write(path: Path, data: bytes) -> None:
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_bytes(data)
    os.replace(temporary, path)


def _relative(root: Path, path: Path) -> str:
    try:
        return path.relative_to(root).as_posix()
    except ValueError:
        return path.as_posix()


def _load_extractor(root: Path):
    """Load the maintained canonical extractor by path; it is used with an explicit allowed tuple."""
    path = root / "tests" / "extract_heap_realloc.py"
    if not path.is_file():
        raise RuntimeError(f"missing canonical extractor: {path}")
    spec = importlib.util.spec_from_file_location("extract_heap_realloc", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    if not callable(getattr(module, "extract", None)):
        raise RuntimeError(f"{path} does not provide extract()")
    return path, module


def _output_directory(root: Path, output: Path) -> Path:
    output = output.resolve()
    inside_root = output.is_relative_to(root)
    inside_build = output.is_relative_to(root / "build")
    if output == root or (inside_root and not inside_build):
        raise RuntimeError(f"--output {output} must be a build directory, not maintained source under {root}")
    return output


# ---------------------------------------------------------------------------------------------
# ELF32 big-endian MIPS reading
# ---------------------------------------------------------------------------------------------

def _c_string(table: bytes, offset: int) -> str:
    end = table.find(b"\0", offset)
    if offset >= len(table) or end < 0:
        raise RuntimeError(f"ELF string offset {offset} is outside its table")
    return table[offset:end].decode("utf-8", errors="replace")


def _parse_elf(data: bytes):
    """Return (sections, symbols) of a 32-bit big-endian MIPS ELF with exactly one symbol table."""
    if len(data) < 52 or data[:4] != b"\x7fELF":
        raise RuntimeError("--elf is not an ELF file")
    if data[4] != 1 or data[5] != 2 or data[6] != 1:
        raise RuntimeError("--elf is not a version-1 big-endian ELF32")
    fields = struct.unpack_from(">HHIIIIIHHHHHH", data, 16)
    machine, section_offset, section_entry, section_count, names_index = (
        fields[1], fields[5], fields[10], fields[11], fields[12])
    if machine != EM_MIPS:
        raise RuntimeError(f"--elf machine {machine} is not MIPS ({EM_MIPS})")
    if section_entry != 40 or section_count == 0 or names_index >= section_count:
        raise RuntimeError("--elf has an unsupported section header table")
    if section_offset + section_count * 40 > len(data):
        raise RuntimeError("--elf section header table is truncated")
    headers = [struct.unpack_from(">10I", data, section_offset + 40 * index) for index in range(section_count)]

    def contents(header) -> bytes:
        kind, offset, size = header[1], header[4], header[5]
        if kind == SHT_NOBITS:
            return b""
        if offset + size > len(data):
            raise RuntimeError("--elf section contents are truncated")
        return data[offset:offset + size]

    names = contents(headers[names_index])
    sections = [{"index": index, "name": _c_string(names, header[0]), "type": header[1], "flags": header[2],
                 "addr": header[3], "offset": header[4], "size": header[5], "link": header[6],
                 "entsize": header[9]} for index, header in enumerate(headers)]
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    if len(tables) != 1:
        raise RuntimeError(f"--elf has {len(tables)} symbol tables; expected exactly one")
    table = tables[0]
    if table["entsize"] != 16 or table["size"] % 16 or table["link"] >= section_count:
        raise RuntimeError("--elf symbol table has an unsupported layout")
    entries = contents(headers[table["index"]])
    strings = contents(headers[table["link"]])
    symbols = []
    for offset in range(16, len(entries), 16):
        name, value, size, info, other, section_index = struct.unpack_from(">IIIBBH", entries, offset)
        symbols.append({"name": _c_string(strings, name), "value": value, "size": size, "type": info & 0xF,
                        "bind": info >> 4, "visibility": other & 0x3, "section": section_index})
    return sections, symbols


def _one_section(sections, name: str):
    found = [section for section in sections if section["name"] == name]
    if len(found) != 1:
        raise RuntimeError(f"--elf has {len(found)} {name} sections; expected exactly one")
    return found[0]


def _one_symbol(symbols, name: str):
    found = [symbol for symbol in symbols if symbol["name"] == name]
    if len(found) != 1:
        raise RuntimeError(f"--elf has {len(found)} {name} symbols; expected exactly one")
    return found[0]


def _function(symbols, section, name: str) -> dict:
    symbol = _one_symbol(symbols, name)
    if (symbol["type"] != STT_FUNC or symbol["bind"] != STB_GLOBAL or symbol["visibility"] != STV_DEFAULT
            or symbol["section"] != section["index"]):
        raise RuntimeError(f"{name} is not a default-visibility global function in {section['name']}")
    if symbol["size"] <= 0 or symbol["size"] % 4 or symbol["value"] % 4:
        raise RuntimeError(f"{name} has unexpected address {_hex(symbol['value'])} or size {symbol['size']:#x}")
    return {"address": symbol["value"], "size": symbol["size"]}


def _verify_helper_section(sections, symbols):
    """The helper section holds exactly the three exported helpers, tiled without gaps."""
    section = _one_section(sections, HELPER_SECTION)
    executable = SHF_ALLOC | SHF_EXECINSTR
    if section["type"] != SHT_PROGBITS or (section["flags"] & executable) != executable or section["flags"] & SHF_WRITE:
        raise RuntimeError(f"{HELPER_SECTION} is not an allocated, executable, read-only PROGBITS section")
    members = sorted(s["name"] for s in symbols if s["section"] == section["index"] and s["type"] != STT_SECTION)
    if members != sorted(HELPERS):
        raise RuntimeError(f"{HELPER_SECTION} holds {members}; expected exactly {sorted(HELPERS)}")
    helpers = {name: _function(symbols, section, name) for name in HELPERS}
    cursor = section["addr"]
    for name in sorted(HELPERS, key=lambda helper: helpers[helper]["address"]):
        if helpers[name]["address"] != cursor:
            raise RuntimeError(f"{name} leaves a gap or overlap in {HELPER_SECTION}")
        cursor += helpers[name]["size"]
    if cursor != section["addr"] + section["size"]:
        raise RuntimeError(f"{HELPER_SECTION} size {section['size']:#x} is not exactly the three helpers")
    return helpers


def _verify_owners(sections, symbols):
    """Both whole owners are global functions in .recomp_patch."""
    section = _one_section(sections, OWNER_SECTION)
    executable = SHF_ALLOC | SHF_EXECINSTR
    if section["type"] != SHT_PROGBITS or (section["flags"] & executable) != executable or section["flags"] & SHF_WRITE:
        raise RuntimeError(f"{OWNER_SECTION} is not an allocated, executable, read-only PROGBITS section")
    return {name: _function(symbols, section, name) for name in OWNERS}


def _verify_state(data: bytes, sections, symbols) -> dict:
    """The state section is the measured global tooie_demo_timing_state covering its two accessed words."""
    section = _one_section(sections, STATE_SECTION)
    writable = SHF_ALLOC | SHF_WRITE
    if section["type"] != SHT_PROGBITS or (section["flags"] & writable) != writable or section["flags"] & SHF_EXECINSTR:
        raise RuntimeError(f"{STATE_SECTION} is not an allocated, writable, non-executable PROGBITS section")
    size = section["size"]
    if size < STATE_FIELD_BYTES or section["addr"] % 4:
        raise RuntimeError(f"{STATE_SECTION} ({size} bytes) does not cover pending and active at a word-aligned address")
    symbol = _one_symbol(symbols, STATE_SYMBOL)
    if (symbol["type"] != STT_OBJECT or symbol["bind"] != STB_GLOBAL or symbol["size"] != size
            or symbol["value"] != section["addr"] or symbol["section"] != section["index"]):
        raise RuntimeError(f"{STATE_SYMBOL} is not the global object filling {STATE_SECTION}")
    if not RDRAM_BASE <= section["addr"] <= RDRAM_BASE + RDRAM_BYTES - size:
        raise RuntimeError(f"{STATE_SYMBOL} at {_hex(section['addr'])} is outside the fixture's 16 MiB RDRAM")
    return {"address": section["addr"], "size": size}


# ---------------------------------------------------------------------------------------------
# Translated bodies
# ---------------------------------------------------------------------------------------------

def _calls(body: str) -> Counter:
    return Counter(_CALL.findall(body[body.index("{") + 1:]))


def _verify_translated(name: str, body: str, symbol: dict, calls: frozenset) -> dict:
    """No indirect calls or $gp references; exactly the declared call targets; comments span exactly the ELF symbol."""
    inner = body[body.index("{") + 1:]
    indirect = _INDIRECT.search(inner)
    if indirect:
        raise RuntimeError(f"{name}: indirect call {indirect.group(0)!r}; these bodies have none")
    gp = _GP.search(inner)
    if gp:
        raise RuntimeError(f"{name}: references {gp.group(0)}; these bodies use no gp-relative state")
    targets = set(_calls(body)) - {"do_lwl", "do_lwr", "do_swl", "do_swr"}
    if targets != set(calls):
        raise RuntimeError(f"{name}: calls {sorted(targets)}; expected exactly {sorted(calls)}")
    seen = [int(address, 16) for address in _INSTRUCTION_COMMENT.findall(inner)]
    expected = list(range(symbol["address"], symbol["address"] + symbol["size"], 4))
    if list(dict.fromkeys(seen)) != expected:
        raise RuntimeError(f"{name}: translated instruction comments do not span ELF "
                           f"{_hex(symbol['address'])}+{symbol['size']:#x} exactly")
    repeated = max(Counter(seen).values())
    if repeated > 2:
        raise RuntimeError(f"{name}: an instruction comment repeats {repeated} times (delay-slot copies allow at most 2)")
    return {"instructions": len(expected), "comment_lines": len(seen), "body_sha256": _sha256(body.encode("utf-8"))}


def _rename(body: str, name: str, suffix: str) -> str:
    head = f"RECOMP_FUNC void {name}(uint8_t* rdram, recomp_context* ctx) {{"
    if not body.startswith(head):
        raise RuntimeError(f"{name}: unexpected definition line")
    return f"RECOMP_FUNC void {name}{suffix}(uint8_t* rdram, recomp_context* ctx) {{" + body[len(head):]


def _originals(base_raw: Path, extractor):
    """The two pinned ORIGINAL owners from the protected base raw, each defined exactly once there."""
    found = {name: [] for name in OWNERS}
    for path in sorted(base_raw.glob("funcs_*.c")):
        text = _text(path.read_bytes())
        for name in sorted(set(_CANONICAL.findall(text)) & set(OWNERS)):
            body = extractor.extract(text, name, allowed=OWNERS)
            _pin(f"base raw original {name}", body.encode("utf-8"), ORIGINAL_BODY_PINS[name])
            found[name].append((path, body))
    for name, rows in found.items():
        if len(rows) != 1:
            raise RuntimeError(f"base raw original {name}: expected one definition, found {len(rows)}")
    bodies, custody = {}, {}
    for name in OWNERS:
        path, body = found[name][0]
        targets = set(_calls(body))
        if targets != set(ORIGINAL_CALLS[name]):
            raise RuntimeError(f"base raw original {name}: calls {sorted(targets)}; expected {sorted(ORIGINAL_CALLS[name])}")
        if _INDIRECT.search(body[body.index("{") + 1:]):
            raise RuntimeError(f"base raw original {name}: unexpected indirect call")
        if name == "func_800151BC":
            for text, pc in ORIGINAL_ROWS:
                site = f"    {text}\n    // {_hex(pc)}:"
                if body.count(f"    {text}\n") != 1 or site not in body:
                    raise RuntimeError(f"base raw original {name}: row {text!r} is not exactly once before {_hex(pc)}")
        bodies[name] = _rename(body, name, "_original")
        custody[name] = {"source": path.name, "source_sha256": _sha256(path.read_bytes()),
                         "body_sha256": ORIGINAL_BODY_PINS[name]}
    return bodies, custody


# ---------------------------------------------------------------------------------------------

def main() -> int:
    parser = argparse.ArgumentParser(description="Prepare the replay-cadence operation fixture.")
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--source-sha256", required=True)
    parser.add_argument("--elf-sha256", required=True)
    parser.add_argument("--base-raw", type=Path, required=True, help="protected baseline/raw directory")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    for flag, digest in (("--source-sha256", args.source_sha256), ("--elf-sha256", args.elf_sha256)):
        if not _DIGEST.fullmatch(digest):
            raise SystemExit(f"{flag} requires a lowercase 64-digit hex digest")

    root = args.root.resolve()
    if not root.is_dir():
        raise RuntimeError(f"--root {root} is not a directory")
    source_path = args.source.resolve()
    elf_path = args.elf.resolve()
    base_raw = args.base_raw.resolve()
    if source_path.name != "boot.c":
        raise RuntimeError(f"--source must be the selected boot.c, not {source_path.name}")
    if not base_raw.is_dir():
        raise RuntimeError(f"--base-raw {base_raw} is not a directory")

    output = _output_directory(root, args.output)
    output.mkdir(parents=True, exist_ok=True)
    for name in OUTPUTS + LEGACY_OUTPUTS:
        (output / name).unlink(missing_ok=True)
        (output / (name + ".tmp")).unlink(missing_ok=True)

    source_bytes = _read("--source", source_path)
    elf_bytes = _read("--elf", elf_path)
    _pin(source_path.name, source_bytes, args.source_sha256)
    _pin(elf_path.name, elf_bytes, args.elf_sha256)
    source = _text(source_bytes)
    extractor_path, extractor = _load_extractor(root)

    sections, symbols = _parse_elf(elf_bytes)
    helpers = _verify_helper_section(sections, symbols)
    owners = _verify_owners(sections, symbols)
    state = _verify_state(elf_bytes, sections, symbols)

    allowed = HELPERS + OWNERS
    translated, custody_bodies = {}, []
    for name in allowed:
        definitions = [match for match in _CANONICAL.findall(source) if match == name]
        if len(definitions) != 1:
            raise RuntimeError(f"expected one {name} body in {source_path.name}, found {len(definitions)}")
        body = extractor.extract(source, name, allowed=allowed)
        symbol = helpers[name] if name in HELPERS else owners[name]
        identity = _verify_translated(name, body, symbol, CANDIDATE_CALLS.get(name, frozenset()))
        translated[name] = body if name in HELPERS else _rename(body, name, "_candidate")
        custody_bodies.append({"name": name, "address": _hex(symbol["address"]), "size": symbol["size"], **identity})
    originals, custody_originals = _originals(base_raw, extractor)

    origin = ("// Generated by tests/prepare_baseline_demo_timing_fixture.py; do not edit.\n"
              f"// boot.c {args.source_sha256}; ELF {args.elf_sha256}.\n")
    macros = (
        ("DEMO_TIMING_SOURCE_SHA256", f"\"{args.source_sha256}\""),
        ("DEMO_TIMING_ELF_SHA256", f"\"{args.elf_sha256}\""),
        ("DEMO_TIMING_RDRAM_BYTES", f"{_hex(RDRAM_BYTES)}u"),
        ("DEMO_TIMING_STATE_ADDRESS", f"{_hex(state['address'])}u"),
        ("DEMO_TIMING_STATE_BYTES", f"{state['size']}u"),
        ("DEMO_TIMING_BEGIN_ADDRESS", f"{_hex(helpers['tooie_demo_begin']['address'])}u"),
        ("DEMO_TIMING_RECORD_ADDRESS", f"{_hex(helpers['tooie_demo_record']['address'])}u"),
        ("DEMO_TIMING_WAIT_ADDRESS", f"{_hex(helpers['tooie_demo_wait']['address'])}u"),
        ("DEMO_TIMING_WAIT_OWNER_ADDRESS", f"{_hex(owners['func_800151BC']['address'])}u"),
        ("DEMO_TIMING_UPDATE_OWNER_ADDRESS", f"{_hex(owners['func_8001608C']['address'])}u"),
    )
    products = {
        HELPERS_INC: (origin + "\n".join(translated[name] for name in HELPERS)).encode("utf-8"),
        BODIES_INC: (origin + "\n".join(translated[name] for name in OWNERS)).encode("utf-8"),
        ORIGINALS_INC: (origin + "// Pinned base raw originals.\n" + "\n".join(originals[name] for name in OWNERS)).encode("utf-8"),
        CONFIG_H: ("#pragma once\n" + origin + "".join(f"#define {macro} {value}\n" for macro, value in macros)).encode("utf-8"),
    }
    for name, data in products.items():
        _write(output / name, data)

    generator = Path(__file__).resolve()
    custody = {
        "schema": 2,
        "generator": {"path": _relative(root, generator), "sha256": _sha256(generator.read_bytes())},
        "extractor": {"path": _relative(root, extractor_path), "sha256": _sha256(extractor_path.read_bytes()),
                      "allowed": list(allowed)},
        "inputs": {
            "root": root.as_posix(),
            "source": {"path": source_path.as_posix(), "bytes": len(source_bytes), "sha256": args.source_sha256},
            "elf": {"path": elf_path.as_posix(), "bytes": len(elf_bytes), "sha256": args.elf_sha256},
            "base_raw": base_raw.as_posix(),
        },
        "state": {"section": STATE_SECTION, "symbol": STATE_SYMBOL, "address": _hex(state["address"]),
                  "size": state["size"]},
        "translated": custody_bodies,
        "originals": custody_originals,
        "candidate_calls": {name: sorted(calls) for name, calls in CANDIDATE_CALLS.items()},
        "original_calls": {name: sorted(calls) for name, calls in ORIGINAL_CALLS.items()},
        "outputs": {name: _sha256(data) for name, data in products.items()},
    }
    _write(output / CUSTODY_JSON, (json.dumps(custody, indent=2) + "\n").encode("utf-8"))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except RuntimeError as error:
        raise SystemExit(f"prepare_baseline_demo_timing_fixture: {error}")
