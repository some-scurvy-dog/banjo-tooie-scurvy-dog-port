#!/usr/bin/env python3
"""Extract the emitted whole ordinary func_800A4878 camera owner for its fixture.

Usage: extract_ordinary_camera_operation.py SOURCE OUTPUT

SOURCE is the receipt-bound ordinary heap_patch.c. This wrapper admits only
func_800A4878. Selection is delegated unchanged to the canonical
tests/extract_heap_realloc.py extract(source, function, allowed=...), imported
under a non-main module name, with an explicit one-name allowed tuple. Its
returned slice is written byte-for-byte. The canonical extractor refuses a
missing, duplicate, changed-signature or unterminated definition.
"""
import importlib.util
import sys
from pathlib import Path

FUNCTION = "func_800A4878"
ALLOWED = (FUNCTION,)
CANONICAL = Path(__file__).resolve().with_name("extract_heap_realloc.py")
MODULE_NAME = "tooie_ordinary_camera_canonical_extract"


def load_canonical():
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location(MODULE_NAME, CANONICAL)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load canonical extractor {CANONICAL}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main(argv):
    if len(argv) != 3:
        print("usage: extract_ordinary_camera_operation.py SOURCE OUTPUT", file=sys.stderr)
        return 2
    source_path = Path(argv[1])
    output_path = Path(argv[2])
    try:
        source = source_path.read_bytes().decode("utf-8")
        body = load_canonical().extract(source, FUNCTION, allowed=ALLOWED)
    except (OSError, UnicodeDecodeError, RuntimeError) as error:
        print(f"extract_ordinary_camera_operation.py: {error}", file=sys.stderr)
        return 1
    output_path.write_bytes(body.encode("utf-8"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
