#!/usr/bin/env python3
"""Extract the bounded actual player model operation fixture (authored guest bodies only).

Pins the final boot.c, boot.bin and boot.elf and the root-normalized player bindings record. The
canonical extract_heap_realloc.py library runs only from its explicitly located current sibling bytes (read
once). The manifest's pins.library_sha256 is the SHA256 of exactly those executing bytes; the bindings'
pins.library_sha256 is historical measurement provenance, recorded unchanged as pins.bound_library_sha256 and
never compared with the current tool.

Copies exactly the authored bodies named by the independently pinned record:
  - the six immutable source42 player owners;
  - the four BK policy roots;
  - the two DE448 forwarder helper roots;
  - their measured necessary authored closure, including any generated private names.
No original game body or table content is emitted. The only image bytes written are the pinned image
copy that the fixture loads. func_800DE448 and _babackpack_entrypoint_3 are the only component
boundaries: the fixture's recording forwarders call the actual tooie_bk_de448_begin/end and never run
DE448, the model/graph renderer or the backpack.

Before writing anything it checks:
  - schema, pins, profile, image extent and source ownership;
  - the fixed source42 import roster and the six owners' direct edges;
  - closed membership: the reachable closure equals the record, private names follow their ELF symbol;
  - same-run ELF placement of every body and state range (bound addresses are provenance), their sections and
    extents, and each original identity at its own fixed address;
  - the supported r29 frame forms and direct edges; frames and canonical body hashes are derived from this run and
    the bound frame and hash are recorded (frame_equal, body_equal), not required;
  - closed outgoing routes: originals plus exactly the two components, with no indirect call;
  - the direct and forwarder stack bounds measured from this run's frames (the bound stack is recorded provenance,
    bound_equal) inside the runner's fixed 4096-byte guard and 16-byte o32 home;
  - the linked state ranges and their source-backed initializer words in the image; tooie_bk_state's extent is its
    owned ELF symbol's and its image bytes are its current linked ELF bytes (ordinary initialized data).

Function code bytes are deliberately not compared between boot.elf and boot.bin. N64Recomp resolves
original-data HI16/LO16 references into its output image, so the two legitimately differ at those
sites. Root reconciles those exact fixups independently; this extractor builds no relocation engine.

usage: python -I tests/extract_player_model_operation.py --source-sha256 HEX --image-sha256 HEX
       --elf-sha256 HEX --bindings-sha256 HEX BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR
"""

import argparse
import collections
import hashlib
import json
import os
import re
import struct
import sys
import types
from pathlib import Path

LIBRARY = Path(__file__).resolve().with_name("extract_heap_realloc.py")
RUNTIME_HEADER_SHA256 = "190dd64184df17e3f24a78b761cda8bbfe639f9106d0d98ecc760ee84fe0616a"
PLAYER_SOURCE = "patches/player_model_patches.c"
PLAYER_HEADER = "patches/player_model_layout.h"
PLAYER_SOURCE_SHA256 = "aab5f4b7090ed0a9aa3afa8cff599161ccd5c166b6f1d14ebbfd05a75a6afe61"
PLAYER_HEADER_SHA256 = "caffc0c42719baa6d0d79a48f629b99c4b9ba77ef26fff21a508b8d49e6f8d87"
SCHEMA = 1
OPERATION = "selected_player_model"
STATUS = "MEASURED_PLAYER_MODEL_OPERATION_INPUT_NOT_OPERATION_PASS"
KEYS = ("source", "image", "elf", "bindings")
GUARD_BYTES = 4096
HOME_BYTES = 16
DRAW_OWNER = "func_80092444"
DE448 = "func_800DE448"
OWNERS = ("func_80093F30", "func_800941C8", "func_80093FD4", "func_800942D0", "func_80094070", "func_80092444")
OWNER_SECTION = ".recomp_force_patch"
# Direct edges of the six whole owners in the isolated source42 object (PLAYER_MODEL_COMPILE_42.json).
OWNER_CALLS = {
    "func_80093F30": ("func_8009EA2C",),
    "func_800941C8": ("func_800D70F8", "func_800D6CEC", "func_80100E18", "func_80093F7C", "func_800D70F8",
                      "func_800B26F0", "func_800A25D0", "func_80100D24"),
    "func_80093FD4": ("func_800EA05C", "tooie_bk_player_lod_tier", "func_80093F30", "func_800941C8"),
    "func_800942D0": ("func_8001BDAC",),
    "func_80094070": ("func_800D90A4", "func_800E3980", "func_800EEAD4", "tooie_bk_player_lod_distance",
                      "func_80093F30", "func_800E4BB8", "func_800942D0", "func_800E4BB8", "func_800E488C",
                      "func_800941C8", "func_800E4BB8"),
    "func_80092444": ("func_80093AB8", "func_800A89F8", "func_800A4C68", "func_800A7108", "func_800A7130",
                      "func_8009216C", "func_80094070", "func_800EE7F8", "func_800EF04C", "func_800EF04C",
                      "func_800E3E8C", "func_800A9CAC", "func_80092B04", "func_8008CA98", "func_800B27E0",
                      "baanim_getAnimCtrlPtr", "tooie_demo_animation_prepare",
                      "func_8008AEDC", "func_8008C200", "func_800A06E8", "func_800EFA4C", "func_800DF4CC",
                      "func_80100A74", "func_800DF818", "func_800AE080", "func_800DF72C", "func_800DF47C",
                      "func_800923A8", "func_80100AC4", "func_800DF720", "func_800DF440", "func_800DE448",
                      "func_800923A8", "tooie_bk_attachment_begin", "_babackpack_entrypoint_3",
                      "tooie_bk_attachment_end"),
}
POLICY_ROOTS = ("tooie_bk_player_lod_tier", "tooie_bk_player_lod_distance", "tooie_bk_attachment_begin",
                "tooie_bk_attachment_end")
