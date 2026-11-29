#!/usr/bin/env python3
"""Extract one fixed authored-C menu fixture profile (state or operation).

Copies only the exact named translated authored bodies of one fixed profile from the pinned selected
boot.c and the pinned linked boot.bin. It also emits declarations, external prototypes, a macro-only
layout header and a manifest. Profiles are finite and fixed in this script, not arbitrary root lists:

  state      the 14 .tooie_menu_helpers exports; no external calls.
  operation  43 approved public D/BK/camera bodies plus exactly five normalized UI locals (48 recorded rows; under a
             receipt the measured owners' privates replace the five).

Body, frame, direct-call, deepest-chain and atomic-write primitives are reused from the maintained
extract_transition_operation.py, loaded by exact sibling path without running its main. Canonical bodies
come from that module's extract_heap_realloc.extract API. Recursion, indirect calls, unexpected frame or
call forms, name/call drift, bad pins and wrong initialized layout all fail closed. Any failure removes
every fixed output.

Stack model: the bound is the deepest extracted direct-call chain. For stack accounting only, the three
declared zero-extra-guest-stack forwarding callees are replaced by their extracted targets. Every other
external callee is a controlled external fixture boundary, including the selected E/model component
observations, and contributes no guest stack. An original interface name is not proof that an original
provider runs. This is a fixture-model limitation, not a measurement of the original game services.

Placement is same-run: every layout record's address comes from this run's boot.elf symbol table (its owning
section, measured st_size, containment, N64Recomp ROM offset equal to the flat image offset); the three D states are
located by their six local objects (names, measured sizes with the four scope words' u32 roles, scope order, no
overlapping object), in any section order. Every record's image bytes equal its current linked ELF bytes. The privates'
emitted names are derived from the current ELF
(STB_LOCAL name + '_%08X' of the normalized ROM offset, N64Recomp elf.cpp) and must be boot.c's one definition.
Recorded addresses, byte widths and initial hashes are provenance only; recorded local names are the receipt-less
roster and the services' history. Frame, call, stack, roster and
original fxdialog checks stay live for the recorded rows.

Extraction is not an operation, fixture or gameplay PASS.

usage: extract_menu_operation.py --profile state|operation --source-sha256 HEX --image-sha256 HEX
       --elf-sha256 HEX --bindings-sha256 HEX [--receipt JSON --receipt-sha256 HEX]
       BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR

With --receipt, the private bodies, frames and calls of menu_state and of menu_patches' root-reachable privates (both
profiles) and of every measured D owner (operation: each attributed menu unit of the receipt with its object's
definitions, never a physical roster here) are the same-run objects'; those owners' public rows are checked against the
object and the contracted services, not recorded frames; every other row, a role moved out of the D units included,
stays exactly the recorded one. Without it, every row is the recorded one.
"""

import argparse
import collections
import hashlib
import importlib.util
import json
import re
import struct
from pathlib import Path

# Reuse the maintained transition extractor primitives by exact sibling path; its main is never run.
_spec = importlib.util.spec_from_file_location(
    "extract_transition_operation", Path(__file__).resolve().with_name("extract_transition_operation.py"))
_transition = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_transition)
_extractor = _transition._extractor
_pin, _local, _frame, _calls = _transition._pin, _transition._local, _transition._frame, _transition._calls
_stack_bound, _write = _transition._stack_bound, _transition._write
_DIGEST, SIGNATURE = _transition._DIGEST, _transition.SIGNATURE

# Fixed public-name whitelist.
STATE_NAMES = (
    "tooie_menu_frame", "tooie_menu_initialize", "tooie_menu_retire", "tooie_menu_enter",
    "tooie_menu_leave", "tooie_menu_occurrence", "tooie_menu_invalidate_active", "tooie_menu_identity",
    "tooie_menu_emitted", "tooie_menu_submitted", "tooie_menu_active",
    "tooie_menu_model_gated", "tooie_menu_sprite_buffers", "tooie_menu_submit_current",
)
STATE_UNIT, STATE_EXPORTS = "menu_state", STATE_NAMES[:11]  # the last three are menu_patches exports
MENU_UNITS = (STATE_UNIT, "menu_patches", "sprite_patches", "ui_model_patches", "text_patches")
D_REPLACEMENTS = (
    "gcnewoption_entrypoint_1", "gcnewoption_entrypoint_5", "gcnewoption_entrypoint_7",
    "func_80800FE0_gczoombox", "func_80801424_gczoombox", "func_808014A8_gczoombox",
    "gczoombox_entrypoint_2", "fxdialog_entrypoint_3", "fxdialog_entrypoint_4",
    "func_800E2E48", "func_800E30E0", "func_800DF944",
    "func_800B798C", "func_800B7448", "func_800B62CC", "func_800B5E04",
)
BK_CAMERA_HELPERS = (
    "tooie_camera_main_admitted", "tooie_bk_menu_model_begin", "tooie_bk_menu_model_end", "tooie_bk_scope_end",
    "tooie_bk_set_model_matrix_group", "tooie_bk_pop_model_matrix_group",
    "tooie_bk_text_scope", "tooie_bk_text_freed", "tooie_bk_text_pushed", "tooie_bk_text_enter",
    "tooie_bk_text_record", "tooie_bk_text_draw_glyph", "tooie_bk_text_close",
)
OPERATION_PUBLIC = frozenset(STATE_NAMES + D_REPLACEMENTS + BK_CAMERA_HELPERS)
MENU_PATCHES_UNIT = "menu_patches"
# Independent intended membership: the public roles a measured D owner may provide (menu_patches' three state roots and
# the sixteen D replacements). Which unit provides each is the receipt's measurement (_owners), not a roster here;
# menu_patches also takes part in state, rooted at its three.
OWNED_ROLES = STATE_NAMES[11:] + D_REPLACEMENTS
_NAMED_CALL = re.compile(r"\b([A-Za-z_]\w*)\(rdram, ctx\)")  # any direct call, whatever its line form
# Declared zero-extra-guest-stack forwarding callees -> extracted targets (stack accounting only).
FORWARDING = {
    "state": {},
    "operation": {
        "_gczoombox_entrypoint_2": "gczoombox_entrypoint_2",
        "_fxdialog_entrypoint_3": "fxdialog_entrypoint_3",
        "_fxdialog_entrypoint_4": "fxdialog_entrypoint_4",
    },
}
# profile -> (public bodies, recorded UI locals, recorded bodies, exact external names); measured owners' privates are extra
COUNTS = {"state": (14, 0, 14, 0), "operation": (43, 5, 48, 76)}

