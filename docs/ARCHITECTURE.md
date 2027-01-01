# Architecture

This guide maps the maintained Windows player: who owns each piece of state, where it lives, which thread touches it, and what
must change together when you edit a feature. The player is CMake target `TooieBaseline`. The `windows-dev` preset configures
it, and the build writes `BanjoTooieScurvyDogPort.exe` to `build/windows-dev/baseline/player-bin/`. Build commands are in
[BUILDING.md](BUILDING.md). Player-facing behavior and file locations are in [PLAYER_GUIDE.md](PLAYER_GUIDE.md).

Selected source establishes what currently runs. When this guide describes different behavior, correct the description.
[Release notes](RELEASE_NOTES.md) describe validation and known limitations for each player.

**Repository layout.** `deps/` holds acquired dependencies and tools; `patches/` holds maintained guest sources;
`src/main/` and `src/game/` hold native application/services; `cmake/` holds the ordinary build rules.
Generated original code is in `<build>/guest/original/` and generated patch code in `<build>/guest/patch/`.
These per-build output directories keep separate configurations from overwriting one shared generated tree.
The folder names are organizational choices, not a different execution model; no folder rename is required.

## 1. Terms and names

| Term | Meaning here |
| --- | --- |
| Guest | The game's code and data in the N64 address space (RDRAM, `0x80000000`-based addresses). |
| Native | C++ host code: the application in `src/main`, Tooie runtime adapters in `src/game`, plus N64ModernRuntime and RT64. |
| Raw code | Original game functions translated by N64Recomp into `funcs_*.c`. Each runs as native x64 code. |
| Guest patch | Maintained C in `patches/` written for the game's MIPS o32 ABI. It is compiled to a MIPS ELF, translated again by N64Recomp, and also runs as native code. Nothing executes MIPS at run time. |
| Patch image | `boot.bin`: the linked guest patch image that N64Recomp writes from the patch ELF. It holds the MIPS code bytes and the initialized patch state. `read_patch_data` copies it into guest memory above the original 8 MiB. The MIPS bytes there are never executed: native execution uses the translated patch code, `boot.c`. |
| Hook | A call that N64Recomp inserts into raw code before one original instruction, declared in a `[[patches.hook]]` row. |
| Instruction edit | A replacement instruction word applied before translation, declared in a `[[patches.instruction]]` row. |
| Ignored original | An original function excluded from raw translation (the `ignored` list). A guest patch or a native provider supplies it. |
| Typed import | A guest call to a native service through an absolute address in the `0x8F00xxxx` ledger (section 3.3). |
| Publication | Registering an overlay's translated functions at the guest address where its code now lives, so guest calls resolve. |
| Required stop | `rejected_body` in the device adapters or overlay dispatcher writes `baseline required stop: <reason>` and calls `std::quick_exit(EXIT_FAILURE)`. No save drain and no dialog follow. It handles operations that the native service cannot perform safely, such as an invalid ROM transfer or an unsupported live overlay mapping. Guest render-contract failures use `tooie_bridge_required_stop`. |
| Identity refusal | A render-identity owner declines to label a draw (for example a descriptor outside the pool, a domain overflow or an unsupported model case). The draw keeps its original commands with no group, and play continues. Original game decisions and recoverable service results follow their guest/runtime contracts; they are not automatically native failures. |

**Naming in source.** Existing original names record what is known; do not rename them to guess at meaning. Give new code
meaningful names.

- `func_<address>` is an original function. Overlay functions add an overlay suffix, for example `func_80800380_chhoneycarrier`.
  Many overlays share the link VRAM `0x80800000`, so an address alone does not identify a function. That VRAM is only a link
  address: `section_addresses` holds it for an unpublished overlay. Overlay code executes from the guest heap and is published
  at its relocated text address. The patch image occupies real guest memory at and above `0x80801000`, beyond the original
  8 MiB, so it does not collide with overlay code.
- `D_<address>` is original data, and `unkXX` or a raw `+0x…` offset is a layout field whose meaning has not been established.
  Original names such as `ovl_load` and `heap_realloc` come from the pinned decompilations.
- `tooie_*` names guest helpers and state that the port adds. `baseline_*` names native thunks, adapters and build options of
  the one player engine.
- `@recomp` and `@tooie` comments mark the lines where a guest patch departs from the original body.
- 621, 625 and 665 in `backpack621`, `cpu625` and `npc665` are the values that guard checks compare against model data. They
  are route identifiers, not semantic names.
- The player builds its guest image under `build/windows-dev/guest/patch`. Historical owner-stage directories under
  `baseline/` belong to retained preparation and fixture tools. The Silo sources (`patches/silo/*`) are ordinary
  translation units in the one guest image.
- Comment tags such as `E`, `G02` and `O22` in retained sources are work-package labels, not architecture.

## 2. Where to make a change

Find the task, then read its trace below. "Regenerate" means building `TooieBaseline`: Ninja runs the affected guest
compile, link and translation edges before compiling their native outputs. "Relink" means a native rebuild only.
The original translation is independent of the patch translation. Compiler depfiles track included headers on both paths.
The focused checks listed here identify their source owners. Some operation-fixture sources are historical and are no
longer registered in the supported test graph; `ctest -N` lists the current tests. Historical fixture bindings do not gate
the player build.

