// Execute the selected composition's compiled func_80015D14, the sole projection
// owner (patches/game/native_aspect_projection.c), against the real native
// settings provider and the selected linked boot.bin (the embedded product image),
// whose binary64 literals the owner loads at the render_bridge.ld origin. The outer
// route's startup-latched native transport contract is checked before and after the guest owner cases.
#include "recomp.h"
#include "widescreen.hpp"
#include "boot_hooks.h"
#include "baseline_boot_patch_bin.h"

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

#include ASPECT_FIXTURE_INCLUDE

namespace {
using tooie::widescreen::NativeAspect;
constexpr uint32_t patch_address = 0x80801000; // patches/camera/render_bridge.ld MEMORY patch ORIGIN
constexpr uint32_t input_address = 0x80010000, stack_address = 0x80070000;
constexpr uint32_t wide_address = 0x800799B8, game_scale_address = 0x80041710;
constexpr uint32_t sentinel_bits = 0x7FC0DEADu;
// Sensitivity control only (--swap-21-32-expectation): exchanges the independent
// 21:9 and 32:9 expectations so the actual guest branch association must be detected.
bool swap_21_32 = false;

struct Case {
    int16_t signed_at_8, signed_at_A, game_wide;
    float game_scale;
};

gpr guest(uint32_t address) { return static_cast<gpr>(static_cast<int32_t>(address)); }
void require(bool condition, const char* what) {
    if (!condition) throw std::runtime_error(what);
}
bool same_bits(float a, float b) { return std::bit_cast<uint32_t>(a) == std::bit_cast<uint32_t>(b); }

// Independent reconstruction: the original f32 signed ratio and f32 game-wide
// scale, then the accepted host expression (double(n) / d) / (16.0 / 9.0)
// applied once and cast to f32. 16:9 stays neutral; a live original 4:3 flag
// and an inactive or disabled host profile return the original value.
float expected(const Case& c, bool active, bool host_enabled, NativeAspect aspect) {
    float original = float(c.signed_at_8) / float(c.signed_at_A);
    if (c.game_wide == 0) return original;
    original = original * c.game_scale;
    if (!active || !host_enabled) return original;
    int n = 16, d = 9;
    switch (aspect) {
        case NativeAspect::Ratio21x9: n = swap_21_32 ? 32 : 21; d = 9; break;
        case NativeAspect::Ratio32x9: n = swap_21_32 ? 21 : 32; d = 9; break;
        case NativeAspect::Ratio43x18: n = 43; d = 18; break;
        default: return original;
    }
    const double scale = (double(n) / d) / (16.0 / 9.0);
    return float(double(original) * scale);
}

// One real o32 call of the compiled guest owner; returns its f0 result.
float run(uint8_t* rdram, const Case& c) {
    MEM_H(8, guest(input_address)) = c.signed_at_8;
    MEM_H(10, guest(input_address)) = c.signed_at_A;
    MEM_H(0, guest(wide_address)) = c.game_wide;
    MEM_W(0, guest(game_scale_address)) = std::bit_cast<int32_t>(c.game_scale);
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.mips3_float_mode = 0;
    ctx.r4 = guest(input_address);
    ctx.r29 = guest(stack_address);
    ctx.r31 = guest(0x80000400);
    ctx.f0.u32l = sentinel_bits;
    func_80015D14(rdram, &ctx);
    require(ctx.r29 == guest(stack_address), "guest owner restored its o32 stack");
    require(ctx.f0.u32l != sentinel_bits, "guest owner returned an f0 result");
    return ctx.f0.fl;
}

float check(uint8_t* rdram, const Case& c, bool active, bool host_enabled, NativeAspect aspect,
            const char* what) {
    const float actual = run(rdram, c);
    const float want = expected(c, active, host_enabled, aspect);
    if (!same_bits(actual, want)) {
        std::cerr << what << ": guest " << actual << " expected " << want << '\n';
        throw std::runtime_error(what);
    }
    return actual;
}

bool near(double actual, double expected) {
    return std::fabs(actual - expected) < 0.0001f;
}

// Canonical v0-only settings transport: both readers agree, and the provider writes only
// the sign-extended word into r2 (the rest of the context is unchanged).
void transport(uint32_t word) {
    require(tooie::widescreen::latched_settings_word() == word, "native settings word");
    require(tooie_widescreen_latched_settings_word() == word, "exported settings word");
    recomp_context ctx{};
    ctx.r2 = 0x123456789abcdef0ULL;
    ctx.r4 = 0xfedcba9876543210ULL;
    ctx.f2.u64 = 0x87654321abcdef01ULL;
    recomp_context expected;
    std::memcpy(&expected, &ctx, sizeof(ctx));
    expected.r2 = static_cast<gpr>(static_cast<int32_t>(word));
    tooie_get_latched_widescreen_settings(nullptr, &ctx);
    require(std::memcmp(&ctx, &expected, sizeof(ctx)) == 0, "provider writes v0 only");
}

// The startup-latched native preference contract (outer route), independent of the guest owner.
void transport_contract() {
    tooie::widescreen::configure_profile(true);
    tooie::widescreen::configure_native_aspect(NativeAspect::Ratio16x9);
    tooie::widescreen::latch_for_game_start();
    require(near(tooie::widescreen::latched_aspect_ratio(), 16.0 / 9.0), "latched 16:9 ratio");
    require(tooie::widescreen::latched_settings_word() == 3, "latched 16:9 word");

    tooie::widescreen::configure_native_aspect(NativeAspect::Ratio21x9);
    require(tooie::widescreen::configured_native_aspect() == NativeAspect::Ratio21x9, "configured 21:9");
    require(tooie::widescreen::latched_native_aspect() == NativeAspect::Ratio16x9, "UI change waits for latch");
    require(tooie::widescreen::latched_settings_word() == 3, "UI change keeps the session word");
    tooie::widescreen::latch_for_game_start();
    require(near(tooie::widescreen::latched_aspect_ratio(), 21.0 / 9.0), "latched 21:9 ratio");
    require(tooie::widescreen::latched_settings_word() == 7, "latched 21:9 word");

    tooie::widescreen::configure_native_aspect(NativeAspect::Ratio32x9);
    tooie::widescreen::latch_for_game_start();
    require(near(tooie::widescreen::latched_aspect_ratio(), 32.0 / 9.0), "latched 32:9 ratio");
    require(tooie::widescreen::latched_settings_word() == 11, "latched 32:9 word");

    tooie::widescreen::configure_native_aspect(NativeAspect::Ratio43x18);
    tooie::widescreen::latch_for_game_start();
    require(near(tooie::widescreen::latched_aspect_ratio(), 43.0 / 18.0), "latched 43:18 ratio");
    require(tooie::widescreen::latched_settings_word() == 15, "latched 43:18 word");

    tooie::widescreen::configure_profile(false);
    tooie::widescreen::latch_for_game_start();
    require(tooie::widescreen::latched_settings_word() == 13, "disabled profile word");
    tooie::widescreen::configure_native_aspect(static_cast<NativeAspect>(99));
    require(tooie::widescreen::configured_native_aspect() == NativeAspect::Ratio16x9, "invalid aspect clamps");
    require(tooie::widescreen::latched_native_aspect() == NativeAspect::Ratio43x18, "invalid aspect waits for latch");
    tooie::widescreen::latch_for_game_start();
    require(tooie::widescreen::latched_settings_word() == 1, "invalid aspect latched as 16:9");
    for (uint32_t enabled = 0; enabled < 2; ++enabled) {
        for (uint32_t aspect = 0; aspect < 4; ++aspect) {
            tooie::widescreen::configure_profile(enabled != 0);
            tooie::widescreen::configure_native_aspect(static_cast<NativeAspect>(aspect));
            const auto previous = tooie::widescreen::latched_settings_word();
            transport(previous); // UI changes do not change the running session.
            tooie::widescreen::latch_for_game_start();
            transport(1U | (enabled << 1) | (aspect << 2));
        }
    }
}

void latch_profile(bool enabled, NativeAspect aspect) {
    tooie::widescreen::configure_profile(enabled);
    tooie::widescreen::configure_native_aspect(aspect);
    tooie::widescreen::latch_for_game_start();
}
}

