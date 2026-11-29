#!/usr/bin/env python3
"""Prepare the baseline music gain operation fixture; never compile, link, run or learn a pin.

This is a custody, state and frame check around an independently admitted selected composition:
boot.c, boot.elf, boot.bin and its final receipt.json. CMake supplies the three same-run selected SHA256 values and the
selected ensure's recorded receipt.json SHA256; the camera-image-receipt/2 semantic identity is recorded only.
They are compared before any extraction or product. Nothing here derives, learns or repairs a pin.
The canonical original body pins, original ELF pin and original frames remain the independent reviewed values. Candidate
frames are measured from the selected ELF in the supported o32 form and must equal the receipt; the historical candidate
frames are recorded provenance (candidate_frames_equal_recorded), never a gate.
Products go only to a dedicated disposable baseline/fixtures/music-gain-operation directory.
Original and generated bodies never leave that private build output.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import io
import json
import re
import sys
import types

from elftools.elf.elffile import ELFFile

sys.dont_write_bytecode = True

BODIES = ("func_80025ED0", "func_800123BC")
# Historical reviewed canonical original body pins.
BASE_PINS = {
    "func_80025ED0": "58dca29b1b58b0526bc7bf9b5099387c5b39734f896b40c4c8909da610292157",
    "func_800123BC": "c84f4d3b4322a4a528d4ecbc9b2806952f24702fcf39371e73905748e40f2fc7",
}
ORIGINAL_ELF_SHA256 = "331fe74764f14ef480688da128bb0c75ee388c416e6af7de38beff7defb8373f"
ORIGINAL_FRAMES = {"func_80025ED0": 40, "func_800123BC": 24}
CANDIDATE_FRAMES_RECORDED = {"func_80025ED0": 56, "func_800123BC": 48}  # provenance only

# Current selected guest owner (F15 consolidation). Read here, never edited. Its current digest is joined to the
# same-run receipt (bind_owner_input); there is no historical source pin.
OWNER_SOURCE = "patches/music_gain.c"
EXTRACTOR_NAME = "extract_heap_realloc.py"
IDENTITY_HELPER_NAME = "operation_receipt_identity.py"

DATA_IMPORT = "D_80079FA0"
RECORD_BASE = 0x80079FA0
PLAYER_COUNT = 6
RECORD_BYTES = 0x274
NATIVE_GETTER = "tooie_baseline_music_volume"
NATIVE_GETTER_ADDRESS = 0x8F000040
FUNCTION_IMPORTS = frozenset(("func_80026500", "func_800A7D84", "func_800A7840", "func_800A5D1C",
                              NATIVE_GETTER))
STATE_SYMBOL = "tooie_music_state"
STATE_SECTION = ".tooie_music_state"
# Six s16 last_req (+0), u32 valid (+12), u32 last_percent (+16): the fields the bodies access. The measured symbol
# may be larger; its initializer is the current object/ELF/image bytes, not a separately approved value.
STATE_FIELD_BYTES = 20
OBJECT_SECTIONS = frozenset((".recomp_patch", STATE_SECTION, ".reginfo", ".MIPS.abiflags"))
SHF_ALLOC = 0x2

# Direct calls each selected body is accounted to make. Another same-image subject or helper,
# recursion or a dynamic call is rejected rather than given an invented double.
CANDIDATE_CALLS = {
    "func_80025ED0": frozenset((NATIVE_GETTER, "func_80026500")),
    "func_800123BC": frozenset((NATIVE_GETTER, "func_80026500", "func_800A7D84", "func_800A7840",
                                "func_800A5D1C")),
}
DIRECT_CALL = re.compile(r"\b([A-Za-z_]\w*)\(rdram, ctx\);")
# Runtime services and section relocation setup that the standalone fixture deliberately lacks.
UNSUPPORTED = re.compile(r"\b(LOOKUP_FUNC|get_function|RELOC_HI16|RELOC_LO16|section_addresses|switch_error|"
                         r"do_break|recomp_syscall_handler|cop0_status_read|cop0_status_write|pause_self)\b")

# Fixture memory: 16 MiB KSEG0 RDRAM, image at the owner/link recipe origin, stack near the top.
IMAGE_ORIGIN = 0x80801000
FIXTURE_RAM_BASE = 0x80000000
FIXTURE_RAM_END = FIXTURE_RAM_BASE + 16 * 1024 * 1024
FIXTURE_STACK = 0x80FF0000
CALLER_HOME_BYTES = 16

OUTPUT_NAME = "music-gain-operation"
ORIGINAL_INC = "music_original.inc"
CANDIDATE_INC = "music_candidate.inc"
FACTS_HEADER = "music_fixture_facts.h"
CUSTODY = "music_fixture_custody.json"
PRODUCTS = (ORIGINAL_INC, CANDIDATE_INC, FACTS_HEADER, CUSTODY)


def require(value, message):
    if not value:
        raise RuntimeError(message)


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    return sha256_bytes(Path(path).read_bytes())


def identity(path, digest):
    return {"path": str(path), "sha256": digest}


def lowercase_digest(text):
    if not re.fullmatch(r"[0-9a-f]{64}", text):
        raise argparse.ArgumentTypeError("expected a lowercase 64-digit SHA256")
    return text


def parse_arguments():
    parser = argparse.ArgumentParser(description="Prepare the baseline music gain operation fixture.")
    parser.add_argument("--root", type=Path, required=True, help="selected maintained root")
    parser.add_argument("--candidate", type=Path, required=True, help="selected boot.c")
    parser.add_argument("--elf", type=Path, required=True, help="selected boot.elf")
    parser.add_argument("--image", type=Path, required=True, help="selected boot.bin")
    parser.add_argument("--receipt", type=Path, required=True, help="final coherent selected receipt.json")
    parser.add_argument("--original-elf", type=Path, required=True, help="original named-symbol ELF")
    parser.add_argument("--originals", type=Path, required=True, help="protected baseline/raw directory")
    parser.add_argument("--output", type=Path, required=True, help="baseline/fixtures/music-gain-operation")
    for flag in ("--source-sha256", "--elf-sha256", "--image-sha256"):
        parser.add_argument(flag, type=lowercase_digest, required=True,
                            help="root-supplied current SHA256; never learned from the input")
    receipt = parser.add_mutually_exclusive_group(required=True)
    receipt.add_argument("--receipt-sha256", type=lowercase_digest,
                         help="same-run selected-ensure SHA256 of receipt.json (manifest products)")
    receipt.add_argument("--receipt-identity", type=lowercase_digest,
                         help="legacy (no selected ensure): root-bound camera-image-receipt/2 semantic identity")
    return parser.parse_args()


def overlaps(first, second):
    """True when the two paths are equal or one contains the other."""
    return first == second or first in second.parents or second in first.parents


def check_output_location(output, root, protected_directories, input_files):
    # Private build boundary: the resolved output must lie strictly inside the existing resolved
    # ROOT/build tree. Path containment, not a string prefix, rejects src/include/deps, lookalike
    # build siblings, traversal and links resolving outside build, before any cleanup or write.
    build_spelling = root / "build"
    require(build_spelling.is_dir(), "selected root has no existing build directory: " + str(build_spelling))
    build = build_spelling.resolve(strict=True)
    require(build in output.parents, "fixture output must be strictly inside the selected root build tree: " + str(output))
    require(output.name == OUTPUT_NAME and output.parent.name == "fixtures" and
            output.parent.parent.name == "baseline",
            "dedicated baseline/fixtures/music-gain-operation output required")
    require(output != root and output not in root.parents, "fixture output must not contain the selected root")
    for directory in protected_directories:
        require(not overlaps(output, directory.resolve()),
                "fixture output overlaps a source/raw/composition directory: " + str(directory))
    for path in input_files:
        require(output not in path.parents, "fixture output must not contain an input: " + str(path))
    if output.exists():
        require(output.is_dir(), "fixture output must be a directory")


def remove_own_products(output):
    """Remove only this preparer's four products; unrelated markers and directories stay."""
    if not output.exists():
        return
    for name in PRODUCTS:
        product = output / name
        if product.is_symlink() or product.is_file():
            product.unlink()
        else:
            require(not product.exists(), "refusing to remove a non-file product path: " + str(product))