| Task | Owner (side) | Change together | Rebuild | Focused checks, and what they do not prove |
| --- | --- | --- | --- | --- |
| Change game behavior in an existing guest owner | The owning `patches/**.c` function (guest) | Shared ABI and actual caller/service contracts; `cmake/GuestSources.cmake` only when source membership or compile options change | Regenerate | The matching optional `baseline_*_operation` fixture exercises declared boundaries; it is not gameplay or visual acceptance |
| Add a guest source file | A new `patches/**.c` file (guest) | One object/source entry in `cmake/GuestSources.cmake`, which supplies the common compiler flags; shared declarations used by its callers | Regenerate | Compiler and linker checks, strict patch-mode translation and the actual feature's focused test |
| Add a new guest replacement of an original | A `.recomp_patch` or `.recomp_force_patch` function with the original's exact name | Its source-list entry and selection defines; original-provider selection in `config/tooie_original.toml.in` where a deliberate omission is needed | Regenerate | Strict patch mode checks the original symbol; the native link resolves the selected definition |
| Add a guest → native service (absolute ledger import) | A provider with signature `(uint8_t* rdram, recomp_context* ctx)` in `src/game` (native) | The ledger symbol in `patches/camera/render_bridge.ld`, native declaration in `patches/minimum-host/minimum_host_imports.h`, and guest prototype or alias (for example `patches/overlay_patches.h`). Keep any optional fixture linker/import declarations consistent | Regenerate | Actual argument/result ABI and the provider's operation test; document thread and lifetime requirements in the provider |
| Supply an ignored original or a missing-link `_recomp` import natively | Its actual provider in `src/game` or the selected runtime | `config/tooie_original.toml.in` for a deliberate original omission; the guest/native declaration and actual runtime implementation | Regenerate when the original corpus changes; relink | Test the service's arguments, effects and return contract. A returning placeholder or fatal stub is not an implementation |
| Add or change a hook | A `[[patches.hook]]` row in `config/tooie_original.toml.in`; its native body in `src/game/adapters.cpp` | The declaration in `src/game/adapters.h`, which is force-included into the raw compile | Regenerate original translation and relink | Exercise the actual service and its call boundary; a generated call alone does not prove the service |
| Add or change a setting | `src/main/settings_menu.cpp` (widget, native); `baseline::host::update_preference` in `src/main/minimum_host.cpp` (apply and persist, native) | The persisted key in `tooie::frontend::settings` (`src/main/frontend_config.cpp`, with migration if renamed); the consumer, which is either RT64 configuration (`src/game/presentation_config.cpp` through `src/main/devices.cpp`) or a guest import provider | Relink; regenerate only if a guest consumer changes | `frontend_config_migration`, `baseline_output_rate`, `baseline_input_host`. These do not show the displayed effect |
| Overlay loading, unloading or moving | `patches/overlay_patches.c` (guest ready, unload and move policy; the original `ovl_load` has no guest replacement) | The mapping and thunk services in `src/game/overlay_dispatch.cpp`; `patches/overlay_patches.h`, `patches/minimum-host/minimum_host_imports.h` and the absolute import ledger | Regenerate and relink | `baseline_overlay_dispatch` and its failure cases exercise the actual dispatcher and selected runtime mapping operation; they do not establish gameplay |
| Overlay section and ID tables | N64Recomp's generated `recomp_overlays.inl` and the original symbol/ID inputs | Direct registration in `src/main/native_registration.cpp` and `src/main/main.cpp`; the movable-overlay metadata consumer in `src/game/overlay_dispatch.cpp` | Regenerate original translation and relink | The runtime mapping contract and load/move/unload tests; there is no separate table reconstruction or startup witness roster |
| Actor, player or model render identity | Descriptor births in `func_800EBED4` (`patches/silo/render_bridge.c`); `patches/silo/draw_boundaries.c`, `patches/silo/bk_pipeline.{c,h}` and the `.inc` helpers, `patches/model_*.c`, `patches/player_model_patches.c`, `patches/shadow_producer.c` (guest) | ID domains in `bk_pipeline.h`, shared state headers, and native state readers where present; section 2.1 companions | Regenerate | `baseline_model_operation`, `baseline_graph_operation`, `baseline_player_model_operation`, `baseline_cull_lod_operation`, `baseline_shadow_producer_operation`, `baseline_bk_*`, `bk_float_records`. None of them shows interpolation on screen |
| Weather particles | `patches/weather_patches.c` stamps rain and leaf births into unused record bytes and opens a guest model scope per draw. Ordinary play adds full-turn spawn coverage and an extra attempt every second successful outer spawn. Existing lazy constructors select larger ordinary capacities; demos keep the original capacities and random calls. Movement, list compaction and allocation remain with the game | `patches/weather_identity.h`, the weather ID domain and model scope in `patches/silo/bk_pipeline.{c,h}`, `cmake/GuestSources.cmake`, and original data names in `config/guest_data_names.toml` | Regenerate local inputs, then regenerate and relink | `baseline_weather_identity` checks ID separation, reuse, record movement, capacities and spawn cadence; it does not execute the translated weather spawns or verify visible interpolation |
| Core emitter particles | `patches/particle_patches.c` stamps births after the original initialization/update operations and tags model and sprite draws in separate ID domains. The original initializer, update, allocation and compaction operations remain with the game | `patches/particle_identity.h`, model scopes and the sprite group helper in `patches/silo/bk_pipeline.{c,h}`, `cmake/GuestSources.cmake`, and manager data names in `config/guest_data_names.toml` | Regenerate local inputs, then regenerate and relink | `baseline_particle_identity` checks ID separation, birth stamping and record movement using the shared helpers and a container model; it does not execute the original emitter update or verify pixels |
| Camera, 2D/HUD projection or aspect | `patches/camera/*` (including `camera_aspect.h` and `camera_emitters.c`), `patches/ui_model_patches.c`, `patches/transition_patches.c` (guest); `apply_widescreen` in `patches/minimum_cutscene.c`; `src/game/widescreen.cpp` and `src/game/presentation_config.cpp` (native). The shared game aspect function `func_80015D14` uses its original translated implementation. See section 6.5 | `include/minimum_presentation_abi.h` (both sides), `patches/game/widescreen_settings_abi.h` and the shared camera declarations. Projection groups and restores also involve `patches/model_patches.c`, `camera_actor_admission.h`, `camera_projection_internal_04.h`, `camera_replay.c` and `patches/silo/bk_cut.inc` | Regenerate and relink | `baseline_camera_aspect`, `baseline_camera_float`, `baseline_issue_evidence_guest`; arithmetic and command ownership are separate from screen verification |
| Camera buffers, storage and heap ownership | `patches/camera/camera_pools.c` (guest) publishes the fixed MAIN command, matrix and redirected command arrays from `patches/camera/camera_state.c` (zero-initialized BSS); only the two vertex blocks are allocated from the heap. Command and matrix sizes include the added weather draws in all four views, particle groups, text conversion and world-draw groups. Free paths skip each slot's own resident array and preserve other pointer frees, including both vertex blocks | `patches/camera/camera_identity.h` for storage sizes and state layout, `cmake/GuestSources.cmake` for the physical command extent, and `patches/silo/player_boundary.c` for their size agreement; `patches/camera/render_bridge.ld` for linked storage; `tests/extract_camera_pools_fixture.py` and its runner `tests/baseline_draw_boundaries_state_test.cpp` for constructor/free contracts | Regenerate and relink | `baseline_draw_boundaries_state` checks MAIN/matrix and redirected publication, resident versus other-pointer frees, vertex allocation/free and reset state; `baseline_overlay_callers_operation` checks its declared allocator cases. These do not establish all scene behavior or allocation-error handling |
| HUD items and letter rendering | `patches/hud_patches.c` owns the original once-per-construction counter pass, side alignment and item identities. Its kern glyph and string wrappers retain the original draw and return, then convert ordinary letters to quads. Item and text owners supply interpolation IDs separately | `patches/silo/bk_text.inc`, `patches/silo/bk_pipeline.h`, `patches/camera/camera_aspect.h`, `patches/camera/camera_emitters.c`, `cmake/GuestSources.cmake`, and original data names in `config/guest_data_names.toml`. Keep text command storage in `camera_identity.h` consistent | Regenerate local inputs, then regenerate and relink | `baseline_camera_aspect` covers placement arithmetic; `baseline_hud_identity` covers item, letter and dialog-part IDs and lifetime rules; `baseline_bk_text` executes the letter converter and its command storage checks. These tests do not verify visible HUD output |
| Placed props, map sections and actor sprites | `patches/world_placement_patches.c` follows packed prop-bank slots, map section/pass/view owners and the actual 2.5D actor callback. Insert/remove and map teardown cut reused identities; original sorting and rendering remain with the game | `patches/silo/bk_pipeline.{c,h}`, `patches/silo/bk_graph.inc`, `patches/silo/draw_boundaries.c`, camera command storage and `cmake/GuestSources.cmake`; original data names in `config/guest_data_names.toml` | Regenerate local inputs, then regenerate and relink | Check the selected translated providers, ID range separation, submission cuts and command-buffer bounds. Source/build checks do not establish visible interpolation in every scene |
| Map water vertex precision | `patches/map_water_patches.c` keeps the original wave kernel and vertex-processor callbacks, carrying unrounded Y through the final packed-vertex copies. `patches/silo/bk_water.inc` publishes it for the matching base-map bank and view through the existing float segments | `patches/map_water_values.h`, `patches/silo/bk_float.inc`, map initialization/release in `world_placement_patches.c`, the separate segment-switch allowance in `camera_identity.h`, `cmake/GuestSources.cmake` and the original method-table data name | Regenerate local inputs, then regenerate and relink | `baseline_hud_identity` includes the shared wave-height/packed-value and storage rules; current provider and image-extent checks cover the build. These checks do not execute the translated wave update or verify water on screen |
| Menus, option boxes, text, transitions | `patches/menu_state.c`, `menu_patches.c`, `sprite_patches.c`, `ui_model_patches.c`, `text_patches.c`, `transition_*.c` (guest) | Shared guest structures and declarations; `GuestSources.cmake` when membership/options change | Regenerate | `baseline_menu_*_operation`, `baseline_transition_operation`, `baseline_pop_projection_guard` |
| Frame construction and submission | `func_800A7840` in `patches/graphics_patches.c` (guest); the `tooie_observe_*` providers (native) | Guest/native import declarations and shared graphics state | Regenerate | `baseline_graphics_rate`, `baseline_demo_timing_guest` |
| Timing and output-rate hint | `func_800151BC` and `func_8001608C` in `patches/demo_timing.c`, and `patches/graphics_rate.c` (guest); the guest clock in the selected timer child (`timer-guest-clock.patch`, `src/main/guest_clock.hpp`) (native) | The selected timer/VI runtime service, `src/main/guest_clock.hpp` and shared graphics-rate declarations; the guest owns first-sync decisions | Regenerate; reconfigure for timer patches | VI arithmetic assertions compile with the provider; runtime/lifecycle tests cover their declared cases. Historical demo-timing fixtures are not the current test graph |
| Texture packs | `register_texture_packs`, `pack_start_problem`, `enable_texture_pack` and `apply_texture_packs` in `src/main/devices.cpp` (native) | `src/main/texture_pack_menu.cpp`, `dependency-patches/runtime/pack_settings.patch`, `dependency-patches/rt64/texture_pack_results.patch` | Relink | `baseline_pack_settings_*`, `baseline_texture_pack_notice`, `baseline_texture_pack_option`. Verify visible changes separately from pack loading |
| Input devices and bindings | `src/main/frontend_input_preference.cpp`, `src/main/input.hpp`, `src/main/devices.cpp` (`input_callbacks`, `gamepad_state`) (native) | `recompcontrollerdb.txt` for controller mappings | Relink | `frontend_input`, `baseline_input_host` (SDL dummy video driver; not physical-device proof) |
| Audio | `src/game/tooie_audio_rsp.cpp` and its generated RSP code (native); `patches/music_gain.c`, `patches/quiet_talon_trot.c` (guest) | `tools/prepare_audio_rsp.py` output (local generation) | Relink; regenerate for guest owners | `baseline_audio_rsp`, `baseline_music_gain_operation`, `baseline_quiet_talon_trot`, `baseline_sp_task_*` |
| Saves | Runtime saver with `dependency-patches/runtime/pi-save-persistence.patch`; `tooie::promote_save_file` in `src/main/runtime_save_root.cpp`; counters in `src/main/save_persistence.hpp` | The runtime child composition (section 9) | Reconfigure and relink | `baseline_save_publication_*`, `continuous_save_drain_*`, `continuous_wait_save_composition` |
| Startup, profile, ROM, imports of older saves | `main` in `src/main/main.cpp`; `src/main/player_startup.cpp` (native) | `release/player-windows-files.json` if files or options that are packaged change | Relink | `baseline_player_startup`. It does not run the game |
| Shutdown and worker ownership | `src/main/runtime_lifecycle.cpp`; `dependency-patches/runtime/recomp-terminal-fence.patch` and the `threads-*` and `timer-*` patches | Their order in `dependencies.lock.json` | Rerun `tools/bootstrap_dependencies.py`, then rebuild | `continuous_lifecycle_*`, `baseline_startup_terminal_*` |
| Dependency behavior | A maintained patch in `dependency-patches/` (or `patches/codegen/` for the generator) | Its place in the dependency's `patches` series in `dependencies.lock.json`, the new `patches.commit` that setup reports, and `PROVENANCE.md` | Rerun `tools/bootstrap_dependencies.py`, then rebuild | `git apply`'s context checks and the affected tests. They do not prove a live hit or a visual result |
| Diagnostics and issue reports | `src/main/issue_evidence.cpp`, `src/game/issue_evidence_guest.hpp`, `src/main/rt64_*` traces | QA arguments and startup in `src/main/player_startup.hpp` and `src/main/main.cpp`, script completion in `src/main/input.hpp` and `src/main/devices.cpp`, shared report action in `src/main/minimum_host.cpp` | Relink | `baseline_player_startup`, `baseline_input_host`, `baseline_issue_evidence`, `baseline_issue_evidence_guest`. Diagnostics never gate game behavior |
| Add a native source file | `cmake/Baseline.cmake`, inside the `target_sources(TooieBaseline …)` block for its selection | `release/player-windows-files.json` only if a packaged file changes | Reconfigure | `tools/check_repository.py` for tracked-source rules |

Never edit generated outputs: `funcs_*.c`, `boot.c`, `boot.bin`, `recomp_overlays.inl`, retained fixture `*_layout.h` files, the materialized
runtime and RT64 sources under `build/`, or anything under `generated/`. They are rebuilt from the maintained sources and
generators above.

### 2.1 Changing guest code

The selected `windows-dev` player uses `cmake/GuestBuild.cmake`. `cmake/GuestSources.cmake` lists the guest C
translation units and compiler options. Edit the maintained source and build the player. Add a new guest translation
unit to that source list. Clang depfiles track included headers, and Ninja orders object compilation, the linked ELF,
N64Recomp output, embedding and native compilation.

`patches/camera/render_bridge.ld` collects replacement code, ordinary code, constants, initialized data and BSS.
N64Recomp's strict patch mode checks replacement names against the original symbol references. The compiler and linker
own private function placement, storage, sizes and offsets. Native code reads no guest patch state by address: guest
owners copy report values into the public `include/frame_report.h` record and pass it through the existing report
import. Shared structure definitions and their actual ABI assertions remain with their consumers.

The original translation has its own configuration, `config/tooie_original.toml.in`, and output directory. A guest
patch edit rebuilds the patch path independently of that translation. `config/tooie_patch.toml.in` describes the patch
translation. The ROM, original symbol references, dependency revisions and actual tool fixes remain prerequisites.
Original data names used by patches are declared in `config/guest_data_names.toml`; `tools/export_guest_data_syms.py`
resolves them from the prepared original ELF during `generate_local.py --player`. Its local output is
`config/guest_data.syms.toml`. This is an original-data reference input, separate from the patch-state address export.

The old per-owner preparers and operation-fixture sources remain as historical tools. Their CMake qualification route
is retired. The player graph uses compiler dependencies and generated outputs without object-shape or receipt approval.
It has no test configuration: `BUILD_TESTING` defaults OFF, and only when it is ON (the `windows-tests`/`linux-tests`
presets, in their own build folders) does `CMakeLists.txt` enable testing and include `cmake/BaselineTests.cmake` and
`cmake/FrontendTests.cmake`. Those files hold every test target, test fixture generator and registration. The tests reuse
the player's selected sources and the runtime children that `cmake/Baseline.cmake` prepares for the player; dependency
subtrees build only what the player or an enabled test links.

