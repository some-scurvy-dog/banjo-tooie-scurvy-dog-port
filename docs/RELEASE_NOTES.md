# Release notes

## Alpha 5 — 0.1.0-alpha.5

Status: owner-playtested release candidate; local packaging precedes publication.
Published downloads and dates are listed on
[GitHub Releases](https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/releases).

### What changed

- One maintained Windows player, with game behavior and rendering patches in
  guest C and actual PC/runtime services in native code.
- Ordinary guest compilation, linking, N64Recomp translation and direct table
  registration replace the old per-owner player preparation and approval stages.
- Native Windows N64Recomp/RSPRecomp and ROM preparation with reusable local
  reference files. A first source setup without those references still needs
  the documented Linux/WSL reference-generation route; improving that is deferred.
- Camera/aspect and projection handling, model/particle/weather identities,
  map-water precision, HUD/text and transition rendering have been revised.
- Overlay load/move/unload handling, guest scheduling, VI timing and audio
  task services retain the operations Tooie needs.
- F4 issue reports and an off-by-default scripted QA report option remain available.

### Validation and limits

The candidate's player and test builds completed, and the registered 75-test
suite passed. The owner subsequently played the candidate and accepted it on
November 29, 2026. This is not a full-game playthrough, an exhaustive visual
comparison, or qualification on every GPU/controller.

Known issues: warp-menu opening jitter; occasional detached backpack shadow;
the tent-slope/Clockwork shadow issue; untested texture packs. See the
[player guide](PLAYER_GUIDE.md) for controls and reporting.

The current player has F4 issue reporting and a default F6 2x fast-forward hold.
F3 diagnostics are absent. F5 and F7-F12 have no built-in utility action in this
player. User-assigned gameplay bindings are separate.

### After Alpha 5

- Restore a useful F3 diagnostics display and remove unwanted utility shortcuts,
  including reviewing the currently active F6 hold. Keep F4 issue reporting.
- Improve the frontend, settings organization, navigation and controller usability.
- Improve source readability without changing game behavior or guessing names
  for original functions whose purpose is unknown.
- Fix the deferred warp-menu and shadow issues; revisit historical gameplay,
  performance and quality-of-life requests against the current player.
- Make a fresh Windows source checkout work with the user's ROM and distributed
  reference metadata, without requiring WSL. Do not include game code/assets.

These are follow-up tracks, not features promised in the Alpha 5 package.
Historical work on retired player engines does not imply those features are
available in this release. No schedule is claimed here.
