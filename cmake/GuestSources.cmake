# The selected guest patch sources, in link order (BK patches/Makefile equivalent): add a source here to compile
# and link it into boot.elf. Every object takes TOOIE_GUEST_FLAGS; a row adds only what that one object needs.
# Common codegen: BK -mno-check-zero-division; -ffp-contract=off because the original (IDO-built) code never
# fuses floating-point operations, so the replacements keep its rounding. F3DEX_GBI_2 is the GBI (BK: F3DEX_GBI).
# tooie_guest_object(<object name> <source> <extra flags...>) is defined in cmake/GuestBuild.cmake.
set(TOOIE_GUEST_FLAGS
    -target mips -EB -mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg -nostdinc -D_LANGUAGE_C -DMIPS -fno-builtin
    -mno-check-zero-division -ffp-contract=off
    -DTOOIE_PRE_BACKGROUND=1 -DTOOIE_CPU625=1 -DTOOIE_NPC665=1 -DTOOIE_BACKPACK621=1 -DTOOIE_TROT_TOGGLE=1
    -DTOOIE_BRIDGE_REQUIRED_STOP=1 -DTOOIE_BK_PIPELINE=1 -DTOOIE_ACTOR_PALETTE=1 -DTOOIE_BASELINE_HOST=1
    -DTOOIE_CAMERA_HONEY=1 -DTOOIE_HAND862=1 -DTOOIE_SHADOW_COEFFICIENTS=1 -DTOOIE_PLAYER_BOUNDARY=0
    -DTOOIE_PLAYER_SECONDARY=0 -DTOOIE_CKCOPY=0 -DTOOIE_BRIDGE_PHYSICAL_LIST_BYTES=0x1D03E0u -DF3DEX_GBI_2= -Dmips
    -I${CMAKE_SOURCE_DIR}/patches/camera
    -I${CMAKE_SOURCE_DIR}/patches
    -I${CMAKE_SOURCE_DIR}/patches/silo
    -I${CMAKE_SOURCE_DIR}/patches/render_wrapper/guest/production
    -I${CMAKE_SOURCE_DIR}/patches/render_wrapper/guest
    -I${CMAKE_SOURCE_DIR}/patches/game
    -I${CMAKE_SOURCE_DIR}/patches/minimum-host
    -I${CMAKE_SOURCE_DIR}/include
    -I${CMAKE_SOURCE_DIR}/deps/banjo-tooie-patch-headers/include
    -I${CMAKE_SOURCE_DIR}/deps/banjo-tooie-patch-headers/lib/ultralib/include
    -I${CMAKE_SOURCE_DIR}/deps/banjo-tooie-patch-headers/src
    -I${CMAKE_SOURCE_DIR}/deps/rt64/include
    -I${CMAKE_SOURCE_DIR}/deps/N64ModernRuntime/ultramodern/include)
tooie_guest_object(boot patches/initialize.c -DTOOIE_BOOT_INITIALIZER_ONLY=1)
tooie_guest_object(core1 patches/initialize.c -DTOOIE_CORE1_INITIALIZER_ONLY=1)
tooie_guest_object(heap patches/game/heap.c)
tooie_guest_object(camera_honey_bridge patches/silo/render_bridge.c)
tooie_guest_object(player patches/silo/player_boundary.c)
tooie_guest_object(bk patches/silo/bk_pipeline.c)
tooie_guest_object(actor patches/silo/actor_palette.c)
tooie_guest_object(bone patches/silo/bone_handler.c)
tooie_guest_object(pair patches/silo/draw_boundaries.c)
tooie_guest_object(silo patches/silo/silo_nodes.c)
tooie_guest_object(leaf patches/silo/leaf_handler.c)
tooie_guest_object(lifecycle patches/silo/player_lifecycle.c)
tooie_guest_object(camera_lifecycle patches/camera/camera_lifecycle.c)
tooie_guest_object(camera_ncpod patches/camera/camera_ncpod.c)
tooie_guest_object(camera_pools patches/camera/camera_pools.c)
tooie_guest_object(camera_emitters patches/camera/camera_emitters.c)
tooie_guest_object(camera_replay patches/camera/camera_replay.c)
tooie_guest_object(camera_hook_leaves patches/camera/camera_hook_leaves.c)
tooie_guest_object(camera_state patches/camera/camera_state.c)
tooie_guest_object(demo_timing patches/demo_timing.c)
tooie_guest_object(shadow_projection patches/camera/shadow_projection.c)
tooie_guest_object(camera_pre_background_state patches/camera/camera_pre_background_state.c)
tooie_guest_object(camera_pre_background_slots patches/camera/camera_pre_background_slots.c)
tooie_guest_object(music_gain patches/music_gain.c)
tooie_guest_object(minimum_cutscene patches/minimum_cutscene.c)
tooie_guest_object(graphics_rate patches/graphics_rate.c)
tooie_guest_object(quiet_talon_trot patches/quiet_talon_trot.c)
tooie_guest_object(talon_trot_toggle patches/talon_trot_toggle.c)
tooie_guest_object(modern_fps patches/first_person_patches.c)
tooie_guest_object(player_details patches/player_details.c)
tooie_guest_object(flap_flip_landing patches/flap_flip_landing.c)
tooie_guest_object(transition_patches patches/transition_patches.c)
tooie_guest_object(transition_state patches/transition_state.c)
tooie_guest_object(weather_patches patches/weather_patches.c)
tooie_guest_object(particle_patches patches/particle_patches.c)
tooie_guest_object(world_placements patches/world_placement_patches.c)
tooie_guest_object(map_water patches/map_water_patches.c)
tooie_guest_object(hud_patches patches/hud_patches.c)
tooie_guest_object(menu_state patches/menu_state.c)
tooie_guest_object(menu_patches patches/menu_patches.c)
tooie_guest_object(sprite_patches patches/sprite_patches.c)
tooie_guest_object(ui_model_patches patches/ui_model_patches.c)
tooie_guest_object(text_patches patches/text_patches.c)
tooie_guest_object(graphics_patches patches/graphics_patches.c)
tooie_guest_object(overlay_patches patches/overlay_patches.c)
tooie_guest_object(model_patches patches/model_patches.c)
tooie_guest_object(demo_render patches/demo_render.c)
tooie_guest_object(model_geometry patches/model_geometry.c)
tooie_guest_object(model_sort patches/model_sort.c)
tooie_guest_object(model_cull_lod patches/model_cull_lod.c)
tooie_guest_object(player_model_patches patches/player_model_patches.c)
tooie_guest_object(shadow_producer patches/shadow_producer.c)
tooie_guest_object(cutscene_patches patches/cutscene_patches.c)
