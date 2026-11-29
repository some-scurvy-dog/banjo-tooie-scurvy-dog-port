#pragma once
#include "recomp.h"
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
void tooie_boot_hook(uint8_t* rdram, recomp_context* ctx, unsigned stage);
bool tooie_thread_hooks_active(void);
void tooie_thread_hook(uint8_t* rdram, recomp_context* ctx, unsigned stage);
bool tooie_main_hooks_active(void);
void tooie_main_hook(uint8_t* rdram, recomp_context* ctx, unsigned stage);
void tooie_continuous_poll(uint8_t* rdram, recomp_context* ctx, uint32_t pc);
void tooie_sfx_sweep_service(uint8_t* rdram, recomp_context* ctx);
void tooie_pause_snapshot_capture(void);
void tooie_guest_update_observed(int wait_bypassed);
void tooie_game_delta_observed(uint32_t bits);
void tooie_replay_timing_begin_record(void);
void tooie_replay_timing_record_divisor(uint32_t divisor, int record_available);
uint32_t tooie_replay_timing_scheduler_divisor(uint32_t original, int first_query);
uint32_t tooie_widescreen_latched_settings_word(void);
void tooie_get_latched_widescreen_settings(uint8_t*, recomp_context*);
void tooie_get_latched_actor_distance(uint8_t*, recomp_context*);
void tooie_observe_graphics(const uint8_t* rdram, const recomp_context* ctx, uint32_t site);
void tooie_observe_title(const uint8_t* rdram, const recomp_context* ctx, uint32_t site);
void tooie_observe_map_actor_list(const uint8_t* rdram, const recomp_context* ctx, uint32_t site);
void tooie_observe_menu(const uint8_t* rdram, const recomp_context* ctx, uint32_t site);
void tooie_core2_hook(uint8_t* rdram, recomp_context* ctx, unsigned stage);
void heap_realloc(uint8_t* rdram, recomp_context* ctx);
void boot_osInitialize(uint8_t* rdram, recomp_context* ctx);
void tooie_core1_osInitialize(uint8_t* rdram, recomp_context* ctx);
/* Values-only: the latest low32 word requested by the named boot___osSetFpcCsr
   helper, recorded immediately after its actual set_cop1_cs write. */
void tooie_boot_fcsr_request_observed(uint32_t requested);
void func_8001A324(uint8_t* rdram, recomp_context* ctx);
void func_8001A3A0(uint8_t* rdram, recomp_context* ctx);
void func_800A7840(uint8_t* rdram, recomp_context* ctx);
void func_800EBED4(uint8_t* rdram, recomp_context* ctx);
void func_8010A79C(uint8_t* rdram, recomp_context* ctx);
void func_800E42F0(uint8_t* rdram, recomp_context* ctx);
/* Raw HUD queries: each returns one latched o32 word in v0. */
#ifdef __cplusplus
void tooie_get_hud_counter_layout(uint8_t*, recomp_context*) noexcept;
void tooie_get_hud_proportions(uint8_t*, recomp_context*) noexcept;
#else
void tooie_get_hud_counter_layout(uint8_t*, recomp_context*);
void tooie_get_hud_proportions(uint8_t*, recomp_context*);
#endif
void tooie_get_hud_widescreen_enabled(uint8_t*, recomp_context*);
void tooie_get_hud_aspect_bits(uint8_t*, recomp_context*);
/* Ordinary music settings transports: each writes one acquire-sampled o32 word in v0 (music_volume.hpp). */
#ifdef __cplusplus
void tooie_get_music_volume_percent(uint8_t*, recomp_context*) noexcept;
void tooie_get_music_volume_generation(uint8_t*, recomp_context*) noexcept;
#else
void tooie_get_music_volume_percent(uint8_t*, recomp_context*);
void tooie_get_music_volume_generation(uint8_t*, recomp_context*);
#endif
/* Ordinary camera value transports: each writes one o32 word in v0 (camera_analog.hpp). */
void tooie_camera_get_analog_enabled(uint8_t*, recomp_context*);
void tooie_camera_get_game_input_disabled(uint8_t*, recomp_context*);
void tooie_camera_get_right_x_bits(uint8_t*, recomp_context*);
void tooie_camera_get_horizontal_inverted(uint8_t*, recomp_context*);
/* Ordinary cutscene host-mirror transports (game_features.cpp), called only by the guest-owned whole
   func_80800018_glcutDll (patches/game/ordinary_cutscene.c, slots 0x8F000090..0x8F0000A4): each reads no guest
   memory, calls no guest code, has no command switch and writes at most one o32 word in v0. */
