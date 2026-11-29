#!/usr/bin/env python3
"""Draw-boundaries candidate fixture extraction: the canonical tests/extract_heap_realloc.py extract() over the selected
boot.c, byte-compatible with its CLI output ("\\n"-joined bodies). It admits, for this one fixture only, the three PRE scope
helpers that the linked-state PRE first-use cases execute. The canonical library, its DEFAULT_ALLOWED and its pinned
digest are unchanged and still used for every other extraction."""
import importlib.util
import sys
from pathlib import Path

_spec = importlib.util.spec_from_file_location('canonical_extract', Path(__file__).with_name('extract_heap_realloc.py'))
_canonical = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_canonical)
PRE_SCOPE_HELPERS = ('tooie_pre_background_begin', 'tooie_pre_background_end', 'tooie_pre_background_reset')


def main() -> int:
    args = sys.argv[1:]
    if len(args) < 3:
        raise SystemExit('usage: extract_draw_fixture.py SOURCE OUTPUT FUNCTION ...')
    source = Path(args[0]).read_bytes().decode('utf-8').replace('\r\n', '\n').replace('\r', '\n')
    output = Path(args[1])
    functions = args[2:]
    if len(functions) != len(set(functions)):
        raise RuntimeError('duplicate focused fixture function')
    allowed = _canonical.DEFAULT_ALLOWED + PRE_SCOPE_HELPERS
    bodies = '\n'.join(_canonical.extract(source, function, allowed=allowed) for function in functions)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(bodies, encoding='utf-8', newline='\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