The original translation applies nine instruction edits (`config/tooie_original.toml.in`; their reasons are recorded in
`tools/baseline/baseline_raw_condition.toml`), all translation requirements:
- four saved-RA wrappers (`func_800137D4`, `func_800137F4`, `func_80013A5C`, `func_80013A7C`) return through `jr ra`
  instead of the register copy, so the host call returns normally;
- `func_8001DE64` reads its two integrity words through the cached RDRAM alias `0x8030xxxx` instead of the uncached
  `0xA030xxxx`;
- the overlay loader `func_80082088` gets zero for two PI-status reads because transport is synchronous. Its cartridge
  word load at `0x80082148` becomes a no-op because the hook at that address supplies the actual ROM word
  (`baseline_overlay_hardware_word`).

Verify a change through its real consumer. Compiler/linker errors, strict patch-mode errors, actual import ABI,
RDRAM range, allocation and mapping requirements still apply. Build success establishes source integration; gameplay
and visual claims need their own observations.

## 3. Execution model

### 3.1 How translated code runs

N64ModernRuntime keeps a map from guest addresses to native functions, `func_map` in N64ModernRuntime `librecomp/src/overlays.cpp`. A guest
indirect call or overlay call resolves through `get_function(addr)`. A miss prints `Failed to find function` and exits the
process. Direct calls between known functions are emitted by N64Recomp as direct C calls.

Each translated function has the signature `void f(uint8_t* rdram, recomp_context* ctx)`. It reads and writes guest memory
through `rdram` and its registers through `ctx`. Raw code and patch code use the same ABI.

### 3.2 How a guest patch replaces an original

1. A maintained replacement uses the original function name and a patch attribute, producing `.recomp_patch` or
   `.recomp_force_patch` input. The linker collects both into the patch code output.
2. N64Recomp runs with `strict_patch_mode` against the original symbol references. It generates the translated
   functions and patch registration tables from that linked ELF.
3. The original corpus and patch archive retain their normal native link relationship. Patched overlay functions
   require the selected patch definition to win native link resolution because their original addresses move.
   `rom_read_word` uses the native C provider in `src/game/rom_pio_provider.c`, forwarding to
   `baseline_rom_pio_read_word`.
4. `register_boot_patch` in `src/main/native_registration.cpp` passes the embedded image and generated section
   table directly to `recomp::overlays::register_patches`. It also registers the generated
   base exports, event names and manual patch symbols with the runtime.
5. `main.cpp` registers the original sections and IDs. `register_overlay_metadata` supplies those tables to
   Tooie's movable-overlay dispatcher. Core publication and overlay load/move/unload operations update the live
   function mapping at their corresponding game boundaries.

The maintained original configuration names native boot PI providers, replaced initialization and overlay templates in
its `ignored` list. Its hooks publish core code, read the overlay hardware word and supply
scheduler service to the SFX sweep and opening cue waits.
Private patch addresses come from the current link. Original overlay identity and live mapping remain necessary
because Tooie loads and moves overlay text in the guest heap.

### 3.3 The four native crossings

All four are declared. For new work, native code reaches guest state only through these crossings.

1. **Hooks.** Declared in `config/tooie_original.toml.in`. The selected hooks publish core1/core2, supply the overlay
   hardware-word read and service the SFX wait. They use the raw function's `rdram` and `ctx`.
2. **Native providers and declared imports.** These supply ignored originals and libultra imports that the translated code
   leaves unresolved. They perform the operation through a runtime API or a Tooie hardware adapter. Examples:
     - `boot___osPiRawStartDma`, for an ignored original, and `rom_read_word`, the link-interposed ROM-PIO original
       (its C provider forwards to `baseline_rom_pio_read_word`);
     - `recomp_syscall_handler`, the overlay stub dispatcher;
     - under `BASELINE_VI_CONTROLLER_CYCLE`, the SI imports `__osSiGetAccess_recomp`, `__osSiRawStartDma_recomp` and
       `__osSiRelAccess_recomp`. They call the `src/main/si_adapter.cpp` providers through `si_call`.
     - `osPfsInit_recomp`, the startup accessory answer keyed by the requested channel: channel 0 returns 11 (the
       port-0 RumblePak) and every other channel takes the runtime's `osPfsInitPak_recomp` answer. It has no call limit.
   - **Raw `stubs`** (the `stubs` list in `config/tooie_original.toml.in`) are originals that N64Recomp emits
     with empty bodies for console mechanisms replaced by the host runtime. Their lack of a guest effect must follow
     that actual ownership; it is not a way to implement a missing runtime service.
3. **Typed imports.** The guest calls an absolute address in `0x8F000000`–`0x8F001000`.
   - `patches/camera/render_bridge.ld` defines each ledger name as an `SHN_ABS` symbol. `patches/game/heap.ld` repeats the
     names that the heap link imports.
   - The ordinary link resolves those absolute names. Guest declarations and native providers define the shared ABI.
     Historical preparation tools retain their own slot checks for optional fixtures.
   - With absolute symbols enabled, N64Recomp records a function at that address (N64Recomp `src/elf.cpp`) and emits a `jal` to
     it as a direct call to that name (N64Recomp `src/recompilation.cpp`).
   - The native side defines the name `extern "C"`: for example `tooie_overlay_unload_prefree_recomp` in `overlay_dispatch.cpp`, and
     `tooie_baseline_presentation_settings` in `src/game/minimum_cutscene_thunks.hpp`.
   - Arguments arrive in o32 registers (`ctx->r4`, …); a result goes in `ctx->r2`.
4. **Reports by value.** The guest frame owner fills a `TooieFrameReport` (`include/frame_report.h`: version 1, 65
   big-endian words, no pointers or private offsets) at its Begin and End sites. It passes the record in `a2` of the
   existing report import. The native decoder checks the version, size and span, copies the values and keeps no RDRAM
   pointer; a bad record produces no sample. Private guest layout is compiler-owned.

**Rule for new work.** Put game policy in guest C. A native crossing adapts arguments for a runtime API, observes, publishes
providers, or stops the process. Every overlay load, unload, eviction, move, label and widescreen choice is made in guest C;
native code validates it and mirrors it in the runtime.

**Tooie-specific native services.** These have actual host responsibilities:
- **Movable overlay code.** The dispatcher executes installed entry thunks and maintains translated-function mappings.
  It protects actual outstanding native references and image identity, rather than admitting a historical thread,
  priority, register snapshot or startup episode.
- **Accessory policy.** `osPfsInit_recomp` answers each accessory probe by its requested channel.
- **CIC transport.** `src/main/si_adapter.cpp` computes the CIC exchange and completes the SI transfer.
- **ROM and SI writes.** `apply_boot_scatter` applies the IPL3 scatter before entry; `boot___osPiRawStartDma` transports
  ROM bytes; `rom_read_word` writes one word; the SI providers transfer data through the runtime interfaces.
- **Fresh guest contexts.** `seed_thread_status` initializes the context's interrupt/status register once before its
  entry. It does not select or track a game-role roster.

Allocator diagnostics, audio target selection and first-sync game policy follow guest code and the normal translated
call path. They have no additional native historical-value whitelist.

### 3.4 Threads

| Thread | Created by | Runs | Synchronization |
| --- | --- | --- | --- |
| Process main thread | OS | `main`, then `recomp::start`, which loops calling `baseline::update_gfx` about once a millisecond until exit | `update_gfx` pumps SDL events and calls `baseline::host::tick`. It also requests game start and quit |
| Game start thread | `recomp::start` (N64ModernRuntime `librecomp/src/recomp.cpp`) | `ultramodern::preinit`, then `wait_for_game_started`: overlay init, patch-data copy, `on_init_callback`, mod load, `init_saving`, then the game entrypoint | `game_status` atomic |
| Guest threads | The runtime, one native thread per `OSThread` | Raw code, patch code, hooks and typed-import providers | Only one guest thread runs at a time; each handoff waits on the target context's `running` semaphore (`wait_for_resumed`/`resume_thread` in N64ModernRuntime `ultramodern/src/threads.cpp`). Guest-owned patch state and overlay mapping changes follow that serialization; host/render thread state uses its own synchronization |
| Saver | `ultramodern::init_saving` (N64ModernRuntime `librecomp/src/pi.cpp`) | `saving_thread_func`, with the project's save-persistence patch | The runtime save-buffer lock; `tooie::save_persistence` atomics |
| Runtime graphics thread | `gfx_thread_func` in N64ModernRuntime `ultramodern/src/events.cpp` | Creates the renderer context, then calls `send_dl`, `update_screen` and `update_config` on `StockRenderer` (`src/main/devices.cpp`) as actions arrive on its queue | Owns the renderer context. The maintained `events-*.patch` files add instrumentation and ordering around these calls, but leave them on this thread. Host values are read through the `requested_*()` atomics |
| Runtime task and VI threads | `task_thread_func` and `vi_thread_func` in N64ModernRuntime `ultramodern/src/events.cpp` | Non-graphics RSP tasks (audio through `tooie::audio_rsp`) and VI timing | Queues and semaphores in `events.cpp`, as composed |
| RT64 present side | RT64 (`Application`, which joins its present queue before calling `deinit`) | The render-hook set that `install` registers with `RT64::SetRenderHooks(init, draw, deinit)` in `src/main/frontend_render.cpp` (menu Inspector, VSync and aspect status); `draw` records with RT64's `presentGraphicsWorker` | Renderer owners are published with release ordering after setup and loaded with acquire ordering |
| Thread cleaner | The runtime | Native context cleanup | Joined by `recomp::start` and the terminal fence |

Host state crosses threads in three ways, all owned by `src/main/minimum_host.cpp`:
- Menu requests go from the RT64 present-side `draw` hook to the process main thread through `enqueue`, under
  `request_mutex` (the `requests` queue).
- `tick` publishes an immutable shared `Snapshot` and input events for the `draw` hook into `render_input`, under
  `render_mutex`. `take_render_input` copies them under the same lock.
- Single values for consumers are atomics with `requested_*()` readers.

## 4. What is compiled

The `windows-dev` preset selects `TooieBaseline` and the existing Windows compiler/runtime dependencies. There is one
fixed player composition; the former per-owner bring-up selections are not configurable player variants.
`cmake/GuestSources.cmake` is the source list for the shipped guest patch, including the boot and core1 variants of
`patches/initialize.c`, `patches/game/heap.c`, the render bridge, camera, model, UI, overlay and other selected
game owners. One common flag and include set applies to the guest sources; a source entry adds only its needed
selection, such as the boot versus core1 initializer. Jump tables use normal compiler and N64Recomp support.

