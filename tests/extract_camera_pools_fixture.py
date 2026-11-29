#!/usr/bin/env python3
"""Extract the selected guest camera-pool bodies for the MAIN, matrix and redirected camera-pool fixture.

CAMERA-HEAP-RESIDENCY T1 (tests/baseline_draw_boundaries_state_test.cpp camera_pools_fixtures). The canonical library
extract_heap_realloc.py runs from its explicitly located current sibling bytes (read once; the SHA256 of exactly those
executing bytes is recorded in the output), and its own extract() is called with this fixture's four-owner allow-list.
The library is not edited for this fixture, and each body is the library's exact canonical text (same definition
pattern, same universal-newline decoding).

Each body's stack frame is MEASURED from its translated prologue with the r29 rule of tests/extract_graph_operation.py
_frame (the same four expressions): one negative ADD32 prologue adjustment, matching positive restores, an optional
single r30 frame-pointer capture with r30 -> r29 restores, and no other r29 write. The four owners call out, so each
must have a positive frame that is a multiple of 8. The fixture excludes exactly [sp - frame, sp + 16) (the frame and
the caller's o32 argument-home area) from its unchanged-RAM comparison, so a write below the measured frame fails.
Any other prologue form refuses; nothing is emitted.

    python extract_camera_pools_fixture.py BOOT_C OUTPUT
"""
import hashlib
import re
import sys
import types
from pathlib import Path

LIBRARY = Path(__file__).resolve().with_name('extract_heap_realloc.py')
FUNCTIONS = ('func_8001A3A0', 'func_8001A324', 'func_800BC690', 'func_800BC8A0')
_R29_WRITE = re.compile(r'ctx->r29\s*(?:<<|>>|[-+*/%&|^])?=(?!=)')
_R29_ADJUST = re.compile(r'(?m)^[ \t]*ctx->r29 = ADD32\(ctx->r29, (-?)0[Xx]([0-9A-Fa-f]+)\);[ \t]*(?://.*)?$')
_FP_CAPTURE = re.compile(r'(?m)^[ \t]*ctx->r30 = ctx->r29 \| 0;[ \t]*(?://.*)?$')
_FP_RESTORE = re.compile(r'(?m)^[ \t]*ctx->r29 = ctx->r30 \| 0;[ \t]*(?://.*)?$')


def library():
    """Execute the explicitly located current sibling from one read; return the module and those bytes' SHA256."""
    data = LIBRARY.read_bytes()
    module = types.ModuleType('canonical_extract_heap_realloc')
    module.__file__ = str(LIBRARY)
    exec(compile(data, str(LIBRARY), 'exec'), module.__dict__)
    return module, hashlib.sha256(data).hexdigest()


def frame(name, body):
    """The measured r29 frame of one translated body (extract_graph_operation._frame's accepted forms, frame > 0)."""
    adjusts = _R29_ADJUST.findall(body)
    restores = len(_FP_RESTORE.findall(body))
    captures = len(_FP_CAPTURE.findall(body))
    if len(_R29_WRITE.findall(body)) != len(adjusts) + restores:
        raise SystemExit(f'{name}: unexpected r29 write form')
    if not adjusts:
        raise SystemExit(f'{name}: no translated r29 frame (expected a non-leaf owner frame)')
    if captures > 1 or (restores and not captures):
        raise SystemExit(f'{name}: unexpected frame pointer form')
    sizes = [(-1 if sign else 1) * int(digits, 16) for sign, digits in adjusts]
    size = -sizes[0]
    if (size <= 0 or size % 8 or sizes.count(-size) != 1 or size not in sizes[1:]
            or any(s not in (-size, size) for s in sizes)):
        raise SystemExit(f'{name}: unexpected r29 frame form {sizes}')
    return size


def main(argv=None) -> int:
    args = sys.argv[1:] if argv is None else list(argv)
    if len(args) != 2:
        raise SystemExit('usage: extract_camera_pools_fixture.py BOOT_C OUTPUT')
    source = Path(args[0]).read_bytes().decode('utf-8').replace('\r\n', '\n').replace('\r', '\n')
    canonical, library_sha256 = library()
    bodies = [canonical.extract(source, name, allowed=FUNCTIONS) for name in FUNCTIONS]
    frames = [frame(name, body) for name, body in zip(FUNCTIONS, bodies)]
    text = '\n'.join(bodies)
    text += f'\n// Extracted by {LIBRARY.name} SHA256 {library_sha256} (the executing current sibling bytes).'
    text += '\n// Measured translated prologue frames (the r29 rule of tests/extract_graph_operation.py _frame).\n'
    text += ''.join(f'constexpr uint32_t camera_pools_frame_{name[5:]} = {size}u;\n' for name, size in zip(FUNCTIONS, frames))
    output = Path(args[1])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(text, encoding='utf-8', newline='\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
