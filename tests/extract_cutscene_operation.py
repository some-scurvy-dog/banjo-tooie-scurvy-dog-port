#!/usr/bin/env python3
"""Extract the bounded full cutscene operation fixture.

Copies exactly the seven translated authored providers named by the trusted root binding record
(three cutscene callers plus the four minimum_cutscene policy helpers) from the pinned boot.c and
checks them against the pinned boot.bin, boot.elf, binding record and the three pinned codegen
siblings of boot.c. No original body, original table contents or image bytes are emitted. Stale
outputs are removed first; new outputs are written only after every check passes. The frame and
call checks are a finite compiler-form guard, not a formal CFG verifier.

Each function's extent is its current boot.elf symbol size (word-aligned, contained, nonoverlapping). Function bytes
must equal the image except at the actual ELF REL HI16/LO16 sites naming a supported absolute data target
(N64Recomp elf.cpp ORs non-relocatable reference immediates into the ROM word); only that full-word OR is applied.
The encoding facts and bound sizes, offsets, frames and stack depth are authenticated historical provenance only.
The per-provider direct-call tally stays a live fixture scope limit: a change of call topology needs a rebind.

usage: python -I tests/extract_cutscene_operation.py --source-sha256 HEX --image-sha256 HEX
       --elf-sha256 HEX --bindings-sha256 HEX --encoding-facts ENCODING_JSON --encoding-sha256 HEX
       BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR
"""

import argparse
import hashlib
import importlib.util
import json
import os
import re
import struct
import sys
try:
    import tomllib
except ModuleNotFoundError:
    import tomli as tomllib
from collections import Counter
from pathlib import Path

# Reuse the canonical body extractor by resolved sibling path, as the existing C extractors do.
_spec = importlib.util.spec_from_file_location(
    "extract_heap_realloc", Path(__file__).resolve().with_name("extract_heap_realloc.py"))
_extractor = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_extractor)

CALLERS = ("func_80800018_glcutDll", "func_808005AC_chintroticker", "func_808003BC_chintroticker")
POLICY = ("tooie_baseline_widescreen_frame", "tooie_baseline_cutscene_command",
          "tooie_baseline_cutscene_ticker_claim", "tooie_baseline_cutscene_ticker_retire")
NAMES = CALLERS + POLICY
SECTIONS = dict(zip(NAMES, (".recomp_force_patch",) * 3 + (".baseline_host_helpers",) * 4))
EXTERNALS = frozenset((
    "_gcfrontend_entrypoint_10", "_gcsectionDll_entrypoint_4", "_glintrosyncDll_entrypoint_4",
    "func_80015FA0", "func_80016B30", "func_80090708", "func_800A7990", "func_800A8230", "func_800A8264",
    "func_800C78CC", "func_800D8FF8", "func_800D9004", "func_800D9290", "func_800D92F4", "func_800D9330",
    "func_800DA298", "func_800DA524", "func_800DA544", "func_800DA9E4", "func_800EA05C", "func_800FE734",
    "func_800FE844", "func_80800000_glcutDll", "func_8080000C_glcutDll", "func_808004A8_chintroticker",
    "func_80800530_chintroticker", "set_widescreen", "tooie_baseline_presentation_publish",
    "tooie_baseline_presentation_settings"))
# Frozen author inputs; the trusted binding record must name exactly these source roots.
AUTHOR_SOURCES = {
    "patches/cutscene_patches.c": "66532469b63c1eefbd7f0fe5ce5fd67af7dcaff738ce854aacd23e796ea05bf0",
    "patches/minimum_cutscene.c":
        "0c095c0982191974f1b20de62c6132552782477d082ef420266fd774e800cba1",
    "include/minimum_presentation_abi.h":
        "06ea7875d59e3be8bfbdb53c16799c7bdde073695998ad756caaec91ad2a954d",
}
RUNTIME_HEADER = "190dd64184df17e3f24a78b761cda8bbfe639f9106d0d98ecc760ee84fe0616a"
PROFILE = {"TOOIE_BASELINE_HOST": 1, "TOOIE_PLAYER_BOUNDARY": 0, "TOOIE_ACTOR_PALETTE": 1}
# o32's incoming argument home; the authored stack bound itself is measured from the extracted frames and calls.
HOME_BYTES = 16
STATE_NAME, STATE_SECTION = "tooie_baseline_cutscene_state", ".baseline_host_state"
# generation (+0), glcut cause (+4), ticker owner (+8): the words the seven providers read and write.
STATE_FIELD_BYTES = 12
ABSOLUTE = ("D_801275E8", "D_8012762C", "widescreen_enabled")
TABLE_NAME, TABLE_SECTION, TABLE_GROUP = "D_808008C4_chintroticker", ".chintroticker", 3
TABLE_INDEX, TABLE_OFFSET, TABLE_ROWS, TABLE_STRIDE = 414, 0x8C4, 28, 4
DATA_USERS = {
    STATE_NAME: {"tooie_baseline_cutscene_command", "tooie_baseline_cutscene_ticker_claim",
                 "tooie_baseline_cutscene_ticker_retire", "tooie_baseline_widescreen_frame"},
    "widescreen_enabled": {"tooie_baseline_cutscene_command", "tooie_baseline_cutscene_ticker_claim",
                           "tooie_baseline_widescreen_frame"},
    "D_801275E8": {"func_80800018_glcutDll"},
    "D_8012762C": {"func_80800018_glcutDll"},
    TABLE_NAME: {"func_808005AC_chintroticker"},
}
RELOCS = {name: Counter() for name in NAMES}
RELOCS["func_808005AC_chintroticker"] = Counter(
    {("HI16", TABLE_INDEX, TABLE_OFFSET): 1, ("LO16", TABLE_INDEX, TABLE_OFFSET): 2})
