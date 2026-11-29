#!/usr/bin/env python3
"""Extract the bounded actual DE498 model operation fixture (authored guest bodies only).

Pins boot.c, the linked boot.bin and ELF and the root-normalized bindings JSON. The canonical
extract_heap_realloc.py library runs from its explicitly located current sibling bytes (read once; the SHA256
of exactly those executing bytes is recorded as the manifest's library_sha256).

Copies exactly the 19 bound public bodies and the model's private bodies (with --receipt: those the same-run
receipt measured; without it: the four recorded ones). It never copies an original
game body. Outgoing func_800DE2A4 is the one admitted component boundary: the separately qualified current
authored same-image graph provider (separately_tested_graph_component, bound by its graph bindings digest). It is
neither an original service nor part of the bound-function closure. The model fixture records graph entry effects
only and never executes the graph implementation, which runs in its separate actual21 fixture. Before copying,
it checks:
  - the closed function membership and the outgoing routes, with exactly one component boundary;
  - same-run ELF placement and N64Recomp private emitted names (recorded addresses/names/body hashes are provenance);
    with --receipt every public row's extent is this link's (DE498's is the receipt's, checked against this link;
    recorded extents are provenance);
  - the r29 frames (with --receipt: DE498, private and palette frames equal the producer's records and each other
    maintained public helper's frame is its current translated body's; recorded frames are provenance) and the
    direct call edges;
  - the four DE498 LOOKUP_FUNC(ctx->r25) callbacks;
  - the measured single-chain and one-level nested stack bounds.

Invokes no compiler or code generator and reads no original body or asset.

usage: extract_model_operation.py --source-sha256 HEX --image-sha256 HEX --elf-sha256 HEX
       --bindings-sha256 HEX [--receipt JSON --receipt-sha256 HEX [--projection-bodies A,B,...]]
       BOOT_C BOOT_BIN BOOT_ELF BINDINGS_JSON OUTPUT_DIR
"""

import argparse
import collections
import hashlib
import json
import os
import re
import struct
import types
from pathlib import Path

LIBRARY = Path(__file__).resolve().with_name("extract_heap_realloc.py")
STATUS = "MEASURED_MODEL_OPERATION_INPUT_NOT_OPERATION_PASS"
KEYS = ("source", "image", "elf", "bindings")
DE498 = "func_800DE498"
GUARD_BYTES = 4096
PUBLIC = (
    "func_800DE498", "tooie_bk_scope_end", "tooie_bk_root_end", "tooie_bk_frame_begin", "tooie_bk_root_begin",
    "tooie_bk_root_join", "tooie_bk_skin_segment", "tooie_bk_skin_capture", "tooie_bk_de448_begin",
    "tooie_bk_de448_end", "tooie_bk_shadow_route", "tooie_bk_shadow_light_event", "tooie_bk_shadow_begin",
    "tooie_bk_shadow_end", "tooie_bk_shadow_project", "tooie_bk_branch_submitted", "func_800E4640",
    "tooie_actor_palette_begin", "tooie_actor_palette_end",
)
# The actor-palette public rows. With --receipt, their extent comes from this link (as every public row's does) and their
# frame is the receipt's actor.o frame (prepare_silo_bridge); the recorded 13568/112 and 1236/32 are provenance only.
PALETTE = ("tooie_actor_palette_begin", "tooie_actor_palette_end")
PRIVATE_BASES = ("tooie_model_bit40_projection", "tooie_model_projection_allowed", "tooie_model_shadow_owned",
                 "tooie_model_menu_projection_id")  # the recorded JSON rows, not the current roster
ROLE = "tooie_model_bit40_projection"
PROFILE = {"TOOIE_BK_PIPELINE": 1, "TOOIE_ACTOR_PALETTE": 1, "TOOIE_PRE_BACKGROUND": 1, "TOOIE_BASELINE_HOST": 1,
           "TOOIE_PLAYER_BOUNDARY": 0, "TOOIE_HAND862": 0, "TOOIE_BRIDGE_REQUIRED_STOP": 1}
MODEL_PINS = {
    "model_source_sha256": "3acabc5b8291001723d15371ce7a55910577f92b6302823de8dbf93e480d6929",
    "model_header_sha256": "db84aaf1957d3e886c31f49375f30d50fa2e9b7036ad1fc0fdd9676ed4dc7e57",
    "model_object_sha256": "dc1adad2172fccc862ca866826675afb23c94d98e6d7c7da66420c0880a57557",
}
STATES = {"bk_state": "tooie_bk_state", "bk_float": "tooie_bk_float", "bk_cut": "tooie_bk_cut",
          "bk_shadow": "tooie_bk_shadow", "camera_state": "tooie_camera_state",
          "bridge_state": "tooie_render_bridge_state", "demo_render_only": "tooie_demo_render_only"}