ORIGIN = 0x80801000
ELF32_BIG_ENDIAN = bytes.fromhex("7f454c460102")
LAYOUT_RECORDS = ("bk", "text", "float", "camera", "camera_main", "camera_redirected", "bridge",
                  "menu", "scope", "ui")
# The three D states: key -> (source object, ((local symbol, field bytes or None), ...) in source order) (menu_state.c:9,
# menu_patches.c:265-273, ui_model_patches.c:93). None takes the object's measured st_size. The compiler splits the
# four-word scope into one object per word; each is one u32 TooieMenuScope role (box, box_gate, model_gated,
# sprite_buffers), so its width stays 4.
STATE_MEMBERS = {"menu": ("tooie_menu_state", (("tooie_menu_state", None),)),
                 "scope": ("menu_scope", tuple((f"menu_scope.{k}", 4) for k in range(4))),
                 "ui": ("ui_state", (("ui_state", None),))}
# Exported state records: key -> (global object, section) (render_bridge.ld:54-67; camera_state.c:3-10).
SYMBOL_RECORDS = {"bk": ("tooie_bk_state", ".tooie_bk_state"), "text": ("tooie_bk_text", ".tooie_bk_text"),
                  "float": ("tooie_bk_float", ".tooie_bk_float"),
                  "camera": ("tooie_camera_state", ".tooie_camera_state"),
                  "camera_main": ("tooie_camera_main", ".tooie_camera_pools"),
                  "camera_redirected": ("tooie_camera_redirected", ".tooie_camera_pools"),
                  "bridge": ("tooie_render_bridge_state", ".tooie_render_bridge_state")}
UI_HELPERS = ".text"  # MENU-text: the D statics are .text locals, selected by their unique names
SHT_PROGBITS, SHT_SYMTAB, SHT_NOBITS, SHF_ALLOC = 1, 2, 8, 2
SHF_WRITE, SHF_EXECINSTR = 1, 4
STT_OBJECT, STT_FUNC, STB_LOCAL, STB_GLOBAL = 1, 2, 0, 1
# bk_pipeline.h runtime-facing magic/layout words and diagnostics.frames; the BK extent is its measured symbol.
BK_PREFIX, BK_FRAMES_OFFSET = bytes.fromhex("424b503100000001"), 728
FXDIALOG_OFFSETS = ("B_80800290_fxdialog", "B_808002A0_fxdialog", "B_808002A4_fxdialog")
TOP_KEYS = frozenset(("schema", "status", "origin", "image_bytes", "source_sha256", "image_sha256",
                      "elf_sha256", "qualification_sha256", "candidate_sha256", "profiles", "layout",
                      "original_fxdialog", "limits"))
PROFILE_KEYS = frozenset(("names", "public_count", "local_names", "frames", "direct_calls", "external_names",
                          "forwarding_edges", "stack_bytes", "deepest_chain"))

BODIES = "menu_operation.inc"
DECLARATIONS = "menu_operation_declarations.inc"
EXTERNALS = "menu_operation_externals.inc"
LAYOUT = "menu_operation_layout.h"
IMAGE = "menu_operation.bin"
MANIFEST = "menu_operation_manifest.json"
OUTPUTS = (BODIES, DECLARATIONS, EXTERNALS, LAYOUT, IMAGE, MANIFEST)  # written in order; manifest last
STATUS = ("EXTRACTED_PINNED_AUTHORED_BODIES_NOT_OPERATION_PASS: exact authored bodies copied from pinned boot.c; "
          "stack bound covers extracted bodies plus the declared zero-extra-guest-stack forwarding edges only; "
          "other externals are controlled external fixture boundaries, including selected E/model observations, "
          "counted as zero guest stack")


def _require(condition, message: str) -> None:
    if not condition:
        raise RuntimeError(message)


def _uint(value, label: str) -> int:
    _require(type(value) is int and value >= 0, f"{label} must be a non-negative integer")
    return value


def _hex(value, label: str) -> str:
    _require(isinstance(value, str) and _DIGEST.fullmatch(value) is not None, f"{label} must be 64 lowercase hex")
    return value


def _unique(pairs):
    keys = [key for key, _ in pairs]
    _require(len(keys) == len(set(keys)), "duplicate key in bindings JSON")
    return dict(pairs)


def _clean(output: Path) -> None:
    for name in OUTPUTS:
        (output / name).unlink(missing_ok=True)
        (output / (name + ".tmp")).unlink(missing_ok=True)


