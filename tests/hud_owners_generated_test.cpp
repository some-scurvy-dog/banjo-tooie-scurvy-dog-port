// Execute the extracted compiled whole func_800FA508, scinfobar_entrypoint_24 and
// baeggcursor_entrypoint_1 owners against original-callee and raw-query doubles.
// The real native query providers are covered by hud_layout_state_test.
#include "recomp.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>

extern "C" {
void func_800A9C98(uint8_t*, recomp_context*);
void func_800DB9B0(uint8_t*, recomp_context*);
void _scinfobar_entrypoint_24(uint8_t*, recomp_context*);
void func_808006EC_scinfobar(uint8_t*, recomp_context*);
void func_80800608_scinfobar(uint8_t*, recomp_context*);
void func_800A89F8(uint8_t*, recomp_context*);
void func_800A4C68(uint8_t*, recomp_context*);
void func_800E253C(uint8_t*, recomp_context*);
void func_800E257C(uint8_t*, recomp_context*);
void func_800E2434(uint8_t*, recomp_context*);
void func_800E24CC(uint8_t*, recomp_context*);
void func_800A7180(uint8_t*, recomp_context*);
void func_800D674C(uint8_t*, recomp_context*);
void func_800E30E0(uint8_t*, recomp_context*);
void tooie_get_hud_counter_layout(uint8_t*, recomp_context*);
void tooie_get_hud_proportions(uint8_t*, recomp_context*);
void tooie_get_hud_widescreen_enabled(uint8_t*, recomp_context*);
void tooie_get_hud_aspect_bits(uint8_t*, recomp_context*);
}
#include HUD_OWNERS_FIXTURE_INCLUDE

// The extracted owners reach D_80800D54_scinfobar through the emitted
// RELOC_HI16/LO16(837, 0xD54) references to the .scinfobar section base.
constexpr std::size_t scinfobar_section = 837;
// Fixture-owned section bases. The capacity covers index 837 as test storage
// only; it is not an original table extent.
static int32_t fixture_section_bases[scinfobar_section + 1];
extern "C" {
int32_t* section_addresses = fixture_section_bases;
}

