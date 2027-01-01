#pragma once
#include "recomp.h"

// Authored ignored functions are omitted from generated funcs.h. These exact
// guest ABI declarations type-check their emitted calls and selected providers.
#ifdef __cplusplus
extern "C" {
#endif
// The fixed guest composition selection (no generated header: the raw corpus force-includes this file).
#include "guest_selection.h"
#if BASELINE_RENDER_BRIDGE
#if BASELINE_CAMERA_IDENTITY
#if TOOIE_BASELINE_HOST
void tooie_baseline_widescreen_frame(uint8_t*,recomp_context*);
void func_800991B0(uint8_t*,recomp_context*);
void func_80804848_bsfirstp(uint8_t*,recomp_context*);
void func_80808E78_bsfirstp(uint8_t*,recomp_context*);
void func_808099B4_bsfirstp(uint8_t*,recomp_context*);
void func_808069FC_bsfirstp(uint8_t*,recomp_context*);
void func_80806928_bsfirstp(uint8_t*,recomp_context*);
#endif
// O22: whole guest replay owners (patches/demo_timing.c). The demo-timing camera raw omits both originals.
void func_800151BC(uint8_t*, recomp_context*);
void func_8001608C(uint8_t*, recomp_context*);

#endif
void func_800EBED4(uint8_t*, recomp_context*);
void func_800DCF48(uint8_t*, recomp_context*);
void func_80101808(uint8_t*, recomp_context*);
void func_800DE448(uint8_t*, recomp_context*);
#if BASELINE_RENDER_SILO
void func_800DD998(uint8_t*, recomp_context*);
void func_8008B10C(uint8_t*, recomp_context*);
void anctrl_setSmoothTransition(uint8_t*, recomp_context*);
#endif
#endif
void boot_osInitialize(uint8_t*, recomp_context*);
void tooie_core1_osInitialize(uint8_t*, recomp_context*);
void heap_realloc(uint8_t*, recomp_context*);
void func_80800380_chhoneycarrier(uint8_t*, recomp_context*);
void func_808000DC_bsbtrot(uint8_t*, recomp_context*);
#if BASELINE_TROT_TOGGLE
void bs_setState(uint8_t*, recomp_context*);
void bainput_update(uint8_t*, recomp_context*);
void func_80800710_bsbtrot(uint8_t*, recomp_context*);
void func_800F86D8(uint8_t*, recomp_context*);
void tooie_trot_toggle_retire(uint8_t*, recomp_context*);
void tooie_trot_toggle_move(uint8_t*, recomp_context*);
#endif
void boot___osPiRawStartDma(uint8_t*, recomp_context*);
void boot_osPiGetStatus(uint8_t*, recomp_context*);
// Raw hooks at the original core1/core2 loader completions: publish the loaded code's translated functions.
void tooie_publish_core1(uint8_t*, recomp_context*);
void tooie_publish_core2(uint8_t*, recomp_context*);
void rom_read_word(uint8_t*, recomp_context*);
void baseline_rom_pio_read_word(uint8_t*, recomp_context*);
void osDpGetStatus_recomp(uint8_t*, recomp_context*);
int32_t baseline_overlay_hardware_word(uint32_t);
void baseline_sfx_sweep_service(uint8_t*, recomp_context*);
void tooie_wait_for_game_event(uint8_t*);
// Overlay mapping imports of the guest owners in patches/overlay_patches.c, defined with the recomp_syscall_handler
// provider. move_complete: a0 old header, a1 old text, a2 new header. unload_prefree: a0 header. o32 words, no return.
void tooie_overlay_move_complete_recomp(uint8_t*, recomp_context*);
void tooie_overlay_unload_prefree_recomp(uint8_t*, recomp_context*);
// Runtime services the translated original calls by name (src/game/adapters.cpp).
void __osSiGetAccess_recomp(uint8_t*, recomp_context*);
void __osSiRawStartDma_recomp(uint8_t*, recomp_context*);
void __osSiRelAccess_recomp(uint8_t*, recomp_context*);
void osViGetCurrentLine_recomp(uint8_t*, recomp_context*);
void osPfsInit_recomp(uint8_t*, recomp_context*);
void osPfsInitPak_recomp(uint8_t*, recomp_context*);
// recomp.h itself declares the syscall ABI with its third instruction-VRAM argument.
#ifdef __cplusplus
}
#ifdef BASELINE_VI_CONTROLLER_CYCLE
namespace baseline { void seed_thread_status(uint8_t*, recomp_context*); }
#endif
#ifdef BASELINE_BOOT_PATCH
#include "librecomp/sections.h"
namespace baseline { void register_boot_patch(SectionTableEntry*, size_t); }
#endif
#ifdef BASELINE_IMPORT_recomp_syscall_handler
#include <span>
namespace baseline { void register_overlay_metadata(std::span<SectionTableEntry>, std::span<const int>, size_t); }
namespace baseline { void publish_overlay_metadata(std::span<SectionTableEntry>, std::span<const int>); }
#endif
#ifdef BASELINE_CIC_OBSERVER
namespace baseline { void apply_boot_scatter(uint8_t*, recomp_context*); }
#endif
#endif
