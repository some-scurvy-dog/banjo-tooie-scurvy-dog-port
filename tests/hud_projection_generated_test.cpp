// Execute the extracted compiled E42F0 owner against original guOrtho/guMtxIdent
// doubles and the actual native preference/widescreen query providers.
#include "recomp.h"
#include "hud_layout.hpp"
#include "widescreen.hpp"
#include "heap_patch_bin.h"
#ifdef HUD_LIFTED_FIXTURE
#include "persistent_state_hooks.h"
#include "persistent_state_continuation.hpp"
#endif
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

extern "C" void guOrtho(uint8_t*, recomp_context*);
extern "C" void guMtxIdent(uint8_t*, recomp_context*);
extern "C" void tooie_get_hud_proportions(uint8_t*, recomp_context*) noexcept;
extern "C" void tooie_get_hud_widescreen_enabled(uint8_t*, recomp_context*);
extern "C" void tooie_get_hud_aspect_bits(uint8_t*, recomp_context*);
#include HUD_FIXTURE_INCLUDE

namespace {
constexpr uint32_t context_address = 0x80010000, gfx_address = 0x80020000;
constexpr uint32_t matrix_address = 0x80030000, stack_address = 0x80070000;
constexpr uint32_t wide_address = 0x800799B8, publication = 0x8012D554;
unsigned ortho_calls, identity_calls;
std::array<float, 7> observed_args;
uint32_t observed_ortho, observed_identity;
using Packed = std::array<uint32_t, 16>;
gpr guest(uint32_t address) { return S32(address); }
uint32_t word(uint8_t* rdram, uint32_t address) { return uint32_t(MEM_W(0, guest(address))); }
void put(uint8_t* rdram, uint32_t address, uint32_t value) { MEM_W(0, guest(address)) = value; }
float floating(gpr value) { return std::bit_cast<float>(uint32_t(value)); }
void require(bool yes, const char* message) { if (!yes) throw std::runtime_error(message); }

// guMtxF2L's pair packing, independent of the replacement or host service.
Packed pack(const std::array<float, 16>& values) {
    Packed result{};
    for (unsigned pair = 0; pair < 8; ++pair) {
        const auto a = uint32_t(int32_t(values[pair * 2] * 65536.0f));
        const auto b = uint32_t(int32_t(values[pair * 2 + 1] * 65536.0f));
        result[pair] = (a & 0xffff0000U) | (b >> 16);
        result[pair + 8] = (a << 16) | (b & 0xffffU);
    }
    return result;
}
void write_packed(uint8_t* rdram, uint32_t address, const Packed& matrix) {
    for (unsigned i = 0; i < matrix.size(); ++i) put(rdram, address + i * 4, matrix[i]);
}
Packed read_packed(uint8_t* rdram, uint32_t address) {
    Packed matrix{};
    for (unsigned i = 0; i < matrix.size(); ++i) matrix[i] = word(rdram, address + i * 4);
    return matrix;
}
Packed identity() {
    return {0x00010000, 0, 1, 0, 0, 0x00010000, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0};
}
using tooie::widescreen::NativeAspect;
// The production enum domain. A synthetic 4:3 profile is not representable;
// Original 4:3 is the live guest flag. Exact float(810 * aspect / (16/9)).
struct AspectCase {
    NativeAspect aspect;
    float half_width;
};
constexpr std::array<AspectCase, 4> aspect_cases{{
    {NativeAspect::Ratio16x9, 810.0f}, {NativeAspect::Ratio21x9, 1063.125f},
    {NativeAspect::Ratio32x9, 1620.0f}, {NativeAspect::Ratio43x18, 1088.4375f}}};
// Original bounds: the native-width extent only for a latched widescreen,
// Original-proportion draw with the live flag set; otherwise 810 or 608.
float expected_half_width(const AspectCase& aspect, bool host_wide, bool original,
                          bool live_wide, bool use_wide) {
    if (host_wide && original && live_wide) {
        return aspect.half_width;
    }
    return use_wide && live_wide ? 810.0f : 608.0f;
}
Packed old_projection(float width) {
    // Independent symmetric-ortho packed oracle: exact original constants.
    Packed result{};
    const auto x = uint32_t(int32_t((2.0f / (width + width)) * 65536.0f));
    const auto y = uint32_t(int32_t((2.0f / 912.0f) * 65536.0f));
    const auto z = uint32_t(int32_t((-2.0f / 100.0f) * 65536.0f));
    result[0] = x & 0xffff0000U; result[8] = x << 16;
    result[2] = y >> 16; result[10] = y & 0xffffU;
    result[5] = z & 0xffff0000U; result[13] = z << 16;
    result[7] = 1;
    return result;
}
}

