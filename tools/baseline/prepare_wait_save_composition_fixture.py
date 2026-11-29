"""Materialize two fixture-only observations; never edit their inputs.

Both selected owners are current-input provenance (their digests are recorded, never compared with historical
values). The runtime source is the prepared N64ModernRuntime checkout (dependency setup verifies it). Each observation keeps its unique clean anchor and exact
inverse. The three owned build products are regenerated in place when the inputs change, manifest last.
"""
import argparse
import hashlib
import json
import os
import tempfile
from pathlib import Path

def sha(data):
    return hashlib.sha256(data).hexdigest()


def observed(source, prefix, anchor, call):
    original = source.read_bytes()
    if original.count(anchor) != 1 or prefix in original or call in original:
        raise ValueError(f"Observation anchor is not unique/clean: {source}")
    child = prefix + original.replace(anchor, anchor + call, 1)
    inverse = child[len(prefix):].replace(anchor + call, anchor, 1)
    if not child.startswith(prefix) or inverse != original:
        raise ValueError(f"Observation inverse differs: {source}")
    return child, {
        "source": str(source), "source_sha256": sha(original),
        "observed_sha256": sha(child), "inverse_exact": True,
        "prefix_hex": prefix.hex(), "anchor_hex": anchor.hex(),
        "insert_after_anchor_hex": call.hex(),
        "inserted_nonblank_lines": sum(bool(line.strip()) for line in (prefix + call).splitlines()),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--binary-root", type=Path, required=True)
    # The prepared N64ModernRuntime ultramodern/src/mesgqueue.cpp that the player compiles.
    parser.add_argument("--mesgqueue", type=Path, required=True)
    parser.add_argument("--output-directory", type=Path, required=True)
    args = parser.parse_args()
    root = args.source_root.resolve()
    binary = args.binary_root.resolve()
    output = args.output_directory.resolve()
    if binary == root or not binary.is_dir():
        raise ValueError("Use an existing build directory separate from the source directory")
    # The build root may itself be reached through a symlink; its resolved path is the
    # authority. No child directory may redirect these outputs outside the nominated path.
    if output != binary / "baseline/wait-save-composition":
        raise ValueError("Fixture children must remain in the nominated build subtree")
    specs = [
        (args.mesgqueue.resolve(), "mesgqueue.cpp",
         b'extern "C" void tooie_wait_save_fixture_timeout(int) noexcept;\n',
         b"        while (!external_messages.wait_dequeue_timed(to_send, std::chrono::milliseconds{10})) {\n",
         b"            tooie_wait_save_fixture_timeout(osGetThreadId(rdram, 0));\n"),
        (root / "src/main/runtime_lifecycle.cpp", "runtime_lifecycle.cpp",
         b'#include <cstddef>\nextern "C" void tooie_wait_save_fixture_quiescence(bool, std::size_t) noexcept;\n',
         b"bool wait_for_shutdown_quiescence(std::chrono::milliseconds timeout) {\n    std::unique_lock lock(owner_mutex);\n",
         b"    tooie_wait_save_fixture_quiescence(stop_requested.load(std::memory_order_acquire), producers.size());\n"),
    ]
    products, records = {}, []
    for source, name, prefix, anchor, call in specs:
        child, record = observed(source, prefix, anchor, call)
        record["observed"] = str(output / name)
        products[name] = child
        records.append(record)
    receipt = {"status": "FIXTURE_ONLY_EXACT_INVERSES", "production_source_changes": 0,
               "observations": 2, "files": records}
    products["manifest.json"] = (json.dumps(receipt, indent=2) + "\n").encode("utf-8")
    publish_products(output, products, records)
    print(json.dumps({"status": receipt["status"], "manifest": str(output / "manifest.json"),
                      "manifest_sha256": sha(products["manifest.json"])}))


def check_source_hashes(records):
    for record in records:
        if sha(Path(record["source"]).read_bytes()) != record["source_sha256"]:
            raise ValueError("Selected input changed during materialization")


def replace_file(destination, data):
    fd, temporary_name = tempfile.mkstemp(prefix=".fixture-refresh-", dir=destination.parent)
    temporary = Path(temporary_name)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
        os.replace(temporary, destination)
    finally:
        temporary.unlink(missing_ok=True)


def publish_products(output, products, records):
    """Regenerate exactly the three owned products. Unchanged products keep their bytes and mtimes. When any differs,
    the old manifest is removed first, each child is replaced atomically and verified, the inputs are rechecked and
    the manifest is written last, so an interrupted refresh never leaves a success manifest for mixed children."""
    output = output.resolve()
    names = ("mesgqueue.cpp", "runtime_lifecycle.cpp", "manifest.json")
    if set(products) != set(names):
        raise ValueError("Unexpected fixture output set")
    sources = [Path(record["source"]).resolve() for record in records]
    for name in names:
        destination = output / name
        if destination.resolve().parent != output or destination.is_symlink():
            raise ValueError("Fixture output escapes its directory")
        if destination.resolve() in sources or (destination.exists() and
                (destination.stat().st_nlink != 1 or any(os.path.samefile(destination, source) for source in sources))):
            raise ValueError("Fixture output aliases a source or another file")
        if destination.exists() and not destination.is_file():
            raise ValueError("Fixture output is not a regular file")
    check_source_hashes(records)
    changed = [name for name in names
               if not (output / name).is_file() or (output / name).read_bytes() != products[name]]
    if not changed:
        return
    output.mkdir(parents=True, exist_ok=True)
    manifest = output / "manifest.json"
    manifest.unlink(missing_ok=True)
    for name in names[:2]:
        destination = output / name
        if not destination.is_file() or destination.read_bytes() != products[name]:
            replace_file(destination, products[name])
        if destination.read_bytes() != products[name]:
            raise ValueError(f"Fixture child verification failed: {name}")
    check_source_hashes(records)
    replace_file(manifest, products["manifest.json"])
    if manifest.read_bytes() != products["manifest.json"]:
        raise ValueError("Fixture manifest verification failed")


if __name__ == "__main__":
    main()