CALLBACKS = {"object_offsets": [592, 3172, 3436, 3496], "roles": ["pre", "appearance_begin", "appearance_end", "post"],
             "canonical_kind": "LOOKUP_FUNC(ctx->r25)(rdram, ctx);", "count": 4}
ROUTES = ("original", "public_os", "required_stop")
COMPONENT_ROUTE = "component"
# The one admitted component boundary. Absent, extra or mislabeled component rows are rejected. This is not a
# general component route, and it neither appends nor executes the graph closure.
COMPONENT_BOUNDARIES = {
    "tooie_demo_actor_predraw": {'route': 'demo_actor_preparation_component', 'limit': 'Recording boundary here; tests/demo_render_test.cpp executes the actual maintained preparation helper.'},
    "func_800DE2A4": {
        "route": "separately_tested_graph_component",
        "graph_bindings_sha256": "107c308c01cb7e44396c8f4403247365bc6d90d385d5ae64ad9c25fe9dadb75d",
        "limit": "Model fixture records graph entry effects only. Graph implementation executes in its separate actual21 fixture.",
    },
}
SCOPE_LIMIT = ("Current admitted artifact binding only; graph21, model23 and cutscene7 are separate components/operation "
               "tests. No complete header-provenance, domain or player acceptance.")
OUTPUTS = ("model_fixture.inc", "model_fixture_declarations.inc", "model_fixture_externals.inc",
           "model_fixture_layout.h", "model_fixture.bin", "model_fixture_manifest.json")
PROJECTION_OUTPUTS = ("model_projection.inc", "model_projection_layout.h")
SIGNATURE = "RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)"

_DIGEST = re.compile(r"[0-9a-f]{64}")
_R29_WRITE = re.compile(r"ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)")
_R29_ADJUST = re.compile(r"(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$")
_FP_CAPTURE = re.compile(r"(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$")
_FP_RESTORE = re.compile(r"(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$")
_CALL_SITE = re.compile(r"\(rdram, ctx\)")
_DIRECT_CALL = re.compile(r"(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$")
_CALLBACK = re.compile(r"(?m)^[ \t]*LOOKUP_FUNC\(ctx->r25\)\(rdram, ctx\);[ \t]*(?://.*)?$")
_DEFINITION = re.compile(r"(?m)^[^\n;{}]*?\b([A-Za-z_]\w*)\(uint8_t\* rdram, recomp_context\* ctx\)\s*\{")
# Object geometry: model_patches.o's adjacent source statics are owner-filtered .text members (MODEL-text); they move only as a group.
# With --receipt their bound addresses are the receipt's, so this compares the producer's layout with this link; the
# recorded layout is checked only without --receipt. No public row is in these sections.
GEOMETRY_SECTIONS = (".text",)
STB_LOCAL, STB_GLOBAL, STT_OBJECT, STT_FUNC, PT_LOAD = 0, 1, 1, 2, 1


def _fail(message):
    raise RuntimeError(message)


def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _pin(label, data, expected):
    actual = _sha(data)
    if actual != expected:
        _fail(f"{label} SHA256 {actual} differs from pin {expected}")


def _library():
    """Execute the explicitly located current sibling from one read (no search-path import); return the module and
    the SHA256 of exactly those executing bytes."""
    data = LIBRARY.read_bytes()
    module = types.ModuleType("extract_heap_realloc_current")
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), "exec"), module.__dict__)
    return module, _sha(data)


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
    if len(_R29_WRITE.findall(body)) != len(adjusts) + restores:
        _fail(f"{name}: unexpected r29 write form")
    if not adjusts:
        if restores or captures:
            _fail(f"{name}: frame pointer form without an r29 frame")
        return 0
    if captures > 1 or (restores and not captures):
        _fail(f"{name}: unexpected frame pointer form")
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    frame = -sizes[0]
    if (frame <= 0 or frame % 8 or sizes.count(-frame) != 1 or frame not in sizes[1:]
            or any(size not in (-frame, frame) for size in sizes)):
        _fail(f"{name}: unexpected r29 frame form {sizes}")
    return frame


def _calls(name, body, indirect):
    """Direct callees; only the bound count of canonical LOOKUP_FUNC(ctx->r25) callbacks is admitted."""
    callbacks = len(_CALLBACK.findall(body))
    if body.count("LOOKUP_FUNC") != callbacks or callbacks != indirect:
        _fail(f"{name}: {callbacks} canonical callbacks, {body.count('LOOKUP_FUNC')} LOOKUP_FUNC uses, bound {indirect}")
    direct = _DIRECT_CALL.findall(body)
    if len(direct) + callbacks != len(_CALL_SITE.findall(body)):
        _fail(f"{name}: unexpected call form")
    return direct


