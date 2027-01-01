"""Run the separately built sample against the real loader in fresh scratch directories."""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile


BAD_LAYOUTS = ("footprint", "function", "relocation-end", "relocation-alignment")


def bad_layout(mode):
    """Two authored N64RSYMS v1 sections. Only the second fails the placement checks."""
    event = b"bt_state_committed"
    names = b"*" + event
    names += bytes(-len(names) % 4)
    header = struct.pack("<8s11I", b"N64RSYMS", 1, 2, 1, 0, 1, 0, 0, 1, 0, 0, len(names))
    first = struct.pack("<7I", 0, 0, 0x81000000, 4, 0, 0, 0)
    # The first section takes 16 bytes plus a 1024-byte gap. Make the second
    # payload exceed the remaining budget by just one byte before rounding.
    bss = 1024 * 1024 - 1040 - 1024 - 8 + 1 if mode == "footprint" else 0
    word = b""
    if mode in ("relocation-end", "relocation-alignment"):
        offset = 8 if mode == "relocation-end" else 2
        word = struct.pack("<4I", offset, 2, 0, 0x80000000)  # R_MIPS_32, local target 0
    second = struct.pack("<7I", 0, 4, 0x81000010, 8, bss, 1, int(bool(word)))
    # Offset 4 plus eight bytes fits the supplied binary but crosses section two.
    function = struct.pack("<2I", 4 if mode == "function" else 0, 8)
    dependency = struct.pack("<3I", 0, 0, 1)
    callback = struct.pack("<5I", 1, len(event), 0, 0, 0)  # dependency event and callback
    return header + names + first + second + function + word + dependency + callback


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("test_exe", type=Path)
    parser.add_argument("--tag", type=int, default=1)
    args = parser.parse_args()
    if not 1 <= args.tag <= 65535:
        parser.error("tag must be in 1..65535")
    folder = Path("build/state-mod")
    sample = folder / "bt_state_sample.nrm"
    with zipfile.ZipFile(sample) as archive:
        files = {name: archive.read(name) for name in archive.namelist()}
    if set(files) != {"mod.json", "mod_syms.bin", "mod_binary.bin"}:
        raise ValueError("Expected a code-only sample")

    for mode in ("enabled", "disabled", "shadow", "patch", "native", "binary", "wrong-game", "future", "missing", *BAD_LAYOUTS):
        with tempfile.TemporaryDirectory(dir=folder) as scratch:
            root = Path(scratch)
            package = sample
            if mode == "shadow":
                (root / "mods").mkdir()
                (root / "mods" / sample.name).write_bytes(sample.read_bytes())
            elif mode not in ("enabled", "disabled"):
                altered = files.copy()
                manifest = json.loads(files["mod.json"])
                if mode in BAD_LAYOUTS:
                    altered["mod_syms.bin"] = bad_layout(mode)
                    altered["mod_binary.bin"] = bytes(16)
                elif mode == "patch":
                    altered["patch.bps"] = b"not a patch"
                elif mode == "native":
                    manifest["native_libraries"] = {"unused": ["unavailable"]}
                elif mode == "binary":
                    del altered["mod_binary.bin"]
                elif mode == "wrong-game":
                    manifest["game_id"] = "bk"
                elif mode == "future":
                    manifest["minimum_recomp_version"] = "99.0.0"
                elif mode == "missing":
                    manifest["dependencies"] = ["absent"]
                altered["mod.json"] = json.dumps(manifest).encode()
                package = root / sample.name
                with zipfile.ZipFile(package, "w") as output:
                    for name, data in altered.items():
                        output.writestr(name, data)
            subprocess.run([args.test_exe, package, root, mode, str(args.tag)], check=True)
            print(mode, "passed")


if __name__ == "__main__":
    main()