SIBLINGS = ("data.syms.toml", "recomp_overlays.inl", "funcs.h")
LINK_RECORD = "MODEL_UNQUALIFIED_LINK.json"
SIGNATURE = "RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)"
BODIES, DECLARATIONS, EXTERNS, LAYOUT, MANIFEST = (
    "cutscene_operation.inc", "cutscene_operation_declarations.inc", "cutscene_operation_externals.inc",
    "cutscene_operation_layout.h", "cutscene_operation_manifest.json")
OUTPUTS = (BODIES, DECLARATIONS, EXTERNS, LAYOUT, MANIFEST)
SHF_ALLOC, SHF_EXECINSTR, SHT_PROGBITS, SHT_SYMTAB, SHT_NOBITS = 2, 4, 1, 2, 8
STT_OBJECT, STT_FUNC, STB_GLOBAL = 1, 2, 1
SHT_RELA, SHT_REL, SHN_UNDEF, REL_BYTES = 4, 9, 0, 8
R_MIPS_HI16, R_MIPS_LO16 = 5, 6
# Root-normalized reference-immediate encoding record (CUTSCENE_IMAGE_ENCODING_01): authenticated status, compiler
# source and row schema. Its per-row sizes, site offsets and counts describe the older candidate (provenance only);
# the permitted ELF/image difference is derived from the actual ELF REL entries. Not permission for any other form.
ENCODING_STATUS = "PASS_EXACT_REFERENCE_IMMEDIATE_NORMALIZATION_ONLY"
COMPILER_SOURCE = {"path": "deps/N64ModernRuntime/N64Recomp/src/elf.cpp",
                   "sha256": "d0598abfa0712e70c35e1c1ea77378c9ac20bb6c23c157d7c2a40117a794a262",
                   "lines": "583-605"}
ENCODING_KEYS = frozenset(("status", "image_sha256", "elf_sha256", "compiler_source", "rows"))
ENCODING_ROW_KEYS = frozenset(("name", "size", "changed_word_offsets", "exact_normalized_match",
                               "absolute_reference_sites"))
ENCODING_SITE_KEYS = frozenset(("offset", "kind", "name", "address", "elf_immediate", "emitted_immediate"))

_DIGEST = re.compile(r"[0-9a-f]{64}")
_R29_WRITE = re.compile(r"ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)")
_R29_ADJUST = re.compile(r"(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$")
# Retained frame pointer: r30 captures the adjusted r29 once; epilogues restore r29 from it.
_FP_CAPTURE = re.compile(r"(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$")
_FP_RESTORE = re.compile(r"(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$")
_CALL_SITE = re.compile(r"\(rdram, ctx\)")
_DIRECT_CALL = re.compile(r"(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$")
_RELOC_ANY = re.compile(r"\bRELOC_\w*")
_RELOC = re.compile(r"\bRELOC_(HI16|LO16)\(\s*(\d+)\s*,\s*0[Xx]([0-9A-Fa-f]+)\s*\)")


class Reject(RuntimeError):
    """A pinned input, binding fact or compiler form differs from the accepted fixture."""


def _need(ok, message):
    if not ok:
        raise Reject(message)


def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _pin(label, data, expected):
    actual = _sha(data)
    _need(actual == expected, f"{label} SHA256 {actual} differs from pin {expected}")


def _frame(name, body):
    """Measured retained-frame-pointer r29 form only; any other r29 write is rejected."""
    adjusts = _R29_ADJUST.findall(body)
    captures = len(_FP_CAPTURE.findall(body))
    restores = len(_FP_RESTORE.findall(body))
    _need(len(_R29_WRITE.findall(body)) == len(adjusts) + restores, f"{name}: unexpected r29 write form")
    _need(adjusts and captures == 1 and restores >= 1,
          f"{name}: expected an r29 frame with one r30 capture ({captures} captures, {restores} restores)")
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    frame = -sizes[0]
    _need(frame > 0 and frame % 8 == 0 and sizes.count(-frame) == 1 and frame in sizes[1:]
          and all(size in (-frame, frame) for size in sizes), f"{name}: unexpected r29 frame form {sizes}")
    return frame, [["-" if size < 0 else "", frame] for size in sizes], captures, restores


