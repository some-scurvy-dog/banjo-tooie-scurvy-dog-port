"""Check the public code generator outputs and the checkout's revision guard."""
import json
import os
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(root / "tools"))
import bootstrap_dependencies as bootstrap


def main():
    build = root / "build/native-codegen"
    for name in ("N64Recomp", "RSPRecomp"):
        program = build / (name + ".exe" if os.name == "nt" else name)
        if not program.is_file() or not program.stat().st_size or not os.access(program, os.X_OK):
            raise RuntimeError(f"Missing native generator executable: {program}")

    name = "n64recomp_codegen"
    spec = json.loads(bootstrap.LOCK.read_text(encoding="utf-8"))["dependencies"][name]
    checkout = root / "deps" / spec["directory"]
    bootstrap.verify_git(name, spec, checkout)
    # A different patch revision must be rejected even if the submodules
    # and original pin are correct. Never write a lock or change the checkout.
    expected = bootstrap.wanted_commit(spec)
    bad_pin = "0" * 40
    spec["patches"]["commit"] = bad_pin
    try:
        bootstrap.verify_git(name, spec, checkout)
    except RuntimeError as error:
        if f"expected {bad_pin}" not in str(error) or f"found {expected}" not in str(error):
            raise
    else:
        raise RuntimeError("The generator check accepted a different revision.")
    print(f"Both native tools present, checkout {expected} verified, wrong revision rejected.")


if __name__ == "__main__":
    main()