def load_extractor(path):
    """Import the maintained canonical extractor; its default allowlist is never widened."""
    spec = importlib.util.spec_from_file_location("music_canonical_extractor", path)
    require(spec is not None and spec.loader is not None, "cannot load the maintained canonical extractor")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    require(callable(getattr(module, "extract", None)), "maintained canonical extractor has no extract()")
    return module


def load_identity_helper(data):
    """Execute exactly the read bytes of the shared read-only receipt identity owner (stdlib only)."""
    module = types.ModuleType("music_operation_receipt_identity")
    module.__file__ = IDENTITY_HELPER_NAME
    exec(compile(data, IDENTITY_HELPER_NAME, "exec"), module.__dict__)
    require(callable(getattr(module, "identity", None)) and
            getattr(module, "KIND_IMAGE_V2", None) == "camera-image-receipt/2",
            "tests/operation_receipt_identity.py is not the camera-image-receipt/2 identity owner")
    return module


def comparable_path(text):
    """Explicit Windows or WSL drive spelling of one recorded path; other paths compare exactly."""
    spelled = str(text).replace("\\", "/")
    wsl = re.fullmatch(r"/mnt/([A-Za-z])/(.*)", spelled)
    if wsl:
        spelled = wsl[1] + ":/" + wsl[2]
    if re.fullmatch(r"[A-Za-z]:/.*", spelled):
        return spelled.casefold()
    return spelled


