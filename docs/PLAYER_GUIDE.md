# Banjo-Tooie: Scurvy Dog Port player guide

For the maintained Windows x64 player. Scurvy Dog Port is unofficial and the
game is not included. Released ZIPs may precede the current source changes.

## Install and first launch

1. Download the ZIP from
   [Releases](https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/releases)
   and extract all of it into one folder. Keep the files together; there is no
   installer.
2. Run `BanjoTooieScurvyDogPort.exe`. If a DLL is missing, see
   [Troubleshooting](#troubleshooting). Never download individual DLLs from other sites.
3. In Alpha 6, select **Import ROM** in the launcher, then
   **Play**. Alpha 5 opens the ROM picker directly. Only the NTSC-U 1.0 big-endian
   `.z64` image with this SHA-256 is supported:

```text
9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583
```

Other regions, byte orders and modified ROMs are not supported, and renaming a
file does not convert it. To check a file in PowerShell:

```powershell
(Get-FileHash -Algorithm SHA256 'C:\path\to\your.z64').Hash.ToLowerInvariant()
```

## Profile, saves and logs

By default, saves, settings, logs and a copy of your ROM live in
`%LOCALAPPDATA%\BanjoTooieScurvyDogPort`. Back up the `saves` folder before
switching versions. Progress depends on the game's own saves.

Alpha 6 also offers two ways to keep a separate profile.

- **Portable** — Extract the whole package into a new writable folder. Before
  first launch, put an empty `portable.txt` beside the EXE. That folder holds
  your profile, including the saved ROM. Back it up before updating. Moving
  or deleting the marker changes where the game looks for your progress.
- **RecompLauncher** — In Easy Setup, select your original USA 1.0 `.z64`
  file. Setup checks the complete file. Keep it in place outside the game's
  folder. If you move it, select it again. **Play** opens the port's built-in launcher
  with your ROM ready. Choose **Play** there to start the game. Use
  launcher-managed shortcuts for play time and automatic save copies.
  Direct shortcuts skip the RecompLauncher app and open the same built-in
  menu with the same managed profile. Recreate a direct shortcut if you move the game or ROM.

RecompLauncher supplies a separate data folder (normally `recompdata` in the
game folder), even if `portable.txt` exists. The launcher can change internal
resolution and windowed or fullscreen mode. Close the game before changing
those settings or restoring a backup. The launcher's local save copies cover
`saves` and `tooie_imgui.json`, including bindings. Keep your own ROM and
texture packs separately.

**Upgrading from standalone play?** Your existing saves stay in your
standalone profile. RecompLauncher does not import them automatically.
Start the game the same way as before to continue with those saves.

In Alpha 6.1, you can manage texture packs and enable **Detailed F4 reports**
before Play in either profile. When you start through RecompLauncher, use
Easy Setup to change the ROM. The built-in **Managed ROM** row is read-only.

A problem with a selected folder stops startup. The game won't quietly switch
to another profile. Close other copies before playing. If you see a message
about an incomplete or changed save, preserve the main file, backup and any
temporary files together. Check which copy is complete before trying again.

After startup opens `player.log`, the previous log is `player-previous.log`.
An early startup failure may leave an older log. Keep the first error message.
The two older-save options below apply only to the default profile.

### Moving from Alpha 4

Alpha 4 and 4.1 kept their profile in `%LOCALAPPDATA%\BanjoTooieEncore`. The
first time this version starts and `BanjoTooieScurvyDogPort` does not exist
yet, it copies your save and its backup, settings and controls, stored ROM copy
and Alpha 3 import choice from there. Logs and the RT64 cache are not copied.
The Alpha 4 folder is only read and stays as it is. This is a one-time copy;
progress made later in Alpha 4 or 4.1 is not synchronized with this profile.

- Close Alpha 4 or 4.1 first. While it is running, the game says so and copies
  nothing.
- An existing `BanjoTooieScurvyDogPort` folder, even an empty one, is always
  used as it is and nothing is copied into it.
- If copying fails, the message says why and names a folder such as
  `BanjoTooieScurvyDogPort.migrating-1234-1` holding what was copied so far.
  The game never uses it; you can delete it. Starting again retries with a new
  folder. An interrupted copy can also leave such a folder behind.
  If copying keeps failing, report the error. To start a fresh profile instead,
  create an empty `%LOCALAPPDATA%\BanjoTooieScurvyDogPort` folder; old progress
  will not be copied into it, and `BanjoTooieEncore` stays unchanged.

### Bringing over an Alpha 3 save

If your Scurvy Dog Port profile has no save yet and an Alpha 3 save exists in
`%LOCALAPPDATA%\BanjoTooieRecompiled\saves`, Scurvy Dog Port asks once whether to copy
it. **Yes** copies and checks the save; the Alpha 3 file is never changed.
**No** leaves it alone and you are not asked again. Close Alpha 3 first.
Settings, controls and Private Practice states are not carried over.

## Settings

Press Escape or your controller's **Menu** binding to open **Settings**.
Press Escape or your **B** binding to go back. To end a session, choose **Game → Quit game** or
**Game → Return to launcher** and confirm.
The game continues while Settings is open. Close the menu and release held
controls to resume input. Settings apply and save automatically.

Alpha 6 opens a centered, resizable 1600x900 window for both
the launcher and game. Smaller desktops use a reduced 16:9 size that fits the
usable display area. Larger windows show more settings at the same text and row
size; compact windows reduce the layout only as needed.

The launcher and in-game menus use your active controller profile. **A** selects,
**B** goes back, and the **D-pad** and **Move** bindings navigate. Swapping A
and B changes both menus and gameplay. Switch tabs with **L1/R1** on PlayStation
or **LB/RB** on Xbox. The N64 layout uses the profile's **L** and **R** bindings.
You can also use the mouse or the arrow keys, Enter, Escape and Ctrl+Page Up/Page Down.
Left/right cycles choices or adjusts sliders directly. Square toggles use a white
inset for on and an empty black box for off. Resolution retains every integer
value from 1x through 8x. Contextual help sits beside the list on wide windows
and below it on compact windows. Binding capture opens a modal without moving
the underlying rows.
Detached camera, menu pausing and Practice remain unavailable.

**Controls**

- **Setup** selects the controller and its saved profile. To try different
  defaults, choose **New profile layout**, then **Create profile**. This adds
  a new profile and switches to it. **Duplicate profile** copies your current
  bindings instead. You can keep up to 16 profiles per controller. Existing
  profiles above that limit remain available.
- For a USB adapter reported as a different controller, you can choose **N64**
  yourself. Check the C buttons on **Controller** as some adapters need manual
  remapping. A fresh N64 profile leaves **Menu** unbound. Escape still opens
  Settings. Select the profile you play with, then turn on **Use L + Start
  for Menu** on **Setup**. Hold L and press Start. The shortcut follows
  the two actions when you remap them, even if your adapter labels Start
  as Guide. Use two distinct inputs. Each still works on its own.
- **Controller** and **Keyboard** use the same editor. Select an action and slot,
  choose **Change**, release the controls, then press the new input once. It saves
  immediately and returns to **Change**, **Clear** and **Back**. B and Menu
  can be recorded. Escape or the eight-second timeout cancels a pending recording.
- **Reset bindings** resets just the keyboard or the active controller profile.
  **Options** includes a button label setting that changes the displayed names.
- The selected controller can play, navigate and record bindings while another
  window has focus. Keyboard and mouse input require game-window focus.
  On modern controllers, Back, Share or Create opens Settings by default.
- **Toggle Talon Trot** is off by default. When enabled, enter
  Talon Trot, release Z, then press Z again to stop. Enabling it during Talon
  Trot applies on the next fresh entry; disabling restores hold-Z behavior at
  the next game input/state check. No restart is needed.

**Camera**

- **Right-stick camera** starts off. Select your dual-stick controller in
  **Controls → Setup**. DualShock 4, DualSense, Xbox and other SDL controllers
  need separate left and right stick axes. An N64 pad's C buttons do not
  count as a second stick.
- Turn on **Right-stick camera** without changing profiles. In the normal
  follow view the stick controls the camera. Your C buttons and keyboard
  controls still work. The stick keeps its C actions for Z combinations
  such as firing eggs. A custom modifier or non-C action assigned directly
  to the stick takes priority. The Camera page explains conflicts.
- Center the stick after enabling the camera or changing profiles. In the
  follow view, move it left or right to turn, up to zoom in and down to zoom
  out. You can move closer than the first C-down preset. The game can
  restrict turning or lock zoom, including near the village start.
- **Camera sensitivity** sets turn and zoom speed from 1 to 10 (default 3).
  **Camera deadzone** filters stick drift (default 5%). The game also
  ignores the first 20% of each remaining axis. Neither setting changes
  walking or first-person aim. Each camera axis can be inverted separately.
- Horizontal input also turns the camera in flight, swimming and climbing
  views. These views keep their own height and distance controls. Digital
  C buttons and recenter take priority.
- First-person aiming has separate settings.

**Video**

- **Fullscreen** checkbox (borderless desktop), **Resolution scale** (1x–8x),
  **Output rate** (Default (Original), Original, Display or Manual, 20–360 Hz),
  **Widescreen**, **Gameplay aspect**, **Cutscene aspect** and **VSync**.
- Resolution, output rate, widescreen, gameplay aspect, VSync and fullscreen apply during
  play. **Gameplay aspect** offers fixed ratios and **Fit window (16:9–32:9)**,
  which follows the drawable window size as it resizes within that range.
  Widescreen **On/Off** overrides the original game's option. **Use game setting**
  follows that option. Gameplay aspect applies when the game is wide.
  **Cutscene aspect** changes also apply during play, without restarting. If fullscreen
  cannot change, the menu shows an error and keeps the actual window state.
- Default (Original) uses the game's original output rate. This label replaces
  Current; it does not change an existing output-rate choice.

- **Audio:** **Master volume** controls all game audio; **Music volume** separately controls music. Both default to 100% and are saved with your settings. Setting Master volume to 0 silences audio without pausing playback.
  **Mute Talon Trot movement sound** is off by default. Changes apply
  on the next movement sound, without restarting. Long-legged and stilt movement
  sounds are unchanged.

### Texture packs (experimental)

In Alpha 6, choose **Mods** before **Play**. **Import texture pack**
copies a local `.rtz` archive into the profile's `mods` folder. The archive needs
`rt64.json` at its top level. Existing files are never replaced. You can also
use **Open mods folder**, add files yourself and choose **Refresh list**.

Select a pack to enable or disable it, move it up or down, or change **HD
textures** if the pack provides that setting. The first enabled pack takes
priority when two packs replace the same texture. Changes apply at game start.

If Play reports an unsupported pack or missing dependency, disable the pack
that requested it or repair the files, then refresh and try again. Code mods,
ROM patches and custom game modes are unsupported. Check any read or save error
before editing the list. A successful import does not confirm that a replacement
appears in the game. Check a scene the pack changes at a resolution that
shows the added detail.

Alpha 5 has no pack menu. Close the player before adding or removing
`.rtz` files in the profile's `mods` folder, then restart.

## Default controls

| Game input | Keyboard | Controller |
| --- | --- | --- |
| Move | W / A / S / D | Left stick |
| A / B | J / K | Bottom / left face buttons (Cross / Square or A / X) |
| Z | Space | Left trigger |
| Start | Enter | Start / Options |
| L / R | Q / E | Right stick click / right trigger |
| C Up / Down | Up / Down arrows | Right / left bumper (R1 / L1) |
| C Left / Right | Left / Right arrows | Top / right face buttons (Triangle / Circle or Y / B) |
| Settings | Escape | Back / Share / Create |

These are the Alpha 6 defaults for new dual-stick profiles. The right
stick also operates the four C directions when camera control is off.
Saved profiles keep their bindings. **Reset bindings** applies the new
defaults to the selected profile only. Recognized N64 mappings retain
their B button, L/R shoulders and digital C directions. If you need to
restore an unbound menu action, use the mouse or keyboard in **Controls → Controller**.

## Function keys

- **F4:** mark a graphics issue and request the local report described below.
- **F6:** hold for 2x fast-forward; release to return to normal speed. Audio is
  suppressed while accelerated. A controller binding in **Controls** also
  works during gameplay while another window has focus. Keyboard shortcuts
  require game-window focus.
- **F3:** toggle **Details** in Alpha 6. **Presented FPS** counts
  successful frame submissions to the swap chain. The display also shows render
  calls and controlled-player updates per second. None measures physical monitor
  refresh. Position, speed, facing, state, form, grounded and slope values are
  sampled after contact and form updates, before a deferred callback. Values
  can still change later in the frame. Missing or stale data shows **--**.
  **Last air rise / drop** appears after you leave the ground and make contact
  again. Rise is how far the highest sampled Y was above your takeoff height.
  Drop is how far it was above your return height. Both contact samples count.
  The display clears the pair on a new flight or a break in tracking. It
  cannot distinguish water from dry ground or predict damage.
  Advanced practice measurements such as seam and landing distance remain
  unavailable. Alpha 5 has no Details display.
- **F5 and F7-F12:** no built-in utility actions in this player. Old save-progress,
  cutscene and practice shortcuts are not supported here. A key explicitly bound
  to an ordinary game action still follows that binding.

## Known issues

- The backpack shadow can appear detached in some situations.
- The warp menu can jitter while it opens.
- Deferred: a shadow issue on the tent slope and the Clockwork view.
- Texture pack results depend on the scene, pack contents and resolution.
- The full game has not been verified start to finish.

## Troubleshooting

| Problem | First check |
| --- | --- |
| Missing `SDL2.dll`, `dxcompiler.dll` or `dxil.dll` | Extract the complete official ZIP again into an empty folder. |
| Missing `MSVCP140*` or `VCRUNTIME140*` | Install the [Microsoft Visual C++ x64 Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist). |
| D3D12 or DXGI entry point missing | Check your Windows version and graphics driver. Keep the exact error message. |
| ROM not accepted | Check the `.z64` format and the SHA-256 above. |
| "Already using" message | Another copy of Scurvy Dog Port is running; close it. |
| Profile folder refused | Move the unrelated files out of `%LOCALAPPDATA%\BanjoTooieScurvyDogPort`. |
| Alpha 3 progress missing | The save is only offered while the Scurvy Dog Port profile has no save. Your Alpha 3 file is still in its original folder. |
| Alpha 4 progress missing | It is copied only while `%LOCALAPPDATA%\BanjoTooieScurvyDogPort` does not exist. Your `BanjoTooieEncore` folder is unchanged. |
| Pack blocks Play | In Mods, disable the pack named in the message. If necessary, close the player, move that pack out of the active profile's `mods` folder and restart. |

## Returning to the launcher

During ordinary play **Settings → Game → Return to launcher** ends the current
session. Save in the game first. After closing the game and its files, the
player reopens its built-in menu with the same profile. This also works
when you start through RecompLauncher. To end the session and return to
the external app, choose **Quit game** instead. Both in-game menu actions
ask for confirmation with **Cancel** selected. You can also press Back or
Escape to cancel. Unsaved progress is lost if you confirm.

## Reporting a problem

Report reproducible problems in the
[issue tracker](https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/issues).
Include the version, Windows version, GPU and driver, controller, settings,
where it happened and steps to reproduce. With the game focused, press plain
**F4** promptly after a problem. The marker in `player.log` and the report
file have separate success messages. A game binding on F4, including
fast-forward, or a binding capture takes precedence.

- Development builds save a small `issue-summary-*.jsonl` by default. It covers
  up to the preceding ten seconds of available observations. Use **Settings →
  Game → Open report folder** to find it.
- For rendering detail, turn on **Detailed F4 reports** in that tab **before
  Play**, reproduce the issue and press F4. Collection can affect performance.
  This session-only option cannot recover older detail. The detailed files use
  `issue-evidence-*.jsonl`, which Alpha 5 also uses.
- F4 takes no screenshot or video. Wait for the current file to finish before
  requesting another. Development builds allow up to 32 reports per run.

Include the marker number if available. Share only a short reviewed log excerpt with personal
paths removed. For private delivery, email **somescurvydog@gmail.com** with the
issue number and game version.

Keep both kinds of report local. They can contain game-derived information.
Never upload the whole profile, ROMs, saves or generated game files. A report
cannot establish that every draw was captured.