def _stack_bound(frames, calls):
    memo = {}

    def deepest(name, active):
        if name in active:
            _fail("recursive model call chain: " + " -> ".join(active + (name,)))
        if name not in memo:
            best = (0, ())
            for callee in calls[name]:
                if callee in frames:
                    found = deepest(callee, active + (name,))
                    if found[0] > best[0]:
                        best = found
            memo[name] = (frames[name] + best[0], (name,) + best[1])
        return memo[name]

    return max((deepest(name, ()) for name in frames), key=lambda item: item[0])


def _symbols(elf):
    if len(elf) < 0x34 or elf[:6] != b"\x7fELF\x01\x02":
        _fail("linked ELF is not ELF32 big-endian")
    phoff, shoff = struct.unpack_from(">II", elf, 0x1C)
    phentsize, phnum, shentsize, shnum, shstrndx = struct.unpack_from(">HHHHH", elf, 0x2A)
    if shentsize != 40 or not shnum or shstrndx >= shnum or (phnum and phentsize != 32):
        _fail("linked ELF header tables are malformed")
    sections = [struct.unpack_from(">10I", elf, shoff + index * 40) for index in range(shnum)]
    # ALL program headers in table order (elf.cpp:211-216/230-235 takes the FIRST containing segment, of any type)
    loads = [struct.unpack_from(">8I", elf, phoff + index * 32) for index in range(phnum)]

    def text(start):
        return elf[start:elf.index(b"\0", start)].decode("ascii")

    names = [text(sections[shstrndx][4] + section[0]) for section in sections]
    found = collections.defaultdict(list)
    for section in sections:
        if section[1] != 2:
            continue
        strings = sections[section[6]][4]
        for offset in range(section[4], section[4] + section[5], 16):
            name, value, size, info, _other, index = struct.unpack_from(">IIIBBH", elf, offset)
            found[text(strings + name)].append((value, size, index, info >> 4, info & 0xF))
    if not found or not any(row[0] == PT_LOAD and row[4] for row in loads):
        _fail("linked ELF has no symbol table or loadable segment")
    return sections, names, loads, found


def _symbol(elf, name, section, bound_bytes, binding, kind, origin, end, at=None):
    """Same-run placement: the one symbol of this name in its bound allocated section, with the bound binding/type and
    size, inside the section and the pinned image. The recorded address is provenance. at (a receipt-measured private's
    linked address: the producer's same-link object attribution) selects that owner's static when another object defines
    a static of the same name."""
    sections, names, _loads, symbols = elf
    rows = [row for row in symbols.get(name, ()) if 0 < row[2] < len(sections) and names[row[2]] == section
            and (at is None or row[0] == at)]
    if len(rows) != 1:
        _fail(f"ELF symbol {name} is not uniquely defined in its bound section {section!r} ({len(rows)} rows)")
    address, size, index, bind, type_ = rows[0]
    header = sections[index]
    if bind != binding or type_ != kind:
        _fail(f"ELF symbol {name} is binding {bind} type {type_}, bound {binding}/{kind}")
    if size not in (0, bound_bytes) or not header[2] & 0x2:
        _fail(f"ELF symbol {name} has {size} bytes in {section}, bound {bound_bytes} allocated (object geometry)")
    if not (header[3] <= address and address + bound_bytes <= header[3] + header[5] and address % 4 == 0
            and origin <= address < address + bound_bytes <= end):
        _fail(f"ELF symbol {name} at 0x{address:08X}+{bound_bytes} is not inside {section} and the pinned image")
    return address, index


def _linked_bytes(elf, name, section, kind=STT_FUNC):
    """A palette row's or a state's same-run extent: the st_size of the one global function (or object) of this name in
    its bound section. A missing, repeated or zero-sized row refuses; no recorded extent is assumed (_symbol then checks
    containment)."""
    sections, names, _loads, symbols = elf
    rows = [row for row in symbols.get(name, ()) if 0 < row[2] < len(sections) and names[row[2]] == section
            and row[3] == STB_GLOBAL and row[4] == kind]
    if len(rows) != 1 or not rows[0][1]:
        _fail(f"{name}: not one sized global {'function' if kind == STT_FUNC else 'object'} in {section!r} to measure")
    return rows[0][1]


def _rom_offset(elf, index, address):
    """N64Recomp ROM offset, literally per ROOT_PRIVATE_EMITTED_RULE.json and elf.cpp: owner = the FIRST segment in table order containing
    the section (:211-216/:230-235); section ROM = owner p_paddr + section file offset - owner p_offset (:266-268); minimum over every
    non-NOBITS allocated non-empty section, a section in no segment fails (:256-261); subtracted (:331); plus the offset in the section (:111)."""
    sections, _names, segments, _symbols = elf

    def rom(header):
        owner = next((g for g in segments if g[1] <= header[4] and header[4] + header[5] <= g[1] + g[4]), None)
        if owner is None:
            _fail(f"allocated section at file offset 0x{header[4]:X} is in no segment")
        return owner[3] + header[4] - owner[1]

    roms = [rom(s) for s in sections if s[1] != 8 and s[2] & 0x2 and s[5]]
    header = sections[index]
    if not roms or header[1] == 8 or not header[2] & 0x2 or not header[5]:
        _fail(f"section {index} has no N64Recomp ROM offset")
    return rom(header) - min(roms) + address - header[3]