FORWARDER_ROOTS = ("tooie_bk_de448_begin", "tooie_bk_de448_end")
FIXED = OWNERS + POLICY_ROOTS + FORWARDER_ROOTS
# tooie_bk_attachment_end calls the real scope end (bk_attach.inc); it must be a measured closure body.
REQUIRED_HELPERS = ("tooie_bk_scope_end",)
# CURRENT object imports = the historical source42 roster (5 data + 4 BK helpers + DE448 + 44 original functions = 54)
# plus the intentional P1 CF=true demo predicate func_800A9CAC: 45 original functions (44 called directly plus the
# func_80092234 callback, which is an address reference only) = 55. The SOURCE42_* names are historical; the counts are
# the current amended semantic import contract. PLAYER_SOURCE_SHA256 stays the historical source42 provenance digest.
SOURCE42_DATA = ("D_80117DD0", "D_80117DD4", "D_80117DD8", "D_80117DDC", "D_80117DF0")
SOURCE42_DIRECT_ORIGINALS = 44
SOURCE42_ORIGINAL_FUNCTIONS = 45
SOURCE42_IMPORTS = 55  # historical roster, plus the two explicit current demo imports below
PROFILE_KEYS = ("TOOIE_BK_PIPELINE", "TOOIE_ACTOR_PALETTE", "TOOIE_PRE_BACKGROUND", "TOOIE_BASELINE_HOST",
                "TOOIE_PLAYER_BOUNDARY", "TOOIE_HAND862", "TOOIE_BRIDGE_REQUIRED_STOP")
ROUTES = ("original", "component")
COMPONENT_BOUNDARIES = {
    "tooie_demo_animation_prepare": {'route': 'demo_animation_preparation_component', 'limit': 'Recording boundary here; tests/demo_render_test.cpp executes the actual maintained preparation helper.'},
    "func_800DE448": {
        "route": "selected_de448_recording_forwarder",
        "limit": "Captures arguments and calls the actual tooie_bk_de448_begin/end around no model algorithm. "
                 "DE448, DE498 and the graph are never executed here.",
    },
    "_babackpack_entrypoint_3": {
        "route": "original_backpack_recording_boundary",
        "limit": "Records arguments and makes one declared draw through the DE448 forwarder, plus one controlled "
                 "nested forwarder. No backpack traversal is executed here.",
    },
}
ORIGINAL_DATA = {
    "D_80117DD0": 0x80117DD0,
    "D_80117DD4": 0x80117DD4,
    "D_80117DD8": 0x80117DD8,
    "D_80117DDC": 0x80117DDC,
    "D_80117DF0": 0x80117DF0,
    "D_8012C948": 0x8012C948,
}
CALLBACK = {"name": "func_80092234", "address": "0x80092234"}
CALLBACK_CONTEXT = {"symbol": "D_8012C948", "callback_word": 24, "player_word": 25}
ROSTER = {"address": "0x80135490", "slot_offset": 388, "slots": 8}
# Linked shared state: symbol, source-backed size (None: root-measured) and source-backed initializer words.
# MEASURED_STATES take their extent from this run's one owned ELF object (the bound bytes are provenance); the runner's
# sizeof(TooieBkState) static_assert is that shared layout's one size contract.
STATES = {
    "demo_render_only": ("tooie_demo_render_only", 4, ((0, 0),)),
    "bk_state": ("tooie_bk_state", None, ((0, 0x424B5031), (4, 1))),
    "bk_shadow": ("tooie_bk_shadow", 1144, ((0, 0x424B5331), (4, 2))),
    "bridge_state": ("tooie_render_bridge_state", 23036, ((0, 0x42524731), (4, 5))),
    "bk_float": ("tooie_bk_float", None, ()),
    "bk_cut": ("tooie_bk_cut", None, ()),
    "camera_state": ("tooie_camera_state", None, ()),
}
# bk_pipeline.c's tooie_bk_state is ordinary initialized data: its image bytes must be its current linked ELF bytes
# (_state_symbol). No historical zero tail; the runner asserts the typed first-use words it depends on.
MEASURED_STATES = ("bk_state", "bk_float", "bk_cut")
TOP_KEYS = ("schema", "operation", "status", "pins", "sources", "profile", "image", "player_functions",
            "policy_roots", "forwarder_roots", "helper_closure", "functions", "external_services",
            "component_boundaries", "state_ranges", "original_data", "callback", "callback_context", "roster",
            "stack", "measured_at", "limits")
PIN_KEYS = ("source_sha256", "image_sha256", "elf_sha256", "player_source_sha256", "player_header_sha256",
            "player_object_sha256", "runtime_header_sha256", "library_sha256")
FUNCTION_KEYS = ("elf_symbol", "source_owner", "section", "address", "bytes", "frame_bytes", "direct_calls",
                 "indirect_count", "body_sha256")
STATE_KEYS = ("symbol", "address", "bytes", "section", "initializer")
STACK_KEYS = ("direct_bytes", "direct_chain", "forwarder_bytes", "forwarder_chain", "home_bytes",
              "concurrent_bytes")
OUTPUTS = ("player_fixture.inc", "player_fixture_declarations.inc", "player_fixture_externals.inc",
           "player_fixture_layout.h", "player_fixture.bin", "player_fixture_manifest.json")
SIGNATURE = "RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)"
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_NOBITS = 8
SHN_UNDEF = 0
SHN_ABS = 0xFFF1
SHF_WRITE = 1
SHF_ALLOC = 2
SHF_EXECINSTR = 4
STT_OBJECT = 1
STT_FUNC = 2
STB_LOCAL = 0
STB_GLOBAL = 1

