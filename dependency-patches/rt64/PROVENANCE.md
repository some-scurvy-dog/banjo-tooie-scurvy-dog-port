# RT64 patches

These patches are project changes to RT64 commit `6f1c2d99a4ea571c139f449c326fd176ba8f3496`, licensed under the MIT
License by the RT64 contributors. `tools/bootstrap_dependencies.py` checks out that commit and its locked submodules. It
then applies the patches with `git apply --index`, in the `rt64` `patches.series` order in `dependencies.lock.json`, and
records the result as local commits on the pins. `vulkan_present_id` has `"directory": "src/contrib/plume"`: it is
applied and committed inside the Plume submodule first, so RT64's commit (the lock's `patches.commit`) records that
submodule commit. The player compiles the checkout directly through RT64's own targets (`cmake/Baseline.cmake`). Applying a patch does not establish a
live workload hit, GPU delivery or visual acceptance.

| Patch | RT64 source | Compiled |
| --- | --- | --- |
| `owner_index_guard` | `src/hle/rt64_game_frame.cpp` | always |
| `transform_upload_guard` | `src/render/rt64_transform_processor.cpp` | always |
| `rotation_interpolation` | `src/common/rt64_math.cpp` | always |
| `pop_matrix_group_projection` | `src/gbi/rt64_gbi_extended.cpp` | always (required, see below) |
| `projection_residual` | `src/render/rt64_projection_processor.cpp` | always |
| `matrix_trace` | `src/hle/rt64_workload_queue.cpp` | always; its recorder is `src/main/rt64_matrix_trace.cpp` |
| `present_trace` | `src/hle/rt64_present_queue.cpp` | successful present count always, timing trace only under `TOOIE_RT64_PRESENT_TRACE` (`-DTOOIE_BASELINE_PRESENT_TRACE=ON`) |
| `minimum_host_imgui_impl_sdl2_custom_cpp` / `_h` | `src/imgui/imgui_impl_sdl2_custom.{cpp,h}` | always (player SDL2 backend) |
| `minimum_host_rt64_inspector_cpp` / `_h` | `src/gui/rt64_inspector.{cpp,h}` | always (player Inspector) |
| `vulkan_present_id` | `plume_vulkan.cpp` (Plume submodule) | always; acquire pacing only with `TOOIE_BASELINE_RT64_VULKAN_ACQUIRE_PACING` |

To change a patch, use a temporary checkout at the pinned revision with the earlier
patches applied and regenerate the patch as a standard `git diff` with three lines
of context. Leave the acquired checkout clean and rerun dependency setup. It
rebuilds the local patch commits from the pins and reports RT64's new commit id for
`patches.commit` in `dependencies.lock.json`; it never moves a checkout that has
local changes. A new RT64 pin requires every patch to be checked again.

## Generic repairs

- `owner_index_guard`: scene/workload mapping and `matchScene` keep workload-local indices with their owning workload
  and reuse only compatible projection anchors.
- `transform_upload_guard`: `TransformProcessor::upload` selects interpolated arrays only when the current workload has
  a mapped predecessor, matching `process`.
- `rotation_interpolation`: quaternion interpolation keeps the caller's endpoint convention. It supplies the two
  independent spherical coefficients that the pinned helper omits.
- `pop_matrix_group_projection`: `GBI_EXTENDED::popMatrixGroupV1` reads the public projection selector from command
  word 1, matching the public encoding.
- `projection_residual`: `ProjectionProcessor::process` preserves source combined matrices and mapped endpoint
  decomposition residuals.

The four minimum-host patches supply the player's ImGui SDL2 backend and RT64 Inspector sources in the checkout itself.

### Selected projection anchors

The owner-index guard admits scene candidates only with the mapped predecessor of the current first workload. Inside
`matchScene`, workload-local projection indices remain restricted to their owning first workload. IGNORE projections do
not inherit a mapping.

The first reusable projection anchor must have the same effective projection key:

- an equal ID;
- for explicit IDs, also equal decomposition and position/rotation/scale/skew/perspective component policies.

AUTO keeps its AUTO-compatible behavior. Explicit current-to-previous mapping still requires equal IDs.