def _check_inputs(bindings, args, image: bytes, elf: bytes) -> None:
    _require(isinstance(bindings, dict) and set(bindings) == TOP_KEYS, "bindings top-level key drift")
    _require(_uint(bindings["schema"], "schema") == 1, "bindings schema must be 1")
    _require(isinstance(bindings["status"], str) and "NOT_OPERATION_PASS" in bindings["status"],
             "bindings status must disclaim operation PASS")
    _require(_uint(bindings["origin"], "origin") == ORIGIN, f"image origin must be {ORIGIN:#x}")
    _uint(bindings["image_bytes"], "image_bytes")
    _require(bool(image), "image is empty")
    # The recorded boot triple is measurement provenance; the files are pinned by the same-run CLI digests.
    for field in ("source_sha256", "image_sha256", "elf_sha256"):
        _hex(bindings[field], field)
    # Provenance only: recorded qualification/candidate identities are format-checked, not re-read.
    _hex(bindings["qualification_sha256"], "qualification_sha256")
    _hex(bindings["candidate_sha256"], "candidate_sha256")
    _require(elf[:len(ELF32_BIG_ENDIAN)] == ELF32_BIG_ENDIAN, "BOOT_ELF is not an ELF32 big-endian file")
    _require(isinstance(bindings["profiles"], dict) and set(bindings["profiles"]) == {"state", "operation"},
             "bindings profile set drift")


def _elf(data: bytes):
    """Sections (each with N64Recomp's normalized ROM offset, elf.cpp:247-268/331) and symbols of boot.elf."""
    _require(len(data) >= 52 and struct.unpack_from(">H", data, 18)[0] == 8, "BOOT_ELF is not MIPS")
    phoff, shoff = struct.unpack_from(">II", data, 0x1C)
    phentsize, phnum, shentsize, shnum, shstrndx = struct.unpack_from(">HHHHH", data, 0x2A)
    _require(phentsize == 32 and phoff + 32 * phnum <= len(data) and shentsize == 40 and 0 < shnum
             and shstrndx < shnum and shoff + 40 * shnum <= len(data), "BOOT_ELF header tables malformed")
    # (p_type, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_flags, p_align), in table order.
    segments = [struct.unpack_from(">8I", data, phoff + 32 * index) for index in range(phnum)]
    fields = ("name", "type", "flags", "addr", "offset", "size", "link", "info", "align", "entsize")
    sections = [dict(zip(fields, struct.unpack_from(">10I", data, shoff + 40 * index))) for index in range(shnum)]
    for section in sections:
        _require(section["type"] == SHT_NOBITS or section["offset"] + section["size"] <= len(data),
                 "BOOT_ELF section outside the file")

    def text(table, at):
        blob = data[table["offset"]:table["offset"] + table["size"]]
        _require(0 <= at < len(blob) and 0 in blob[at:], "BOOT_ELF string outside its table")
        return blob[at:blob.index(0, at)].decode("latin-1")

    for section in sections:
        section["name"] = text(sections[shstrndx], section["name"])
    roms = []
    for section in sections:
        section["rom"] = None
        if section["type"] != SHT_NOBITS and section["flags"] & SHF_ALLOC and section["size"]:
            owner = next((segment for segment in segments if segment[1] <= section["offset"]
                          and section["offset"] + section["size"] <= segment[1] + segment[4]), None)
            _require(owner is not None, f"BOOT_ELF section {section['name']} is in no segment")
            section["rom"] = owner[3] + section["offset"] - owner[1]
            roms.append(section["rom"])
    _require(bool(roms), "BOOT_ELF has no loaded section")
    for section in sections:
        if section["rom"] is not None:
            section["rom"] -= min(roms)
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    _require(len(tables) == 1 and tables[0]["link"] < shnum and tables[0]["size"] % 16 == 0,
             "BOOT_ELF must have exactly one well-formed symbol table")
    strings, symbols = sections[tables[0]["link"]], []
    for at in range(tables[0]["offset"], tables[0]["offset"] + tables[0]["size"], 16):
        name, value, size, info, _other, shndx = struct.unpack_from(">IIIBBH", data, at)
        symbols.append({"name": text(strings, name), "value": value, "size": size, "info": info, "shndx": shndx})
    return sections, symbols


def _object(sections, symbols, key, name, section_name, bind, width=None):
    """The one defined object `name` (in `section_name`, or in any section when it is None): (address, section index,
    bytes). Its extent is its measured nonzero st_size; `width`, when given, is the typed field width it must have. It
    lies wholly inside its loaded PROGBITS section, and its N64Recomp ROM offset is the flat image offset the fixtures
    use (address - ORIGIN)."""
    rows = [symbol for symbol in symbols if symbol["name"] == name and symbol["info"] & 15 == STT_OBJECT
            and 0 < symbol["shndx"] < len(sections)
            and section_name in (None, sections[symbol["shndx"]]["name"])]  # None: any section
    _require(len(rows) == 1, f"layout.{key}: {name} is not exactly one defined object in {section_name or 'the ELF'}")
    symbol, section = rows[0], sections[rows[0]["shndx"]]
    address, size = symbol["value"], symbol["size"]
    _require(symbol["info"] >> 4 == bind and size > 0 and width in (None, size) and section["type"] == SHT_PROGBITS
             and section["rom"] is not None and section["addr"] <= address
             and address + size <= section["addr"] + section["size"],
             f"layout.{key}: {name} is not a nonempty{'' if width is None else f' {width}-byte'} object inside {section['name']}")
    _require(section["rom"] + address - section["addr"] == address - ORIGIN,
             f"layout.{key}: {name} ROM offset is not its flat image offset")
    return address, symbol["shndx"], size


def _linked(sections, index, key, address, size, elf: bytes, image: bytes) -> None:
    """Transport of ordinary initialized state: the record's image bytes are its current linked ELF bytes."""
    section = sections[index]
    start = section["offset"] + address - section["addr"]
    _require(elf[start:start + size] == _record_bytes(image, key, address, size),
             f"layout.{key}: pinned image bytes differ from the current linked initializer")