_DIGEST = re.compile(r"[0-9a-f]{64}")
_ADDRESS = re.compile(r"0x[0-9a-f]{8}")
_R29_WRITE = re.compile(r"ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)")
_R29_ADJUST = re.compile(r"(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$")
_FP_CAPTURE = re.compile(r"(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$")
_FP_RESTORE = re.compile(r"(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$")
_CALL_SITE = re.compile(r"\(rdram, ctx\)")
_DIRECT_CALL = re.compile(r"(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$")


def _fail(message):
    raise RuntimeError(message)


def _need(ok, message):
    if not ok:
        _fail(message)


def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _pin(label, data, expected):
    actual = _sha(data)
    _need(actual == expected, f"{label} SHA256 {actual} differs from pin {expected}")


def _is_digest(value):
    return isinstance(value, str) and _DIGEST.fullmatch(value) is not None


def _is_count(value):
    return type(value) is int and value >= 0


def _keys(row, keys, label):
    _need(isinstance(row, dict), f"{label} is not an object")
    _need(set(row) == set(keys), f"{label} keys {sorted(row)} differ from {sorted(keys)}")


def _address(text, label):
    _need(isinstance(text, str) and _ADDRESS.fullmatch(text) is not None,
          f"{label} {text!r} is not a 0x-prefixed lowercase address")
    return int(text, 16)


def _names(value, label):
    _need(isinstance(value, list) and all(isinstance(name, str) for name in value), f"{label} is not a list of names")
    _need(len(set(value)) == len(value), f"{label} repeats a name")
    return tuple(value)


def _library():
    """Execute the explicitly located current sibling from one read (no search-path import); return the module and
    the SHA256 of exactly those executing bytes."""
    data = LIBRARY.read_bytes()
    module = types.ModuleType("extract_heap_realloc_current")
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), "exec"), module.__dict__)
    return module, _sha(data)


def _check_import_roster():
    """The fixed owner edges reproduce the current import roster (historical source42 + the P1 demo predicate): 5 data,
    4 helpers, DE448, 45 originals."""
    called = {callee for calls in OWNER_CALLS.values() for callee in calls}
    originals = called - set(OWNERS) - set(POLICY_ROOTS) - {DE448, "tooie_demo_animation_prepare"}
    _need(len(originals) == SOURCE42_DIRECT_ORIGINALS, f"owner edges name {len(originals)} originals, not 44")
    _need(CALLBACK["name"] not in called, "the callback is an address reference, never a direct owner call")
    functions = originals | {CALLBACK["name"]}
    _need(len(functions) == SOURCE42_ORIGINAL_FUNCTIONS, "source42 original function roster is not 45 names")
    imports = functions | set(SOURCE42_DATA) | set(POLICY_ROOTS) | {DE448}
    _need(len(imports) == SOURCE42_IMPORTS, "source42 import roster is not 55 names")


def _frame(name, body):
    """Return the function's r29 frame size in bytes.

    Accepted forms:
      - no r29 writes at all (frame 0);
      - one negative r29 prologue adjustment with matching positive restores;
      - that form plus the canonical retained frame pointer: r30 captures the adjusted r29 once and
        epilogues copy r30 back into r29.

    Any other r29 write form is rejected.
    """
    adjusts = _R29_ADJUST.findall(body)
    restores = len(_FP_RESTORE.findall(body))
    captures = len(_FP_CAPTURE.findall(body))
    _need(len(_R29_WRITE.findall(body)) == len(adjusts) + restores, f"{name}: unexpected r29 write form")
    if not adjusts:
        _need(not restores and not captures, f"{name}: frame pointer form without an r29 frame")
        return 0
    _need(captures <= 1 and (captures or not restores), f"{name}: unexpected frame pointer form")
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    frame = -sizes[0]
    _need(frame > 0 and frame % 8 == 0 and sizes.count(-frame) == 1 and frame in sizes[1:]
          and all(size in (-frame, frame) for size in sizes), f"{name}: unexpected r29 frame form {sizes}")
    return frame


def _calls(name, body):
    """Direct callees. No indirect site is admitted anywhere in the player closure."""
    _need("LOOKUP_FUNC" not in body and "get_function" not in body,
          f"{name}: indirect call outside the closed player closure")
    direct = _DIRECT_CALL.findall(body)
    _need(len(direct) == len(_CALL_SITE.findall(body)), f"{name}: unexpected call form")
    return direct


def _deepest(frames, calls, root):
    """(bytes, chain) of the deepest authored direct chain from root.

    Callees are visited in sorted order and only a strictly deeper chain replaces the current one.
    Original services and the native forwarders add no guest frame.
    """
    memo = {}

    def walk(name, active):
        _need(name not in active, "recursive authored chain: " + " -> ".join(active + (name,)))
        if name not in memo:
            best = (0, ())
            for callee in sorted(set(calls[name])):
                if callee in frames:
                    found = walk(callee, active + (name,))
                    if found[0] > best[0]:
                        best = found
            memo[name] = (frames[name] + best[0], (name,) + best[1])
        return memo[name]

    return walk(root, ())


def _elf(data):
    """Section headers and symbol rows of the big-endian ELF32 boot.elf."""
    _need(len(data) >= 52 and data[0] == 0x7F and data[1:4] == b"ELF", "boot.elf is not ELF")
    _need(data[4] == 1 and data[5] == 2, "boot.elf is not ELF32 big-endian")
    _need(struct.unpack_from(">H", data, 18)[0] == 8, "boot.elf is not MIPS")
    shoff = struct.unpack_from(">I", data, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 46)
    _need(shentsize == 40 and 0 < shnum and shstrndx < shnum and shoff + 40 * shnum <= len(data),
          "boot.elf section table malformed")
    fields = ("name", "type", "flags", "addr", "offset", "size", "link", "info", "align", "entsize")
    sections = []
    for index in range(shnum):
        section = dict(zip(fields, struct.unpack_from(">10I", data, shoff + 40 * index)))
        _need(section["type"] == SHT_NOBITS or section["offset"] + section["size"] <= len(data),
              "boot.elf section outside the file")
        sections.append(section)

    def text(section, at):
        table = data[section["offset"]:section["offset"] + section["size"]]
        _need(0 <= at < len(table), "boot.elf string outside its table")
        return table[at:table.index(0, at)].decode("latin-1")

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
        name, value, size, info, _other, shndx = struct.unpack_from(">IIIBBH", data, at)
        symbols.append({"name": text(strings, name), "value": value, "size": size, "info": info, "shndx": shndx})
    return sections, symbols


