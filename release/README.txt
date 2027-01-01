Banjo-Tooie: Scurvy Dog Port 0.1.0-alpha.6.1 - Windows x64
=========================================================

Unofficial PC port of Banjo-Tooie. Back up your saves before switching versions.
Default storage uses the same folder as Alpha 5.
See RELEASE_NOTES.md for changes, validation limits and follow-up work.
You need your own copy of the game.
There is no installer.

START
1. Extract the whole ZIP to a folder and keep its files together.
2. Run BanjoTooieScurvyDogPort.exe. If SDL2.dll, dxcompiler.dll or dxil.dll is
   missing, extract the entire ZIP again into an empty folder. For MSVCP140 or
   VCRUNTIME140 errors, install the Microsoft Visual C++ x64 Redistributable
   from https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist
   For D3D12 or DXGI errors, check the Windows version and graphics driver.
3. Choose Import ROM, select your NTSC-U 1.0 big-endian .z64 ROM and choose Play.
   Supported ROM SHA-256:
   9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583

SAVES AND SETTINGS
The default folder is %LOCALAPPDATA%\BanjoTooieScurvyDogPort.
For portable play, create an empty portable.txt beside the EXE before first
launch in a fresh writable folder. Keep that folder private and backed up.
In RecompLauncher, run Easy Setup with your USA 1.0 .z64 file. Keep it in
place for Play. The built-in launcher opens with the ROM ready. Return to
launcher reopens that menu with the same saves and settings in recompdata.
Quit the player before changing settings in RecompLauncher or
restoring a backup. Only the default profile offers the older save imports.

If the default profile is selected and its folder does not exist yet,
your Alpha 4/4.1 save, settings, controls and stored ROM are copied from
%LOCALAPPDATA%\BanjoTooieEncore, which is only read and stays unchanged.
This is a one-time copy; later progress in Alpha 4/4.1 is not synchronized.
Close Alpha 4/4.1 first. An existing BanjoTooieScurvyDogPort folder, even an
empty one, is always used as it is. A failed or interrupted copy can leave
an unused BanjoTooieScurvyDogPort.migrating-... folder; you can delete it.
If your profile has no game save yet and an Alpha 3 save is found in
%LOCALAPPDATA%\BanjoTooieRecompiled\saves, you are asked once whether to
copy it. The Alpha 3 save is never changed.
Alpha 3 settings and practice states are not carried over.
Back up your saves before switching versions.

CONTROLS
Open Settings with Escape or the controller's Menu binding. Menus use your
active profile. A selects and B goes back. Switch tabs with L1/R1 or LB/RB
on modern controllers, or with the mapped L/R actions on an N64 layout.
In Controls > Setup, choose New profile layout, then Create profile to try
defaults without changing your old profile. N64 leaves Menu unbound. Use
Escape or enable Use L + Start for Menu, then hold L and press Start.
In Controller or Keyboard, choose Change, release the controls and press the
new input once. It saves immediately. Escape cancels a pending recording.
Keyboard:   WASD move, J = A, K = B, Space = Z, Enter = Start,
            arrow keys = C buttons, Q = L, E = R.
New dual-stick profiles use the left stick to move. Bottom/left face buttons
are A/B (Cross/Square or A/X). Left/right triggers are Z/R. Click the right
stick for L. Start or Options is Start. Right/left bumpers are C Up/Down.
Top/right face buttons are C Left/Right. The right stick also operates C.
Saved profiles keep their bindings. Recognized N64 pads retain B, L/R and C.
Use the D-pad or Move bindings to navigate. The selected controller works in
gameplay, the launcher and in-game Settings while another window has focus.
The selected controller can also record bindings in the background.
Keyboard and mouse require focus. Each controller can have 16 profiles.
Existing profiles above the limit remain available.
In-game Return to launcher and Quit ask for confirmation. Cancel is selected.
Toggle Talon Trot is off by default. Turn it on under Game or Controls >
Options, enter Trot, release Z, then press Z again to stop. Enabling during Trot
applies on the next fresh entry; disabling restores hold-Z at the next game
input/state check. No restart is needed.

For optional camera control on a dual-stick pad such as DualShock 4,
DualSense or Xbox, turn on Right-stick camera and center the stick. It turns
and zooms the follow camera without changing your bindings. C buttons and
Z combinations still work. Adjust Camera sensitivity and Camera deadzone
without changing movement or aim. Turn horizontally in flight, swimming
and climbing views. Some areas lock the camera or zoom.

FUNCTION KEYS
F4 writes a small local summary. F6 is a 2x hold-to-fast-forward binding.
Release it to resume normal speed. Audio is suppressed during acceleration.
F3 opens Details. Presented FPS counts successful swap-chain submissions.
Render calls and player updates have separate rates. Movement, form and
contact values come from a controlled-player update before its deferred
callback. Last air rise / drop compares the highest sampled height with
the two contact heights on either side of a flight. Both contacts count.
Stale, missing or unsupported measurements show --.
F5 and F7-F12 have no built-in utility action.

VIDEO
Output rate defaults to Original. Output rate, resolution scale, widescreen, gameplay aspect,
VSync and fullscreen changes apply during play. Gameplay aspect has fixed ratios
and Fit window (16:9–32:9), which follows the drawable window size on resize.
Widescreen On/Off overrides the original game's option; Use game setting follows
that option. Gameplay aspect applies when the game is wide. Cutscene aspect
also applies during play, without restarting.
Default (Original) is the former Current choice.

TEXTURE PACKS (EXPERIMENTAL)
Use Mods before Play to import an RT64 .rtz, change pack order or disable a
pack. The first enabled match wins. After manual changes, use Refresh list.
Disable packs with unsupported dependencies before Play. Code mods, custom
modes and ROM patches are unsupported. Results vary by pack and scene.

AUDIO
Master volume controls all game audio; Music volume controls music. Both
default to 100% and are saved with your settings.
Mute Talon Trot movement sound is optional and applies to the next movement sound.

KNOWN ISSUES
- The backpack shadow can appear detached in some situations.
- The warp menu can jitter while it opens.
- Deferred: a shadow issue on the tent slope and the Clockwork view.
- Some texture differences are hard to see at native resolution.
- The full game has not been verified start to finish.

Report problems:
https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/issues
Press plain F4 promptly. It marks player.log and saves issue-summary-*.jsonl
covering up to the preceding ten seconds. For rendering detail, enable
Detailed F4 reports under Settings > Game before Play and then reproduce
the issue. Use Open report folder to find local files. F4 does not take
a screenshot or video. Record visual problems separately.
Include the version, marker number, scene, settings and reproduction steps.
Share only a short reviewed log excerpt with personal paths removed. For private
delivery, email somescurvydog@gmail.com with the issue number and game version.
Keep both report types local, including issue-evidence-*.jsonl. These files
can contain game-derived rendering data.
Never attach ROMs, saves, the whole profile, generated game files or raw logs.

License: LICENSE. Third-party notices: THIRD_PARTY_NOTICES.md and
third_party/notices. Unofficial; not affiliated with Nintendo, Rare or
BanjoRecomp. AI tools generated substantial portions of the code.