def _state(sections, symbols, key, elf: bytes, image: bytes):
    """One D state located by its own local objects: exact names, measured sizes (the scope's four u32 roles) and order
    at one base in one loaded, writable, non-code section; its image bytes are its linked bytes; no other object overlaps
    it. Returns (address, section name, bytes)."""
    source, members = STATE_MEMBERS[key]
    names = [name for name, _ in members]
    found = [s["name"] for s in symbols if s["info"] & 15 == STT_OBJECT and 0 < s["shndx"] < len(sections)
             and re.fullmatch(re.escape(source) + r"(\.\d+)?", s["name"])]
    _require(sorted(found) == sorted(names), f"layout.{key}: {source} objects are {found}, not {names}")
    rows = [_object(sections, symbols, key, name, None, STB_LOCAL, width) for name, width in members]
    address, index, _ = rows[0]
    section, offsets = sections[index], [sum(row[2] for row in rows[:k]) for k in range(len(rows) + 1)]
    size = offsets[-1]
    end = address + size
    _require([row[:2] for row in rows] == [(address + at, index) for at in offsets[:-1]] and address % 4 == 0,
             f"layout.{key}: {source} members are not in source order at one aligned base")
    _require(section["flags"] & (SHF_WRITE | SHF_ALLOC | SHF_EXECINSTR) == SHF_WRITE | SHF_ALLOC,
             f"layout.{key}: {section['name']} is not loaded writable data")
    _linked(sections, index, key, address, size, elf, image)
    others = [(s["value"], s["value"] + s["size"]) for s in symbols
              if s["shndx"] == index and s["info"] & 15 == STT_OBJECT and s["name"] not in names]
    _require(all(stop <= address or begin >= end for begin, stop in others), f"layout.{key}: overlaps another object")
    return address, section["name"], size


def _placement(layout, sections, symbols, elf: bytes, image: bytes) -> dict:
    """Every record's same-run placement and measured extent; the recorded addresses and widths are format-checked
    provenance only."""
    _require(isinstance(layout, dict) and set(layout) == set(LAYOUT_RECORDS) | {"bk_frames_address"},
             "layout record set drift")
    placed = {}
    for key in LAYOUT_RECORDS:
        record = layout[key]
        _require(isinstance(record, dict), f"layout.{key} is not a record")
        recorded = _uint(record.get("address"), f"layout.{key}.address")
        recorded_bytes = _uint(record.get("bytes"), f"layout.{key}.bytes")
        if key in STATE_MEMBERS:
            name = STATE_MEMBERS[key][0]
            address, section_name, size = _state(sections, symbols, key, elf, image)
        else:
            name, section_name = SYMBOL_RECORDS[key]
            _require(record.get("elf_symbol") == name, f"layout.{key}.elf_symbol is not {name}")
            address, index, size = _object(sections, symbols, key, name, section_name, STB_GLOBAL)
            _linked(sections, index, key, address, size, elf, image)
        placed[key] = {"address": address, "bytes": size, "symbol": name, "section": section_name,
                       "recorded_address": recorded, "address_equal": address == recorded,
                       "recorded_bytes": recorded_bytes}
    helpers = [section for section in sections if section["name"] == UI_HELPERS]
    _require(len(helpers) == 1 and helpers[0]["size"] > 0, "not exactly one nonempty .text helper section")
    spans = sorted([(placed[key]["address"], placed[key]["bytes"]) for key in LAYOUT_RECORDS]
                   + [(helpers[0]["addr"], helpers[0]["size"])])
    _require(all(at + n <= after for (at, n), (after, _) in zip(spans, spans[1:])), "layout records or .text overlap")
    _uint(layout["bk_frames_address"], "layout.bk_frames_address")
    placed["bk_frames_address"] = placed["bk"]["address"] + BK_FRAMES_OFFSET
    return placed


def _emitted(sections, symbols, base: str, address=None) -> tuple:
    """(emitted name, address) of the one local .text function `base` of this run's ELF; with `address` (the producer
    receipt's linked address), the one at that address, so another object's same-named static is never this one."""
    rows = [s for s in symbols if s["name"] == base and s["info"] == (STB_LOCAL << 4) | STT_FUNC
            and 0 < s["shndx"] < len(sections) and sections[s["shndx"]]["name"] == UI_HELPERS
            and (address is None or s["value"] == address)]
    _require(len(rows) == 1 and rows[0]["size"] > 0, f"{base}: not exactly one local function in {UI_HELPERS}")
    row, section = rows[0], sections[rows[0]["shndx"]]
    _require(section["rom"] is not None and section["addr"] <= row["value"]
             and row["value"] + row["size"] <= section["addr"] + section["size"], f"{base}: outside {UI_HELPERS}")
    return "%s_%08X" % (base, section["rom"] + row["value"] - section["addr"]), row["value"]


def _owners(receipt, sections, symbols) -> dict:
    """The measured D owners -> their public roles, from this run's producer receipt: every attributed menu unit but
    menu_state (prepare_bk_menu.linked helpers.units) with its object's measured definitions. Independently of where the
    producer placed them: each owner defines only intended roles (OWNED_ROLES; wrong owner), no role has two owners
    (duplicate), menu_patches roots the state's three, and every intended role is exactly one linked global function of
    this ELF (missing or duplicate provider). A role no D unit holds stays an exact recorded row."""
    objects, units = receipt["objects"], receipt["menu"]["helpers"]["units"]
    owned = {unit: tuple(objects[unit]["definitions"]) for unit in units if unit != STATE_UNIT}
    strays = {unit: sorted(set(exports) - set(OWNED_ROLES)) for unit, exports in owned.items()}
    _require(not any(strays.values()), f"a D owner defines a name outside the intended roles: {strays}")
    held = collections.Counter(name for exports in owned.values() for name in exports)
    _require(all(count == 1 for count in held.values()),
             f"an intended role has two D owners: {sorted(n for n, c in held.items() if c > 1)}")
    _require(set(STATE_NAMES[11:]) <= set(owned.get(MENU_PATCHES_UNIT, ())), "menu_patches does not root the state's three")
    linked = collections.Counter(s["name"] for s in symbols if s["info"] == (STB_GLOBAL << 4) | STT_FUNC
                                 and 0 < s["shndx"] < len(sections))
    missing = sorted(name for name in OWNED_ROLES if linked[name] != 1)
    _require(not missing, f"an intended role is not exactly one linked global function: {missing}")
    return owned