| Output | Owner and use |
| --- | --- |
| `build/windows-dev/guest/original/` | N64Recomp translates the original inputs using `config/tooie_original.toml.in`; `BaselineRecompiledFuncs` compiles the resulting source |
| `build/windows-dev/guest/patch/obj/` | Clang objects and header depfiles for the selected maintained guest sources |
| `guest/patch/boot.elf` and `boot.map` | One `ld.lld` link with `patches/camera/render_bridge.ld` |
| `guest/patch/boot.c`, `boot.bin`, `funcs.h` and `recomp_overlays.inl` | N64Recomp's patch translation, initialized image and generated tables |
| `BaselineBootPatch` and embedded image | Native patch code and the `file_to_c` representation of `boot.bin`, linked into the player |
| Historical owner/fixture directories under `baseline/` | Retained local fixture inputs and past outputs, outside the supported build/test graph |

The retained Linux player route requires independent qualification. The Windows input stage uses the pinned
Tooie ROM decompressor and reusable original function, relocation and symbol-address references. The optional
Linux decompilation regenerates the original ELF when those references and a matching ELF are unavailable. Ordinary gameplay still uses the accepted camera, model, storage, culling, wrap and native runtime
implementations selected by these sources.

## 5. State and lifetime

| State | Storage | Owner | Created | Invalidated or reset | Threads | Failure |
| --- | --- | --- | --- | --- | --- | --- |
| Patch state: `tooie_render_bridge_state`, `tooie_bk_state`, menu, transition and camera | Guest memory at and above `0x80801000`: initialized data from `boot.bin`, NOLOAD storage zeroed by fresh RDRAM allocation | Guest owners | `read_patch_data` in the runtime's `init`, once at game start | Never reset by the native side. The player starts the game once per process | Guest threads; native code receives report values through the report import | Guest identity checks call `tooie_bridge_required_stop` (required stop) |
| Descriptor births `births[200]` | Patch state | `func_800EBED4` in `patches/silo/render_bridge.c` | Stamped after the original allocation fields are written | A reused slot gets a new birth. After `TOOIE_BRIDGE_MAX_BIRTH` (`0xFFFFFFFE`) allocations, new births are 0 | Guest | Soft. A birth of 0, or a descriptor outside `D_80132ED0[200]`, makes `bk_actor_birth` return 0, so that actor's draws open no actor owner scope. They keep their original commands without an actor group (an identity refusal), and the game continues |
| Overlay list, count and flags | Original `D_80126738`, `D_80117C60` and overlay headers | The original loader; `patches/overlay_patches.c` (unload and move policy) | The original `ovl_load` | Unload policy and `defragment_overlays` | Guest | Original behavior |
| Function publication | `func_map`, `section_addresses` and `loaded_sections` (runtime) | Runtime `load_overlays`/`unload_overlays` and the Tooie mapping service | Runtime initialization, core publication and prepared overlay entry | Unpublish before guest free; remap after a protected move | Serialized guest execution | Invalid section/image identity, unsupported simultaneous copies or unsafe native-frame lifetime stop the operation |
| Pending overlay calls and executing sections | Thread-local pending calls and native execution references in `src/game/overlay_dispatch.cpp` | The dispatcher | Stub dispatch and translated entry | Entry return and stack unwinding | Guest dispatch plus concurrent native unwinding | A mutex protects execution-reference changes, unload checks and reset, without being held across guest calls. References prevent unload; alternate return handling follows the current mapping after a move; there is no game-role or first-sync roster |
| Host preferences | Atomics in `src/main/minimum_host.cpp`; persisted values in `tooie::frontend::settings` | The SDL owner | `host::initialize` from `open_devices` | Each applied `Request` | Written on the process main thread; read on the runtime graphics thread (renderer methods), by guest import providers and by RT64 render hooks | Out-of-range values are ignored |
| Startup presentation word | `presentation_config.cpp` | `latch_startup` | Just before `recomp::start_game` | Fixed for the process | Read by guest providers and the render thread | — |
| Guest presentation acknowledgement | `presentation_config.cpp` (`publish_guest`) | The guest, through `tooie_baseline_presentation_publish` | First guest application | Each new generation | Written by a guest thread; reconciled by `reconcile_aspect` on the render thread | An acknowledgement means the guest applied a request, not that pixels are correct |
| Save buffer | Runtime save context, with `tooie::save_persistence` counters | Runtime saver and patch | `init_saving` | Each guest write marks a new generation | Guest writers; the saver thread | A failed promotion counts as failed and keeps the previous file and backup |
| Worker ownership | `tooie::lifecycle` (`src/main/runtime_lifecycle.cpp`) | Native | `enable` before workers start | `request_stop`, then drains | Runtime threads; `owner_mutex` | `fail` records the first error and requests a stop |
| Profile | `Profile::acquire` in the platform startup source and policy in `player_startup_common.cpp` | Native | Startup | After writer shutdown, before any relaunch | Process main thread | A profile already in use refuses startup |

## 6. Traces

Each trace names the symbol, the side and the thread. "Observable" says where the result can be seen; it is not a proof of
correct play.

### 6.1 Startup

For RecompLauncher Easy Setup, `--check-rom=FILE` runs a separate read-only check
in `main.cpp` before profile selection. `release/recomplauncher.json` declares
the cartridge ID and known dump for the launcher. The executable checks the size
and SHA-256 against the supported USA 1.0 image and returns a `wrong-input game`
message on failure. Play still validates the selected file at import.

1. `main` resolves a single location with `choose_location` in `player_startup_common.cpp`.
   Explicit QA profiles take priority, then absolute `RECOMPLAUNCHER_DATA`, then a readable
   `portable.txt` beside the executable, then the platform default. Only the default Windows
   location (`%LOCALAPPDATA%\BanjoTooieScurvyDogPort`) migrates the previous profile.
   `--play-rom=FILE` requires a managed folder. The manifest also passes
   `--launcher-data={data}` for direct shortcuts, which only carry arguments.
   If both sources are present they must agree. Neither path falls back to a standalone profile.
   A managed Return passes the locked root and marker identity to the replacement
   player with --return-managed-profile. It rechecks that marker and the stored ROM.
   A conflicting environment folder is refused.
2. `Profile::acquire` locks the profile and checks the selected files, including both EEPROM snapshots.
   An explicit ROM is checked against profile destinations before rotating logs. `open_log` keeps one
   previous log. `issue_evidence::start` starts the report writer.
3. `recomp::register_config_path(profile)`. `recomp::GameEntry` declares:
   - the ROM hash and internal name, `game_id bt.n64.us.1.0`, `mod_game_id "bt"` and an `Eep16k` save type;
   - the entry `0x80000400`;
   - `thread_create_callback = baseline::seed_thread_status`, which the runtime calls once per fresh guest context before its entry; it initializes status 0 to `0xFF01`, with no role, label, priority or history gate;
   - `on_init_callback = baseline::apply_boot_scatter`.
4. `recomp::register_game`, then `register_texture_packs`.
5. `register_boot_patch` (`native_registration.cpp`) registers the embedded patch and its generated table.
   `register_overlay_metadata` hands the original tables to the Tooie movable-overlay service.
   `recomp::overlays::register_overlays` registers those original section and overlay ID tables directly.
6. Standalone ROM import uses the main-thread callback. Managed play leaves that callback
   empty because Easy Setup owns the selection. An explicit ROM must succeed
   even if a stored ROM is present. `player_storage.patch` verifies staged normalized data, handles
   storage failures directly and preserves unrecognized stored files during ordinary checks.
   `prepare_saves` runs on Play or at QA startup. Only the default profile offers the
   older save import. QA retains its explicit `--import-save`.
7. `open_devices` (`devices.cpp`) initializes SDL video and audio, creates the window and calls `host::initialize`. A watchdog
   thread starts. It never requests quit; it only ends a run whose standard start or shutdown has not returned, by calling
   `quick_exit(124)`. In normal play (`player_options` sets `manual` when `--seconds` is absent) it arms only once quit is
   requested, with a five-second grace. For a QA `--seconds` run, its deadline is the bounded run plus five seconds from
   start.
8. `recomp::start` receives these callbacks:
   - the RSP callbacks from `tooie::audio_rsp::callbacks`;
   - the renderer, audio and input callbacks from `devices.cpp`;
   - `update_gfx`;
   - `vi_complete`.

   It allocates RDRAM, scans mods and starts the game start thread. The calling thread stays in the `update_gfx` loop.
9. The SDL owner processes pre-game pack actions. On ordinary Play, `pack_start_problem` checks the
   intended selection before save preparation or the irreversible Play flag. A refusal leaves the
   launcher open for correction. QA startup checks after the scan and initial VI. The final start
   guard remains in `update_gfx` before `host::render::latch_startup(true)` and `recomp::start_game`.
10. On the game start thread, `wait_for_game_started` runs:
    - the runtime `init`: `init_overlays`, the first 1 MiB load and `read_patch_data`;
    - `apply_boot_scatter` (the IPL3 scatter);
    - `load_mods`;
    - `init_saving`;
    - the entrypoint.

    Boot and core1 initialization then run in guest C (`patches/initialize.c`). Core1 and core2 are published by
    `tooie_publish_core1` and `tooie_publish_core2` at the original loader-completion boundaries.

Observable: `player.log` lines from each step. A registration or ROM failure shows the startup error dialog and returns 1.

### 6.2 From a guest patch to the player

1. `tools/bootstrap_dependencies.py` supplies the pinned runtime, renderer and toolchain dependencies.
   `tools/build_native_codegen.ps1` builds the corrected native Windows N64Recomp and RSPRecomp tools.
   `tools/generate_local.py --player --stage inputs` prepares original symbols, decompressed game inputs and audio RSP
   code from the ROM and reusable reference metadata. The historical codegen preparer is not the normal player path.
2. `cmake/GuestBuild.cmake` configures the original and patch TOML files with local input/output paths.
   If original translation is absent at first configure, it is produced once so CMake can discover its generated
   translation units. The original translation also has an ordinary dependency edge.
3. For each unit in `GuestSources.cmake`, Ninja invokes Clang for the MIPS o32 target and records its header
   dependencies. This includes the initializer and heap sources.
4. One `ld.lld` command links those objects with `render_bridge.ld` into `boot.elf` and `boot.map`.
   Ordinary section collectors handle code, constants and storage. The reserved guest memory range bounds the image.
   BSS is NOLOAD and starts zeroed in the runtime's fresh RDRAM allocation. The player starts the game once per process.
5. N64Recomp translates that ELF in strict patch mode, producing patch C, initialized bytes and function tables.
6. `BaselineRecompiledFuncs` compiles the original generated sources. `BaselineBootPatch` compiles the patch
   translation. `file_to_c` embeds the initialized patch image.
7. The native player link combines those outputs, actual host services and the selected patched runtime/renderer.
   Startup registers the generated tables directly. Actual load/move/unload services maintain Tooie's live overlay
   mappings throughout play.
