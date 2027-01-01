# Release notes

## Banjo Tooie: Scurvy Dog Port Alpha 6.1

Windows x64 · `0.1.0-alpha.6.1`

### What changed

- RecompLauncher now opens the built-in launcher with your ROM ready. You can change settings, manage texture packs and return to the launcher during play. Your existing RecompLauncher saves and bindings stay in place.

## Banjo Tooie: Scurvy Dog Port Alpha 6.0

Windows x64 · `0.1.0-alpha.6`

Extract the entire folder before starting. **Back up your saves first.**
A normal Windows launch uses the same profile as Alpha 5. A fresh portable
folder or a launcher-managed data folder keeps a separate profile. See the
[player guide](PLAYER_GUIDE.md) before changing where you play.

### What changed

- Use the built-in launcher to import your ROM, adjust settings and start play.
  Return to launcher and Quit now ask for confirmation during play. Cancel is
  selected first. Only progress the game has saved carries over.
- RecompLauncher Easy Setup verifies the USA 1.0 ROM. Play starts the game
  directly with a separate profile. Keep your original ROM for future starts.
- A selects, B goes back and your D-pad or Move bindings navigate menus.
  Use the bumpers for tabs on modern pads and the mapped L/R buttons on N64.
  **Controls** opens on **Setup**. Create a new profile from a layout to try
  its defaults without replacing your existing bindings. N64 starts with Menu
  unbound and offers an optional L + Start switch that follows remapped buttons.
- Controller fast-forward works during gameplay while another app has focus.
  F6 still requires game-window focus.
- **Change** saves the next input immediately and keeps the editor open.
  You can also remap the selected controller while another window has focus.
- Turn on **Right-stick camera** on a compatible dual-stick pad. Adjust
  sensitivity and deadzone separately from movement. Some game views restrict
  turning or zoom. Digital C buttons remain available.
- Open **Mods** before Play to import, enable and reorder RT64 texture packs.
  Texture support is experimental. General code mods are outside this release.
- Press **F3** for movement and timing details. Press **F4** promptly after a
  problem for a short local report. For a detailed report, enable the option
  in Settings before Play, then reproduce the problem.

### Limits

Controller layouts and texture packs can vary by device and game scene.
Known issues include warp-menu jitter, camera and shadow judder during
high-frame-rate turns, and a small camera adjustment when releasing the
right stick. Try the original frame rate if you notice judder.
Keep a backup of the entire profile. The validation recorded for Alpha 5
below applies only to that version.

## Alpha 5 — 0.1.0-alpha.5

Published on [GitHub Releases](https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/releases).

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

The Alpha 5 player has F4 issue reporting and a default F6 2x fast-forward hold.
F3 diagnostics are absent. F5 and F7-F12 have no built-in utility action in this
player. User-assigned gameplay bindings are separate.

### Priorities recorded at the Alpha 5 release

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