def _owned(receipt, args, sections, symbols, source: str, unit: str, exports) -> tuple:
    """(emitted name -> source name, object facts) of one D unit, measured by the producer of this boot triple."""
    outputs, objects, helpers = receipt["outputs"], receipt["objects"], receipt["menu"]["helpers"]
    _require(outputs["boot.c"] == args.source_sha256 and outputs["boot.bin"] == args.image_sha256
             and outputs["boot.elf"] == args.elf_sha256, "the camera receipt does not record this boot triple; reconfigure")
    facts, linked = objects[unit], helpers["local_names"]
    bases = facts["private"]
    # The producer attributes each D object's .text members by same-link contribution (prepare_bk_menu.linked
    # helpers.units); a same-named static of another unit is never this unit's.
    locals_ = {name: base for name, base in linked.items() if name in set(helpers["units"][unit])}
    _require(sorted(linked.values()) == sorted(n for unit in MENU_UNITS for n in objects[unit]["private"])
             and sorted(locals_.values()) == sorted(bases) and len(set(bases)) == len(bases),
             "the linked menu locals are not their units' privates, each measured private exactly once")
    owned = {*exports, *bases}
    _require(sorted(facts["definitions"]) == sorted(exports) and not owned & set(facts["imports"])
             and (unit != STATE_UNIT or facts["imports"] == [])
             and set(facts["frames"]) == owned and set(facts["local_calls"]) == owned,
             f"{unit} object members drift")
    for name, base in locals_.items():
        _require(_emitted(sections, symbols, base, helpers["addresses"][name]) == (name, helpers["addresses"][name])
                 and len(re.findall(r"(?m)^RECOMP_FUNC void " + re.escape(name) + r"\(", source)) == 1,
                 f"{base}: receipt, ELF and boot.c names disagree")
    return locals_, facts


def _check_state(profile, locals_, facts, frames, calls) -> None:
    """Frames and edges equal the object's; per role and in total, non-private callees equal the recorded ones."""
    counter, bodies = collections.Counter, {**{name: name for name in STATE_EXPORTS}, **locals_}
    for name, base in bodies.items():
        _require(frames[name] == facts["frames"][base], f"{name}: generated frame {frames[name]} is not the object's")
        _require(counter(bodies.get(c, c) for c in calls[name]) == counter(facts["local_calls"][base]),
                 f"{name}: generated calls are not the object's")
    public = {name: counter(c for c in calls[name] if c not in locals_) for name in bodies}
    recorded = {name: counter(profile["direct_calls"][name]) for name in STATE_EXPORTS}
    _require(all(public[name] == recorded[name] for name in STATE_EXPORTS)
             and sum(public.values(), counter()) == sum(recorded.values(), counter()),
             "a menu_state body reaches a public role or service outside the bindings")
    strays = sorted({c for name in bodies for c in calls[name]} - set(frames))
    _require(not strays, f"menu_state callees without a body and frame: {strays}")


def _services(name, calls, private, active=()) -> list:
    """Ordered non-private callees of name: each call to an owned private is replaced by that private's own."""
    _require(name not in active, f"private call cycle: {' -> '.join(active + (name,))}")
    return [leaf for callee in calls[name] for leaf in
            (_services(callee, calls, private, active + (name,)) if callee in private else [callee])]


def _check_owned(profile, exports, locals_, facts, frames, calls, sites) -> None:
    """Every body's frame and ordered calls equal the object's; each public role's private-contracted services equal the
    recorded ones; boot.c's call count for each private equals its owner object's whole call table (dormant ones included)."""
    bodies = {**{name: name for name in exports}, **locals_}
    for name, base in bodies.items():
        _require(frames[name] == facts["frames"][base], f"{name}: generated frame {frames[name]} is not the object's")
        _require([bodies.get(c, c) for c in calls[name]] == facts["local_calls"][base],
                 f"{name}: generated calls are not the object's")
    for name in exports:
        _require(_services(name, calls, locals_) == _services(name, profile["direct_calls"], profile["local_names"]),
                 f"{name}: ordered services differ from the bindings")
    for name, base in locals_.items():
        _require(sites[name] == sum(row.count(base) for row in facts["local_calls"].values()),
                 f"{name}: boot.c calls differ from its owner's whole object call table")


def _selected(publics, exports, locals_, facts) -> tuple:
    """Roots = owner exports among this profile's publics; privates = those reached through owned-private edges."""
    emitted = {base: name for name, base in locals_.items()}
    roots, found = tuple(n for n in exports if n in publics), set()
    todo = list(roots)
    while todo:
        for callee in facts["local_calls"][todo.pop()]:
            if callee in emitted and callee not in found:
                found.add(callee)
                todo.append(callee)
    return roots, {emitted[base]: base for base in sorted(found)}, facts


def _rooted(roots, frames, calls):
    """Deepest extracted chain over the bodies the roots reach."""
    found, todo = set(), list(roots)
    while todo:
        name = todo.pop()
        if name in frames and name not in found:
            found.add(name)
            todo += calls[name]
    return _stack_bound({name: size for name, size in frames.items() if name in found}, calls)


