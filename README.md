# Banjo-Tooie: Scurvy Dog Port

A Windows port of Banjo-Tooie, a static recompilation using
[N64Recomp](https://github.com/N64Recomp/N64Recomp) and
[RT64](https://github.com/rt64/rt64). This is an alpha.

**This project is not affiliated with [BanjoRecomp](https://github.com/BanjoRecomp/BanjoRecomp).**

## AI disclosure

**AI tools generated substantial portions of this project's code.** The project
owner directs development and tests the game. Respect upstream projects' policies
on AI-generated contributions.

## Play

Download the latest ZIP from
[Releases](https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/releases),
extract the whole folder and run `BanjoTooieScurvyDogPort.exe`. Choose your ROM
when asked. The [player guide](docs/PLAYER_GUIDE.md) covers controls, settings,
saves and troubleshooting. Released packages may precede the source changes here.

Alpha 6 includes a pre-game launcher with controller setup
and a texture pack list. For local builds, [Building the Windows player](docs/BUILDING.md)
explains the setup command and the required original symbol files.

Only the NTSC-U 1.0 big-endian `.z64` ROM with this SHA-256 is supported:

```text
9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583
```

Windows x64 is the supported player platform.
Linux source is retained but needs its own build and runtime qualification.
macOS is not supported by this engine.

## Alpha 6.0

The Windows x64 build uses version `0.1.0-alpha.6`. Back up your saves before
upgrading. See the [release notes](docs/RELEASE_NOTES.md) for changes and limits.

- Set up controllers and texture packs before starting the game.
- [RecompLauncher](https://recomplauncher.com/game/banjo-tooie-scurvy-dog-port)
  users can select their own USA 1.0 ROM in Easy Setup. Check that the
  installed version is `0.1.0-alpha.6` before using these instructions.
  Managed play uses a separate save folder.
- Turn on optional right-stick camera control without replacing saved bindings.
- Review unsaved progress warnings before quitting or returning to the launcher.
- Use F3 for Details and F4 for a local issue report.

See [Building from source](docs/BUILDING.md) for prerequisites and build instructions.

## Credits and license

Built on [N64Recomp](https://github.com/N64Recomp/N64Recomp),
[N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime), RT64 and the
[Banjo-Tooie decompilation](https://github.com/Mr-Wiseguy/banjo-tooie). Their
contributors are credited for their work. They have no association with or
endorsement of this project. Other libraries are listed in
[third-party notices](THIRD_PARTY_NOTICES.md).

Project code is [GPL-3.0-only](LICENSE); dependencies keep their own licenses.
See [Contributing](CONTRIBUTING.md) for reports and proposed changes.