extern "C" void guOrtho(uint8_t* rdram, recomp_context* ctx) {
    ++ortho_calls; observed_ortho = uint32_t(ctx->r4);
    observed_args = {floating(ctx->r5), floating(ctx->r6), floating(ctx->r7),
        floating(MEM_W(0x10, ctx->r29)), floating(MEM_W(0x14, ctx->r29)),
        floating(MEM_W(0x18, ctx->r29)), floating(MEM_W(0x1c, ctx->r29))};
    const auto [left, right, bottom, top, near_value, far_value, scale] = observed_args;
    std::array<float, 16> matrix{};
    matrix[0] = 2.0f / (right - left); matrix[5] = 2.0f / (top - bottom);
    matrix[10] = -2.0f / (far_value - near_value);
    matrix[12] = -(right + left) / (right - left);
    matrix[13] = -(top + bottom) / (top - bottom);
    matrix[14] = -(far_value + near_value) / (far_value - near_value); matrix[15] = 1;
    for (auto& value : matrix) value *= scale;
    write_packed(rdram, observed_ortho, pack(matrix));
    // Ordinary o32 callers cannot depend on these volatile registers.
    ctx->r2 = 0x22222222; ctx->r4 = 0x44444444; ctx->r5 = 0x55555555;
    ctx->r6 = 0x66666666; ctx->r7 = 0x77777777;
}
extern "C" void guMtxIdent(uint8_t* rdram, recomp_context* ctx) {
    ++identity_calls; observed_identity = uint32_t(ctx->r4);
    require(word(rdram, publication) == matrix_address, "D554 published before identity");
    write_packed(rdram, observed_identity, identity());
    ctx->r2 = 0x22222222; ctx->r4 = 0x44444444; ctx->r5 = 0x55555555;
    ctx->r6 = 0x66666666; ctx->r7 = 0x77777777;
}
int main() {
    try {
        std::vector<uint8_t> storage(16U * 1024U * 1024U);
        auto* rdram = storage.data(); unsigned cases = 0;
        constexpr uint32_t patch_address = 0x80801000;
        require(tooie_heap_patch_bin_size > 0 &&
                tooie_heap_patch_bin_size <= storage.size() - (patch_address & 0x7fffffffU),
                "serialized patch image bounds");
        for (std::size_t i = 0; i < tooie_heap_patch_bin_size; ++i)
            MEM_B(i, guest(patch_address)) = tooie_heap_patch_bin[i];
        for (const auto& aspect : aspect_cases)
        for (bool host_wide : {false, true})
        for (bool original : {false, true})
        for (bool live_wide : {false, true})
        for (bool use_wide : {false, true}) {
            tooie::widescreen::configure_profile(host_wide);
            tooie::widescreen::configure_native_aspect(aspect.aspect);
            tooie::widescreen::latch_for_game_start();
            tooie::hud_layout::configure_proportions(original ?
                tooie::hud_layout::Proportions::Original : tooie::hud_layout::Proportions::Stretch);
            tooie::hud_layout::latch_for_game_start();
            MEM_H(0, guest(wide_address)) = live_wide;
            put(rdram, context_address, gfx_address); put(rdram, context_address + 4, matrix_address);
            put(rdram, publication, 0x12345678);
            for (uint32_t a : {gfx_address - 4, gfx_address + 16,
                               matrix_address - 4, matrix_address + 128,
                               context_address - 4, context_address + 8}) put(rdram, a, 0xcafef00d);
            recomp_context ctx{}; ctx.f_odd = &ctx.f0.u32h;
            ctx.r4 = guest(context_address); ctx.r5 = use_wide;
            ctx.r29 = guest(stack_address); ctx.r16 = 0x16161616; ctx.r17 = 0x17171717;
            ctx.r18 = 0x18181818; ctx.r19 = 0x19191919; ctx.r31 = 0x12345678;
            ctx.r20 = 0x20202020; ctx.r21 = 0x21212121; ctx.r22 = 0x22222222;
            ctx.r23 = 0x23232323; ctx.r28 = 0x28282828; ctx.r30 = 0x30303030;
            ctx.f20.u64 = 0x2021202120212021ULL; ctx.f22.u64 = 0x2223222322232223ULL;
            ctx.f24.u64 = 0x2425242524252425ULL; ctx.f26.u64 = 0x2627262726272627ULL;
            ctx.f28.u64 = 0x2829282928292829ULL; ctx.f30.u64 = 0x3031303130313031ULL;
            auto outside_expected = storage;
            ortho_calls = identity_calls = 0;
#ifdef HUD_LIFTED_FIXTURE
            const std::array<tooie::continuation::Function, 1> functions{{
                {HUD_LIFTED_FUNCTION_ID, func_800E42F0, HUD_LIFTED_PCS, HUD_LIFTED_LOCAL_WORDS}}};
            tooie::continuation::Machine machine(functions, true);
            machine.bind_tracking(rdram, &ctx);
            struct Unbind { tooie::continuation::Machine& machine; ~Unbind() { machine.unbind_tracking(); } } unbind{machine};
#endif
            func_800E42F0(rdram, &ctx);
#ifdef HUD_LIFTED_FIXTURE
            require(machine.entries == 1 && machine.maximum_depth == 1 && machine.frames.empty() &&
                    !machine.suspended() && machine.native_dependencies == HUD_LIFTED_NATIVE_GUARDS,
                    "lifted actual tracking entry/leave/native boundaries");
            machine.unbind_tracking();
            require(tooie::continuation::Machine::current_if_bound() == nullptr, "lifted tracking unbound");
#endif
            const float width = expected_half_width(aspect, host_wide, original, live_wide, use_wide);
            require(ortho_calls == 1 && identity_calls == 1, "matrix call footprint");
            require(observed_ortho == matrix_address && observed_identity == matrix_address + 64, "matrix ABI pointers");
            require(observed_args == std::array<float, 7>{-width, width, -456, 456, -50, 50, 1}, "guOrtho ABI/bounds");
            require(read_packed(rdram, matrix_address) == old_projection(width), "old packed projection oracle");
            require(read_packed(rdram, matrix_address + 64) == identity(), "packed identity");
            require(word(rdram, gfx_address) == 0xda380007 && word(rdram, gfx_address + 4) == 0x30000 &&
                    word(rdram, gfx_address + 8) == 0xda380003 && word(rdram, gfx_address + 12) == 0x30040, "two matrix commands");
            require(word(rdram, context_address) == gfx_address + 16 && word(rdram, context_address + 4) == matrix_address + 128, "final cursors");
            require(word(rdram, publication) == matrix_address, "D554 final publication");
            require(ctx.r29 == guest(stack_address) && ctx.r16 == 0x16161616 && ctx.r17 == 0x17171717 &&
                    ctx.r18 == 0x18181818 && ctx.r19 == 0x19191919 && ctx.r31 == 0x12345678 &&
                    ctx.r20 == 0x20202020 && ctx.r21 == 0x21212121 && ctx.r22 == 0x22222222 &&
                    ctx.r23 == 0x23232323 && ctx.r28 == 0x28282828 && ctx.r30 == 0x30303030, "saved register ABI");
            require(ctx.f20.u64 == 0x2021202120212021ULL && ctx.f22.u64 == 0x2223222322232223ULL &&
                    ctx.f24.u64 == 0x2425242524252425ULL && ctx.f26.u64 == 0x2627262726272627ULL &&
                    ctx.f28.u64 == 0x2829282928292829ULL && ctx.f30.u64 == 0x3031303130313031ULL,
                    "saved FPR ABI");
            for (uint32_t a : {gfx_address - 4, gfx_address + 16, matrix_address - 4,
                               matrix_address + 128, context_address - 4, context_address + 8})
                require(word(rdram, a) == 0xcafef00d, "outside-state sentinel");
            for (const auto [address, length] : std::array<std::array<uint32_t, 2>, 5>{{
                    {context_address, 8}, {gfx_address, 16}, {matrix_address, 128},
                    {publication, 4}, {stack_address - 512, 512}}}) {
                const auto offset = address & 0x7fffffffU;
                std::copy_n(storage.begin() + offset, length, outside_expected.begin() + offset);
            }
            require(storage == outside_expected, "all memory outside output and bounded stack unchanged");
            ++cases;
        }
        require(cases == 64, "case denominator");
        std::cout << "HUD actual generated body: 64 cases, packed matrices/ABI/cursors passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