So a WORLD camera and a later IGNORE or differently identified projection in one scene do not share the WORLD camera's
mapping merely because the WORLD camera came first. This guard does not establish semantic scene assignment: candidate
ranking is still nearest-matrix and greedy. A crossed candidate can take a rightful predecessor before a later
explicit-ID check refuses the mapping. This is a source limitation, not evidence that a reported wall-camera event
reaches it.

### Selected transform upload

`TransformProcessor::process` clears its interpolation/previous arrays and fills them only when a previous frame exists
and this workload is mapped. The upload guard uses that same predicate. With a previous frame but an unmapped current
workload, upload must select the N original matrices. Without the guard it would select an empty interpolation array
with an N-element upload range. `BufferUploader::Upload` checks for a nonnull source and a nonempty range, but not the
source vector's logical length. This repairs a conditional producer/consumer disagreement. It is not an inevitable
crash, and not an established Tooie artifact cause.

### Projection-pop decoder exception

The pinned public `gEXPopMatrixGroup` encoding puts the count in command word 1 bits 0..7 and the boolean projection
selector in word 1 bit 8. The upstream decoder reads the count correctly but reads the selector from word 0 bit 8. The
one-line patch corrects only that selector read; public-command correctness belongs in RT64 rather than in game-owned
identity policy.

The selected player depends on this repair. The guest BK menu-text bracket (`patches/silo/bk_text.inc`):

- pushes a PROJECTION matrix group in `bkt_open`;
- pops it in `bkt_close_open` with `0x6400000D` / `1 | (1 << 8)` (count 1, projection selector in word 1 bit 8).

Opcode `0x0D` leaves word 0 bit 8 clear. So the unrepaired decoder would pop the MODELVIEW group stack and leave the
projection group pushed. The patch is therefore **required** while that emitter ships and must stay in the series. This
is a source and selection fact: the menu-text path is linked into the selected player, but its runtime behavior is not
observed here. Offering the one-line fix upstream stays optional.

### Player projection residual preservation

`projection_residual` has no auxiliary camera fallback or IGNORE-group matching policy.

- **Unmapped path.** Preserves the source combined matrix, scaling only its X column for aspect adjustment.
- **Mapped path.**
  - Preserves the decomposition residual at processed endpoints within floating-point rounding, and keeps RT64's
    interpolation flags and weights.
  - When RT64 skips projection interpolation, the current source residual is used for both composed matrices.
  - Intermediate residuals use a linear correction.

None of this is a visual acceptance claim. The CPU matrix regression (`tests/rt64_projection_preservation_test.cpp`,
built with `TOOIE_RT64_PROJECTION_RESIDUAL_ONLY` against the prepared checkout) can prove source-matrix and clip-depth
preservation. It cannot prove that Greg's Jinjo Village scene or other reported artifacts are resolved.

## Presentation patches

- `present_trace` counts successful main swap-chain returns for F3 in all builds.
  - The UI reads a scalar. A successful return does not establish monitor scanout or GPU duration.
  - Only the separate timing trace is wrapped in `#if TOOIE_RT64_PRESENT_TRACE`.
  - `-DTOOIE_BASELINE_PRESENT_TRACE=ON` defines it and adds `src/main/pacing_present_probe.cpp`.
  - The trace is not scanout or visual proof.
- `vulkan_present_id` resets the present ID after a successful swap-chain replacement.
  - On Windows, the separate `TOOIE_BASELINE_RT64_VULKAN_ACQUIRE_PACING` option uses acquire back-pressure instead of
    the present-wait throttle. It is a platform-specific pacing adaptation, not a game simulation-rate change.
  - That option is OFF by default and in the presets, so presents use stock RT64 pacing.
  - Local player feedback supports smooth output with it, but that is not a guarantee for every GPU, driver or display
    configuration.

## Windows startup

- `adapter_selection` in Plume rejects a failed adapter description or shader query before any further
  use, preserves the current winner and clears the prior driver's version when switching devices.
- `loader_startup` measures the path in wide characters and retries truncated names. A required DLL
  load failure returns RT64's existing `DynamicLibrariesNotFound` result.

## Live texture packs

The player's texture packs use the runtime mod service and RT64 `TextureCache::loadReplacementDirectories`
from `src/main/devices.cpp`. `texture_pack_results` reports the actual database read, hash version when known
and resolved path count for each source. Selection order, decoding and rendering are unchanged.