8. Packaging uses `tools/package_player.py` and `release/player-windows-files.json`. Packaging and publication have
   their own source and artifact requirements.

### 6.3 Overlay load, publication, move and unload

The game owns loading, eviction, allocation and defragmentation. Native code maintains the translated-function mapping
and implements the entry thunks that the game writes into its relocated images.

1. **Fresh load.** An original overlay stub executes a `SYSCALL` carrying the overlay ID. `recomp_syscall_handler`
   calls the original loader, which allocates, reads, decodes and relocates the image, installs its thunk and rewrites
   the stub to a jump. A thread-local pending call records whether that loader reentered the prepared stub.
2. **Prepared entry.** The dispatcher resolves the installed thunk and publishes its section with
   `load_overlays(rom, text, size)`. It performs the thunk's register and memory effects, then calls the translated
   target. An alternate thunk also calls the original unload wrapper after the target returns. The overlay ID and
   runtime section table identify the provider; a second live image of one section cannot share its mapping.
3. **Moves.** `defragment_overlays` in `patches/overlay_patches.c` keeps the game's defrag and list-update decisions.
   The native service remaps a moved live section from its old text to its new text. After an alternate target returns,
   the dispatcher derives the thunk header from the current live mapping before calling its unload wrapper. It does
   not select a game thread, priority or first-sync episode.
4. **Unloads.** `ovl_unload` preserves the original caller-home stores and guest protection, reset, count and list
   operations. Immediately before freeing the image it calls `tooie_overlay_unload_prefree`. Native code checks the
   live image identity and outstanding execution, then removes that image's function mappings while its memory is
   still allocated. The guest completes its free.
5. **Scheduling.** The guest first-sync loop retains its own priorities, messages and yield operations. Native
   mapping services follow actual image and native-frame lifetime; they do not enforce a recorded startup sequence.

These services live in `src/game/overlay_dispatch.cpp`, with their shared declarations in `src/game/adapters.h` and
`patches/overlay_patches.h`. Core1 and core2 publication and device services remain in `src/game/adapters.cpp`.

### 6.4 One frame: actor, model, display list and RT64

1. **Construction begin.** Guest `func_800A7840` (`patches/graphics_patches.c`) runs on the guest thread that constructs
   graphics. This guide does not name that thread (unresolved). It takes the address of a local as the construction owner key, then:
   - calls `tooie_observe_frame_boundary(PRE_BEGIN)`;
   - calls `tooie_camera_construction_begin`, which advances the render epoch;
   - applies widescreen through `tooie_baseline_widescreen_frame` (HOST);
   - calls `tooie_shadow_reset`, `BEGIN` and `tooie_bk_frame_begin`;
   - writes `gEXEnable`, `gEXSetNearClipping(FALSE)` and `gEXSetTexcoordWrapPoint(256 * 4, 256 * 4)` at the frame display-list
     cursor. These enable extended GBI, select depth clamp and set the texture-coordinate wrapping point. The submitted
     start remains the one camera begin recorded, so these commands are part of the task;
   - calls the per-view construction `func_800A73F4`.
2. **Actor draw.** `func_80101808` (`patches/silo/draw_boundaries.c`, actor pipeline branch):
   1. It stages the callback and resolves the original draw arguments.
   2. It captures actor, descriptor, slot, birth, view and phase when the descriptor is inside `D_80132ED0[200]`.
   3. It opens an owner scope with `tooie_bk_actor_draw_begin`, calls `func_800DE448`, and restores the scope with
      `tooie_bk_scope_end`.
3. **Identity.** `bk_actor_id(birth, attachment, view, phase)` in `patches/silo/bk_pipeline.c` returns an ID in
   `[TOOIE_BK_ACTOR_ID_START, TOOIE_BK_ACTOR_ID_END)`.
   - Each owner has 4 views × 7 phases of 256-ID samples.
   - Generations wrap at `TOOIE_BK_ACTOR_GENERATIONS`, so IDs eventually reuse.
   - Actor and player IDs come from births, roster slots, views and phases, not from code or overlay addresses. This guide does
     not claim that an overlay move preserves every other owner's identity. Menu, UI and text occurrence keys are defined by
     their own owners in `patches/menu_state.c` and its companions.
   - Players use `bk_player_id(slot, …)` keyed by roster slot in `D_80135490`, not by the controlled player.
   - Menu, UI and text domains are separate ranges in `bk_pipeline.h`.
   - The HUD pass in `hud_patches.c` runs after the view loop. Each counter slot owns an item group and a page of
     glyph IDs. A changed infobar or counter identity cuts the item; a changed remembered letter cuts that glyph.
     The shared glyph converter draws ordinary print-buffer and kern letters as orthographic quads, including letters
     without an owner or beyond an owner's ID page. Only interpolation groups depend on those IDs. Coverage and texture
     coordinates come from each original rectangle's emitted words. Viewport, projection and geometry state are restored
     before other draws. Print and kern letters share a per-construction allowance derived from the original command
     capacity and the largest converted glyph; `camera_identity.h` owns that storage calculation. Pause-page headers
     and character-name lines have separate pages, with content and interrupted-draw cuts.
   - Option-box text uses its menu occurrence. Other dialog boxes receive text pages at their first text draw and
     release them in `gczoombox_entrypoint_0` before the box is freed. Their frame and two portrait parts use separate
     IDs on the same box lifetime and share its first-draw cut. `bk_text.inc` carries text IDs through enqueue and
     drawing. Unowned letters still convert; unsupported commands or storage outside the selected ordinary list retain
     their original draw rather than receiving a guessed identity or an out-of-bounds write.
   - Rain and leaf particles receive a per-effect serial at spawn in `weather_patches.c`. The serial occupies unused
     bytes in the existing particle record, so vector compaction and growth carry it with the particle. The draw ID
     combines effect, serial, view and phase in a separate domain. Serials wrap after 8192 spawns per effect across
     instances; this is a finite identity range, not a guarantee against reuse while an older particle survives.
     A declined weather scope leaves the ordinary model ownership path in effect. Successful scopes restore their
     enclosing owner and use the existing root camera-cut handling.
   - Core emitter particles use two unused bytes in their existing records. `particle_patches.c` stamps burst births
     immediately after initialization and stamps the update's tail birth using its original initialization flag.
     Model and sprite representations have separate ID ranges, both keyed by serial, view and phase. Model draws
     open the guest model scope; sprite draws push and pop one group around their matrix and drawing commands.
     Both use the existing camera-cut handling. Serials wrap after 32768 births across emitters, with the same finite
     reuse limitation as other birth-based IDs.
   - `world_placement_patches.c` keys placed props by their actual bank slot, with model and sprite domains kept
     separate. Insert/remove operations mark changed slots through submission; sorting and physical bank movement
     do not supply identity. Map roots use section, pass and view; graph nodes use their offset within the actual
     graph page. Teardown resets those pages. Map groups interpolate the game's integer vertex and texture-coordinate
     endpoints unless the existing float stream supplies positions. The two 2.5D actor sprite callbacks use the
     actor's existing birth and marker slot; they do not borrow prop or emitter IDs.
   - The two base-map passes may publish unrounded wave heights from `map_water_patches.c`. The original vertex
     processor still performs its callbacks and final packed copies; each final copy sets or clears the corresponding
     float height. `bk_water.inc` matches the actual bank, model, view and segment-1 address, fills the shared frame
     arena and updates already-staged views before submission. Previous-frame velocities remain separate by pass
     and view. Map initialization/release clears this history, and dbanim retains precedence. Unsupported or
     exhausted float slices use the integer stream. Packed texture coordinates keep the map group's interpolation.
     Nested segment suspension and restoration have a command allowance separate from optional world groups.
4. **Model.** `func_800DE498` (`patches/model_patches.c`) retains the draw phases and float evaluation order. Outside demo
   playback, a false sphere result becomes 1; a nonzero result retains its value. During demos, rendering also continues
   beyond the original frustum, but a guest scope distinguishes that extra drawing from an originally visible draw.
   `patches/player_model_patches.c` uses the same separation. Component, resource and other early returns remain separate.
   - The root publishes a true result to `D_8012C940` during extra demo rendering, then restores its saved result on normal
     completion or late resource rejection. Nested draws restore their enclosing suppression scope. There is no completion-time
     demo query. This does not restore unrelated nested state.
   - `patches/demo_render.c` retains generic animation, pose, material, deformation and texture preparation while skipping
     custom callbacks, expression-state/RNG advances and drawn-state writes that the original culled draw did not perform.
     The player retains pose/body/backpack rendering without the first-draw toggle or drawn publication on this extra path.
     `baseline_demo_render` executes the production helper with service doubles; translated model/player cases separately
     check draw boundaries, callback suppression and result restoration. These are not demo-playback observations.
   - Keep optional model/player operation fixtures aligned with intentional service-policy changes. Their
     `tests/model_operation_bindings.json` contract belongs to fixture qualification; current ELF measurements
     establish physical facts, and historical source/body measurements remain provenance.
   Shared helpers remain at their draw events:
   - root groups and the root envelope (`bk_pipeline.c`);
   - float segments and graph capture (`bk_graph.inc`, `bk_float.inc`);
   - selector spans (`bk_select.inc`) and sorted traversal (`model_sort.c`);
   - geometry (`model_geometry.c`), cull and LOD (`model_cull_lod.c`), the player model (`player_model_patches.c`) and the
     shadow (`shadow_producer.c`).
5. **Emission.** The helpers write RT64 extended-GBI commands into the same display list. `gEXMatrixGroup` and
   `gEXMatrixGroupNoInterpolate` push an ID-keyed group with per-component interpolation, and `gEXPopMatrixGroup` pops it
   (RT64 `include/rt64_extended_gbi.h`). Each push is paired with a pop in the same scope. A cut keeps the ID but withholds interpolation.
   Unsupported cases are identity refusals: they keep the original drawing with no group.
6. **Submission.** After `func_80015410` returns:
   - the guest queues `osExQueueDisplaylistEvent(PARSED)` and commits branch, menu and transition histories for this submitted
     construction only;
   - it submits through `func_8001A270`;
   - after construction ends, it blocks on the PARSED message before mutating post-submit state.

   A suppressed construction does not wait.
7. **Native.** The runtime delivers the task to `send_dl` in `devices.cpp`. That method applies any staged texture packs and
   passes the list to RT64, which uses the group IDs to match transforms between frames for interpolation.

Observable: rendered output, plus optional matrix and present traces. Operation fixtures exercise the authored bodies against
declared boundaries; they do not establish interpolation correctness on screen.

### 6.5 A setting: menu → persistence → consumer

`launcher_menu.cpp` uses the same `frontend_render.cpp` Inspector frame as settings and Details.
Standalone and managed startup wait for Play. Only QA starts directly. ROM import and
save preparation run on the main thread before `start_game`, never in a render callback.
`ui_style.hpp` scopes the shared flat style. `settings_menu.cpp` owns direct row-based
choice/slider navigation, responsive contextual help, capture dialogs and tab/focus layout.

