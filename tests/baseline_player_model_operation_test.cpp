// Player model draw and resource-tier operation, executable fixture.
// Runs the ACTUAL compiled bodies extracted by tests/extract_player_model_operation.py (48a), none of which is a double:
//   - the six immutable source42 owners func_80093F30, func_800941C8, func_80093FD4, func_800942D0,
//     func_80094070 and func_80092444;
//   - the four BK policy roots tooie_bk_player_lod_tier, tooie_bk_player_lod_distance,
//     tooie_bk_attachment_begin and tooie_bk_attachment_end;
//   - tooie_bk_de448_begin/end and only the measured authored closure that root's include supplies.
// Declared boundaries:
//   - Original services are bounded recording doubles with small explicit public effects.
//   - func_800DE448 is a recording component forwarder. It captures its arguments and calls the actual
//     tooie_bk_de448_begin/end around no model algorithm. DE448, DE498 and the graph never run here.
//   - _babackpack_entrypoint_3 is a recording component boundary. It makes one declared draw through the same
//     forwarder and, in one case, one controlled nested forwarder. No backpack traversal runs here.
//   - DF47C records the original callback address and the player and publishes only their two context words.
//     The callback is an address reference and is never called.
// The native forwarder allocates no guest frame and writes no BK state: every BK effect belongs to actual helpers.
// Synthetic 16 MiB word-swapped RAM is loaded from the pinned image copy; every generated initializer and
// tooie_bk_state's typed first-use words are asserted before setup and never repaired. Each guest call initializes its FINAL context in place.
// PLAYER_FIXTURE_NEGATIVE_DISTANCE_ABI: the one negative ABI mode. EEAD4 answers in f2 instead of f0 in the
// nonalias readiness-false selection case, whose literal pending-resource assertion must then fail.
// No original-callee, DE448/model/backpack integration, hardware, visual, player or renderer claim.
#include "recomp.h"
#include "player_fixture_layout.h"
#include "../patches/silo/bk_pipeline.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "player_fixture_externals.inc"

namespace candidate {
#include "player_fixture_declarations.inc"
#include "player_fixture.inc"
}  // namespace candidate

#ifndef PLAYER_FIXTURE_IMAGE_PATH
#error player_fixture_layout.h must provide the pinned linked image path
#endif
static_assert(PLAYER_FIXTURE_BK_PIPELINE == 1, "selected BK pipeline profile");
static_assert(PLAYER_FIXTURE_HOME_BYTES == 16u, "o32 outgoing home");
static_assert(PLAYER_FIXTURE_STACK_BYTES % 8u == 0u, "measured concurrent frames keep 8-byte alignment");
static_assert(PLAYER_FIXTURE_STACK_BYTES + PLAYER_FIXTURE_HOME_BYTES < 4096u, "measured frames inside the guard");
static_assert(PLAYER_FIXTURE_BK_STATE_BYTES == sizeof(TooieBkState), "linked BK state matches the shared u32 layout");
static_assert(PLAYER_FIXTURE_ORIGINAL_D_80117DD0 == 0x80117DD0u, "distance rows identity");
static_assert(PLAYER_FIXTURE_ORIGINAL_D_80117DD4 == 0x80117DD4u, "credit rows identity");
static_assert(PLAYER_FIXTURE_ORIGINAL_D_80117DD8 == 0x80117DD8u, "primary form rows identity");
static_assert(PLAYER_FIXTURE_ORIGINAL_D_80117DDC == 0x80117DDCu, "alternate form rows identity");
static_assert(PLAYER_FIXTURE_ORIGINAL_D_80117DF0 == 0x80117DF0u, "map rows identity");
static_assert(PLAYER_FIXTURE_CALLBACK == 0x80092234u, "original callback address");
static_assert(PLAYER_FIXTURE_CALLBACK_CONTEXT == PLAYER_FIXTURE_ORIGINAL_D_8012C948, "draw context identity");
static_assert(PLAYER_FIXTURE_CALLBACK_WORD == 24u && PLAYER_FIXTURE_PLAYER_WORD == 25u, "context words 24/25");
static_assert(PLAYER_FIXTURE_ROSTER == 0x80135490u, "original roster");
static_assert(PLAYER_FIXTURE_ROSTER_SLOT_OFFSET == 0x184u && PLAYER_FIXTURE_ROSTER_SLOTS == 8u, "roster slot word");

