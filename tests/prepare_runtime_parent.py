#!/usr/bin/env python3
"""Write a negative-control parent: a prepared runtime source with exactly one maintained patch reversed.

usage: prepare_runtime_parent.py SOURCE PATCH OUTPUT
SOURCE is the prepared N64ModernRuntime file the player compiles; PATCH is its dependency-patches/runtime patch (its
`--- a/<path>` header names the file). The result is SOURCE without that repair; an unchanged result keeps its mtime."""
import pathlib
import subprocess
import sys
import tempfile


def main() -> int:
    source, patch, output = (pathlib.Path(argument).resolve() for argument in sys.argv[1:4])
    header = next(line for line in patch.read_text(encoding="utf-8", errors="surrogateescape").splitlines()
                  if line.startswith("--- a/"))
    relative = header[len("--- a/"):].strip()
    with tempfile.TemporaryDirectory(prefix="tooie-runtime-parent-") as temporary:
        work = pathlib.Path(temporary)
        (work / relative).parent.mkdir(parents=True)
        (work / relative).write_bytes(source.read_bytes())
        subprocess.run(["git", "-c", "core.autocrlf=false", "apply", "-R", "--whitespace=nowarn", str(patch)],
                       cwd=work, check=True)
        data = (work / relative).read_bytes()
    if not output.exists() or output.read_bytes() != data:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(data)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