def _function_symbol(sections, symbols, name, row, origin):
    """The function's unique ELF symbol: FUNC, global for public names and local for generated private names.

    Same-run placement: the selected row supplies the address (the bound address is provenance). A generated private
    name must equal its ELF symbol suffixed with this run's address minus ORIGIN, exactly as
    tools/baseline/prepare_overlay_callers.py local_codegen_name; missing or ambiguous selection is rejected."""
    public = name == row["elf_symbol"]
    rows = [symbol for symbol in symbols if symbol["name"] == row["elf_symbol"]
            and (public or "%s_%08X" % (row["elf_symbol"], symbol["value"] - origin) == name)]
    _need(len(rows) == 1, f"{name}: expected one ELF {row['elf_symbol']} row deriving this name, found {len(rows)}")
    symbol = rows[0]
    binding = STB_GLOBAL if public else STB_LOCAL
    _need(symbol["info"] & 15 == STT_FUNC and symbol["info"] >> 4 == binding, f"{name}: wrong ELF symbol type or binding")
    # Same-run extent: the selected owner's current ELF st_size (the bound bytes are provenance, _place), as for the
    # measured state rows; type/binding/section/bounds, alignment, in-image and non-overlap checks still apply to it.
    _need(symbol["size"] > 0, f"{name}: ELF symbol {row['elf_symbol']} has no measured extent")
    row["bytes"] = symbol["size"]
    row["address"] = symbol["value"]
    _need(0 < symbol["shndx"] < len(sections), f"{name}: special ELF section index {symbol['shndx']}")
    section = sections[symbol["shndx"]]
    flags = SHF_ALLOC | SHF_EXECINSTR
    _need(section["name"] == row["section"] and section["type"] == SHT_PROGBITS and section["flags"] & flags == flags,
          f"{name}: ELF section {section['name']} is not the bound executable {row['section']}")
    _need(section["addr"] <= row["address"] and row["address"] + row["bytes"] <= section["addr"] + section["size"],
          f"{name}: outside its ELF section")


def _state_symbol(sections, symbols, key, row, elf, image, origin):
    rows = [symbol for symbol in symbols if symbol["name"] == row["symbol"]]
    _need(len(rows) == 1, f"state {key}: expected one ELF {row['symbol']} row, found {len(rows)}")
    symbol = rows[0]
    _need(symbol["info"] & 15 == STT_OBJECT and symbol["info"] >> 4 == STB_GLOBAL, f"state {key}: not a global object")
    if key in MEASURED_STATES:
        # Same-run extent: the one owned object's measured st_size (the bound bytes are provenance, _place).
        _need(symbol["size"] > 0, f"state {key}: ELF symbol {row['symbol']} has no measured extent")
        row["bytes"] = symbol["size"]
    _need(symbol["size"] in (0, row["bytes"]), f"state {key}: ELF size {symbol['size']} differs from the bound range")
    row["address"] = symbol["value"]
    _need(0 < symbol["shndx"] < len(sections), f"state {key}: special ELF section index")
    section = sections[symbol["shndx"]]
    _need(section["name"] == row["section"] and section["flags"] & SHF_ALLOC,
          f"state {key}: ELF section {section['name']} is not {row['section']}")
    _need(section["addr"] <= row["address"] and row["address"] + row["bytes"] <= section["addr"] + section["size"],
          f"state {key}: outside its ELF section")
    if key in MEASURED_STATES:
        # ELF->image binding: ordinary initialized writable data, carried unchanged into the pinned image.
        start = row["address"] - origin
        _need(section["type"] == SHT_PROGBITS and section["flags"] & (SHF_WRITE | SHF_EXECINSTR) == SHF_WRITE,
              f"state {key}: {section['name']} is not initialized writable data")
        _need(0 <= start and start + row["bytes"] <= len(image), f"state {key} outside the pinned image")
        at = section["offset"] + row["address"] - section["addr"]
        _need(elf[at:at + row["bytes"]] == image[start:start + row["bytes"]],
              f"state {key}: image bytes are not its current linked ELF initializer")


def _place(b, sections, symbols, origin, elf, image):
    """Same-run boot.elf placement of every bound function and state row before any range check. The bound addresses,
    each function's bound bytes and each measured state's bound bytes are kept as provenance."""
    functions, states = b["functions"], b["state_ranges"]
    _need(isinstance(functions, dict) and isinstance(states, dict), "function or state rows malformed")
    bound = {"functions": {}, "state_ranges": {}}
    bound_bytes = {}
    function_bytes = {}
    for name, row in functions.items():
        _keys(row, FUNCTION_KEYS, name)
        _need(_is_count(row["address"]) and _is_count(row["bytes"]), f"{name}: non-integer bound")
        bound["functions"][name] = row["address"]
        function_bytes[name] = row["bytes"]
        _function_symbol(sections, symbols, name, row, origin)
    for key, row in states.items():
        _keys(row, STATE_KEYS, f"state {key}")
        _need(key in STATES and row["symbol"] == STATES[key][0], f"state {key} symbol/section drift")
        _need(_is_count(row["address"]) and _is_count(row["bytes"]), f"state {key} bounds malformed")
        bound["state_ranges"][key] = row["address"]
        bound_bytes[key] = row["bytes"]
        _state_symbol(sections, symbols, key, row, elf, image, origin)
    moved = any(row["address"] != bound[group][name] for group in bound for name, row in b[group].items())
    bound["state_bytes"] = bound_bytes
    bound["function_bytes"] = function_bytes
    return bound, moved


