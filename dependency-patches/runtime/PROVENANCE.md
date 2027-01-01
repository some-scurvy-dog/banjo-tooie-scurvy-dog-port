# N64ModernRuntime patches

These patches are project changes to N64ModernRuntime (GPL-3.0) at revision
`ca568b6ad79b9029d14077f0c3ffa757727c5559`. `tools/bootstrap_dependencies.py`
checks out that revision and applies them with `git apply --index`, in the
`n64modernruntime` `patches.series` order in `dependencies.lock.json`. Later
patches to the same file expect the earlier ones. Setup records the result as
one local commit on the pin, the `patches.commit` the lock names; the runtime's
own targets compile that checkout, and no build step rewrites, substitutes or
checks its sources. `dp-freeze.patch` also adds the DP freeze gate header,
`ultramodern/include/ultramodern/dp-freeze.hpp`, which the patched `events.cpp`
and `dp.cpp` and the project's `devices.cpp` include.

| Patch | File | Purpose |
| --- | --- | --- |
| `events-q-vi-lock` | `ultramodern/src/events.cpp` | VI seed/update state under `message_mutex`, released before delivery and callbacks. |
| `events-next-framebuffer` | `events.cpp` | `NextFramebuffer` takes the existing `message_mutex`. |
| `events-dp-freeze` | `events.cpp` | DP completion runs through the DP freeze gate. |
| `events-sp-exception` | `events.cpp` | A failed or unsupported RSP task publishes a terminal stop instead of a quick exit. |
| `events-guest-clock` | `events.cpp` | The VI wait uses the owned guest clock once it is engaged, and raw upstream timing otherwise. |
| `events-startup-join` | `events.cpp` | Joins the VI thread only if renderer setup created it. |
| `events-vi-half-lines` | `events.cpp` | Reads the active mode's `V_SYNC` half-lines under the VI owner's lock. |
| `timer-owned-common` | `ultramodern/src/timer.cpp` | The owned timer worker: request copying, setters, request locking and stop/join. |
| `timer-baseline-setup` | `timer.cpp` | Lifecycle stop action and the pinned clock-alias check. |
| `timer-guest-clock` | `timer.cpp` | Guest time and timer/VI deadlines on `steady_clock`. |
| `timer-guest-elapsed` | `timer.cpp` | Guest elapsed time on the same map as the VI wait. |
| `overlays-unload-exclusive-end` | `librecomp/src/overlays.cpp` | The unload region's end is exclusive, so a section that starts exactly there is kept. |
| `threads-suspended-stop` | `ultramodern/src/threads.cpp` | Keeps a stopped thread's context. A stopped waiter is restarted through its wait queue. |
| `producer-quiescent-cleanup` | `threads.cpp` | Cleanup drain (see below). |
| `threads-lifecycle` | `threads.cpp` | Lifecycle polling and continuous worker ownership (see below). |
| `threadqueue-removal` | `ultramodern/src/threadqueue.cpp` | Equal-priority FIFO insertion and correct removal from a queue. |
| `mesgqueue-lifecycle-wait` | `ultramodern/src/mesgqueue.cpp` | Bounded external-message wait with lifecycle polling. |
| `dp-freeze` | `librecomp/src/dp.cpp`, new `ultramodern/include/ultramodern/dp-freeze.hpp` | DP status and the freeze bit are owned by the `dp-freeze.hpp` gate. |
| `recomp-terminal-fence` | `librecomp/src/recomp.cpp` | Terminal fence: stop admission, joins and budgets from the first quit. Keeps the game alive until the drain ends. |
| `ultra-translation-yield` | `librecomp/src/ultra_translation.cpp` | Standard `osYieldThread` (see below). |
| `pi-save-persistence` | `librecomp/src/pi.cpp` | Save promotion, generation tracking and the final save drain (see below). |
| `player_storage` | `librecomp/include/librecomp/game.hpp`, `librecomp/src/{recomp,pi}.cpp` | Keep stored ROMs on failed reads, verify staged writes and use the locked profile's final EEPROM check before starting the saver. |
| `pack_settings` | `librecomp/include/librecomp/{config,mods}.hpp`, `librecomp/src/{config,mod_manifest,mods,recomp}.cpp` | Own pending settings through rescan and shutdown, preserve old choices after scan failures, expose detected content and validate dependency choices before Play. |
| `event_mod` | librecomp game.hpp, mods.hpp, mods.cpp and mod_manifest.cpp | Optional single embedded event selection. Check the active content before activation. Before copying, bound the complete placement to 1 MiB including BSS, padding and gaps. Check each function and local R_MIPS_32 word against its own initialized section. |

## Explicit yield service

Only `osYieldThread_recomp` changes. It runs the existing lifecycle poll and the
existing nonblocking external-message drain. The caller is then queued behind
its equal-priority peers (the FIFO `threadqueue-removal` insertion), and the
ready head runs through the existing dispatch/wait. With no equal or higher
peer, the caller resumes itself. Ordinary preemption (`check_running_queue`)
stays strict. No scheduler, sleep or priority rule is added.

## Producer-quiescent cleanup drain

The generic runtime repair joins the cleaner and drains queued native contexts.
Before quit/drain, callers must:

- forbid new producers;
- destroy parked workers while synchronized and release their boundaries;
- await native thread-exit notification from every cleanup producer.

Keep active-game state, mappings and RDRAM alive until native worker exit and
cleanup are complete. Boundary return alone is not enough.

This patch does not stop workers or prevent later enqueues. The normal
`recomp::start` shutdown path has not established this precondition and is
**not certified** by this bounded diagnostic. This repair is separate from the
Tooie initialization adapters.

## Thread lifecycle overlay

`threads-lifecycle` follows `threads-suspended-stop` and
`producer-quiescent-cleanup`. Its six hunks cover:

- the lifecycle include and scheduler polling;
- the continuous worker entry;
- creation/launch ownership;
- cleaner and post-join drain reclamation.

## Message queue and save overlays

The player keeps the runtime's `config_path/saves` derivation.

- `mesgqueue-lifecycle-wait`: the bounded external-message wait with lifecycle
  polling.
- `pi-save-persistence`:
  - temporary-file promotion (`tooie::promote_save_file`) and generation tracking;
  - the final drain admitted by `tooie::lifecycle::wait_for_final_drain` (the
    terminal fence's admission when it owns the drain, otherwise shutdown
    quiescence);
  - one retry of a latest generation whose write failed.

## Owned timer overlays

`timer-owned-common` is the single maintained owned worker. `timer-baseline-setup`,
`timer-guest-clock` and `timer-guest-elapsed` build on it, in that order.

## Changing a patch

Prepare the change in a temporary checkout at the pinned revision with the earlier
patches applied. Regenerate the changed patch as a standard `git diff` with three
lines of context. Leave the acquired checkout clean and rerun dependency setup:
it rebuilds the local patch commit from the pin and reports its new id, which
becomes `patches.commit` in `dependencies.lock.json`, as a submodule pin bump
would. Setup never moves a checkout that has local changes. A new upstream pin
requires every patch here to be checked again.