def _ui_locals(sections, symbols, source: str, bases) -> dict:
    """Without a receipt: each recorded UI local's emitted name in this run's ELF, boot.c's one such definition."""
    found = {}
    for base in bases:
        name, _ = _emitted(sections, symbols, base)
        _require(name == _local(source, base + "_"), f"{base}: current-ELF emitted name {name} is not boot.c's local")
        found[name] = base
    return found


def _record_bytes(image: bytes, key: str, address: int, size: int) -> bytes:
    _require(size > 0 and address >= ORIGIN and address + size <= ORIGIN + len(image),
             f"layout.{key} [{address:#x}, +{size}) is not wholly inside the pinned image")
    return image[address - ORIGIN:address - ORIGIN + size]


def _check_layout(layout, image: bytes, placed) -> None:
    """The BK header discriminator and frames word at the same-run placement. Every record's initializer is its
    linked bytes (_placement); no historical hash, nominal size or whole-zero record is a second authority."""
    bk = placed["bk"]
    _require(_record_bytes(image, "bk", bk["address"], bk["bytes"])[:len(BK_PREFIX)] == BK_PREFIX,
             f"layout.bk does not begin with {BK_PREFIX.hex()}")
    _require(placed["bk_frames_address"] + 4 <= bk["address"] + bk["bytes"],
             f"BK_FRAMES_ADDRESS must equal BK_STATE+{BK_FRAMES_OFFSET} inside BK")
    _require(layout["bk_frames_address"] == layout["bk"]["address"] + BK_FRAMES_OFFSET,
             "recorded bk_frames_address provenance is not recorded BK+728")


def _renamed(profile, rename):
    """The profile with recorded UI-local names replaced by this run's emitted names (identity when unmoved)."""
    _require(isinstance(profile["names"], list) and isinstance(profile["frames"], dict)
             and isinstance(profile["direct_calls"], dict) and isinstance(profile["deepest_chain"], list)
             and isinstance(profile["local_names"], dict)
             and all(isinstance(calls, list) for calls in profile["direct_calls"].values()), "profile shape drift")

    def name(value):
        return rename.get(value, value) if isinstance(value, str) else value

    result = dict(profile)
    result["names"] = [name(value) for value in profile["names"]]
    result["frames"] = {name(key): value for key, value in profile["frames"].items()}
    result["direct_calls"] = {name(key): [name(c) for c in calls] for key, calls in profile["direct_calls"].items()}
    result["deepest_chain"] = [name(value) for value in profile["deepest_chain"]]
    result["local_names"] = {name(key): value for key, value in profile["local_names"].items()}
    _require(len(result["frames"]) == len(profile["frames"])
             and len(result["direct_calls"]) == len(profile["direct_calls"]), "UI local rename collides")
    return result


def _check_fxdialog(fx):
    """Original fxdialog identities stay metadata: BSS offsets, not file-backed patch bytes."""
    _require(isinstance(fx, dict) and isinstance(fx.get("offsets"), dict)
             and set(fx["offsets"]) == set(FXDIALOG_OFFSETS), "original_fxdialog drift")
    section = _uint(fx.get("section"), "original_fxdialog.section")
    vram = _uint(fx.get("vram"), "original_fxdialog.vram")
    _uint(fx.get("rom"), "original_fxdialog.rom")
    file_bytes = _uint(fx.get("file_bytes"), "original_fxdialog.file_bytes")
    bss_bytes = _uint(fx.get("bss_bytes"), "original_fxdialog.bss_bytes")
    offsets = []
    for symbol in FXDIALOG_OFFSETS:
        offset = _uint(fx["offsets"][symbol], f"original_fxdialog.offsets.{symbol}")
        _require(offset == int(symbol[2:10], 16) - vram and file_bytes <= offset < file_bytes + bss_bytes,
                 f"original_fxdialog {symbol} offset {offset} is not its BSS identity")
        offsets.append(offset)
    return section, offsets


def _profile_names(profile_name: str, profile, current_locals: dict):
    _require(len(STATE_NAMES) == 14 and len(STATE_NAMES + D_REPLACEMENTS + BK_CAMERA_HELPERS) == 43
             and len(OPERATION_PUBLIC) == 43, "fixed public whitelist drift")
    publics, local_count, total, _ = COUNTS[profile_name]
    _require(isinstance(profile, dict) and set(profile) == PROFILE_KEYS, f"{profile_name} profile key drift")
    recorded = profile["local_names"]
    _require(isinstance(recorded, dict) and len(recorded) == local_count
             and list(recorded.values()) == list(current_locals.values())
             and all(isinstance(key, str) and re.fullmatch(re.escape(base) + "_[0-9A-F]{8}", key)
                     for key, base in recorded.items()),
             f"{profile_name} recorded UI local provenance drift: {recorded}")
    profile = _renamed(profile, dict(zip(recorded, current_locals)))
    names = profile["names"]
    _require(isinstance(names, list) and all(isinstance(name, str) for name in names)
             and len(names) == total and len(set(names)) == total, f"{profile_name} name count drift")
    _require(_uint(profile["public_count"], "public_count") == publics, f"{profile_name} public count drift")
    local_names = current_locals
    if profile_name == "state":
        _require(names == list(STATE_NAMES), "state profile is not exactly the 14 menu helper exports")
    else:
        _require(set(names[:publics]) == OPERATION_PUBLIC and names[publics:] == list(local_names),
                 "operation profile is not exactly the 43 approved public bodies plus five UI locals")
    _require(len(local_names) == local_count and profile["local_names"] == local_names,
             f"{profile_name} UI local name drift: {local_names}")
    return tuple(names), local_names, profile


