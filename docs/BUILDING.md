# Building the Alpha 5 player

Build from the repository root with the `windows-dev` preset.

- `patches/`: maintained guest C, headers and linker inputs.
- `src/main/`: startup, menu, input, audio, saves and diagnostics.
- `src/game/`: Tooie native integration and adapters.
- `tools/`: generators, build checks and packaging.
- `tests/`: regression checks and retained historical fixture sources.
- `cmake/GuestSources.cmake`: selected guest C sources and compiler options.
- `cmake/GuestBuild.cmake`: guest compile, link, translation and embedding rules.

## Requirements

The supported player is Windows x64. Building it needs Python 3.10+, Git,
CMake 3.25+, Ninja and Visual Studio 2022 Build Tools with the C++ workload and
Windows SDK. The native input step needs the original symbol references
described below. Regenerating their source ELF from scratch requires the
pinned decompilation and its Linux toolchain.

People using a downloaded Windows build need none of this. Linux player support
is not claimed here.

Supply your own NTSC-U big-endian ROM. The build checks its SHA-256:
`9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583`.
ROMs and generated game files stay local; they are not included in this repo.

## Prepare dependencies and game inputs

Run these commands at the repository root in an **x64 Developer PowerShell**:

```powershell
python -m venv build/python-tools
.\build\python-tools\Scripts\python.exe -m pip install toml==0.10.2 pyelftools==0.33 "tomli==2.2.1; python_version < '3.11'"
python tools/bootstrap_dependencies.py --only n64modernruntime --only rt64 --only n64recomp_codegen --only dxc_windows --only llvm_windows --with-windows-toolchain
.\tools\build_native_codegen.ps1
```

Dependency setup checks out each pinned revision and applies that dependency's
maintained patches (`dependency-patches/`, and `patches/codegen/` for the code
generator), in the order `dependencies.lock.json` lists, with `git apply`. It
records the result as one local commit on the pin, the `patches.commit` that the
lock names. Because that commit's metadata is fixed, it has the same id on every
machine; it is not published anywhere, and setup recreates it from the public pin
and these patches. The build compiles those checkouts directly. Rerunning setup
verifies them. It never moves a checkout that has local changes: your edits show
up in `git status` there. A checkout prepared by an earlier version of this setup
holds the patches as uncommitted changes, so setup reports local changes; if you
made no edits of your own there, remove that checkout and rerun.
`tools/build_native_codegen.ps1` builds the corrected `N64Recomp.exe` and
`RSPRecomp.exe` into `build/native-codegen/`.

To prepare inputs entirely on Windows, supply your own ROM and a copy of the
local US reference files, `functions.toml` and `addresses.json`. The first
contains original section, function and relocation metadata. The second preserves
defined ELF symbol names, addresses and aliases for original data imports. Both
identities are recorded in `dependencies.lock.json`. These files stay local.
Distribution of reusable reference metadata for a fresh Windows checkout is a
post-Alpha 5 task; this release does not claim ROM-only Windows source setup
without those references.

In the same Developer PowerShell, run:

```powershell
.\build\python-tools\Scripts\python.exe tools/generate_local.py --player --stage inputs --rom C:\path\to\your-rom.z64 --reference-dir C:\path\to\us-references
```

The default reference directory is `inputs/us-references/`. The tool builds
the pinned decompilation's standalone ROM decompressor on Windows when it needs
to create `deps/banjo-tooie/decompressed.us.z64`. It verifies the original and
decompressed checksums, writes the selected function symbols, overlay slots
and named original data imports to `config/`, and invokes native RSPRecomp for
audio. A new original data import uses the existing address table and
`config/guest_data_names.toml`.

If you already have the matching original ELF, use a **new** reference directory
and add `--reference-elf C:\path\to\banjotooie_decompressed.elf` to the same
command. Native N64Recomp exports the function metadata, and the setup extracts
the defined symbol addresses. The setup validates both files before publishing
the directory. The resulting pair can be reused without the ELF.

