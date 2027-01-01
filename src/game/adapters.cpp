// Native services that the translated original and the guest patch call: boot ROM transport and IPL3 scatter, core
// publication, the overlay dispatcher and mapping updates, runtime SI/VI/accessory services and the F4 frame sample.
// A stop (rejected_body) marks an operation that cannot be performed, never a game decision.
#include "adapters.h"
#include <array>
#include <chrono>
#include "guest_clock.hpp"
#include <cstdint>
#ifdef BASELINE_TERMINAL_FENCE
#include "runtime_lifecycle.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#ifdef BASELINE_VI_CONTROLLER_CYCLE
#include <atomic>
extern std::atomic_bool exited;
#include <exception>
#include "si_adapter.hpp"
#include "devices.hpp"
#ifdef TOOIE_TEST_OPENING_AUDIO
extern "C" void tooie_opening_point(uint8_t*, unsigned, unsigned, unsigned);
extern "C" void tooie_opening_sweep();
#endif
#include "platform_support.hpp"
#endif
#ifdef BASELINE_CORE1_INIT
#include "ultramodern/ultramodern.hpp"
#endif
#if defined(BASELINE_BOOT_PI) || defined(BASELINE_BOOT_PATCH)
#include "librecomp/game.hpp"
#include "librecomp/addresses.hpp"
#include "librecomp/overlays.hpp"
#endif
#ifdef BASELINE_BOOT_PATCH
#include <algorithm>
#include <vector>
#include <utility>
#include "baseline_boot_patch_bin.h"
#endif
#ifdef BASELINE_CIC_OBSERVER
#include "ipl3_boot_state.hpp"
#endif

namespace {
[[noreturn]] void rejected_body(const char* name) {
    std::fprintf(stderr, "baseline required stop: %s\n", name);
    std::fflush(stderr);
    std::quick_exit(EXIT_FAILURE);
}
}


#include "camera_thunks.hpp"
#if BASELINE_CAMERA_IDENTITY
#if TOOIE_BASELINE_HOST
#include "minimum_host.hpp"
#include "details_sample.hpp"
#include "game/presentation_config.hpp"
#include "minimum_cutscene_thunks.hpp"
#endif
#endif
#if BASELINE_RENDER_BRIDGE && BASELINE_CAMERA_IDENTITY
// Typed import from the guest frame owner: a0 owner key, a1 phase, a2 public snapshot address.
// Copy the value synchronously; no private guest address is looked up. PreBegin records nothing.
extern "C" void tooie_observe_frame_boundary_recomp(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t owner_key = uint32_t(ctx->r4), phase = uint32_t(ctx->r5);
#ifdef BASELINE_PLAYER
    if (const auto frame = baseline::issue_evidence::guest::read_frame(rdram, owner_key, phase, uint32_t(ctx->r6))) {
        baseline::issue_evidence::record(*frame);
#ifdef TOOIE_TEST_OPENING_AUDIO
        if (phase == baseline::issue_evidence::guest::End &&
            (frame->valid & baseline::issue_evidence::FrameRecord::Frame))
            tooie_opening_point(rdram, 0, frame->map, 0);
#endif
        if (phase == baseline::issue_evidence::guest::End)
            baseline::host::details::observe_frame_end(frame->valid, frame->map, frame->control_slot);
    }
#else
    (void)rdram; (void)owner_key; (void)phase;
#endif
}
#endif

#ifdef BASELINE_CIC_OBSERVER
namespace baseline {
// Pre-entry guest-memory service: apply the cartridge IPL3 scatter to RDRAM before the entry point runs.
void apply_boot_scatter(uint8_t* rdram, recomp_context*) {
    (void)tooie::boot::apply_ipl3_scatter(recomp::get_rom(), {rdram, 0x800000});
}
}
#endif

