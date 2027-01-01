# Building the Windows player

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

## Build with one command

In an **x64 Developer PowerShell** at the repository root, supply the ROM
and your local US reference pair (`functions.toml` and `addresses.json`).

```powershell
.\tools\setup_windows.ps1 -Rom 'C:\path\to\your-rom.z64' -ReferenceDir 'C:\path\to\us-references'
```

The script checks the developer environment and ROM before downloading
dependencies. It creates or reuses `build/python-tools`, installs the Python
tools there, prepares the selected dependencies and native generators, then
prepares inputs and builds `windows-dev`. The default reference directory
is `inputs/us-references`. If you have the matching original ELF instead,
pass `-ReferenceElf 'C:\path\to\banjotooie_decompressed.elf'` and choose a
new reference directory. A ROM alone cannot supply the original symbols.

The public tools job in `.github/workflows/source-checks.yml` checks the
generator without private game inputs. A successful tools job does not
establish that a player has built or run. For the separate regression
suite use the `windows-tests` preset below.

## Prepare dependencies and game inputs manually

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

### Choosing checks

Start with the behavior that should change. Use the [change index](ARCHITECTURE.md#2-where-to-make-a-change)
to find the affected code and related checks. For example, in a configured test build,
check menu navigation and the input that drives it with

```powershell
cmake --build --preset windows-tests --target ui_menu_test frontend_input_test baseline_input_host_test
ctest --preset windows-tests -R '^(ui_menu|frontend_input|baseline_input_host)$' --output-on-failure
```

| Change | What would show it works? |
| --- | --- |
| Menu or controller | Check the intended action and the action it must suppress. For example, Cancel should dismiss the quit prompt once and leave Settings open. Virtual input cannot establish physical stick feel. |
| Camera | Check the input mapping and `ordinary_stick` separately. The `zoom` route below checks that camera distance decreases, increases, then decreases again before C-down takes over. Scripted camera axes bypass the physical controller mapping. |
| Profiles or saves | Check `baseline_player_startup` with disposable data, including failure paths. For persistence, change a known value and verify it after reopening. A clean exit alone cannot show that it was saved. |
| Visual changes | Compare the affected view at the same settings, size and game state. Hidden runs cannot show clipping or alignment. |

Use a broader run when shared behavior is affected. Keep results tied to the build
that produced them. A documentation-only edit needs a wording and link check.

### Manual play

For manual testing, use a disposable profile. Starting without QA arguments
can open a real default, portable or launcher-managed profile.

```powershell
.\build\windows-dev\baseline\player-bin\BanjoTooieScurvyDogPort.exe `
  --profile-dir build\qa-profile --rom <your-ROM> --seconds 120
```

No old-engine executable or Practice route is a fallback for this player.

### Repeatable movement checks on Windows

Use the development player, the US 1.0 ROM and a copy of a closed 2,048-byte
EEPROM save. These routes load Save 1 at the normal Jinjo Village entrance
with Banjo and Kazooie together. The save must have the moves being tested.
Each launch uses a new private QA directory under `local/scratch/game_tests/`.
Scripted tests force the session's master volume to zero before playback.
The runner requires the player's mute confirmation and rejects older builds
without it. The audio queue runs normally with silent samples. This does
not change saved volume or Windows sound settings.
Shown QA sessions require Windows display `\\.\DISPLAY2` and refuse placement
elsewhere. Use `--hidden` for unattended movement checks without selecting a
monitor. Leave physical controls alone during a run. An interruption or a
different start makes the case incomplete.

```powershell
$qa = @('--rom', 'C:\games\my-rom.z64', '--seed', 'C:\qa\save-copy.bin',
        '--seconds', '85', '--rate', 'original', '--hidden')
python -B tools/dev/game_test.py @qa --input-script tools/dev/routes/jump.tape --game-test jump --repeat 2
python -B tools/dev/game_test.py @qa --input-script tools/dev/routes/no_jump.tape --game-test jump --expect-failure missing_jump
```

For the full set of 13 cases run
`python -B tools/dev/game_test.py @qa --check-all`. This always keeps the
window hidden. It stops on the first unexpected result or incomplete
measurement and prints each private receipt location. Allow 85 seconds
per launch on slower machines, and use `--repeat 2` for a second cold run
of every case. Each fresh folder can contain a 32 MiB ROM copy.
The full run includes the intentional no-A control, both Talon Trot
modes, a tunnel round trip and the blue egg check. Ensure the save meets
all the prerequisites below.

The first command records the delivered actions and runs the replay in a
second cold process. The second command is a negative control. It accepts
a missing jump only after verified neutral input and stationary play at the
same start. Hidden mode needs a real Windows graphics session, SDL window
and RT64 device. It uses SDL's default placement unless the caller explicitly
sets `TOOIE_REQUIRED_DISPLAY_NAME` to `\\.\DISPLAY2`. Only a new, empty QA
profile is accepted. The game checks window visibility during the run and
never requests fullscreen. For a visual comparison remove `--hidden` and
use Display 2. A hidden run gives no screen or display-latency evidence.
For a single visible measured case, remove `--hidden` and add `--show-details`
to request the usual F3 panel when the action begins. This exercises the
display without simulating a physical F3 key. Leave input to the script.
Use `--api d3d12` or `--api vulkan` for an explicit backend.
Use `--rate display` in place of `--rate original` to check the other output
rate. Each `receipt.json` records the selected renderer, input identities,
game result and shutdown checks. Keep the profiles, ROM, saves and logs private.

| Tape under `tools/dev/routes/` | `--game-test` | Required result |
| --- | --- | --- |
| `no_jump.tape` | `neutral` | Remain grounded at the start. |
| `jump.tape` | `jump` | Rise, descend and land without a special move. |
| `crouch.tape` | `crouch` | Hold Z without C Up, then stand with the same blue egg count. |
| `egg.tape` | `egg` | From crouch, fire forward and spend exactly one blue egg. |
| `walk.tape` | `walk` | Move, stop, turn, move again and stop on the ground. |
| `roundtrip.tape` | `roundtrip` | Walk through the tunnel to Spiral Mountain and back, regain control each time and stop after walking forward. |
| `flip.tape` | `flip` | Execute the Flap Flip update and complete the arc. |
| `buster.tape` | `buster` | Jump, dive as Beak Buster, make contact, rebound and land. |
| `trot.tape` | `trot` | Travel in Talon Trot while holding Z and return to rest. |
| `trot_toggle.tape` | `trot --toggle-trot` | Travel after releasing Z and exit on the next Z press. |
| `orbit.tape` | `orbit` | Turn both ways, respect the entrance zoom lock and let C-right win. |
| `zoom.tape` | `zoom` | Leave the entrance, move the camera through both distance ranges and return control to C-down. |

The tunnel route requires a save with the Klungo fight already cleared.
Give it 85 seconds. It checks both real map arrivals, renewed player
lifetimes and movement after each load. With `--repeat`, the runner also
compares the ordered button and signed stick changes consumed by the game,
including both map invalidations when crossing the tunnel. A held value
can last for different numbers of updates. This is a native port check,
with no guarantee of frame-for-frame emulator movie synchronization.

For the egg and crouch routes select blue eggs and have at least one in
the starting save. The result checks both the move and inventory change.
`blue_hud_returns` is the number of completed calls to the assigned blue egg
slot. The counter may already be visible. This value alone cannot establish
the displayed text, alignment or projectile impact.

The setup uses timed menu input followed by a bounded `await_ready`.
After that gate, `press` and `neutral` count port reads. The game may use a
retained pad across updates. Checks use the guest's button edges, motion and
camera values. No action steers toward a passing result. `--game-test observe`
collects a trace for a new route without scoring movement. Scripts exercise
the game after device mapping. Physical pad feel, pixels, emulator movies
and arbitrary save-state replay require separate evidence.

### Opening audio check on Windows

This unattended route starts a new file in an empty QA directory. It needs
the US ROM and a real Windows graphics session. No EEPROM, menu input or
second monitor is required. Leave `TOOIE_REQUIRED_DISPLAY_NAME` unset for
default hidden placement. An explicit `\\.\DISPLAY2` keeps that display check.
Run these commands from a developer PowerShell in the checkout.
The optional observations are confined to `windows-tests`. The default
player still services the scheduler during the original opening wait.

```powershell
$rom = (Resolve-Path 'C:\games\my-rom.z64').Path
$profile = New-Item -ItemType Directory -Path ("local\scratch\intro-" + [guid]::NewGuid())
$exe = "build\windows-tests\baseline\player-bin\BanjoTooieScurvyDogPort.exe"
try {
    cmake --preset windows-tests -DTOOIE_TEST_OPENING_AUDIO=ON
    if ($LASTEXITCODE) { throw "Opening test configuration failed" }
    cmake --build --preset windows-tests --target TooieBaseline
    if ($LASTEXITCODE) { throw "Opening test build failed" }
    & $exe --profile-dir $profile.FullName --rom $rom --seconds 180 --game-window hidden `
        --input-script (Resolve-Path tools/dev/routes/opening.tape).Path | Out-Null
    if ($LASTEXITCODE) { throw "Opening test stopped" }
    python -B tools/dev/check_opening.py --require-hidden (Join-Path $profile.FullName player.log)
    if ($LASTEXITCODE) { throw "Opening audio check failed" }
} finally {
    cmake --preset windows-tests -DTOOIE_TEST_OPENING_AUDIO=OFF
    if ($LASTEXITCODE) { throw "Could not restore the ordinary test configuration" }
    cmake --build --preset windows-tests --target TooieBaseline
    if ($LASTEXITCODE) { throw "Ordinary test build failed" }
}
```

The checker verifies that the window stayed hidden at creation, during
SDL ticks and before it closed. Omit `--require-hidden` to read archived
visible runs with verified Display 2 placement.

For two early scene changes, the checker compares load and wait intervals.
Audio production is observed before muting. A chunk counts only after
the corresponding silent output is successfully queued.
It requires a positive wait, a new submission from another game worker,
audio retained by SDL, a nonempty queue on return, normal timing and clean
shutdown. A short load can finish between two audio chunks. Results cover
the measured intervals only. Continuous playback and picture-to-music
alignment need separate observations. `--expect-drain` is for archived
unmodified controls. Keep all logs local.

### Local state event example

From the same developer shell, build the optional tool and the trusted
sample. The loader checks use the test build. The gameplay check uses the
ordinary development player and the private inputs above.

```powershell
.\tools\build_native_codegen.ps1 -WithModTool
.\tools\state_mod\build.ps1 -Tag 1
cmake --build --preset windows-tests --target state_mod_test
python -B tools/state_mod/check.py build/windows-tests/baseline/player-bin/state_mod_test.exe --tag 1
python -B tools/dev/game_test.py @qa --input-script tools/dev/routes/jump.tape --game-test jump `
  --state-mod build/state-mod/bt_state_sample.nrm --expect-tag 1
```

For the replacement check, build the sample again with `-Tag 2` and rerun
both checks with tag 2. Leave the player unchanged. Run the jump without
the mod arguments to check that no events arrive. The callback reports
state changes across players and queries the game API version. Only use
the sample you built here. The filename does not authenticate arbitrary
packages. This test does not install mods or enable general code hooks.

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
.\build\python-tools\Scripts\python.exe tools/package_player.py package --output-dir dist/alpha6.1
.\build\python-tools\Scripts\python.exe tools/package_player.py verify --output-dir dist/alpha6.1
```

The Alpha 5 release used `BanjoTooieScurvyDogPort-Alpha5-Windows-x64.zip` and
its `.sha256` file. Keep that published build separate from later development.
The Alpha 6 allowlist adds `recompcontrollerdb.txt` and `recomplauncher.json`
alongside the executable, its three runtime DLLs, player instructions, release
notes, licenses/notices and `package-manifest.json`. Use the intended release
version and its reviewed source before preparing a new package.
Extract it into an empty folder, check every manifest hash, and keep all files
together. Packaging does not upload a release or create a Git tag.

For a local RecompLauncher check, use **Developer tools** → **Add a build**
on a disposable extraction. Run Easy Setup with the USA 1.0 dump. A different
game or a changed byte must fail setup before the player opens a profile.
Set master volume to zero in the disposable managed settings before Play.
Check that the built-in launcher waits for Play and skips the managed ROM
row during navigation. Start the game, confirm Return to launcher, and check
that the same managed profile reopens. Repeat with an argument-only shortcut.
Quit normally and reopen a restored local backup. Check that it includes the
save and bindings and excludes ROMs, logs and caches. The launcher descriptor
and the player must ship together.

A local candidate assembled before the source commit must identify its source
as an uncommitted snapshot. ZIP integrity, a tested executable and owner approval
do not turn that snapshot into a clean-commit release receipt. Complete the
reviewed source commit and normal receipt/package/verify sequence before public
publication; do not bypass the clean-source requirement or stage unrelated work.

Keep all required third-party notices. Never distribute the ROM, loose generated
game material, saves, profiles, raw logs or build/debug artifacts. The executable
necessarily embeds the translated program and its selected patch image.

The `linux-dev` preset is experimental on x86-64. Native host tools use the
selected N64Recomp build, the system C++ compiler and zlib. Guest C requires
MIPS support in Clang and LLD (version 19 preferred). The current portal
file picker needs dbus-1 development files and a working desktop portal.
Use the same private references and ROM. Before staging or stripping a Linux
player, run `python tools/package_player.py check-elf --build-dir build/linux-dev`
with the Python dependencies installed. This checks the actual link directory,
GNU map and embedded patch image. It does not produce a release package.
Windows tests and synthetic ELF checks do not qualify a Linux player. The retired macOS preset did not
build this engine; macOS is not currently supported.