void tooie_cutscene_mirror_enter(uint8_t*, recomp_context*);
void tooie_cutscene_mirror_exit(uint8_t*, recomp_context*);
void tooie_cutscene_request_skip(uint8_t*, recomp_context*);
void tooie_cutscene_get_pillarbox_available(uint8_t*, recomp_context*);
void tooie_cutscene_get_active(uint8_t*, recomp_context*);
void tooie_cutscene_get_latched_aspect(uint8_t*, recomp_context*);
/* Ordinary cheats/progression guest operations (patches/game/ordinary_cheats.c, ordinary_progression.c):
   patch-image definitions with no original provider, called only by the native tooie_cheats_tick through its
   context-restoring adapter while it holds the cheat execution mutex. v0 is the ordinary_features.h outcome. */
void tooie_ordinary_cheats_operate(uint8_t*, recomp_context*);
void tooie_ordinary_progression_operate(uint8_t*, recomp_context*);
/* Ordinary guest session reader (patches/game/ordinary_session.c, O15): a patch-only definition with no original
   provider, called only through src/ordinary_session.hpp by the cheats tick, the Save Progress pause tick and the
   model draw end. It reads original data, calls nothing and returns the ordinary_features.h session answer in v0. */
void tooie_ordinary_session_operate(uint8_t*, recomp_context*);
/* Ordinary guest Practice operation (patches/game/ordinary_practice.c, O15c): a patch-only definition with no
   original provider, called only through src/ordinary_practice.hpp by the Practice Travel and form ticks. It
   calls its declared original callees (which may unwind), makes one declared store and returns the
   ordinary_features.h practice answer in v0. */
void tooie_ordinary_practice_operate(uint8_t*, recomp_context*);
/* Ordinary cheats/progression native transports (game_features.cpp): each reads only its o32 argument registers,
   reads no guest memory, calls no guest code and writes at most one o32 word in v0. */
void tooie_cheats_publish_status(uint8_t*, recomp_context*);
void tooie_progression_publish(uint8_t*, recomp_context*);
void tooie_progression_get_boss_environment(uint8_t*, recomp_context*);
void tooie_progression_egg_callsite_push(uint8_t*, recomp_context*);
void tooie_progression_egg_callsite_pop(uint8_t*, recomp_context*);
void tooie_get_construction_model_policy(uint8_t* rdram, recomp_context* ctx);
void tooie_rom_read_word(uint8_t* rdram, recomp_context* ctx);
int32_t tooie_overlay_hardware_word(uint32_t address);
void tooie_overlay_after_relocate(uint8_t*,uint32_t header,int32_t delta);
void tooie_overlay_before_free(uint8_t*,uint32_t header);
void tooie_validate_overlay(uint8_t*,uint32_t header,int32_t delta);
void tooie_overlay_callsite_push(uint32_t original_jal_pc);
void tooie_overlay_callsite_pop(void);
void tooie_get_scene_tuple32(uint8_t*, recomp_context*);
void tooie_get_submitted_render_tuple(uint8_t*, recomp_context*);
void tooie_wrapper_attachment_begin(uint8_t*, recomp_context*);
void tooie_wrapper_attachment_end(uint8_t*, recomp_context*);
void tooie_wrapper_source_span_begin(uint8_t*, recomp_context*);
void tooie_wrapper_source_span_end(uint8_t*, recomp_context*);
#ifdef __cplusplus
}
namespace tooie {
void prepare_core1_diagnostic(uint8_t* rdram, bool idle=false, bool main=false);
void prepare_core1_continuous(uint8_t* rdram);
void restore_core1_boundary();
bool core1_boundary_reached();
void boot_procedure_entry(uint8_t* rdram, recomp_context* ctx);
}
#endif