namespace pf {
// ---- RAM, stack and guards ----
constexpr uint32_t RAM_BYTES = 16u << 20;
constexpr uint32_t KSEG0 = 0x80000000u;
constexpr uint32_t STACK = 0x80F00000u;
constexpr uint32_t GUARD = 4096u;
constexpr uint32_t STACK_BYTES = PLAYER_FIXTURE_STACK_BYTES;
constexpr uint32_t HOME_BYTES = PLAYER_FIXTURE_HOME_BYTES;
constexpr uint32_t GUARD_LOW = STACK - GUARD;
constexpr uint32_t GUARD_HIGH = STACK + 0x40u;
constexpr uint32_t CANARY = 0xA5u;
constexpr uint32_t STATUS = 0x0000FF01u;  // FR (bit 26) clear
constexpr uint32_t RETURN_ADDRESS = 0x8071C2C4u;

// ---- Synthetic objects, all below 8 MiB where the BK policy helpers read player words ----
// The player storage reaches its +0x184 roster-slot word; the source42 player view is only a +0x54 prefix.
constexpr uint32_t SYNTHETIC_LO = 0x80300000u;
constexpr uint32_t PLAYER = 0x80300000u;
constexpr uint32_t PLAYER_BYTES = 0x188u;
constexpr uint32_t COMPONENT_A = 0x80310000u;
constexpr uint32_t COMPONENT_B = 0x80310200u;
constexpr uint32_t COMPONENT_C = 0x80310400u;
constexpr uint32_t COMPONENT_D = 0x80310600u;
constexpr uint32_t COMPONENT_BYTES = 0x118u;
constexpr uint32_t POSITION = 0x80320000u;
constexpr uint32_t ACTION_SERVICE = 0x80321000u;
constexpr uint32_t MODEL = 0x80322000u;
constexpr uint32_t BACKPACK_MODEL = 0x80322100u;
constexpr uint32_t NESTED_MODEL = 0x80322200u;
constexpr uint32_t RESOLVED_MODEL = 0x80322300u;
constexpr uint32_t B27E0_RESULT = 0x80323000u;
constexpr uint32_t ANIM_CTRL = 0x80323100u;
constexpr uint32_t AEDC_RESULT = 0x80323200u;
constexpr uint32_t ANIMATION_DATA = 0x80323300u;
constexpr uint32_t POSE_SOURCE = 0x80323400u;
constexpr uint32_t ANIMATION_LIST = 0x80323500u;
constexpr uint32_t DRAW_BUFFERS = 0x80324000u;
constexpr uint32_t SYNTHETIC_HI = 0x80330000u;

// ---- Synthetic literal rows at the five original table identities ----
// Threshold +0, heap credit +4, primary form +8 and alternate form +12 interleave at stride 0x10.
constexpr uint32_t DISTANCE_ROWS = PLAYER_FIXTURE_ORIGINAL_D_80117DD0;
constexpr uint32_t CREDIT_ROWS = PLAYER_FIXTURE_ORIGINAL_D_80117DD4;
constexpr uint32_t FORM_ROWS = PLAYER_FIXTURE_ORIGINAL_D_80117DD8;
constexpr uint32_t ALTERNATE_ROWS = PLAYER_FIXTURE_ORIGINAL_D_80117DDC;
constexpr uint32_t MAP_ROWS = PLAYER_FIXTURE_ORIGINAL_D_80117DF0;
constexpr uint32_t ROW_STRIDE = 0x10u;
constexpr uint32_t MAP_STRIDE = 4u;
constexpr uint32_t MAP_ROW_COUNT = 3u;
constexpr uint32_t CALLBACK = PLAYER_FIXTURE_CALLBACK;
constexpr uint32_t CONTEXT_CALLBACK = PLAYER_FIXTURE_CALLBACK_CONTEXT + 4u * PLAYER_FIXTURE_CALLBACK_WORD;
constexpr uint32_t CONTEXT_PLAYER = PLAYER_FIXTURE_CALLBACK_CONTEXT + 4u * PLAYER_FIXTURE_PLAYER_WORD;
constexpr uint32_t ROSTER = PLAYER_FIXTURE_ROSTER;
constexpr uint32_t BK_STATE = PLAYER_FIXTURE_BK_STATE;
static_assert(CREDIT_ROWS == DISTANCE_ROWS + 4u, "credit interleaves at +4");
static_assert(FORM_ROWS == DISTANCE_ROWS + 8u, "primary form interleaves at +8");
static_assert(ALTERNATE_ROWS == DISTANCE_ROWS + 12u, "alternate form interleaves at +12");

// One tier's field, including the deliberately seeded tier -1 neighbour. No table extent or clamp is implied.
constexpr uint32_t tier_row(uint32_t field, int32_t tier)
{
    return field + uint32_t(tier) * ROW_STRIDE;
}

// ---- Guest offsets pinned by patches/player_model_layout.h (component view) ----
namespace cf {
constexpr uint32_t POSE = 0x000u;
constexpr uint32_t SELECTOR = 0x00Cu;
constexpr uint32_t DRAWN = 0x010u;
constexpr uint32_t BACKPACK = 0x011u;
constexpr uint32_t ANIMATION = 0x012u;
constexpr uint32_t TOGGLE = 0x013u;
constexpr uint32_t DRAW_ENABLED = 0x017u;
constexpr uint32_t VIEW_OVERRIDE = 0x018u;
constexpr uint32_t SCALE = 0x01Cu;
constexpr uint32_t EXTRA_SOURCE = 0x02Cu;
constexpr uint32_t DRAW_OFFSET = 0x044u;
constexpr uint32_t RADIUS = 0x074u;
constexpr uint32_t ACTION_VALUE = 0x078u;
constexpr uint32_t VALUE_REQUEST = 0x07Cu;
constexpr uint32_t BYTE_VALUE = 0x080u;
constexpr uint32_t BYTE_REQUEST = 0x081u;
constexpr uint32_t ACTION_SERVICE = 0x084u;
constexpr uint32_t SECONDARY = 0x0A2u;
constexpr uint32_t ROTATION_OVERRIDE_ENABLED = 0x0C4u;
constexpr uint32_t ROTATION_OVERRIDE = 0x0C8u;
constexpr uint32_t INSTALLED = 0x10Cu;
constexpr uint32_t PENDING = 0x110u;
constexpr uint32_t TIMER = 0x114u;
}  // namespace cf
constexpr uint32_t PLAYER_COMPONENT = 0x50u;
constexpr uint32_t PLAYER_SLOT = PLAYER_FIXTURE_ROSTER_SLOT_OFFSET;

// ---- Literal resources, selectors and maps ----
constexpr uint32_t FORM_MINUS1 = 0x611u;         // not a BK table resource
constexpr uint32_t FORM_TIER0 = 0x62Au;          // BK table resource
constexpr uint32_t FORM_TIER1 = 0x62Bu;          // BK table resource
constexpr uint32_t ALTERNATE_MINUS1 = 0x612u;
constexpr uint32_t ALTERNATE_TIER0 = 0x838u;
constexpr uint32_t ALTERNATE_TIER1 = 0x839u;
constexpr uint32_t CREDIT_MINUS1 = 0x10u;
constexpr uint32_t CREDIT_TIER0 = 0x100u;
constexpr uint32_t CREDIT_TIER1 = 0xFFFFFFC0u;   // signed -0x40
constexpr uint32_t OLD_RESOURCE = 0x555u;        // not a BK table resource
constexpr uint32_t OLD_PENDING = 0x666u;
constexpr uint32_t FRESH_RESOURCE = 0x777u;
constexpr uint32_t LATE_RESOURCE = 0x888u;
constexpr uint32_t ALIAS_SELECTOR = 0x607u;
constexpr uint32_t PLAIN_SELECTOR = 0x123u;
constexpr uint32_t MAP_FAR = 0x10u;              // row 0: tier 1
constexpr uint32_t MAP_NEAR = 0x20u;             // row 1: tier 0
constexpr uint32_t MAP_MISSING = 0x77u;          // reaches the explicit -1 sentinel row, tier -1
constexpr uint32_t FIXED_DISTANCE_BITS = 0x42480000u;  // 50.0f
constexpr uint32_t ABOVE_FIXED_BITS = 0x42480001u;     // the next float above 50.0f
constexpr const char* PENDING_DIAGNOSTIC = "readiness-false selection: pending resource is not the tier 0 form 0x62A";

// ---- Literal BK identities: roster slot 1, view 2, phase 3 (bk_pipeline.h player slot domain) ----
constexpr uint32_t PLAYER_SLOT_INDEX = 1u;
constexpr uint32_t PLAYER_BIRTH = 2u;            // slot + 1
constexpr uint32_t VIEW = 2u;
constexpr uint32_t PHASE = 3u;
constexpr uint32_t INVALID_PHASE = 9u;           // beyond the seven phases
constexpr uint32_t OTHER_VIEW = 1u;
constexpr uint32_t BODY_ID = 0x20E8D100u;        // 0x20E8C000 + (2 * 7 + 3) * 256
constexpr uint32_t BACKPACK_ID = 0x20E8ED00u;    // + attachment 1 * 0x1C00
constexpr uint32_t NESTED_ID = 0x20E90900u;      // + attachment 2 * 0x1C00
constexpr uint32_t BODY_ROUTE = 0x00020100u;     // 0x100 | base 0 | birth << 16

// ---- Placement: synthetic ranges disjoint from the loaded image, linked state and each other ----
struct Range {
    uint32_t address;
    uint32_t bytes;
};
struct Initializer {
    uint32_t address;
    uint32_t word;
};
constexpr Range state_ranges[] = PLAYER_FIXTURE_STATE_RANGES;
constexpr Initializer initializers[] = PLAYER_FIXTURE_INITIALIZERS;

constexpr bool overlaps(uint32_t a, uint32_t a_bytes, uint32_t b, uint32_t b_bytes)
{
    return uint64_t(a) < uint64_t(b) + b_bytes && uint64_t(b) < uint64_t(a) + a_bytes;
}

constexpr bool clear_of_linked(uint32_t address, uint32_t bytes)
{
    if (overlaps(address, bytes, PLAYER_FIXTURE_IMAGE_ORIGIN, PLAYER_FIXTURE_IMAGE_BYTES)) {
        return false;
    }
    for (const Range& range : state_ranges) {
        if (overlaps(address, bytes, range.address, range.bytes)) {
            return false;
        }
    }
    return true;
}

constexpr uint32_t TABLE_LO = tier_row(DISTANCE_ROWS, -1);
constexpr uint32_t TABLE_HI = MAP_ROWS + MAP_ROW_COUNT * MAP_STRIDE;
constexpr uint32_t CONTEXT_HI = CONTEXT_PLAYER + 4u;
constexpr uint32_t ROSTER_HI = ROSTER + 4u * PLAYER_FIXTURE_ROSTER_SLOTS;
static_assert(PLAYER_FIXTURE_IMAGE_ORIGIN >= KSEG0, "image inside KSEG0");
static_assert(uint64_t(PLAYER_FIXTURE_IMAGE_ORIGIN) + PLAYER_FIXTURE_IMAGE_BYTES <= uint64_t(KSEG0) + RAM_BYTES,
    "image inside fixture RAM");
static_assert(SYNTHETIC_HI <= 0x80800000u, "synthetic player words lie where the BK helpers may read them");
static_assert(clear_of_linked(SYNTHETIC_LO, SYNTHETIC_HI - SYNTHETIC_LO), "synthetic objects clear of image/state");
static_assert(clear_of_linked(TABLE_LO, TABLE_HI - TABLE_LO), "synthetic table rows clear of image/state");
static_assert(clear_of_linked(PLAYER_FIXTURE_CALLBACK_CONTEXT, CONTEXT_HI - PLAYER_FIXTURE_CALLBACK_CONTEXT),
    "draw context clear of image/state");
static_assert(clear_of_linked(ROSTER, ROSTER_HI - ROSTER), "roster clear of image/state");
static_assert(clear_of_linked(GUARD_LOW, GUARD_HIGH - GUARD_LOW), "stack and guards clear of image/state");
static_assert(TABLE_HI <= PLAYER_FIXTURE_CALLBACK_CONTEXT, "tables below the draw context");
static_assert(CONTEXT_HI <= ROSTER, "draw context below the roster");
static_assert(ROSTER_HI <= SYNTHETIC_LO, "roster below the synthetic objects");
static_assert(SYNTHETIC_HI <= GUARD_LOW, "synthetic objects below the stack guard");

// ---- Word-swapped RAM ----
std::vector<uint8_t> ram;
uint8_t* R = nullptr;

struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void req(bool ok, const std::string& why)
{
    if (!ok) {
        throw Fail(why);
    }
}

std::string hex(uint32_t value)
{
    char text[16];
    std::snprintf(text, sizeof text, "%08X", unsigned(value));
    return text;
}

gpr G(uint32_t value)
{
    return gpr(int64_t(int32_t(value)));
}

// A sign-extended guest address after a 64-bit range and alignment check.
gpr guest(uint32_t address, uint32_t width)
{
    const bool inside = address >= KSEG0 && uint64_t(address) - KSEG0 + width <= RAM_BYTES;
    req(inside && address % width == 0u, "guest access outside fixture RAM or misaligned at " + hex(address));
    return G(address);
}

uint32_t rw(uint32_t address)
{
    uint8_t* rdram = R;
    return uint32_t(MEM_W(0, guest(address, 4u)));
}

void wr(uint32_t address, uint32_t value)
{
    uint8_t* rdram = R;
    MEM_W(0, guest(address, 4u)) = int32_t(value);
}

void wh(uint32_t address, uint32_t value)
{
    uint8_t* rdram = R;
    MEM_H(0, guest(address, 2u)) = int16_t(uint16_t(value));
}

uint32_t rb(uint32_t address)
{
    uint8_t* rdram = R;
    return uint32_t(MEM_BU(0, guest(address, 1u)));
}

void wb(uint32_t address, uint32_t value)
{
    uint8_t* rdram = R;
    MEM_B(0, guest(address, 1u)) = int8_t(uint8_t(value));
}

uint32_t bits(float value)
{
    uint32_t word;
    std::memcpy(&word, &value, sizeof word);
    return word;
}

float flt(uint32_t word)
{
    float value;
    std::memcpy(&value, &word, sizeof value);
    return value;
}

void wf(uint32_t address, float value)
{
    wr(address, bits(value));
}

void wv(uint32_t address, float x, float y, float z)
{
    wf(address, x);
    wf(address + 4u, y);
    wf(address + 8u, z);
}

// ---- Byte footprints ----
struct Field {
    uint32_t offset;
    uint32_t bytes;
};

std::vector<uint8_t> bytes_at(uint32_t base, uint32_t size)
{
    std::vector<uint8_t> out;
    for (uint32_t i = 0; i < size; ++i) {
        out.push_back(uint8_t(rb(base + i)));
    }
    return out;
}

void only_changed(const std::string& what, uint32_t base, const std::vector<uint8_t>& before,
    std::initializer_list<Field> declared)
{
    for (uint32_t i = 0; i < uint32_t(before.size()); ++i) {
        bool inside = false;
        for (const Field& field : declared) {
            inside = inside || (i >= field.offset && i < field.offset + field.bytes);
        }
        if (inside) {
            continue;
        }
        req(rb(base + i) == before[i], what + " byte +" + hex(i) + " changed outside its declared writes");
    }
}

// ---- Events ----
struct Event {
    std::string name;
    std::vector<uint32_t> words;
};
std::vector<Event> events;
std::vector<std::string> unexpected;

// Native-side anomalies are recorded, never thrown from a double, so the case's own literal assertions decide.
void note(const std::string& what)
{
    unexpected.push_back(what);
}

size_t count(const std::string& name)
{
    size_t found = 0;
    for (const Event& event : events) {
        if (event.name == name) {
            ++found;
        }
    }
    return found;
}

const std::vector<uint32_t>& nth(const std::string& name, size_t index)
{
    for (const Event& event : events) {
        if (event.name != name) {
            continue;
        }
        if (index == 0u) {
            return event.words;
        }
        --index;
    }
    throw Fail("missing event " + name);
}

const std::vector<uint32_t>& one(const std::string& name)
{
    req(count(name) == 1u, "expected exactly one " + name + ", found " + std::to_string(count(name)));
    return nth(name, 0u);
}

void order(const std::vector<std::string>& expected, const std::string& why)
{
    std::vector<std::string> got;
    std::string text;
    for (const Event& event : events) {
        got.push_back(event.name);
        text += event.name + " ";
    }
    req(got == expected, why + ": " + text);
}

void words_at(const std::vector<uint32_t>& got, size_t first, std::initializer_list<uint32_t> expected,
    const std::string& why)
{
    req(got.size() >= first + expected.size(), why + ": only " + std::to_string(got.size()) + " words recorded");
    size_t i = first;
    for (uint32_t want : expected) {
        req(got[i] == want, why + ": word " + std::to_string(i) + " " + hex(got[i]) + " != " + hex(want));
        ++i;
    }
}

void words_equal(const std::vector<uint32_t>& got, std::initializer_list<uint32_t> expected, const std::string& why)
{
    words_at(got, 0u, expected, why);
}

// ---- Scripted service answers and declared component swaps ----
struct Script {
    uint32_t alternate_forms = 0u;
    uint32_t map = 0u;
    uint32_t timer_ready = 1u;
    float distance = 0.0f;
    bool distance_in_f2 = false;
    uint32_t heap = 0u;
    uint32_t ready = 0u;
    uint32_t model_ready = 0u;
    uint32_t a25d0 = 0xA25D0000u;
    uint32_t allocated = 0u;
    uint32_t view = VIEW;
    uint32_t player_view = OTHER_VIEW;
    std::vector<uint32_t> phases;
    uint32_t phase = PHASE;
    uint32_t visible = 1u;
    uint32_t demo = 0u;
    bool nested_draw = false;
};
Script s;

struct Swap {
    std::string service;
    size_t occurrence;
    std::function<void()> effect;
    bool fired;
};
std::vector<Swap> swaps;

// A declared per-case change at one original service boundary, applied after that call's declared writes.
void declare_swap(const std::string& service, size_t occurrence, std::function<void()> effect)
{
    swaps.push_back({service, occurrence, std::move(effect), false});
}

void swap_point(const std::string& service)
{
    const size_t seen = count(service);
    for (Swap& swap : swaps) {
        if (swap.service != service || swap.fired || swap.occurrence + 1u != seen) {
            continue;
        }
        swap.fired = true;
        swap.effect();
    }
}

void publish_component(uint32_t component)
{
    wr(PLAYER + PLAYER_COMPONENT, component);
}

// ---- Contexts ----
using GprMember = gpr recomp_context::*;
using FprMember = fpr recomp_context::*;
const GprMember callee_saved_gprs[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18,
    &recomp_context::r19, &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r30};
const FprMember callee_saved_fprs[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22,
    &recomp_context::f23, &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
const GprMember caller_saved_gprs[] = {&recomp_context::r1, &recomp_context::r2, &recomp_context::r3,
    &recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7, &recomp_context::r8,
    &recomp_context::r9, &recomp_context::r10, &recomp_context::r11, &recomp_context::r12, &recomp_context::r13,
    &recomp_context::r14, &recomp_context::r15, &recomp_context::r24, &recomp_context::r25};
const FprMember caller_saved_fprs[] = {&recomp_context::f0, &recomp_context::f1, &recomp_context::f2,
    &recomp_context::f3, &recomp_context::f4, &recomp_context::f5, &recomp_context::f6, &recomp_context::f7,
    &recomp_context::f8, &recomp_context::f9, &recomp_context::f10, &recomp_context::f11, &recomp_context::f12,
    &recomp_context::f13, &recomp_context::f14, &recomp_context::f15, &recomp_context::f16, &recomp_context::f17,
    &recomp_context::f18, &recomp_context::f19};

// Initialize the caller's FINAL context in place: f_odd addresses this object's own f0 (FR0 mode).
void seed(recomp_context& c, uint32_t sp)
{
    c = recomp_context{};
    uint32_t serial = 0u;
    for (GprMember r : callee_saved_gprs) {
        c.*r = G(0x5A5A0010u + serial);
        ++serial;
    }
    for (FprMember f : callee_saved_fprs) {
        (c.*f).u32l = 0x3F000000u + serial;
        (c.*f).u32h = 0x40000000u + serial;
        ++serial;
    }
    c.r29 = G(sp);
    c.r31 = G(RETURN_ADDRESS);
    c.f_odd = &c.f0.u32h;
    c.status_reg = STATUS;
    c.mips3_float_mode = 0;
}

// Every o32 caller-saved GPR/FPR plus HI/LO. Finite float patterns keep NAN_CHECK quiet; f0 becomes 13.0f.
void poison(recomp_context* c)
{
    uint32_t serial = 0u;
    for (GprMember r : caller_saved_gprs) {
        c->*r = G(0x0BAD0100u + serial);
        ++serial;
    }
    serial = 0u;
    for (FprMember f : caller_saved_fprs) {
        (c->*f).u32l = 0x41500000u + (serial << 8);
        (c->*f).u32h = 0x40A00000u + serial;
        ++serial;
    }
    c->hi = 0x0BAD0000F00D0001ull;
    c->lo = 0x0BAD0000F00D0002ull;
}

std::string preservation_fault(const recomp_context& c, const recomp_context& before)
{
    for (GprMember r : callee_saved_gprs) {
        if (c.*r != before.*r) {
            return "callee-saved GPR changed";
        }
    }
    for (FprMember f : callee_saved_fprs) {
        if ((c.*f).u64 != (before.*f).u64) {
            return "callee-saved FPR changed";
        }
    }
    if (c.r29 != before.r29 || c.r31 != before.r31) {
        return "SP/RA changed";
    }
    if (c.f_odd != &c.f0.u32h || c.mips3_float_mode != 0 || c.status_reg != before.status_reg) {
        return "FR0 mapping or status changed";
    }
    return "";
}

void canaries()
{
    for (uint32_t address = GUARD_LOW; address < GUARD_HIGH; ++address) {
        wb(address, CANARY);
    }
}

// Only the measured concurrent frames and the 16-byte outgoing home may change.
void guards(const std::string& who)
{
    for (uint32_t address = GUARD_LOW; address < STACK - STACK_BYTES; ++address) {
        req(rb(address) == CANARY, who + ": write below the measured concurrent frames at " + hex(address));
    }
    for (uint32_t address = STACK + HOME_BYTES; address < GUARD_HIGH; ++address) {
        req(rb(address) == CANARY, who + ": write above the outgoing home at " + hex(address));
    }
}

// One top-level actual subject call with o32 a0/a1.
uint32_t run(const std::string& who, recomp_func_t* subject, uint32_t a0, uint32_t a1 = 0u)
{
    canaries();
    recomp_context c;
    seed(c, STACK);
    c.r4 = G(a0);
    c.r5 = G(a1);
    const recomp_context before = c;
    subject(R, &c);
    const std::string fault = preservation_fault(c, before);
    req(fault.empty(), who + ": " + fault);
    guards(who);
    return uint32_t(c.r2);
}

// ---- Service plumbing: capture, then record and poison, then declared effects, then the result ----
uint32_t arg(const recomp_context* c, int index)
{
    const gpr registers[4] = {c->r4, c->r5, c->r6, c->r7};
    const gpr value = registers[index];
    if (value != G(uint32_t(value))) {
        note("argument register " + std::to_string(index) + " is not a sign-extended o32 word");
    }
    return uint32_t(value);
}

bool stack_storage(uint32_t address, uint32_t bytes)
{
    return address % 4u == 0u && address >= STACK - STACK_BYTES && uint64_t(address) + bytes <= STACK;
}

bool synthetic_storage(uint32_t address, uint32_t bytes)
{
    return address % 4u == 0u && address >= SYNTHETIC_LO && uint64_t(address) + bytes <= SYNTHETIC_HI;
}

// Fifth and sixth o32 argument words above the callee's 16-byte home.
uint32_t stack_word(const recomp_context* c, uint32_t offset)
{
    const uint32_t address = uint32_t(c->r29) + offset;
    if (!stack_storage(address, 4u)) {
        note("stack argument outside the measured frames at " + hex(address));
        return 0u;
    }
    return rw(address);
}

void enter(uint8_t* rd, recomp_context* c, const char* name, std::vector<uint32_t> words)
{
    const uint32_t sp = uint32_t(c->r29);
    if (rd != R) {
        note(std::string(name) + " received foreign RAM");
    }
    if (c->r29 != G(sp) || sp % 8u != 0u || sp > STACK || sp < STACK - STACK_BYTES) {
        note(std::string(name) + " entered with SP outside the measured bound " + hex(sp));
    }
    if (c->f_odd != &c->f0.u32h || c->mips3_float_mode != 0 || c->status_reg != STATUS) {
        note(std::string(name) + " entered with a changed FR0 mapping or status");
    }
    events.push_back({name, std::move(words)});
    poison(c);
}

void give(recomp_context* c, uint32_t value)
{
    c->r2 = G(value);
}

void append_vector(std::vector<uint32_t>& words, uint32_t address, const char* who)
{
    if (!stack_storage(address, 12u) && !synthetic_storage(address, 12u)) {
        note(std::string(who) + " vector outside fixture storage at " + hex(address));
        words.insert(words.end(), {0u, 0u, 0u});
        return;
    }
    for (uint32_t i = 0; i < 12u; i += 4u) {
        words.push_back(rw(address + i));
    }
}

// Declared vector outputs go only to subject stack locals.
void write_vector(uint32_t address, uint32_t x, uint32_t y, uint32_t z, const char* who)
{
    if (!stack_storage(address, 12u)) {
        note(std::string(who) + " output outside the subject frames at " + hex(address));
        return;
    }
    wr(address, x);
    wr(address + 4u, y);
    wr(address + 8u, z);
}

// ---- BK state views (host-safe shared u32 layout) ----
#define BK_FIELD(field) offsetof(TooieBkState, field)
#define BK_OWNER(field) (offsetof(TooieBkState, owner) + offsetof(TooieBkOwner, field))
#define BK_DIAGNOSTIC(field) (offsetof(TooieBkState, diagnostics) + offsetof(TooieBkDiagnostics, field))

uint32_t bk_word(size_t offset)
{
    return rw(BK_STATE + uint32_t(offset));
}

struct BkView {
    uint32_t current_id;
    uint32_t kind;
    uint32_t birth;
    uint32_t view;
    uint32_t phase;
    uint32_t base_attachment;
    uint32_t attachments;
    uint32_t own_draw_pending;
    uint32_t owner_id;
    uint32_t body_route;
    uint32_t draw_depth;
    uint32_t scope_depth;
    uint32_t attachment_token;
};
constexpr size_t BK_WORDS = 13u;
const BkView IDLE = {};

std::vector<uint32_t> bk_snapshot()
{
    return {
        bk_word(BK_FIELD(cur_drawn_model_transform_id)),
        bk_word(BK_OWNER(kind)),
        bk_word(BK_OWNER(birth)),
        bk_word(BK_OWNER(view)),
        bk_word(BK_OWNER(phase)),
        bk_word(BK_OWNER(base_attachment)),
        bk_word(BK_OWNER(attachments)),
        bk_word(BK_OWNER(own_draw_pending)),
        bk_word(BK_OWNER(id)),
        bk_word(BK_FIELD(body_route)),
        bk_word(BK_FIELD(draw_depth)),
        bk_word(BK_FIELD(scope_depth)),
        bk_word(BK_FIELD(attachment_token)),
    };
}

void expect_bk(const std::vector<uint32_t>& got, size_t first, const BkView& want, const std::string& why)
{
    const uint32_t expected[BK_WORDS] = {want.current_id, want.kind, want.birth, want.view, want.phase,
        want.base_attachment, want.attachments, want.own_draw_pending, want.owner_id, want.body_route,
        want.draw_depth, want.scope_depth, want.attachment_token};
    const char* const fields[BK_WORDS] = {"current id", "owner kind", "birth", "view", "phase", "base attachment",
        "attachments", "own draw pending", "owner id", "body route", "draw depth", "scope depth", "attachment token"};
    req(got.size() >= first + BK_WORDS, why + ": missing BK snapshot");
    for (size_t i = 0; i < BK_WORDS; ++i) {
        req(got[first + i] == expected[i], why + ": " + fields[i] + " " + hex(got[first + i]) + " != " + hex(expected[i]));
    }
}

// ---- The recording forwarder around the actual DE448 begin/end helpers ----
// Each helper runs at the caller's own SP in a fresh final context and returns before the next starts. The native
// forwarder allocates no guest frame, writes no BK state and executes no DE448/model/graph algorithm.
uint32_t guest_helper(const char* who, recomp_func_t* helper, uint32_t sp, uint32_t a0, uint32_t a1)
{
    recomp_context c;
    seed(c, sp);
    c.r4 = G(a0);
    c.r5 = G(a1);
    const recomp_context before = c;
    helper(R, &c);
    const std::string fault = preservation_fault(c, before);
    if (!fault.empty()) {
        note(std::string(who) + ": " + fault);
    }
    return uint32_t(c.r2);
}

void forward_draw(const std::string& label, uint32_t sp, uint32_t position, uint32_t model, bool nested)
{
    const uint32_t token = guest_helper("tooie_bk_de448_begin", candidate::tooie_bk_de448_begin, sp, position, model);
    std::vector<uint32_t> begun = bk_snapshot();
    begun.push_back(token);
    events.push_back({label + ":begin", begun});
    if (nested) {
        forward_draw("NESTED", sp, position, NESTED_MODEL, false);
    }
    guest_helper("tooie_bk_de448_end", candidate::tooie_bk_de448_end, sp, token, DRAW_BUFFERS);
    events.push_back({label + ":end", bk_snapshot()});
}

const std::vector<uint8_t>& image()
{
    static const std::vector<uint8_t> bytes = [] {
        std::ifstream file(PLAYER_FIXTURE_IMAGE_PATH, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }();
    return bytes;
}
}  // namespace pf

using namespace pf;
#define SERVICE(name) extern "C" void name(uint8_t* rd, recomp_context* c)

// ---- Resource, heap and timer services ----
SERVICE(func_8009EA2C)
{
    enter(rd, c, "9EA2C", {});
    give(c, s.alternate_forms);
}

SERVICE(func_800EA05C)
{
    enter(rd, c, "EA05C", {});
    give(c, s.map);
}

SERVICE(func_80093F7C)
{
    const uint32_t player = arg(c, 0);
    const uint32_t flag = arg(c, 1);
    enter(rd, c, "93F7C", {player, flag});
    give(c, RESOLVED_MODEL);
}

SERVICE(func_800D90A4)
{
    const uint32_t timer = arg(c, 0);
    enter(rd, c, "D90A4", {timer});
    give(c, s.timer_ready);
}

SERVICE(func_800E3980)
{
    const uint32_t camera = arg(c, 0);
    enter(rd, c, "E3980", {camera});
    write_vector(camera, bits(40.0f), bits(50.0f), bits(60.0f), "E3980 camera");
}

// Float result in f0; the negative ABI mode answers in f2 instead.
SERVICE(func_800EEAD4)
{
    const uint32_t position = arg(c, 0);
    const uint32_t camera = arg(c, 1);
    enter(rd, c, "EEAD4", {position, camera});
    if (s.distance_in_f2) {
        c->f2.u32l = bits(s.distance);
    } else {
        c->f0.u32l = bits(s.distance);
    }
}

SERVICE(func_800E4BB8)
{
    const uint32_t resource = arg(c, 0);
    enter(rd, c, "E4BB8", {resource});
}

SERVICE(func_800E488C)
{
    const uint32_t resource = arg(c, 0);
    enter(rd, c, "E488C", {resource});
    give(c, s.ready);
}

SERVICE(func_8001BDAC)
{
    const uint32_t heap_free = arg(c, 0);
    const uint32_t flag = arg(c, 1);
    enter(rd, c, "1BDAC", {heap_free, flag});
    if (stack_storage(heap_free, 4u)) {
        wr(heap_free, s.heap);
    } else {
        note("1BDAC heap output outside the subject frames at " + hex(heap_free));
    }
}

SERVICE(func_800D70F8)
{
    const uint32_t resource = arg(c, 0);
    const uint32_t flag = arg(c, 1);
    enter(rd, c, "D70F8", {resource, flag});
    swap_point("D70F8");
}

// The ordinary resource word is recorded even though a public declaration spells the callee void.
SERVICE(func_800D6CEC)
{
    const uint32_t resource = arg(c, 0);
    enter(rd, c, "D6CEC", {resource});
}

SERVICE(func_80100E18)
{
    const uint32_t handle = arg(c, 0);
    enter(rd, c, "100E18", {handle});
    swap_point("100E18");
}

SERVICE(func_800B26F0)
{
    const uint32_t model = arg(c, 0);
    enter(rd, c, "B26F0", {model});
    give(c, s.model_ready);
}

SERVICE(func_800A25D0)
{
    const uint32_t player = arg(c, 0);
    enter(rd, c, "A25D0", {player});
    swap_point("A25D0");
    give(c, s.a25d0);
}

SERVICE(func_80100D24)
{
    const uint32_t model = arg(c, 0);
    const uint32_t resource = arg(c, 1);
    const uint32_t ready = arg(c, 2);
    const uint32_t word = arg(c, 3);
    const uint32_t fifth = stack_word(c, 0x10u);
    const uint32_t sixth = stack_word(c, 0x14u);
    enter(rd, c, "100D24", {model, resource, ready, word, fifth, sixth});
    swap_point("100D24");
    give(c, s.allocated);
}

// ---- Draw, camera, animation and appearance services ----
SERVICE(func_80093AB8)
{
    const uint32_t player = arg(c, 0);
    const uint32_t word = arg(c, 1);
    enter(rd, c, "93AB8", {player, word});
}

SERVICE(func_800A89F8)
{
    enter(rd, c, "A89F8", {});
    give(c, s.view);
}

SERVICE(func_800EB854)
{
    enter(rd, c, "EB854", {});
    uint32_t phase = s.phase;
    if (!s.phases.empty()) {
        phase = s.phases.front();
        s.phases.erase(s.phases.begin());
    }
    give(c, phase);
}

SERVICE(func_800A4C68)
{
    const uint32_t player = arg(c, 0);
    enter(rd, c, "A4C68", {player});
    give(c, s.player_view);
}

// Request flags are snapshotted from the current component to prove clear-before-call.
SERVICE(func_800A7108)
{
    const uint32_t service = arg(c, 0);
    const uint32_t value = arg(c, 1);
    const uint32_t component = rw(PLAYER + PLAYER_COMPONENT);
    const uint32_t value_request = rb(component + cf::VALUE_REQUEST);
    const uint32_t byte_request = rb(component + cf::BYTE_REQUEST);
    enter(rd, c, "A7108", {service, value, value_request, byte_request});
}

SERVICE(func_800A7130)
{
    const uint32_t service = arg(c, 0);
    const uint32_t value = arg(c, 1);
    const uint32_t component = rw(PLAYER + PLAYER_COMPONENT);
    const uint32_t value_request = rb(component + cf::VALUE_REQUEST);
    const uint32_t byte_request = rb(component + cf::BYTE_REQUEST);
    enter(rd, c, "A7130", {service, value, value_request, byte_request});
}

SERVICE(func_8009216C)
{
    const uint32_t player = arg(c, 0);
    const uint32_t position = arg(c, 1);
    const uint32_t rotation = arg(c, 2);
    enter(rd, c, "9216C", {player, position, rotation});
    write_vector(position, bits(1.0f), bits(2.0f), bits(3.0f), "9216C position");
    write_vector(rotation, bits(0.25f), bits(0.5f), bits(0.75f), "9216C rotation");
    swap_point("9216C");
}

SERVICE(func_800EE7F8)
{
    const uint32_t destination = arg(c, 0);
    const uint32_t source = arg(c, 1);
    std::vector<uint32_t> copied;
    append_vector(copied, source, "EE7F8 source");
    enter(rd, c, "EE7F8", {destination, source});
    write_vector(destination, copied[0], copied[1], copied[2], "EE7F8 copy");
}

SERVICE(func_800EF04C)
{
    const uint32_t destination = arg(c, 0);
    const uint32_t source = arg(c, 1);
    std::vector<uint32_t> left;
    std::vector<uint32_t> right;
    append_vector(left, destination, "EF04C destination");
    append_vector(right, source, "EF04C source");
    enter(rd, c, "EF04C", {destination, source});
    const uint32_t x = bits(flt(left[0]) + flt(right[0]));
    const uint32_t y = bits(flt(left[1]) + flt(right[1]));
    const uint32_t z = bits(flt(left[2]) + flt(right[2]));
    write_vector(destination, x, y, z, "EF04C sum");
}

SERVICE(func_800E3E8C)
{
    const uint32_t position = arg(c, 0);
    const uint32_t radius = arg(c, 1);
    std::vector<uint32_t> words = {position, radius};
    append_vector(words, position, "E3E8C position");
    enter(rd, c, "E3E8C", words);
    give(c, s.visible);
}

SERVICE(tooie_demo_animation_prepare)
{
    enter(rd, c, "DEMO_ANIM", {arg(c, 0)});
    req(rw(PLAYER_FIXTURE_DEMO_RENDER_ONLY) == 1u, "animation preparation under extra-demo scope");
}

SERVICE(func_800A9CAC)
{
    enter(rd, c, "A9CAC", {});
    give(c, s.demo);
}

SERVICE(func_80092B04)
{
    const uint32_t player = arg(c, 0);
    const uint32_t flag = arg(c, 1);
    enter(rd, c, "92B04", {player, flag});
    give(c, MODEL);
}

SERVICE(func_8008CA98)
{
    const uint32_t player = arg(c, 0);
    enter(rd, c, "8CA98", {player});
}

SERVICE(func_800B27E0)
{
    const uint32_t model = arg(c, 0);
    enter(rd, c, "B27E0", {model});
    give(c, B27E0_RESULT);
}

SERVICE(baanim_getAnimCtrlPtr)
{
    const uint32_t player = arg(c, 0);
    enter(rd, c, "anim_ctrl", {player});
    give(c, ANIM_CTRL);
}

SERVICE(func_8008AEDC)
{
    const uint32_t control = arg(c, 0);
    enter(rd, c, "8AEDC", {control});
    swap_point("8AEDC");
    give(c, AEDC_RESULT);
}

SERVICE(func_8008C200)
{
    const uint32_t pose = arg(c, 0);
    const uint32_t saved = arg(c, 1);
    const uint32_t latest = arg(c, 2);
    enter(rd, c, "8C200", {pose, saved, latest});
    swap_point("8C200");
}

SERVICE(func_800A06E8)
{
    const uint32_t player = arg(c, 0);
    enter(rd, c, "A06E8", {player});
}

// Three float words follow the destination pointer in a1/a2/a3.
SERVICE(func_800EFA4C)
{
    const uint32_t destination = arg(c, 0);
    const uint32_t x = arg(c, 1);
    const uint32_t y = arg(c, 2);
    const uint32_t z = arg(c, 3);
    enter(rd, c, "EFA4C", {destination, x, y, z});
    write_vector(destination, x, y, z, "EFA4C vector");
}

SERVICE(func_800DF4CC)
{
    const uint32_t transform = arg(c, 0);
    enter(rd, c, "DF4CC", {transform});
}

SERVICE(func_80100A74)
{
    const uint32_t handle = arg(c, 0);
    const uint32_t flag = arg(c, 1);
    enter(rd, c, "100A74", {handle, flag});
    give(c, ANIMATION_DATA);
}

SERVICE(func_800DF818)
{
    const uint32_t data = arg(c, 0);
    enter(rd, c, "DF818", {data});
}

SERVICE(func_800AE080)
{
    const uint32_t pose = arg(c, 0);
    enter(rd, c, "AE080", {pose});
    give(c, POSE_SOURCE);
}

SERVICE(func_800DF72C)
{
    const uint32_t source = arg(c, 0);
    enter(rd, c, "DF72C", {source});
}

// Publishes the received callback/player words only; the callback body is never called.
SERVICE(func_800DF47C)
{
    const uint32_t callback = arg(c, 0);
    const uint32_t player = arg(c, 1);
    enter(rd, c, "DF47C", {callback, player});
    wr(CONTEXT_CALLBACK, callback);
    wr(CONTEXT_PLAYER, player);
}

SERVICE(func_800923A8)
{
    const uint32_t player = arg(c, 0);
    const uint32_t mode = arg(c, 1);
    enter(rd, c, "923A8", {player, mode});
}

SERVICE(func_80100AC4)
{
    const uint32_t handle = arg(c, 0);
    enter(rd, c, "100AC4", {handle});
    give(c, ANIMATION_LIST);
}

SERVICE(func_800DF720)
{
    const uint32_t list = arg(c, 0);
    enter(rd, c, "DF720", {list});
}

SERVICE(func_800DF440)
{
    const uint32_t word = arg(c, 0);
    enter(rd, c, "DF440", {word});
}

// ---- The two component boundaries ----
// DE448: position a0, rotation a1, scale bits a2, extra a3, model at SP+16.
SERVICE(func_800DE448)
{
    const uint32_t position = arg(c, 0);
    const uint32_t rotation = arg(c, 1);
    const uint32_t scale = arg(c, 2);
    const uint32_t extra = arg(c, 3);
    const uint32_t model = stack_word(c, 0x10u);
    std::vector<uint32_t> words = {position, rotation, scale, extra, model};
    append_vector(words, position, "DE448 position");
    append_vector(words, rotation, "DE448 rotation");
    append_vector(words, extra, "DE448 extra");
    enter(rd, c, "DE448", words);
    forward_draw("DE448", uint32_t(c->r29), position, model, false);
}

// Backpack: player a0, position a1, rotation a2, scale bits a3, extra at SP+16; then BK state at entry.
constexpr size_t BACKPACK_STATE = 5u;
SERVICE(_babackpack_entrypoint_3)
{
    const uint32_t player = arg(c, 0);
    const uint32_t position = arg(c, 1);
    const uint32_t rotation = arg(c, 2);
    const uint32_t scale = arg(c, 3);
    const uint32_t extra = stack_word(c, 0x10u);
    std::vector<uint32_t> words = {player, position, rotation, scale, extra};
    const std::vector<uint32_t> state = bk_snapshot();
    words.insert(words.end(), state.begin(), state.end());
    enter(rd, c, "BACKPACK", words);
    forward_draw("BACKPACK", uint32_t(c->r29), position, BACKPACK_MODEL, s.nested_draw);
}

namespace pf {
// ---- Literal setup ----
std::vector<uint8_t> frozen_tables;

void map_row(uint32_t index, uint32_t map, uint32_t tier)
{
    wh(MAP_ROWS + index * MAP_STRIDE, map);
    wh(MAP_ROWS + index * MAP_STRIDE + 2u, tier);
}

void seed_tables()
{
    wf(tier_row(DISTANCE_ROWS, 0), 100.0f);
    wf(tier_row(DISTANCE_ROWS, 1), 200.0f);
    wr(tier_row(CREDIT_ROWS, -1), CREDIT_MINUS1);
    wr(tier_row(CREDIT_ROWS, 0), CREDIT_TIER0);
    wr(tier_row(CREDIT_ROWS, 1), CREDIT_TIER1);
    wr(tier_row(FORM_ROWS, -1), FORM_MINUS1);
    wr(tier_row(FORM_ROWS, 0), FORM_TIER0);
    wr(tier_row(FORM_ROWS, 1), FORM_TIER1);
    wr(tier_row(ALTERNATE_ROWS, -1), ALTERNATE_MINUS1);
    wr(tier_row(ALTERNATE_ROWS, 0), ALTERNATE_TIER0);
    wr(tier_row(ALTERNATE_ROWS, 1), ALTERNATE_TIER1);
    map_row(0u, MAP_FAR, 1u);
    map_row(1u, MAP_NEAR, 0u);
    map_row(2u, 0xFFFFu, 0xFFFFu);  // explicit -1 map sentinel with tier -1
}

void freeze_tables()
{
    frozen_tables = bytes_at(TABLE_LO, TABLE_HI - TABLE_LO);
}

// The loaded image must already hold every generated initializer. The extractor binds tooie_bk_state's image bytes to
// its current linked ELF bytes; here only the typed first-use words this fixture depends on are asserted.
void linked_initializers()
{
    for (const Initializer& initializer : initializers) {
        const uint32_t got = rw(initializer.address);
        req(got == initializer.word, "linked initializer at " + hex(initializer.address) + " is " + hex(got));
    }
    req(rw(BK_STATE) == TOOIE_BK_MAGIC, "tooie_bk_state magic initializer");
    req(rw(BK_STATE + 4u) == TOOIE_BK_LAYOUT, "tooie_bk_state layout initializer");
    // First use: the thirteen snapshot words start idle (no owner, route, depth or token) and the two diagnostics this
    // fixture counts start at zero.
    expect_bk(bk_snapshot(), 0u, IDLE, "tooie_bk_state first-use initializer");
    req(bk_word(BK_DIAGNOSTIC(late_closes)) == 0u, "tooie_bk_state late_closes initializer");
    req(bk_word(BK_DIAGNOSTIC(player_untagged)) == 0u, "tooie_bk_state player_untagged initializer");
}

void fresh()
{
    ram.assign(RAM_BYTES, 0);
    R = ram.data();
    events.clear();
    unexpected.clear();
    swaps.clear();
    s = Script{};
    const std::vector<uint8_t>& bytes = image();
    req(bytes.size() == PLAYER_FIXTURE_IMAGE_BYTES, "pinned image copy present with its bound size");
    for (size_t i = 0; i < bytes.size(); ++i) {
        wb(PLAYER_FIXTURE_IMAGE_ORIGIN + uint32_t(i), bytes[i]);
    }
    linked_initializers();
    seed_tables();
    freeze_tables();
    wr(PLAYER + PLAYER_COMPONENT, COMPONENT_A);
    wr(PLAYER + PLAYER_SLOT, PLAYER_SLOT_INDEX);
}

void bind_roster()
{
    wr(ROSTER + 4u * PLAYER_SLOT_INDEX, PLAYER);
}

void draw_component(uint32_t component)
{
    wh(component + cf::POSE, 0x0042u);
    wh(component + cf::SELECTOR, PLAIN_SELECTOR);
    wb(component + cf::DRAWN, 1u);
    wb(component + cf::DRAW_ENABLED, 1u);
    wf(component + cf::SCALE, 2.0f);
    wv(component + cf::EXTRA_SOURCE, 7.0f, 8.0f, 9.0f);
    wv(component + cf::DRAW_OFFSET, 10.0f, 20.0f, 30.0f);
    wf(component + cf::RADIUS, 4.0f);
}

void distance_setup(uint32_t selector, uint32_t installed, uint32_t pending)
{
    wh(COMPONENT_A + cf::SELECTOR, selector);
    wr(COMPONENT_A + cf::INSTALLED, installed);
    wr(COMPONENT_A + cf::PENDING, pending);
    wf(COMPONENT_A + cf::TIMER, 1.0f);
    wv(POSITION, 5.0f, 6.0f, 7.0f);
}

void settle()
{
    if (!unexpected.empty()) {
        throw Fail("unexpected boundary use: " + unexpected.front());
    }
    for (const Swap& swap : swaps) {
        req(swap.fired, "declared component swap at " + swap.service + " did not fire");
    }
    only_changed("synthetic tables", TABLE_LO, frozen_tables, {});
}

// The already-drawn path from the view query through the DE448 boundary.
std::vector<std::string> drawn_prefix(std::initializer_list<const char*> tail, bool demo_query = false)
{
    std::vector<std::string> names = {"A89F8", "A4C68", "9216C", "EE7F8", "EF04C", "EF04C", "E3E8C", "92B04",
        "A06E8", "AE080", "DF72C", "DF47C", "923A8", "100AC4", "DF720", "DF440", "DE448"};
    if (demo_query) {
        names.insert(names.begin() + 7, "A9CAC");  // the ordinary invisible draw's demo query follows E3E8C
    }
    for (const char* name : tail) {
        names.push_back(name);
    }
    return names;
}

// The 94070 timer/camera/distance prefix: subject timer word, camera local and the draw position.
void distance_prefix(const std::string& why)
{
    words_equal(one("D90A4"), {COMPONENT_A + cf::TIMER}, why + ": timer word");
    const uint32_t camera = one("E3980")[0];
    req(stack_storage(camera, 12u), why + ": camera vector is a subject local");
    words_equal(one("EEAD4"), {POSITION, camera}, why + ": distance from the position to the camera");
}

// ---- 1. Form lookup and initial selector ----
void case_form_lookup()
{
    fresh();
    s.alternate_forms = 0u;
    req(run("93F30(-1)", candidate::func_80093F30, 0xFFFFFFFFu) == FORM_MINUS1, "tier -1 primary form from its row");
    s.alternate_forms = 7u;
    req(run("93F30(-1)", candidate::func_80093F30, 0xFFFFFFFFu) == ALTERNATE_MINUS1, "nonzero 9EA2C picks the alternate");
    s.alternate_forms = 1u;
    req(run("93F30(0)", candidate::func_80093F30, 0u) == ALTERNATE_TIER0, "tier 0 alternate form");
    s.alternate_forms = 0u;
    req(run("93F30(1)", candidate::func_80093F30, 1u) == FORM_TIER1, "tier 1 primary form");
    order({"9EA2C", "9EA2C", "9EA2C", "9EA2C"}, "one form-column query per lookup");
    settle();
}

void case_initial_selector()
{
    // Argument and component selector 0x607 with map tier 1: the actual BK helper selects tier 0.
    fresh();
    wh(COMPONENT_A + cf::SELECTOR, ALIAS_SELECTOR);
    s.map = MAP_FAR;
    s.alternate_forms = 1u;
    s.allocated = 0x00ABCDEFu;
    run("93FD4 alias", candidate::func_80093FD4, PLAYER, ALIAS_SELECTOR);
    order({"EA05C", "9EA2C", "93F7C", "D70F8", "B26F0", "A25D0", "100D24"}, "map lookup, form lookup and install");
    req(rw(COMPONENT_A + cf::INSTALLED) == ALTERNATE_TIER0, "map tier 1 becomes the tier 0 alternate form");
    words_equal(one("D70F8"), {ALTERNATE_TIER0, 1u}, "installed form loaded with flag 1");
    words_equal(one("100D24"), {RESOLVED_MODEL, ALTERNATE_TIER0, 0u, 0xA25D0000u, 0u, 0u}, "zero readiness stays 0");
    req(rb(COMPONENT_A + cf::ANIMATION) == 0xEFu, "allocated handle low byte stored");
    settle();

    // A nonalias component selector keeps map tier 1 although the argument is still 0x607.
    fresh();
    wh(COMPONENT_A + cf::SELECTOR, PLAIN_SELECTOR);
    s.map = MAP_FAR;
    run("93FD4 nonalias component", candidate::func_80093FD4, PLAYER, ALIAS_SELECTOR);
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER1, "nonalias component keeps the tier 1 form");
    words_equal(one("D70F8"), {FORM_TIER1, 1u}, "tier 1 form loaded");
    settle();

    // A missing map stops at the explicit -1 sentinel and uses its tier -1.
    fresh();
    wh(COMPONENT_A + cf::SELECTOR, ALIAS_SELECTOR);
    s.map = MAP_MISSING;
    run("93FD4 missing map", candidate::func_80093FD4, PLAYER, ALIAS_SELECTOR);
    order({"EA05C", "9EA2C", "93F7C", "D70F8", "B26F0", "A25D0", "100D24"}, "sentinel lookup and install");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_MINUS1, "missing map uses the sentinel's tier -1 form");
    settle();

    // A nonalias argument installs zero without the map lookup. No v0 is defined, so none is asserted.
    fresh();
    wh(COMPONENT_A + cf::SELECTOR, ALIAS_SELECTOR);
    wr(COMPONENT_A + cf::PENDING, OLD_PENDING);
    const std::vector<uint8_t> before = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("93FD4 nonalias argument", candidate::func_80093FD4, PLAYER, 0x606u);
    order({}, "zero install needs no service");
    req(rw(COMPONENT_A + cf::INSTALLED) == 0u, "installed resource is zero");
    req(rw(COMPONENT_A + cf::PENDING) == 0u, "pending resource cleared");
    only_changed("component A", COMPONENT_A, before, {{cf::INSTALLED, 4u}, {cf::PENDING, 4u}});
    settle();
}

// ---- 2. Install with declared fresh-component swaps, and zero install ----
void case_install()
{
    fresh();
    wr(COMPONENT_A + cf::INSTALLED, OLD_RESOURCE);
    wb(COMPONENT_A + cf::ANIMATION, 0x11u);
    wr(COMPONENT_A + cf::PENDING, OLD_PENDING);
    wf(COMPONENT_A + cf::TIMER, 7.5f);
    wr(COMPONENT_B + cf::INSTALLED, FRESH_RESOURCE);
    wb(COMPONENT_B + cf::ANIMATION, 0xFEu);
    wr(COMPONENT_C + cf::INSTALLED, 0x999u);
    wb(COMPONENT_C + cf::ANIMATION, 0x33u);
    wr(COMPONENT_C + cf::PENDING, 0x444u);
    wf(COMPONENT_C + cf::TIMER, 2.5f);
    wb(COMPONENT_D + cf::ANIMATION, 0x55u);
    s.model_ready = 7u;
    s.a25d0 = 0xA25D0FF0u;
    s.allocated = 0x12345678u;
    declare_swap("D70F8", 0u, [] { publish_component(COMPONENT_B); });
    declare_swap("100E18", 0u, [] { publish_component(COMPONENT_C); });
    declare_swap("A25D0", 0u, [] { wr(COMPONENT_C + cf::INSTALLED, LATE_RESOURCE); });
    declare_swap("100D24", 0u, [] { publish_component(COMPONENT_D); });
    const std::vector<uint8_t> a = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    const std::vector<uint8_t> b = bytes_at(COMPONENT_B, COMPONENT_BYTES);
    const std::vector<uint8_t> c = bytes_at(COMPONENT_C, COMPONENT_BYTES);
    const std::vector<uint8_t> d = bytes_at(COMPONENT_D, COMPONENT_BYTES);
    const std::vector<uint8_t> player = bytes_at(PLAYER, PLAYER_BYTES);
    run("941C8 install", candidate::func_800941C8, PLAYER, FORM_TIER0);
    order({"D70F8", "D6CEC", "100E18", "93F7C", "D70F8", "B26F0", "A25D0", "100D24"}, "release, then install");
    words_equal(nth("D70F8", 0u), {OLD_RESOURCE, 0u}, "old resource released with flag 0");
    words_equal(one("D6CEC"), {FRESH_RESOURCE}, "D6CEC receives the freshly reloaded resource word");
    words_equal(one("100E18"), {0xFEu}, "u8 handle 0xFE released as positive 254");
    words_equal(one("93F7C"), {PLAYER, 0u}, "model resolved for the player");
    words_equal(nth("D70F8", 1u), {FORM_TIER0, 1u}, "new resource loaded with flag 1");
    words_equal(one("B26F0"), {RESOLVED_MODEL}, "readiness of the resolved model");
    words_equal(one("A25D0"), {PLAYER}, "A25D0 word query");
    words_equal(one("100D24"), {RESOLVED_MODEL, LATE_RESOURCE, 1u, 0xA25D0FF0u, 0u, 0u},
        "fresh resource, normalized readiness, full A25D0 word and two zero stack words");
    req(rb(COMPONENT_C + cf::ANIMATION) == 0u, "old handle cleared on the component published at E18");
    req(rw(COMPONENT_C + cf::PENDING) == 0u, "pending cleared");
    req(rw(COMPONENT_C + cf::TIMER) == 0u, "timer reset to 0.0");
    req(rw(COMPONENT_C + cf::INSTALLED) == LATE_RESOURCE, "only the scripted A25D0 write follows the install store");
    req(rb(COMPONENT_D + cf::ANIMATION) == 0x78u, "allocated low byte stored on the component published at D24");
    only_changed("component A", COMPONENT_A, a, {});
    only_changed("component B", COMPONENT_B, b, {});
    only_changed("component C", COMPONENT_C, c,
        {{cf::ANIMATION, 1u}, {cf::INSTALLED, 4u}, {cf::PENDING, 4u}, {cf::TIMER, 4u}});
    only_changed("component D", COMPONENT_D, d, {{cf::ANIMATION, 1u}});
    only_changed("player", PLAYER, player, {{PLAYER_COMPONENT, 4u}});
    settle();

    // Zero resource: release as original, clear, keep the timer and skip resolve/allocate.
    fresh();
    wr(COMPONENT_A + cf::INSTALLED, OLD_RESOURCE);
    wb(COMPONENT_A + cf::ANIMATION, 0x22u);
    wr(COMPONENT_A + cf::PENDING, OLD_PENDING);
    wf(COMPONENT_A + cf::TIMER, 3.0f);
    const std::vector<uint8_t> zero = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("941C8 zero install", candidate::func_800941C8, PLAYER, 0u);
    order({"D70F8", "D6CEC", "100E18"}, "zero install only releases");
    words_equal(one("D70F8"), {OLD_RESOURCE, 0u}, "old resource released");
    words_equal(one("D6CEC"), {OLD_RESOURCE}, "resource word into D6CEC");
    words_equal(one("100E18"), {0x22u}, "old handle released");
    req(rw(COMPONENT_A + cf::INSTALLED) == 0u, "installed cleared");
    req(rw(COMPONENT_A + cf::PENDING) == 0u, "pending cleared");
    req(rb(COMPONENT_A + cf::ANIMATION) == 0u, "handle cleared");
    only_changed("component A", COMPONENT_A, zero, {{cf::INSTALLED, 4u}, {cf::PENDING, 4u}, {cf::ANIMATION, 1u}});
    settle();
}

// ---- 3. Heap decision and distance/update ----
void case_heap_decision()
{
    fresh();
    s.heap = 0x32000u;
    req(run("942D0 0x32000", candidate::func_800942D0, PLAYER, 1u) == 0u, "exactly 0x32000 is refused");
    s.heap = 0x32001u;
    req(run("942D0 0x32001", candidate::func_800942D0, PLAYER, 1u) == 1u, "0x32001 accepted without tier credit");
    wr(COMPONENT_A + cf::PENDING, OLD_PENDING);
    s.heap = 0x31F00u;
    req(run("942D0 credit 0", candidate::func_800942D0, PLAYER, 0u) == 0u, "0x31F00 + 0x100 is exactly 0x32000");
    s.heap = 0x31F01u;
    req(run("942D0 credit 0", candidate::func_800942D0, PLAYER, 0u) == 1u, "0x31F01 + 0x100 reaches 0x32001");
    s.heap = 0x32041u;
    req(run("942D0 credit 1", candidate::func_800942D0, PLAYER, 1u) == 1u, "0x32041 - 0x40 is 0x32001");
    s.heap = 0x32040u;
    req(run("942D0 credit 1", candidate::func_800942D0, PLAYER, 1u) == 0u, "0x32040 - 0x40 is refused");
    order({"1BDAC", "1BDAC", "1BDAC", "1BDAC", "1BDAC", "1BDAC"}, "one heap query per decision");
    for (size_t i = 0; i < 6u; ++i) {
        const std::vector<uint32_t>& call = nth("1BDAC", i);
        req(stack_storage(call[0], 4u), "BDAC writes the subject's own heap word");
        req(call[1] == 1u, "BDAC flag 1");
    }
    settle();
}

void case_distance_update()
{
    // Missing installed resource stops before the timer.
    fresh();
    distance_setup(PLAIN_SELECTOR, 0u, OLD_PENDING);
    run("94070 no resource", candidate::func_80094070, PLAYER, POSITION);
    order({}, "no installed resource");
    req(rw(COMPONENT_A + cf::PENDING) == OLD_PENDING, "pending untouched");
    settle();

    // Timer refusal stops after the timer.
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER0, OLD_PENDING);
    s.timer_ready = 0u;
    const std::vector<uint8_t> refused = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("94070 timer refusal", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4"}, "timer refusal");
    words_equal(one("D90A4"), {COMPONENT_A + cf::TIMER}, "timer word of the component");
    only_changed("component A", COMPONENT_A, refused, {});
    settle();

    // Exactly 100.0 is not below 100: tier 0 equals the installed form and the pending one is cancelled.
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER0, OLD_PENDING);
    s.distance = 100.0f;
    run("94070 equal first threshold", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "E4BB8"}, "requested == installed cancels pending");
    distance_prefix("equal first threshold");
    words_equal(one("E4BB8"), {OLD_PENDING}, "pending freed");
    req(rw(COMPONENT_A + cf::PENDING) == 0u, "pending cleared");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER0, "installed unchanged");
    settle();

    // 99.5 decrements to tier -1; a different old pending is freed, readiness false waits.
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER0, OLD_PENDING);
    s.distance = 99.5f;
    s.heap = 0x40000u;
    run("94070 below first threshold", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "1BDAC", "E4BB8", "E488C"}, "replace pending and wait");
    words_equal(one("E4BB8"), {OLD_PENDING}, "different old pending freed");
    words_equal(one("E488C"), {FORM_MINUS1}, "below 100 selects tier -1");
    req(rw(COMPONENT_A + cf::PENDING) == FORM_MINUS1, "tier -1 form pending");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER0, "installed unchanged while waiting");
    settle();

    // Exactly 200.0 selects tier 1; an equal pending is kept and readiness true runs the actual install.
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER0, FORM_TIER1);
    s.distance = 200.0f;
    s.heap = 0x40000u;
    s.ready = 1u;
    s.model_ready = 1u;
    s.a25d0 = 0xA25D0001u;
    s.allocated = 0x199u;
    const std::vector<uint8_t> installing = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("94070 ready install", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "1BDAC", "E488C", "D70F8", "D6CEC", "93F7C", "D70F8", "B26F0",
        "A25D0", "100D24"}, "ready pending installs through the actual owner");
    distance_prefix("ready install");
    words_equal(one("E488C"), {FORM_TIER1}, "equal pending kept and queried");
    words_equal(nth("D70F8", 0u), {FORM_TIER0, 0u}, "old form released");
    words_equal(one("D6CEC"), {FORM_TIER0}, "old form word into D6CEC");
    words_equal(nth("D70F8", 1u), {FORM_TIER1, 1u}, "new form loaded");
    words_equal(one("100D24"), {RESOLVED_MODEL, FORM_TIER1, 1u, 0xA25D0001u, 0u, 0u}, "allocation arguments");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER1, "tier 1 form installed");
    req(rw(COMPONENT_A + cf::PENDING) == 0u, "pending cleared by the install");
    req(rw(COMPONENT_A + cf::TIMER) == 0u, "timer reset by the install");
    req(rb(COMPONENT_A + cf::ANIMATION) == 0x99u, "allocated low byte");
    only_changed("component A", COMPONENT_A, installing,
        {{cf::INSTALLED, 4u}, {cf::PENDING, 4u}, {cf::TIMER, 4u}, {cf::ANIMATION, 1u}});
    settle();

    // Heap refusal cancels the pending resource (tier 1 credit -0x40 takes 0x32000 below the limit).
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER0, OLD_PENDING);
    s.distance = 250.0f;
    s.heap = 0x32000u;
    run("94070 heap refusal", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "1BDAC", "E4BB8"}, "heap refusal cancels pending");
    words_equal(one("E4BB8"), {OLD_PENDING}, "pending freed");
    req(rw(COMPONENT_A + cf::PENDING) == 0u, "pending cleared");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER0, "installed unchanged");
    settle();
}

