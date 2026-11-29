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

Only the NTSC-U 1.0 big-endian `.z64` ROM with this SHA-256 is supported:

```text
9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583
```

Windows x64 is the supported player platform.
Linux source is retained but needs its own build and runtime qualification.
macOS is not supported by this engine.

## Alpha 5

Alpha 5 (`0.1.0-alpha.5`) is the current release candidate. 
See the [release notes](docs/RELEASE_NOTES.md) for the changes, known issues and follow-up priorities.

- Game and rendering patches are maintained in guest C, with native PC services
  for input, audio, saving and Tooie's relocated overlays.
- The player uses the ordinary compile, link and N64Recomp build path.
- Rendering work covers camera/aspect handling, model and effect interpolation,
  weather, map water, HUD/text and transitions.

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