namespace {
constexpr std::size_t rdram_bytes = 0x01000000;
constexpr uint32_t image_address = 0x80801000;
constexpr uint32_t stack_address = 0x80070000;
constexpr uint32_t scratch_address = 0x80600000;     // zero-filled clobber target
constexpr uint32_t admission_address = 0x801357B0;   // D_801357B0, u8
constexpr uint32_t slots_address = 0x80123880;       // D_80123880, 48 slots of 0x1C
constexpr uint32_t counter_ids_address = 0x8012B2C0; // D_8012B2C0, s16 per slot
constexpr uint32_t live_wide_address = 0x800799B8;   // widescreen_enabled, s16
constexpr uint32_t scinfobar_base = 0x80800000;       // canonical .scinfobar VRAM
constexpr uint32_t moved_scinfobar_base = 0x80400000; // synthetic relocated .scinfobar
constexpr uint32_t table_offset = 0xD54;              // D_80800D54_scinfobar, 12-byte rows
constexpr uint32_t ortho_address = 0x8012D554;       // D_8012D554
constexpr uint32_t context_address = 0x80010000;     // Gfx context; word 0 is the cursor
constexpr uint32_t gfx_address = 0x80020000;
constexpr uint32_t infobar_address = 0x80050000;
constexpr uint32_t player_address = 0x80058000;
constexpr uint32_t components_address = 0x80059000; // 0x100 bytes per component
constexpr uint32_t matrix_address = 0x80030000;
constexpr uint32_t numeric_address = 0x80810000;     // row 2's draw function
// Outer raw aspect words: NativeAspect << ASPECT_SHIFT.
constexpr uint32_t aspect_16x9 = 0u << 2, aspect_21x9 = 1u << 2;
constexpr uint32_t aspect_32x9 = 2u << 2, aspect_43x18 = 3u << 2;

enum class Callee {
    A9C98, DB9B0, Wrapper24, Setup6EC, Numeric, Dialog608,
    Layout, Proportions, Enabled, Aspect,
    A89F8, A4C68, E253C, E257C, E2434, E24CC, A7180, D674C, E30E0,
};
struct Call {
    Callee callee;
    std::array<uint32_t, 6> args{};
    bool operator==(const Call&) const = default;
};
using Calls = std::vector<Call>;
struct Settings {
    uint32_t layout, proportions, enabled, aspect;
};
constexpr Settings expanded_21x9{1, 0, 1, aspect_21x9};

uint8_t* test_rdram = nullptr;
std::vector<char> image;
Calls calls;
std::function<void(Callee)> at_boundary;  // runs inside a double, at its boundary
Settings settings;
int32_t restricted[2];    // func_800A9C98, func_800DB9B0 results
int32_t view_results[2];  // func_800A89F8, func_800A4C68 results
uint32_t numeric_cursor;  // nonzero: the callback moves the live cursor here
uint32_t table_address;   // active D_80800D54_scinfobar: section base + 0xD54

void require(bool yes, const char* message) {
    if (!yes) {
        throw std::runtime_error(message);
    }
}
gpr guest(uint32_t address) { return static_cast<gpr>(static_cast<int64_t>(static_cast<int32_t>(address))); }
uint32_t reg(gpr value) { return static_cast<uint32_t>(value); }
uint32_t word(uint32_t address) {
    uint8_t* rdram = test_rdram;
    return static_cast<uint32_t>(MEM_W(0, guest(address)));
}
void put_word(uint32_t address, uint32_t value) {
    uint8_t* rdram = test_rdram;
    MEM_W(0, guest(address)) = value;
}
void put_half(uint32_t address, int32_t value) {
    uint8_t* rdram = test_rdram;
    MEM_H(0, guest(address)) = static_cast<int16_t>(value);
}
void put_byte(uint32_t address, uint32_t value) {
    uint8_t* rdram = test_rdram;
    MEM_B(0, guest(address)) = static_cast<int8_t>(value);
}
void put_float(uint32_t address, float value) { put_word(address, std::bit_cast<uint32_t>(value)); }
std::vector<uint32_t> words_at(uint32_t address, unsigned count) {
    std::vector<uint32_t> result;
    for (unsigned i = 0; i < count; ++i) {
        result.push_back(word(address + i * 4));
    }
    return result;
}

// Zeroed RDRAM plus the authenticated ordinary image for any literal pools.
void reset() {
    std::fill_n(test_rdram, rdram_bytes, uint8_t{0});
    const std::size_t base = image_address - 0x80000000u;
    for (std::size_t i = 0; i < image.size(); ++i) {
        test_rdram[(base + i) ^ 3] = static_cast<uint8_t>(image[i]);
    }
    calls.clear();
    at_boundary = nullptr;
    settings = expanded_21x9;
    restricted[0] = restricted[1] = 0;
    view_results[0] = view_results[1] = 5;
    numeric_cursor = 0;
    put_word(context_address, gfx_address);
    // Canonical .scinfobar placement; the relocated-base case rebinds both.
    fixture_section_bases[scinfobar_section] = static_cast<int32_t>(scinfobar_base);
    table_address = static_cast<uint32_t>(section_addresses[scinfobar_section]) + table_offset;
    put_word(table_address + 2 * 12, numeric_address);
}

// o32 callees may overwrite v0/v1, a0-a3, t0-t9 and even FPRs; owners must not
// rely on them after a call. The clobber points at zero-filled memory.
void clobber(recomp_context* ctx) {
    const gpr scratch = guest(scratch_address);
    ctx->r2 = ctx->r3 = scratch;
    ctx->r4 = ctx->r5 = ctx->r6 = ctx->r7 = scratch;
    ctx->r8 = ctx->r9 = ctx->r10 = ctx->r11 = scratch;
    ctx->r12 = ctx->r13 = ctx->r14 = ctx->r15 = scratch;
    ctx->r24 = ctx->r25 = scratch;
    ctx->f0.fl = ctx->f2.fl = ctx->f12.fl = ctx->f14.fl = -1.0f;
}
void record(Callee callee, std::array<uint32_t, 6> args = {}) {
    calls.push_back({callee, args});
    if (at_boundary) {
        at_boundary(callee);
    }
}
std::array<uint32_t, 6> args4(const recomp_context* ctx) {
    return {reg(ctx->r4), reg(ctx->r5), reg(ctx->r6), reg(ctx->r7)};
}
void original(recomp_context* ctx, Callee callee, std::array<uint32_t, 6> args, int32_t result = 0) {
    record(callee, args);
    clobber(ctx);
    ctx->r2 = guest(static_cast<uint32_t>(result));
}
// Like the real exports: memory-free, changes only v0.
void raw_query(recomp_context* ctx, Callee callee, uint32_t value) {
    record(callee);
    ctx->r2 = guest(value);
}

// The real digits callback emits through the same live cursor.
void numeric_callback(uint8_t*, recomp_context* ctx) {
    record(Callee::Numeric, args4(ctx));
    const uint32_t cursor = word(context_address);
    if (numeric_cursor != 0) {
        put_word(context_address, numeric_cursor);
    } else {
        for (uint32_t i = 0; i < 4; ++i) {
            put_word(cursor + i * 4, 0xD1D1D100u + i);
        }
        put_word(context_address, cursor + 16);
    }
    clobber(ctx);
}
}  // namespace