def _calls(name, body):
    _need("LOOKUP_FUNC" not in body and "get_function" not in body, f"{name}: indirect call cannot be bounded")
    direct = _DIRECT_CALL.findall(body)
    _need(len(direct) == len(_CALL_SITE.findall(body)), f"{name}: unexpected call form")
    unknown = sorted(set(direct) - set(NAMES) - EXTERNALS)
    _need(not unknown, f"{name}: call outside the seven providers and 29 services: {unknown}")
    return Counter(direct)


def _relocs(name, body):
    found = [(kind, int(index), int(offset, 16)) for kind, index, offset in _RELOC.findall(body)]
    _need(len(found) == len(_RELOC_ANY.findall(body)), f"{name}: unexpected relocation form")
    return Counter(found)


def _deepest(frames, calls):
    """Deepest authored direct-call chain as (bytes, chain); service calls add no guest frame."""
    memo = {}

    def walk(name, active):
        _need(name not in active, "recursive authored chain: " + " -> ".join(active + (name,)))
        if name not in memo:
            best = (0, ())
            for callee in sorted(calls[name]):
                if callee in frames:
                    found = walk(callee, active + (name,))
                    if found[0] > best[0]:
                        best = found
            memo[name] = (frames[name] + best[0], (name,) + best[1])
        return memo[name]

    return max((walk(name, ()) for name in NAMES), key=lambda item: item[0])


def _elf(data):
    """Byte order, section headers, symbol rows and the symbol-table index; no instruction model.

    REL entries are read only by _absolute_sites for the bound functions.
    """
    _need(len(data) >= 52 and data[:4] == b"\x7fELF" and data[4] == 1, "boot.elf is not ELF32")
    order = {1: "<", 2: ">"}.get(data[5])
    _need(order is not None, "boot.elf byte order unknown")
    header = struct.unpack_from(order + "HHIIIIIHHHHHH", data, 16)
    machine, shoff, shentsize, shnum, shstrndx = header[1], header[5], header[10], header[11], header[12]
    _need(machine == 8, "boot.elf is not MIPS")
    _need(shentsize == 40 and 0 < shnum and shstrndx < shnum and shoff + 40 * shnum <= len(data),
          "boot.elf section table malformed")
    sections = []
    for index in range(shnum):
        name, kind, flags, addr, offset, size, link, info, _, entsize = struct.unpack_from(
            order + "10I", data, shoff + 40 * index)
        _need(kind == SHT_NOBITS or offset + size <= len(data), "boot.elf section outside file")
        sections.append({"index": index, "name": name, "type": kind, "flags": flags, "addr": addr, "offset": offset,
                         "size": size, "link": link, "info": info, "entsize": entsize})

    def text(section, at):
        table = data[section["offset"]:section["offset"] + section["size"]]
        end = table.find(b"\0", at)
        _need(0 <= at < len(table) and end >= 0, "boot.elf string outside table")
        return table[at:end].decode("latin-1")

    names = sections[shstrndx]
    for section in sections:
        section["name"] = text(names, section["name"])
    symtabs = [section for section in sections if section["type"] == SHT_SYMTAB]
    _need(len(symtabs) == 1, "boot.elf must have exactly one symbol table")
    symtab = symtabs[0]
    _need(symtab["link"] < len(sections) and symtab["size"] % 16 == 0, "boot.elf symbol table malformed")
    strings = sections[symtab["link"]]
    symbols = []
    for at in range(symtab["offset"], symtab["offset"] + symtab["size"], 16):
        name, value, size, info, _, shndx = struct.unpack_from(order + "IIIBBH", data, at)
        symbols.append({"name": text(strings, name), "value": value, "size": size, "info": info, "shndx": shndx})
    return order, sections, symbols, symtab["index"]


def _elf_row(sections, symbols, name, kind, section_name, flags):
    """Same-run placement and extent: the unique global row's (section, address, size) from the current ELF symbol."""
    rows = [row for row in symbols if row["name"] == name]
    _need(len(rows) == 1, f"{name}: expected one boot.elf symbol row, found {len(rows)}")
    row = rows[0]
    _need(row["info"] & 15 == kind and row["info"] >> 4 == STB_GLOBAL, f"{name}: wrong ELF symbol type/binding")
    address, size = row["value"], row["size"]
    _need(size > 0 and address % 4 == 0 and (kind != STT_FUNC or size % 4 == 0),
          f"{name}: ELF {address:#x}/{size} is not a nonempty word-aligned extent")
    _need(0 < row["shndx"] < len(sections), f"{name}: special ELF section index {row['shndx']}")
    section = sections[row["shndx"]]
    _need(section["name"] == section_name and section["flags"] & flags == flags
          and section["type"] == SHT_PROGBITS, f"{name}: ELF section {section['name']} is not allocated {section_name}")
    _need(section["addr"] <= address and address + size <= section["addr"] + section["size"],
          f"{name}: outside its ELF section")
    return section, address, size