// Only the exact 50.0 bits fall between these two thresholds and select tier 0.
void fixed_distance_thresholds()
{
    wr(tier_row(DISTANCE_ROWS, 0), FIXED_DISTANCE_BITS);
    wr(tier_row(DISTANCE_ROWS, 1), ABOVE_FIXED_BITS);
    freeze_tables();
}

void case_bk_fixed_distance()
{
    // Selector 0x607 with an installed table resource: the actual BK rule substitutes exactly 50.0.
    fresh();
    fixed_distance_thresholds();
    distance_setup(ALIAS_SELECTOR, FORM_TIER1, 0u);
    s.distance = 250.0f;
    s.heap = 0x40000u;
    run("94070 BK fixed distance", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "1BDAC", "E488C"}, "fixed distance selection");
    words_equal(one("E488C"), {FORM_TIER0}, "exact 50.0 selects tier 0");
    req(rw(COMPONENT_A + cf::PENDING) == FORM_TIER0, "tier 0 form pending");
    settle();

    // Selector 0x607 with a non-table installed resource keeps EEAD4's distance.
    fresh();
    fixed_distance_thresholds();
    distance_setup(ALIAS_SELECTOR, OLD_RESOURCE, 0u);
    s.distance = 250.0f;
    s.heap = 0x40000u;
    run("94070 non-table resource", candidate::func_80094070, PLAYER, POSITION);
    words_equal(one("E488C"), {FORM_TIER1}, "supplied 250.0 selects tier 1");
    settle();

    // A nonalias selector with a table resource keeps EEAD4's distance: tier 1 equals the installed form.
    fresh();
    fixed_distance_thresholds();
    distance_setup(PLAIN_SELECTOR, FORM_TIER1, 0u);
    s.distance = 250.0f;
    run("94070 nonalias selector", candidate::func_80094070, PLAYER, POSITION);
    order({"D90A4", "E3980", "EEAD4", "9EA2C"}, "nonalias selector keeps the supplied distance");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER1, "installed unchanged");
    settle();
}