extern "C" void func_800A9C98(uint8_t*, recomp_context* ctx) { original(ctx, Callee::A9C98, {}, restricted[0]); }
extern "C" void func_800DB9B0(uint8_t*, recomp_context* ctx) { original(ctx, Callee::DB9B0, {}, restricted[1]); }
extern "C" void _scinfobar_entrypoint_24(uint8_t*, recomp_context* ctx) { original(ctx, Callee::Wrapper24, args4(ctx)); }
extern "C" void func_808006EC_scinfobar(uint8_t*, recomp_context* ctx) { original(ctx, Callee::Setup6EC, args4(ctx)); }
extern "C" void func_80800608_scinfobar(uint8_t* rdram, recomp_context* ctx) {
    auto args = args4(ctx);
    args[4] = static_cast<uint32_t>(MEM_W(0x10, ctx->r29));
    args[5] = static_cast<uint32_t>(MEM_W(0x14, ctx->r29));
    original(ctx, Callee::Dialog608, args);
}
extern "C" void func_800A89F8(uint8_t*, recomp_context* ctx) { original(ctx, Callee::A89F8, {reg(ctx->r4)}, view_results[0]); }
extern "C" void func_800A4C68(uint8_t*, recomp_context* ctx) { original(ctx, Callee::A4C68, {reg(ctx->r4)}, view_results[1]); }
extern "C" void func_800E253C(uint8_t*, recomp_context* ctx) { original(ctx, Callee::E253C, {std::bit_cast<uint32_t>(ctx->f12.fl)}); }
extern "C" void func_800E257C(uint8_t*, recomp_context* ctx) { original(ctx, Callee::E257C, {reg(ctx->r4)}); }
extern "C" void func_800E2434(uint8_t*, recomp_context* ctx) { original(ctx, Callee::E2434, {reg(ctx->r4)}); }
extern "C" void func_800E24CC(uint8_t*, recomp_context* ctx) { original(ctx, Callee::E24CC, {reg(ctx->r4)}); }
extern "C" void func_800A7180(uint8_t*, recomp_context* ctx) { original(ctx, Callee::A7180, {}, 0x111); }
extern "C" void func_800D674C(uint8_t*, recomp_context* ctx) { original(ctx, Callee::D674C, {reg(ctx->r4)}, 0x222); }
extern "C" void func_800E30E0(uint8_t*, recomp_context* ctx) {
    original(ctx, Callee::E30E0, {reg(ctx->r4), reg(ctx->r5), reg(ctx->r6), word(reg(ctx->r7)), word(reg(ctx->r7) + 4)});
}
extern "C" void tooie_get_hud_counter_layout(uint8_t*, recomp_context* ctx) { raw_query(ctx, Callee::Layout, settings.layout); }
extern "C" void tooie_get_hud_proportions(uint8_t*, recomp_context* ctx) { raw_query(ctx, Callee::Proportions, settings.proportions); }
extern "C" void tooie_get_hud_widescreen_enabled(uint8_t*, recomp_context* ctx) { raw_query(ctx, Callee::Enabled, settings.enabled); }
extern "C" void tooie_get_hud_aspect_bits(uint8_t*, recomp_context* ctx) { raw_query(ctx, Callee::Aspect, settings.aspect); }
// The owner reaches the numeric callback through LOOKUP_FUNC; only row 2's
// function is resolvable here.
extern "C" recomp_func_t* get_function(int32_t vram) {
    require(static_cast<uint32_t>(vram) == numeric_address, "only the numeric callback row is resolved");
    return numeric_callback;
}