def _place(elf, b, names, functions, ranges, origin, end):
    """Same-run placement of the bound functions and six states (settled P2c current-source authority). A private
    emitted name is base + '_' + its current ROM offset, proved equal to address - ORIGIN
    (prepare_overlay_callers.py:487-491). Recorded names/addresses are provenance."""
    rename, placed, spans = {}, {}, []
    for name in names:
        f = dict(functions[name])
        local = name not in PUBLIC
        address, index = _symbol(elf, f["elf_symbol"], f["section"], f["bytes"], STB_LOCAL if local else STB_GLOBAL,
                                 STT_FUNC, origin, end, at=f.get("linked_address"))
        actual = name
        if local:
            if name != f"{f['elf_symbol']}_{f['address'] - origin:08X}":
                _fail(f"{name}: recorded private suffix is not its recorded image offset")
            if _rom_offset(elf, index, address) != address - origin:
                _fail(f"{name}: current ROM offset is not address - ORIGIN (LMA relation unproved)")
            actual = f"{f['elf_symbol']}_{address - origin:08X}"
        rename[name] = actual
        f.update(bound_name=name, bound_address=f["address"], address=address)
        placed[actual] = f
        spans.append((address, address + f["bytes"], actual))
    for section in GEOMETRY_SECTIONS:
        group = sorted((f["bound_address"], f["address"], n) for n, f in placed.items() if f["section"] == section)
        for bound, address, n in group:
            if address - group[0][1] != bound - group[0][0]:
                _fail(f"{n} is {address - group[0][1]} bytes from {group[0][2]}, not the bound object layout "
                      f"{bound - group[0][0]}")
    for key, row in ranges.items():
        # Measured extent; the recorded width is provenance. Shared-header sizes are the runner's sizeof asserts.
        extent = _linked_bytes(elf, row["symbol"], row["section"], STT_OBJECT)
        address, _index = _symbol(elf, row["symbol"], row["section"], extent, STB_GLOBAL, STT_OBJECT, origin, end)
        row.update(bound_address=row["address"], bound_bytes=row["bytes"], address=address, bytes=extent)
        spans.append((address, address + extent, key))
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        if left[1] > right[0]:
            _fail(f"same-run extents of {left[2]} and {right[2]} overlap")
    for f in placed.values():
        f["direct_calls"] = [rename.get(callee, callee) for callee in f["direct_calls"]]
    b["private_functions"] = {f["elf_symbol"]: n for n, f in placed.items() if n not in PUBLIC}
    b["deepest_direct_chain"] = [rename.get(n, n) for n in b["deepest_direct_chain"]]
    return tuple(rename[name] for name in names), placed