// The negative ABI case: a nonalias selector so the BK rule cannot mask an f2 answer.
void case_pending_readiness_false()
{
    fresh();
    distance_setup(PLAIN_SELECTOR, FORM_TIER1, 0u);
    s.distance = 150.0f;
    s.heap = 0x40000u;
#ifdef PLAYER_FIXTURE_NEGATIVE_DISTANCE_ABI
    s.distance_in_f2 = true;
#endif
    run("94070 readiness false", candidate::func_80094070, PLAYER, POSITION);
    req(rw(COMPONENT_A + cf::PENDING) == FORM_TIER0, PENDING_DIAGNOSTIC);
    order({"D90A4", "E3980", "EEAD4", "9EA2C", "1BDAC", "E488C"}, "new pending waits for readiness");
    distance_prefix("readiness false");
    words_equal(one("E488C"), {FORM_TIER0}, "tier 0 readiness query");
    req(rw(COMPONENT_A + cf::INSTALLED) == FORM_TIER1, "installed unchanged");
    settle();
}

// ---- 4. Draw early exits ----
void case_draw_gates()
{
    // Secondary mode delegates with the untouched second word.
    fresh();
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::SECONDARY, 1u);
    run("92444 secondary", candidate::func_80092444, PLAYER, 0x13579BDFu);
    order({"93AB8"}, "secondary delegation only");
    words_equal(one("93AB8"), {PLAYER, 0x13579BDFu}, "player and untouched second word");
    settle();

    // Same view without override exits after A89F8 then A4C68. Draw stays enabled, so only the saved first
    // result (not a poisoned register) can produce this exit.
    fresh();
    draw_component(COMPONENT_A);
    s.view = 5u;
    s.player_view = 5u;
    run("92444 same view", candidate::func_80092444, PLAYER, 0u);
    order({"A89F8", "A4C68"}, "same view exits");
    words_equal(one("A4C68"), {PLAYER}, "player view query");
    settle();

    // Disabled draw exits before the action record.
    fresh();
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::DRAW_ENABLED, 0u);
    wr(COMPONENT_A + cf::ACTION_SERVICE, ACTION_SERVICE);
    wb(COMPONENT_A + cf::VALUE_REQUEST, 1u);
    wb(COMPONENT_A + cf::BYTE_REQUEST, 1u);
    const std::vector<uint8_t> disabled = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("92444 disabled", candidate::func_80092444, PLAYER, 0u);
    order({"A89F8", "A4C68"}, "disabled draw exits before action work");
    only_changed("component A", COMPONENT_A, disabled, {});
    settle();

    // The override admits the same view; the extra demo draw keeps its first-draw flags.
    for (uint32_t mode : {1u, 7u}) {
        fresh(); draw_component(COMPONENT_A);
        wb(COMPONENT_A + cf::VIEW_OVERRIDE, 1u);
        wb(COMPONENT_A + cf::DRAWN, 0u);
        wb(COMPONENT_A + cf::TOGGLE, 0xA4u);
        s.view = 5u; s.player_view = 5u; s.visible = 0u; s.demo = mode;
        run("92444 invisible demo draws", candidate::func_80092444, PLAYER, 0u);
        req(count("DE448") == 1u && count("AE080") == 1u && count("DF72C") == 1u,
            "false-demo draw retains actual body and pose setup");
        req(count("8CA98") == 0u && count("DEMO_ANIM") == 1u && count("8C200") == 1u,
            "sample preparation replaces callback-bearing preparation, pose computation retained");
        req(rb(COMPONENT_A + cf::DRAWN) == 0u && rb(COMPONENT_A + cf::TOGGLE) == 0xA4u,
            "extra demo draw does not publish first-draw flags");
        req(rw(PLAYER_FIXTURE_DEMO_RENDER_ONLY) == 0u, "player restores enclosing demo scope");
        settle();
    }

    // Selector zero stops after visibility; a zero service preserves both requests.
    fresh();
    draw_component(COMPONENT_A);
    wh(COMPONENT_A + cf::SELECTOR, 0u);
    wb(COMPONENT_A + cf::VALUE_REQUEST, 1u);
    wb(COMPONENT_A + cf::BYTE_REQUEST, 1u);
    const std::vector<uint8_t> unselected = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("92444 selector zero", candidate::func_80092444, PLAYER, 0u);
    order({"A89F8", "A4C68", "9216C", "EE7F8", "EF04C", "EF04C", "E3E8C"}, "selector zero stops after visibility");
    only_changed("component A", COMPONENT_A, unselected, {});
    settle();

    // Ordinary (non-demo) invisible geometry with selector zero: the demo query admits the draw path and the existing
    // selector rejection still stops before model resolution or first-draw work (no unconditional draw bypass).
    fresh();
    draw_component(COMPONENT_A);
    wh(COMPONENT_A + cf::SELECTOR, 0u);
    wb(COMPONENT_A + cf::VALUE_REQUEST, 1u);
    wb(COMPONENT_A + cf::BYTE_REQUEST, 1u);
    s.visible = 0u;
    s.demo = 0u;
    const std::vector<uint8_t> hidden_unselected = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("92444 invisible non-demo selector zero", candidate::func_80092444, PLAYER, 0u);
    order({"A89F8", "A4C68", "9216C", "EE7F8", "EF04C", "EF04C", "E3E8C", "A9CAC"},
        "ordinary invisible selector zero stops after the demo query");
    only_changed("component A", COMPONENT_A, hidden_unselected, {});
    settle();
}