namespace {
Calls run(void (*owner)(uint8_t*, recomp_context*), std::array<uint32_t, 4> arguments) {
    calls.clear();
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    ctx.mips3_float_mode = 0;
    ctx.r29 = guest(stack_address);
    ctx.r4 = guest(arguments[0]);
    ctx.r5 = guest(arguments[1]);
    ctx.r6 = guest(arguments[2]);
    ctx.r7 = guest(arguments[3]);
    ctx.r16 = 0x16161616; ctx.r17 = 0x17171717; ctx.r18 = 0x18181818; ctx.r19 = 0x19191919;
    ctx.r20 = 0x20202020; ctx.r21 = 0x21212121; ctx.r22 = 0x22222222; ctx.r23 = 0x23232323;
    ctx.r30 = 0x30303030;
    ctx.f20.u64 = 0x2021202120212021ULL; ctx.f22.u64 = 0x2223222322232223ULL;
    ctx.f24.u64 = 0x2425242524252425ULL; ctx.f26.u64 = 0x2627262726272627ULL;
    ctx.f28.u64 = 0x2829282928292829ULL; ctx.f30.u64 = 0x3031303130313031ULL;
    owner(test_rdram, &ctx);
    require(ctx.r29 == guest(stack_address) && ctx.r16 == 0x16161616 && ctx.r17 == 0x17171717 &&
            ctx.r18 == 0x18181818 && ctx.r19 == 0x19191919 && ctx.r20 == 0x20202020 &&
            ctx.r21 == 0x21212121 && ctx.r22 == 0x22222222 && ctx.r23 == 0x23232323 &&
            ctx.r30 == 0x30303030, "owner preserves sp and saved registers");
    require(ctx.f20.u64 == 0x2021202120212021ULL && ctx.f22.u64 == 0x2223222322232223ULL &&
            ctx.f24.u64 == 0x2425242524252425ULL && ctx.f26.u64 == 0x2627262726272627ULL &&
            ctx.f28.u64 == 0x2829282928292829ULL && ctx.f30.u64 == 0x3031303130313031ULL,
            "owner preserves FR0 callee-saved FPRs");
    return calls;
}
void expect(const Calls& actual, const Calls& expected, const char* message) { require(actual == expected, message); }
Calls join(Calls first, const Calls& second) {
    first.insert(first.end(), second.begin(), second.end());
    return first;
}
Call q(Callee callee) { return {callee, {}}; }
uint32_t bar_for(unsigned index) { return infobar_address + index * 0x40; }
Call wrapper(uint32_t bar, int32_t x) { return {Callee::Wrapper24, {context_address, bar, uint32_t(x), 37}}; }
Call setup(int32_t x) { return {Callee::Setup6EC, {context_address, infobar_address, uint32_t(x), 37}}; }
Call numeric(int32_t x) { return {Callee::Numeric, {context_address, infobar_address, uint32_t(x), 37}}; }
Call dialog(int32_t index, int32_t x, int32_t alpha, uint32_t handle) {
    return {Callee::Dialog608, {context_address, uint32_t(index), uint32_t(x), 37, uint32_t(alpha), handle}};
}

// Slot fields: home X +0, animated X +6, animated Y +8, infobar +0x18.
void set_slot(unsigned index, uint32_t bar, uint16_t id, int32_t home_x, int32_t x) {
    const uint32_t slot = slots_address + index * 0x1C;
    put_half(slot + 0x00, home_x);
    put_half(slot + 0x06, x);
    put_half(slot + 0x08, 37);
    put_word(slot + 0x18, bar);
    put_half(counter_ids_address + index * 2, id);
}
// Infobar fields: transition +0, pending +2, dialogs +4/+6, fade +0x14, row
// +0x1C and dialog handle +0x32.
void set_infobar(uint32_t transition, uint32_t pending, float fade) {
    put_byte(infobar_address + 0x00, transition);
    put_byte(infobar_address + 0x02, pending);
    put_half(infobar_address + 0x04, 7);
    put_half(infobar_address + 0x06, 9);
    put_float(infobar_address + 0x14, fade);
    put_word(infobar_address + 0x1C, 2);
    put_byte(infobar_address + 0x32, 0x33);
}
Calls draw_counters() { return run(func_800FA508, {context_address, 0, 0, 0}); }
Calls draw_infobar(int32_t x) { return run(scinfobar_entrypoint_24, {context_address, infobar_address, uint32_t(x), 37}); }

// Slot 3 alone, admitted and unrestricted.
Calls one_counter(uint16_t id, int32_t x, Settings selected = expanded_21x9, int32_t live = 1) {
    reset();
    settings = selected;
    put_byte(admission_address, 1);
    put_half(live_wide_address, live);
    set_slot(3, infobar_address, id, 250, x);
    return draw_counters();
}
Calls adjusted(int32_t x) {
    return {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect),
            wrapper(infobar_address, x)};
}

std::vector<uint32_t> begin_words(uint32_t origins, uint32_t offsets) {
    return {0xE0525464, 0x10000064, 0x64000017, 0, 0x64000005, 0x01000000, 0, 0x390,
            0x64000006, origins, offsets, offsets};
}
const std::vector<uint32_t> close_words{0x64000006, 0x00800800, 0, 0, 0x64000018, 0, 0xE0525464, 0x20000000};
const std::vector<uint32_t> callback_words{0xD1D1D100, 0xD1D1D101, 0xD1D1D102, 0xD1D1D103};
// Slot 3 owns the shown infobar: health, animated X 160 (210 at 21:9).
void paid_owner(int32_t home_x) {
    reset();
    put_half(live_wide_address, 1);
    set_infobar(102, 0, 0.0f);
    set_slot(3, infobar_address, 0xCF, home_x, 160);
}
Calls paid(int32_t x) {
    return {setup(x), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions), q(Callee::Aspect),
            q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect), q(Callee::Aspect),
            numeric(x), dialog(7, x, 255, 0x33)};
}