def _validate(b, digests, image):
    if b.get("schema") != 1 or b.get("operation") != "selected_de498_model" or b.get("status") != STATUS:
        _fail("bindings are not the measured schema1 DE498 operation input")
    # The recorded boot triple is measurement provenance; the files are pinned by the same-run CLI digests.
    pins = b["pins"]
    for key, value in MODEL_PINS.items():
        if pins.get(key) != value:
            _fail(f"bindings {key} drift")
    if b["profile"] != PROFILE:
        _fail("bindings profile is not ACTOR1/PRE1/HOST1/PLAYER0/HAND0/STOP1")
    origin = b["image"]["origin"]
    if not isinstance(origin, int) or origin % 8 or not isinstance(b["image"]["bytes"], int):
        _fail("bindings image origin/size differ from the pinned image")
    end = origin + len(image)
    if tuple(b["public_functions"]) != PUBLIC:
        _fail("public closure drift")
    private = b["private_functions"]
    if sorted(private) != sorted(PRIVATE_BASES):
        _fail("private helper keys drift")
    for base in PRIVATE_BASES:
        if not isinstance(private[base], str) or not re.fullmatch(re.escape(base) + r"_[0-9A-F]{8}", private[base]):
            _fail(f"private helper {base} is not its stable base with an 8-digit suffix")
    names = PUBLIC + tuple(private[base] for base in PRIVATE_BASES)
    functions = b["functions"]
    if len(set(names)) != 23 or set(functions) != set(names):
        _fail("function map is not the exact 23-name closure")
    for name in names:
        f = functions[name]
        symbol = name if name in PUBLIC else next(base for base in PRIVATE_BASES if private[base] == name)
        if f.get("elf_symbol") != symbol or f.get("indirect_count") != (4 if name == DE498 else 0):
            _fail(f"{name}: symbol or indirect-call count drift")
        if not all(isinstance(f.get(key), int) and f[key] >= 0 for key in ("address", "bytes", "frame_bytes")):
            _fail(f"{name}: non-integer bound")
        # Recorded address is provenance; same-run section/image containment is checked by _place.
    externals = b["external_services"]
    external_names = [row["name"] for row in externals]
    if (len(set(external_names)) != len(external_names) or set(external_names) & set(names)
            or any(row["route"] not in ROUTES + (COMPONENT_ROUTE,) for row in externals)):
        _fail("external services are not unique, disjoint original/public_os/required_stop/component routes")
    if b.get("component_boundaries") != COMPONENT_BOUNDARIES:
        _fail("component boundary metadata is not exactly the separately tested func_800DE2A4 graph component")
    components = {row["name"] for row in externals if row["route"] == COMPONENT_ROUTE}
    if components != set(COMPONENT_BOUNDARIES):
        _fail(f"component routes {sorted(components)} differ from the bound component boundaries "
              f"{sorted(COMPONENT_BOUNDARIES)}")
    outgoing = {callee for f in functions.values() for callee in f["direct_calls"] if callee not in functions}
    if outgoing != set(external_names):
        _fail("external services differ from the closure's outgoing direct edges")
    if b["de498_indirect_calls"] != CALLBACKS:
        _fail("DE498 callback facts differ from the four source-backed sites")
    ranges = b["state_ranges"]
    if set(ranges) != set(STATES):
        _fail("state range keys drift")
    spans = []
    for key, row in ranges.items():
        if row.get("symbol") != STATES[key] or not all(isinstance(row.get(k), int) for k in ("address", "bytes")):
            _fail(f"state range {key} drift")
        # Recorded state address is provenance; same-run containment and disjointness are checked by _place.
        spans.append((row["address"], row["address"] + row["bytes"]))
    spans.sort()
    if any(left[1] > right[0] for left, right in zip(spans, spans[1:])):
        _fail("state ranges overlap")
    original = {}
    for name, text in b["original_data"].items():
        if (not re.fullmatch(r"D_[0-9A-F]{8}", name) or not isinstance(text, str)
                or not re.fullmatch(r"0x[0-9a-f]{8}", text) or int(text, 16) != int(name[2:], 16)):
            _fail(f"original data {name} is not its own address string")
        original[name] = int(text, 16)
    return names, functions, externals, ranges, original


def _owned(receipt, digests):
    """The model owner's physical facts, measured by the producer of this boot.c/boot.bin."""
    if (receipt["outputs"]["boot.c"] != digests["source"] or receipt["outputs"]["boot.bin"] != digests["image"]
            or receipt["outputs"]["boot.elf"] != digests["elf"]):
        _fail("the camera receipt does not record this boot.c, boot.bin and boot.elf; reconfigure")
    model, obj = receipt["model"], receipt["objects"]["model_patches"]
    helpers, facts, locals_ = model["helpers"], obj["frames"], model["helpers"]["local_names"]
    bases = sorted(locals_.values())
    if (model["force"] != [DE498] or len(set(bases)) != len(bases) or bases != sorted(obj["private"]) or ROLE not in bases
            or sorted(helpers["names"]) != sorted(locals_) or set(helpers["addresses"]) != set(locals_)
            or set(facts) != {DE498, *bases}):
        _fail("the receipt's linked model helpers are not its object's private helpers")
    if (model["frame_facts"] != facts or model["calls"] != obj["calls"]
            or model["local_relocations"] != obj["local_relocations"]):
        _fail("the receipt's linked model facts are not its object's")
    if any(len(f["indirect_call_sites"]) != (4 if n == DE498 else 0) for n, f in facts.items()):
        _fail("the model object's indirect sites are not exactly DE498's four")
    palette = receipt["actor_frames"]
    if set(palette) != set(PALETTE) or not all(type(palette[n]) is int and palette[n] > 0 and palette[n] % 8 == 0 for n in PALETTE):
        _fail("the receipt's actor_frames are not the two palette helpers' measured actor.o frames")
    return {"locals": locals_, "addresses": helpers["addresses"], "facts": facts, "imports": obj["calls"],
            "edges": obj["local_relocations"]["calls"], "palette_frames": {n: palette[n] for n in PALETTE}}