F3 requests a scalar sample only while Details is visible and usable. `patches/player_details.c`
and `player_details_update.inc` sample the controlled player after contact and form update, before
the deferred callback. This is a player update. Values can still change later in the frame. Player
creation, retirement, world changes and denied control invalidate identity. A dirty world revision
alone does not prove a completed map load. `src/game/details_imports.cpp` copies the sample
synchronously without retaining guest pointers. `details_sample.cpp` rejects old visibility
generations and expires old samples. A valid End with frame and layout fields can invalidate a
conflicting map or slot. It cannot create movement data.

`details_sample.cpp` keeps the highest observed Y across a contiguous contact → air → contact
interval, including both endpoints. `details_overlay.cpp` shows its differences from the first
and last contact heights as **Last air rise / drop**. A new flight withdraws the previous pair.
Lost updates, a gap over 500 ms, a visibility change or a different player, form, port, slot,
map or world discard the history. The guest owns all position and contact observations.
This display arithmetic cannot establish an exact apex, surface type or fall damage.

The explicit QA movement script requests a separate stream from that guest owner even when F3
is hidden. `include/player_details.h` and `camera_sample.h` carry scalar controller, movement and
camera facts. A QA bit in the request token also enables selected egg count and the number
of completed blue-egg slot draws. F3 by itself does no extra inventory work. The guest
reports the selected port and retained pad, including button edges, after
the controller update. The identity follows a real player move and changes on retirement or world
invalidation. The camera vector at +0x80 contains pitch, yaw and roll. The host records samples
privately for this run and never reads a native guess at a player or camera address.

A requested visible QA run can post the existing Details toggle on its first
qualified action. The SDL thread still owns visibility. The hidden runner
uses a never-shown SDL/RT64 window and checks visibility, focus and normal
close. Without an explicit monitor it needs no secondary display. It still
needs a real graphics device and a Windows desktop session. Visible automated
runs keep checked Display 2 placement.

`tools/dev/game_test.py` records the delivered steps, checks normal shutdown
and compares the ordered signed pad values consumed across cold replays.
A retained value can span several updates. In the village tunnel check the
host allows a gap in wall time at each invalidation only. The controlled
update serial remains consecutive through both changes of map and player
lifetime. Walking after each arrival distinguishes restored control from
automatic tunnel movement. These checks supply no emulator timing guarantee.

`details_overlay.cpp` displays successful main swap-chain returns, rendering callbacks and player
updates as separate rates. The first is a scalar from `details_present.hpp` and does not prove
physical scanout. The passive overlay takes no input. Advanced collision and practice rows
remain unavailable. `details_sample` and `details_overlay` exercise these boundaries with
authored data.

Launcher input joins the mapper's existing release suppression when Play starts the game.
`ui_menu` and `launcher_menu` exercise real widgets without a game or GPU; displayed behavior
still needs player testing.

1. **Draw and queue (RT64 present side).** The render hook `draw` in `frontend_render.cpp` takes the latest `Snapshot`
   through `take_render_input`. `settings_menu.cpp` draws from it and calls `host::enqueue(Request)` under `request_mutex`.
   - The queue is bounded. A full queue drops all queued requests and sets `overflow`.
   - On the next `tick`, the pending requests are discarded and the menu closes. Menu input is quarantined, and the notice
     "Menu input queue overflowed; release controls to continue." is shown. Nothing from the dropped requests is applied or
     saved.
2. **Apply and persist (process main thread).** `update_gfx` calls `host::tick`, which drains the queue. `apply` validates each
   request. `update_preference` records the value with `tooie::frontend::settings::set_int` and publishes it in the consumer's
   atomic or live setter.
   - Persistence and application are separate: the value is written to disk by `settings::flush(true)` at the end of each
     `tick`, and a write failure shows a retrying notice.
   - The setting takes effect only when its consumer reads it (step 3).
3. Consumers read the latest value at their own boundary:
   - **Output rate.** `presentation_config.cpp` (`update_rate`) changes only RT64's refresh-rate fields, through `update_config`
     on the renderer context.
   - **Resolution and filters.** `update_screen` calls `update_resolution` and `update_filters`, under RT64's shared
     configuration lock.
   - **VSync.** The render hooks in `frontend_render.cpp`.
   - **Widescreen.** There is one live path, in this order:
     1. `set_live_widescreen_request` updates the request bits in `settings_word` (`presentation_config.cpp`).
     2. Each frame, `func_800A7840` calls `tooie_baseline_widescreen_frame` (`patches/minimum_cutscene.c`). That function
        reads `settings_word` through `tooie_baseline_presentation_settings` and runs `apply_widescreen`.
     3. For "Use game setting", `apply_widescreen` reads the game flag `0xBB9`. It suppresses widescreen during an original
        cutscene when Cutscene aspect is "Original (4:3)" and pillarboxing is available, and calls the original `set_widescreen` only when the effective state
        changes. It never writes the game's own preference.
     4. It publishes the applied state with `tooie_baseline_presentation_publish`, which reaches `publish_guest`.
     5. On the render thread, `reconcile_aspect` accepts the acknowledgement only for this process's generation. It sets
        RT64's aspect to Manual 4:3 for a pillarbox, to Manual at `tooie::widescreen::latched_aspect_ratio()` for widescreen, and otherwise to
        Original. The extended aspect used for HUD side origins is Expand only for acknowledged
        widescreen without pillarboxing. Stale acknowledgements and all other states use Original.
        This shared setting does not establish the position of a particular glyph on screen.

     Game camera, FOV, culling and aim calculations use the original translated `func_80015D14`, including the game's
     own widescreen multiplier. Host aspect no longer changes that shared result. Presentation owners read
     `tooie_get_latched_widescreen_settings` through `patches/game/widescreen_settings_abi.h` instead.

     `tooie_camera_wide_anamorphic` in `camera_emitters.c` identifies a participating view with both game widescreen
     and host width enabled. `func_800E44FC` applies the game's native widescreen factor to the X column of its fresh
     projection copy. This removes the squeeze that originally expected a widescreen television to stretch the image.
     RT64 `AUTO` supplies the target width for a full-width view; narrow and inset views retain their original viewport
     rectangles without that extra widening. The correction does not modify game camera fields or inspect FOV/aspect
     expressions, so camera effects take the same path. Fixed and float production,
     saved-matrix restore, replay, reflection fallback and projected model/shadow groups all retain `AUTO`; their
     identities, cut handling and interpolation components remain owned by their existing draw scopes.

     The same anamorphic rule controls the two affected orthographic owners. `func_800E42F0` uses the original wide-loader
     half-width divided by the native widescreen factor, or the corresponding reticle half-width. The original reticle
     centering and sizing therefore receive the same correction. In that class, `func_800DF944` in `ui_model_patches.c`
     places its wide-loader models in the same centered layout as those screens' text and sprites, using a spread of
     `810 / (608 * D)` with the `810 / D` bounds. Model size and local geometry keep their own wide-mode treatment.
     `tooie_camera_wide_presentation` additionally requires a full-width horizontal view. In that class, the HUD owner
     pins each side-aligned counter's model and rectangles to the same screen edge, with a full-width scissor; its
     letter brackets receive the corresponding viewport alignment. Centered items keep their centered placement.

     Transition mask coverage is applied at its draw owner in `transition_patches.c`,
     through `tooie_aspect_transition_scale` in `camera_aspect.h`. Here `s` is the transition's own scalar, `A` is the
     game's view aspect times 3/4 (applied by `func_80800098`; 4/3 in the game's wide mode, 1 at its 4:3 view), and
     `E` is the extension target / 16:9 (1 outside the full-width class).
     - Extension beyond the game's 16:9 view applies only in the full-width class.
       - The static falling-piece masks (uid `0x10` in, `0x11` out, and hold draws with those uids) widen on X only by
         `E`, through the game's per-draw axis-scale setter. They get no margin.
       - The other masks keep their shape through uniform scaling.
     - Every other transition gets an overscan margin at every aspect and in every class.
       The margin is 0.1 of `s`, composed once with `A`:
       - animated masks: `s * A * E + 0.1 * s`, equivalent to `target / (4/3) + 0.1` per `s` in the full-width class and
         1.1 at the game's 4:3 view;
       - hold draws: `E + 0.1`, uniformly.
     - The model reset clears the per-draw scale.

     This supersedes the earlier extension-only, no-margin policy.

     Orthographic bounds keep those owner-specific rules. `func_800E42F0` also emits a float projection from the same
     bounds for either resident matrix arena, retaining the fixed side copy at `D_8012D554` and the identity slot. Its
     nested list enables the extended commands itself; grouping and redirected graphics lists do not remove float precision.
     The complete matrix span is checked before writing. The separate saved perspective at `D_8012D558` remains the restore
     source for `func_800E4640`. `baseline_camera_float` executes the shared float, storage and command helpers;
     it does not execute the full translated camera producer. Shared arithmetic is in `camera_aspect.h`;
     `baseline_camera_aspect` checks the formulas against host settings, RT64 scale and subview placement; it does not
     execute the translated camera producers or verify pixels.
   - **Music volume, Quiet Talon Trot and Talon Trot toggle.** Read live by guest owners through their imports.
   - **Fullscreen.** Applied by SDL in `minimum_host.cpp`. A failed change is reported and not saved.
4. **Startup-only values.** The menu applies every listed display setting live: resolution, output rate, texture filtering,
   output scaling, Widescreen, gameplay aspect (republished by `tick` through `set_live_aspect_bits`), cutscene aspect, VSync
   and fullscreen. What `latch_startup` fixes for the process before `start_game` is the presentation generation, the
   pillarbox capability, and the retained startup compatibility layout fields of the startup word. Those fields are not
   applied state.

Observable: the menu state and `player.log` `config-applied` lines. A config-applied line is not proof of a presented frame.

### 6.6 Saves and shutdown

Before allowing the saver to start, `player_storage.patch` asks the profile owner for the initial
EEPROM image. Both the primary and backup are checked at acquisition, before Play and on this
final read. A changed, unreadable, unfinished or short save stops the load. Distinct complete
2,048-byte main and backup files are normal. A backup can supply the bytes if the main file is absent.

1. Guest EEPROM writes go through the runtime PI path. `pi-save-persistence.patch` calls `save_persistence::buffer_changed` to
   advance the generation. The saver thread writes a temporary file, then `tooie::promote_save_file` flushes it, keeps one
   backup of an expected-size main file, and promotes the new file. `acknowledge` records success or failure for that
   generation. A failed write is reported on the saver thread, and the saver keeps running once the report returns: the
   session continues, the next write or the final drain's single retry writes the buffer again, and the exit status
   records the report. In normal play the report is a dialog that blocks the saver until it is dismissed. If quit is
   requested while it is open, the fence's saver join waits for it, and the watchdog ends the process with 124 if the
   saver has not finished within the five-second grace.