def bind_owner_input(inputs, owner, owner_sha256):
    """The receipt's music object must name the current patches/music_gain.c with its digest."""
    require(isinstance(inputs, dict), "receipt objects.music_gain.inputs must be an object")
    recorded = [(path, digest) for path, digest in inputs.items()
                if re.search(r"(^|/)patches/music_gain\.c$", comparable_path(path))]
    require(len(recorded) == 1, "receipt music object must record exactly one patches/music_gain.c input")
    path, digest = recorded[0]
    require(comparable_path(path) == comparable_path(owner),
            "receipt music source input is not the current selected owner path")
    require(digest == owner_sha256, "receipt music source input digest differs from the current owner")


def authenticate_receipt(receipt, output_digests, image_length, owner, owner_sha256):
    """Authenticate the final selected receipt schema; return its state address, extent and object initializer."""
    require(isinstance(receipt, dict), "receipt must be a JSON object")
    outputs = receipt.get("outputs")
    require(isinstance(outputs, dict), "receipt outputs must be an object")
    for name, digest in output_digests.items():
        require(outputs.get(name) == digest, "receipt outputs do not authenticate the supplied " + name)
    recorded_length = receipt.get("image_bytes")
    require(type(recorded_length) is int and recorded_length == image_length,
            "receipt image_bytes differs from boot.bin")

    music = receipt.get("music_gain")
    require(isinstance(music, dict) and set(music) == {"state", "state_bytes", "bodies", "native_import"},
            "receipt music_gain must record exactly state, state_bytes, bodies and native_import")
    require(music["bodies"] == list(BODIES), "receipt music_gain bodies must be the two ordered replacements")
    require(type(music["state_bytes"]) is int and music["state_bytes"] >= STATE_FIELD_BYTES,
            "receipt music_gain state_bytes must cover last_req[6], valid and last_percent")
    require(music["native_import"] == NATIVE_GETTER_ADDRESS, "receipt music_gain native_import must be 0x8F000040")
    require(type(music["state"]) is int, "receipt music_gain state address")

    objects = receipt.get("objects")
    record = objects.get("music_gain") if isinstance(objects, dict) else None
    require(isinstance(record, dict), "receipt objects.music_gain must be an object")
    require(record.get("definitions") == list(BODIES), "music object definitions")
    imports = record.get("imports")
    names = list(imports) if isinstance(imports, (list, dict)) else []
    require(len(names) == len(set(names)) and set(names) == FUNCTION_IMPORTS | {DATA_IMPORT},
            "music object imports must be the five function imports plus D_80079FA0")
    frames = record.get("frames")
    require(isinstance(frames, dict) and set(frames) == set(BODIES)
            and all(type(v) is int and v > 0 and v % 8 == 0 for v in frames.values()),
            "music object frames must be one positive 8-aligned frame per body")
    sections = record.get("allocated_sections")
    require(isinstance(sections, dict) and set(sections) == OBJECT_SECTIONS, "music object allocated sections")
    require(sections[STATE_SECTION] == {"type": "SHT_PROGBITS", "bytes": music["state_bytes"], "alignment": 4},
            "music object state section metadata")
    section_bytes = record.get("section_bytes")
    initializer = section_bytes.get(STATE_SECTION) if isinstance(section_bytes, dict) else None
    require(isinstance(initializer, str) and len(bytes.fromhex(initializer)) == music["state_bytes"],
            "music object state initializer extent")

    relocations = record.get("relocations")
    require(isinstance(relocations, list), "music object relocations")
    targets = FUNCTION_IMPORTS | {DATA_IMPORT, STATE_SYMBOL}
    for row in relocations:
        require(isinstance(row, dict), "music object relocation row")
        if row.get("section") == ".pdr":
            continue
        target = row.get("target")
        require(row.get("section") == ".recomp_patch" and (not target or target in targets),
                "music object relocation outside the accounted call/data identities")

    bind_owner_input(record.get("inputs"), owner, owner_sha256)
    return music["state"], music["state_bytes"], bytes.fromhex(initializer)