def _elf_bytes(data, section, address, size):
    start = section["offset"] + address - section["addr"]
    return data[start:start + size]


def _image_slice(image, origin, address, size, label):
    _need(origin <= address and address + size <= origin + len(image), f"{label}: outside the linked image")
    return image[address - origin:address - origin + size]


def _encoding_rows(encoding_bytes, image_sha256, elf_sha256):
    """Authenticated historical encoding record: one schema-valid row per provider; sizes/sites are provenance."""
    facts = json.loads(encoding_bytes.decode("utf-8"))
    _need(isinstance(facts, dict) and set(facts) == ENCODING_KEYS and facts["status"] == ENCODING_STATUS,
          "encoding facts status/schema differ from the exact reference-immediate normalization record")
    _need(_DIGEST.fullmatch(facts["image_sha256"]) and _DIGEST.fullmatch(facts["elf_sha256"]),
          "encoding facts provenance digests are malformed")
    _need(facts["compiler_source"] == COMPILER_SOURCE,
          "encoding facts compiler source differs from the public elf.cpp lines 583-605")
    _need(isinstance(facts["rows"], list), "encoding facts rows malformed")
    rows = {}
    for row in facts["rows"]:
        _need(isinstance(row, dict) and set(row) == ENCODING_ROW_KEYS and row["name"] in NAMES
              and row["name"] not in rows and row["exact_normalized_match"] is True
              and isinstance(row["absolute_reference_sites"], list)
              and all(isinstance(site, dict) and set(site) == ENCODING_SITE_KEYS
                      for site in row["absolute_reference_sites"]),
              "encoding facts row malformed, duplicated or outside the seven providers")
        rows[row["name"]] = row
    _need(set(rows) == set(NAMES), "encoding facts rows differ from the seven providers")
    return rows


def _reference_immediate(kind, address):
    """N64Recomp elf.cpp 583-605: HI16 adds the signed-low carry; LO16 is the low half."""
    if kind == R_MIPS_HI16:
        return (address >> 16) + ((address >> 15) & 1)
    return address & 0xFFFF


def _absolute_sites(data, order, sections, symbols, symtab_index, target, address, size, function):
    """(function offset, kind, symbol) of each actual REL entry in the function naming an absolute data symbol.

    boot.elf is linked (symbol values are RAM addresses), so r_offset is a virtual address inside the sh_info
    target section. Other relocations are not normalization sites; the whole-byte check still covers them.
    """
    _need(not any(rel["type"] == SHT_RELA and rel["info"] == target["index"] for rel in sections),
          f"{function}: SHT_RELA entries target its section; addends are outside the measured contract")
    found = []
    for rel in sections:
        if rel["type"] != SHT_REL or rel["info"] != target["index"]:
            continue
        _need(rel["link"] == symtab_index and rel["entsize"] == REL_BYTES and rel["size"] % REL_BYTES == 0,
              f"{rel['name']}: REL section malformed or not linked to the symbol table")
        for at in range(rel["offset"], rel["offset"] + rel["size"], REL_BYTES):
            where, info = struct.unpack_from(order + "II", data, at)
            index, kind = info >> 8, info & 0xFF
            _need(index < len(symbols) and target["addr"] <= where and where + 4 <= target["addr"] + target["size"],
                  f"{rel['name']}: relocation entry outside the symbol table or its target section")
            symbol = symbols[index]
            if symbol["name"] not in ABSOLUTE or not address <= where < address + size:
                continue
            offset = where - address
            _need(symbol["shndx"] == SHN_UNDEF and kind in (R_MIPS_HI16, R_MIPS_LO16)
                  and offset % 4 == 0 and offset + 4 <= size,
                  f"{function}+{offset:#x}: {symbol['name']} relocation kind {kind} is outside the measured contract")
            found.append((offset, kind, symbol["name"]))
    return found


def _normalize(function, elf_bytes, image_bytes, actual, data, order):
    """Copy the function's current ELF bytes, OR only the actual ELF-REL reference immediates of supported absolute
    targets into their full words (elf_word | immediate, ELF byte order), and require the whole result to equal the
    image slice of the same extent."""
    _need(len(elf_bytes) == len(image_bytes) and len(elf_bytes) % 4 == 0,
          f"{function}: ELF and image extents differ")
    expected, offsets, patched = bytearray(elf_bytes), set(), []
    for offset, kind, name in actual:
        _need(type(offset) is int and kind in (R_MIPS_HI16, R_MIPS_LO16) and name in ABSOLUTE
              and 0 <= offset and offset % 4 == 0 and offset + 4 <= len(elf_bytes) and offset not in offsets,
              f"{function}: ELF site {offset}/{kind}/{name} is not one in-function word of a known kind and name")
        immediate = _reference_immediate(kind, data[name]["address"])
        _need(0 <= immediate <= 0xFFFF, f"{function}+{offset:#x}: reference immediate outside 16 bits")
        word = struct.unpack_from(order + "I", elf_bytes, offset)[0]
        _need(word & 0xFFFF == 0, f"{function}+{offset:#x}: nonzero ELF immediate")
        struct.pack_into(order + "I", expected, offset, word | immediate)
        offsets.add(offset)
        if immediate:
            patched.append(offset)
    _need(bytes(expected) == image_bytes,
          f"{function}: boot.bin bytes differ from boot.elf outside the actual reference-immediate ORs")
    changed = [at for at in range(0, len(elf_bytes), 4) if elf_bytes[at:at + 4] != image_bytes[at:at + 4]]
    _need(changed == sorted(patched), f"{function}: changed words {changed} differ from the actual sites")
    return sorted(actual)