def _identity_symbols(symbols, identities):
    """Each original identity is undefined or absolute at its own address; the source42 ones must exist."""
    required = set(SOURCE42_DATA) | {CALLBACK["name"]}
    for name, address in identities.items():
        rows = [symbol for symbol in symbols if symbol["name"] == name]
        if name in required:
            _need(rows, f"{name}: no ELF symbol row for a source42 original identity")
        for symbol in rows:
            undefined = symbol["shndx"] == SHN_UNDEF
            absolute = symbol["shndx"] == SHN_ABS and symbol["value"] == address
            _need(undefined or absolute, f"{name}: ELF row is neither undefined nor its own absolute address")


def _validate_header(b, digests, image):
    _keys(b, TOP_KEYS, "bindings")
    _need(b["schema"] == SCHEMA and b["operation"] == OPERATION and b["status"] == STATUS,
          "bindings are not the measured schema1 player model operation input")
    pins = b["pins"]
    _keys(pins, PIN_KEYS, "pins")
    for key in ("source", "image", "elf"):
        _need(_is_digest(pins[key + "_sha256"]), f"bindings {key} provenance pin is not a digest")
    _need(pins["player_source_sha256"] == PLAYER_SOURCE_SHA256, "player source pin is not the installed source42 file")
    _need(pins["player_header_sha256"] == PLAYER_HEADER_SHA256, "player header pin is not the installed source42 layout")
    # Historical measurement provenance only (recorded as bound_library_sha256); never compared with the current tool.
    _need(_is_digest(pins["library_sha256"]), "bindings library provenance pin is not a digest")
    _need(pins["runtime_header_sha256"] == RUNTIME_HEADER_SHA256, "runtime header pin differs from recomp.h")
    _need(_is_digest(pins["player_object_sha256"]), "player object identity is not a measured digest")
    sources = b["sources"]
    _need(isinstance(sources, dict) and sources, "sources is not a nonempty object")
    for path, digest in sources.items():
        _need(isinstance(path, str) and path and _is_digest(digest), f"source identity {path!r} is not a path with a digest")
    _need(sources.get(PLAYER_SOURCE) == PLAYER_SOURCE_SHA256, "sources do not name the installed player source")
    _need(sources.get(PLAYER_HEADER) == PLAYER_HEADER_SHA256, "sources do not name the installed player header")
    profile = b["profile"]
    _keys(profile, PROFILE_KEYS, "profile")
    for key, value in profile.items():
        _need(type(value) is int and value in (0, 1), f"profile {key} is not an explicit 0/1 value")
    _need(profile["TOOIE_BK_PIPELINE"] == 1, "profile is not the selected BK pipeline")
    _keys(b["image"], ("origin", "bytes"), "image")
    origin = b["image"]["origin"]
    _need(type(origin) is int and origin % 8 == 0 and type(b["image"]["bytes"]) is int and len(image) > 0,
          "image origin/size differ from the pinned image")
    _need(0x80000000 <= origin and origin + len(image) <= 0x81000000, "image outside the 16 MiB KSEG0 fixture RAM")
    _need(isinstance(b["measured_at"], str) and b["measured_at"], "measured_at missing")
    limits = b["limits"]
    _need(isinstance(limits, list) and limits and all(isinstance(text, str) and text for text in limits),
          "limits missing")
    return origin, sources


def _validate_functions(b, sources, origin, size):
    _need(_names(b["player_functions"], "player_functions") == OWNERS, "player owners are not the six source42 owners")
    _need(_names(b["policy_roots"], "policy_roots") == POLICY_ROOTS, "policy roots are not the four BK helpers")
    _need(_names(b["forwarder_roots"], "forwarder_roots") == FORWARDER_ROOTS, "forwarder roots are not DE448 begin/end")
    closure = _names(b["helper_closure"], "helper_closure")
    _need(not set(closure) & set(FIXED), "helper closure repeats a fixed owner or root")
    _need(set(REQUIRED_HELPERS) <= set(closure), "helper closure omits the real tooie_bk_scope_end")
    names = FIXED + closure
    functions = b["functions"]
    _need(isinstance(functions, dict) and set(functions) == set(names),
          "function rows are not exactly the owners, roots and measured closure")
    spans = []
    for name in names:
        row = functions[name]
        _keys(row, FUNCTION_KEYS, name)
        _need(isinstance(row["elf_symbol"], str) and isinstance(row["section"], str) and row["section"],
              f"{name}: symbol or section malformed")
        if name != row["elf_symbol"]:
            _need(name not in FIXED, f"{name}: fixed owners and roots keep their public ELF name")
            _need(re.fullmatch(re.escape(row["elf_symbol"]) + r"_[0-9A-F]{8}", name) is not None,
                  f"{name}: private name is not its ELF symbol with an 8-digit suffix")
        _need(isinstance(row["direct_calls"], list) and all(isinstance(callee, str) for callee in row["direct_calls"]),
              f"{name}: direct calls malformed")
        _need(row["source_owner"] in sources, f"{name}: source owner {row['source_owner']!r} is not a pinned source")
        if name in OWNERS:
            _need(row["source_owner"] == PLAYER_SOURCE and row["section"] == OWNER_SECTION,
                  f"{name}: not the source42 force body")
            _need(set(row["direct_calls"]) == set(OWNER_CALLS[name]),
                  f"{name}: direct edges differ from the source42 object")
        else:
            _need(row["source_owner"] not in (PLAYER_SOURCE, PLAYER_HEADER), f"{name}: helper owned by the player source")
        _need(all(_is_count(row[key]) for key in ("address", "bytes", "frame_bytes")), f"{name}: non-integer bound")
        _need(row["bytes"] > 0 and row["bytes"] % 4 == 0 and row["address"] % 4 == 0, f"{name}: unaligned body")
        _need(origin <= row["address"] and row["address"] + row["bytes"] <= origin + size,
              f"{name}: body outside the pinned image")
        _need(row["indirect_count"] == 0, f"{name}: indirect call sites are not admitted")
        _need(_is_digest(row["body_sha256"]), f"{name}: body digest malformed")
        spans.append((row["address"], row["address"] + row["bytes"], name))
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        _need(left[1] <= right[0], f"{left[2]} overlaps {right[2]}")
    reached = set()
    pending = list(FIXED)
    while pending:
        name = pending.pop()
        if name in reached:
            continue
        reached.add(name)
        for callee in functions[name]["direct_calls"]:
            if callee in functions:
                pending.append(callee)
    _need(reached == set(names), f"helper closure rows are not reachable: {sorted(set(names) - reached)}")
    for name in names:
        _need(not set(FORWARDER_ROOTS) & set(functions[name]["direct_calls"]),
              f"{name}: DE448 begin/end are entered only by the native component forwarder")
    return names, functions, spans