def unique_symbol(elf, name):
    table = elf.get_section_by_name(".symtab")
    require(table is not None, "ELF has no .symtab")
    found = [symbol for symbol in table.iter_symbols() if symbol.name == name]
    require(len(found) == 1, "missing/duplicate ELF symbol: " + name)
    return found[0]


def symbol_section(elf, symbol, name):
    index = symbol["st_shndx"]
    require(isinstance(index, int), "symbol has no ordinary section: " + name)
    return elf.get_section(index)


def measured_frame(elf, symbol, name):
    """Largest addiu sp, sp, -N inside the function's own extent."""
    section = symbol_section(elf, symbol, name)
    offset = symbol["st_value"] - section["sh_addr"]
    size = symbol["st_size"]
    require(offset >= 0 and size > 0 and size % 4 == 0, "function code extent: " + name)
    code = section.data()[offset:offset + size]
    require(len(code) == size, "function code extent: " + name)
    adjusts = []
    for index in range(0, size, 4):
        word = int.from_bytes(code[index:index + 4], "big")
        op = word >> 26
        if word >> 16 == 0x27BD:
            imm = word & 0xFFFF
            adjusts.append(imm - 0x10000 if imm & 0x8000 else imm)
            continue
        writes_sp = ((op == 0 and (word >> 11) & 31 == 29 and word & 63 not in (8, 9, 24, 25, 26, 27))
                     or (op in (8, 9, 10, 11, 12, 13, 14, 15, 32, 33, 34, 35, 36, 37, 38) and (word >> 16) & 31 == 29))
        # The canonical frame-pointer restore (move sp, s8 after move s8, sp) stays supported.
        if word in (0x03C0E821, 0x03C0E825):  # move sp, s8
            require(any(int.from_bytes(code[j:j + 4], "big") in (0x03A0F021, 0x03A0F025)  # move s8, sp
                        for j in range(0, index, 4)), "frame-pointer restore without capture in " + name)
            continue
        require(not writes_sp, "unsupported sp write in " + name + ": " + f"{word:08X}")
    if not adjusts:
        return 0
    # Supported o32 form: one 8-aligned sp prologue decrement and only matching +frame restores.
    frame = -adjusts[0]
    require(frame > 0 and frame % 8 == 0 and adjusts.count(-frame) == 1 and frame in adjusts[1:]
            and all(a in (-frame, frame) for a in adjusts), "unsupported sp frame form: " + name + " " + json.dumps(adjusts))
    return frame