// Component fields: x +0, y +4, predicates +8/+0xA, scalar +0x14, scale +0x18.
uint32_t component_at(unsigned index) { return components_address + index * 0x100; }
void set_component(unsigned index, float x, float y, uint32_t a, uint32_t b, int32_t scalar, float scale) {
    const uint32_t component = component_at(index);
    put_float(component + 0x00, x);
    put_float(component + 0x04, y);
    put_byte(component + 0x08, a);
    put_byte(component + 0x0A, b);
    put_word(component + 0x14, uint32_t(scalar));
    put_float(component + 0x18, scale);
}
void egg_scene() {
    reset();
    settings.enabled = 0;  // no reticle repair unless a case enables it
    set_component(0, 10.6f, -3.9f, 1, 1, 77, 0.5f);
    put_word(player_address + 0x68, component_at(0));
}
Calls run_egg() { return run(baeggcursor_entrypoint_1, {player_address, 0, 0, 0}); }
const Calls egg_views{{Callee::A89F8, {player_address}}, {Callee::A4C68, {player_address}}};
Calls drawn(float scale, int32_t scalar, int32_t x, int32_t y) {
    return join(egg_views, {q(Callee::A9C98), {Callee::E253C, {std::bit_cast<uint32_t>(scale)}},
                            {Callee::E257C, {uint32_t(scalar)}}, {Callee::E2434, {1}}, {Callee::E24CC, {1}},
                            q(Callee::A7180), {Callee::D674C, {0x64E}},
                            {Callee::E30E0, {0x111, 0x222, 0, uint32_t(x), uint32_t(y)}}});
}
void reticle_scene(uint32_t m00_fraction) {
    egg_scene();
    settings.enabled = 1;
    put_half(live_wide_address, 1);
    put_word(ortho_address, matrix_address);
    put_word(matrix_address + 0x20, m00_fraction);
}
std::vector<uint32_t> matrix_with(uint32_t word0, uint32_t word8) {
    std::vector<uint32_t> result(16, 0);
    result[0] = word0;
    result[8] = word8;
    return result;
}
}  // namespace

