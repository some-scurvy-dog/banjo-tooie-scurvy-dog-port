Banjo-Tooie: Scurvy Dog Port 0.1.0-alpha.5 - Windows x64
================================================

Unofficial alpha release.
See RELEASE_NOTES.md for changes, validation limits and follow-up work.
The game is not included; you need your own copy.
There is no installer.

START
1. Extract the whole ZIP to a folder and keep its files together.
2. Run BanjoTooieScurvyDogPort.exe. If Windows reports a missing DLL, install the
   Microsoft Visual C++ x64 Redistributable:
   https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist
3. When asked, choose your NTSC-U 1.0 big-endian .z64 ROM.
   Supported ROM SHA-256:
   9ec37fba6890362eba86fb855697a9cff1519275531b172083a1a6a045483583

SAVES AND SETTINGS
Stored in %LOCALAPPDATA%\BanjoTooieScurvyDogPort
The first time this version starts and that folder does not exist yet,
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
Settings: Escape (keyboard) or Back (controller).
Keyboard:   WASD move, J = A, K = B, Space = Z, Enter = Start,
            arrow keys = C buttons, Q = L, E = R.
Controller: left stick moves, A = A, B = B, Start = Start,
            left trigger = Z, left/right shoulder = L/R,
            right stick = C buttons.
The selected controller works for gameplay while another window has focus.
Keyboard input, menu navigation and binding capture require game-window focus.
Controls has an optional "Talon Trot: press Z again to stop" checkbox, off by
default. Enter Trot, release Z, then press Z again to stop. Enabling during Trot
applies on the next fresh entry; disabling restores hold-Z at the next game
input/state check. No restart is needed.

FUNCTION KEYS
F4 writes a local issue report. F6 is a 2x hold-to-fast-forward binding;
release it to resume normal speed. Audio is suppressed during acceleration.
F3 diagnostics are absent. F5 and F7-F12 have no built-in utility action.
Restoring F3 and simplifying shortcuts are follow-up work, not included here.

VIDEO
Output rate defaults to Original. Output rate, resolution scale, widescreen, gameplay aspect,
VSync and fullscreen changes apply during play. Gameplay aspect has fixed ratios
and Fit window (16:9–32:9), which follows the drawable window size on resize.
Widescreen On/Off overrides the original game's option; Use game setting follows
that option. Gameplay aspect applies when the game is wide. Cutscene aspect
also applies during play, without restarting.
Default (Original) is the former Current choice.

TEXTURE PACKS (EXPERIMENTAL, UNTESTED)
Place RT64 .rtz packs in %LOCALAPPDATA%\BanjoTooieScurvyDogPort\mods and restart.
Only texture replacements are supported; code mods and ROM patches are not.
Untested in this release: in-game texture replacement has not been checked.

AUDIO
Master volume controls all game audio; Music volume controls music. Both
default to 100% and are saved with your settings.
Mute Talon Trot movement sound is optional and applies to the next movement sound.

KNOWN ISSUES
- The backpack shadow can appear detached in some situations.
- The warp menu can jitter while it opens.
- Deferred: a shadow issue on the tent slope and the Clockwork view.
- Texture packs are untested.
- The full game has not been verified start to finish.

Report problems:
https://github.com/some-scurvy-dog/banjo-tooie-scurvy-dog-port/issues
Press F4 as soon as the problem appears. It marks player.log and saves bounded
recent rendering evidence to issue-evidence-*.jsonl in the profile folder.
F4 does not take a screenshot or video; record visual problems separately.
Include the version, marker number, scene, settings and reproduction steps.
Share only a short reviewed log excerpt with personal paths removed. For private
delivery, email somescurvydog@gmail.com with the issue number and game version.
Keep issue-evidence-*.jsonl local; it can contain game-derived rendering data.
Never attach ROMs, saves, the whole profile, generated game files or raw logs.

License: LICENSE. Third-party notices: THIRD_PARTY_NOTICES.md and
third_party/notices. Unofficial; not affiliated with Nintendo, Rare or
BanjoRecomp. AI tools generated substantial portions of the code.
