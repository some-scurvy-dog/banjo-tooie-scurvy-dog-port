#!/usr/bin/env python3
"""Extract the bounded authored-C transition operation fixture.

Copies only the named authored transition owners from the pinned selected boot.c (18 public bodies
plus the outlined locals the pinned camera receipt measured for them; no original game bodies) and
the pinned linked boot.bin. It also emits fixture_config.h. That header carries the guest stack bound
computed from the extracted bodies. The bound is the deepest chain of extracted direct calls, each
adding its own r29 frame. Every other direct callee must be an import the receipt measured.
Recursion, indirect calls and unexpected frame or call forms are rejected rather than guessed.

usage: extract_transition_operation.py --source-sha256 HEX --image-sha256 HEX --receipt-sha256 HEX
       BOOT_C BOOT_BIN RECEIPT_JSON OUTPUT_DIR
"""

import argparse
import hashlib
import importlib.util
import json
import os
import re
from pathlib import Path

# Reuse the canonical body extractor by path so interpreter isolation cannot rebind it.
_spec = importlib.util.spec_from_file_location(
    "extract_heap_realloc", Path(__file__).resolve().with_name("extract_heap_realloc.py"))
_extractor = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_extractor)

PUBLIC = (
    "gctransitionDll_entrypoint_0", "func_808000D8_gctransitionDll", "func_800C9214", "func_800C929C",
    "tooie_transition_submit_current", "tooie_transition_frame", "tooie_transition_invalidate",
    "tooie_transition_invalidate_all", "tooie_transition_config", "tooie_transition_free",
    "tooie_transition_reset", "tooie_transition_registered", "tooie_transition_drawn_frame",
    "tooie_transition_fresh", "tooie_transition_draw", "tooie_transition_emitted",
    "tooie_transition_submitted",
    "tooie_camera_main_admitted",
)
UNITS, ELIGIBILITY = ("transition_patches", "transition_state"), "camera_state"
SIGNATURE = "RECOMP_FUNC void {}(uint8_t* rdram, recomp_context* ctx)"
FIXTURE, DECLARATIONS, IMAGE, CONFIG = (
    "transition_fixture.inc", "transition_fixture_declarations.inc", "transition_fixture.bin", "fixture_config.h")

_DIGEST = re.compile(r"[0-9a-f]{64}")
_R29_WRITE = re.compile(r"ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)")
_R29_ADJUST = re.compile(r"(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$")
# Retained frame pointer: r30 captures the adjusted r29 once; epilogues restore r29 from it.
_FP_CAPTURE = re.compile(r"(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$")
_FP_RESTORE = re.compile(r"(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$")
_CALL_SITE = re.compile(r"\(rdram, ctx\)")
_DIRECT_CALL = re.compile(r"(?m)^[ \t]*([A-Za-z_]\w*)\(rdram, ctx\);[ \t]*(?://.*)?$")


def _pin(label: str, data: bytes, expected: str) -> None:
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        raise RuntimeError(f"{label} SHA256 {actual} differs from configure-time pin {expected}; reconfigure")


def _local(source: str, prefix: str) -> str:
    """Return the one outlined local carrying prefix; any other identifier with it is rejected."""
    names = sorted(set(re.findall(r"\b" + re.escape(prefix) + r"\w*", source)))
    if len(names) != 1 or not re.fullmatch(re.escape(prefix) + r"[0-9A-F]{8}", names[0]):
        raise RuntimeError(f"expected exactly one {prefix}<8 uppercase hex ROM> local, found {names}")
    return names[0]


def _owned(receipt: dict, source_sha256: str, image_sha256: str) -> tuple:
    """(locals, imports, frames) of the transition owner, measured by the producer of this boot.c/boot.bin.

    locals maps each generated local name to its source name; imports are the two objects' undefined
    symbols; frames maps each object symbol to the set of frame sizes measured for it.
    """
    outputs, transition, objects = receipt["outputs"], receipt["transition"], receipt["objects"]
    if outputs["boot.c"] != source_sha256 or outputs["boot.bin"] != image_sha256:
        raise RuntimeError("the camera receipt does not record this boot.c and boot.bin; reconfigure")
    locals_ = transition["helpers"]["local_names"]
    public = [n for unit in UNITS for n in objects[unit]["definitions"]] + transition["eligibility"]["names"]
    if sorted(public) != sorted(PUBLIC):
        raise RuntimeError("the camera receipt's transition publics are not the fixture's public names")
    if sorted(locals_.values()) != sorted(n for unit in UNITS for n in objects[unit]["private"]):
        raise RuntimeError("the camera receipt's linked transition locals are not its objects' private helpers")
    frames = {}
    for unit in UNITS + (ELIGIBILITY,):
        for symbol, size in objects[unit]["frames"].items():
            frames.setdefault(symbol, set()).add(size)
    return locals_, {n for unit in UNITS for n in objects[unit]["imports"]}, frames


