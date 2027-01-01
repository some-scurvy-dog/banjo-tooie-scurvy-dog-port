# Working on this repository

Banjo-Tooie: Scurvy Dog Port is an unofficial Windows port using N64Recomp and RT64.

## Deliver the requested outcome

- Start with the user's latest request and limits. For implementation, one owner integrates the whole change, runs shared builds and game sessions, and resolves review findings. Make routine choices within scope. Escalate only a genuine blocker, a decision that changes the requested behavior or an action requiring permission.
- When delegation is allowed, give helpers independent work with a clear result and file boundaries. Review the combined change against the original request. Keep investigations and proposals read-only unless implementation is requested.
- Choose [checks that exercise the changed behavior](docs/BUILDING.md#choosing-checks). For a bug, show how the check detects the failure. Broaden coverage when the change affects other paths. Report what changed, what you verified and what remains unverified. A passing build alone cannot establish gameplay or visual quality.
- Do not commit, push, publish a release or launch the game unless the user requests it. Game-test permission covers necessary iterations within the stated limits. Use muted sessions and disposable profiles. Preserve personal saves, bindings and system audio settings.

## Work in the maintained sources

- Before choosing where a change belongs, read [Architecture](docs/ARCHITECTURE.md). Its change index (section 2) names the owner, companions, rebuild and focused checks for each kind of task, and section 8 gives the rules for changing code. [Building from source](docs/BUILDING.md) has the commands, [Player guide](docs/PLAYER_GUIDE.md) the supported behavior, and [Contributing](CONTRIBUTING.md) the contribution policy.
- Edit maintained patches and generators, never their generated outputs or the acquired checkouts under `deps/` (dependency setup, `tools/bootstrap_dependencies.py`, applies the maintained dependency patches as one local commit on each pin; a changed patch means a new `patches.commit` in `dependencies.lock.json`). The `windows-dev` player builds guest sources through `cmake/GuestSources.cmake` and the ordinary graph in `cmake/GuestBuild.cmake`; compiler dependencies and the linker own source changes and private layout. Keep actual shared ABI contracts consistent. Dependency, toolchain and original-input pins change through `dependencies.lock.json` and their maintained patches.
- Use direct control flow, and give new code meaningful names; keep existing original and unknown names as the Architecture naming rules describe (section 1). Keep changes focused; preserve unrelated edits and working saves/settings.
- Reuse the documented local `windows-dev` player build and the opt-in `windows-tests` build for focused checks.

## Keep work and releases separate

- Never commit ROMs, extracted assets, generated game code/data, profiles, saves, credentials, raw logs or local build artifacts. Review the complete proposed file list and diff before publication.
- Keep plans, investigations and handoffs in ignored `local/`. If present, use `local/current.md` to resume work. Link historical records as needed. Old task lists and deadlines grant no authority to start work.
- During packaging, preserve the tested executable and keep subsequent development separate. Verify the allowlist, embedded guest, extracted payload and checksum. A ZIP built from uncommitted sources remains a local candidate. Keep the README, public docs and `release/README.txt` consistent with the selected player.
- Preserve third-party notices and adaptation headers, and disclose AI assistance honestly. Respect upstream contribution policies; this project has no upstream endorsement.