def check_selected_elf(data):
    elf = ELFFile(io.BytesIO(data))
    require(elf.elfclass == 32 and not elf.little_endian and elf["e_machine"] == "EM_MIPS",
            "selected ELF must be MIPS32 big-endian")
    frames = {}
    for name in BODIES:
        symbol = unique_symbol(elf, name)
        require(symbol["st_info"]["type"] == "STT_FUNC" and symbol["st_value"] % 4 == 0,
                "selected body must be an aligned function symbol: " + name)
        require(symbol_section(elf, symbol, name).name == ".recomp_patch",
                "selected body outside .recomp_patch: " + name)
        frames[name] = measured_frame(elf, symbol, name)
    require(all(v > 0 for v in frames.values()), "selected music bodies must have a frame: " + json.dumps(frames))

    getter = unique_symbol(elf, NATIVE_GETTER)
    require(getter["st_shndx"] == "SHN_ABS" and getter["st_value"] == NATIVE_GETTER_ADDRESS,
            "native getter must be SHN_ABS 0x8F000040")

    state = unique_symbol(elf, STATE_SYMBOL)
    state_bytes = state["st_size"]
    require(state["st_info"]["type"] == "STT_OBJECT" and state_bytes >= STATE_FIELD_BYTES,
            "owned state must be an object covering last_req[6], valid and last_percent")
    section = symbol_section(elf, state, STATE_SYMBOL)
    require(section.name == STATE_SECTION and section["sh_type"] == "SHT_PROGBITS" and
            section["sh_flags"] & SHF_ALLOC and section["sh_size"] == state_bytes,
            "owned state must be the initialized allocated .tooie_music_state it alone fills")
    require(state["st_value"] == section["sh_addr"] and state["st_value"] % 4 == 0,
            "owned state must start its word-aligned section")
    return {"state": state["st_value"], "state_bytes": state_bytes, "initializer": section.data(), "frames": frames}


def check_original_elf(data):
    elf = ELFFile(io.BytesIO(data))
    records = unique_symbol(elf, DATA_IMPORT)
    section = symbol_section(elf, records, DATA_IMPORT)
    require(records["st_value"] == RECORD_BASE and records["st_size"] == 0 and
            records["st_info"]["bind"] == "STB_GLOBAL" and records["st_info"]["type"] == "STT_NOTYPE" and
            section.name == ".core1_bss" and section["sh_type"] == "SHT_NOBITS",
            "original D_80079FA0 must be GLOBAL/NOTYPE size 0 in .core1_bss NOBITS")
    frames = {name: measured_frame(elf, unique_symbol(elf, name), name) for name in BODIES}
    require(frames == ORIGINAL_FRAMES, "original frame witness drift: " + json.dumps(frames))
    return frames