def _data_syms(text, rows):
    groups = tomllib.loads(text).get("section")
    _need(isinstance(groups, list), "data.syms.toml has no [[section]] groups")
    found = {}
    for index, group in enumerate(groups):
        _need(isinstance(group, dict) and isinstance(group.get("symbols", []), list), "data.syms.toml group malformed")
        for symbol in group.get("symbols", []):
            _need(isinstance(symbol, dict), "data.syms.toml symbol malformed")
            found.setdefault(symbol.get("name"), []).append((index, group, symbol))
    _need(sum(group.get("name") == TABLE_SECTION for group in groups) == 1,
          f"data.syms.toml must have exactly one {TABLE_SECTION} group")
    for row in rows:
        hits = found.get(row["name"], [])
        _need(len(hits) == 1, f"data.syms.toml: expected one {row['name']} row, found {len(hits)}")
        index, group, symbol = hits[0]
        want = row["section"]
        _need(index == row["data_section_index"] and group.get("name") == want["name"]
              and group.get("rom") == want.get("rom")
              and all(group.get(key, 0) == want.get(key, 0) for key in ("vram", "size"))
              and symbol.get("vram") == row["address"],
              f"data.syms.toml: {row['name']} row or group differs from the normalized binding")


def _build(args):
    source_bytes = args.source.read_bytes()
    image = args.image.read_bytes()
    elf = args.elf.read_bytes()
    binding_bytes = args.bindings.read_bytes()
    encoding_bytes = args.encoding_facts.read_bytes()
    _pin("boot.c", source_bytes, args.source_sha256)
    _pin("boot.bin", image, args.image_sha256)
    _pin("boot.elf", elf, args.elf_sha256)
    _pin("bindings", binding_bytes, args.bindings_sha256)
    _pin("encoding facts", encoding_bytes, args.encoding_sha256)
    b = json.loads(binding_bytes.decode("utf-8"))
    pins = b["pins"]
    # The recorded boot triple is measurement provenance; the files are pinned above by the same-run CLI digests.
    encoding_rows = _encoding_rows(encoding_bytes, args.image_sha256, args.elf_sha256)
    siblings, sibling_pins = {}, {}
    supplied = dict(args.sibling_sha256 or [])
    _need(len(args.sibling_sha256 or []) == len(SIBLINGS) and set(supplied) == set(SIBLINGS),
          "--sibling-sha256 must name each of " + ", ".join(SIBLINGS) + " exactly once")
    for name in SIBLINGS:
        # Same-run whole-unit custody; the binding's recorded sibling pin is measurement provenance only.
        expected = supplied[name]
        _need(isinstance(expected, str) and _DIGEST.fullmatch(expected), f"--sibling-sha256 for {name} malformed")
        siblings[name] = args.source.resolve().with_name(name).read_bytes()
        _pin(name, siblings[name], expected)
        sibling_pins[name] = expected
    _need(b["sources"] == AUTHOR_SOURCES, "binding source roots differ from the frozen author inputs")
    _need(b["runtime_header_sha256"] == RUNTIME_HEADER and b["profile"] == PROFILE,
          "binding runtime header or profile differs")
    _need(b["generated_signature"] == SIGNATURE.format("NAME"), "binding generated signature differs")
    origin, image_bytes = b["image_origin"], len(image)
    _need(isinstance(origin, int) and origin % 4 == 0 and isinstance(b["image_bytes"], int) and image_bytes > 0,
          "linked image origin/size differ from the binding")
    functions = b["functions"]
    _need(set(functions) == set(NAMES), "binding function set differs from the seven providers")
    services = b["external_services"]
    _need(len(services) == 29 and {s["name"] for s in services} == EXTERNALS
          and all(s["call_form"] == "name(rdram, ctx);" for s in services), "binding external services differ")
    _need({key: set(value) for key, value in b["data_targets"].items()} == DATA_USERS,
          "binding data closure differs from the five targets")

    order, sections, symbols, symtab_index = _elf(elf)
    # Same universal-newline decoding as extract_heap_realloc.main.
    source = source_bytes.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    bodies, frames, calls, rows, placed, body_sha, body_equal, relocated = {}, {}, {}, [], {}, {}, {}, False
    resized = False
    for name in NAMES:
        fn = functions[name]
        body = _extractor.extract(source, name, allowed=NAMES)
        # Authored body identity is this run's boot.c extraction; the bound hash is provenance (body_equal), not a gate.
        _need(isinstance(fn["body_sha256"], str) and _DIGEST.fullmatch(fn["body_sha256"]),
              f"{name}: bound body digest malformed")
        body_sha[name] = _sha(body.encode("utf-8"))
        body_equal[name] = body_sha[name] == fn["body_sha256"]
        # Measured frame in the supported retained-FP r29/r30 form; the bound frame/adjustment/FP counts are provenance.
        frame, adjustments, captures, restores = _frame(name, body)
        calls[name] = _calls(name, body)
        _need(calls[name] == Counter(fn["calls"]), f"{name}: direct calls {dict(calls[name])} differ from binding")
        relocs = _relocs(name, body)
        bound_relocs = Counter((r["kind"], r["section_index"], r["offset"]) for r in fn["relocated_data"])
        # Table obligation: exactly the bound (kind, index, offset) keys; per-key use counts are provenance.
        _need(set(relocs) == set(RELOCS[name]) and RELOCS[name] == bound_relocs,
              f"{name}: relocation sites {dict(relocs)} differ")
        _need(fn["elf_name"] == fn["codegen_name"] == name and fn["binding"] == "STB_GLOBAL"
              and fn["section"] == SECTIONS[name], f"{name}: binding row identity differs")
        bound_ram, bound_rom, bound_bytes = fn["ram"], fn["rom"], fn["bytes"]
        _need(bound_bytes > 0 and bound_rom >= 0 and bound_ram == origin + bound_rom,
              f"{name}: recorded RAM is not image origin plus ROM offset")
        # Same-run placement and extent (current ELF symbol size); bound ram/rom/bytes are provenance. The selected
        # owner attribution is the exact name in its own selected section, wherever it now sits.
        placed[name] = _elf_row(sections, symbols, name, STT_FUNC, SECTIONS[name], SHF_ALLOC | SHF_EXECINSTR)
        ram, size = placed[name][1], placed[name][2]
        rom = ram - origin
        _need(rom >= 0 and ram + size <= origin + image_bytes, f"{name}: same-run RAM is not origin plus an image ROM offset")
        relocated = relocated or (ram, rom) != (bound_ram, bound_rom)
        resized = resized or size != bound_bytes
        bodies[name], frames[name] = body, frame
        rows.append({"name": name, "ram": ram, "rom": rom, "bytes": size, "section": SECTIONS[name],
                     "bound_bytes": bound_bytes, "frame_bytes": frame, "bound_frame_bytes": fn["frame_bytes"],
                     "body_sha256": body_sha[name], "bound_body_sha256": fn["body_sha256"],
                     "body_equal": body_equal[name], "bound_ram": bound_ram, "bound_rom": bound_rom,
                     "calls": dict(sorted(calls[name].items()))})
    # Same-run extents from the current symbol sizes: the seven never overlap. Positions and sizes inside each object
    # (render_bridge.ld:153 three callers in .recomp_force_patch; :88 four helpers) may change; owners stay by name.
    spans = sorted((placed[name][1], placed[name][1] + placed[name][2], name) for name in NAMES)
    for first, second in zip(spans, spans[1:]):
        _need(first[1] <= second[0], f"extents of {first[2]} and {second[2]} overlap")
    used = set().union(*calls.values()) - set(NAMES)
    _need(used == EXTERNALS, f"service closure differs: {sorted(used ^ EXTERNALS)}")
    total, chain = _deepest(frames, calls)
    # Measured bound: the deepest acyclic authored direct-call chain of measured frames (services add no guest frame).
    # The bound 88-byte ticker->claim figure is provenance; o32's 16-byte incoming home stays a live ABI fact.
    _need(total > 0 and total % 8 == 0 and b["incoming_argument_home_bytes"] == HOME_BYTES,
          f"measured stack {total} {list(chain)} is not a positive 8-aligned bound with the o32 16-byte home")

    state = b["state"]
    # The bound bytes/initializer are measurement provenance; the same-run symbol is the extent and initializer authority.
    _need(state["name"] == STATE_NAME and state["section"] == STATE_SECTION
          and state["alignment"] == 4 and state["address"] % 4 == 0, "binding state facts differ")
    state_rows = [row for row in symbols if row["name"] == STATE_NAME]
    _need(len(state_rows) == 1, f"{STATE_NAME}: expected one boot.elf symbol row, found {len(state_rows)}")
    state_bytes = state_rows[0]["size"]
    _need(state_bytes >= STATE_FIELD_BYTES,
          f"{STATE_NAME}: {state_bytes} bytes do not cover generation, glcut cause and ticker owner")
    section, state_address, state_bytes = _elf_row(sections, symbols, STATE_NAME, STT_OBJECT, STATE_SECTION, SHF_ALLOC)
    state_initial = _elf_bytes(elf, section, state_address, state_bytes)
    _need(_image_slice(image, origin, state_address, state_bytes, STATE_NAME) == state_initial,
          "boot.bin state bytes differ from the boot.elf initializer")
    relocated = relocated or state_address != state["address"]

    data = {row["name"]: row for row in b["data_rows"]}
    _need(len(b["data_rows"]) == 4 and set(data) == set(ABSOLUTE) | {TABLE_NAME}, "binding data rows differ")
    for name in ABSOLUTE:
        _need(data[name]["data_section_index"] == 0
              and data[name]["section"] == {"name": ".absolute_boot_data", "vram": 0, "size": 0},
              f"{name}: not one absolute data row")
    _need(data["widescreen_enabled"]["address"] % 2 == 0 and data["D_801275E8"]["address"] % 2 == 0,
          "halfword data targets are misaligned")
    table_row, ticker = data[TABLE_NAME], b["ticker_table"]
    group = table_row["section"]
    _need(table_row["data_section_index"] == TABLE_GROUP and group["name"] == TABLE_SECTION
          and table_row["address"] == group["vram"] + TABLE_OFFSET
          and TABLE_OFFSET + TABLE_ROWS * TABLE_STRIDE <= group["size"]
          and ticker["name"] == TABLE_NAME and ticker["section"] == TABLE_SECTION
          and ticker["reference_index"] == TABLE_INDEX and ticker["runtime_base_index"] == TABLE_INDEX
          and int(ticker["offset"], 16) == TABLE_OFFSET and int(ticker["vram"], 16) == table_row["address"]
          and int(ticker["rom"], 16) == group["rom"] and ticker["rows"] == TABLE_ROWS
          and ticker["stride"] == TABLE_STRIDE and ticker["view_bytes"] == TABLE_ROWS * TABLE_STRIDE
          and ticker["original_contents_exported"] is False and ticker["allocation_extent_claim"] is False
          and Counter((r["kind"], r["section_index"], r["offset"]) for r in ticker["emitted_data_sites"])
          == RELOCS["func_808005AC_chintroticker"],
          "ticker table facts differ (grouping index 3, reference index 414, offset 0x8C4, 28x4)")
    _data_syms(siblings["data.syms.toml"].decode("utf-8"), b["data_rows"])

    # Function bytes over the current extent: boot.bin equals boot.elf except for the actual ELF-REL reference ORs.
    accepted = {}
    for name in NAMES:
        section, ram, size = placed[name]
        actual = _absolute_sites(elf, order, sections, symbols, symtab_index, section, ram, size, name)
        accepted[name] = _normalize(name, _elf_bytes(elf, section, ram, size),
                                    _image_slice(image, origin, ram, size, name), actual, data, order)
    # Actual reference obligations: each supported absolute target is referenced (HI16 and LO16) by exactly its named
    # data consumers, and by no other provider.
    for target in ABSOLUTE:
        users = {name for name in NAMES if any(site[2] == target for site in accepted[name])}
        _need(users == DATA_USERS[target], f"{target}: ELF consumers {sorted(users)} differ from the named data users")
        for name in users:
            kinds = {site[1] for site in accepted[name] if site[2] == target}
            _need(kinds == {R_MIPS_HI16, R_MIPS_LO16}, f"{name}: {target} lacks an ELF HI16/LO16 reference pair")

    banner = (f"// Generated by tests/extract_cutscene_operation.py from boot.c {args.source_sha256},\n"
              f"// boot.bin {args.image_sha256}, boot.elf {args.elf_sha256},\n"
              f"// bindings {args.bindings_sha256}, encoding facts {args.encoding_sha256}; do not edit.\n")
    layout = (
        ("STATE", f"0x{state_address:08X}u"),
        ("STATE_BYTES", f"{state_bytes}u"),
        ("STATE_INITIAL", "{" + ", ".join(f"0x{value:02X}u" for value in state_initial) + "}"),
        ("INFORMATION", f"0x{data['D_801275E8']['address']:08X}u"),
        ("MAP_TOKEN", f"0x{data['D_8012762C']['address']:08X}u"),
        ("WIDESCREEN", f"0x{data['widescreen_enabled']['address']:08X}u"),
        ("TABLE_SECTION_INDEX", f"{TABLE_INDEX}u"),
        ("TABLE_OFFSET", f"0x{TABLE_OFFSET:X}u"),
        ("TABLE_ROWS", f"{TABLE_ROWS}u"),
        ("TABLE_STRIDE", f"{TABLE_STRIDE}u"),
        ("STACK_BYTES", f"{total}u"),
        ("HOME_BYTES", f"{HOME_BYTES}u"),
        ("IMAGE_ORIGIN", f"0x{origin:08X}u"),
        ("IMAGE_BYTES", f"{image_bytes}u"),
    )
    files = {
        BODIES: banner + "\n".join(bodies[name] for name in NAMES),
        DECLARATIONS: banner + "".join(SIGNATURE.format(name) + ";\n" for name in NAMES),
        EXTERNS: banner + 'extern "C" {\n' + "".join(
            f"void {name}(uint8_t* rdram, recomp_context* ctx);\n" for name in sorted(EXTERNALS)) + "}\n",
        LAYOUT: "#pragma once\n" + banner + f"// Deepest authored chain: {' -> '.join(chain)}.\n" + "".join(
            f"#define CUTSCENE_OPERATION_{key} {value}\n" for key, value in layout),
    }
    encoded = {name: text.encode("utf-8") for name, text in files.items()}
    manifest = {
        "fixture": "cutscene_operation",
        "inputs": {"boot.c": args.source_sha256, "boot.bin": args.image_sha256, "boot.elf": args.elf_sha256,
                   "bindings": args.bindings_sha256, "encoding_facts": args.encoding_sha256, **sibling_pins},
        "recorded_not_gated": {LINK_RECORD: pins.get(LINK_RECORD)},
        "source_roots": AUTHOR_SOURCES,
        "runtime_header_sha256": RUNTIME_HEADER,
        "image": {"origin": origin, "bytes": image_bytes},
        "functions": rows,
        "reference_immediate_normalization": {
            "encoding_facts_sha256": args.encoding_sha256, "status": ENCODING_STATUS,
            "compiler_source": COMPILER_SOURCE, "total_sites": sum(len(accepted[name]) for name in NAMES),
            "providers": {name: {"sites": len(accepted[name]), "accepted": [list(site) for site in accepted[name]],
                                 "bound_sites": len(encoding_rows[name]["absolute_reference_sites"]),
                                 "bound_bytes": encoding_rows[name]["size"]}
                          for name in NAMES}},
        "external_services": sorted(EXTERNALS),
        "state": {"name": STATE_NAME, "address": state_address, "bound_address": state["address"], "bytes": state_bytes,
                  "bound_bytes": state["bytes"], "initializer_sha256": _sha(state_initial)},
        "placement": {"source": "same-run boot.elf symbol table", "relocated": relocated, "resized": resized},
        "data": [{"name": name, "address": data[name]["address"],
                  "data_section_index": data[name]["data_section_index"]} for name in ABSOLUTE + (TABLE_NAME,)],
        "table": {"section": TABLE_SECTION, "data_grouping_index": TABLE_GROUP, "reference_index": TABLE_INDEX,
                  "offset": TABLE_OFFSET, "rows": TABLE_ROWS, "stride": TABLE_STRIDE, "contents_exported": False},
        "stack": {"deepest_bytes": total, "chain": list(chain), "incoming_home_bytes": HOME_BYTES,
                  "frames": {name: frames[name] for name in NAMES},
                  "bound_deepest_bytes": b["deepest_authored_stack_bytes"], "bound_chain": b["deepest_authored_chain"]},
        "outputs": {name: _sha(content) for name, content in encoded.items()},
    }
    encoded[MANIFEST] = (json.dumps(manifest, indent=1, sort_keys=True) + "\n").encode("utf-8")
    return encoded