#ifdef BASELINE_BOOT_PI
namespace { bool boot_pi_busy = false; }
// Preworker synchronous original-ROM transport through the supported runtime API.
extern "C" void boot___osPiRawStartDma(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t direction = ctx->r4, offset = ctx->r5, destination = ctx->r6, length = ctx->r7;
    const auto rom = recomp::get_rom();
    const uint32_t segment = destination & 0xE0000000, physical = destination & 0x1FFFFFFF;
    if (direction != 0 || !length || (length & 1) || (offset & 1) || (destination & 7) ||
        (segment != 0x80000000 && segment != 0xA0000000) ||
        uint64_t(offset) + length > rom.size() || uint64_t(physical) + length > 0x800000 || boot_pi_busy)
        rejected_body("boot PI request validation");
    boot_pi_busy = true;
    const gpr canonical = gpr(int32_t(0x80000000 | physical));
    recomp::do_rom_read(rdram, canonical, recomp::rom_base + offset, length);
    boot_pi_busy = false;
    ctx->r2 = 0;
}
extern "C" void boot_osPiGetStatus(uint8_t*, recomp_context* ctx) { ctx->r2 = boot_pi_busy ? 1 : 0; }
#endif

#ifdef BASELINE_CORE1_PUBLICATION
// Raw hook at the original core1 decompression's completion: publish core1's translated functions at their address.
extern "C" void tooie_publish_core1(uint8_t*, recomp_context*) {
    load_overlays(0x01E29B60, static_cast<int32_t>(0x80012030), 0x31350);
}
#endif

#ifdef BASELINE_ROM_PIO_BRIDGE
// ROM-PIO helper behind rom_read_word's native C provider (rom_pio_provider.c); not a hook.
// Preserve original cart OR semantics; the public service synchronously copies four bytes.
extern "C" void baseline_rom_pio_read_word(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t cart = 0xB0000000u | uint32_t(ctx->r4), offset = cart - 0xB0000000u;
    const uint32_t destination = ctx->r5, segment = destination & 0xE0000000u, physical = destination & 0x1FFFFFFFu;
    const auto rom = recomp::get_rom();
    if ((cart & 3) || uint64_t(offset) + 4 > rom.size() || (destination & 3) ||
        (segment != 0x80000000 && segment != 0xA0000000) || uint64_t(physical) + 4 > 0x800000) {
        std::fprintf(stderr, "baseline ROM-PIO rejected cart=%08x destination=%08x bytes=4; no write\n", cart, destination);
        rejected_body("ROM-PIO request validation");
    }
    const gpr canonical = static_cast<gpr>(static_cast<int32_t>(0x80000000u | physical));
    recomp::do_rom_pio(rdram, canonical, recomp::rom_base + offset);
    ctx->r2 = 0;
}
#endif

#ifdef BASELINE_VI_CONTROLLER_CYCLE
namespace baseline {
// thread_create_callback: the runtime calls it once per fresh worker context, before the guest entry; never on
// resume. A fresh context has status 0; give it the first-dispatch status FF01 (interrupt mask on, IE set). A
// context whose status is already nonzero is left unchanged. Nothing else is read or recorded.
void seed_thread_status(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (ctx->status_reg == 0) ctx->status_reg = 0xFF01;
}
}
// Raw hook at the original core2 loader's return: publish core2's translated functions at their address.
extern "C" void tooie_publish_core2(uint8_t*, recomp_context*) {
    load_overlays(0x01E5AEB0, static_cast<int32_t>(0x800815C0), 0xA5170);
}

#endif

// Raw hook in func_80082088: the overlay loader reads one ROM header word through the cartridge address.
extern "C" int32_t baseline_overlay_hardware_word(uint32_t address) {
    const auto rom = recomp::get_rom();
    const uint32_t offset = address - 0xB0000000;
    if (address < 0xB0000040 || (address & 3) || offset > rom.size() || rom.size() - offset < 4)
        rejected_body("overlay hardware address/ROM extent");
    return static_cast<int32_t>((uint32_t(rom[offset]) << 24) | (uint32_t(rom[offset + 1]) << 16) |
        (uint32_t(rom[offset + 2]) << 8) | rom[offset + 3]);
}
// Conditional hook at 800C2B50 (r19 != 0): the original SFX sweep busy-waits on the main thread; give the scheduler one
// 1 ms external-message wait and a running-queue check per sweep step, then the original code continues.
extern "C" void baseline_sfx_sweep_service(uint8_t* rdram, recomp_context*) {
#ifdef TOOIE_TEST_OPENING_AUDIO
    tooie_opening_sweep();
#endif
    tooie_wait_for_game_event(rdram);
}