def _validate_externals(b, functions):
    externals = b["external_services"]
    _need(isinstance(externals, list), "external services malformed")
    names = []
    for row in externals:
        _keys(row, ("name", "route"), "external service")
        name = row["name"]
        _need(isinstance(name, str) and name not in functions, f"external {name!r} is an authored body or malformed")
        _need(row["route"] in ROUTES, f"{name}: unclassified route {row['route']!r}")
        _need(not name.startswith("tooie_") or name == "tooie_demo_animation_prepare",
              f"{name}: an authored helper must be a measured closure body or the exact tested demo component")
        _need(name != CALLBACK["name"], f"{name}: the callback is an address reference, never a called service")
        names.append(name)
    _need(len(set(names)) == len(names), "external services repeat a name")
    components = {row["name"] for row in externals if row["route"] == "component"}
    _need(components == set(COMPONENT_BOUNDARIES),
          f"component routes {sorted(components)} differ from DE448 and the backpack")
    _need(b["component_boundaries"] == COMPONENT_BOUNDARIES, "component metadata differs from the two declared forwarders")
    outgoing = {callee for row in functions.values() for callee in row["direct_calls"] if callee not in functions}
    _need(outgoing == set(names), f"external services differ from the outgoing edges: {sorted(outgoing ^ set(names))}")
    for name, row in functions.items():
        if name != DRAW_OWNER:
            _need(not components & set(row["direct_calls"]),
                  f"{name}: only func_80092444 reaches the component boundaries")
    return sorted(externals, key=lambda row: row["name"])


def _validate_data(b, image, origin, function_spans):
    original = b["original_data"]
    _need(isinstance(original, dict) and set(original) == set(ORIGINAL_DATA),
          "original data names differ from the five tables and the draw context")
    for name, address in ORIGINAL_DATA.items():
        _need(_address(original[name], name) == address, f"{name} is not its own original address")
    _need(b["callback"] == CALLBACK, "callback reference is not the original func_80092234")
    _need(b["callback_context"] == CALLBACK_CONTEXT, "callback context differs from D_8012C948 words 24/25")
    _need(b["roster"] == ROSTER, "roster differs from D_80135490 with the +0x184 slot word")
    states = b["state_ranges"]
    _need(isinstance(states, dict) and "bk_state" in states and set(states) <= set(STATES),
          "state ranges must include bk_state and only known shared states")
    spans = []
    for key, row in states.items():
        symbol, size, initializer = STATES[key]
        _keys(row, STATE_KEYS, f"state {key}")
        _need(row["symbol"] == symbol and isinstance(row["section"], str) and row["section"],
              f"state {key} symbol/section drift")
        _need(_is_count(row["address"]) and _is_count(row["bytes"]) and row["bytes"] > 0 and row["address"] % 4 == 0,
              f"state {key} bounds malformed")
        _need(size is None or row["bytes"] == size, f"state {key} size {row['bytes']} is not the shared layout {size}")
        start = row["address"] - origin
        _need(0 <= start and start + row["bytes"] <= len(image), f"state {key} outside the pinned image")
        words = row["initializer"]
        _need(isinstance(words, list) and all(isinstance(item, dict) and set(item) == {"offset", "word"} for item in words),
              f"state {key} initializer malformed")
        _need([(item["offset"], item["word"]) for item in words] == list(initializer),
              f"state {key} initializer differs from its source-backed words")
        for offset, word in initializer:
            found = struct.unpack_from(">I", image, start + offset)[0]
            _need(found == word, f"state {key}+{offset}: image word {found:#010x} is not the initializer {word:#010x}")
        spans.append((row["address"], row["address"] + row["bytes"], key))
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        _need(left[1] <= right[0], f"state {left[2]} overlaps {right[2]}")
    for low, high, key in spans:
        for start, end, name in function_spans:
            _need(end <= low or high <= start, f"state {key} overlaps {name}")
    identities = dict(ORIGINAL_DATA)
    identities[CALLBACK["name"]] = int(CALLBACK["address"], 16)
    return states, identities


def _measure(library, source, names, functions):
    """Canonical bodies, r29 frames and direct calls; calls equal their bound rows. The body hash and frame are this
    run's; the bound hash and frame are recorded provenance (body_equal, frame_equal), never a gate."""
    bodies, identity = {}, {}
    frames = {}
    calls = {}
    for name in names:
        row = functions[name]
        body = library.extract(source, name, allowed=names)
        accepted = (_sha(body.encode("utf-8")), _sha(body.rstrip("\n").encode("utf-8")))
        identity[name] = {"sha256": accepted[0], "bound_sha256": row["body_sha256"],
                          "body_equal": row["body_sha256"] in accepted}
        # This run's generated frame (_frame refuses any unsupported r29 form) feeds the stack bounds and the runner's
        # guard. The bound frame is the historical measurement, recorded as frame_equal in the manifest.
        frames[name] = _frame(name, body)
        calls[name] = _calls(name, body)
        _need(set(calls[name]) == set(row["direct_calls"]),
              f"{name}: direct calls differ from the bound edges")
        bodies[name] = body
    return bodies, frames, calls, identity