int main(int argc, char** argv) {
    swap_21_32 = argc == 2 && std::string_view(argv[1]) == "--swap-21-32-expectation";
    if (argc != 1 && !swap_21_32) {
        std::cerr << "usage: widescreen_aspect [--swap-21-32-expectation]\n";
        return 2;
    }
    try {
        std::vector<uint8_t> storage(16U * 1024U * 1024U);
        auto* rdram = storage.data();
        require(baseline_boot_patch_bin_size > 0 &&
                baseline_boot_patch_bin_size <= storage.size() - (patch_address & 0x7fffffffU),
                "selected patch image bounds");
        // The receipt's measured G07 binary64 pool lies inside the loaded selected image.
        require(TOOIE_G07_LITERALS % 8 == 0 && TOOIE_G07_LITERAL_BYTES > 0 && TOOIE_G07_LITERAL_BYTES % 8 == 0 &&
                TOOIE_G07_LITERALS >= patch_address &&
                TOOIE_G07_LITERALS + std::size_t(TOOIE_G07_LITERAL_BYTES) <= patch_address + baseline_boot_patch_bin_size,
                "selected G07 literal pool inside the loaded image");
        for (std::size_t i = 0; i < baseline_boot_patch_bin_size; ++i)
            MEM_B(i, guest(patch_address)) = baseline_boot_patch_bin[i];
        transport(0); // Inactive until the first game-start latch.

        // Original 4:3 fields the game widens to 16:9; the live 4:3 flag; signed
        // fields with a nonunit original scale.
        const Case game_wide{320, 240, 1, 4.0f / 3.0f};
        const Case game_narrow{320, 240, 0, 4.0f / 3.0f};
        const Case signed_fields{-200, 300, 1, 1.5f};

        // Inactive before the first game-start latch: no extension even when configured.
        tooie::widescreen::configure_profile(true);
        tooie::widescreen::configure_native_aspect(NativeAspect::Ratio21x9);
        check(rdram, game_wide, false, true, NativeAspect::Ratio21x9, "inactive before first latch");

        latch_profile(true, NativeAspect::Ratio16x9);
        const float neutral = check(rdram, game_wide, true, true, NativeAspect::Ratio16x9, "neutral 16:9");
        require(std::fabs(neutral - 16.0f / 9.0f) < 0.0001f, "neutral 16:9 keeps the game's own scale");

        latch_profile(true, NativeAspect::Ratio21x9);
        const float wide21 = check(rdram, game_wide, true, true, NativeAspect::Ratio21x9, "21:9");
        require(std::fabs(wide21 - 21.0f / 9.0f) < 0.0001f, "21:9 widens to 21/9, not 21/16");
        // The live original flag keeps a scripted 4:3 projection authoritative.
        const float narrow = check(rdram, game_narrow, true, true, NativeAspect::Ratio21x9,
                                   "original live 4:3 refuses widening");
        require(same_bits(narrow, 4.0f / 3.0f), "original live 4:3 is the unscaled ratio");
        const float signed_wide = check(rdram, signed_fields, true, true, NativeAspect::Ratio21x9,
                                        "signed fields and nonunit original scale");
        require(signed_wide < 0.0f, "signed guest ratio");

        latch_profile(true, NativeAspect::Ratio32x9);
        const float wide32 = check(rdram, game_wide, true, true, NativeAspect::Ratio32x9, "32:9");
        require(std::fabs(wide32 - 32.0f / 9.0f) < 0.0001f, "32:9 widens to 32/9");

        latch_profile(true, NativeAspect::Ratio43x18);
        const float wide43 = check(rdram, game_wide, true, true, NativeAspect::Ratio43x18, "43:18");
        require(std::fabs(wide43 - 43.0f / 18.0f) < 0.0001f, "43:18 widens to 43/18");

        // A disabled host profile refuses extension; the game's own scale remains.
        latch_profile(false, NativeAspect::Ratio21x9);
        const float disabled = check(rdram, game_wide, true, false, NativeAspect::Ratio21x9,
                                     "disabled host profile refuses extension");
        require(same_bits(disabled, neutral), "disabled host profile keeps the original game value");
        transport_contract();
    } catch (const std::exception& error) {
        // Sensitivity control: the first wrong-branch expectation must be the one that fails.
        if (swap_21_32 && std::string_view(error.what()) == "21:9") return 0;
        std::cerr << "widescreen_aspect: " << error.what() << '\n';
        return 1;
    }
    if (swap_21_32) {
        std::cerr << "widescreen_aspect: swapped 21:9/32:9 expectation was not detected\n";
        return 1;
    }
    return 0;
}