int main() {
    std::vector<uint8_t> memory(rdram_bytes);
    test_rdram = memory.data();
    try {
        std::ifstream file(HUD_OWNERS_HEAP_IMAGE, std::ios::binary);
        require(file.good(), "authenticated ordinary heap image is readable");
        image.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
        require(!image.empty() && image_address - 0x80000000u + image.size() <= rdram_bytes, "patch image fits");

        // ---- func_800FA508: admission, restriction and exemptions ----
        reset();
        set_slot(3, infobar_address, 0xCF, 250, 160);
        expect(draw_counters(), {}, "clear D_801357B0 admits no slot");
        reset();
        put_byte(admission_address, 1);
        for (unsigned index : {3u, 10u, 11u, 45u}) {
            set_slot(index, bar_for(index), 0xCF, 250, int32_t(index));
        }
        restricted[0] = 1;
        expect(draw_counters(), {q(Callee::A9C98), wrapper(bar_for(10), 10), wrapper(bar_for(11), 11),
                                 wrapper(bar_for(45), 45)}, "A9C98 restriction short-circuits; exempt slots draw");
        restricted[0] = 0;
        restricted[1] = 1;
        expect(draw_counters(), {q(Callee::A9C98), q(Callee::DB9B0), wrapper(bar_for(10), 10),
                                 wrapper(bar_for(11), 11), wrapper(bar_for(45), 45)}, "DB9B0 restriction");
        restricted[1] = 0;
        expect(draw_counters(), {q(Callee::A9C98), q(Callee::DB9B0), wrapper(bar_for(3), 3), wrapper(bar_for(10), 10),
                                 wrapper(bar_for(11), 11), wrapper(bar_for(45), 45)}, "every slot with an infobar");

        // ---- Counter X: live flag, then layout, allowlist, enabled and aspect ----
        for (uint16_t id : {0xCD, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xDA,
                            0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9}) {
            expect(one_counter(id, 160), adjusted(210), "ordinary counter at 21:9");
        }
        for (uint16_t id : {0xCE, 0xD9, 0xDB, 0xE0, 0xEA, 0x102}) {
            expect(one_counter(id, 160), {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout),
                                          wrapper(infobar_address, 160)}, "authored counter keeps X");
        }
        expect(one_counter(0xCD, 18), adjusted(24), "air shares the health portrait anchor");
        expect(one_counter(0xCF, 18), adjusted(24), "health portrait anchor");
        expect(one_counter(0xCF, 22), adjusted(29), "rounds up");
        expect(one_counter(0xCF, 8), adjusted(11), "exact tie rounds away from zero");
        expect(one_counter(0xCF, -8), adjusted(-11), "negative tie rounds away from zero");
        expect(one_counter(0xD0, -160), adjusted(-210), "signed X");
        expect(one_counter(0xCF, 32767, {1, 0, 1, aspect_43x18}), adjusted(32767), "positive clamp");
        expect(one_counter(0xCF, -32768, {1, 0, 1, aspect_43x18}), adjusted(-32768), "negative clamp");
        expect(one_counter(0xCF, 16383, {1, 0, 1, aspect_32x9}), adjusted(32766), "largest unclamped 32:9 X");
        expect(one_counter(0xCF, 16384, {1, 0, 1, aspect_32x9}), adjusted(32767), "32:9 clamp");
        expect(one_counter(0xCF, 160, {1, 1, 1, aspect_21x9}), adjusted(210), "Proportions is not a counter-X gate");
        expect(one_counter(0xCF, 160, {0, 0, 1, aspect_21x9}),
               {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout), wrapper(infobar_address, 160)}, "Centered");
        expect(one_counter(0xCF, 160, {1, 0, 0, aspect_21x9}),
               {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout), q(Callee::Enabled), wrapper(infobar_address, 160)},
               "disabled profile");
        expect(one_counter(0xCF, 160, {1, 0, 1, aspect_16x9}),
               {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect),
                wrapper(infobar_address, 160)}, "16:9 scale is refused");
        expect(one_counter(0xCF, 160, expanded_21x9, 0),
               {q(Callee::A9C98), q(Callee::DB9B0), wrapper(infobar_address, 160)}, "live Original 4:3");
        reset();
        put_byte(admission_address, 1);
        put_half(live_wide_address, 1);
        set_slot(3, bar_for(3), 0xCF, 250, 160);
        set_slot(4, bar_for(4), 0xD0, 250, 160);
        at_boundary = [](Callee callee) {
            if (callee == Callee::Wrapper24) {
                settings.aspect = aspect_32x9;
            }
        };
        expect(draw_counters(), {q(Callee::A9C98), q(Callee::DB9B0), q(Callee::Layout), q(Callee::Enabled),
                                 q(Callee::Aspect), wrapper(bar_for(3), 210), q(Callee::Layout), q(Callee::Enabled),
                                 q(Callee::Aspect), wrapper(bar_for(4), 320)}, "each slot samples afresh");

        // ---- scinfobar_entrypoint_24: setup, lookup, callback and dialogs ----
        reset();
        set_infobar(100, 0, 0.0f);
        expect(draw_infobar(160), {setup(160), dialog(7, 160, 255, 0x33)}, "hidden: no lookup or callback");
        reset();
        set_infobar(100, 0, 0.0f);
        at_boundary = [](Callee callee) {
            if (callee == Callee::Setup6EC) {
                put_byte(infobar_address, 102);
            }
        };
        expect(draw_infobar(160), {setup(160), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions),
                                   q(Callee::Aspect), numeric(160), dialog(7, 160, 255, 0x33)},
               "transition is read after setup");
        reset();
        set_infobar(102, 0, 0.0f);
        put_word(table_address + 2 * 12, 0);
        expect(draw_infobar(160), {setup(160), dialog(7, 160, 255, 0x33)}, "empty callback row");

        // Begin refusals still call the callback once and owe no close.
        const struct {
            Settings selected;
            int32_t live;
            Calls queries;
            const char* label;
        } refusals[] = {
            {{1, 0, 0, aspect_21x9}, 1, {q(Callee::Enabled)}, "disabled refuses begin"},
            {{0, 0, 1, aspect_21x9}, 1, {q(Callee::Enabled), q(Callee::Layout)}, "Centered refuses begin"},
            {{1, 1, 1, aspect_21x9}, 1, {q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions)},
             "Stretch refuses begin"},
            {{1, 0, 1, aspect_16x9}, 1, {q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions), q(Callee::Aspect)},
             "16:9 refuses begin"},
            {expanded_21x9, 0, {q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions), q(Callee::Aspect)},
             "live Original 4:3 refuses begin"},
        };
        for (const auto& refusal : refusals) {
            reset();
            settings = refusal.selected;
            put_half(live_wide_address, refusal.live);
            set_infobar(102, 0, 0.0f);
            set_slot(3, infobar_address, 0xCF, 250, 160);
            expect(draw_infobar(210), join(join({setup(210)}, refusal.queries), {numeric(210), dialog(7, 210, 255, 0x33)}),
                   refusal.label);
            require(word(context_address) == gfx_address + 16 && words_at(gfx_address, 4) == callback_words,
                    "refused begin leaves only the callback output");
        }
        reset();
        put_half(live_wide_address, 1);
        set_infobar(102, 0, 0.0f);
        expect(draw_infobar(210), {setup(210), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions),
                                   q(Callee::Aspect), numeric(210), dialog(7, 210, 255, 0x33)}, "no slot owns the infobar");
        paid_owner(250);
        expect(draw_infobar(200), {setup(200), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions),
                                   q(Callee::Aspect), q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect),
                                   numeric(200), dialog(7, 200, 255, 0x33)}, "adjusted X differs from callback X");
        require(word(context_address) == gfx_address + 16, "no begin without a full match");

        // Paid scopes: 48-byte begin, callback output, 32-byte close at the live cursor.
        paid_owner(250);
        expect(draw_infobar(210), paid(210), "paid right-side scope");
        require(words_at(gfx_address, 12) == begin_words(0x00400400, 0xF9780000), "right begin words");
        require(words_at(gfx_address + 48, 4) == callback_words, "callback output follows the begin");
        require(words_at(gfx_address + 64, 8) == close_words, "close at the callback's live cursor");
        require(word(context_address) == gfx_address + 96, "final cursor publication");
        paid_owner(18);
        expect(draw_infobar(210), paid(210), "paid left-side scope");
        require(words_at(gfx_address, 12) == begin_words(0, 0x01C80000), "left begin words");
        require(words_at(gfx_address + 64, 8) == close_words, "left close");

        // Relocated .scinfobar: the owner finds its row through the section base,
        // and only the moved table holds a callback row.
        paid_owner(250);
        put_word(table_address + 2 * 12, 0);  // canonical row: no callback
        fixture_section_bases[scinfobar_section] = static_cast<int32_t>(moved_scinfobar_base);
        table_address = static_cast<uint32_t>(section_addresses[scinfobar_section]) + table_offset;
        require(table_address == 0x80400D54u, "moved table address");
        put_word(table_address + 2 * 12, numeric_address);
        expect(draw_infobar(210), paid(210), "relocated-base paid scope");
        require(words_at(gfx_address, 12) == begin_words(0x00400400, 0xF9780000), "relocated begin words");
        require(words_at(gfx_address + 48, 4) == callback_words, "relocated callback output");
        require(words_at(gfx_address + 64, 8) == close_words, "relocated close at the live cursor");
        require(word(context_address) == gfx_address + 96, "relocated final cursor");
        require(word(scinfobar_base + table_offset + 2 * 12) == 0, "canonical row never gained a callback");

        // Settings and slot changes across the callback cannot cancel a paid close.
        paid_owner(250);
        at_boundary = [](Callee callee) {
            if (callee == Callee::Numeric) {
                settings = {0, 1, 0, aspect_16x9};
                put_half(live_wide_address, 0);
                put_word(slots_address + 3 * 0x1C + 0x18, 0);
            }
        };
        expect(draw_infobar(210), paid(210), "close performs no settings or slot requery");
        require(words_at(gfx_address + 64, 8) == close_words && word(context_address) == gfx_address + 96,
                "paid close survives callback mutation");

        // Cursor guards: a misaligned begin cursor owes no close; a close past RDRAM is refused.
        paid_owner(250);
        put_word(context_address, gfx_address + 4);
        expect(draw_infobar(210), paid(210), "misaligned cursor: same samples, refused begin");
        require(words_at(gfx_address + 4, 4) == callback_words &&
                words_at(gfx_address + 20, 8) == std::vector<uint32_t>(8, 0) &&
                word(context_address) == gfx_address + 20, "no begin and no close");
        paid_owner(250);
        numeric_cursor = 0x807FFFF0;
        expect(draw_infobar(210), paid(210), "close guard samples");
        require(words_at(gfx_address, 12) == begin_words(0x00400400, 0xF9780000) &&
                words_at(0x807FFFF0, 4) == std::vector<uint32_t>(4, 0) && word(context_address) == 0x807FFFF0,
                "close refuses output past RDRAM");

        // First complete match: an authored and a mismatched candidate precede the owner.
        reset();
        put_half(live_wide_address, 1);
        set_infobar(102, 0, 0.0f);
        set_slot(1, infobar_address, 0x102, 18, 210);  // not ordinary: no queries
        set_slot(2, infobar_address, 0xCF, 18, 150);   // adjusts to 197, not 210
        set_slot(5, infobar_address, 0xD0, 250, 160);  // first full match
        set_slot(6, infobar_address, 0xD0, 18, 160);   // later match is never examined
        expect(draw_infobar(210), {setup(210), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions),
                                   q(Callee::Aspect), q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect),
                                   q(Callee::Layout), q(Callee::Enabled), q(Callee::Aspect), q(Callee::Aspect),
                                   numeric(210), dialog(7, 210, 255, 0x33)}, "independent first-match search");
        require(words_at(gfx_address, 12) == begin_words(0x00400400, 0xF9780000), "slot 5's right home X");

        // Crossfade: alpha = int(fade * 255), inverted when fading in.
        reset();
        put_word(table_address + 2 * 12, 0);
        set_infobar(101, 101, 0.25f);
        expect(draw_infobar(160), {setup(160), dialog(7, 160, 192, 0x33), dialog(9, 160, 63, 0)},
               "fading-in crossfade");
        set_infobar(103, 103, 0.25f);
        expect(draw_infobar(160), {setup(160), dialog(7, 160, 63, 0x33), dialog(9, 160, 192, 0)},
               "fading-out crossfade");
        set_infobar(102, 103, 0.25f);
        expect(draw_infobar(160), {setup(160), dialog(7, 160, 255, 0x33)}, "pending transition not yet current");
        reset();
        set_infobar(101, 101, 0.25f);
        at_boundary = [](Callee callee) {
            if (callee == Callee::Numeric) {
                put_float(infobar_address + 0x14, 1.0f);
            }
        };
        expect(draw_infobar(160), {setup(160), q(Callee::Enabled), q(Callee::Layout), q(Callee::Proportions),
                                   q(Callee::Aspect), numeric(160), dialog(7, 160, 0, 0x33), dialog(9, 160, 255, 0)},
               "fade read after the callback");

        // ---- baeggcursor_entrypoint_1 ----
        egg_scene();
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), {q(Callee::Enabled)}), "draw, then the profile sample");
        egg_scene();
        view_results[1] = 6;
        expect(run_egg(), egg_views, "view predicates disagree");
        egg_scene();
        put_byte(component_at(0) + 0x08, 0);
        expect(run_egg(), egg_views, "first component predicate");
        egg_scene();
        put_byte(component_at(0) + 0x0A, 0);
        expect(run_egg(), egg_views, "second component predicate");
        egg_scene();
        restricted[0] = 1;
        expect(run_egg(), join(egg_views, {q(Callee::A9C98)}), "func_800A9C98 restriction");
        // The component is reread through player +0x68 after each unknown callee.
        egg_scene();
        set_component(1, 0.0f, 0.0f, 0, 1, 0, 0.0f);
        at_boundary = [](Callee callee) {
            if (callee == Callee::A4C68) {
                put_word(player_address + 0x68, component_at(1));
            }
        };
        expect(run_egg(), egg_views, "predicates read the pointer after func_800A4C68");
        egg_scene();
        set_component(1, 0.0f, 0.0f, 1, 1, 222, 2.0f);
        set_component(2, 1.0f, 2.0f, 1, 1, 333, 3.0f);
        at_boundary = [](Callee callee) {
            if (callee == Callee::E253C) {
                put_word(player_address + 0x68, component_at(1));
            } else if (callee == Callee::E24CC) {
                put_word(player_address + 0x68, component_at(2));
            }
        };
        expect(run_egg(), join(drawn(0.5f, 222, 4, 8), {q(Callee::Enabled)}),
               "scalar and position reread after unknown callees");

        // Reticle repair after the draw: only +0x20 gains the original 608 coefficient.
        const Calls repair_queries{q(Callee::Enabled), q(Callee::Proportions), q(Callee::Aspect)};
        const Calls early_refusal{q(Callee::Enabled), q(Callee::Proportions)};
        reticle_scene(0x003D0000);
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), repair_queries), "21:9 reticle repaired");
        require(words_at(matrix_address, 16) == matrix_with(0, 0x006B0000), "only +0x20 replaced");
        reticle_scene(0x00500000);
        settings.aspect = aspect_16x9;
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), repair_queries), "16:9 reticle repaired");
        require(words_at(matrix_address, 16) == matrix_with(0, 0x006B0000), "16:9 coefficient replaced");
        reticle_scene(0x003D0000);
        settings.proportions = 1;
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), early_refusal), "Stretch refuses");
        require(words_at(matrix_address, 16) == matrix_with(0, 0x003D0000), "Stretch leaves the matrix");
        reticle_scene(0x003D0000);
        put_half(live_wide_address, 0);
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), early_refusal), "live Original 4:3 refuses");
        require(words_at(matrix_address, 16) == matrix_with(0, 0x003D0000), "live 4:3 leaves the matrix");
        for (uint32_t bad : {0x800003F8u, 0x807FFFC8u, matrix_address + 4u}) {
            reticle_scene(0x003D0000);
            put_word(ortho_address, bad);
            expect(run_egg(), join(drawn(0.5f, 77, 42, -15), early_refusal), "matrix range and alignment guard");
            require(word(ortho_address) == bad && words_at(matrix_address, 16) == matrix_with(0, 0x003D0000),
                    "guarded matrix and publication untouched");
        }
        reticle_scene(0x003D0000);
        put_word(matrix_address, 1);
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), repair_queries), "nonzero M00 integer word refuses");
        require(words_at(matrix_address, 16) == matrix_with(1, 0x003D0000), "word +0 short-circuits");
        reticle_scene(0x003E0000);
        expect(run_egg(), join(drawn(0.5f, 77, 42, -15), repair_queries), "unexpected M00 fraction refuses");
        require(words_at(matrix_address, 16) == matrix_with(0, 0x003E0000), "unrecognized matrix untouched");
    } catch (const std::exception& error) {
        std::cerr << "HUD whole owners: " << error.what() << '\n';
        return 1;
    }
    std::cout << "HUD whole owners: FA508, scinfobar and egg cursor cases passed\n";
    return 0;
}