def _frame(name: str, body: str) -> int:
    """One negative r29 prologue adjustment and matching restores, or no r29 writes at all.

    The canonical retained-frame-pointer form is also accepted: r30 captures the adjusted r29
    once, and epilogues copy r30 back into r29 before the positive restore. That copy returns
    to the already-counted frame, so it adds no frame size. Any other r29 write is rejected.
    """
    adjusts = _R29_ADJUST.findall(body)
    restores = len(_FP_RESTORE.findall(body))
    captures = len(_FP_CAPTURE.findall(body))
    if len(_R29_WRITE.findall(body)) != len(adjusts) + restores:
        raise RuntimeError(f"{name}: unexpected r29 write form")
    if not adjusts:
        if restores or captures:
            raise RuntimeError(f"{name}: frame pointer form without an r29 frame")
        return 0
    if captures > 1 or (restores and not captures):
        raise RuntimeError(f"{name}: unexpected frame pointer form ({captures} captures, {restores} restores)")
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    frame = -sizes[0]
    if (frame <= 0 or frame % 8 or sizes.count(-frame) != 1 or frame not in sizes[1:]
            or any(size not in (-frame, frame) for size in sizes)):
        raise RuntimeError(f"{name}: unexpected r29 frame form {sizes}")
    return frame


def _calls(name: str, body: str) -> list:
    if "LOOKUP_FUNC" in body:
        raise RuntimeError(f"{name}: indirect call cannot be bounded")
    direct = _DIRECT_CALL.findall(body)
    if len(direct) != len(_CALL_SITE.findall(body)):
        raise RuntimeError(f"{name}: unexpected call form")
    return direct


def _stack_bound(frames: dict, calls: dict):
    """Deepest extracted direct-call chain as (bytes, chain); calls to non-extracted doubles add none."""
    memo = {}

    def deepest(name, active):
        if name in active:
            raise RuntimeError("recursive transition call chain: " + " -> ".join(active + (name,)))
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


def _write(path: Path, data: bytes) -> None:
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_bytes(data)
    os.replace(temporary, path)


def main() -> int:
    parser = argparse.ArgumentParser(description="Extract the authored-C transition operation fixture.")
    parser.add_argument("--source-sha256", required=True)
    parser.add_argument("--image-sha256", required=True)
    parser.add_argument("--receipt-sha256", required=True)
    parser.add_argument("source", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("receipt", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    for flag, digest in (("--source-sha256", args.source_sha256), ("--image-sha256", args.image_sha256),
                         ("--receipt-sha256", args.receipt_sha256)):
        if not _DIGEST.fullmatch(digest):
            raise SystemExit(f"{flag} requires a lowercase 64-digit hex digest")

    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for stale in (FIXTURE, DECLARATIONS, IMAGE, CONFIG):
        (output / stale).unlink(missing_ok=True)

    source_bytes = args.source.read_bytes()
    image_bytes = args.image.read_bytes()
    receipt_bytes = args.receipt.read_bytes()
    _pin(args.source.name, source_bytes, args.source_sha256)
    _pin(args.image.name, image_bytes, args.image_sha256)
    _pin(args.receipt.name, receipt_bytes, args.receipt_sha256)
    if not image_bytes:
        raise RuntimeError("empty linked image")
    # Same universal-newline decoding as extract_heap_realloc.main.
    source = source_bytes.decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")

    locals_, imports, measured = _owned(json.loads(receipt_bytes), args.source_sha256, args.image_sha256)
    names = PUBLIC + tuple(sorted(locals_))
    bodies = {name: _extractor.extract(source, name, allowed=names) for name in names}
    frames = {name: _frame(name, body) for name, body in bodies.items()}
    calls = {name: _calls(name, body) for name, body in bodies.items()}
    for name in names:
        sizes = measured[locals_.get(name, name)]
        if frames[name] not in sizes:
            raise RuntimeError(f"{name}: generated frame {frames[name]} is not the object's {sorted(sizes)}")
    strays = sorted({callee for callees in calls.values() for callee in callees} - set(names) - imports)
    if strays:
        raise RuntimeError(f"transition callees neither extracted nor measured imports: {strays}")
    bound, chain = _stack_bound(frames, calls)
    if bound <= 0:
        raise RuntimeError("transition call chain has no measured guest frame")

    image_text = (output / IMAGE).as_posix()
    if not image_text.isascii() or not image_text.isprintable():
        raise RuntimeError("fixture image path must be printable ASCII")
    origin = (f"// Generated by tests/extract_transition_operation.py from boot.c {args.source_sha256}\n"
              f"// and boot.bin {args.image_sha256}; do not edit.\n")
    fixture = origin + "\n".join(bodies[name] for name in names)
    declarations = origin + "".join(SIGNATURE.format(name) + ";\n" for name in names)
    config = ("#pragma once\n" + origin +
              f"// Deepest extracted direct-call chain: {' -> '.join(chain)}.\n"
              f"#define TRANSITION_FIXTURE_STACK_BYTES {bound}u\n"
              f"#define TRANSITION_FIXTURE_IMAGE_PATH {json.dumps(image_text)}\n")

    _write(output / FIXTURE, fixture.encode("utf-8"))
    _write(output / DECLARATIONS, declarations.encode("utf-8"))
    _write(output / IMAGE, image_bytes)
    _write(output / CONFIG, config.encode("utf-8"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
