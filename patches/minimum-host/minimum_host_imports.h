#pragma once
// Declarations only. Most are native absolute imports (0x8F00xxxx) called from generated boot.c and guest patch code;
// the import ledger owns their addresses. rom_read_word below is not an absolute import: it is the existing ordinary
// native ROM-PIO provider (adapters.cpp, BASELINE_ROM_PIO_BRIDGE) restored at its original reference identity.
#include "recomp.h"
#ifdef __cplusplus
extern "C" {
#endif
// Generated event calls use the runtime's base event index, not a guest absolute address.
void recomp_trigger_event(uint8_t*, recomp_context*, uint32_t);
void tooie_get_latched_widescreen_settings(uint8_t*,recomp_context*);
void tooie_baseline_presentation_settings(uint8_t*,recomp_context*);
void tooie_baseline_presentation_publish(uint8_t*,recomp_context*);
void tooie_baseline_quiet_talon_trot(uint8_t*,recomp_context*);
void tooie_baseline_trot_toggle(uint8_t*,recomp_context*);
void tooie_baseline_music_volume(uint8_t*,recomp_context*);
void tooie_baseline_first_person_aim(uint8_t*,recomp_context*);
void tooie_read_camera_stick(uint8_t*,recomp_context*);
void tooie_details_requested(uint8_t*,recomp_context*);
void tooie_details_publish(uint8_t*,recomp_context*);
void tooie_bridge_required_stop(uint8_t*,recomp_context*);
// Frame operation: existing runtime OSEx service and synchronous read-only public frame report.
// The native ABI remains (rdram, ctx); guest arguments are a0 owner key, a1 phase, a2 snapshot pointer.
void osExQueueDisplaylistEvent_recomp(uint8_t*,recomp_context*);
void tooie_observe_frame_boundary_recomp(uint8_t*,recomp_context*);  // a0 owner key, a1 phase 0/1/2, a2 TooieFrameReport*
// Overlay mapping imports: providers live in adapters.cpp; address binding belongs to the import ledger.
void tooie_overlay_move_complete_recomp(uint8_t*,recomp_context*);  // a0 old header, a1 old text, a2 new header
void tooie_overlay_unload_prefree_recomp(uint8_t*,recomp_context*); // a0 header
// O22: existing runtime (rdram, ctx) adapters that the generated whole func_800151BC reaches through the BaselineBootPatch
// osDpGetStatus/osYieldThread aliases; neither generated funcs.h declares them once the camera raw omits the original.
void osDpGetStatus_recomp(uint8_t*,recomp_context*);
void osYieldThread_recomp(uint8_t*,recomp_context*);
// G21 ovl_load: ordinary reference call of the existing native ROM-PIO provider, declared as in adapters.h. No 0x8F
// slot, no SHN_ABS binding and no guest or generated provider.
void rom_read_word(uint8_t*,recomp_context*);
#ifdef __cplusplus
}
#endif