// ---- 5. Action record and draw vectors ----
void case_action_and_vectors()
{
    // Both requests: the value request wins, is cleared before the call and travels as exact f32 bits in a1.
    fresh();
    draw_component(COMPONENT_A);
    wr(COMPONENT_A + cf::ACTION_SERVICE, ACTION_SERVICE);
    wr(COMPONENT_A + cf::ACTION_VALUE, 0xC0490FDBu);
    wb(COMPONENT_A + cf::VALUE_REQUEST, 1u);
    wb(COMPONENT_A + cf::BYTE_VALUE, 0x5Au);
    wb(COMPONENT_A + cf::BYTE_REQUEST, 1u);
    wh(COMPONENT_A + cf::SELECTOR, 0u);
    s.visible = 0u;
    s.demo = 1u;  // selector rejection after the action record and vectors
    const std::vector<uint8_t> valued = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("92444 value request", candidate::func_80092444, PLAYER, 0u);
    order({"A89F8", "A4C68", "A7108", "9216C", "EE7F8", "EF04C", "EF04C", "E3E8C", "A9CAC"},
        "value request then vectors");
    words_equal(one("A7108"), {ACTION_SERVICE, 0xC0490FDBu, 0u, 1u}, "cleared value flag, f32 bits, byte flag kept");
    req(rb(COMPONENT_A + cf::VALUE_REQUEST) == 0u, "value request consumed");
    req(rb(COMPONENT_A + cf::BYTE_REQUEST) == 1u, "byte request still pending");
    only_changed("component A", COMPONENT_A, valued, {{cf::VALUE_REQUEST, 1u}});
    const uint32_t position = one("9216C")[1];
    const uint32_t rotation = one("9216C")[2];
    const uint32_t extra = one("EE7F8")[0];
    req(stack_storage(position, 12u) && stack_storage(rotation, 12u) && stack_storage(extra, 12u), "vector locals");
    req(position != rotation && position != extra && rotation != extra, "three distinct draw vectors");
    words_equal(one("9216C"), {PLAYER, position, rotation}, "position and rotation outputs");
    words_equal(one("EE7F8"), {extra, COMPONENT_A + cf::EXTRA_SOURCE}, "extra copied from the component");
    words_equal(nth("EF04C", 0u), {position, COMPONENT_A + cf::DRAW_OFFSET}, "offset added to the position");
    words_equal(nth("EF04C", 1u), {extra, COMPONENT_A + cf::DRAW_OFFSET}, "offset added to the extra vector");
    words_equal(one("E3E8C"), {position, bits(8.0f), bits(11.0f), bits(22.0f), bits(33.0f)},
        "visibility of the offset position with scale 2.0 times radius 4.0");
    settle();

    // Byte request alone: only its flag is cleared before A7130, which receives the byte value.
    fresh();
    draw_component(COMPONENT_A);
    wr(COMPONENT_A + cf::ACTION_SERVICE, ACTION_SERVICE);
    wb(COMPONENT_A + cf::BYTE_VALUE, 0xA7u);
    wb(COMPONENT_A + cf::BYTE_REQUEST, 1u);
    wh(COMPONENT_A + cf::SELECTOR, 0u);
    s.visible = 0u;
    s.demo = 1u;  // selector rejection after the byte request
    const std::vector<uint8_t> byte_only = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    run("92444 byte request", candidate::func_80092444, PLAYER, 0u);
    words_equal(one("A7130"), {ACTION_SERVICE, 0xA7u, 0u, 0u}, "byte value with its flag cleared first");
    req(count("A7108") == 0u, "no value call");
    only_changed("component A", COMPONENT_A, byte_only, {{cf::BYTE_REQUEST, 1u}});
    settle();
}