def _extract(args, output: Path) -> dict:
    for flag, digest in (("--source-sha256", args.source_sha256), ("--image-sha256", args.image_sha256),
                         ("--elf-sha256", args.elf_sha256), ("--bindings-sha256", args.bindings_sha256)):
        if not _DIGEST.fullmatch(digest):
            raise SystemExit(f"{flag} requires a lowercase 64-digit hex digest")

    # Hash the bindings before trusting any of their contents.
    bindings_data = args.bindings.read_bytes()
    _pin(args.bindings.name, bindings_data, args.bindings_sha256)
    source_data = args.source.read_bytes()
    image = args.image.read_bytes()
    elf = args.elf.read_bytes()
    _pin(args.source.name, source_data, args.source_sha256)
    _pin(args.image.name, image, args.image_sha256)
    _pin(args.elf.name, elf, args.elf_sha256)
    bindings = json.loads(bindings_data.decode("utf-8"), object_pairs_hook=_unique)
    _check_inputs(bindings, args, image, elf)
    layout = bindings["layout"]
    sections, symbols = _elf(elf)
    placed = _placement(layout, sections, symbols, elf, image)
    _check_layout(layout, image, placed)
    fx_section, fx_offsets = _check_fxdialog(bindings["original_fxdialog"])
    recorded_profile = bindings["profiles"][args.profile]

    # Same universal-newline decoding as extract_heap_realloc.main and extract_transition_operation.main.
    source = source_data.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    # Under a receipt the recorded UI locals are history: the owners' objects give this run's.
    recorded_locals, operation = recorded_profile["local_names"], args.profile == "operation"
    current_locals = (recorded_locals if args.receipt is not None
                      else _ui_locals(sections, symbols, source, recorded_locals.values()))
    names, local_names, profile = _profile_names(args.profile, recorded_profile, current_locals)
    recorded_names, publics, owners = names, names[:COUNTS[args.profile][0]], {}
    if args.receipt is not None:
        receipt_data = args.receipt.read_bytes()
        _pin(args.receipt.name, receipt_data, args.receipt_sha256)
        receipt = json.loads(receipt_data)
        owned = _owners(receipt, sections, symbols)
        taking_part = owned if operation else {MENU_PATCHES_UNIT: owned[MENU_PATCHES_UNIT]}
        for unit, exports in {STATE_UNIT: STATE_EXPORTS, **taking_part}.items():
            owners[unit] = (exports, *_owned(receipt, args, sections, symbols, source, unit, exports))
            if not operation and unit == MENU_PATCHES_UNIT:
                owners[unit] = _selected(publics, *owners[unit])
        names = publics + tuple(sorted(name for _, locals_, _ in owners.values() for name in locals_))
        local_names = {name: base for unit in owned if unit in owners for name, base in owners[unit][1].items()}
    state_locals = owners[STATE_UNIT][1] if owners else {}
    measured = {name for exports, locals_, _ in owners.values() for name in (*exports, *locals_)}
    bodies = {name: _extractor.extract(source, name, allowed=names) for name in names}
    frames = {name: _frame(name, bodies[name]) for name in names}
    calls = {name: _calls(name, bodies[name]) for name in names}
    _require(set(profile["frames"]) == set(profile["direct_calls"]) == set(recorded_names), "recorded row drift")
    exact = [name for name in recorded_names if name in names and name not in measured]
    _require(all(frames[name] == profile["frames"][name] for name in exact),
             f"{args.profile} r29 frame drift from bindings: {frames}")
    _require(all(calls[name] == profile["direct_calls"][name] for name in exact),
             f"{args.profile} direct-call drift from bindings")
    sites = collections.Counter(_NAMED_CALL.findall(source))
    for unit, (exports, locals_, facts) in owners.items():
        if unit == STATE_UNIT:
            _check_state(profile, locals_, facts, frames, calls)
        else:
            _check_owned(profile, exports, locals_, facts, frames, calls, sites)
    _require(not operation or "func_800DE498" in calls["func_800DF944"], "func_800DF944 must call func_800DE498 directly")
    externals = sorted({callee for name in names for callee in calls[name] if callee not in names})
    _require(externals == profile["external_names"] and len(externals) == COUNTS[args.profile][3],
             f"{args.profile} external name drift: {externals}")

    edges = FORWARDING[args.profile]
    _require(profile["forwarding_edges"] == edges, f"{args.profile} forwarding edge drift")
    for callee, target in edges.items():
        _require(callee in externals and target in names, f"forwarding edge {callee} -> {target} not admitted")
    # Stack accounting only: forwarding callees add no frame and continue into their extracted targets.
    stack_calls = {name: [edges.get(callee, callee) for callee in calls[name]] for name in names}
    _stack_bound(frames, stack_calls)  # refuses a cycle in any body, dormant ones included
    bound, chain = _rooted(publics, frames, stack_calls)
    # The recorded rows give the historical bound. Measured owners use this run's frames/calls; other rows stay exact.
    recorded = _stack_bound(profile["frames"], {name: [edges.get(callee, callee) for callee in profile["direct_calls"][name]]
                                                for name in recorded_names})
    state_bound, _ = _stack_bound({name: frames[name] for name in STATE_EXPORTS + tuple(state_locals)}, calls)
    _require(bound > 0 and recorded == (profile["stack_bytes"], tuple(profile["deepest_chain"]))
             and (owners or (bound, chain) == recorded),
             f"{args.profile} stack bound {bound} via {' -> '.join(chain)} differs from bindings")

    image_text = (output / IMAGE).as_posix()
    _require(image_text.isascii() and image_text.isprintable(), "menu fixture image path must be printable ASCII")

    origin = (f"// Generated by tests/extract_menu_operation.py ({args.profile} profile) from boot.c {args.source_sha256},\n"
              f"// boot.bin {args.image_sha256}, BOOT_ELF {args.elf_sha256}, bindings {args.bindings_sha256}; do not edit.\n")
    body_text = origin + "\n".join(bodies[name] for name in names)
    declarations = origin + "".join(SIGNATURE.format(name) + ";\n" for name in names)
    if externals:
        extern_lines = []
        for name in externals:
            note = f"  // fixture tail-forwards to extracted {edges[name]}" if name in edges else ""
            extern_lines.append(f'extern "C" void {name}(uint8_t* rdram, recomp_context* ctx);{note}\n')
        externals_text = origin + "".join(extern_lines)
    else:
        externals_text = origin + f"// {args.profile} profile: no external calls.\n"

    def address(key):
        return f"0x{placed[key]['address']:08X}u"

    def size(key):
        return f"{placed[key]['bytes']}u"

    macros = (
        ("PROFILE_STATE", "1u" if args.profile == "state" else "0u"),
        ("IMAGE_ORIGIN", f"0x{ORIGIN:08X}u"),
        ("IMAGE_BYTES", f"{len(image)}u"),
        ("IMAGE_PATH", json.dumps(image_text)),
        ("STACK_BYTES", f"{bound}u"),
        ("STATE_OWNER_STACK_BYTES", f"{state_bound}u"),
        *((("DF944_FRAME_BYTES", f"{frames['func_800DF944']}u"),
           ("DF944_STACK_BYTES", f"{_rooted(('func_800DF944',), frames, stack_calls)[0]}u"),
           ("ENTRY1_UNFORWARDED_STACK_BYTES", f"{_rooted(('gcnewoption_entrypoint_1',), frames, calls)[0]}u"))
          if operation else ()),
        ("STATE", address("menu")), ("STATE_BYTES", size("menu")),
        ("SCOPE_STATE", address("scope")), ("SCOPE_BYTES", size("scope")),
        ("UI_STATE", address("ui")), ("UI_STATE_BYTES", size("ui")),
        ("BK_STATE", address("bk")), ("BK_STATE_BYTES", size("bk")),
        ("BK_FRAMES_ADDRESS", f"0x{placed['bk_frames_address']:08X}u"),
        ("TEXT_STATE", address("text")), ("TEXT_STATE_BYTES", size("text")),
        ("FLOAT", address("float")), ("FLOAT_BYTES", size("float")),
        ("CAMERA_STATE", address("camera")), ("CAMERA_STATE_BYTES", size("camera")),
        ("CAMERA_MAIN", address("camera_main")), ("CAMERA_REDIRECTED", address("camera_redirected")),
        ("BRIDGE_STATE", address("bridge")), ("BRIDGE_STATE_BYTES", size("bridge")),
        ("FXDIALOG_SECTION", f"{fx_section}u"),
        ("FXDIALOG_DATA_290_OFFSET", f"0x{fx_offsets[0]:03X}u"),
        ("FXDIALOG_DATA_2A0_OFFSET", f"0x{fx_offsets[1]:03X}u"),
        ("FXDIALOG_DATA_2A4_OFFSET", f"0x{fx_offsets[2]:03X}u"),
    )
    forwarding_text = ", ".join(f"{callee} -> {target}" for callee, target in edges.items()) or "none"
    layout_header = (
        "#pragma once\n" + origin +
        f"// Deepest extracted direct-call chain: {' -> '.join(chain)}.\n"
        f"// Zero-extra-guest-stack forwarding edges (stack accounting only): {forwarding_text}.\n"
        "// Other externals are controlled external fixture boundaries, including selected E/model observations,\n"
        "// that add no guest stack.\n"
        "// Extraction metadata only; no operation, fixture or gameplay PASS.\n" +
        "".join(f"#define MENU_OPERATION_{name} {value}\n" for name, value in macros))

    manifest = {
        "input_sha256": {"source": args.source_sha256, "image": args.image_sha256,
                         "elf": args.elf_sha256, "bindings": args.bindings_sha256,
                         "receipt": args.receipt_sha256},
        "profile": args.profile,
        "names": list(names),
        "local_names": local_names,
        "frames": frames,
        "direct_calls": calls,
        "external_names": externals,
        "forwarding_edges": edges,
        "stack_bytes": bound,
        "deepest_chain": list(chain),
        "layout": layout,
        "placement": placed,
        "recorded_local_names": recorded_profile["local_names"],
        "local_name_equal": recorded_profile["local_names"] == local_names,
        "original_fxdialog": bindings["original_fxdialog"],
        "state_local_names": state_locals,
        "recorded_stack_equal": (bound, [local_names.get(n, n) for n in chain]) == (
            recorded[0], [profile["local_names"].get(n, n) for n in recorded[1]]),
        "recorded_state_frames_equal": all(frames[n] == profile["frames"][n] for n in STATE_EXPORTS),
        "status": STATUS,
    }
    return {
        BODIES: body_text.encode("utf-8"),
        DECLARATIONS: declarations.encode("utf-8"),
        EXTERNALS: externals_text.encode("utf-8"),
        LAYOUT: layout_header.encode("utf-8"),
        IMAGE: image,
        MANIFEST: (json.dumps(manifest, indent=2) + "\n").encode("utf-8"),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract one fixed authored-C menu fixture profile.")
    parser.add_argument("--profile", required=True, choices=("state", "operation"))
    parser.add_argument("--source-sha256", required=True)
    parser.add_argument("--image-sha256", required=True)
    parser.add_argument("--elf-sha256", required=True)
    parser.add_argument("--bindings-sha256", required=True)
    parser.add_argument("--receipt", type=Path)
    parser.add_argument("--receipt-sha256")
    parser.add_argument("source", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("elf", type=Path)
    parser.add_argument("bindings", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if (args.receipt is None) != (args.receipt_sha256 is None):
        raise SystemExit("--receipt and --receipt-sha256 go together")

    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    _clean(output)
    try:
        products = _extract(args, output)
        for name in OUTPUTS:
            _write(output / name, products[name])
    except BaseException:
        _clean(output)
        raise
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