def _current(history, owned, origin, public_bytes):
    """The bound public rows with this link's extents (public_bytes: every public row except DE498), the measured
    model-owned rows (DE498's shape and every private helper) and the two actor-palette rows' receipt actor.o frames,
    which main() requires the translated bodies to equal. main() measures the other maintained public helpers' frames
    from their current translated bodies. Recorded extents/frames are provenance."""
    for name, f in history.items():
        if name not in PUBLIC and name != f"{f['elf_symbol']}_{f['address'] - origin:08X}":
            _fail(f"{name}: recorded private suffix is not its recorded image offset")
    recorded = {f["elf_symbol"]: f["body_sha256"] for n, f in history.items() if n not in PUBLIC}
    rows = {name: dict(history[name]) for name in PUBLIC}
    rows[DE498].update(bytes=owned["facts"][DE498]["bytes"], frame_bytes=owned["facts"][DE498]["frame"])
    if set(public_bytes) != set(PUBLIC) - {DE498}:
        _fail("current public extents are not exactly the public rows other than DE498")
    for name, extent in public_bytes.items():
        rows[name].update(bytes=extent)
    for name in PALETTE:
        rows[name].update(frame_bytes=owned["palette_frames"][name])
    for name in sorted(owned["locals"], key=owned["addresses"].get):
        base = owned["locals"][name]
        rows[name] = {"elf_symbol": base, "section": ".text", "address": owned["addresses"][name],
                      "linked_address": owned["addresses"][name], "direct_calls": [],
                      "bytes": owned["facts"][base]["bytes"], "frame_bytes": owned["facts"][base]["frame"],
                      "indirect_count": 0, "body_sha256": recorded.get(base)}
    return tuple(rows), rows


def _model_calls(history, owned, calls):
    """Emitted local edges and import totals equal the object's (exact transport: current multiplicity comes from the actual object and
    emission). Each role's service MEMBERSHIP equals its independently bound role; a missing or undeclared service refuses. Static call-site
    multiplicity is not a contract (compiler merging/duplication; repeated binding entries are provenance only); approved runtime query
    count/order is owned by the behavioral operation cases."""
    locals_, counter = owned["locals"], collections.Counter
    edges, services = counter(), {}
    for name, source in {DE498: DE498, **locals_}.items():
        edges.update(f"{source}->{locals_[c]}" for c in calls[name] if c in locals_)
        services[source] = counter(c for c in calls[name] if c not in locals_)
    if edges != counter(owned["edges"]):
        _fail("emitted model-owned call edges differ from the object's local JAL edges")
    recorded = set(history) - set(PUBLIC)
    bound = {f["elf_symbol"]: counter(c for c in f["direct_calls"] if c not in recorded)
             for n, f in history.items() if n == DE498 or n in recorded}
    total = sum(services.values(), counter())
    if total != counter(owned["imports"]):
        _fail("model-owned service totals differ from the object's imports")
    for role in sorted(set(services) | set(bound)):
        if set(services.get(role, ())) != set(bound.get(role, ())):
            _fail(f"{role}: service membership differs from its bound role")
    if [n for n, callees in calls.items() for c in callees if c in COMPONENT_BOUNDARIES] != [DE498]:
        _fail("the component boundary is not called exactly once, by DE498 alone")


def _projection(owned, frames, calls, provided):
    """(deepest real-frame bytes, callee-first private bodies, uncharged callees) of the bit40 role. provided are the
    consumer's real guest bodies; every other non-private callee must be a global host double of that consumer."""
    locals_, order, doubled = owned["locals"], [], set()
    if len(set(provided)) != len(provided) or any(n in locals_ or n not in frames for n in provided):
        _fail("projection bodies are repeated, private or without a measured frame")

    def deepest(name, active):
        if name in active:
            _fail("recursive projection call chain: " + " -> ".join(active + (name,)))
        if name not in locals_ and name not in provided:
            doubled.add(name)
            return 0
        below = max((deepest(callee, active + (name,)) for callee in calls[name]), default=0)
        if name in locals_ and name not in order:
            order.append(name)
        return frames[name] + below

    (entry,) = [n for n, base in locals_.items() if base == ROLE]
    return deepest(entry, ()), order, sorted(doubled)


def _route_note(row):
    """Externals comment. The component boundary names its separate qualification, never graph execution here."""
    if row["route"] != COMPONENT_ROUTE:
        return row["route"]
    return (f"{COMPONENT_ROUTE} ({COMPONENT_BOUNDARIES[row['name']]['route']}): double records graph entry effects "
            "only; graph executes in its separate actual21 fixture")