// ---- 6. First and repeated draw ----
// hidden: the sphere test answers 0 outside demo playback, so the demo query (A9CAC) follows E3E8C and the ordinary draw
// continues with exactly the same first/repeated effects as the visible draw.
void first_and_repeated_draw(bool hidden)
{
    fresh();
    s.visible = hidden ? 0u : 1u;
    s.demo = 0u;
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::DRAWN, 0u);
    wb(COMPONENT_A + cf::TOGGLE, 0x02u);
    wh(COMPONENT_B + cf::POSE, 0xFFFEu);
    wb(COMPONENT_B + cf::TOGGLE, 0x20u);
    draw_component(COMPONENT_C);
    wf(COMPONENT_C + cf::SCALE, 5.0f);
    wb(COMPONENT_C + cf::DRAWN, 0u);
    wb(COMPONENT_C + cf::TOGGLE, 0x10u);
    wh(COMPONENT_C + cf::POSE, 0xFFFDu);
    wb(COMPONENT_C + cf::ANIMATION, 0xFEu);
    wb(COMPONENT_C + cf::ROTATION_OVERRIDE_ENABLED, 1u);
    wf(COMPONENT_C + cf::ROTATION_OVERRIDE, 1.5f);
    declare_swap("9216C", 0u, [] { wf(COMPONENT_A + cf::SCALE, 3.0f); });
    declare_swap("8AEDC", 0u, [] { publish_component(COMPONENT_B); });
    declare_swap("8C200", 0u, [] { publish_component(COMPONENT_C); });
    const std::vector<uint8_t> a = bytes_at(COMPONENT_A, COMPONENT_BYTES);
    const std::vector<uint8_t> b = bytes_at(COMPONENT_B, COMPONENT_BYTES);
    const std::vector<uint8_t> c = bytes_at(COMPONENT_C, COMPONENT_BYTES);
    const std::vector<uint8_t> player = bytes_at(PLAYER, PLAYER_BYTES);
    run("92444 first draw", candidate::func_80092444, PLAYER, 0u);
    std::vector<std::string> first = {"A89F8", "A4C68", "9216C", "EE7F8", "EF04C", "EF04C", "E3E8C", "92B04", "8CA98",
        "B27E0", "anim_ctrl", "8AEDC", "8C200", "A06E8", "EFA4C", "DF4CC", "100A74", "DF818", "AE080", "DF72C", "DF47C",
        "923A8", "100AC4", "DF720", "DF440", "DE448", "DE448:begin", "DE448:end"};
    if (hidden) {
        first.insert(first.begin() + 7, "A9CAC");
    }
    order(first, hidden ? "ordinary invisible first draw" : "first draw");
    const uint32_t position = one("9216C")[1];
    const uint32_t rotation = one("9216C")[2];
    const uint32_t extra = one("EE7F8")[0];
    words_equal(one("E3E8C"), {position, bits(12.0f)}, "visibility uses the fresh scale 3.0 times radius 4.0");
    words_equal(one("92B04"), {PLAYER, 1u}, "model query");
    words_equal(one("8CA98"), {PLAYER}, "first-draw entry");
    words_equal(one("B27E0"), {MODEL}, "B27E0 receives the model");
    words_equal(one("anim_ctrl"), {PLAYER}, "animation control getter");
    words_equal(one("8AEDC"), {ANIM_CTRL}, "AEDC receives the animation control");
    words_equal(one("8C200"), {0xFFFFFFFEu, B27E0_RESULT, AEDC_RESULT}, "fresh signed pose, saved B27E0 and AEDC results");
    const uint32_t transform = one("EFA4C")[0];
    req(stack_storage(transform, 12u) && transform != rotation, "rotation transform is its own local");
    words_equal(one("EFA4C"), {transform, 0u, bits(0.5f), 0u}, "transform vector (0, original Y, 0)");
    words_equal(one("DF4CC"), {transform}, "transform applied");
    words_equal(one("100A74"), {0xFEu, 0u}, "u8 handle widened to positive 254");
    words_equal(one("DF818"), {ANIMATION_DATA}, "animation data published");
    words_equal(one("AE080"), {0xFFFFFFFDu}, "signed pose of the component published at 8C200");
    words_equal(one("DF72C"), {POSE_SOURCE}, "pose source published");
    words_equal(one("DF47C"), {CALLBACK, PLAYER}, "original callback address and the player");
    words_equal(one("923A8"), {PLAYER, 1u}, "appearance 1");
    words_equal(one("100AC4"), {0xFEu}, "animation list of handle 254");
    words_equal(one("DF720"), {ANIMATION_LIST}, "animation list published");
    words_equal(one("DF440"), {0u}, "DF440(0)");
    words_equal(one("DE448"), {position, rotation, bits(2.0f), extra, MODEL, bits(11.0f), bits(22.0f), bits(33.0f),
        bits(0.25f), bits(1.5f), bits(0.75f), bits(17.0f), bits(28.0f), bits(39.0f)},
        "DE448 receives the saved scale 2.0, final vectors and the override Y");
    req(rw(CONTEXT_CALLBACK) == CALLBACK, "callback context word");
    req(rw(CONTEXT_PLAYER) == PLAYER, "player context word");
    req(rb(COMPONENT_C + cf::TOGGLE) == 0x11u, "toggle XOR on the component published at 8C200");
    req(rb(COMPONENT_C + cf::DRAWN) == 1u, "drawn set on the same component");
    only_changed("component A", COMPONENT_A, a, {{cf::SCALE, 4u}});
    only_changed("component B", COMPONENT_B, b, {});
    only_changed("component C", COMPONENT_C, c, {{cf::DRAWN, 1u}, {cf::TOGGLE, 1u}});
    only_changed("player", PLAYER, player, {{PLAYER_COMPONENT, 4u}});
    settle();

    // Repeated draw: no first-draw sequence, no override transform and an unconditional AC4(0).
    events.clear();
    wb(COMPONENT_C + cf::ANIMATION, 0u);
    wb(COMPONENT_C + cf::ROTATION_OVERRIDE_ENABLED, 0u);
    const std::vector<uint8_t> drawn = bytes_at(COMPONENT_C, COMPONENT_BYTES);
    run("92444 repeated draw", candidate::func_80092444, PLAYER, 0u);
    order(drawn_prefix({"DE448:begin", "DE448:end"}, hidden), "repeated draw omits the first-draw sequence");
    words_equal(one("100AC4"), {0u}, "zero handle still reaches AC4");
    words_equal(one("AE080"), {0xFFFFFFFDu}, "signed pose");
    words_at(one("DE448"), 2u, {bits(5.0f)}, "repeated draw saves the current component C scale 5.0");
    words_at(one("DE448"), 5u, {bits(11.0f), bits(22.0f), bits(33.0f), bits(0.25f), bits(0.5f), bits(0.75f)},
        "repeated draw keeps the original rotation");
    only_changed("component C", COMPONENT_C, drawn, {});
    settle();
}
void case_first_and_repeated_draw()
{
    first_and_repeated_draw(false);
    first_and_repeated_draw(true);
}