def _stack(record, frames, calls):
    """The direct and forwarder stack bounds from this run's measured frames and direct calls (_deepest). The bindings'
    stack record is the historical measurement: its shape and the o32 home are checked and its bytes and chains are
    recorded as provenance (bound, bound_equal), never a gate. The runner's fixed guard stays the one stack limit."""
    _keys(record, STACK_KEYS, "stack")
    for key in ("direct_bytes", "forwarder_bytes", "concurrent_bytes"):
        _need(_is_count(record[key]), f"bound stack {key} is not a byte count")
    for key in ("direct_chain", "forwarder_chain"):
        _names(record[key], f"bound stack {key}")
    direct = max((_deepest(frames, calls, owner) for owner in OWNERS), key=lambda item: item[0])
    begin = _deepest(frames, calls, FORWARDER_ROOTS[0])
    end = _deepest(frames, calls, FORWARDER_ROOTS[1])
    helper = begin if begin[0] >= end[0] else end
    # The native forwarder runs at func_80092444's SP: one helper chain is live at a time, never two.
    forwarder = (frames[DRAW_OWNER] + helper[0], (DRAW_OWNER,) + helper[1])
    concurrent = max(direct[0], forwarder[0])
    _need(record["home_bytes"] == HOME_BYTES, "outgoing home is not 16 bytes")
    _need(concurrent % 8 == 0 and concurrent + HOME_BYTES < GUARD_BYTES, "concurrent bound exceeds the fixture guard")
    measured = {"direct_bytes": direct[0], "direct_chain": list(direct[1]), "forwarder_bytes": forwarder[0],
                "forwarder_chain": list(forwarder[1]), "home_bytes": HOME_BYTES, "concurrent_bytes": concurrent}
    bound = {key: record[key] for key in STACK_KEYS}
    return dict(measured, bound=bound, bound_equal=bound == measured)


def _route_note(row):
    if row["route"] == "component":
        return f"component ({COMPONENT_BOUNDARIES[row['name']]['route']}): recording forwarder, never an extracted body"
    return "original: recording double"


def _layout(bindings, digests, image_text, image, states, stack, header):
    origin = bindings["image"]["origin"]
    lines = ["#pragma once"]
    lines.extend(header.rstrip("\n").split("\n"))
    lines.append("// Authored subjects only: six player owners, four BK policy roots, two DE448 forwarder helper roots and")
    lines.append("// their measured closure. func_800DE448 and _babackpack_entrypoint_3 are recording component forwarders.")
    lines.append(f"// Direct chain {' -> '.join(stack['direct_chain'])} ({stack['direct_bytes']} bytes).")
    lines.append(f"// Forwarder chain {' -> '.join(stack['forwarder_chain'])} ({stack['forwarder_bytes']} bytes).")
    lines.append(f"#define PLAYER_FIXTURE_IMAGE_ORIGIN 0x{origin:08X}u")
    lines.append(f"#define PLAYER_FIXTURE_IMAGE_BYTES {len(image)}u")
    lines.append(f"#define PLAYER_FIXTURE_IMAGE_PATH {json.dumps(image_text)}")
    lines.append(f"#define PLAYER_FIXTURE_STACK_BYTES {stack['concurrent_bytes']}u")
    lines.append(f"#define PLAYER_FIXTURE_HOME_BYTES {HOME_BYTES}u")
    for key in PROFILE_KEYS:
        lines.append(f"#define PLAYER_FIXTURE_{key[len('TOOIE_'):]} {bindings['profile'][key]}")
    ranges = []
    initializers = []
    for key in sorted(states):
        row = states[key]
        lines.append(f"#define PLAYER_FIXTURE_{key.upper()} 0x{row['address']:08X}u")
        lines.append(f"#define PLAYER_FIXTURE_{key.upper()}_BYTES {row['bytes']}u")
        ranges.append(f"{{0x{row['address']:08X}u, {row['bytes']}u}}")
        for item in row["initializer"]:
            initializers.append(f"{{0x{row['address'] + item['offset']:08X}u, 0x{item['word']:08X}u}}")
    lines.append("#define PLAYER_FIXTURE_STATE_RANGES {" + ", ".join(ranges) + "}")
    lines.append("#define PLAYER_FIXTURE_INITIALIZERS {" + ", ".join(initializers) + "}")
    for name in sorted(ORIGINAL_DATA):
        lines.append(f"#define PLAYER_FIXTURE_ORIGINAL_{name} 0x{ORIGINAL_DATA[name]:08X}u")
    lines.append(f"#define PLAYER_FIXTURE_CALLBACK 0x{int(CALLBACK['address'], 16):08X}u")
    lines.append(f"#define PLAYER_FIXTURE_CALLBACK_CONTEXT 0x{ORIGINAL_DATA[CALLBACK_CONTEXT['symbol']]:08X}u")
    lines.append(f"#define PLAYER_FIXTURE_CALLBACK_WORD {CALLBACK_CONTEXT['callback_word']}u")
    lines.append(f"#define PLAYER_FIXTURE_PLAYER_WORD {CALLBACK_CONTEXT['player_word']}u")
    lines.append(f"#define PLAYER_FIXTURE_ROSTER 0x{int(ROSTER['address'], 16):08X}u")
    lines.append(f"#define PLAYER_FIXTURE_ROSTER_SLOT_OFFSET 0x{ROSTER['slot_offset']:X}u")
    lines.append(f"#define PLAYER_FIXTURE_ROSTER_SLOTS {ROSTER['slots']}u")
    return "\n".join(lines) + "\n"