2. Quit is requested from `update_gfx` in these cases:
   - a window or host close;
   - a lifecycle failure;
   - a refused or failed mod start;
   - for a QA `--seconds` run only, the bounded-run deadline (`quit_at` in `open_devices`).

   `ultramodern::quit` runs, and DP freeze is notified. The watchdog never requests quit; it only ends a shutdown that does
   not finish. A runtime report (`ultramodern::error_handling::message_box`, handled by `console_error` in `main.cpp`)
   never requests quit: it is shown on the thread that raised it, where the platform's dialog allows it (POSIX logs
   worker-thread reports only; a QA run, which is any launch with arguments, logs every report instead), and its caller
   owns any fatal flow. Any report still makes the exit status non-zero.
3. The terminal fence (`recomp-terminal-fence.patch`) works in this order:
   1. It calls `tooie::lifecycle::request_stop`, which signals launched producers.
   2. It joins startup and waits for producer quiescence under one budget.
   3. It admits the saver's final drain with `admit_final_drain`, then stops and joins the timer.
   4. It records `terminal_closed`, then releases RDRAM as the stock runtime does. Every RDRAM user has been joined by
      then.
4. `main` reads `terminal_closed` and logs the save counters.
   - If closure is not established, it keeps all memory, logs this, and exits with `_Exit(1)`.
   - Otherwise `SessionWriters::finish` closes devices and flushes settings, drains pack writes,
     and stops diagnostics. A failed save, settings write, pack write or terminal error prevents
     relaunch. Return closes the log and unlocks the same profile before starting a child.
     Quit overrides Return. QA sessions never start a child.
   - On Windows x64 the closure path was checked with Vulkan and with D3D12, using a temporary live-worker probe (zero
     live workers before the free). The POSIX `munmap` branch is unverified. The non-closure path still keeps every
     allocation and uses `_Exit(1)`.

Save-generation completion is reported separately from worker closure. A completed closure does not by itself prove that the
latest generation was persisted.

## 7. Input, audio, timing and texture packs

- **Input.**
  - SDL events reach `host::handle_event` on the process main thread.
  - `tooie::input` (`frontend_input_preference.cpp`) owns controller profiles, bindings and selection. The pinned SDL in the
    Windows build is RT64's bundled SDL2 2.26.3, as selected in `cmake/Baseline.cmake`.
    The package supplies `recompcontrollerdb.txt` beside the player. The SDL owner waits for neutral
    input and checks the recording target, active profile and deadline before saving the first
    eligible event. It suppresses navigation until release. The capture ID guards delayed cancellation.
    The selected pad can open, navigate and record bindings in Settings in the background.
    Keyboard input requires real window focus. The render thread shows the same editor after capture.
    Both taps and held inputs use the profile for A/B, movement and D-pad. Modern layouts use
    the two bumpers to switch tabs. N64 uses the profile's L/R and leaves Menu unbound by default.
    The optional L + Start switch belongs to the active profile. Event and poll paths resolve
    two distinct current pad bindings before menu dispatch and leave the modifier layer intact.
    The host owns Menu so one press cannot also activate a widget.
    Layout creation adds a profile with fresh defaults and keeps the previous profile intact.
    Optional layout and label fields in profile extras survive selection, duplication and reload.
    Existing profiles without a layout use the detected device family and existing device labels.
    Keyboard and controller resets are independent. Creation stops at 16 per controller without pruning older profiles.
  - `devices.cpp` combines the selected gamepad with keyboard state and publishes port 0 through `input_callbacks`.
  - First-person aim reaches the guest through `tooie_baseline_first_person_aim`.
  - Optional ordinary camera control uses an independent right stick. The SDL owner checks actual
    SDL axis sources and rejects button-backed C axes, shared stick axes and recognized N64
    mappings. Each read pairs the stick axes with a second button sample built without
    base right-axis C bindings. Digital, keyboard and modified actions stay independent.
    Changing camera mode never rewrites a profile. The guest chooses the button sample
    before forming edges, retaining stock controls for replay, Z and ineligible modes.
    Withdrawing camera motion keeps the matching button sample for
    the retained pad. The SDL side applies the camera deadzone separately
    from movement and aim. The guest applies a 20% per-axis threshold and
    integrates turn and zoom at the selected sensitivity using game time.
    `patches/camera/ordinary_stick.inc` uses the active angular command for
    pivot, swim and climb. Flight uses its own heading query. Each mode
    keeps its collision solver and target. Only the ground pivot uses the
    fractional zoom rows. Three rows give a quadratic curve and restricted
    tables use the two available rows. Digital controls retain priority.
  - Windows QA uses `tools/dev/game_test.py` and `tools/dev/routes`. The title sequence is timed.
    The scored action starts after a qualified village arrival and uses successful controller
    reads. `game_test.cpp` associates observations with the latest read and `game_moves.hpp` checks
    the actual ordered changes. A read count alone cannot prove an input edge or a game update.
    See [BUILDING](BUILDING.md) for copied-save setup and limits.
  - The selected `ProductActions` in `minimum_host.cpp` offers the 2x fast-forward hold and the Details toggle.
    The controller hold follows gameplay admission across focus changes. Keyboard input requires focus.
    Defaults bind them to F6 and F3. F5 save-progress and F7 cutscene actions have no selected utility provider; F8-F12
    have no built-in utility defaults. The legacy mapper names are not evidence of a live player feature.
    Plain F4 requests a retrospective summary of up to ten seconds, unless an active binding
    (including fast-forward) or capture owns the key. `issue_evidence.cpp` bounds ordinary
    `issue-summary-*.jsonl` files to 64 KiB. Missing task coverage is distinct from a measured zero.
    Default sessions keep the detail sink off and skip the large snapshots. The pre-Play choice
    latches detail for this run, before gameplay. Detailed and scripted reports retain schema 6
    and the 64 MiB limit. No F4 action automatically starts a developer matrix trace.
    The log marker and asynchronous file completion have independent status.
  - Script-end reporting is off by default. For a QA run, use `--profile-dir FOLDER --seconds N --input-script FILE --report-at-script-end yes`.
    `N` is 1 through 900 seconds. The report option accepts `yes` once. Only successful script completion queues a single request.
    After releasing the input lock, the main thread drops the request if quit or stop is in effect on that tick. Otherwise it invokes
    the same report action as F4. An aborted script queues nothing. Check the writer's `baseline issue-report` result for `success=1`
    and the filename to confirm a saved report.
- **Audio.**
  - `tooie::audio_rsp::callbacks` selects audio tasks and runs the generated RSP program after checking the actual DMA and
    command ranges. Only instruction bytes consumed by that generated program must match; boot bytes, unrelated task metadata
    and live data are not historical admission conditions. Verified instruction images can relocate; a changed image at the
    same address is detected. Unsupported exits report failure rather than forging completion. `baseline_audio_rsp` exercises
    the real adapter and stock loader with instruction-executor doubles, so it does not establish PCM or playback quality.
  - Samples reach `queue_samples` in `devices.cpp`.
  - Original audio dispatch follows the translated guest path. Native code supplies RSP and audio-device services.
  - The original `glintrosyncDll_entrypoint_1` music wait keeps its own elapsed-time check,
    accumulator and targets. An unmet target retries at `0x808002BC`. Before the next elapsed
    reading the guest can service one external event and allow a higher-priority thread to run.
    `tooie_wait_for_game_event` in `src/game/adapters.cpp` uses the same lifecycle-aware
    operation as the SFX sweep. One millisecond bounds the requested wait for an event. A
    dispatched worker may run longer. Count reads elsewhere and graphics scheduling are unchanged.
    Guest code owns the timing decisions and the runtime supplies scheduler services.
    Optional observations in the Windows test preset compare audio
    offered, retained and queued at the original load and wait boundaries.