// The game decides whether to keep waiting. Check at most one external
// event, then let any higher-priority ready thread run before returning.
extern "C" void tooie_wait_for_game_event(uint8_t* rdram) {
#ifdef BASELINE_TERMINAL_FENCE
    tooie::lifecycle::poll();
#endif
    ultramodern::wait_for_external_message_timed(rdram, 1);
    ultramodern::check_running_queue(rdram);
#ifdef BASELINE_TERMINAL_FENCE
    tooie::lifecycle::poll();
#endif
}
// Runtime services the translated original calls by name: SI access/DMA, the VI line and the accessory answer.
#ifdef BASELINE_VI_CONTROLLER_CYCLE
namespace {
// std::exception from a provider (rejected transfer, access-queue failure, or completion failure after the transfer
// committed) is a required stop; nothing is rolled back. Other exception types propagate unchanged.
void si_call(uint8_t* rdram, recomp_context* ctx, void (*provider)(uint8_t*, recomp_context*)) {
    try { provider(rdram, ctx); }
    catch (const std::exception& error) {
        std::fprintf(stderr, "baseline resource-SI-provider threw: %s\n", error.what());
        std::fflush(stderr);
        rejected_body("resource SI provider failure");
    }
}
}
extern "C" void __osSiGetAccess_recomp(uint8_t* rdram, recomp_context* ctx) { si_call(rdram, ctx, tooie_si_get_access); }
extern "C" void __osSiRawStartDma_recomp(uint8_t* rdram, recomp_context* ctx) { si_call(rdram, ctx, tooie_si_raw_start_dma); }
extern "C" void __osSiRelAccess_recomp(uint8_t* rdram, recomp_context* ctx) { si_call(rdram, ctx, tooie_si_rel_access); }
#endif
// osViGetCurrentLine: the VI's current half-line, derived from VI timing (no scanout is modeled). The selected guest
// clock schedules one retrace per 1/60 s of guest time from its epoch (tooie::guest_clock::wait_vi, continuous across
// rate changes); the half-line is the position within the current retrace period times the active mode's V_SYNC
// half-lines, read under the VI owner's lock. Before the game sets a mode, the NTSC count (525) applies.
// tooie_wait_one_frame spins on it to align with the next retrace.
namespace {
// Half-line at guest time ns (>= 0): the position within the 1/60 s retrace, in 1/(60e9) s, scaled to lines. The
// one-second remainder comes first, so no step overflows for any 64-bit elapsed time.
constexpr uint32_t vi_half_line(int64_t ns, uint32_t lines) {
    return uint32_t(((ns % 1000000000) * 60 % 1000000000) * int64_t(lines) / 1000000000);
}
static_assert(vi_half_line(0, 525) == 0 && vi_half_line(1000000000 / 120, 525) == 262 &&
              vi_half_line(1000000000 / 60 - 1, 525) == 524 && vi_half_line(1000000000 / 60 + 1, 525) == 0 &&
              vi_half_line(INT64_MAX, 525) < 525, "VI half-line arithmetic");
}
extern "C" void osViGetCurrentLine_recomp(uint8_t*, recomp_context* ctx) {
    const int64_t ns = std::chrono::duration_cast<std::chrono::nanoseconds>(tooie::guest_clock::elapsed()).count();
    uint32_t lines = tooie::guest_clock::vi_half_lines() & 0x3FF;
    if (lines == 0) lines = 525;
    ctx->r2 = int32_t(vi_half_line(ns, lines));
}
#ifdef BASELINE_VI_CONTROLLER_CYCLE
// Accessory answer per requested channel (a2).
// Channel 0 is the backend's port-0 Controller + RumblePak (devices.cpp keyboard_device); every other channel takes
// the runtime's answer.
extern "C" void osPfsInit_recomp(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t channel = uint32_t(ctx->r6);
    if (channel == 0) ctx->r2 = 11; // PFS_ERR_DEVICE: virtual port-0 RumblePak.
    else osPfsInitPak_recomp(rdram, ctx);
}
#endif