def _render(bindings, digests, output, image, names, functions, externals, states, bodies, frames, calls, stack,
            placement, library_sha256):
    image_text = (output / "player_fixture.bin").as_posix()
    _need(image_text.isascii() and image_text.isprintable(), "fixture image path must be printable ASCII")
    header = (f"// Generated by tests/extract_player_model_operation.py from boot.c {digests['source']},\n"
              f"// boot.bin {digests['image']}, ELF {digests['elf']} and bindings {digests['bindings']}; do not edit.\n")
    fixture = header + "\n".join(bodies[name] for name in names)
    declarations = header + "".join(SIGNATURE.format(name) + ";\n" for name in names)
    externs = header + "".join(
        f'extern "C" void {row["name"]}(uint8_t* rdram, recomp_context* ctx); // {_route_note(row)}\n'
        for row in externals)
    layout = _layout(bindings, digests, image_text, image, states, stack, header)
    manifest = {
        "schema": 1,
        "status": "EXTRACTED_PLAYER_FIXTURE_INPUT_NOT_OPERATION_PASS",
        "pins": {
            **{f"{key}_sha256": value for key, value in digests.items()},
            "library_sha256": library_sha256,
            "bound_library_sha256": bindings["pins"]["library_sha256"],
            "runtime_header_sha256": RUNTIME_HEADER_SHA256,
            "player_source_sha256": PLAYER_SOURCE_SHA256,
            "player_header_sha256": PLAYER_HEADER_SHA256,
            "player_object_sha256": bindings["pins"]["player_object_sha256"],
        },
        "image": bindings["image"],
        "placement": placement,
        "functions": {
            name: {
                "elf_symbol": functions[name]["elf_symbol"],
                "section": functions[name]["section"],
                "address": functions[name]["address"],
                "bytes": functions[name]["bytes"],
                "frame_bytes": frames[name],
                "bound_frame_bytes": functions[name]["frame_bytes"],
                "frame_equal": frames[name] == functions[name]["frame_bytes"],
                "direct_calls": calls[name],
                "body_sha256": functions[name]["body_sha256"],
            }
            for name in names
        },
        "external_services": externals,
        "component_boundaries": COMPONENT_BOUNDARIES,
        "stack": stack,
        "state_ranges": states,
        "original_data": {name: f"0x{value:08x}" for name, value in sorted(ORIGINAL_DATA.items())},
        "callback": CALLBACK,
        "callback_context": CALLBACK_CONTEXT,
        "roster": ROSTER,
        "image_reference_fixups": "Not compared here: root reconciles N64Recomp's original-data HI16/LO16 fixups.",
        "scope": "Six player owners under declared original/model/backpack boundaries only. No DE448, model, graph, "
                 "backpack, original-callee, hardware, visual, player or renderer acceptance.",
    }
    return {
        "player_fixture.inc": fixture.encode("utf-8"),
        "player_fixture_declarations.inc": declarations.encode("utf-8"),
        "player_fixture_externals.inc": externs.encode("utf-8"),
        "player_fixture_layout.h": layout.encode("utf-8"),
        "player_fixture.bin": image,
        "player_fixture_manifest.json": (json.dumps(manifest, indent=2, sort_keys=True) + "\n").encode("utf-8"),
    }


def _build(args, digests, output):
    _check_import_roster()
    data = {}
    for key in KEYS:
        path = getattr(args, key)
        data[key] = path.read_bytes()
        _pin(path.name, data[key], digests[key])
    library, library_sha256 = _library()
    bindings = json.loads(data["bindings"].decode("utf-8"))
    image = data["image"]
    origin, sources = _validate_header(bindings, digests, image)
    sections, symbols = _elf(data["elf"])
    bound, moved = _place(bindings, sections, symbols, origin, data["elf"], image)
    names, functions, function_spans = _validate_functions(bindings, sources, origin, len(image))
    externals = _validate_externals(bindings, functions)
    states, identities = _validate_data(bindings, image, origin, function_spans)
    _identity_symbols(symbols, identities)
    source = data["source"].decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    bodies, frames, calls, identity = _measure(library, source, names, functions)
    stack = _stack(bindings["stack"], frames, calls)
    placement = {"source": "same-run boot.elf symbol table", "relocated": moved, "bound": bound, "body": identity}
    return _render(bindings, digests, output, image, names, functions, externals, states, bodies, frames, calls, stack,
                   placement, library_sha256)


def _clear(output):
    """Remove only this extractor's own named outputs (and their temporaries) from its output directory."""
    for name in OUTPUTS:
        (output / name).unlink(missing_ok=True)
        (output / (name + ".tmp")).unlink(missing_ok=True)


def _write(path, data):
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_bytes(data)
    os.replace(temporary, path)


def main(argv=None):
    if sys.flags.optimize:
        print("extract_player_model_operation: refusing to run under -O/PYTHONOPTIMIZE", file=sys.stderr)
        return 2
    parser = argparse.ArgumentParser(description="Extract the actual player model operation fixture.")
    for key in KEYS:
        parser.add_argument(f"--{key}-sha256", required=True)
    for key in KEYS:
        parser.add_argument(key, type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args(argv)
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    _clear(output)
    digests = {}
    for key in KEYS:
        digest = getattr(args, f"{key}_sha256")
        if not _DIGEST.fullmatch(digest):
            print(f"extract_player_model_operation: --{key}-sha256 requires a lowercase 64-digit hex digest",
                  file=sys.stderr)
            return 2
        digests[key] = digest
    try:
        files = _build(args, digests, output)
    except (RuntimeError, OSError, ValueError, KeyError, TypeError, AttributeError, IndexError,
            struct.error) as error:
        _clear(output)
        print(f"extract_player_model_operation: REJECTED: {error}", file=sys.stderr)
        return 1
    for name in OUTPUTS:
        _write(output / name, files[name])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