def fnv1a64(data):
    """Cheap content checksum the standalone runner recomputes for the image it loads."""
    value = 0xCBF29CE484222325
    for byte in data:
        value ^= byte
        value = (value * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return value


def check_image_layout(image_bytes, state, state_bytes, initializer, max_frame):
    """Image, state, guest frame/home and synthetic records must fit 16 MiB and stay disjoint."""
    length = len(image_bytes)
    image_end = IMAGE_ORIGIN + length
    stack_low = FIXTURE_STACK - max_frame
    record_end = RECORD_BASE + PLAYER_COUNT * RECORD_BYTES
    require(length > 0 and FIXTURE_RAM_BASE <= IMAGE_ORIGIN and image_end <= FIXTURE_RAM_END,
            "pinned image must fit the fixture 16 MiB RDRAM")
    require(IMAGE_ORIGIN <= state and state + state_bytes <= image_end,
            "owned state must lie inside the pinned image")
    offset = state - IMAGE_ORIGIN
    require(image_bytes[offset:offset + state_bytes] == initializer,
            "pinned image state bytes differ from the ELF initializer")
    require(image_end <= stack_low and FIXTURE_STACK + CALLER_HOME_BYTES <= FIXTURE_RAM_END,
            "pinned image must be disjoint from the guest frame and caller home")
    require(FIXTURE_RAM_BASE <= RECORD_BASE and record_end <= IMAGE_ORIGIN,
            "synthetic record storage must be disjoint from the pinned image")
    return fnv1a64(image_bytes)


def decoded(data):
    """Universal-newline UTF-8 text, as the maintained extractor reads sources."""
    return data.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")


def require_supported(label, name, body):
    unsupported = sorted(set(UNSUPPORTED.findall(body)))
    require(not unsupported, f"{label} {name} uses fixture-unsupported runtime services {unsupported}")


def collect_originals(originals, extractor):
    """Unique canonical original bodies, verified against the historical body pins."""
    located = {name: [] for name in BODIES}
    for path in sorted(originals.glob("funcs_*.c")):
        data = path.read_bytes()
        text = decoded(data)
        for name in BODIES:
            count = len(re.findall(r"^RECOMP_FUNC void " + name + r"\(", text, re.M))
            located[name].extend([(path, data, text)] * count)
    bodies = []
    custody = {}
    for name in BODIES:
        require(len(located[name]) == 1, "missing/duplicate original body: " + name)
        path, data, text = located[name][0]
        body = extractor.extract(text, name, allowed=BODIES)
        digest = sha256_bytes(body.encode("utf-8"))
        require(digest == BASE_PINS[name], "frozen original body drift: " + name)
        require_supported("original", name, body)
        bodies.append(body)
        custody[name] = {"source": str(path), "source_sha256": sha256_bytes(data), "body_sha256": digest}
    return bodies, custody


_R29_WRITE = re.compile(r"ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)")
_R29_ADJUST = re.compile(r"(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$")
_FP_CAPTURE = re.compile(r"(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$")
_FP_RESTORE = re.compile(r"(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$")


def translated_frame(name, body):
    """The translated body's r29 frame under the player/graph extractors' rule: every r29 assignment is one 8-aligned
    decrement with only matching restores, or the canonical frame pointer; any other r29 write refuses."""
    adjusts = [(-1 if sign else 1) * int(digits, 16) for sign, digits in _R29_ADJUST.findall(body)]
    restores, captures = len(_FP_RESTORE.findall(body)), len(_FP_CAPTURE.findall(body))
    require(len(_R29_WRITE.findall(body)) == len(adjusts) + restores, "unsupported translated r29 write in " + name)
    if not adjusts:
        require(not restores and not captures, "frame pointer without a frame in " + name)
        return 0
    require(captures <= 1 and (captures or not restores), "unsupported frame pointer form in " + name)
    frame = -adjusts[0]
    require(frame > 0 and frame % 8 == 0 and adjusts.count(-frame) == 1 and frame in adjusts[1:]
            and all(a in (-frame, frame) for a in adjusts), "unsupported translated r29 frame form in " + name)
    return frame


def extract_candidates(candidate_bytes, extractor, object_frames):
    """The two selected bodies from the pinned boot.c with their exact accounted direct calls; each body's strict
    translated frame must equal its object frame measured from the selected ELF (same run)."""
    text = decoded(candidate_bytes)
    require(not re.search(r"^RECOMP_FUNC void " + NATIVE_GETTER + r"\(", text, re.M),
            "native getter must not become a guest provider")
    bodies = []
    for name in BODIES:
        body = extractor.extract(text, name, allowed=BODIES)
        require_supported("selected", name, body)
        calls = set(DIRECT_CALL.findall(body))
        require(calls == CANDIDATE_CALLS[name],
                f"selected {name} direct calls {sorted(calls)} differ from the accounted boundary")
        require(translated_frame(name, body) == object_frames[name],
                f"selected {name} translated frame differs from its ELF frame {object_frames[name]}")
        bodies.append(body)
    return bodies


def c_string(text):
    require(all(32 <= ord(character) < 127 for character in text),
            "image path must be printable ASCII for the facts header")
    return text.replace("\\", "\\\\").replace('"', '\\"')


def facts_header(facts, image_path):
    lines = [
        "#pragma once",
        "// Prepared by tests/prepare_music_gain_fixture.py into a private disposable fixture output.",
        f"#define MUSIC_STATE_ADDRESS 0x{facts['state']:08X}u",
        f"#define MUSIC_STATE_BYTES {facts['state_bytes']}u",
        f"#define MUSIC_RECORD_BASE 0x{RECORD_BASE:08X}u",
        f"#define MUSIC_MAX_FRAME_BYTES {facts['max_frame']}u",
        f"#define MUSIC_IMAGE_ORIGIN 0x{IMAGE_ORIGIN:08X}u",
        f"#define MUSIC_IMAGE_BYTES {facts['image_bytes']}u",
        f"#define MUSIC_IMAGE_FNV1A64 0x{facts['image_fnv1a64']}ull",
        f"#define MUSIC_FIXTURE_STACK 0x{FIXTURE_STACK:08X}u",
        f'#define MUSIC_IMAGE_PATH "{c_string(str(image_path))}"',
    ]
    return "\n".join(lines) + "\n"


def write_products(output, texts, manifest):
    """Write the three fixture texts, then the custody manifest last; clean up on any failure."""
    output.mkdir(parents=True, exist_ok=True)
    try:
        digests = {}
        for name, text in texts.items():
            data = text.encode("utf-8")
            with (output / name).open("xb") as stream:
                stream.write(data)
            digests[name] = sha256_bytes(data)
        complete = dict(manifest, outputs=digests)
        with (output / CUSTODY).open("xb") as stream:
            stream.write((json.dumps(complete, indent=2) + "\n").encode("utf-8"))
    except BaseException:
        remove_own_products(output)
        raise
    return complete


def main():
    args = parse_arguments()
    root = args.root.resolve(strict=True)
    tests = (root / "tests").resolve(strict=True)
    preparer = Path(__file__).resolve(strict=True)
    require(preparer.parent == tests, "run the selected root's own tests/prepare_music_gain_fixture.py")
    extractor_path = (tests / EXTRACTOR_NAME).resolve(strict=True)
    require(extractor_path.parent == tests, "canonical extractor must be the maintained tests sibling")
    identity_path = (tests / IDENTITY_HELPER_NAME).resolve(strict=True)
    require(identity_path.parent == tests, "receipt identity owner must be the maintained tests sibling")
    owner = (root / OWNER_SOURCE).resolve(strict=True)

    candidate = args.candidate.resolve(strict=True)
    elf_path = args.elf.resolve(strict=True)
    image = args.image.resolve(strict=True)
    receipt_path = args.receipt.resolve(strict=True)
    original_elf = args.original_elf.resolve(strict=True)
    originals = args.originals.resolve(strict=True)
    output = args.output.resolve()

    composition = receipt_path.parent
    require(candidate.name == "boot.c" and elf_path.name == "boot.elf" and image.name == "boot.bin" and
            receipt_path.name == "receipt.json", "inputs must be boot.c, boot.elf, boot.bin and receipt.json")
    require(candidate.parent == composition and elf_path.parent == composition and image.parent == composition,
            "boot.c, boot.elf and boot.bin must be the receipt's own composition outputs")
    require(originals.is_dir() and originals.name == "raw" and originals.parent.name == "baseline",
            "protected baseline/raw originals required")
    input_files = (candidate, elf_path, image, receipt_path, original_elf, owner, extractor_path, preparer,
                   identity_path)
    require(all(path.is_file() for path in input_files), "every input must be a regular file")
    protected = (composition, originals, tests, owner.parent, root / "tools", root / "cmake", original_elf.parent)
    check_output_location(output, root, protected, input_files)

    # A failed run must not leave apparently current products: clear only the own finite set first.
    remove_own_products(output)

    # The four root-supplied current identities, checked before any extraction or product.
    candidate_bytes = candidate.read_bytes()
    elf_bytes = elf_path.read_bytes()
    image_bytes = image.read_bytes()
    receipt_bytes = receipt_path.read_bytes()
    identity_bytes = identity_path.read_bytes()
    pinned = (
        ("source", candidate, candidate_bytes, args.source_sha256),
        ("elf", elf_path, elf_bytes, args.elf_sha256),
        ("image", image, image_bytes, args.image_sha256),
    )
    for role, path, data, expected in pinned:
        actual = sha256_bytes(data)
        require(actual == expected, f"{role} identity {path.name} SHA256 {actual} differs from supplied {expected}")
    # receipt.json: its root-bound fixed-kind semantic identity, checked before any extraction or product. The full
    # envelope SHA256 is recorded below as provenance only; authenticate_receipt still checks its declared outputs.
    identity_owner = load_identity_helper(identity_bytes)
    receipt_sha256 = sha256_bytes(receipt_bytes)
    try:
        receipt_identity = identity_owner.identity(identity_owner.KIND_IMAGE_V2, receipt_bytes, "receipt.json")
    except ValueError as error:
        raise RuntimeError("receipt.json is not an admissible camera-image-receipt/2 envelope: " + str(error)) from error
    if args.receipt_sha256 is not None:
        require(receipt_sha256 == args.receipt_sha256,
                f"receipt.json SHA256 {receipt_sha256} differs from the same-run selected ensure record {args.receipt_sha256}")
    else:
        require(receipt_identity == args.receipt_identity,
                f"receipt.json semantic identity {receipt_identity} differs from the root-bound {args.receipt_identity}")

    owner_sha256 = sha256_file(owner)
    try:
        receipt = json.loads(receipt_bytes.decode("utf-8"))
    except ValueError as error:
        raise RuntimeError("receipt.json is not UTF-8 JSON: " + str(error)) from error
    output_digests = {"boot.c": args.source_sha256, "boot.elf": args.elf_sha256, "boot.bin": args.image_sha256}
    receipt_state, receipt_state_bytes, object_initializer = authenticate_receipt(
        receipt, output_digests, len(image_bytes), owner, owner_sha256)

    selected = check_selected_elf(elf_bytes)
    require(receipt["objects"]["music_gain"]["frames"] == selected["frames"],
            "receipt music_gain.frames differ from the frames measured in the selected ELF")
    require(selected["state"] == receipt_state, "receipt music_gain.state differs from the selected ELF state")
    require(selected["state_bytes"] == receipt_state_bytes and selected["initializer"] == object_initializer,
            "receipt/object music state extent or initializer differs from the selected ELF")
    original_elf_bytes = original_elf.read_bytes()
    require(sha256_bytes(original_elf_bytes) == ORIGINAL_ELF_SHA256, "original named-symbol ELF identity drift")
    original_frames = check_original_elf(original_elf_bytes)
    max_frame = max(*original_frames.values(), *selected["frames"].values())
    image_checksum = check_image_layout(image_bytes, selected["state"], selected["state_bytes"],
                                        selected["initializer"], max_frame)

    extractor_sha256 = sha256_file(extractor_path)
    extractor = load_extractor(extractor_path)
    original_bodies, original_custody = collect_originals(originals, extractor)
    candidate_bodies = extract_candidates(candidate_bytes, extractor, selected["frames"])

    facts = {
        "state": selected["state"],
        "state_bytes": selected["state_bytes"],
        "record_base": RECORD_BASE,
        "native_import": NATIVE_GETTER_ADDRESS,
        "image_origin": IMAGE_ORIGIN,
        "image_bytes": len(image_bytes),
        "image_fnv1a64": f"{image_checksum:016X}",
        "fixture_stack": FIXTURE_STACK,
        "original_frames": original_frames,
        "candidate_frames": selected["frames"],
        "candidate_frames_equal_recorded": selected["frames"] == CANDIDATE_FRAMES_RECORDED,
        "max_frame": max_frame,
        "profile": "FR0",
    }
    texts = {
        ORIGINAL_INC: "\n".join(original_bodies),
        CANDIDATE_INC: "\n".join(candidate_bodies),
        FACTS_HEADER: facts_header(facts, image),
    }
    manifest = {
        "scope": "PREPARED_NOT_COMPILED_OR_EXECUTED",
        "binding": "caller-supplied current digests checked; final pins, execution and CMake composition remain root-owned",
        "root": str(root),
        "inputs": {
            "source": identity(candidate, args.source_sha256),
            "elf": identity(elf_path, args.elf_sha256),
            "image": identity(image, args.image_sha256),
            "receipt": identity(receipt_path, receipt_sha256),
            "receipt_identity": {"kind": identity_owner.KIND_IMAGE_V2, "identity": receipt_identity},
            "identity_owner": identity(identity_path, sha256_bytes(identity_bytes)),
            "owner_source": identity(owner, owner_sha256),
            "original_elf": identity(original_elf, ORIGINAL_ELF_SHA256),
            "extractor": identity(extractor_path, extractor_sha256),
            "preparer": identity(preparer, sha256_file(preparer)),
        },
        "originals": {"directory": str(originals), "bodies": original_custody},
        "facts": facts,
    }
    manifest = write_products(output, texts, manifest)
    print(json.dumps({"scope": manifest["scope"], "facts": facts}))


if __name__ == "__main__":
    main()