def _write(path, data):
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_bytes(data)
    os.replace(temporary, path)


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract the actual DE498 model operation fixture.")
    for key in KEYS:
        parser.add_argument(f"--{key}-sha256", required=True)
    for key in KEYS:
        parser.add_argument(key, type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--receipt", type=Path)
    parser.add_argument("--receipt-sha256")
    parser.add_argument("--projection-bodies")
    args = parser.parse_args()
    if (args.receipt is None) != (args.receipt_sha256 is None) or (args.projection_bodies and args.receipt is None):
        raise SystemExit("--receipt and --receipt-sha256 go together; --projection-bodies needs both")
    digests = {key: getattr(args, f"{key}_sha256") for key in KEYS}
    if args.receipt is not None:
        digests["receipt"] = args.receipt_sha256
    for key, digest in digests.items():
        if not _DIGEST.fullmatch(digest):
            raise SystemExit(f"--{key}-sha256 requires a lowercase 64-digit hex digest")

    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for stale in OUTPUTS + PROJECTION_OUTPUTS:
        (output / stale).unlink(missing_ok=True)
    data = {key: getattr(args, key).read_bytes() for key in KEYS}
    for key in KEYS:
        _pin(getattr(args, key).name, data[key], digests[key])
    receipt = None
    if args.receipt is not None:
        receipt = args.receipt.read_bytes()
        _pin(args.receipt.name, receipt, digests["receipt"])
    library, library_sha256 = _library()
    bindings = json.loads(data["bindings"].decode("utf-8"))
    image = data["image"]
    names, functions, externals, ranges, original = _validate(bindings, digests, image)
    history, owned, elf = functions, None, _symbols(data["elf"])
    if receipt is not None:
        owned = _owned(json.loads(receipt.decode("utf-8")), digests)
        names, functions = _current(history, owned, bindings["image"]["origin"],
                                    {n: _linked_bytes(elf, n, history[n]["section"]) for n in PUBLIC if n != DE498})
    names, functions = _place(elf, bindings, names, functions, ranges,
                              bindings["image"]["origin"], bindings["image"]["origin"] + len(image))

    source = data["source"].decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")
    definitions = collections.Counter(_DEFINITION.findall(source))
    if owned is not None and (set(names) != set(PUBLIC) | set(owned["locals"])
                              or any(functions[n]["address"] != a for n, a in owned["addresses"].items())):
        _fail("linked model helpers are not at the receipt's names and addresses")
    for base in bindings["private_functions"]:
        emitted = {n: c for n, c in definitions.items() if re.fullmatch(re.escape(base) + r"_[0-9A-F]{8}", n)}
        if emitted != {bindings["private_functions"][base]: 1}:
            _fail(f"boot.c emitted {base} definitions {emitted} are not exactly the one current-ELF name")
    bodies = {name: library.extract(source, name, allowed=names) for name in names}
    frames, calls, hashes = {}, {}, {}
    for name, body in bodies.items():
        f = functions[name]
        accepted = (_sha(body.encode("utf-8")), _sha(body.rstrip("\n").encode("utf-8")))
        # Historical authored body identity is provenance (settled P2c current-source authority); frame, calls,
        # callbacks and stack below stay live.
        f["body_equal"] = f["body_sha256"] in accepted
        hashes[name] = accepted[0]
        frames[name] = _frame(name, body)
        if owned is not None and name in PUBLIC and name != DE498 and name not in PALETTE:
            f["frame_bytes"] = frames[name]  # maintained public helper: no producer frame record; current body's frame
        if frames[name] != f["frame_bytes"]:
            _fail(f"{name}: frame {frames[name]} differs from bound {f['frame_bytes']}")
        calls[name] = _calls(name, body, f["indirect_count"])
        model_owned = owned is not None and (name == DE498 or name not in PUBLIC)
        if not model_owned and collections.Counter(calls[name]) != collections.Counter(f["direct_calls"]):
            _fail(f"{name}: direct calls differ from the bound edges")
    if owned is not None:
        _model_calls(history, owned, calls)
    strays = {c for callees in calls.values() for c in callees} - set(frames) - {row["name"] for row in externals}
    if strays:
        _fail(f"callees without a body and frame, outside the bound services: {sorted(strays)}")
    single, chain = _stack_bound(frames, calls)
    if chain[0] != DE498 or (owned is None and (single != bindings["stack_bound_direct_only"]
                                                or list(chain) != bindings["deepest_direct_chain"])):
        _fail(f"measured single chain {single} {chain} differs from the bound chain")
    nested = single + frames[DE498]
    if nested >= GUARD_BYTES:
        _fail("controlled nested bound exceeds the fixture guard")

    image_text = (output / "model_fixture.bin").as_posix()
    if not image_text.isascii() or not image_text.isprintable():
        _fail("fixture image path must be printable ASCII")
    origin = (f"// Generated by tests/extract_model_operation.py from boot.c {digests['source']},\n"
              f"// boot.bin {digests['image']}, ELF {digests['elf']} and bindings {digests['bindings']}; do not edit.\n")
    private = bindings["private_functions"]
    lines = ["#pragma once", origin.rstrip("\n"),
             f"// Single deepest direct chain: {' -> '.join(chain)} ({single} bytes); one controlled nested DE498 adds {frames[DE498]}.",
             "// func_800DE2A4 is a component boundary (separately_tested_graph_component). This fixture records graph",
             "// entry effects through its double only; the graph implementation executes in its separate actual21 fixture.",
             f"#define MODEL_FIXTURE_IMAGE_ORIGIN 0x{bindings['image']['origin']:08X}u",
             f"#define MODEL_FIXTURE_IMAGE_BYTES {len(image)}u",
             f"#define MODEL_FIXTURE_IMAGE_PATH {json.dumps(image_text)}",
             f"#define MODEL_FIXTURE_STACK_BYTES {nested}u",
             f"#define MODEL_FIXTURE_SINGLE_STACK_BYTES {single}u",
             f"#define MODEL_FIXTURE_DE498_FRAME_BYTES {frames[DE498]}u"]
    for key in STATES:
        lines.append(f"#define MODEL_FIXTURE_{key.upper()} 0x{ranges[key]['address']:08X}u")
        lines.append(f"#define MODEL_FIXTURE_{key.upper()}_BYTES {ranges[key]['bytes']}u")
    for key in ("ACTOR_PALETTE", "PRE_BACKGROUND", "BRIDGE_REQUIRED_STOP", "HAND862"):
        lines.append(f"#define MODEL_FIXTURE_{key} {PROFILE['TOOIE_' + key]}")
    for base in private:
        lines.append(f"#define MODEL_FIXTURE_{base.upper().removeprefix('TOOIE_')} {private[base]}")
    for name, value in sorted(original.items()):
        lines.append(f"#define MODEL_FIXTURE_ORIGINAL_{name} 0x{value:08X}u")
    fixture = origin + "\n".join(bodies[name] for name in names)
    declarations = origin + "".join(SIGNATURE.format(name) + ";\n" for name in names)
    externs = origin + "".join(f'extern "C" void {row["name"]}(uint8_t* rdram, recomp_context* ctx); // {_route_note(row)}\n'
                               for row in sorted(externals, key=lambda row: row["name"]))
    projection = None
    if args.projection_bodies:
        projection = _projection(owned, frames, calls, args.projection_bodies.split(","))
    manifest = {
        "schema": 1, "status": "EXTRACTED_FIXTURE_INPUT_NOT_OPERATION_PASS",
        "pins": {**{f"{key}_sha256": value for key, value in digests.items()}, "library_sha256": library_sha256, **MODEL_PINS},
        "image": bindings["image"],
        "functions": {name: {"elf_symbol": functions[name]["elf_symbol"], "address": functions[name]["address"],
                             "bytes": functions[name]["bytes"], "frame_bytes": frames[name], "direct_calls": calls[name],
                             "indirect_count": functions[name]["indirect_count"], "body_sha256": hashes[name],
                             "bound_name": functions[name]["bound_name"],
                             "bound_address": functions[name]["bound_address"],
                             "bound_body_sha256": functions[name]["body_sha256"],
                             "body_equal": functions[name]["body_equal"]}
                      for name in names},
        "external_services": externals, "callbacks": CALLBACKS if owned is None
                 else dict(CALLBACKS, object_offsets=owned["facts"][DE498]["indirect_call_sites"]),
        "component_boundaries": COMPONENT_BOUNDARIES,
        "scope": {"model_functions": len(names), "graph_executed": False, "limit": SCOPE_LIMIT},
        "stack": {"single_bytes": single, "single_chain": list(chain), "nested_bytes": nested,
                  "nested_chain": [DE498] + list(chain),
                  "limit": "Direct authored closure plus one test-scripted nested DE498; callbacks are host doubles."},
        "state_ranges": ranges, "original_data": {name: f"0x{value:08x}" for name, value in sorted(original.items())},
    }
    if projection is not None:
        manifest["projection"] = {"stack_bytes": projection[0], "bodies": projection[1], "doubled": projection[2]}
    _write(output / "model_fixture.inc", fixture.encode("utf-8"))
    _write(output / "model_fixture_declarations.inc", declarations.encode("utf-8"))
    _write(output / "model_fixture_externals.inc", externs.encode("utf-8"))
    _write(output / "model_fixture_layout.h", ("\n".join(lines) + "\n").encode("utf-8"))
    _write(output / "model_fixture.bin", image)
    if projection is not None:
        deepest, order, doubled = projection
        text = (origin + "".join(SIGNATURE.format(n) + ";\n" for n in order)
                + "".join(f"using ::{n};  // host double of the consumer, no guest frame\n" for n in doubled)
                + "\n".join(bodies[n] for n in order))
        _write(output / "model_projection.inc", text.encode("utf-8"))
        _write(output / "model_projection_layout.h",
               f"#pragma once\n{origin}#define MODEL_PROJECTION_STACK_BYTES {deepest}u\n".encode("utf-8"))
    _write(output / "model_fixture_manifest.json", (json.dumps(manifest, indent=2, sort_keys=True) + "\n").encode("utf-8"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