def _write(path, data):
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_bytes(data)
    os.replace(temporary, path)


def main(argv=None):
    if sys.flags.optimize:
        print("extract_cutscene_operation: refusing to run under -O/PYTHONOPTIMIZE", file=sys.stderr)
        return 2
    parser = argparse.ArgumentParser(description="Extract the full cutscene operation fixture.")
    for flag in ("--source-sha256", "--image-sha256", "--elf-sha256", "--bindings-sha256", "--encoding-sha256"):
        parser.add_argument(flag, required=True)
    parser.add_argument("--encoding-facts", type=Path, required=True)
    parser.add_argument("--sibling-sha256", nargs=2, action="append", metavar=("NAME", "SHA256"),
                        help="same-run selected-ensure digest of one sibling (data.syms.toml, recomp_overlays.inl, funcs.h)")
    for name in ("source", "image", "elf", "bindings", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args(argv)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for stale in OUTPUTS:
        (output / stale).unlink(missing_ok=True)
        (output / (stale + ".tmp")).unlink(missing_ok=True)
    for attribute in ("source_sha256", "image_sha256", "elf_sha256", "bindings_sha256", "encoding_sha256"):
        if not _DIGEST.fullmatch(getattr(args, attribute)):
            print(f"extract_cutscene_operation: --{attribute.replace('_', '-')} requires a lowercase "
                  "64-digit hex digest", file=sys.stderr)
            return 2
    try:
        files = _build(args)
    except (RuntimeError, OSError, ValueError, KeyError, TypeError, AttributeError, IndexError,
            struct.error) as error:
        print(f"extract_cutscene_operation: REJECTED: {error}", file=sys.stderr)
        return 1
    for name in OUTPUTS:
        _write(output / name, files[name])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
