#!/usr/bin/env python3
"""Bootstrap pinned codegen dependencies and regenerate all local ROM-derived source.

--player --stage inputs prepares the decompressed ROM, symbols and audio with native tools.
It uses local original symbol references or a matching original ELF to create them.
The optional --stage decomp and historical full generation use the legacy Linux tools.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from typing import Sequence


ROOT = Path(__file__).resolve().parents[1]
ROM_SHA256 = "9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583"
DECOMP_SHA256 = "8c9d316b2edca686ec8393ddf95d480a7dfd9879ef434dbcfc4ea3000f2ffe89"


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def require_hash(path: Path, expected: str, label: str) -> str:
    if not path.is_file():
        raise FileNotFoundError(path)
    actual = sha256(path)
    if actual != expected:
        raise RuntimeError(f"{label} identity mismatch: {path} ({actual})")
    return actual


def validate_pinned_hashes() -> None:
    for label, value in (("ROM_SHA256", ROM_SHA256), ("DECOMP_SHA256", DECOMP_SHA256)):
        if len(value) != 64 or any(character not in "0123456789abcdef" for character in value):
            raise RuntimeError(f"invalid pinned SHA-256 literal {label}: {value!r}")


def run(command: Sequence[object], *, cwd: Path = ROOT) -> None:
    printable = [str(value) for value in command]
    print("+", " ".join(printable), flush=True)
    subprocess.run(printable, cwd=cwd, check=True)


def executable(build: Path, name: str) -> Path:
    for candidate in (build / name, build / f"{name}.exe"):
        if candidate.is_file():
            return candidate
    raise FileNotFoundError(f"{name} was not produced under {build}")


def copy_tool_tree(source: Path, destination: Path) -> None:
    if not source.is_dir():
        raise FileNotFoundError(source)
    destination.mkdir(parents=True, exist_ok=True)
    for item in source.iterdir():
        if item.name == ".tooie-dependency.json":
            continue
        target = destination / item.name
        if item.is_dir():
            shutil.copytree(item, target, dirs_exist_ok=True)
        else:
            if not target.is_file() or sha256(target) != sha256(item):
                shutil.copy2(item, target)


def materialize_codegen_tools(deps: Path, decomp: Path) -> None:
    """Install verified archives where the pinned decomp Makefiles expect them."""
    tools = deps / "codegen-tools"
    ido = tools / "ido-5.3-recomp-linux"
    destinations = [decomp / "tools/ido", decomp / "lib/ultralib/tools/ido",
                    decomp / "lib/ultralib/tools/gcc"]
    # Refresh only pinned tool files; never recursively delete a supplied
    # dependency tree or unrelated files in its local tool directories.
    copy_tool_tree(ido, destinations[0])
    copy_tool_tree(ido, destinations[1])
    # Preserve the upstream extraction order: binutils 2.7 intentionally
    # replaces `ar` from 2.6 and adds `strip-2.7`.
    for source in (tools / "mips-binutils-2.6-linux",
                   tools / "mips-gcc-2.7.2-linux",
                   tools / "mips-binutils-2.7-linux"):
        copy_tool_tree(source, destinations[2])
    required = [destinations[0] / "cc", destinations[1] / "cc",
                destinations[2] / "ar", destinations[2] / "as",
                destinations[2] / "objcopy", destinations[2] / "gcc",
                destinations[2] / "strip", destinations[2] / "strip-2.7"]
    missing = [str(path) for path in required if not path.is_file()]
    if missing:
        raise RuntimeError(f"materialized codegen tools are incomplete: {missing}")


def cpu_command(venv_python: Path, local_rom: Path, decomp: Path, n64recomp: Path,
                cpu_evidence: Path, reference_generated: Path | None) -> list[object]:
    command: list[object] = [venv_python, ROOT / "tools/prepare_codegen.py",
        "--rom", local_rom, "--decomp-root", decomp, "--n64recomp", n64recomp,
        "--evidence", cpu_evidence]
    if reference_generated:
        command.extend(["--reference-generated", reference_generated.resolve()])
    return command


def decomp_outputs(decomp: Path) -> tuple[Path, Path, Path]:
    return (decomp / "decompressed.us.z64", decomp / "build/us/banjotooie_decompressed.z64",
            decomp / "build/us/banjotooie_decompressed.elf")


def verify_decomp_outputs(decomp: Path) -> None:
    decompressed, rebuilt, elf = decomp_outputs(decomp)
    require_hash(decompressed, DECOMP_SHA256, "canonical decompressed ROM")
    require_hash(rebuilt, DECOMP_SHA256, "rebuilt decompressed ROM")
    if decompressed.read_bytes() != rebuilt.read_bytes():
        raise RuntimeError("decompressed.us.z64 and linked build ROM differ")
    if not elf.is_file():
        raise FileNotFoundError(elf)


def native_tool_name(name: str) -> str:
    return name + ".exe" if os.name == "nt" else name


def prepare_player_rom(rom: Path, decomp: Path, deps: Path) -> Path:
    output = decomp / "decompressed.us.z64"
    if output.exists():
        require_hash(output, DECOMP_SHA256, "decompressed ROM")
        return output

    build = ROOT / "build/native-rom"
    configure = ["cmake", "-S", ROOT / "tools/rom_decompressor", "-B", build, "-G", "Ninja",
                 "-DCMAKE_BUILD_TYPE=Release"]
    if os.name == "nt":
        compiler = deps / "LLVM-19.1.3-Windows-X64/bin/clang-cl.exe"
        configure.extend([f"-DCMAKE_CXX_COMPILER={compiler}", "-DCMAKE_MT:STRING=mt.exe"])
    run([*configure, f"-DTOOIE_DEPS_ROOT={deps}"])
    run(["cmake", "--build", build, "--target", "rom_decompressor"])
    with tempfile.TemporaryDirectory(dir=decomp) as temporary:
        product = Path(temporary) / output.name
        # The pinned tool takes narrow argv. Relative ASCII names also work under Unicode Windows paths.
        staged_rom = product.with_name("original.z64")
        shutil.copyfile(rom, staged_rom)
        run([build / native_tool_name("rom_decompressor"), staged_rom.name, product.name], cwd=product.parent)
        require_hash(product, DECOMP_SHA256, "native decompressor result")
        # Publish a verified complete file without clobbering a concurrent output.
        try:
            if os.name == "nt":
                product.rename(output)  # Windows refuses to replace an existing file.
            else:
                os.link(product, output)
        except FileExistsError:
            require_hash(output, DECOMP_SHA256, "concurrent decompressed ROM")
    return output


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, type=Path,
                        help="user-owned NTSC-U big-endian Banjo-Tooie ROM")
    parser.add_argument("--deps-dir", type=Path, default=ROOT / "deps")
    parser.add_argument("--jobs", type=int, default=max(1, os.cpu_count() or 1))
    parser.add_argument("--evidence", type=Path, default=ROOT / ".local-evidence")
    parser.add_argument("--reference-generated", type=Path,
                        help="optional retained generated/ tree for migration comparison")
    parser.add_argument("--player", action="store_true",
                        help="prepare the player inputs or regenerate the original reference ELF (--stage)")
    parser.add_argument("--stage", choices=("decomp", "inputs"),
                        help="--player: 'inputs' prepares the player natively with local original references; "
                             "'decomp' optionally rebuilds the original ELF on Linux/WSL")
    codegen = ROOT / "build/native-codegen"
    parser.add_argument("--n64recomp", type=Path, default=codegen / native_tool_name("N64Recomp"),
                        help="--stage inputs: the corrected native N64Recomp")
    parser.add_argument("--rsp-recomp", type=Path, default=codegen / native_tool_name("RSPRecomp"),
                        help="--stage inputs: RSPRecomp from the same build")
    parser.add_argument("--reference-dir", type=Path, help="local original symbol references "
                        "(default inputs/us-references); created from the original ELF if absent")
    parser.add_argument("--reference-elf", type=Path, help="matching original ELF for one-time reference creation")
    args = parser.parse_args(argv)
    if (args.reference_dir or args.reference_elf) and args.stage != "inputs":
        parser.error("--reference-dir and --reference-elf require --player --stage inputs")
    if args.player and args.reference_generated:
        parser.error("--player has no --reference-generated comparison")
    if args.player != (args.stage is not None):
        parser.error("--player needs --stage inputs (native) or optional decomp (Linux/WSL); --stage needs --player")
    if args.jobs < 1:
        parser.error("--jobs must be at least 1")
    evidence = args.evidence.expanduser().resolve()
    validate_pinned_hashes()
    rom = args.rom.expanduser().resolve()
    deps = args.deps_dir.expanduser().resolve()
    # Validate the user's source before creating or replacing any local ROM input.
    original_sha = require_hash(rom, ROM_SHA256, "NTSC-U ROM")
    decomp = deps / "banjo-tooie"
    n64recomp_source = deps / "N64Recomp-codegen"
    local_rom = decomp / "baserom.us.z64"

    if args.stage == "inputs":
        # The original ELF is used only to create a missing reference directory.
        references = (args.reference_dir or ROOT / "inputs/us-references").expanduser().resolve()
        elf = (args.reference_elf or decomp_outputs(decomp)[2]).expanduser().resolve()
        supplied = references.is_dir()
        if not supplied and not elf.is_file():
            raise FileNotFoundError(f"Supply the original symbol references in {references} or a matching "
                                    "--reference-elf. The optional --stage decomp can build that ELF.")
        evidence.mkdir(parents=True, exist_ok=True)
        run_dir = Path(tempfile.mkdtemp(prefix="player-", dir=evidence))
        print(f"Player input run: {run_dir}", flush=True)
        run([sys.executable, ROOT / "tools/bootstrap_dependencies.py", "--deps-dir", deps,
             "--only", "banjo_tooie_decomp", "--only", "n64recomp_codegen", "--only", "banjo_tooie_patch_headers"])
        n64recomp, rsp_recomp = args.n64recomp.resolve(), args.rsp_recomp.resolve()
        required_tools = (rsp_recomp,) if supplied else (n64recomp, rsp_recomp)
        for tool in required_tools:
            if not tool.is_file():
                hint = ("run tools/build_native_codegen.ps1" if os.name == "nt" else
                        "build N64RecompCLI and RSPRecomp from deps/N64Recomp-codegen in build/native-codegen")
                raise FileNotFoundError(f"{tool}; {hint}")
        decompressed = prepare_player_rom(rom, decomp, deps)
        run([sys.executable, ROOT / "tools/select_player_symbols.py",
             "--overlays", decomp / "overlays.us.toml", "--reference-dir", references,
             "--reference-elf", elf, "--n64recomp", n64recomp, "--evidence", run_dir])
        run([sys.executable, ROOT / "tools/prepare_audio_rsp.py",
             "--rom", rom, "--decompressed-rom", decompressed,
             "--rsp-recomp", rsp_recomp, "--n64recomp-source", n64recomp_source,
             "--evidence", run_dir / "audio"])
        receipt = {
            "source_rom": str(rom),
            "source_rom_sha256": original_sha,
            "decompressed_rom_sha256": sha256(decompressed),
            "decomp_root": str(decomp),
            "n64recomp_root": str(n64recomp_source),
            "n64recomp_sha256": None if supplied else sha256(n64recomp),
            "rsp_recomp_sha256": sha256(rsp_recomp),
            "cpu_mode": "player-inputs",
            "original_symbol_references": str(references),
        }
        with (run_dir / "generate-local.json").open("x") as output:
            output.write(json.dumps(receipt, indent=2) + "\n")
        print(f"prepared selected player inputs and audio source; receipts under {run_dir}", flush=True)
        return 0

    if os.name == "nt":
        raise RuntimeError("The decomp build runs inside Linux/WSL; pass the ROM through a mounted path")
    dependency_keys = ["banjo_tooie_decomp", "n64recomp_codegen", "ido_53_linux", "mips_binutils_26_linux",
                       "mips_gcc_272_linux", "mips_binutils_27_linux"]
    if args.player:
        dependency_keys.remove("n64recomp_codegen")   # the decomp stage needs no generator
    bootstrap_command: list[object] = [sys.executable, ROOT / "tools/bootstrap_dependencies.py",
                                       "--deps-dir", deps]
    for key in dependency_keys:
        bootstrap_command.extend(["--only", key])
    run(bootstrap_command)
    materialize_codegen_tools(deps, decomp)
    if local_rom.exists():
        require_hash(local_rom, ROM_SHA256, "existing decomp ROM")
    else:
        local_rom.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(rom, local_rom)
        require_hash(local_rom, ROM_SHA256, "copied decomp ROM")

    venv = ROOT / ".venv-codegen"
    venv_python = venv / "bin/python"
    if not venv_python.is_file():
        run([sys.executable, "-m", "venv", venv])
    requirements = [ROOT / "tools/requirements-codegen.txt",
                    decomp / "tools/requirements.txt",
                    decomp / "tools/splat/requirements.txt"]
    for requirement in requirements:
        if not requirement.is_file():
            raise FileNotFoundError(requirement)
    # Re-running pip is deliberate: the lock files, rather than mere venv presence,
    # determine whether this stage is complete.
    pip_command: list[object] = [venv_python, "-m", "pip", "install"]
    for requirement in requirements:
        pip_command.extend(["-r", requirement])
    run(pip_command)

    decompressed, rebuilt, elf = decomp_outputs(decomp)
    decomp_complete = all(path.is_file() for path in (decompressed, rebuilt, elf))
    if decomp_complete:
        decomp_complete = (sha256(decompressed) == DECOMP_SHA256 and
                           sha256(rebuilt) == DECOMP_SHA256 and
                           decompressed.read_bytes() == rebuilt.read_bytes())
    if decomp_complete:
        print("verified existing decomp outputs; skipping decomp build", flush=True)
    else:
        make_var = f"PYTHON3_BIN={venv_python}"
        run(["make", "setup", make_var], cwd=decomp)
        run(["make", f"-j{args.jobs}", make_var], cwd=decomp)
    verify_decomp_outputs(decomp)
    if args.stage == "decomp":
        print("decomp inputs ready; run `python tools/generate_local.py --player --stage inputs --rom <ROM>` natively",
              flush=True)
        return 0

    # Full historical corpus generation (not the player route): Linux tools throughout.
    codegen_build = n64recomp_source / "build"
    # CMake's incremental configure/build safely verifies or refreshes this stage.
    run(["cmake", "-S", n64recomp_source, "-B", codegen_build,
         "-DCMAKE_BUILD_TYPE=Release"])
    run(["cmake", "--build", codegen_build, "--parallel", str(args.jobs)])
    n64recomp = executable(codegen_build, "N64Recomp")
    rsp_recomp = executable(codegen_build, "RSPRecomp")

    evidence.mkdir(parents=True, exist_ok=True)
    run(cpu_command(venv_python, local_rom, decomp, n64recomp, evidence / "codegen",
                    args.reference_generated))
    audio_command: list[object] = [venv_python, ROOT / "tools/prepare_audio_rsp.py",
        "--rom", local_rom, "--decompressed-rom", decompressed,
        "--rsp-recomp", rsp_recomp, "--n64recomp-source", n64recomp_source,
        "--evidence", evidence / "audio"]
    if args.reference_generated:
        audio_command.extend(["--reference-generated",
                              args.reference_generated.resolve() / "audio_mission01"])
    run(audio_command)

    receipt = {
        "source_rom": str(rom),
        "source_rom_sha256": original_sha,
        "decompressed_rom_sha256": sha256(decompressed),
        "rebuilt_rom_sha256": sha256(rebuilt),
        "decompressed_matches_rebuilt": decompressed.read_bytes() == rebuilt.read_bytes(),
        "decomp_root": str(decomp),
        "n64recomp_root": str(n64recomp_source),
        "n64recomp_sha256": sha256(n64recomp),
        "rsp_recomp_sha256": sha256(rsp_recomp),
    }
    (evidence / "generate-local.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(f"generated local source under {ROOT / 'generated'}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