// ---- 7. Body and backpack ownership through the actual BK helpers ----
void case_body_backpack_ownership()
{
    fresh();
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::BACKPACK, 1u);
    bind_roster();
    s.nested_draw = true;
    run("92444 owned body and backpack", candidate::func_80092444, PLAYER, 0u);
    order(drawn_prefix({"A89F8", "EB854", "DE448:begin", "DE448:end", "923A8", "A89F8", "EB854", "BACKPACK",
        "BACKPACK:begin", "NESTED:begin", "NESTED:end", "BACKPACK:end"}),
        "body, appearance 0, attachment begin, backpack with one nested draw, attachment end");
    const std::vector<uint32_t>& body = one("DE448:begin");
    expect_bk(body, 0u, {BODY_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 0u, 0u, BODY_ID, BODY_ROUTE,
        1u, 1u, 0u}, "body draw owned by the roster player");
    req(body[BK_WORDS] == 1u, "body token is the first scope");
    expect_bk(one("DE448:end"), 0u, {0u, TOOIE_BK_OWNER_NONE, 0u, 0u, 0u, 0u, 0u, 0u, 0u, BODY_ROUTE, 0u, 0u, 0u},
        "body closed with its route kept for the backpack");
    words_equal(nth("923A8", 0u), {PLAYER, 1u}, "appearance 1 before the body");
    words_equal(nth("923A8", 1u), {PLAYER, 0u}, "appearance 0 after the body");
    const std::vector<uint32_t>& draw = one("DE448");
    const std::vector<uint32_t>& backpack = one("BACKPACK");
    words_equal(backpack, {PLAYER, draw[0], draw[1], bits(2.0f), draw[3]}, "saved position, rotation, scale, extra");
    expect_bk(backpack, BACKPACK_STATE, {BACKPACK_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 1u, 1u,
        BODY_ID, 0u, 0u, 1u, 1u}, "attachment begin consumed the route and opened its owner");
    const std::vector<uint32_t>& own = one("BACKPACK:begin");
    expect_bk(own, 0u, {BACKPACK_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 1u, 0u, BODY_ID, 0u, 1u, 1u,
        1u}, "backpack draw is the owner's own DE448");
    req(own[BK_WORDS] == 0u, "own draw opens no scope");
    const std::vector<uint32_t>& nested = one("NESTED:begin");
    expect_bk(nested, 0u, {NESTED_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 2u, 0u, BODY_ID, 0u, 2u, 2u,
        1u}, "nested draw takes attachment ordinal 2");
    req(nested[BK_WORDS] == 2u, "nested token is the second scope");
    expect_bk(one("NESTED:end"), 0u, {BACKPACK_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 2u, 0u, BODY_ID,
        0u, 1u, 1u, 1u}, "nested end restores the enclosing owner and depth");
    expect_bk(one("BACKPACK:end"), 0u, {BACKPACK_ID, TOOIE_BK_OWNER_PLAYER, PLAYER_BIRTH, VIEW, PHASE, 0u, 2u, 0u,
        BODY_ID, 0u, 0u, 1u, 1u}, "backpack draw returns to depth 0 inside the attachment");
    expect_bk(bk_snapshot(), 0u, IDLE, "attachment end restored the enclosing state and cleared its token");
    req(bk_word(BK_DIAGNOSTIC(late_closes)) == 0u, "no late close");
    req(bk_word(BK_DIAGNOSTIC(player_untagged)) == 0u, "no untagged player");
    settle();

    // Unbound roster: the boundaries still run, but no owner, route or token is acquired.
    fresh();
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::BACKPACK, 1u);
    run("92444 unbound roster", candidate::func_80092444, PLAYER, 0u);
    order(drawn_prefix({"DE448:begin", "DE448:end", "923A8", "BACKPACK", "BACKPACK:begin", "BACKPACK:end"}),
        "unbound roster still draws body and backpack");
    expect_bk(one("DE448:begin"), 0u, {0u, TOOIE_BK_OWNER_NONE, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 0u, 0u},
        "no body owner without a bound roster slot");
    expect_bk(one("BACKPACK"), BACKPACK_STATE, IDLE, "no backpack owner or token");
    expect_bk(bk_snapshot(), 0u, IDLE, "idle after the unbound draw");
    req(bk_word(BK_DIAGNOSTIC(player_untagged)) == 2u,
        "body and backpack DE448 begins each fail the roster lookup for the published player callback");
    settle();

    // Invalid attachment sample: the body route is consumed, and no attachment owner or token is acquired.
    fresh();
    draw_component(COMPONENT_A);
    wb(COMPONENT_A + cf::BACKPACK, 1u);
    bind_roster();
    s.phase = INVALID_PHASE;
    s.phases = {PHASE};
    run("92444 invalid attachment sample", candidate::func_80092444, PLAYER, 0u);
    order(drawn_prefix({"A89F8", "EB854", "DE448:begin", "DE448:end", "923A8", "A89F8", "EB854", "BACKPACK",
        "A89F8", "EB854", "BACKPACK:begin", "BACKPACK:end"}),
        "valid body sample, invalid attachment sample, then an invalid sample for the backpack draw");
    expect_bk(one("DE448:end"), 0u, {0u, TOOIE_BK_OWNER_NONE, 0u, 0u, 0u, 0u, 0u, 0u, 0u, BODY_ROUTE, 0u, 0u, 0u},
        "valid body route recorded");
    expect_bk(one("BACKPACK"), BACKPACK_STATE, IDLE, "stale route consumed without an attachment owner");
    expect_bk(bk_snapshot(), 0u, IDLE, "idle after the refused attachment");
    settle();
}