- **Timing.**
  - Guest wait and divisor policy are in `patches/demo_timing.c` (`func_800151BC`, `func_8001608C`) and the refresh hint in
    `patches/graphics_rate.c`.
  - `osYieldThread` uses the selected `ultra_translation` child: poll lifecycle state, drain pending external messages without
    waiting, enqueue the caller at its actual priority, then use the existing scheduler and context wait. Another runnable
    thread with equal or higher priority can run; otherwise the caller continues. Ordinary strict-higher-priority preemption
    remains unchanged. Yield adds no timed sleep or priority change.
  - Restarting a stopped message waiter reinserts it into its saved message queue, then schedules that queue's priority/FIFO
    head. It does not bypass competing waiters. The selected runtime's lifecycle cases exercise receive/send competition,
    self-stop/restart and terminal cleanup.
  - The first-sync guest wait loop calls that service directly. The guest owns its loop, priority and message operations;
    there is no native entry, promotion or episode admission sequence.
  - The guest clock is owned by the selected timer child (`timer-guest-clock.patch`, `src/main/guest_clock.hpp`).
  - `osViGetCurrentLine_recomp` derives the VI half-line from that clock's full-width, unoffset elapsed time and the
    active mode's V_SYNC value, read under the VI owner's mutex. It follows rate changes and the VI epoch; it models
    retrace timing, not physical display scanout. The initial NTSC half-line count applies before a mode is set.
  - Output rate is RT64 interpolation. No game logic runs faster.
  - `src/main/virtual_clock.cpp` holds the F6 rate request (the player's 2x hold); the selected timer child owns guest time
    and re-anchors when it is notified of a rate change.
- **Texture packs.**
  - The runtime scans the profile `mods` folder. `pack_settings.patch` preserves settings across
    incomplete scans, distinguishes a rejected archive from a transactional read failure, and
    checks enabled dependencies and versions. A bad pack can be skipped without erasing its settings.
    Pending snapshots own their bytes and must finish before destructive rescan and profile release.
  - `texture_pack_menu.cpp` supplies copied rows to the launcher. The SDL owner imports an RTZ,
    checks existing identities, enables packs, orders the complete list and handles declared HD
    options before Play. Unsupported entries can be disabled. The player runs the ordinary game
    mode only. A custom-mode archive cannot be imported as an ordinary texture pack.
  - `register_texture_packs` registers `rt64.json` content and the `.rtz` container type with the runtime mod service.
  - `enable_texture_pack` stages each pack during mod load. `apply_texture_packs` then applies the staged set once at
    `send_dl`, through stock RT64 `TextureCache::loadReplacementDirectories`. That function accepts a directory or a zip
    path. `texture_pack_results.patch` reports database load, hash version and resolved paths.
    A database result alone does not prove a particular texture was drawn.
  - The ordinary launcher refuses code mods and ROM patches. There is no in-game pack menu.
    A separate trusted QA example (`--state-mod`) loads a local event listener. The guest
    in `talon_trot_toggle.c` publishes `bt_state_committed` after state bookkeeping and before
    the new state initializes. The event concerns all players. The listener queries
    `bt_mod_api_version`. Native `state_mod.cpp` owns the bytes and test observations, and
    RecompModTool records the imports and callback. The runtime checks placement before copying
    the sections and resolves the imports and callback during linking.
    This path supplies no original routine hooks, arbitrary plugin loader or BPS support.
  - The registered game has compressed code and supplies no decompression callback for the runtime's code-mod hooks
    (`src/main/main.cpp`). This is separate from the game's own overlay decompression.

## 8. Rules for changing the code

Compiler/linker checks, strict patch mode, actual import and shared-layout contracts, and code review support these rules.

- **Where policy goes.** Write game behavior in guest C. Keep the original operation order and its reads. Mark every
  departure `@recomp` or `@tooie` and say why in the patch.
- **New state.** Keep it patch-owned; use separate storage by default (such as `births[200]`). A tag may occupy verified
  unused bytes only when the actual layout, copying, reuse and lifetime support it. Preserve original object size,
  offsets and live fields. Unknown bytes are not established spare storage.
- **Before you emit.** Check each premise before you emit an identity or group, and decline rather than guess. A declined
  draw keeps its original commands (an identity refusal). A broken ABI, layout or identity invariant is a required stop, not
  a refusal; do not turn one into the other.
- **Shared ABI headers.** Change both sides together: `include/*_abi.h`, `patches/game/*_abi.h`, shared state structures and
  consumer `static_assert`s. Add an address export only for a real native reader.
- **Overlay functions.** Identify them by overlay and symbol, not by address.
- **Native code (new work).** It supplies actual runtime, mapping and device operations (section 3.3). A native guard
  must protect a concrete ABI, memory or lifetime requirement; game decisions belong in guest C. Native code never
  changes guest memory from menu callbacks, and never reads mutable menu state from guest or render threads; use the
  published snapshot and atomics.
- **Settings.** Persist a preference separately from applying it, and apply it at the consumer's next boundary. A new
  startup-only setting must say so where it is shown.
- **Dependencies.** Change pinned dependencies only through their maintained patches (`dependency-patches/`,
  `patches/codegen/`) and the series in `dependencies.lock.json`, with `PROVENANCE.md`; `tools/bootstrap_dependencies.py`
  applies them. Acquired checkouts under `deps/` are never edited by hand.
- **Never commit** ROMs, generated code or data, profiles, saves, logs or build products.

## 9. Pinned dependencies and carried adaptations

Exact revisions are in `dependencies.lock.json`. The player compiles its pinned dependency checkouts directly.
`tools/bootstrap_dependencies.py` checks out each pinned commit, applies that dependency's `patches` series in order
with `git apply --index`, and records the result as one local commit on the pin. A `directory` entry names a submodule;
it is committed first, so the dependency's commit records that submodule's commit. The commit's author, date and
message are fixed, so its id is the same on every machine. `dependencies.lock.json` names it as `patches.commit`.
It is not published; setup recreates it from the public pin and the patches.
Developer edits in a checkout are ordinary `git status` changes, and setup never moves a checkout that has them.
Configure does not read, rewrite, substitute or check dependency sources; the build compiles the checkouts.

- **N64ModernRuntime.**
  - The prepared checkout's own `events`, `timer`, `threads`, `threadqueue`, `mesgqueue`, `dp`, `recomp`, `pi`, `overlays`
    and `ultra_translation` sources carry the patches in `dependency-patches/runtime/`; the runtime's targets compile them.
    `ultra-translation-yield.patch` supplies the standard yield implementation. `overlays-unload-exclusive-end.patch`
    makes the unload interval's end exclusive, preserving a section that begins exactly there. `timer-guest-elapsed.patch`
    and `events-vi-half-lines.patch` supply the clock and synchronized mode reads used by the VI-line service.
    `dp-freeze.patch` also adds the DP freeze gate header `ultramodern/include/ultramodern/dp-freeze.hpp`, which the
    patched `events.cpp` and `dp.cpp` and the project's `devices.cpp` include.
  - `dependency-patches/runtime/PROVENANCE.md` describes each patch. The patched files differ from the pinned upstream
    files; read the patches before relying on upstream behavior for timers, events, threads, save or shutdown.
- **RT64.**
  - The prepared checkout carries `dependency-patches/rt64/*.patch`: the five generic repairs, `matrix_trace` (its recorder
    is `src/main/rt64_matrix_trace.cpp`), the minimum-host SDL backend and Inspector, `vulkan_present_id` (in the Plume
    submodule) and `present_trace`. `dependency-patches/rt64/PROVENANCE.md` lists each patch.
  - `present_trace` always counts successful main swap-chain presents. Only the optional timing
    trace uses `-DTOOIE_BASELINE_PRESENT_TRACE=ON` and `src/main/pacing_present_probe.cpp`.
    `adapter_selection` rejects failed Plume adapter queries before releasing the candidate and
    clears a previous adapter's driver version when replacing it. `loader_startup` handles long
    Windows paths and returns the existing missing-library result on failure. The startup fixtures
    check control flow and lifetime with doubles. Only a successful real renderer can identify
    the selected API. The requested API and a generic setup failure cannot establish GPU support.
  - `TOOIE_BASELINE_RT64_VULKAN_ACQUIRE_PACING` (the Vulkan acquire-paced present candidate) is OFF in the preset and by
    default, so presents use stock RT64 pacing.
  - Backend and buffering defaults (`src/main/main.cpp`, `src/main/devices.cpp`): without an explicit request the player
    lets RT64 select the backend (Automatic, with RT64's own creation fallback) and requests triple buffering; the backend
    determines the actual swap-chain image count. Explicit QA `--api vulkan|d3d12` requests stay exact, and an explicit
    D3D12 request that RT64 does not honour is refused. The choice follows a matched five-arm comparison on one Windows
    host (title screen, fixed 60 Hz output rate, present trace on) in which every arm had the same late-present count; it
    does not measure the default Original cadence, traceOFF gameplay or other drivers.
- **DXC.** The player copies `dxcompiler.dll` and `dxil.dll` from the `dxc_windows` dependency directory named in
  `dependencies.lock.json`; dependency setup verifies that archive when it acquires it.
- **N64Recomp.** The standalone offline code generator that writes `funcs_*.c` and `boot.c` is the pinned N64Recomp
  (`deps/N64Recomp-codegen`) with `patches/codegen/fp-condition-bit.patch` applied by dependency setup. It corrects the
  floating-point condition-bit operations and the naming of regular reference calls. `tools/build_native_codegen.ps1`
  builds `N64Recomp.exe` and `RSPRecomp.exe` natively into `build/native-codegen/`, which the presets and
  `generate_local.py --player --stage inputs` use. Its Windows text-mode writer emits CRLF generated C; RSPRecomp's
  indirect-jump `case` order follows MSVC's `unordered_set` iteration. Neither changes the translated code.
  The runtime checkout nests its own N64Recomp, which supplies `recomp.h` through `RUNTIME_RECOMP_INCLUDE`
  (`cmake/Baseline.cmake`) and the N64Recomp/LiveRecomp libraries that librecomp links. `dependencies.lock.json` records
  both revisions.
- **RecompFrontend.** Pinned as a reference for the RT64 render-context wiring in `devices.cpp`. Its translation units are not
  linked.
- **Decompilations.** Original generation uses the pinned `banjo_tooie_decomp`. Guest patches compile against the
  content-verified header view `banjo_tooie_patch_headers` (`tools/baseline/guest_patch_headers.json`).

A new upstream pin requires every maintained patch for that dependency to be checked again.

## 10. Validation classes and limitations

Supported regression tests use the opt-in `BUILD_TESTING` configuration. Historical operation-fixture sources remain
outside that graph. What each check establishes:

- **`tools/check_repository.py`** (CI): tracked-source, pin and exclusion rules only.
- **ctest** (`windows-tests` test preset; the `windows-dev` player configuration has no tests): the registered source,
  runtime, rendering, input, save and startup checks.
  - A controlled service test establishes only its declared cases. It is not whole-game, GPU or player-visual evidence.
- **The ordinary CMake/Ninja graph**: compiles source dependencies and links generated patch/original outputs into the
  player. Missing-output and changed-input build checks exercise that graph; they are separate from gameplay.
- **`package_player.py`**: the package matches a clean committed checkout and the allowlist.

None of these establishes a complete playthrough or correct rendering; those come only from play testing.

Current limitations, stated as fact:

- **Native code retains Tooie-specific lifetime and mapping services.** `src/game/overlay_dispatch.cpp` implements
  relocated entry thunks and keeps runtime mappings consistent with guest load/move/unload operations. Console-style
  code modification needs this host adaptation because translated native code does not execute the modified MIPS bytes.
- **Guest patches still use raw offsets and fixed addresses** where field meanings are not established.
- **Historical operation fixtures are not the current test graph.** Their stored bindings and measurements describe
  earlier declared cases. They neither constrain ordinary source layout nor supply a current passing result.
- **Owner IDs are finite.** Actor generations wrap, and births saturate to 0 after `TOOIE_BRIDGE_MAX_BIRTH`. An unusual reuse
  of the same slot or model needs its own evidence.
- **Preparers with `assert`-based identity checks refuse to run** under `python -O` or `PYTHONOPTIMIZE`.
- **The canonical heap pipeline still compiles render-wrapper and HUD-projection sources that the player does not link**
  (section 4). The ordinary-bundle sources are compiled only by full, non-`--player` generation. `src/game/widescreen.cpp` still exports `tooie_get_hud_aspect_bits` and
  `tooie_get_hud_widescreen_enabled`. A selected trial image's generated `boot.c` contains no reference to either, so the
  player does not call them.
- **Retained engineering profiles and source** (retired carrier compiles, `linux-dev`) remain, and some
  source comments still name retired engines. They are not alternate player routes.
- **Texture-pack evidence is scene-specific.** A prior Windows comparison with BT Reloaded 0.1.1 at 4× showed different file-select text and artwork. Check other packs and scenes separately.
- **Runtime evidence is per product.** Claiming gameplay or normal-closure qualification for a changed player requires
  evidence that carries by product identity and the affected paths; a final player with a new default or clean source
  needs its own supported run. Intermediate body edits do not each need a full player route. This documentation and the
  present-trace comparison in section 9 (trace-on title-screen evidence only) make no gameplay or closure claim.

## Attribution

Several guest files adapt BanjoRecomp mechanisms and keep their attribution headers:
- `patches/silo/bk_pipeline.{c,h}`;
- `patches/graphics_patches.c`;
- `patches/transition_patches.c`;
- `patches/demo_timing.c`.

`src/main/si_adapter.cpp` keeps the attribution of its CIC algorithm. `src/main/devices.cpp` follows RecompFrontend's public
RT64 wiring. [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) and `third_party/notices/` hold the notices. Keep every notice
and adaptation header when you edit these files.