For a first setup with only the ROM and no reference files or matching ELF,
the pinned decompilation can build that ELF on Linux or in WSL. Keep the
checkout on a drive accessible by both systems, then run:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build git python3-venv python3-dev zlib1g-dev libfmt-dev libtoml11-dev gcc-mips-linux-gnu
cd /mnt/c/path/to/checkout
python3 tools/generate_local.py --player --stage decomp --rom /mnt/c/path/to/your-rom.z64 --jobs 8
```

Run the Windows inputs command afterward with a new reference directory.
It finds the ELF at `deps/banjo-tooie/build/us/banjotooie_decompressed.elf`.
Each run keeps its logs in a new `player-*` directory under `.local-evidence` or the supplied `--evidence` directory. You can repeat the same command.

## Configure

In x64 Developer PowerShell at the repository root:

```powershell
$checkout = (Get-Location).Path.Replace('\', '/')

cmake --preset windows-dev `
  -DPython3_EXECUTABLE="$checkout/build/python-tools/Scripts/python.exe"
```

The default decompressed ROM input is `deps/banjo-tooie/decompressed.us.z64` and
the default generator is `build/native-codegen/N64Recomp.exe`;
`TOOIE_GUEST_ROM` and `TOOIE_GUEST_N64RECOMP` can select others. The build
compiles the N64ModernRuntime and RT64 checkouts that dependency setup prepared;
rerun dependency setup after a change to `dependencies.lock.json` or a
maintained patch. Configure creates the ordinary build graph; when the
original translation is absent, it translates that input once to discover its
source-file list. Subsequent original and patch translation use dependency edges.
There is no per-owner guest preparation or approval stage in the player build.
The player has one fixed composition. Old bring-up options are not feature
selectors; a cached request to disable a required component must be removed.

If this build directory previously selected the old engine, explicitly set
`-DTOOIE_NATIVE_HOST=OFF -DTOOIE_PERSISTENT_RUNTIME_EXPERIMENT=OFF` when migrating
its configuration. Requests for an old engine fail rather than select a hidden
fallback. Keep the existing working player and evidence before changing a build.

## Build

The native target is `TooieBaseline`; its player output is
`build/windows-dev/baseline/player-bin/BanjoTooieScurvyDogPort.exe`.

```powershell
cmake --build --preset windows-dev
```

Ninja compiles the maintained guest C to MIPS objects, links `guest/patch/boot.elf`,
runs N64Recomp, embeds the resulting image and compiles its native translation.
`guest/original/` holds the separate original translation. Clang depfiles track
included headers. Edit an existing guest body and rebuild; add new translation
units in `cmake/GuestSources.cmake`, using its common flags and include paths. Private function/data
placement belongs to the compiler and linker. Native code reads no private guest
state; issue reports receive values through `include/frame_report.h`.

The build copies the required DLLs beside the player. A successful compile and
link do not establish gameplay acceptance.

## Tests and local play

The `windows-dev` player configuration has no tests (`BUILD_TESTING` is OFF).
The supported regression tests have their own opt-in configuration,
`windows-tests`, which builds the same player and every test executable in
`build/windows-tests`:

```powershell
cmake --preset windows-tests `
  -DPython3_EXECUTABLE="$checkout/build/python-tools/Scripts/python.exe"
cmake --build --preset windows-tests
ctest --preset windows-tests
```

It uses the same `build/native-codegen/N64Recomp.exe`. `ctest --preset windows-tests -N` lists
the tests and `-R <name>` selects them. `baseline_ipl3_boot_state` is configured
only when `TOOIE_BASELINE_LOCAL_ROM` names a local original ROM. These checks
cover their declared runtime, input, rendering, save or startup behavior; they
do not establish gameplay acceptance.

The old `TOOIE_QUALIFICATION` graph is retired. Historical operation-fixture
sources remain in the repository, but their old object, layout and receipt
bindings are not a supported build route or a requirement for editing guest C.
The current player does not inherit past fixture results merely because those
files remain on disk.

For manual testing, use a disposable profile. Starting without QA arguments
uses the real player profile.

```powershell
.\build\windows-dev\baseline\player-bin\BanjoTooieScurvyDogPort.exe `
  --profile-dir build\qa-profile --rom <your-ROM> --seconds 120
```

No old-engine executable or Practice route is a fallback for this player.

## Packaging and platforms

`tools/package_player.py` and `release/player-windows-files.json` define the
Windows package. The `receipt`, `package` and `verify` commands require a clean
committed checkout and a current ordinary build. They check that the executable
embeds that build's `guest/patch/boot.bin` and that the package matches the file
allowlist. Version and guest identity must match the manifest; an existing
executable is not a release receipt.

From a reviewed clean release commit, in x64 Developer PowerShell:

```powershell
.\build\python-tools\Scripts\python.exe tools/package_player.py receipt
.\build\python-tools\Scripts\python.exe tools/package_player.py package --output-dir dist/alpha5
.\build\python-tools\Scripts\python.exe tools/package_player.py verify --output-dir dist/alpha5
```

The expected archive is `BanjoTooieScurvyDogPort-Alpha5-Windows-x64.zip`, with
its `.sha256` file. The archive contains the executable, its three runtime DLLs,
player instructions, release notes, licenses/notices and `package-manifest.json`.
Extract it into an empty folder, check every manifest hash, and keep all files
together. Packaging does not upload a release or create a Git tag.

A local candidate assembled before the source commit must identify its source
as an uncommitted snapshot. ZIP integrity, a tested executable and owner approval
do not turn that snapshot into a clean-commit release receipt. Complete the
reviewed source commit and normal receipt/package/verify sequence before public
publication; do not bypass the clean-source requirement or stage unrelated work.

Keep all required third-party notices. Never distribute the ROM, loose generated
game material, saves, profiles, raw logs or build/debug artifacts. The executable
necessarily embeds the translated program and its selected patch image.

The retained `linux-dev` preset needs independent Linux qualification. Windows
success does not establish Linux acceptance. The retired macOS preset did not
build this engine; macOS is not currently supported.