struct Case {
    const char* name;
    void (*body)();
};

const Case cases[] = {
    {"93F30 form lookup", case_form_lookup},
    {"93FD4 initial selector", case_initial_selector},
    {"941C8 install", case_install},
    {"942D0 heap decision", case_heap_decision},
    {"94070 distance update", case_distance_update},
    {"94070 BK fixed distance", case_bk_fixed_distance},
    {"94070 readiness-false selection", case_pending_readiness_false},
    {"92444 draw gates", case_draw_gates},
    {"92444 action and vectors", case_action_and_vectors},
    {"92444 first and repeated draw", case_first_and_repeated_draw},
    {"92444 body and backpack ownership", case_body_backpack_ownership},
};
}  // namespace pf

int main()
{
    std::cout << "Player model operation fixture: actual six source42 owners, four BK policy roots, actual DE448 "
                 "begin/end helpers and their measured closure; original services are recording doubles; DE448 and "
                 "the backpack are recording component forwarders (no DE448/model/graph/backpack body ran); "
                 "synthetic RAM; no original-callee, player, visual or renderer claim." << std::endl;
#ifdef PLAYER_FIXTURE_NEGATIVE_DISTANCE_ABI
    std::cout << "NEGATIVE MODE: EEAD4 answers in f2 in the readiness-false selection case." << std::endl;
#endif
    int failed = 0;
    for (const pf::Case& test : pf::cases) {
        try {
            test.body();
            std::cout << "PASS " << test.name << std::endl;
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << test.name << ": " << error.what() << std::endl;
        }
    }
    return failed ? 1 : 0;
}
