// tests/baseline_shadow_producer_operation_test.cpp
//
// Actual-operation test of the selected shadow producer. Executes the nine unchanged extracted owners
// (namespace candidate) and the nine unchanged actual helpers (namespace actual_helpers) produced by
// tests/extract_shadow_producer_operation.py. The 76 original callees are deterministic recording doubles
// under their root-measured generated names, func_800DE448 is the one same-image draw component boundary,
// and tooie_bridge_required_stop and do_break are typed terminal observations. Scope ownership, light
// routing, full-frame correction, mode extension and completion come only from the compiled bodies; the
// doubles return scripted literals and write only declared synthetic outputs.
//
// Limits: display-list coverage is the finite literal command words checked below, not pixels. No DE448
// body, model graph, original math, runtime provider table or player is executed. Stack figures are the
// extractor's same-run measured finite fixture shape (direct chain, one nested entry, 16-aligned maximum) plus
// the separate 32-byte entry argument area.
//
// usage: baseline_shadow_producer_operation_test [--negative-expectation]

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "recomp.h"
#include "shadow_producer_fixture_layout.h"
#include "shadow_producer_fixture_relocations.inc"
#include "bk_pipeline.h"
#include "render_bridge.h"
#include "camera_identity.h"
#include "shadow_producer_fixture_externals.inc"

// ---- Extracted interface facts ----
static_assert(SHADOW_PRODUCER_FIXTURE_OWNER_COUNT == 9u && SHADOW_PRODUCER_FIXTURE_HELPER_COUNT == 9u &&
    SHADOW_PRODUCER_FIXTURE_SUBJECT_COUNT == 18u && SHADOW_PRODUCER_FIXTURE_ORIGINAL_SERVICE_COUNT == 76u &&
    SHADOW_PRODUCER_FIXTURE_COMPONENT_BOUNDARY_COUNT == 1u, "extracted closure counts");
// The relocation include is a provenance stamp only: zero RELOC/section_addresses use, no table.
static_assert(SHADOW_PRODUCER_FIXTURE_RELOCATION_COUNT == 0u, "zero relocation use");
static_assert(SHADOW_PRODUCER_FIXTURE_REQUIRED_STOP_SELECTED == 1 && SHADOW_PRODUCER_FIXTURE_REQUIRED_STOP_SITE == 3u,
    "selected required stop at complete site 3");
static_assert(SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN == 0x80801000u && SHADOW_PRODUCER_FIXTURE_IMAGE_BYTES > 0u,
    "final binding image origin and nonempty extent");
static_assert(SHADOW_PRODUCER_FIXTURE_NESTED_STACK_BYTES > 0u && SHADOW_PRODUCER_FIXTURE_STACK_BYTES ==
    (((SHADOW_PRODUCER_FIXTURE_DIRECT_STACK_BYTES > SHADOW_PRODUCER_FIXTURE_NESTED_STACK_BYTES ?
       SHADOW_PRODUCER_FIXTURE_DIRECT_STACK_BYTES : SHADOW_PRODUCER_FIXTURE_NESTED_STACK_BYTES) + 15u) & ~15u) &&
    SHADOW_PRODUCER_FIXTURE_INCOMING_HOME_BYTES == 16u && SHADOW_PRODUCER_FIXTURE_INCOMING_ARGUMENT_BYTES == 32u,
    "measured fixture stack shape");
static_assert(SHADOW_PRODUCER_FIXTURE_COMPONENT_DE448_ADDRESS >= SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN &&
    SHADOW_PRODUCER_FIXTURE_COMPONENT_DE448_ADDRESS % 4u == 0u &&
    SHADOW_PRODUCER_FIXTURE_COMPONENT_DE448_BYTES > 0u && SHADOW_PRODUCER_FIXTURE_COMPONENT_DE448_BYTES % 4u == 0u,
    "DE448 same-run placement and measured extent");
static_assert(SHADOW_PRODUCER_FIXTURE_BK_STATE_BYTES == sizeof(TooieBkState) &&
    SHADOW_PRODUCER_FIXTURE_BK_SHADOW_BYTES == sizeof(TooieBkShadow) &&
    SHADOW_PRODUCER_FIXTURE_BRIDGE_STATE_BYTES == sizeof(TooieRenderBridgeState) &&
    SHADOW_PRODUCER_FIXTURE_CAMERA_STATE_BYTES == sizeof(TooieCameraState), "state extents match the shared source layouts");
// Prefix-read and private states: the measured extent need only cover the fields read here. shadow_pending is read
// through its source_pc word at +52 (shadow_state.h; issue_evidence_guest.hpp:185-194), bk_float through its frame word
// at +64 (bk_float.inc offsetof(TooieBkFloat,frame)==64), bk_cut through its magic/layout header.
static_assert(SHADOW_PRODUCER_FIXTURE_SHADOW_STATE_BYTES >= 56u && SHADOW_PRODUCER_FIXTURE_BK_FLOAT_BYTES >= 64u + 4u &&
    SHADOW_PRODUCER_FIXTURE_BK_CUT_BYTES >= 8u, "measured state extents cover the fields the fixture reads");
static_assert(SHADOW_PRODUCER_FIXTURE_BK_STATE_IMAGE_OFFSET ==
    SHADOW_PRODUCER_FIXTURE_BK_STATE - SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN &&
    SHADOW_PRODUCER_FIXTURE_SHADOW_STATE_IMAGE_OFFSET ==
    SHADOW_PRODUCER_FIXTURE_SHADOW_STATE - SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN, "state image offsets");
static_assert(SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET == 0x04u && SHADOW_PRODUCER_RECEIVER_GROUND_OFFSET == 0x24u &&
    SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET == 0x44u && SHADOW_PRODUCER_RECEIVER_ROTATION_Y_OFFSET == 0x48u &&
    SHADOW_PRODUCER_RECEIVER_SCALE_OFFSET == 0x58u && SHADOW_PRODUCER_RECEIVER_OWNER_OFFSET == 0x76u &&
    SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET == 0x7Eu && SHADOW_PRODUCER_RECEIVER_COMPLETED_FLAG == 0x10u &&
    SHADOW_PRODUCER_RECEIVER_OWNER_SLOT_SHIFT == 7u, "receiver view");
static_assert(SHADOW_PRODUCER_LIGHT_RECORD_BYTES == 0x1Cu && SHADOW_PRODUCER_LIGHT_BYTE_14_OFFSET == 0x14u &&
    SHADOW_PRODUCER_LIGHT_FLAGS_OFFSET == 0x15u && SHADOW_PRODUCER_LIGHT_STATE_CHANGED_OFFSET == 0x16u &&
    SHADOW_PRODUCER_LIGHT_STATE_OFFSET == 0x17u && SHADOW_PRODUCER_LIGHT_STATE_CLEARED_OFFSET == 0x18u &&
    SHADOW_PRODUCER_LIGHT_BYTE_19_OFFSET == 0x19u, "light record view");
static_assert(SHADOW_PRODUCER_SEAM_BODY == 0u && SHADOW_PRODUCER_SEAM_ATTACHMENT == 1u && SHADOW_PRODUCER_SEAM_BLOB == 2u,
    "seam kinds");
static_assert(SHADOW_PRODUCER_FIXTURE_DATA_D_80127658 == 0x80127658u &&
    SHADOW_PRODUCER_FIXTURE_DATA_D_80127658_VIEW_BYTES == 4u && SHADOW_PRODUCER_FIXTURE_DATA_D_8012AB00 == 0x8012AB00u &&
    SHADOW_PRODUCER_FIXTURE_DATA_D_80132ED0_VIEW_BYTES % TOOIE_BRIDGE_SLOT_COUNT == 0u, "original data views");

// ---- Ordinary harness primitives (maintained cull runner precedent) ----
struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string hex_word(uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof text, "%08X", value);
    return std::string(text);
}

void require(bool condition, const std::string& why) {
    if (!condition) {
        throw Fail(why);
    }
}

constexpr uint32_t RAM_BASE = 0x80000000u;
constexpr uint32_t RAM_BYTES = 0x01000000u;
constexpr uint32_t WORD_BYTES = 4u;
constexpr uint32_t HALFWORD_BYTES = 2u;
constexpr uint32_t SYNTHETIC_RETURN_ADDRESS = 0x80700F00u;

std::vector<uint8_t> pristine;
std::vector<uint8_t> ram;
std::vector<uint8_t> ram_before;
uint8_t* guest_ram = nullptr;

gpr sign_extend_guest_word(uint32_t value) {
    return gpr(int64_t(int32_t(value)));
}

void check_access(uint32_t address, uint32_t size) {
    const bool inside = address >= RAM_BASE && address - RAM_BASE <= RAM_BYTES - size;
    const bool aligned = (address & (size - 1u)) == 0u;
    if (!inside || !aligned) {
        throw Fail("synthetic RAM access " + hex_word(address) + " is outside 16 MiB or misaligned");
    }
}

uint32_t read_guest_word(uint32_t address) {
    check_access(address, WORD_BYTES);
    uint8_t* rdram = guest_ram;
    return uint32_t(MEM_W(0, sign_extend_guest_word(address)));
}

void write_guest_word(uint32_t address, uint32_t value) {
    check_access(address, WORD_BYTES);
    uint8_t* rdram = guest_ram;
    MEM_W(0, sign_extend_guest_word(address)) = int32_t(value);
}

void write_guest_halfword(uint32_t address, int16_t value) {
    check_access(address, HALFWORD_BYTES);
    uint8_t* rdram = guest_ram;
    MEM_H(0, sign_extend_guest_word(address)) = value;
}

uint8_t read_guest_byte(uint32_t address) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    return uint8_t(MEM_BU(0, sign_extend_guest_word(address)));
}

void write_guest_byte(uint32_t address, uint8_t value) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    MEM_B(0, sign_extend_guest_word(address)) = int8_t(value);
}

uint32_t fbits(float value) {
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}

void write_guest_vector(uint32_t address, float x, float y, float z) {
    write_guest_word(address, fbits(x));
    write_guest_word(address + 4u, fbits(y));
    write_guest_word(address + 8u, fbits(z));
}

void print_line(std::FILE* stream, const std::string& text) {
    std::fputs(text.c_str(), stream);
    std::fputc(10, stream);
}

// ---- Typed terminal observations ----
struct ModeWordMismatch : Fail {
    uint32_t actual;
    uint32_t expected;
    ModeWordMismatch(uint32_t actual_word, uint32_t expected_word)
        : Fail("expected mode word mismatch: actual " + hex_word(actual_word) + " expected " + hex_word(expected_word)),
          actual(actual_word), expected(expected_word) {}
};
struct RequiredStop {
    uint32_t site;
};
struct DivisorTrap {
    uint32_t vram;
};

// ---- Bound state fields (shared host headers for offsets, layout macros for addresses) ----
constexpr uint32_t BK_BASE = SHADOW_PRODUCER_FIXTURE_BK_STATE;
constexpr uint32_t BK_OWNER = BK_BASE + uint32_t(offsetof(TooieBkState, owner));
constexpr uint32_t BK_OWNER_KIND = BK_OWNER + uint32_t(offsetof(TooieBkOwner, kind));
constexpr uint32_t BK_OWNER_BASE_ATTACHMENT = BK_OWNER + uint32_t(offsetof(TooieBkOwner, base_attachment));
constexpr uint32_t BK_OWNER_ATTACHMENTS = BK_OWNER + uint32_t(offsetof(TooieBkOwner, attachments));
constexpr uint32_t BK_OWNER_DRAW_PENDING = BK_OWNER + uint32_t(offsetof(TooieBkOwner, own_draw_pending));
constexpr uint32_t BK_OWNER_ID = BK_OWNER + uint32_t(offsetof(TooieBkOwner, id));
constexpr uint32_t BK_CURRENT_ID = BK_BASE + uint32_t(offsetof(TooieBkState, cur_drawn_model_transform_id));
constexpr uint32_t BK_CURRENT_SKIP = BK_BASE + uint32_t(offsetof(TooieBkState, cur_drawn_model_skip_interpolation));
constexpr uint32_t BK_SCOPE_DEPTH = BK_BASE + uint32_t(offsetof(TooieBkState, scope_depth));
constexpr uint32_t BK_SCOPES = BK_BASE + uint32_t(offsetof(TooieBkState, scopes));
constexpr uint32_t BK_SHADOW_BODY_ID = BK_BASE + uint32_t(offsetof(TooieBkState, shadow_body_id));
constexpr uint32_t BK_SHADOW_BODY_SNAP = BK_BASE + uint32_t(offsetof(TooieBkState, shadow_body_snap));
constexpr uint32_t BK_SHADOW_PROJECTED = BK_BASE + uint32_t(offsetof(TooieBkState, shadow_projected));

constexpr uint32_t BKS_BASE = SHADOW_PRODUCER_FIXTURE_BK_SHADOW;
constexpr uint32_t BKS_ROUTE = BKS_BASE + uint32_t(offsetof(TooieBkShadow, route));
constexpr uint32_t BKS_LIGHT = BKS_BASE + uint32_t(offsetof(TooieBkShadow, light));
constexpr uint32_t BKS_SERIAL = BKS_BASE + uint32_t(offsetof(TooieBkShadow, serial));
constexpr uint32_t BKS_RESETS = BKS_BASE + uint32_t(offsetof(TooieBkShadow, resets));
constexpr uint32_t BKS_BODY_FRAME = BKS_BASE + uint32_t(offsetof(TooieBkShadow, body_frame));
constexpr uint32_t BKS_PROJECTION = BKS_BASE + uint32_t(offsetof(TooieBkShadow, projection));
constexpr uint32_t BKS_PROJECTION_OPEN = BKS_BASE + uint32_t(offsetof(TooieBkShadow, projection_open));
constexpr uint32_t BKS_SCOPES = BKS_BASE + uint32_t(offsetof(TooieBkShadow, scopes));
constexpr uint32_t BKS_UNTAGGED = BKS_BASE + uint32_t(offsetof(TooieBkShadow, untagged));
constexpr uint32_t BKS_DISCONTINUITIES = BKS_BASE + uint32_t(offsetof(TooieBkShadow, discontinuities));
constexpr uint32_t BKS_LIGHT_EVENTS = BKS_BASE + uint32_t(offsetof(TooieBkShadow, light_events));
constexpr uint32_t BKS_BIRTH = BKS_BASE + uint32_t(offsetof(TooieBkShadow, birth));
constexpr uint32_t BKS_BIRTH_FRAME = BKS_BASE + uint32_t(offsetof(TooieBkShadow, birth_frame));
constexpr uint32_t BKS_LIGHTS = BKS_BASE + uint32_t(offsetof(TooieBkShadow, lights));
constexpr uint32_t LIGHT_SLOT_HANDLE = uint32_t(offsetof(TooieBkLightSlot, handle));
constexpr uint32_t LIGHT_SLOT_BIRTH = uint32_t(offsetof(TooieBkLightSlot, birth));
constexpr uint32_t LIGHT_SLOT_DRAWN = uint32_t(offsetof(TooieBkLightSlot, drawn_frame));
constexpr uint32_t LIGHT_SLOT_SKIP = uint32_t(offsetof(TooieBkLightSlot, skip_until));
// bk_float.inc TooieBkFloat.frame is byte 64 (its maintained static assertion); that guest header is not host C++.
constexpr uint32_t BKF_FRAME = SHADOW_PRODUCER_FIXTURE_BK_FLOAT + 64u;
// Deliberate known nonzero synthetic BK float frame, seeded by reset_case() after pristine verification.
constexpr uint32_t CASE_FLOAT_FRAME = 0x00000051u;

uint32_t bks_light(uint32_t slot, uint32_t field) {
    return BKS_LIGHTS + slot * uint32_t(sizeof(TooieBkLightSlot)) + field;
}

// shadow_state.h ShadowState 56-byte prefix (BK pipeline profile). The guest header is not host C++, so its
// source-fixed word offsets are named here: composite +24, mode_open +28, fault +32, args[4] +36.
constexpr uint32_t SHADOW_BASE = SHADOW_PRODUCER_FIXTURE_SHADOW_STATE;
constexpr uint32_t SHADOW_COMPOSITE = SHADOW_BASE + 24u;
constexpr uint32_t SHADOW_MODE_OPEN = SHADOW_BASE + 28u;
constexpr uint32_t SHADOW_FAULT = SHADOW_BASE + 32u;
constexpr uint32_t SHADOW_ARGS = SHADOW_BASE + 36u;

constexpr uint32_t BRIDGE_BIRTHS =
    SHADOW_PRODUCER_FIXTURE_BRIDGE_STATE + uint32_t(offsetof(TooieRenderBridgeState, births));

constexpr uint32_t ORIGINAL_CURSOR_SLOT = SHADOW_PRODUCER_FIXTURE_DATA_D_80127658;
constexpr uint32_t LIGHT_VECTOR_SLOT = SHADOW_PRODUCER_FIXTURE_DATA_D_8012AB00;
constexpr uint32_t DISPLAY_LIST_BEFORE = SHADOW_PRODUCER_FIXTURE_DATA_D_8011A2F8;
constexpr uint32_t DISPLAY_LIST_AFTER = SHADOW_PRODUCER_FIXTURE_DATA_D_8011A350;
constexpr uint32_t LIGHT_INITIAL_C8CB8 = SHADOW_PRODUCER_FIXTURE_DATA_D_8011A9CC;
constexpr uint32_t LIGHT_INITIAL_C8D4C = SHADOW_PRODUCER_FIXTURE_DATA_D_8011A9D8;
constexpr uint32_t LIGHT_INITIAL_C8E84 = SHADOW_PRODUCER_FIXTURE_DATA_D_8011A9E0;
constexpr uint32_t DESCRIPTORS = SHADOW_PRODUCER_FIXTURE_DATA_D_80132ED0;
constexpr uint32_t ALIVE_BITS = SHADOW_PRODUCER_FIXTURE_DATA_D_80135450;
constexpr uint32_t DESCRIPTOR_STRIDE = SHADOW_PRODUCER_FIXTURE_DATA_D_80132ED0_VIEW_BYTES / TOOIE_BRIDGE_SLOT_COUNT;
static_assert(DESCRIPTOR_STRIDE == 0x30u, "bk_actor_birth descriptor stride 0x30");

// SHADOW_GUARDED_DIVISION_LINKED_63: the one admitted do_break site, measured by the extractor from the same-run
// func_800A5EC4 body and checked to be an instruction inside its extent.
constexpr uint32_t A5EC4_BREAK_PC = SHADOW_PRODUCER_FIXTURE_A5EC4_BREAK_PC;
// Measured frame_bytes of func_800A6250: its incoming fifth (alpha) word is at its SP + frame + 16.
constexpr uint32_t A6250_FRAME_BYTES = SHADOW_PRODUCER_FIXTURE_A6250_FRAME_BYTES;

// ---- Synthetic case addresses: below the authored image and above the original data views ----
constexpr uint32_t RECEIVER = 0x80400000u;
constexpr uint32_t NESTED_RECEIVER = 0x80400200u;
constexpr uint32_t ORIGIN = 0x80410000u;
constexpr uint32_t NORMAL = 0x80410010u;
constexpr uint32_t DIRECTION = 0x80410020u;
constexpr uint32_t GFX_BUFFER = 0x80420000u;
constexpr uint32_t FOREIGN_SLOT = 0x80430000u;
constexpr uint32_t FOREIGN_BUFFER = 0x80432000u;
constexpr uint32_t LIGHT_VECTOR = 0x80440000u;
constexpr uint32_t GROWN_LIGHT_VECTOR = 0x80440080u;
constexpr uint32_t LIGHT_RECORDS = 0x80440100u;
constexpr uint32_t MODEL_REQUESTED = 0x80450100u;
constexpr uint32_t MODEL_CURRENT = 0x80450180u;
constexpr uint32_t MODEL_BACKPACK = 0x80450300u;
constexpr uint32_t MODEL_BLOB = 0x80450400u;
constexpr uint32_t DATA_PLAYER = 0x80450500u;
constexpr uint32_t DATA_PRELOAD = 0x80450580u;
constexpr uint32_t DATA_CURRENT = 0x80450600u;
constexpr uint32_t DATA_REQUESTED = 0x80450680u;
constexpr uint32_t DATA_RADIUS = 0x80450700u;
constexpr uint32_t FRAMEBUFFER = 0x80460000u;
constexpr uint32_t FRAMEBUFFER_PHYSICAL = 0x00460000u;
constexpr uint32_t TRANSFER_SLOT = 0x80470000u;
constexpr uint32_t TRANSFER_OLD = 0x80470100u;
constexpr uint32_t TRANSFER_NEW = 0x80470200u;
constexpr uint32_t STACK_TOP = 0x80600000u;
constexpr uint32_t ENTRY_SP = STACK_TOP - SHADOW_PRODUCER_FIXTURE_INCOMING_ARGUMENT_BYTES;
constexpr uint32_t STACK_LOW = ENTRY_SP - SHADOW_PRODUCER_FIXTURE_STACK_BYTES;
constexpr uint32_t NESTED_RETURN_SENTINEL = 0x80700F40u;
constexpr uint32_t CANARY = 0x5AFEC0D0u;
constexpr uint32_t COMMAND_SENTINEL = 0xDDDD0000u;
static_assert(RECEIVER > SHADOW_PRODUCER_FIXTURE_DATA_D_80135450 + SHADOW_PRODUCER_FIXTURE_DATA_D_80135450_VIEW_BYTES &&
    NESTED_RETURN_SENTINEL < SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN, "synthetic ranges are disjoint from image and data");

constexpr uint32_t OWNER_SLOT = 3u;
constexpr uint32_t LIVE_DESCRIPTOR_SLOT = 7u;
constexpr uint32_t LIVE_BIRTH = 5u;
constexpr uint32_t PLAYER = 1u;
constexpr uint32_t PRELOAD_REQUEST = 9u;
constexpr uint32_t MODEL_ID = 0x44u;
constexpr uint32_t ONE = 0x3F800000u;
constexpr uint32_t MINUS_ONE = 0xBF800000u;
constexpr uint32_t NEGATIVE_ZERO = 0x80000000u;

uint32_t expected_mode_push_word = 0x64000019u;

// ---- Recorded trace ----
// Every boundary event starts with a0, a1, a2, a3, f12, f14 and SP; declared extras follow at X0.
struct Event {
    std::string name;
    std::vector<uint32_t> words;
};
std::vector<Event> events;
constexpr size_t A0 = 0, A1 = 1, A2 = 2, A3 = 3, F12 = 4, F14 = 5, SP = 6, X0 = 7;
// Helper forwarders: the caller's SP+16 word, then the actual helper v0.
constexpr size_t HELPER_STACK_WORD = 7, HELPER_RESULT = 8;
// func_800DE448: model word (SP+16), rotation vector, then the real scope state at the call.
constexpr size_t DRAW_MODEL = 7, DRAW_ROTATION = 8, DRAW_KIND = 11, DRAW_ID = 12, DRAW_BASE = 13,
    DRAW_ATTACHMENTS = 14, DRAW_PENDING = 15, DRAW_DEPTH = 16, DRAW_CURRENT_ID = 17, DRAW_PROJECTED = 19,
    DRAW_PROJECTION_OPEN = 21, DRAW_BODY_FRAME = 22, DRAW_NESTING = 23;

struct Call {
    size_t index;
    uint32_t a[4];
    uint32_t sp;
};

Call enter(const char* name, recomp_context* ctx) {
    Call call{events.size(), {uint32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6), uint32_t(ctx->r7)},
        uint32_t(ctx->r29)};
    events.push_back(Event{name, {call.a[0], call.a[1], call.a[2], call.a[3], ctx->f12.u32l, ctx->f14.u32l, call.sp}});
    return call;
}

void record(const Call& call, uint32_t word) {
    events[call.index].words.push_back(word);
}

void record_words(const Call& call, uint32_t address, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) {
        record(call, read_guest_word(address + 4u * i));
    }
}

size_t count_of(const std::string& name) {
    size_t found = 0;
    for (const Event& event : events) {
        if (event.name == name) {
            ++found;
        }
    }
    return found;
}

const std::vector<uint32_t>& nth(const std::string& name, size_t index) {
    for (const Event& event : events) {
        if (event.name != name) {
            continue;
        }
        if (index == 0) {
            return event.words;
        }
        --index;
    }
    throw Fail("missing event " + name);
}

const std::vector<uint32_t>& one(const std::string& name) {
    require(count_of(name) == 1u, "exactly one " + name + " (found " + std::to_string(count_of(name)) + ")");
    return nth(name, 0);
}

// The ordered occurrences of exactly the names listed in `expected`.
void expect_sequence(const std::vector<std::string>& expected, const std::string& why) {
    std::vector<std::string> got;
    for (const Event& event : events) {
        if (std::find(expected.begin(), expected.end(), event.name) != expected.end()) {
            got.push_back(event.name);
        }
    }
    if (got != expected) {
        std::string text;
        for (const std::string& name : got) {
            text += name + " ";
        }
        throw Fail(why + ": actual order " + text);
    }
}

void expect_word(uint32_t got, uint32_t want, const std::string& why) {
    require(got == want, why + ": " + hex_word(got) + " != " + hex_word(want));
}

void expect_count(const std::string& name, size_t want, const std::string& why) {
    require(count_of(name) == want, why + ": " + name + " called " + std::to_string(count_of(name)) + " times, expected " +
        std::to_string(want));
}

void expect_extras(const std::vector<uint32_t>& words, size_t first, std::initializer_list<uint32_t> want,
                   const std::string& why) {
    size_t index = first;
    for (uint32_t word : want) {
        require(index < words.size(), why + ": missing recorded word");
        expect_word(words[index], word, why + " word " + std::to_string(index - first));
        ++index;
    }
}

void expect_guest_words(uint32_t address, std::initializer_list<uint32_t> want, const std::string& why) {
    uint32_t offset = 0;
    for (uint32_t word : want) {
        expect_word(read_guest_word(address + offset), word, why + " at " + hex_word(address + offset));
        offset += 4u;
    }
}

void expect_command(uint32_t address, uint32_t word0, uint32_t word1, const std::string& why) {
    expect_word(read_guest_word(address), word0, why + " word0 at " + hex_word(address));
    expect_word(read_guest_word(address + 4u), word1, why + " word1 at " + hex_word(address));
}

void require_stack_address(uint32_t address, const std::string& why) {
    require(address >= STACK_LOW && address < ENTRY_SP, why + ": " + hex_word(address) + " is not in the subject stack");
}

// ---- FR0/FR1 context, normal-return preservation and volatile poison (maintained precedent) ----
enum class FloatMapping { Fr0, Fr1 };
FloatMapping float_mapping = FloatMapping::Fr0;
constexpr uint32_t STATUS_FR_BIT = 0x04000000u;

const char* mapping_name(FloatMapping mapping) {
    if (mapping == FloatMapping::Fr0) {
        return "FR0";
    }
    return "FR1";
}

void apply_float_mapping(recomp_context& context) {
    if (float_mapping == FloatMapping::Fr0) {
        context.f_odd = &context.f0.u32h;
        context.mips3_float_mode = 0;
        context.status_reg = 0u;
        return;
    }
    context.f_odd = &context.f1.u32l;
    context.mips3_float_mode = 1;
    context.status_reg = STATUS_FR_BIT;
}

bool odd_mapping_addresses_this_context(const recomp_context& context) {
    if (float_mapping == FloatMapping::Fr0) {
        return context.f_odd == &context.f0.u32h;
    }
    return context.f_odd == &context.f1.u32l;
}

void check_float_mapping(const recomp_context& context, const recomp_context& before, const std::string& when) {
    require(odd_mapping_addresses_this_context(context),
        when + ": f_odd addresses the executing context for " + mapping_name(float_mapping));
    require(context.mips3_float_mode == before.mips3_float_mode, when + ": mips3_float_mode preserved");
    require(context.status_reg == before.status_reg, when + ": status register preserved");
}

using GprMember = gpr recomp_context::*;
using FprMember = fpr recomp_context::*;
using GuestFunction = void (*)(uint8_t*, recomp_context*);

const GprMember CALLEE_GPRS[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18,
    &recomp_context::r19, &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r30};
const char* const CALLEE_GPR_NAMES[] = {"s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "gp", "s8"};
const FprMember CALLEE_FPRS[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22,
    &recomp_context::f23, &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
const GprMember SCRATCH_GPRS[] = {&recomp_context::r1, &recomp_context::r2, &recomp_context::r3,
    &recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7, &recomp_context::r8,
    &recomp_context::r9, &recomp_context::r10, &recomp_context::r11, &recomp_context::r12, &recomp_context::r13,
    &recomp_context::r14, &recomp_context::r15, &recomp_context::r24, &recomp_context::r25};
const FprMember SCRATCH_FPRS[] = {&recomp_context::f0, &recomp_context::f1, &recomp_context::f2,
    &recomp_context::f3, &recomp_context::f4, &recomp_context::f5, &recomp_context::f6, &recomp_context::f7,
    &recomp_context::f8, &recomp_context::f9, &recomp_context::f10, &recomp_context::f11, &recomp_context::f12,
    &recomp_context::f13, &recomp_context::f14, &recomp_context::f15, &recomp_context::f16, &recomp_context::f17,
    &recomp_context::f18, &recomp_context::f19};
const GprMember ARGUMENT_GPRS[] = {&recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7};

constexpr uint32_t CALLEE_GPR_SEED = 0xA5A50010u;
constexpr uint64_t CALLEE_FPR_SEED = 0x4142434400000020ull;
constexpr uint32_t POISON_GPR = 0xC1A0B000u;
constexpr uint64_t POISON_FPR = 0x7FF4C1A000000000ull;
constexpr uint32_t POISON_HI = 0xC1A0B0FEu;
constexpr uint32_t POISON_LO = 0xC1A0B0FFu;

// Initialize the caller's FINAL context object in place: f_odd addresses this object, never a temporary.
void seed_context(recomp_context& context, uint32_t stack_pointer) {
    context = recomp_context{};
    uint32_t seed_index = 0u;
    for (GprMember member : CALLEE_GPRS) {
        context.*member = sign_extend_guest_word(CALLEE_GPR_SEED + seed_index);
        seed_index += 1u;
    }
    for (FprMember member : CALLEE_FPRS) {
        (context.*member).u64 = CALLEE_FPR_SEED + seed_index;
        seed_index += 1u;
    }
    context.r29 = sign_extend_guest_word(stack_pointer);
    context.r31 = sign_extend_guest_word(SYNTHETIC_RETURN_ADDRESS);
    apply_float_mapping(context);
}

// Normal-return ABI check. Caller-saved outputs are deliberately not compared.
void check_preserved(const recomp_context& context, const recomp_context& before, const std::string& who) {
    size_t index = 0u;
    for (GprMember member : CALLEE_GPRS) {
        require(context.*member == before.*member, who + ": callee-saved " + CALLEE_GPR_NAMES[index] + " preserved");
        index += 1u;
    }
    uint32_t number = 20u;
    for (FprMember member : CALLEE_FPRS) {
        require((context.*member).u64 == (before.*member).u64,
            who + ": callee-saved f" + std::to_string(number) + " preserved");
        number += 1u;
    }
    require(context.r29 == before.r29, who + ": SP preserved");
    require(context.r31 == before.r31, who + ": RA preserved");
    check_float_mapping(context, before, who);
}

void poison_volatile_context(recomp_context* context) {
    uint32_t poison_index = 0u;
    for (GprMember member : SCRATCH_GPRS) {
        context->*member = sign_extend_guest_word(POISON_GPR + poison_index);
        poison_index += 1u;
    }
    for (FprMember member : SCRATCH_FPRS) {
        (context->*member).u64 = POISON_FPR + poison_index;
        poison_index += 1u;
    }
    context->hi = sign_extend_guest_word(POISON_HI);
    context->lo = sign_extend_guest_word(POISON_LO);
}

// ---- Per-case scripted service results (literals only) ----
std::map<std::string, std::deque<uint32_t>> scripted_returns;
std::map<std::string, uint32_t> steady_returns;
std::map<std::string, std::deque<std::vector<uint32_t>>> scripted_outputs;

void queue_returns(const std::string& name, std::initializer_list<uint32_t> words) {
    for (uint32_t word : words) {
        scripted_returns[name].push_back(word);
    }
}

void queue_output(const std::string& name, const std::vector<uint32_t>& words) {
    scripted_outputs[name].push_back(words);
}

uint32_t take_return(const std::string& name) {
    auto queued = scripted_returns.find(name);
    if (queued != scripted_returns.end() && !queued->second.empty()) {
        const uint32_t word = queued->second.front();
        queued->second.pop_front();
        return word;
    }
    auto steady = steady_returns.find(name);
    if (steady != steady_returns.end()) {
        return steady->second;
    }
    throw Fail("service " + name + " has no scripted return in this case");
}

bool take_output(const std::string& name, std::vector<uint32_t>& words) {
    auto queued = scripted_outputs.find(name);
    if (queued == scripted_outputs.end() || queued->second.empty()) {
        return false;
    }
    words = queued->second.front();
    queued->second.pop_front();
    return true;
}

// ---- Recording forwarder for the eight producer-called helpers ----
void forward_helper(const char* name, GuestFunction actual, uint8_t* rdram, recomp_context* ctx) {
    const Call call = enter(name, ctx);
    record(call, read_guest_word(call.sp + 16u));
    actual(rdram, ctx);
    require(uint32_t(ctx->r29) == call.sp, std::string(name) + ": actual helper returned with the caller SP");
    record(call, uint32_t(ctx->r2));
}

// ---- Actual extracted subjects ----
namespace actual_helpers {
#include "shadow_producer_fixture_declarations.inc"
#include "shadow_producer_fixture_helpers.inc"
}

// Transparent forwarders: identical rdram/context, no guest write, no return substitution, no guest frame.
// tooie_bk_scope_end stays the real transitive body reached by actual_helpers::tooie_bk_shadow_end.
namespace candidate {
#include "shadow_producer_fixture_declarations.inc"
RECOMP_FUNC void tooie_bk_shadow_route(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_bk_shadow_route", actual_helpers::tooie_bk_shadow_route, rdram, ctx);
}
RECOMP_FUNC void tooie_bk_shadow_light_event(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_bk_shadow_light_event", actual_helpers::tooie_bk_shadow_light_event, rdram, ctx);
}
RECOMP_FUNC void tooie_bk_shadow_begin(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_bk_shadow_begin", actual_helpers::tooie_bk_shadow_begin, rdram, ctx);
}
RECOMP_FUNC void tooie_bk_shadow_end(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_bk_shadow_end", actual_helpers::tooie_bk_shadow_end, rdram, ctx);
}
RECOMP_FUNC void tooie_shadow_rectangle_args(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_shadow_rectangle_args", actual_helpers::tooie_shadow_rectangle_args, rdram, ctx);
}
RECOMP_FUNC void tooie_shadow_mode_begin(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_shadow_mode_begin", actual_helpers::tooie_shadow_mode_begin, rdram, ctx);
}
RECOMP_FUNC void tooie_shadow_mode_end(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_shadow_mode_end", actual_helpers::tooie_shadow_mode_end, rdram, ctx);
}
RECOMP_FUNC void tooie_shadow_complete(uint8_t* rdram, recomp_context* ctx) {
    forward_helper("tooie_shadow_complete", actual_helpers::tooie_shadow_complete, rdram, ctx);
}
#include "shadow_producer_fixture_owners.inc"
}

// Explicit references to the eighteen expected subjects with the generated signature. Exact-set provenance
// is the extractor's fixed OWNERS+HELPERS validation; these references cannot rule out extra symbols.
const GuestFunction OWNER_BODIES[] = {candidate::func_800A5DB0, candidate::func_800A5EC4, candidate::func_800A6250,
    candidate::func_800A69F0, candidate::func_800A6B24, candidate::func_800C8A98, candidate::func_800C90AC,
    candidate::func_800C90D0, candidate::func_800C90F4};
const GuestFunction HELPER_BODIES[] = {actual_helpers::tooie_bk_shadow_route, actual_helpers::tooie_bk_shadow_light_event,
    actual_helpers::tooie_bk_shadow_begin, actual_helpers::tooie_bk_shadow_end, actual_helpers::tooie_bk_scope_end,
    actual_helpers::tooie_shadow_rectangle_args, actual_helpers::tooie_shadow_mode_begin,
    actual_helpers::tooie_shadow_mode_end, actual_helpers::tooie_shadow_complete};
static_assert(sizeof(OWNER_BODIES) / sizeof(OWNER_BODIES[0]) == SHADOW_PRODUCER_FIXTURE_OWNER_COUNT &&
    sizeof(HELPER_BODIES) / sizeof(HELPER_BODIES[0]) == SHADOW_PRODUCER_FIXTURE_HELPER_COUNT, "named subjects");

// ---- Original service doubles ----
enum class Returns { Nothing, Word, Float };
struct Snapshot {
    int argument;
    uint32_t words;
};

// Records the o32 words (and declared stack words and pointed-to inputs), poisons the volatile state, then
// writes only an optional scripted output at one pointer argument and the genuine return register.
void service(const char* name, recomp_context* ctx, Returns returns, int output_argument = -1,
             std::initializer_list<Snapshot> snapshots = {}, uint32_t stack_words = 0u) {
    const Call call = enter(name, ctx);
    for (uint32_t i = 0; i < stack_words; ++i) {
        record(call, read_guest_word(call.sp + 16u + 4u * i));
    }
    for (const Snapshot& snapshot : snapshots) {
        record_words(call, call.a[snapshot.argument], snapshot.words);
    }
    poison_volatile_context(ctx);
    std::vector<uint32_t> output;
    if (output_argument >= 0 && take_output(name, output)) {
        for (uint32_t i = 0; i < output.size(); ++i) {
            write_guest_word(call.a[output_argument] + 4u * i, output[i]);
        }
    }
    if (returns == Returns::Word) {
        ctx->r2 = sign_extend_guest_word(take_return(name));
    }
    if (returns == Returns::Float) {
        ctx->f0.u32l = take_return(name);
    }
}

// The three light-vector services also record the tracked slot 3 handle/birth and the reset counter at the
// call, proving the lifetime event ran before them.
void lights_dll_service(const char* name, recomp_context* ctx, bool returns_word) {
    const Call call = enter(name, ctx);
    record(call, read_guest_word(bks_light(3u, LIGHT_SLOT_HANDLE)));
    record(call, read_guest_word(bks_light(3u, LIGHT_SLOT_BIRTH)));
    record(call, read_guest_word(BKS_RESETS));
    poison_volatile_context(ctx);
    if (returns_word) {
        ctx->r2 = sign_extend_guest_word(take_return(name));
    }
}

extern "C" void _babackpack_entrypoint_1(uint8_t*, recomp_context* ctx) { service("_babackpack_entrypoint_1", ctx, Returns::Word); }
extern "C" void _babackpack_entrypoint_2(uint8_t*, recomp_context* ctx) { service("_babackpack_entrypoint_2", ctx, Returns::Nothing); }
extern "C" void _babackpack_get_scale(uint8_t*, recomp_context* ctx) { service("_babackpack_get_scale", ctx, Returns::Float); }
extern "C" void _bapreload_entrypoint_1(uint8_t*, recomp_context* ctx) { service("_bapreload_entrypoint_1", ctx, Returns::Word, 1); }
extern "C" void _gclightsDll_entrypoint_0(uint8_t*, recomp_context* ctx) { lights_dll_service("_gclightsDll_entrypoint_0", ctx, false); }
extern "C" void _gclightsDll_entrypoint_1(uint8_t*, recomp_context* ctx) { lights_dll_service("_gclightsDll_entrypoint_1", ctx, false); }
extern "C" void _gclightsDll_entrypoint_2(uint8_t*, recomp_context* ctx) { lights_dll_service("_gclightsDll_entrypoint_2", ctx, true); }
extern "C" void baroll_get(uint8_t*, recomp_context* ctx) { service("baroll_get", ctx, Returns::Float); }
extern "C" void func_80013A7C(uint8_t*, recomp_context* ctx) { service("func_80013A7C", ctx, Returns::Float); }
extern "C" void func_8001575C(uint8_t*, recomp_context* ctx) { service("func_8001575C", ctx, Returns::Word); }
extern "C" void func_80019CD4(uint8_t*, recomp_context* ctx) { service("func_80019CD4", ctx, Returns::Nothing); }
extern "C" void func_8008CA74(uint8_t*, recomp_context* ctx) { service("func_8008CA74", ctx, Returns::Word); }
extern "C" void func_80092738(uint8_t*, recomp_context* ctx) { service("func_80092738", ctx, Returns::Word); }
extern "C" void func_80092B04(uint8_t*, recomp_context* ctx) { service("func_80092B04", ctx, Returns::Word); }
extern "C" void func_80092BDC(uint8_t*, recomp_context* ctx) { service("func_80092BDC", ctx, Returns::Float); }
extern "C" void func_80092BE8(uint8_t*, recomp_context* ctx) { service("func_80092BE8", ctx, Returns::Float); }
extern "C" void func_80092E80(uint8_t*, recomp_context* ctx) { service("func_80092E80", ctx, Returns::Word); }
extern "C" void func_8009BFCC(uint8_t*, recomp_context* ctx) { service("func_8009BFCC", ctx, Returns::Float); }
extern "C" void func_800A06E8(uint8_t*, recomp_context* ctx) { service("func_800A06E8", ctx, Returns::Nothing); }
extern "C" void func_800A61D4(uint8_t*, recomp_context* ctx) { service("func_800A61D4", ctx, Returns::Nothing); }
extern "C" void func_800A7180(uint8_t*, recomp_context* ctx) { service("func_800A7180", ctx, Returns::Word); }
extern "C" void func_800AE708(uint8_t*, recomp_context* ctx) { service("func_800AE708", ctx, Returns::Nothing, 2); }
extern "C" void func_800B2354(uint8_t*, recomp_context* ctx) { service("func_800B2354", ctx, Returns::Float); }
extern "C" void func_800B27E0(uint8_t*, recomp_context* ctx) { service("func_800B27E0", ctx, Returns::Word); }
extern "C" void func_800B2840(uint8_t*, recomp_context* ctx) { service("func_800B2840", ctx, Returns::Word); }
extern "C" void func_800C6A7C(uint8_t*, recomp_context* ctx) { service("func_800C6A7C", ctx, Returns::Word, 2); }
extern "C" void func_800C8760(uint8_t*, recomp_context* ctx) { service("func_800C8760", ctx, Returns::Word); }
extern "C" void func_800C878C(uint8_t*, recomp_context* ctx) { service("func_800C878C", ctx, Returns::Word); }
extern "C" void func_800C8800(uint8_t*, recomp_context* ctx) { service("func_800C8800", ctx, Returns::Nothing, 1); }
extern "C" void func_800C8898(uint8_t*, recomp_context* ctx) { service("func_800C8898", ctx, Returns::Nothing, 1); }
extern "C" void func_800C89A8(uint8_t*, recomp_context* ctx) { service("func_800C89A8", ctx, Returns::Word); }
extern "C" void func_800C8CB8(uint8_t*, recomp_context* ctx) { service("func_800C8CB8", ctx, Returns::Nothing); }
extern "C" void func_800C8D4C(uint8_t*, recomp_context* ctx) { service("func_800C8D4C", ctx, Returns::Nothing); }
extern "C" void func_800C8E84(uint8_t*, recomp_context* ctx) { service("func_800C8E84", ctx, Returns::Nothing); }
extern "C" void func_800D674C(uint8_t*, recomp_context* ctx) { service("func_800D674C", ctx, Returns::Word); }
extern "C" void func_800DF330(uint8_t*, recomp_context* ctx) { service("func_800DF330", ctx, Returns::Word); }
extern "C" void func_800DF41C(uint8_t*, recomp_context* ctx) { service("func_800DF41C", ctx, Returns::Nothing); }
extern "C" void func_800DF540(uint8_t*, recomp_context* ctx) { service("func_800DF540", ctx, Returns::Nothing); }
extern "C" void func_800DF72C(uint8_t*, recomp_context* ctx) { service("func_800DF72C", ctx, Returns::Nothing); }
extern "C" void func_800DF830(uint8_t*, recomp_context* ctx) { service("func_800DF830", ctx, Returns::Nothing); }
extern "C" void func_800E7CF4(uint8_t*, recomp_context* ctx) { service("func_800E7CF4", ctx, Returns::Nothing); }
extern "C" void func_800EE780(uint8_t*, recomp_context* ctx) { service("func_800EE780", ctx, Returns::Nothing, -1, {{1, 3u}}); }
extern "C" void func_800EE7F8(uint8_t*, recomp_context* ctx) { service("func_800EE7F8", ctx, Returns::Nothing, 0); }
extern "C" void func_800EE97C(uint8_t*, recomp_context* ctx) { service("func_800EE97C", ctx, Returns::Nothing, 0); }
extern "C" void func_800EEAA4(uint8_t*, recomp_context* ctx) { service("func_800EEAA4", ctx, Returns::Float); }
extern "C" void func_800EF04C(uint8_t*, recomp_context* ctx) { service("func_800EF04C", ctx, Returns::Nothing, -1, {{0, 3u}, {1, 3u}}); }
extern "C" void func_800EF174(uint8_t*, recomp_context* ctx) { service("func_800EF174", ctx, Returns::Nothing, -1, {{1, 3u}}); }
extern "C" void func_800EF334(uint8_t*, recomp_context* ctx) { service("func_800EF334", ctx, Returns::Nothing); }
extern "C" void func_800EFA4C(uint8_t*, recomp_context* ctx) { service("func_800EFA4C", ctx, Returns::Nothing, 0); }
extern "C" void func_800EFB24(uint8_t*, recomp_context* ctx) { service("func_800EFB24", ctx, Returns::Nothing, 0); }
extern "C" void func_800EFD24(uint8_t*, recomp_context* ctx) { service("func_800EFD24", ctx, Returns::Nothing, 0); }
extern "C" void func_800F10B4(uint8_t*, recomp_context* ctx) { service("func_800F10B4", ctx, Returns::Float, -1, {}, 1u); }
extern "C" void func_800F23D0(uint8_t*, recomp_context* ctx) { service("func_800F23D0", ctx, Returns::Nothing, -1, {{1, 3u}}); }
extern "C" void func_800F254C(uint8_t*, recomp_context* ctx) { service("func_800F254C", ctx, Returns::Nothing); }
extern "C" void func_800F274C(uint8_t*, recomp_context* ctx) { service("func_800F274C", ctx, Returns::Nothing, 0); }
extern "C" void func_800F27D4(uint8_t*, recomp_context* ctx) { service("func_800F27D4", ctx, Returns::Nothing, -1, {{1, 16u}}); }
extern "C" void func_800F5410(uint8_t*, recomp_context* ctx) { service("func_800F5410", ctx, Returns::Word); }
extern "C" void func_800F554C(uint8_t*, recomp_context* ctx) { service("func_800F554C", ctx, Returns::Float); }
extern "C" void func_800F5680(uint8_t*, recomp_context* ctx) { service("func_800F5680", ctx, Returns::Nothing, 1); }
extern "C" void func_800F5BC4(uint8_t*, recomp_context* ctx) { service("func_800F5BC4", ctx, Returns::Float, 1); }
extern "C" void mlAbsF(uint8_t*, recomp_context* ctx) { service("mlAbsF", ctx, Returns::Float); }
extern "C" void mlMtxGet(uint8_t*, recomp_context* ctx) { service("mlMtxGet", ctx, Returns::Nothing); }
extern "C" void mlMtxRotPitch(uint8_t*, recomp_context* ctx) { service("mlMtxRotPitch", ctx, Returns::Nothing); }
extern "C" void mlMtxRotRoll(uint8_t*, recomp_context* ctx) { service("mlMtxRotRoll", ctx, Returns::Nothing); }
extern "C" void mlMtxRotYaw(uint8_t*, recomp_context* ctx) { service("mlMtxRotYaw", ctx, Returns::Nothing); }
extern "C" void osVirtualToPhysical(uint8_t*, recomp_context* ctx) { service("osVirtualToPhysical", ctx, Returns::Word); }
extern "C" void sqrtf_recomp(uint8_t*, recomp_context* ctx) { service("sqrtf_recomp", ctx, Returns::Float); }
extern "C" void vector_begin(uint8_t*, recomp_context* ctx) { service("vector_begin", ctx, Returns::Word); }
extern "C" void vector_end(uint8_t*, recomp_context* ctx) { service("vector_end", ctx, Returns::Word); }
extern "C" void vector_index_of(uint8_t*, recomp_context* ctx) { service("vector_index_of", ctx, Returns::Word); }
// The declared resource effect of a push may replace the vector pointer through its a0 slot.
extern "C" void vector_push_back(uint8_t*, recomp_context* ctx) { service("vector_push_back", ctx, Returns::Word, 0); }
extern "C" void func_800A89F8(uint8_t*, recomp_context* ctx) { service("func_800A89F8", ctx, Returns::Word); }
extern "C" void func_800EB854(uint8_t*, recomp_context* ctx) { service("func_800EB854", ctx, Returns::Word); }

// Literal projected screen point at a1 and visibility word at a2.
extern "C" void func_800E4190(uint8_t*, recomp_context* ctx) {
    const Call call = enter("func_800E4190", ctx);
    poison_volatile_context(ctx);
    std::vector<uint32_t> point;
    require(take_output("func_800E4190", point) && point.size() == 3u, "func_800E4190 has a scripted screen point");
    write_guest_word(call.a[1], point[0]);
    write_guest_word(call.a[1] + 4u, point[1]);
    write_guest_word(call.a[2], point[2]);
}

// Literal angle words at the receiver rotation pointers in a1 and a2.
extern "C" void func_800F1988(uint8_t*, recomp_context* ctx) {
    const Call call = enter("func_800F1988", ctx);
    poison_volatile_context(ctx);
    std::vector<uint32_t> angles;
    if (take_output("func_800F1988", angles)) {
        require(angles.size() == 2u, "func_800F1988 scripts two angle words");
        write_guest_word(call.a[1], angles[0]);
        write_guest_word(call.a[2], angles[1]);
    }
}

// Only func_800A6250 calls this service; its incoming alpha word sits above its measured frame.
extern "C" void func_800F53D0(uint8_t*, recomp_context* ctx) {
    const Call call = enter("func_800F53D0", ctx);
    record(call, read_guest_word(call.sp + A6250_FRAME_BYTES + 16u));
    poison_volatile_context(ctx);
    ctx->r2 = sign_extend_guest_word(take_return("func_800F53D0"));
}

// ---- func_800DE448: the one same-image draw component boundary ----
struct NestedPlan {
    bool armed = false;
    uint32_t receiver = 0u;
    uint32_t entries = 0u;
};
NestedPlan nested_plan;
uint32_t draw_nesting = 0u;

// Records the five o32 words, the call SP and the real BK scope state. It implements no draw, model or
// admission policy and never consumes own_draw_pending. In the one nested case it enters the actual A5DB0
// once from the outer A6250's first body draw, with no simulated guest frame.
extern "C" void func_800DE448(uint8_t* rdram, recomp_context* ctx) {
    const Call call = enter("func_800DE448", ctx);
    record(call, read_guest_word(call.sp + 16u));
    if (call.a[1] != 0u) {
        record_words(call, call.a[1], 3u);
    } else {
        record(call, 0u);
        record(call, 0u);
        record(call, 0u);
    }
    for (uint32_t address : {BK_OWNER_KIND, BK_OWNER_ID, BK_OWNER_BASE_ATTACHMENT, BK_OWNER_ATTACHMENTS,
             BK_OWNER_DRAW_PENDING, BK_SCOPE_DEPTH, BK_CURRENT_ID, BK_CURRENT_SKIP, BK_SHADOW_PROJECTED,
             BKS_PROJECTION, BKS_PROJECTION_OPEN, BKS_BODY_FRAME}) {
        record(call, read_guest_word(address));
    }
    record(call, draw_nesting);
    if (nested_plan.armed && draw_nesting == 0u && nested_plan.entries == 0u) {
        nested_plan.entries = 1u;
        draw_nesting = 1u;
        const gpr saved_return = ctx->r31;
        ctx->r4 = sign_extend_guest_word(nested_plan.receiver);
        ctx->r31 = sign_extend_guest_word(NESTED_RETURN_SENTINEL);
        const recomp_context at_boundary = *ctx;
        candidate::func_800A5DB0(rdram, ctx);
        check_preserved(*ctx, at_boundary, "nested A5DB0 through the DE448 boundary");
        // Only the boundary's own simulated call bookkeeping is restored; subject state is never repaired.
        ctx->r31 = saved_return;
        draw_nesting = 0u;
        events.push_back(Event{"nested_return", {read_guest_word(BK_OWNER_KIND), read_guest_word(BK_OWNER_BASE_ATTACHMENT),
            read_guest_word(BK_SCOPE_DEPTH), read_guest_word(BK_OWNER_ID)}});
    }
    poison_volatile_context(ctx);
}

// ---- Native and runtime boundaries ----
extern "C" void tooie_bridge_required_stop(uint8_t*, recomp_context* ctx) {
    const Call call = enter("tooie_bridge_required_stop", ctx);
    throw RequiredStop{call.a[0]};
}

// The selected rounded-zero guard is the only admitted break, and only in cases that arm it.
bool divisor_trap_armed = false;
extern "C" void do_break(uint32_t vram) {
    events.push_back(Event{"do_break", {vram}});
    if (divisor_trap_armed && vram == A5EC4_BREAK_PC) {
        throw DivisorTrap{vram};
    }
    throw Fail("unexpected do_break at " + hex_word(vram));
}

extern "C" recomp_func_t* get_function(int32_t vram) {
    throw Fail("unrecognized dynamic lookup get_function(" + hex_word(uint32_t(vram)) + ")");
}

extern "C" void switch_error(const char* func, uint32_t vram, uint32_t jtbl) {
    throw Fail(std::string("unrecognized switch in ") + func + " at " + hex_word(vram) + " table " + hex_word(jtbl));
}

// ---- Case execution and whole-RAM oracle ----
struct Range {
    uint32_t begin;
    uint32_t end;
};
std::vector<Range> allowed_writes;
recomp_context guest_context;
recomp_context entry_snapshot;
std::vector<std::string> completed_cases;

void allow(uint32_t address, uint32_t bytes) {
    allowed_writes.push_back(Range{address & ~3u, (address + bytes + 3u) & ~3u});
}

uint32_t word_before(uint32_t address) {
    check_access(address, WORD_BYTES);
    uint32_t value;
    std::memcpy(&value, ram_before.data() + (address - RAM_BASE), sizeof value);
    return value;
}

// Compares all RAM outside the case's finite declared write ranges once per case.
void check_ram(const std::string& who) {
    std::vector<Range> ranges = allowed_writes;
    std::sort(ranges.begin(), ranges.end(), [](const Range& left, const Range& right) { return left.begin < right.begin; });
    uint32_t from = 0u;
    auto compare = [&](uint32_t begin, uint32_t end) {
        if (end <= begin || std::memcmp(ram.data() + begin, ram_before.data() + begin, end - begin) == 0) {
            return;
        }
        for (uint32_t offset = begin; offset < end; ++offset) {
            if (ram[offset] != ram_before[offset]) {
                throw Fail(who + ": unexpected RAM write at guest byte " + hex_word(RAM_BASE + (offset ^ 3u)));
            }
        }
    };
    for (const Range& range : ranges) {
        compare(from, range.begin - RAM_BASE);
        from = std::max(from, range.end - RAM_BASE);
    }
    compare(from, RAM_BYTES);
}

void reset_case() {
    ram = pristine;
    guest_ram = ram.data();
    events.clear();
    scripted_returns.clear();
    steady_returns.clear();
    scripted_outputs.clear();
    allowed_writes.clear();
    nested_plan = NestedPlan{};
    draw_nesting = 0u;
    divisor_trap_armed = false;
    // Case input: a known nonzero frame. At frame 0 every pristine light route slot (drawn_frame 0) would count
    // as drawn this frame and be reserved.
    write_guest_word(BKF_FRAME, CASE_FLOAT_FRAME);
    steady_returns["func_800A89F8"] = 0u;
    steady_returns["func_800EB854"] = 0u;
    steady_returns["func_800A7180"] = ORIGINAL_CURSOR_SLOT;
    steady_returns["func_8001575C"] = FRAMEBUFFER;
    steady_returns["osVirtualToPhysical"] = FRAMEBUFFER_PHYSICAL;
    for (uint32_t i = 0; i < 16u; ++i) {
        write_guest_word(STACK_LOW - 64u + 4u * i, CANARY + i);
        write_guest_word(STACK_TOP + 4u * i, CANARY + 0x40u + i);
    }
}

// Calls a subject from the entry SP with the 32-byte incoming argument reservation (16-byte home area plus
// up to three stack words, as func_800A5EC4 needs). Normal returns are checked for ABI preservation.
void invoke(GuestFunction subject, std::initializer_list<uint32_t> arguments, const std::string& who) {
    require(arguments.size() <= 7u, who + ": at most seven o32 argument words fit the entry reservation");
    seed_context(guest_context, ENTRY_SP);
    uint32_t index = 0u;
    for (uint32_t word : arguments) {
        if (index < 4u) {
            guest_context.*ARGUMENT_GPRS[index] = sign_extend_guest_word(word);
        } else {
            write_guest_word(ENTRY_SP + 16u + 4u * (index - 4u), word);
        }
        ++index;
    }
    allow(STACK_LOW, ENTRY_SP + SHADOW_PRODUCER_FIXTURE_INCOMING_ARGUMENT_BYTES - STACK_LOW);
    ram_before = ram;
    entry_snapshot = guest_context;
    subject(guest_ram, &guest_context);
    check_preserved(guest_context, entry_snapshot, who);
}

uint32_t returned_word() {
    return uint32_t(guest_context.r2);
}

void done(const std::string& name) {
    completed_cases.push_back(std::string(mapping_name(float_mapping)) + " " + name);
}

// ---- Authored image and its linked state headers ----
// The extractor proves each state's image bytes are its current linked bytes. The runner checks only the header words
// it and the native readers depend on; the first-use behavior of the remaining fields is asserted by the cases.
struct InitialWord {
    uint32_t offset;
    uint32_t word;
};

void verify_header(const char* name, uint32_t base, uint32_t bytes, std::initializer_list<InitialWord> words) {
    for (const InitialWord& initial : words) {
        require(uint64_t(initial.offset) + 4u <= bytes,
            std::string(name) + " header word +" + std::to_string(initial.offset) + " lies outside its measured extent");
        expect_word(read_guest_word(base + initial.offset), initial.word,
            std::string(name) + " authored word +" + std::to_string(initial.offset));
    }
}

void load_fixture_image() {
    ram.assign(RAM_BYTES, 0u);
    guest_ram = ram.data();
    std::ifstream file(SHADOW_PRODUCER_FIXTURE_IMAGE_PATH, std::ios::binary);
    require(bool(file), std::string("cannot open the authored fixture image ") + SHADOW_PRODUCER_FIXTURE_IMAGE_PATH);
    const std::vector<uint8_t> image((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    require(image.size() == SHADOW_PRODUCER_FIXTURE_IMAGE_BYTES, "fixture image size differs from the bound extent");
    for (uint32_t offset = 0u; offset < image.size(); offset += 4u) {
        const uint32_t word = uint32_t(image[offset]) << 24 | uint32_t(image[offset + 1u]) << 16 |
            uint32_t(image[offset + 2u]) << 8 | uint32_t(image[offset + 3u]);
        write_guest_word(SHADOW_PRODUCER_FIXTURE_IMAGE_ORIGIN + offset, word);
    }
    // SHADOW_PRODUCER_INITIALIZERS_FINAL header words; every other byte is the linked image's.
    verify_header("tooie_bk_state", SHADOW_PRODUCER_FIXTURE_BK_STATE, SHADOW_PRODUCER_FIXTURE_BK_STATE_BYTES,
        {{0u, 0x424B5031u}, {4u, 1u}});
    verify_header("tooie_bk_shadow", SHADOW_PRODUCER_FIXTURE_BK_SHADOW, SHADOW_PRODUCER_FIXTURE_BK_SHADOW_BYTES,
        {{0u, 0x424B5331u}, {4u, 2u}});
    verify_header("tooie_bk_float", SHADOW_PRODUCER_FIXTURE_BK_FLOAT, SHADOW_PRODUCER_FIXTURE_BK_FLOAT_BYTES,
        {{0u, 0x00010000u}, {8u, 1u}, {20u, 0x00010000u}, {28u, 1u}});
    verify_header("tooie_bk_cut", SHADOW_PRODUCER_FIXTURE_BK_CUT, SHADOW_PRODUCER_FIXTURE_BK_CUT_BYTES,
        {{0u, 0x424B4331u}, {4u, 1u}});
    verify_header("tooie_render_bridge_state", SHADOW_PRODUCER_FIXTURE_BRIDGE_STATE,
        SHADOW_PRODUCER_FIXTURE_BRIDGE_STATE_BYTES, {{0u, 0x42524731u}, {4u, 5u}, {32u, 1u}});
    verify_header("tooie_camera_state", SHADOW_PRODUCER_FIXTURE_CAMERA_STATE, SHADOW_PRODUCER_FIXTURE_CAMERA_STATE_BYTES,
        {{1024u, 0x43414D32u}, {1028u, 2u}, {1064u, 0xA0000000u}, {1068u, 1u}, {1072u, 1u}, {1076u, 1u}});
    // shadow_pending: magic, and no epoch yet (the native End reader admits only a matching nonzero epoch).
    verify_header("shadow_pending", SHADOW_PRODUCER_FIXTURE_SHADOW_STATE, SHADOW_PRODUCER_FIXTURE_SHADOW_STATE_BYTES,
        {{0u, 0x53484403u}, {4u, 0u}});
    pristine = ram;
}

// ---- Synthetic case inputs ----
void seed_receiver(uint32_t receiver, float height, float ground, uint8_t flags) {
    write_guest_vector(receiver + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, 10.0f, height, -20.0f);
    write_guest_word(receiver + SHADOW_PRODUCER_RECEIVER_GROUND_OFFSET, fbits(ground));
    write_guest_word(receiver + SHADOW_PRODUCER_RECEIVER_SCALE_OFFSET, fbits(2.0f));
    write_guest_word(receiver + SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET, 0xD0D0D0D0u);
    write_guest_word(receiver + SHADOW_PRODUCER_RECEIVER_ROTATION_Y_OFFSET, 0xD1D1D1D1u);
    write_guest_halfword(receiver + SHADOW_PRODUCER_RECEIVER_OWNER_OFFSET - 2u, int16_t(0x7474));
    write_guest_halfword(receiver + SHADOW_PRODUCER_RECEIVER_OWNER_OFFSET,
        int16_t(OWNER_SLOT << SHADOW_PRODUCER_RECEIVER_OWNER_SLOT_SHIFT));
    write_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET - 2u, 0xC7u);
    write_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET - 1u, 0xD7u);
    write_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET, flags);
    write_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET + 1u, 0xF7u);
}

// Live receiver identity read by the actual bk_actor_birth (bk_pipeline.c): the receiver's first word is its
// descriptor pointer D_80132ED0 + slot * 0x30, bridge births[slot] is its creation birth, and the slot's
// D_80135450 alive bit is MSB first, 0x80 >> (slot & 7). Slot 7, birth 5.
void seed_live_identity(uint32_t receiver) {
    write_guest_word(receiver, DESCRIPTORS + LIVE_DESCRIPTOR_SLOT * DESCRIPTOR_STRIDE);
    const uint32_t alive = ALIVE_BITS + (LIVE_DESCRIPTOR_SLOT >> 3);
    write_guest_byte(alive, uint8_t(read_guest_byte(alive) | (0x80u >> (LIVE_DESCRIPTOR_SLOT & 7u))));
    write_guest_word(BRIDGE_BIRTHS + 4u * LIVE_DESCRIPTOR_SLOT, LIVE_BIRTH);
}

void expect_receiver_flags(uint32_t receiver, uint32_t expected, const std::string& why) {
    expect_word(read_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET), expected, why + ": completion byte +7E");
    expect_word(read_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET - 2u), 0xC7u, why + ": byte +7C kept");
    expect_word(read_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET - 1u), 0xD7u, why + ": byte +7D kept");
    expect_word(read_guest_byte(receiver + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET + 1u), 0xF7u, why + ": byte +7F kept");
}

// Scope fields the actual begin/end/scope-end bodies may write: owner, scopes[0..1], current ID/skip, depth,
// shadow body/projected words, and the BKS body frame, projection, counters and this owner slot's birth.
void allow_scope_state(uint32_t slot) {
    allow(BK_OWNER, uint32_t(sizeof(TooieBkOwner)));
    allow(BK_SCOPES, 2u * uint32_t(sizeof(TooieBkScope)));
    allow(BK_CURRENT_ID, 4u);
    allow(BK_CURRENT_SKIP, 4u);
    allow(BK_SCOPE_DEPTH, 4u);
    allow(BK_SHADOW_BODY_ID, 4u);
    allow(BK_SHADOW_BODY_SNAP, 4u);
    allow(BK_SHADOW_PROJECTED, 4u);
    allow(BKS_BODY_FRAME, 4u);
    allow(BKS_PROJECTION, 4u);
    allow(BKS_PROJECTION_OPEN, 4u);
    allow(BKS_SCOPES, 4u);
    allow(BKS_UNTAGGED, 4u);
    allow(BKS_DISCONTINUITIES, 4u);
    allow(BKS_BIRTH + 4u * slot, 4u);
    allow(BKS_BIRTH_FRAME + 4u * slot, 4u);
}

void allow_shadow_pending() {
    allow(SHADOW_COMPOSITE, 4u);
    allow(SHADOW_MODE_OPEN, 4u);
    allow(SHADOW_FAULT, 4u);
    allow(SHADOW_ARGS, 16u);
    allow(BKS_BODY_FRAME, 4u);
}

void expect_closed_scope(const std::string& who) {
    expect_word(read_guest_word(BK_OWNER_KIND), TOOIE_BK_OWNER_NONE, who + ": owner restored to NONE");
    expect_word(read_guest_word(BK_SCOPE_DEPTH), 0u, who + ": scope depth restored");
    expect_word(read_guest_word(BKS_PROJECTION_OPEN), 0u, who + ": projection closed");
    expect_word(read_guest_word(BKS_PROJECTION), 0u, who + ": projection ID cleared");
}

void expect_draw_words(const std::vector<uint32_t>& draw, uint32_t position, uint32_t rotation, uint32_t scale,
                       uint32_t model, const std::string& why) {
    expect_word(draw[A0], position, why + ": DE448 a0 position");
    expect_word(draw[A1], rotation, why + ": DE448 a1 rotation");
    expect_word(draw[A2], scale, why + ": DE448 a2 carries the scale f32 bits");
    expect_word(draw[A3], 0u, why + ": DE448 a3 zero");
    expect_word(draw[DRAW_MODEL], model, why + ": DE448 fifth word model resource");
}

void require_admitted(const std::vector<uint32_t>& draw, uint32_t key, const std::string& why) {
    require(draw[DRAW_KIND] == TOOIE_BK_OWNER_SHADOW,
        why + ": actual begin admitted the live receiver (confirm the live identity seed if this fails)");
    expect_word(draw[DRAW_BASE], key, why + ": scope keyed by this activation");
    expect_word(draw[DRAW_PENDING], 1u, why + ": own draw pending");
    expect_word(draw[DRAW_DEPTH], 1u, why + ": one scope open");
    require(draw[DRAW_ID] != 0u && draw[DRAW_ID] == draw[DRAW_CURRENT_ID], why + ": nonzero shadow ID is current");
    expect_word(draw[DRAW_PROJECTION_OPEN], 1u, why + ": projection open for the draw");
}

// ---- Blob A5DB0 ----
const std::vector<std::string> BLOB_ORDER = {"func_800EE7F8", "func_800F10B4", "func_800F554C", "func_800F5680",
    "func_800F1988", "func_800EF334", "func_800EE780", "func_800DF830", "func_800D674C", "tooie_bk_shadow_begin",
    "func_800DE448", "tooie_bk_shadow_end"};

void script_blob() {
    queue_output("func_800EE7F8", {fbits(10.0f), fbits(50.0f), fbits(-20.0f)});
    queue_returns("func_800F10B4", {fbits(0.25f)});
    queue_returns("func_800F554C", {fbits(1.5f)});
    queue_output("func_800F5680", {0u, ONE, 0u});
    queue_output("func_800F1988", {fbits(0.125f), fbits(-0.5f)});
    queue_returns("func_800D674C", {MODEL_BLOB});
}

void run_blob(const std::string& who) {
    allow(RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET, 8u);
    allow_scope_state(OWNER_SLOT);
    invoke(candidate::func_800A5DB0, {RECEIVER}, who);
    expect_sequence(BLOB_ORDER, who + ": original A5DB0 order");
    const auto& begin = one("tooie_bk_shadow_begin");
    expect_word(begin[A0], RECEIVER, who + ": begin receiver");
    expect_word(begin[A2], SHADOW_PRODUCER_SEAM_BLOB, who + ": blob seam");
    require_stack_address(begin[A1], who + ": activation key");
    expect_word(one("tooie_bk_shadow_end")[A0], begin[A1], who + ": end uses the same key");
    const auto& draw = one("func_800DE448");
    require_stack_address(draw[A1], who + ": rotation vector");
    expect_draw_words(draw, RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, draw[A1], fbits(0.75f), MODEL_BLOB, who);
    expect_extras(draw, DRAW_ROTATION, {fbits(0.125f), fbits(-0.5f), 0u}, who + ": rotation from receiver angles");
}

void case_blob_admitted() {
    const std::string who = "A5DB0 admitted blob";
    reset_case();
    seed_receiver(RECEIVER, 50.0f, 20.0f, 0x42u);
    seed_live_identity(RECEIVER);
    script_blob();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    const uint32_t discontinuities = read_guest_word(BKS_DISCONTINUITIES);
    run_blob(who);
    const auto& copy = one("func_800EE7F8");
    expect_word(copy[A1], RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, who + ": ground point copies position");
    require_stack_address(copy[A0], who + ": ground point");
    const auto& height = one("func_800F10B4");
    expect_word(height[F12], fbits(30.0f), who + ": copied y - ground in f12");
    expect_word(height[F14], 0u, who + ": in_min in f14");
    expect_word(height[A2], fbits(300.0f), who + ": in_max bits in a2");
    expect_word(height[A3], fbits(0.43f), who + ": out_min bits in a3");
    expect_word(height[X0], fbits(0.28f), who + ": out_max bits at SP+16");
    expect_word(one("func_800F554C")[A0], OWNER_SLOT, who + ": scale by owner slot");
    const auto& normal = one("func_800F5680");
    expect_word(normal[A0], OWNER_SLOT, who + ": normal by owner slot");
    const auto& angles = one("func_800F1988");
    expect_word(angles[A0], normal[A1], who + ": angles of the ground normal");
    expect_word(angles[A1], RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET, who + ": receiver rotation x");
    expect_word(angles[A2], RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_Y_OFFSET, who + ": receiver rotation y");
    const auto& tilt = one("func_800EF334");
    expect_word(tilt[A0], normal[A1], who + ": normal scaled");
    expect_word(tilt[A1], 0u, who + ": factor 0.0f bits");
    const auto& place = one("func_800EE780");
    expect_word(place[A0], RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, who + ": receiver position result");
    expect_word(place[A1], copy[A0], who + ": ground point");
    expect_word(place[A2], normal[A1], who + ": ground normal");
    expect_extras(place, X0, {fbits(10.0f), fbits(20.0f), fbits(-20.0f)}, who + ": ground point y replaced by ground");
    expect_word(one("func_800DF830")[A0], 3u, who + ": mode 3");
    expect_word(one("func_800D674C")[A0], 0x637u, who + ": blob model 0x637");
    const auto& draw = one("func_800DE448");
    require_admitted(draw, one("tooie_bk_shadow_begin")[A1], who);
    expect_word(draw[DRAW_PROJECTED], 0u, who + ": blob scope is not projected");
    expect_closed_scope(who);
    expect_word(read_guest_word(BKS_SCOPES), scopes + 1u, who + ": one scope counted");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged, who + ": not untagged");
    expect_word(read_guest_word(BKS_DISCONTINUITIES), discontinuities + 1u, who + ": first receiver birth skips");
    expect_word(read_guest_word(BKS_BIRTH + 4u * OWNER_SLOT), LIVE_BIRTH, who + ": owner slot birth recorded");
    expect_word(read_guest_word(RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET), fbits(0.125f), who + ": angle x");
    expect_word(read_guest_word(RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_Y_OFFSET), fbits(-0.5f), who + ": angle y");
    check_ram(who);
    done(who);
}

void case_blob_refused_unlive() {
    const std::string who = "A5DB0 invalid birth refusal";
    reset_case();
    seed_receiver(RECEIVER, 50.0f, 20.0f, 0x42u);
    script_blob();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    run_blob(who);
    const auto& draw = one("func_800DE448");
    expect_word(draw[DRAW_KIND], TOOIE_BK_OWNER_NONE, who + ": the original draw runs without an owner");
    expect_word(draw[DRAW_ID], 0u, who + ": no borrowed shadow ID");
    expect_word(draw[DRAW_CURRENT_ID], 0u, who + ": no current ID");
    expect_word(draw[DRAW_DEPTH], 0u, who + ": no scope");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged + 1u, who + ": counted untagged");
    expect_word(read_guest_word(BKS_SCOPES), scopes, who + ": no scope counted");
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

void case_blob_refused_enclosing() {
    const std::string who = "A5DB0 enclosing owner refusal";
    reset_case();
    seed_receiver(RECEIVER, 50.0f, 20.0f, 0x42u);
    seed_live_identity(RECEIVER);
    // Synthetic enclosing actor scope as a case input; no construction call is claimed.
    write_guest_word(BK_OWNER_KIND, TOOIE_BK_OWNER_ACTOR);
    write_guest_word(BK_OWNER_ID, 0x50000100u);
    write_guest_word(BK_CURRENT_ID, 0x50000100u);
    write_guest_word(BK_SCOPE_DEPTH, 1u);
    script_blob();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    run_blob(who);
    const auto& draw = one("func_800DE448");
    expect_word(draw[DRAW_KIND], TOOIE_BK_OWNER_ACTOR, who + ": the enclosing owner stays");
    expect_word(draw[DRAW_ID], 0x50000100u, who + ": no shadow ID replaces the enclosing ID");
    expect_word(draw[DRAW_DEPTH], 1u, who + ": no shadow scope opened");
    expect_word(read_guest_word(BK_OWNER_KIND), TOOIE_BK_OWNER_ACTOR, who + ": end leaves the enclosing owner");
    expect_word(read_guest_word(BK_OWNER_ID), 0x50000100u, who + ": enclosing ID kept");
    expect_word(read_guest_word(BK_SCOPE_DEPTH), 1u, who + ": enclosing depth kept");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged, who + ": returns before counting");
    expect_word(read_guest_word(BKS_SCOPES), scopes, who + ": no scope counted");
    check_ram(who);
    done(who);
}

// ---- A6250 inputs and shared oracles ----
struct ScreenPoint {
    float x;
    float y;
};
// Literal per-corner projected points: clipping to 0..304 and 0..228 and truncation give 0,30 304x198.
const std::vector<ScreenPoint> CLIPPED_SCREENS = {{50.0f, 30.75f}, {-5.5f, 90.0f}, {40.0f, 35.0f}, {310.25f, 80.0f},
    {55.0f, 240.0f}, {45.0f, 40.0f}, {65.0f, 70.0f}, {52.0f, 50.0f}};
// Literal points with bounds 10..41.5 and 20..37: rectangle 10,20 31x17.
const std::vector<ScreenPoint> SMALL_SCREENS = {{10.0f, 20.0f}, {41.5f, 37.0f}, {20.0f, 25.0f}, {30.0f, 30.0f},
    {15.0f, 22.0f}, {25.0f, 33.0f}, {35.0f, 28.0f}, {40.0f, 36.0f}};

struct A6250Plan {
    uint32_t current = MODEL_REQUESTED;
    uint32_t preloaded = 0u;
    std::vector<uint32_t> dots = {fbits(0.5f)};
    uint32_t backpack = 0u;
    uint32_t body_scale = fbits(1.25f);
    uint32_t corner_scale = fbits(3.0f);
    uint32_t composite_slot = ORIGINAL_CURSOR_SLOT;
    std::vector<ScreenPoint> screens = SMALL_SCREENS;
    size_t visible_corners = 8u;
};

// Scripted literal results for every A6250 service; branches not taken leave their entries unused.
void script_a6250(const A6250Plan& plan) {
    queue_returns("func_800F53D0", {PLAYER});
    queue_returns("func_800F5410", {PRELOAD_REQUEST});
    queue_output("_bapreload_entrypoint_1", {plan.preloaded});
    queue_returns("_bapreload_entrypoint_1", {MODEL_ID});
    queue_returns("func_800D674C", {MODEL_REQUESTED});
    queue_returns("func_80092B04", {plan.current});
    queue_output("func_800F274C", {ONE, 0u, 0u, 0u, 0u, ONE, 0u, 0u, 0u, 0u, ONE, 0u, 0u, 0u, 0u, ONE});
    for (uint32_t dot : plan.dots) {
        queue_returns("func_800EEAA4", {dot});
    }
    queue_returns("func_80013A7C", {fbits(0.7f)});
    queue_returns("func_80092BE8", {fbits(0.25f)});
    queue_returns("func_8009BFCC", {fbits(-0.5f)});
    queue_returns("baroll_get", {fbits(0.75f)});
    queue_returns("func_8008CA74", {DATA_PRELOAD});
    queue_returns("func_800DF330", {TRANSFER_SLOT});
    queue_returns("func_800B27E0", {DATA_CURRENT, DATA_REQUESTED});
    queue_returns("func_80092E80", {DATA_PLAYER});
    queue_returns("func_80092BDC", {plan.body_scale, plan.corner_scale});
    queue_returns("func_80092738", {plan.backpack});
    queue_returns("_babackpack_get_scale", {fbits(0.5f)});
    queue_returns("_babackpack_entrypoint_1", {MODEL_BACKPACK});
    queue_returns("func_800A7180", {ORIGINAL_CURSOR_SLOT, plan.composite_slot});
    queue_returns("func_800B2840", {DATA_RADIUS});
    queue_returns("func_800B2354", {fbits(4.0f)});
    for (size_t i = 0; i < plan.screens.size(); ++i) {
        queue_output("func_800E4190", {fbits(plan.screens[i].x), fbits(plan.screens[i].y), i < plan.visible_corners ? 1u : 0u});
    }
}

// Labelled setup step: the actual included route helper records the fallback route for direct A6250 cases.
// It runs before the case snapshot and is not part of the asserted trace.
void setup_fallback_route() {
    recomp_context setup;
    seed_context(setup, ENTRY_SP);
    setup.r4 = 0u;
    setup.r5 = 0u;
    actual_helpers::tooie_bk_shadow_route(guest_ram, &setup);
}

void seed_command_buffers() {
    write_guest_word(ORIGINAL_CURSOR_SLOT, GFX_BUFFER);
    write_guest_word(FOREIGN_SLOT, FOREIGN_BUFFER);
    for (uint32_t i = 0; i < 0x140u; ++i) {
        write_guest_word(GFX_BUFFER - 16u + 4u * i, COMMAND_SENTINEL + i);
        write_guest_word(FOREIGN_BUFFER - 16u + 4u * i, COMMAND_SENTINEL + 0x1000u + i);
    }
}

void seed_a6250(bool live) {
    seed_receiver(RECEIVER, 50.0f, 20.0f, 0x42u);
    if (live) {
        seed_live_identity(RECEIVER);
    }
    write_guest_vector(ORIGIN, 10.0f, 20.0f, 30.0f);
    write_guest_vector(NORMAL, 0.0f, 1.0f, 0.0f);
    write_guest_vector(DIRECTION, 0.0f, 1.0f, 0.0f);
    seed_command_buffers();
    setup_fallback_route();
}

void invoke_a6250(uint32_t alpha, const std::string& who) {
    invoke(candidate::func_800A6250, {RECEIVER, ORIGIN, NORMAL, DIRECTION, alpha}, who);
}

uint32_t expect_a6250_entry(uint32_t alpha, const std::string& who) {
    const auto& lookup = one("func_800F53D0");
    expect_word(lookup[A0], OWNER_SLOT, who + ": player by owner slot");
    expect_word(lookup[X0], alpha, who + ": incoming alpha word");
    expect_word(one("func_800F5410")[A0], OWNER_SLOT, who + ": preload request by owner slot");
    const auto& preload = one("_bapreload_entrypoint_1");
    expect_word(preload[A0], PRELOAD_REQUEST, who + ": preload request word");
    require_stack_address(preload[A1], who + ": preloaded flag");
    expect_word(one("func_800D674C")[A0], MODEL_ID, who + ": requested model id");
    const auto& current = one("func_80092B04");
    expect_word(current[A0], PLAYER, who + ": current model player");
    expect_word(current[A1], 0u, who + ": current model index 0");
    const auto& dot = nth("func_800EEAA4", 0);
    expect_word(dot[A0], DIRECTION, who + ": dot light direction");
    expect_word(dot[A1], NORMAL, who + ": dot surface normal");
    const uint32_t projection = one("func_800F274C")[A0];
    require_stack_address(projection, who + ": projection matrix");
    return projection;
}

void expect_projection(uint32_t projection, const std::string& who) {
    expect_word(one("mlMtxRotYaw")[F12], fbits(0.25f), who + ": yaw f12");
    expect_word(one("mlMtxRotPitch")[F12], fbits(-0.5f), who + ": pitch f12");
    expect_word(one("mlMtxRotRoll")[F12], fbits(0.75f), who + ": roll f12");
    for (const char* getter : {"func_80092BE8", "func_8009BFCC", "baroll_get", "func_800A06E8"}) {
        expect_word(one(getter)[A0], PLAYER, who + ": " + getter + " player");
    }
    const auto& combine = one("func_800F27D4");
    expect_word(combine[A0], one("mlMtxGet")[A0], who + ": orientation matrix");
    expect_word(combine[A1], projection, who + ": projection operand");
    expect_word(combine[A2], projection, who + ": projection result");
    // Literal oracle for normal (0,1,0), direction (0,1,0) and scripted dot 0.5 over the scripted base matrix.
    expect_extras(combine, X0, {ONE, NEGATIVE_ZERO, NEGATIVE_ZERO, 0u, NEGATIVE_ZERO, MINUS_ONE, NEGATIVE_ZERO, 0u,
        NEGATIVE_ZERO, NEGATIVE_ZERO, ONE, 0u, 0u, 0u, 0u, ONE}, who + ": oblique projection words");
    expect_word(nth("func_800DF540", 0)[A0], projection, who + ": body projection");
}

void expect_fill_prefix(const std::string& who) {
    expect_command(GFX_BUFFER, 0xE7000000u, 0u, who + ": fill pipe sync");
    expect_command(GFX_BUFFER + 8u, 0xFF48012Fu, FRAMEBUFFER + 0x80000000u, who + ": color image");
    expect_command(GFX_BUFFER + 16u, 0xE3000800u, 0x00000000u, who + ": pipeline NPRIMITIVE");
    expect_command(GFX_BUFFER + 24u, 0xE3000A01u, 0x00300000u, who + ": cycle FILL");
    expect_command(GFX_BUFFER + 32u, 0xF7000000u, 0xFFFEFFFEu, who + ": fill color");
    expect_command(GFX_BUFFER + 40u, 0xE200001Cu, 0u, who + ": render mode NOOP");
    expect_command(GFX_BUFFER + 48u, 0xF64BC38Cu, 0u, who + ": fill rectangle 0,0,303,227");
}

// Literal corner table for one radius; F23D0 transforms each corner in place, EF04C adds the origin.
void expect_corners(size_t first_transform, float r, uint32_t projection, size_t screened, const std::string& who) {
    const float table[8][3] = {{r, r, r}, {r, r, -r}, {r, 0.0f, r}, {r, 0.0f, -r}, {-r, r, r}, {-r, r, -r},
        {-r, 0.0f, r}, {-r, 0.0f, -r}};
    for (size_t i = 0; i < 8u; ++i) {
        const std::string corner = who + ": corner " + std::to_string(i);
        const auto& transform = nth("func_800F23D0", first_transform + i);
        expect_word(transform[A0], projection, corner + " projection");
        expect_word(transform[A1], transform[A2], corner + " in place");
        expect_extras(transform, X0, {fbits(table[i][0]), fbits(table[i][1]), fbits(table[i][2])}, corner + " words");
        const auto& add = nth("func_800EF04C", i);
        expect_word(add[A0], transform[A1], corner + " origin added");
        expect_word(add[A1], ORIGIN, corner + " origin pointer");
        expect_extras(add, X0 + 3u, {fbits(10.0f), fbits(20.0f), fbits(30.0f)}, corner + " origin words");
        if (i < screened) {
            expect_word(nth("func_800E4190", i)[A0], transform[A1], corner + " projected to screen");
        }
    }
    expect_count("func_800E4190", screened, who + ": screen projections up to the first invisible corner");
}

// RT64 gEXPushOtherMode: (RT64_EXTENDED_OPCODE 0x64 << 24) | G_EX_PUSHOTHERMODE_V1 0x19, then word1 0.
// Only a word0 mismatch is the designated ModeWordMismatch used by the strict negative.
void expect_mode_push(uint32_t address) {
    const uint32_t actual = read_guest_word(address);
    if (actual != expected_mode_push_word) {
        throw ModeWordMismatch(actual, expected_mode_push_word);
    }
    expect_word(read_guest_word(address + 4u), 0u, "gEXPushOtherMode word1 at " + hex_word(address));
}

// RT64 gEXPopOtherMode: (0x64 << 24) | G_EX_POPOTHERMODE_V1 0x1A, then word1 0.
void expect_mode_pop(uint32_t address, const std::string& who) {
    expect_command(address, 0x6400001Au, 0u, who + ": gEXPopOtherMode");
}

bool has_mode_extension(uint32_t from, uint32_t to) {
    for (uint32_t address = from; address < to; address += 8u) {
        if ((read_guest_word(address) >> 24) == 0x64u) {
            return true;
        }
    }
    return false;
}

// Literal compositor setup commands at `at`; returns the address of the first strip.
uint32_t expect_compositor_setup(uint32_t at, bool composite, uint32_t alpha_word, uint32_t tile_word0,
                                 const std::string& who) {
    expect_command(at, 0xDE000000u, DISPLAY_LIST_BEFORE - 0x80000000u, who + ": initial display list");
    expect_command(at + 8u, 0xF9000000u, 1u, who + ": blend color");
    uint32_t next = at + 16u;
    if (composite) {
        expect_mode_push(next);
        expect_command(next + 8u, 0xE3001001u, 0u, who + ": mode extension texture LUT none");
        next += 16u;
    }
    expect_command(next, 0xFA000000u, alpha_word, who + ": prim color alpha");
    expect_command(next + 8u, 0xFD48012Fu, FRAMEBUFFER_PHYSICAL, who + ": texture image physical result");
    expect_command(next + 16u, tile_word0, 0x07080200u, who + ": load tile");
    expect_command(next + 24u, tile_word0, 0x00080200u, who + ": render tile");
    return next + 32u;
}

// One strip: load sync, load tile, tile size, texture rectangle, RDPHALF_1 (s,t) and RDPHALF_2 (1.0, 1.0).
void expect_strip(uint32_t at, std::array<uint32_t, 7> words, const std::string& why) {
    expect_command(at, 0xE6000000u, 0u, why + " load sync");
    expect_command(at + 8u, words[0], words[1], why + " load tile");
    expect_command(at + 16u, words[2], words[3], why + " tile size");
    expect_command(at + 24u, words[4], words[5], why + " texture rectangle");
    expect_command(at + 32u, 0xE1000000u, words[6], why + " RDPHALF_1");
    expect_command(at + 40u, 0xF1000000u, 0x04000400u, why + " RDPHALF_2");
}

// The clipped 10,20 31x17 rectangle: width rounds to 32, one 17-row strip, no mode extension.
void expect_small_compositor(uint32_t at, const std::string& who) {
    const uint32_t strip = expect_compositor_setup(at, false, 0x64u, 0xF5480800u, who);
    expect_strip(strip, {0xF4028050u, 0x070A4090u, 0xF2028050u, 0x000A4090u, 0xE40A8094u, 0x00028050u, 0x01400280u},
        who + " strip");
    expect_command(strip + 48u, 0xDE000000u, DISPLAY_LIST_AFTER - 0x80000000u, who + ": final display list");
    require(!has_mode_extension(at, strip + 56u), who + ": no full-frame mode extension");
    const auto& begin = one("tooie_shadow_mode_begin");
    expect_word(begin[A0], at + 16u, who + ": mode begin cursor");
    expect_word(begin[HELPER_RESULT], at + 16u, who + ": plain mode begin returns the cursor");
    const auto& end = one("tooie_shadow_mode_end");
    expect_word(end[A0], strip + 48u, who + ": mode end cursor");
    expect_word(end[HELPER_RESULT], strip + 48u, who + ": plain mode end returns the cursor");
}

// ---- A6250 full production ----
void case_a6250_full_production() {
    const std::string who = "A6250 full production";
    reset_case();
    seed_a6250(true);
    A6250Plan plan;
    plan.backpack = 1u;
    plan.screens = CLIPPED_SCREENS;
    script_a6250(plan);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 1008u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    invoke_a6250(200u, who);
    std::vector<std::string> order = {"func_800F53D0", "func_800F5410", "_bapreload_entrypoint_1", "func_800D674C",
        "func_80092B04", "func_800F274C", "func_800EEAA4", "func_80019CD4", "func_80092BE8", "mlMtxRotYaw",
        "func_8009BFCC", "mlMtxRotPitch", "baroll_get", "mlMtxRotRoll", "mlMtxGet", "func_800F27D4", "func_80092E80",
        "func_800DF72C", "func_800A06E8", "func_800DF540", "func_800A61D4", "func_800A7180", "func_8001575C",
        "func_80092BDC", "tooie_bk_shadow_begin", "func_800DE448", "tooie_bk_shadow_end", "func_80092738",
        "_babackpack_entrypoint_2", "func_800DF540", "func_800A61D4", "_babackpack_get_scale", "_babackpack_entrypoint_1",
        "tooie_bk_shadow_begin", "func_800DE448", "tooie_bk_shadow_end", "func_800A7180", "func_800E7CF4",
        "func_800B2840", "func_800B2354", "func_80092BDC"};
    for (int i = 0; i < 8; ++i) {
        order.push_back("func_800F23D0");
        order.push_back("func_800EF04C");
    }
    for (int i = 0; i < 8; ++i) {
        order.push_back("func_800E4190");
    }
    for (const char* tail : {"func_8001575C", "tooie_shadow_rectangle_args", "tooie_shadow_mode_begin",
             "osVirtualToPhysical", "tooie_shadow_mode_end", "tooie_shadow_complete"}) {
        order.push_back(tail);
    }
    expect_sequence(order, who + ": original call order");
    const uint32_t projection = expect_a6250_entry(200u, who);
    expect_projection(projection, who);
    expect_word(one("func_80092E80")[A0], PLAYER, who + ": player data");
    expect_word(one("func_800DF72C")[A0], DATA_PLAYER, who + ": requested == current releases player data");
    expect_fill_prefix(who);
    const auto& body_begin = nth("tooie_bk_shadow_begin", 0);
    const auto& attachment_begin = nth("tooie_bk_shadow_begin", 1);
    const uint32_t key = body_begin[A1];
    require_stack_address(key, who + ": activation key");
    expect_word(body_begin[A0], RECEIVER, who + ": body receiver");
    expect_word(body_begin[A2], SHADOW_PRODUCER_SEAM_BODY, who + ": body seam");
    expect_word(attachment_begin[A1], key, who + ": attachment key");
    expect_word(attachment_begin[A2], SHADOW_PRODUCER_SEAM_ATTACHMENT, who + ": attachment seam");
    const auto& body = nth("func_800DE448", 0);
    expect_draw_words(body, ORIGIN, 0u, fbits(1.25f), MODEL_REQUESTED, who + " body");
    require_admitted(body, key, who + " body");
    expect_word(body[DRAW_ATTACHMENTS], 0u, who + ": body ordinal");
    expect_word(body[DRAW_PROJECTED], 1u, who + ": body projected");
    expect_word(body[DRAW_BODY_FRAME], key, who + ": tagged body frame");
    const auto& attachment = nth("func_800DE448", 1);
    expect_draw_words(attachment, ORIGIN, 0u, fbits(0.5f), MODEL_BACKPACK, who + " attachment");
    require_admitted(attachment, key, who + " attachment");
    expect_word(attachment[DRAW_ATTACHMENTS], 1u, who + ": attachment ordinal");
    require(attachment[DRAW_ID] != body[DRAW_ID], who + ": attachment ID differs from the body ID");
    for (size_t i = 0; i < 2u; ++i) {
        expect_word(nth("tooie_bk_shadow_end", i)[A0], key, who + ": end key");
    }
    for (const char* backpack : {"func_80092738", "_babackpack_entrypoint_2", "_babackpack_get_scale",
             "_babackpack_entrypoint_1"}) {
        expect_word(one(backpack)[A0], PLAYER, who + ": " + backpack + " player");
    }
    expect_word(nth("func_800DF540", 1)[A0], projection, who + ": attachment projection");
    expect_command(GFX_BUFFER + 56u, 0xE7000000u, 0u, who + ": composite pipe sync");
    expect_word(one("func_800E7CF4")[A0], ORIGINAL_CURSOR_SLOT, who + ": composite cursor slot");
    expect_word(one("func_800B2840")[A0], MODEL_REQUESTED, who + ": radius of the requested model");
    expect_word(one("func_800B2354")[A0], DATA_RADIUS, who + ": radius data");
    expect_corners(0u, 12.0f, projection, 8u, who);
    const auto& rectangle = one("tooie_shadow_rectangle_args");
    expect_word(rectangle[A0], key, who + ": rectangle key");
    expect_word(rectangle[A1], 0u, who + ": clipped x");
    expect_word(rectangle[A2], 30u, who + ": truncated y");
    expect_word(rectangle[A3], 304u, who + ": clipped width");
    expect_word(rectangle[HELPER_STACK_WORD], 198u, who + ": clipped height at SP+16");
    expect_word(rectangle[HELPER_RESULT], SHADOW_ARGS, who + ": rectangle result words");
    expect_guest_words(SHADOW_ARGS, {0u, 0u, 304u, 228u}, who + ": actual full-frame correction");
    const uint32_t c0 = GFX_BUFFER + 64u;
    const auto& begin_mode = one("tooie_shadow_mode_begin");
    expect_word(begin_mode[A0], c0 + 16u, who + ": mode begin at A5F84");
    expect_word(begin_mode[HELPER_RESULT], c0 + 32u, who + ": push and TLUT returned");
    const uint32_t strip = expect_compositor_setup(c0, true, 0x64u, 0xF5484C00u, who);
    require(strip == c0 + 64u, who + ": strips follow the setup");
    expect_strip(c0 + 64u, {0xF4000000u, 0x074BC030u, 0xF2000000u, 0x004BC030u, 0xE44C0034u, 0u, 0u}, who + " first strip");
    expect_strip(c0 + 880u, {0xF4000374u, 0x074BC38Cu, 0xF2000374u, 0x004BC38Cu, 0xE44C0390u, 0x00000374u, 0x00001BA0u},
        who + " final partial strip");
    expect_mode_pop(c0 + 928u, who);
    const auto& end_mode = one("tooie_shadow_mode_end");
    expect_word(end_mode[A0], c0 + 928u, who + ": mode end at A6180");
    expect_word(end_mode[HELPER_RESULT], c0 + 936u, who + ": pop returned");
    expect_command(c0 + 936u, 0xDE000000u, DISPLAY_LIST_AFTER - 0x80000000u, who + ": final display list");
    expect_word(read_guest_word(ORIGINAL_CURSOR_SLOT), c0 + 944u, who + ": published cursor");
    expect_word(one("tooie_shadow_complete")[A0], c0 + 944u, who + ": completion reads the original cursor");
    expect_word(one("osVirtualToPhysical")[A0], FRAMEBUFFER, who + ": physical framebuffer");
    expect_closed_scope(who);
    expect_word(read_guest_word(BKS_SCOPES), scopes + 2u, who + ": body and attachment scopes");
    expect_word(read_guest_word(SHADOW_COMPOSITE), 0u, who + ": completion clears composite");
    expect_word(read_guest_word(SHADOW_MODE_OPEN), 0u, who + ": mode closed");
    expect_word(read_guest_word(SHADOW_FAULT), 0u, who + ": no fault");
    expect_word(read_guest_word(BKS_BODY_FRAME), 0u, who + ": body frame cleared");
    check_ram(who);
    done(who);
}

// Outer A6250 body draw enters the actual A5DB0 once through DE448; no attachment reaches the A66C4 end.
void case_nested_blob_in_outer_body() {
    const std::string who = "A6250 body with one nested A5DB0, no attachment";
    reset_case();
    seed_a6250(true);
    seed_receiver(NESTED_RECEIVER, 50.0f, 20.0f, 0x42u);
    A6250Plan plan;
    plan.visible_corners = 0u;
    script_a6250(plan);
    script_blob();
    nested_plan.armed = true;
    nested_plan.receiver = NESTED_RECEIVER;
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 64u);
    allow(NESTED_RECEIVER + SHADOW_PRODUCER_RECEIVER_ROTATION_X_OFFSET, 8u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    invoke_a6250(200u, who);
    expect_sequence({"tooie_bk_shadow_begin", "func_800DE448", "func_800F10B4", "tooie_bk_shadow_begin", "func_800DE448",
        "tooie_bk_shadow_end", "nested_return", "tooie_bk_shadow_end", "func_80092738", "tooie_bk_shadow_end",
        "tooie_shadow_complete"}, who + ": nested order and A66C4 join");
    const uint32_t outer_key = nth("tooie_bk_shadow_begin", 0)[A1];
    const auto& inner_begin = nth("tooie_bk_shadow_begin", 1);
    const uint32_t inner_key = inner_begin[A1];
    require_stack_address(outer_key, who + ": outer key");
    require_stack_address(inner_key, who + ": inner key");
    require(inner_key != outer_key, who + ": distinct activation addresses");
    expect_word(inner_begin[A0], NESTED_RECEIVER, who + ": inner receiver");
    expect_word(inner_begin[A2], SHADOW_PRODUCER_SEAM_BLOB, who + ": inner blob seam");
    const auto& outer = nth("func_800DE448", 0);
    require_admitted(outer, outer_key, who + " outer body");
    expect_word(outer[DRAW_NESTING], 0u, who + ": outer draw");
    const auto& inner = nth("func_800DE448", 1);
    expect_word(inner[DRAW_NESTING], 1u, who + ": nested draw records only");
    expect_word(inner[A0], NESTED_RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, who + ": inner position");
    expect_word(inner[DRAW_MODEL], MODEL_BLOB, who + ": inner model");
    expect_word(inner[DRAW_KIND], TOOIE_BK_OWNER_SHADOW, who + ": inner refused inside the outer scope");
    expect_word(inner[DRAW_BASE], outer_key, who + ": outer scope still owns");
    expect_word(inner[DRAW_ID], outer[DRAW_ID], who + ": no new shadow ID borrowed");
    expect_word(inner[DRAW_DEPTH], 1u, who + ": no inner scope");
    expect_word(nth("tooie_bk_shadow_end", 0)[A0], inner_key, who + ": inner end key");
    expect_extras(one("nested_return"), 0u, {TOOIE_BK_OWNER_SHADOW, outer_key, 1u, outer[DRAW_ID]},
        who + ": inner end cannot close the outer scope");
    expect_word(nth("tooie_bk_shadow_end", 1)[A0], outer_key, who + ": outer body end");
    expect_word(nth("tooie_bk_shadow_end", 2)[A0], outer_key, who + ": A66C4 end without attachment");
    expect_count("_babackpack_entrypoint_2", 0u, who);
    expect_count("tooie_shadow_rectangle_args", 0u, who);
    expect_count("osVirtualToPhysical", 0u, who);
    expect_word(read_guest_word(BKS_SCOPES), scopes + 1u, who + ": only the outer scope");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged, who + ": inner refusal precedes counting");
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

// ---- A6250 alternate/resource paths ----
void case_a6250_preloaded_foreign_slot() {
    const std::string who = "A6250 preloaded replacement, foreign cursor slot";
    reset_case();
    seed_a6250(true);
    A6250Plan plan;
    plan.current = MODEL_CURRENT;
    plan.preloaded = 1u;
    plan.composite_slot = FOREIGN_SLOT;
    script_a6250(plan);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 56u);
    allow(FOREIGN_SLOT, 4u);
    allow(FOREIGN_BUFFER, 112u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    invoke_a6250(200u, who);
    expect_a6250_entry(200u, who);
    expect_word(one("func_8008CA74")[A0], PLAYER, who + ": preloaded data");
    expect_word(one("func_800DF41C")[A0], DATA_PRELOAD, who + ": preloaded replacement");
    for (const char* absent : {"func_800DF330", "func_800B27E0", "func_800AE708", "func_800DF72C", "func_80092E80",
             "tooie_shadow_rectangle_args"}) {
        expect_count(absent, 0u, who);
    }
    const uint32_t key = nth("tooie_bk_shadow_begin", 0)[A1];
    const auto& body = one("func_800DE448");
    require_admitted(body, key, who + " body");
    expect_word(body[DRAW_BODY_FRAME], key, who + ": body tagged");
    expect_command(FOREIGN_BUFFER, 0xE7000000u, 0u, who + ": composite pipe sync on the foreign cursor");
    expect_word(one("func_800E7CF4")[A0], FOREIGN_SLOT, who + ": foreign cursor slot");
    expect_small_compositor(FOREIGN_BUFFER + 8u, who);
    expect_word(read_guest_word(FOREIGN_SLOT), FOREIGN_BUFFER + 112u, who + ": foreign cursor published");
    expect_word(read_guest_word(ORIGINAL_CURSOR_SLOT), GFX_BUFFER + 56u, who + ": original cursor after fill");
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER + 56u, who + ": completion reads the original cursor");
    expect_guest_words(SHADOW_ARGS, {0u, 0u, 0u, 0u}, who + ": no rectangle correction");
    expect_word(read_guest_word(BKS_BODY_FRAME), 0u, who + ": completion clears body frame");
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

void case_a6250_transfer_early_corner() {
    const std::string who = "A6250 nonnull transfer, early corner failure";
    reset_case();
    seed_a6250(true);
    write_guest_word(TRANSFER_SLOT, TRANSFER_OLD);
    A6250Plan plan;
    plan.current = MODEL_CURRENT;
    plan.body_scale = fbits(1.75f);
    plan.corner_scale = fbits(2.0f);
    plan.visible_corners = 0u;
    script_a6250(plan);
    queue_output("func_800AE708", {TRANSFER_NEW});
    allow(TRANSFER_SLOT, 4u);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 64u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    invoke_a6250(200u, who);
    const uint32_t projection = expect_a6250_entry(200u, who);
    expect_projection(projection, who);
    expect_count("func_800DF330", 1u, who);
    expect_word(nth("func_800B27E0", 0)[A0], MODEL_CURRENT, who + ": current data");
    expect_word(nth("func_800B27E0", 1)[A0], MODEL_REQUESTED, who + ": requested data");
    expect_word(one("func_80092E80")[A0], PLAYER, who + ": player data");
    const auto& transfer = one("func_800AE708");
    expect_word(transfer[A0], DATA_PLAYER, who + ": transfer player data");
    expect_word(transfer[A1], DATA_CURRENT, who + ": transfer current data");
    expect_word(transfer[A2], TRANSFER_SLOT, who + ": transfer slot");
    expect_word(transfer[A3], DATA_REQUESTED, who + ": transfer requested data");
    expect_word(one("func_800DF72C")[A0], TRANSFER_NEW, who + ": release rereads the changed transfer word");
    expect_count("func_800DF41C", 0u, who);
    expect_word(one("func_800DE448")[A2], fbits(1.75f), who + ": body scale read");
    expect_corners(0u, 8.0f, projection, 1u, who);
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER + 64u, who + ": completion once");
    for (const char* absent : {"tooie_shadow_rectangle_args", "osVirtualToPhysical", "tooie_shadow_mode_begin"}) {
        expect_count(absent, 0u, who + ": no compositor on refused projection");
    }
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

void case_a6250_shallow_null_transfer_late_corner() {
    const std::string who = "A6250 shallow angle, null transfer, later corner failure";
    reset_case();
    seed_a6250(true);
    write_guest_word(TRANSFER_SLOT, 0u);
    A6250Plan plan;
    plan.current = MODEL_CURRENT;
    plan.dots = {fbits(0.2f), fbits(0.5f)};
    plan.visible_corners = 7u;
    script_a6250(plan);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 64u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    invoke_a6250(200u, who);
    std::vector<std::string> order = {"func_800EEAA4", "func_80013A7C", "func_800EE97C", "func_800F254C", "func_800F23D0",
        "func_800EEAA4", "func_80019CD4"};
    for (int i = 0; i < 8; ++i) {
        order.push_back("func_800F23D0");
    }
    expect_sequence(order, who + ": shallow-angle limit before the projection");
    const uint32_t projection = expect_a6250_entry(200u, who);
    expect_projection(projection, who);
    expect_word(one("func_80013A7C")[F12], fbits(0.4f), who + ": limit angle of 0.4f");
    const auto& axis = one("func_800EE97C");
    require_stack_address(axis[A0], who + ": limit axis");
    expect_word(axis[A1], NORMAL, who + ": axis normal");
    expect_word(axis[A2], DIRECTION, who + ": axis direction");
    const auto& rotation = one("func_800F254C");
    require_stack_address(rotation[A0], who + ": limit matrix");
    expect_word(rotation[A1], axis[A0], who + ": rotation axis");
    expect_word(rotation[A2], fbits(0.7f), who + ": rotation angle bits");
    const auto& limit = nth("func_800F23D0", 0);
    expect_word(limit[A0], rotation[A0], who + ": limit matrix applied");
    expect_word(limit[A1], DIRECTION, who + ": direction rotated");
    expect_word(limit[A2], NORMAL, who + ": second operand");
    expect_word(nth("func_800EEAA4", 1)[A0], DIRECTION, who + ": dot recomputed");
    expect_count("func_800AE708", 0u, who + ": null transfer");
    expect_count("func_800DF72C", 0u, who + ": null transfer releases nothing");
    expect_corners(1u, 12.0f, projection, 8u, who);
    expect_count("tooie_shadow_complete", 1u, who);
    expect_count("tooie_shadow_rectangle_args", 0u, who);
    expect_count("osVirtualToPhysical", 0u, who);
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

void case_a6250_refused_original_slot() {
    const std::string who = "A6250 admission refused, original slot";
    reset_case();
    seed_a6250(false);
    A6250Plan plan;
    script_a6250(plan);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 168u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    invoke_a6250(200u, who);
    const auto& body = one("func_800DE448");
    expect_word(body[DRAW_KIND], TOOIE_BK_OWNER_NONE, who + ": untagged body draw still runs");
    expect_word(body[DRAW_ID], 0u, who + ": no shadow ID");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged + 1u, who + ": counted untagged");
    const auto& rectangle = one("tooie_shadow_rectangle_args");
    expect_word(rectangle[A0], nth("tooie_bk_shadow_begin", 0)[A1], who + ": rectangle key");
    expect_word(rectangle[A1], 10u, who + ": x");
    expect_word(rectangle[A2], 20u, who + ": y");
    expect_word(rectangle[A3], 31u, who + ": width");
    expect_word(rectangle[HELPER_STACK_WORD], 17u, who + ": height");
    expect_guest_words(SHADOW_ARGS, {10u, 20u, 31u, 17u}, who + ": clipped arguments kept");
    expect_command(GFX_BUFFER + 56u, 0xE7000000u, 0u, who + ": composite pipe sync");
    expect_small_compositor(GFX_BUFFER + 64u, who);
    expect_word(read_guest_word(ORIGINAL_CURSOR_SLOT), GFX_BUFFER + 168u, who + ": published cursor");
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER + 168u, who + ": completion cursor");
    expect_word(read_guest_word(SHADOW_COMPOSITE), 0u, who + ": no composite");
    expect_closed_scope(who);
    check_ram(who);
    done(who);
}

// ---- Completion/failure prefixes ----
void case_a6250_dot_refusal() {
    const std::string who = "A6250 dot < 0.01 completion";
    reset_case();
    seed_a6250(true);
    write_guest_word(BKS_BODY_FRAME, 0x1234u);
    A6250Plan plan;
    plan.dots = {fbits(0.009f)};
    script_a6250(plan);
    allow_shadow_pending();
    invoke_a6250(200u, who);
    expect_sequence({"func_800F53D0", "func_800F5410", "_bapreload_entrypoint_1", "func_800D674C", "func_80092B04",
        "func_800F274C", "func_800EEAA4", "tooie_shadow_complete"}, who + ": early join");
    for (const char* absent : {"func_80019CD4", "func_800A7180", "tooie_bk_shadow_begin", "func_800DE448",
             "tooie_shadow_rectangle_args", "tooie_shadow_mode_begin"}) {
        expect_count(absent, 0u, who);
    }
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER, who + ": completion reads the original cursor");
    expect_word(read_guest_word(BKS_BODY_FRAME), 0u, who + ": stale body frame cleared");
    check_ram(who);
    done(who);
}

void case_complete_required_stop() {
    const std::string who = "A6250 completion with an open mode";
    reset_case();
    seed_a6250(true);
    // Synthetic open mode as a case input; no construction or reset call is claimed.
    write_guest_word(SHADOW_MODE_OPEN, 1u);
    write_guest_word(SHADOW_COMPOSITE, 1u);
    write_guest_word(BKS_BODY_FRAME, 0x1234u);
    A6250Plan plan;
    plan.dots = {0u};
    script_a6250(plan);
    allow_shadow_pending();
    bool stopped = false;
    try {
        invoke_a6250(200u, who);
    } catch (const RequiredStop& stop) {
        stopped = true;
        expect_word(stop.site, SHADOW_PRODUCER_FIXTURE_REQUIRED_STOP_SITE, who + ": required stop site");
    }
    require(stopped, who + ": the actual completion stops on an open mode");
    // Reached prefix only: no normal-return ABI, balanced scope or recovery claim after the deliberate stop.
    require(events.size() >= 2u && events[events.size() - 2u].name == "tooie_shadow_complete" &&
        events.back().name == "tooie_bridge_required_stop", who + ": stop raised inside completion");
    expect_word(events.back().words[A0], 3u, who + ": site word");
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER, who + ": completion cursor");
    expect_word(read_guest_word(SHADOW_FAULT), 1u, who + ": fault recorded before the stop");
    expect_word(read_guest_word(SHADOW_MODE_OPEN), 1u, who + ": open mode not repaired");
    expect_word(read_guest_word(SHADOW_COMPOSITE), 1u, who + ": composite not cleared");
    expect_word(read_guest_word(BKS_BODY_FRAME), 0u, who + ": body frame cleared first");
    check_ram(who);
    done(who);
}

// ---- A69F0 routing ----
// collision: -1 fast path (no ray), 0 ray miss, 1 ray hit.
void run_a69f0_route(const std::string& name, float absolute, float direction_y, int collision) {
    const std::string who = "A69F0 " + name;
    reset_case();
    seed_receiver(RECEIVER, 50.0f, 20.0f, 0xA5u);
    write_guest_vector(ORIGIN, 1.0f, 2.0f, 3.0f);
    write_guest_vector(DIRECTION, 0.0f, direction_y, 0.0f);
    write_guest_word(ORIGINAL_CURSOR_SLOT, GFX_BUFFER);
    queue_output("func_800EE7F8", {fbits(5.0f), fbits(20.5f), fbits(7.0f)});
    queue_returns("mlAbsF", {fbits(absolute)});
    queue_output("func_800F5680", {0u, ONE, 0u});
    if (collision >= 0) {
        queue_returns("func_800C6A7C", {uint32_t(collision)});
        queue_output("func_800C6A7C", {0u, ONE, 0u});
    }
    A6250Plan plan;
    plan.dots = {0u};
    script_a6250(plan);
    allow(ORIGIN, 12u);
    allow(RECEIVER + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET, 1u);
    allow_shadow_pending();
    invoke(candidate::func_800A69F0, {RECEIVER, ORIGIN, DIRECTION, 77u}, who);
    expect_word(returned_word(), 1u, who + ": returns 1");
    const auto& copy = nth("func_800EE7F8", 0);
    expect_word(copy[A0], ORIGIN, who + ": origin");
    expect_word(copy[A1], RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, who + ": from receiver position");
    expect_word(one("mlAbsF")[F12], fbits(0.5f), who + ": origin y - ground");
    const bool projected = collision != 0;
    if (collision < 0) {
        const auto& normal = one("func_800F5680");
        expect_word(normal[A0], OWNER_SLOT, who + ": ground normal by owner slot");
        expect_word(read_guest_word(ORIGIN + 4u), fbits(20.0f), who + ": origin placed on the ground");
        expect_count("func_800EF174", 0u, who);
        expect_word(nth("func_800EEAA4", 0)[A1], normal[A1], who + ": A6250 receives the ground normal");
    } else {
        expect_count("func_800F5680", 0u, who);
        const auto& ray = nth("func_800EE7F8", 1);
        expect_word(ray[A1], ORIGIN, who + ": ray start copies the origin");
        const auto& extend = one("func_800EF174");
        expect_word(extend[A0], ORIGIN, who + ": extended origin");
        expect_word(extend[A1], DIRECTION, who + ": extension direction");
        expect_word(extend[A2], 0xC4FA0000u, who + ": third word C4FA0000");
        const auto& hit = one("func_800C6A7C");
        expect_word(hit[A0], ray[A0], who + ": ray start");
        expect_word(hit[A1], ORIGIN, who + ": ray end");
        require_stack_address(hit[A2], who + ": collision normal");
        expect_word(hit[A3], 0x20020u, who + ": collision flags");
        if (projected) {
            expect_word(nth("func_800EEAA4", 0)[A1], hit[A2], who + ": A6250 receives the collision normal");
        }
    }
    if (projected) {
        expect_word(one("func_800F53D0")[X0], 77u, who + ": actual A6250 entered with alpha");
        expect_word(nth("func_800EEAA4", 0)[A0], DIRECTION, who + ": A6250 direction");
        expect_count("tooie_shadow_complete", 1u, who);
    } else {
        expect_count("func_800F53D0", 0u, who + ": miss skips A6250");
        expect_count("tooie_shadow_complete", 0u, who);
    }
    expect_receiver_flags(RECEIVER, projected ? 0xB5u : 0xA5u, who);
    check_ram(who);
    done(who);
}

// ---- A6B24 light admission ----
void case_a6b24_too_high() {
    const std::string who = "A6B24 above 2000";
    reset_case();
    seed_receiver(RECEIVER, 2020.5f, 20.0f, 0x04u);
    invoke(candidate::func_800A6B24, {RECEIVER}, who);
    require(events.empty(), who + ": returns before every getter");
    check_ram(who);
    done(who);
}

void script_light(float x, float y, float z) {
    queue_output("func_800C8800", {fbits(100.0f), fbits(200.0f), fbits(300.0f)});
    queue_output("func_800C8898", {fbits(10.0f), fbits(100.0f), fbits(0.0078125f)});
    queue_output("func_800EFB24", {fbits(x), fbits(y), fbits(z)});
}

void case_a6b24_two_local_lights() {
    const std::string who = "A6B24 two accepted lights";
    reset_case();
    seed_receiver(RECEIVER, 520.0f, 20.0f, 0x04u);
    write_guest_word(ORIGINAL_CURSOR_SLOT, GFX_BUFFER);
    queue_output("func_800F5BC4", {fbits(1.0f), fbits(2.0f), fbits(3.0f)});
    queue_returns("func_800F5BC4", {fbits(50.0f)});
    queue_returns("func_800C8760", {1u});
    queue_returns("func_800C878C", {2u, 3u, 4u, 5u, 6u});
    queue_returns("func_800C89A8", {8u, 3u, 1u, 3u, 2u});
    script_light(0.0f, 0.0f, 0.0f);
    script_light(1.0f, 1.0f, 1.0f);
    script_light(8.0f, -4.0f, 2.0f);
    script_light(3.0f, 0.0f, 4.0f);
    // Literal distances: 0 (rejected), 200 >= 100 + 50 (rejected), 8 (accepted), 124 (accepted, fade 0.5).
    queue_returns("sqrtf_recomp", {0u, fbits(200.0f), fbits(8.0f), fbits(124.0f)});
    queue_returns("mlAbsF", {fbits(5.0f), fbits(0.05f)});
    queue_returns("func_800C6A7C", {0u});
    queue_output("func_800F5680", {0u, ONE, 0u});
    A6250Plan plan;
    plan.dots = {0u};
    script_a6250(plan);
    allow(BKS_ROUTE, 4u);
    allow(BKS_LIGHT, 4u);
    allow(RECEIVER + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET, 1u);
    allow_shadow_pending();
    invoke(candidate::func_800A6B24, {RECEIVER}, who);
    const auto& radius = one("func_800F5BC4");
    expect_word(radius[A0], OWNER_SLOT, who + ": radius by owner slot");
    const uint32_t center = radius[A1];
    const auto& offset = one("func_800EF04C");
    expect_word(offset[A0], center, who + ": center offset");
    expect_word(offset[A1], RECEIVER + SHADOW_PRODUCER_RECEIVER_POSITION_OFFSET, who + ": by receiver position");
    const auto& first = one("func_800C8760");
    expect_word(first[A0], 0u, who + ": predicate index 0");
    expect_word(first[A1], 1u, who + ": predicate argument 1");
    expect_count("func_800C89A8", 5u, who + ": no flags read of the sixth handle");
    for (uint32_t handle = 1u; handle <= 5u; ++handle) {
        expect_word(nth("func_800C89A8", handle - 1u)[A0], handle, who + ": flags of handle");
        const auto& advance = nth("func_800C878C", handle - 1u);
        expect_word(advance[A0], handle, who + ": advance from handle");
        expect_word(advance[A1], 0u, who + ": advance predicate index");
        expect_word(advance[A2], 1u, who + ": advance predicate argument");
    }
    expect_count("func_800C8800", 4u, who + ": flags8 skipped before reading position");
    for (uint32_t i = 0u; i < 4u; ++i) {
        const auto& position = nth("func_800C8800", i);
        expect_word(position[A0], i + 2u, who + ": position handle");
        expect_word(nth("func_800C8898", i)[A0], i + 2u, who + ": falloff handle");
        const auto& delta = nth("func_800EFB24", i);
        expect_word(delta[A1], position[A1], who + ": delta from light position");
        expect_word(delta[A2], center, who + ": delta to center");
    }
    expect_word(nth("sqrtf_recomp", 2)[F12], fbits(84.0f), who + ": squared distance in f12");
    expect_sequence({"func_800C878C", "func_800C878C", "func_800C878C", "tooie_bk_shadow_route", "func_800EE7F8",
        "func_800EE7F8", "func_800C878C", "tooie_bk_shadow_route", "func_800EE7F8", "func_800C878C"},
        who + ": route immediately precedes each A69F0 entry");
    expect_extras(nth("tooie_bk_shadow_route", 0), A0, {1u, 4u}, who + ": local route handle 4");
    expect_extras(nth("tooie_bk_shadow_route", 1), A0, {1u, 5u}, who + ": local route handle 5");
    expect_word(nth("func_800EE7F8", 0)[A0], nth("func_800C8800", 2)[A1], who + ": A69F0 origin is the light position");
    const auto& extend = one("func_800EF174");
    expect_word(extend[A1], nth("func_800EFB24", 2)[A0], who + ": A69F0 direction");
    expect_extras(extend, X0, {ONE, fbits(-0.5f), fbits(0.25f)}, who + ": normalized direction words");
    expect_word(one("func_800F53D0")[X0], 127u, who + ": faded alpha truncated to 127");
    expect_word(read_guest_word(BKS_ROUTE), 2u, who + ": light route pending");
    expect_word(read_guest_word(BKS_LIGHT), 5u, who + ": last light handle");
    expect_receiver_flags(RECEIVER, 0x14u, who);
    check_ram(who);
    done(who);
}

void case_a6b24_fallback_at_2000() {
    const std::string who = "A6B24 exact 2000 fallback";
    reset_case();
    seed_receiver(RECEIVER, 2020.0f, 20.0f, 0x04u);
    write_guest_word(ORIGINAL_CURSOR_SLOT, GFX_BUFFER);
    write_guest_word(BKS_ROUTE, 2u);
    write_guest_word(BKS_LIGHT, 9u);
    queue_returns("func_800F5BC4", {fbits(50.0f)});
    queue_returns("func_800C8760", {7u});
    queue_returns("func_800C89A8", {8u});
    queue_returns("func_800C878C", {0u});
    queue_output("func_800EFD24", {ONE, fbits(2.0f), fbits(3.0f)});
    queue_output("func_800EFA4C", {0u, ONE, 0u});
    queue_returns("mlAbsF", {fbits(0.05f)});
    queue_output("func_800F5680", {0u, ONE, 0u});
    A6250Plan plan;
    plan.dots = {0u};
    script_a6250(plan);
    allow(BKS_ROUTE, 4u);
    allow(BKS_LIGHT, 4u);
    allow(RECEIVER + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET, 1u);
    allow_shadow_pending();
    invoke(candidate::func_800A6B24, {RECEIVER}, who);
    expect_sequence({"func_800EFD24", "func_800EFA4C", "tooie_bk_shadow_route", "func_800EE7F8"}, who + ": fallback order");
    expect_word(one("func_800C89A8")[A0], 7u, who + ": flags of handle 7");
    expect_word(one("func_800C878C")[A0], 7u, who + ": advance from handle 7");
    expect_count("func_800C8800", 0u, who + ": flags8 skipped");
    const auto& origin = one("func_800EFD24");
    const auto& direction = one("func_800EFA4C");
    expect_extras(direction, A1, {0u, ONE, 0u}, who + ": fallback direction words 0,1,0");
    expect_extras(one("tooie_bk_shadow_route"), A0, {0u, 0u}, who + ": fallback route");
    expect_word(one("func_800EE7F8")[A0], origin[A0], who + ": A69F0 origin is the fallback origin");
    expect_word(nth("func_800EEAA4", 0)[A0], direction[A0], who + ": A6250 direction is the fallback direction");
    expect_word(one("func_800F53D0")[X0], 255u, who + ": fallback alpha 255");
    expect_word(read_guest_word(BKS_ROUTE), 1u, who + ": fallback route pending");
    expect_word(read_guest_word(BKS_LIGHT), 0u, who + ": no light handle");
    expect_receiver_flags(RECEIVER, 0x14u, who);
    check_ram(who);
    done(who);
}

// ---- A5EC4 strip compositor (direct) ----
void seed_compositor() {
    seed_command_buffers();
}

void invoke_compositor(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t alpha, const std::string& who) {
    invoke(candidate::func_800A5EC4, {FOREIGN_SLOT, FRAMEBUFFER, x, y, width, height, alpha}, who);
}

struct CompositorSize {
    uint32_t width;
    uint32_t height;
};

void case_a5ec4_harmless_returns() {
    for (const CompositorSize& size : {CompositorSize{0u, 10u}, CompositorSize{17u, 0u}, CompositorSize{0xFFFFFFFFu, 0u},
             CompositorSize{65521u, 0u}}) {
        const std::string who = "A5EC4 width " + hex_word(size.width) + " height " + std::to_string(size.height);
        reset_case();
        seed_compositor();
        invoke_compositor(8u, 4u, size.width, size.height, 255u, who);
        require(events.empty(), who + ": no helper, service or command effect");
        expect_word(read_guest_word(FOREIGN_SLOT), FOREIGN_BUFFER, who + ": cursor not republished");
        check_ram(who);
    }
    done("A5EC4 width0/height0 harmless returns");
}

void case_a5ec4_rounded_zero_trap() {
    for (uint32_t width : {0xFFFFFFFFu, 65521u}) {
        const std::string who = "A5EC4 rounded-zero width " + hex_word(width);
        reset_case();
        seed_compositor();
        divisor_trap_armed = true;
        bool trapped = false;
        try {
            invoke_compositor(8u, 4u, width, 5u, 255u, who);
        } catch (const DivisorTrap& trap) {
            trapped = true;
            expect_word(trap.vram, A5EC4_BREAK_PC, who + ": selected guard PC");
        }
        require(trapped, who + ": terminates at the selected guard");
        // Reached prefix only.
        require(events.size() == 1u && events[0].name == "do_break", who + ": nothing before the trap");
        expect_word(read_guest_word(FOREIGN_SLOT), FOREIGN_BUFFER, who + ": no cursor publication");
        check_ram(who);
    }
    done("A5EC4 rounded-zero width trap");
}

void case_a5ec4_plain_strips() {
    const std::string who = "A5EC4 plain strips";
    reset_case();
    seed_compositor();
    allow(FOREIGN_SLOT, 4u);
    allow(FOREIGN_BUFFER, 200u);
    allow(SHADOW_MODE_OPEN, 4u);
    invoke_compositor(8u, 4u, 17u, 300u, 255u, who);
    expect_sequence({"tooie_shadow_mode_begin", "osVirtualToPhysical", "tooie_shadow_mode_end"}, who + ": helper order");
    const auto& begin = one("tooie_shadow_mode_begin");
    expect_word(begin[A0], FOREIGN_BUFFER + 16u, who + ": mode begin cursor");
    expect_word(begin[HELPER_RESULT], FOREIGN_BUFFER + 16u, who + ": plain begin returns the cursor");
    expect_word(one("osVirtualToPhysical")[A0], FRAMEBUFFER, who + ": image address");
    const uint32_t strip = expect_compositor_setup(FOREIGN_BUFFER, false, 0x80u, 0xF5480800u, who);
    require(strip == FOREIGN_BUFFER + 48u, who + ": strips follow the setup");
    expect_strip(strip, {0xF4020010u, 0x0709C20Cu, 0xF2020010u, 0x0009C20Cu, 0xE40A0210u, 0x00020010u, 0x01000080u},
        who + " first strip");
    expect_strip(strip + 48u, {0xF4020210u, 0x0709C40Cu, 0xF2020210u, 0x0009C40Cu, 0xE40A0410u, 0x00020210u, 0x01001080u},
        who + " full strip");
    expect_strip(strip + 96u, {0xF4020410u, 0x0709C4BCu, 0xF2020410u, 0x0009C4BCu, 0xE40A04C0u, 0x00020410u, 0x01002080u},
        who + " final partial strip");
    const auto& end = one("tooie_shadow_mode_end");
    expect_word(end[A0], FOREIGN_BUFFER + 192u, who + ": mode end cursor");
    expect_word(end[HELPER_RESULT], FOREIGN_BUFFER + 192u, who + ": plain end returns the cursor");
    expect_command(FOREIGN_BUFFER + 192u, 0xDE000000u, DISPLAY_LIST_AFTER - 0x80000000u, who + ": final display list");
    expect_word(read_guest_word(FOREIGN_SLOT), FOREIGN_BUFFER + 200u, who + ": published cursor");
    require(!has_mode_extension(FOREIGN_BUFFER, FOREIGN_BUFFER + 200u), who + ": no mode extension");
    check_ram(who);
    done(who);
}

void case_a5ec4_composite_mode() {
    const std::string who = "A5EC4 composite mode";
    reset_case();
    seed_compositor();
    // Synthetic composite selection as a case input for the actual mode helpers.
    write_guest_word(SHADOW_COMPOSITE, 1u);
    allow(FOREIGN_SLOT, 4u);
    allow(FOREIGN_BUFFER, 128u);
    allow(SHADOW_MODE_OPEN, 4u);
    invoke_compositor(4u, 8u, 16u, 256u, 100u, who);
    const auto& begin = one("tooie_shadow_mode_begin");
    expect_word(begin[A0], FOREIGN_BUFFER + 16u, who + ": mode begin cursor");
    expect_word(begin[HELPER_RESULT], FOREIGN_BUFFER + 32u, who + ": push and TLUT returned");
    const uint32_t strip = expect_compositor_setup(FOREIGN_BUFFER, true, 0x32u, 0xF5480400u, who);
    require(strip == FOREIGN_BUFFER + 64u, who + ": strips follow the mode extension");
    expect_strip(strip, {0xF4010020u, 0x0704C41Cu, 0xF2010020u, 0x0004C41Cu, 0xE4050420u, 0x00010020u, 0x00800100u},
        who + " exact full strip");
    expect_mode_pop(FOREIGN_BUFFER + 112u, who);
    const auto& end = one("tooie_shadow_mode_end");
    expect_word(end[A0], FOREIGN_BUFFER + 112u, who + ": mode end cursor");
    expect_word(end[HELPER_RESULT], FOREIGN_BUFFER + 120u, who + ": pop returned");
    expect_command(FOREIGN_BUFFER + 120u, 0xDE000000u, DISPLAY_LIST_AFTER - 0x80000000u, who + ": final display list");
    expect_word(read_guest_word(FOREIGN_SLOT), FOREIGN_BUFFER + 128u, who + ": published cursor");
    expect_word(read_guest_word(SHADOW_MODE_OPEN), 0u, who + ": mode closed by the actual end helper");
    expect_word(read_guest_word(SHADOW_COMPOSITE), 1u, who + ": the compositor does not complete");
    check_ram(who);
    done(who);
}

// ---- Light vector lifetime ----
uint32_t light_record(uint32_t index) {
    return LIGHT_RECORDS + index * SHADOW_PRODUCER_LIGHT_RECORD_BYTES;
}

void seed_light_record(uint32_t index, uint8_t flags) {
    const uint32_t record = light_record(index);
    for (uint32_t offset = 0x10u; offset < SHADOW_PRODUCER_LIGHT_RECORD_BYTES; ++offset) {
        write_guest_byte(record + offset, uint8_t(0x30u + offset));
    }
    write_guest_byte(record + SHADOW_PRODUCER_LIGHT_FLAGS_OFFSET, flags);
}

void allow_record(uint32_t index) {
    allow(light_record(index) + SHADOW_PRODUCER_LIGHT_BYTE_14_OFFSET, 8u);
}

void expect_initialized_record(uint32_t index, const std::string& why) {
    const uint32_t record = light_record(index);
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_BYTE_14_OFFSET), 0u, why + ": byte +14");
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_FLAGS_OFFSET), 0x0Bu, why + ": flags +15");
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_STATE_CHANGED_OFFSET), 1u, why + ": state changed +16");
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_STATE_OFFSET), 1u, why + ": state +17");
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_STATE_CLEARED_OFFSET), 0u, why + ": state cleared +18");
    expect_word(read_guest_byte(record + SHADOW_PRODUCER_LIGHT_BYTE_19_OFFSET), 0u, why + ": byte +19");
    for (uint32_t offset : {0x13u, 0x1Au, 0x1Bu}) {
        expect_word(read_guest_byte(record + offset), 0x30u + offset, why + ": neighbour byte +" + std::to_string(offset));
    }
}

void seed_bks_light(uint32_t slot, uint32_t handle, uint32_t birth, uint32_t drawn, uint32_t skip) {
    write_guest_word(bks_light(slot, LIGHT_SLOT_HANDLE), handle);
    write_guest_word(bks_light(slot, LIGHT_SLOT_BIRTH), birth);
    write_guest_word(bks_light(slot, LIGHT_SLOT_DRAWN), drawn);
    write_guest_word(bks_light(slot, LIGHT_SLOT_SKIP), skip);
}

void expect_bks_light(uint32_t slot, uint32_t handle, uint32_t birth, uint32_t drawn, uint32_t skip, const std::string& why) {
    expect_guest_words(bks_light(slot, LIGHT_SLOT_HANDLE), {handle, birth, drawn, skip}, why + ": route slot " + std::to_string(slot));
}

void expect_light_initializers(uint32_t handle, const std::string& who) {
    const char* const names[] = {"func_800C8CB8", "func_800C8D4C", "func_800C8E84"};
    const uint32_t initial[] = {LIGHT_INITIAL_C8CB8, LIGHT_INITIAL_C8D4C, LIGHT_INITIAL_C8E84};
    for (size_t i = 0; i < 3u; ++i) {
        const auto& call = one(names[i]);
        expect_word(call[A0], handle, who + ": " + names[i] + " handle");
        expect_word(call[A1], initial[i], who + ": " + names[i] + " initial data");
    }
}

void case_light_reuse_and_renewal() {
    const std::string who = "C8A98 first free record and tracked-handle renewal";
    reset_case();
    write_guest_word(LIGHT_VECTOR_SLOT, LIGHT_VECTOR);
    seed_light_record(0u, 1u);
    seed_light_record(1u, 0u);
    seed_light_record(2u, 5u);
    queue_returns("vector_begin", {LIGHT_RECORDS});
    queue_returns("vector_end", {light_record(3u)});
    queue_returns("vector_index_of", {1u});
    seed_bks_light(5u, 2u, 0x11u, 0xFFFFFFF0u, 0u);
    allow_record(1u);
    allow(BKS_SERIAL, 4u);
    allow(BKS_LIGHT_EVENTS, 4u);
    allow(bks_light(5u, LIGHT_SLOT_BIRTH), 4u);
    allow(bks_light(5u, LIGHT_SLOT_SKIP), 4u);
    const uint32_t serial = read_guest_word(BKS_SERIAL);
    const uint32_t light_events = read_guest_word(BKS_LIGHT_EVENTS);
    invoke(candidate::func_800C8A98, {}, who);
    expect_word(returned_word(), 2u, who + ": handle = index + 1");
    expect_sequence({"vector_begin", "vector_end", "vector_index_of", "func_800C8CB8", "func_800C8D4C", "func_800C8E84",
        "tooie_bk_shadow_light_event"}, who + ": original order");
    expect_count("vector_push_back", 0u, who + ": reuse does not append");
    expect_word(one("vector_begin")[A0], LIGHT_VECTOR, who + ": begin of the light vector");
    expect_word(one("vector_end")[A0], LIGHT_VECTOR, who + ": end of the light vector");
    const auto& index = one("vector_index_of");
    expect_word(index[A0], LIGHT_VECTOR, who + ": index vector");
    expect_word(index[A1], light_record(1u), who + ": first free record");
    expect_light_initializers(2u, who);
    expect_word(one("tooie_bk_shadow_light_event")[A0], 2u, who + ": positive handle reported");
    expect_initialized_record(1u, who);
    expect_word(read_guest_word(BKS_SERIAL), serial + 1u, who + ": allocation serial");
    expect_word(read_guest_word(BKS_LIGHT_EVENTS), light_events + 1u, who + ": light event counted");
    expect_word(read_guest_word(bks_light(5u, LIGHT_SLOT_HANDLE)), 2u, who + ": tracked handle kept");
    expect_word(read_guest_word(bks_light(5u, LIGHT_SLOT_BIRTH)), serial + 1u, who + ": tracked birth renewed");
    expect_word(read_guest_word(bks_light(5u, LIGHT_SLOT_DRAWN)), 0xFFFFFFF0u, who + ": drawn frame kept");
    expect_word(read_guest_word(bks_light(5u, LIGHT_SLOT_SKIP)), CASE_FLOAT_FRAME + 1u,
        who + ": renewal snaps the slot through the next frame");
    check_ram(who);
    done(who);
}

void case_light_append_and_reborn() {
    const std::string who = "C8A98 append and reborn drawn handle";
    reset_case();
    write_guest_word(LIGHT_VECTOR_SLOT, LIGHT_VECTOR);
    seed_light_record(0u, 1u);
    seed_light_record(1u, 2u);
    seed_light_record(2u, 3u);
    seed_light_record(3u, 0x55u);
    queue_returns("vector_begin", {LIGHT_RECORDS});
    queue_returns("vector_end", {light_record(3u)});
    queue_returns("vector_push_back", {light_record(3u)});
    queue_output("vector_push_back", {GROWN_LIGHT_VECTOR});
    queue_returns("vector_index_of", {3u});
    // Tracked handle 4 already drew in the seeded current frame: its route slot stays reserved.
    seed_bks_light(6u, 4u, 0x22u, CASE_FLOAT_FRAME, 0x77u);
    allow(LIGHT_VECTOR_SLOT, 4u);
    allow_record(3u);
    allow(BKS_SERIAL, 4u);
    allow(BKS_LIGHT_EVENTS, 4u);
    allow(bks_light(6u, LIGHT_SLOT_HANDLE), 8u);
    const uint32_t serial = read_guest_word(BKS_SERIAL);
    const uint32_t light_events = read_guest_word(BKS_LIGHT_EVENTS);
    invoke(candidate::func_800C8A98, {}, who);
    expect_word(returned_word(), 4u, who + ": appended handle");
    expect_sequence({"vector_begin", "vector_end", "vector_push_back", "vector_index_of", "func_800C8CB8", "func_800C8D4C",
        "func_800C8E84", "tooie_bk_shadow_light_event"}, who + ": original append order");
    expect_word(one("vector_push_back")[A0], LIGHT_VECTOR_SLOT, who + ": push through the vector slot");
    const auto& index = one("vector_index_of");
    expect_word(index[A0], GROWN_LIGHT_VECTOR, who + ": index rereads the pushed vector pointer");
    expect_word(index[A1], light_record(3u), who + ": pushed record");
    expect_word(read_guest_word(LIGHT_VECTOR_SLOT), GROWN_LIGHT_VECTOR, who + ": declared push effect");
    expect_light_initializers(4u, who);
    expect_word(one("tooie_bk_shadow_light_event")[A0], 4u, who + ": positive handle reported");
    expect_initialized_record(3u, who);
    expect_word(read_guest_word(BKS_SERIAL), serial + 1u, who + ": allocation serial");
    expect_word(read_guest_word(BKS_LIGHT_EVENTS), light_events + 1u, who + ": light event counted");
    expect_bks_light(6u, 0u, 0u, CASE_FLOAT_FRAME, 0x77u, who + ": drawn this frame releases, reservation kept");
    check_ram(who);
    done(who);
}

void case_light_nonpositive_index() {
    const std::string who = "C8A98 nonpositive handle guard";
    reset_case();
    write_guest_word(LIGHT_VECTOR_SLOT, LIGHT_VECTOR);
    seed_light_record(0u, 0u);
    queue_returns("vector_begin", {LIGHT_RECORDS});
    queue_returns("vector_end", {light_record(1u)});
    queue_returns("vector_index_of", {0xFFFFFFFFu});
    allow_record(0u);
    const uint32_t serial = read_guest_word(BKS_SERIAL);
    invoke(candidate::func_800C8A98, {}, who);
    expect_word(returned_word(), 0u, who + ": handle 0 returned");
    expect_light_initializers(0u, who);
    expect_count("tooie_bk_shadow_light_event", 0u, who + ": no lifetime event");
    expect_word(read_guest_word(BKS_SERIAL), serial, who + ": serial unchanged");
    expect_initialized_record(0u, who);
    check_ram(who);
    done(who);
}

struct LifetimeOwner {
    GuestFunction body;
    const char* service;
    bool takes_argument;
};

void case_light_lifetime_ends() {
    const LifetimeOwner owners[] = {{candidate::func_800C90AC, "_gclightsDll_entrypoint_0", false},
        {candidate::func_800C90D0, "_gclightsDll_entrypoint_1", false},
        {candidate::func_800C90F4, "_gclightsDll_entrypoint_2", true}};
    for (const LifetimeOwner& owner : owners) {
        const std::string who = std::string("lifetime end before ") + owner.service;
        reset_case();
        seed_bks_light(3u, 7u, 9u, 0x55u, 0x66u);
        seed_bks_light(10u, 8u, 4u, 0x57u, 0x67u);
        if (owner.takes_argument) {
            queue_returns(owner.service, {0x5678ABCDu});
        }
        allow(bks_light(3u, LIGHT_SLOT_HANDLE), 8u);
        allow(bks_light(10u, LIGHT_SLOT_HANDLE), 8u);
        allow(BKS_RESETS, 4u);
        allow(BKS_LIGHT_EVENTS, 4u);
        const uint32_t resets = read_guest_word(BKS_RESETS);
        const uint32_t light_events = read_guest_word(BKS_LIGHT_EVENTS);
        if (owner.takes_argument) {
            invoke(owner.body, {0x1234u}, who);
        } else {
            invoke(owner.body, {}, who);
        }
        expect_sequence({"tooie_bk_shadow_light_event", owner.service}, who + ": event before the original service");
        expect_word(one("tooie_bk_shadow_light_event")[A0], 0u, who + ": reset event");
        const auto& service_call = one(owner.service);
        expect_word(service_call[A0], LIGHT_VECTOR_SLOT, who + ": light vector slot");
        expect_extras(service_call, X0, {0u, 0u, resets + 1u}, who + ": tracked handles cleared before the service");
        if (owner.takes_argument) {
            expect_word(service_call[A1], 0x1234u, who + ": argument forwarded");
            expect_word(returned_word(), 0x5678ABCDu, who + ": downstream result word forwarded");
        }
        expect_bks_light(3u, 0u, 0u, 0x55u, 0x66u, who);
        expect_bks_light(10u, 0u, 0u, 0x57u, 0x67u, who);
        expect_word(read_guest_word(BKS_LIGHT_EVENTS), light_events + 1u, who + ": light event counted");
        check_ram(who);
        done(who);
    }
}

// One admitted producer local light: actual A6B24 -> route -> A69F0 -> A6250 body draw at a known nonzero
// frame. Finite light state: route slot 0 already drew this frame (reserved), slot 1 is free.
void case_a6b24_admitted_local_light() {
    const std::string who = "A6B24 admitted local-light body draw";
    reset_case();
    seed_receiver(RECEIVER, 520.0f, 20.0f, 0x04u);
    seed_live_identity(RECEIVER);
    seed_command_buffers();
    seed_bks_light(0u, 9u, 0x21u, CASE_FLOAT_FRAME, 0x22u);
    queue_output("func_800F5BC4", {fbits(1.0f), fbits(2.0f), fbits(3.0f)});
    queue_returns("func_800F5BC4", {fbits(50.0f)});
    queue_returns("func_800C8760", {6u});
    queue_returns("func_800C89A8", {3u});
    queue_returns("func_800C878C", {0u});
    script_light(8.0f, -4.0f, 2.0f);
    queue_returns("sqrtf_recomp", {fbits(8.0f)});
    queue_returns("mlAbsF", {fbits(0.05f)});
    queue_output("func_800F5680", {0u, ONE, 0u});
    A6250Plan plan;
    plan.visible_corners = 0u;
    script_a6250(plan);
    allow(BKS_ROUTE, 4u);
    allow(BKS_LIGHT, 4u);
    allow(bks_light(1u, LIGHT_SLOT_HANDLE), uint32_t(sizeof(TooieBkLightSlot)));
    allow(RECEIVER + SHADOW_PRODUCER_RECEIVER_FLAGS_OFFSET, 1u);
    allow(ORIGINAL_CURSOR_SLOT, 4u);
    allow(GFX_BUFFER, 64u);
    allow_scope_state(OWNER_SLOT);
    allow_shadow_pending();
    const uint32_t scopes = read_guest_word(BKS_SCOPES);
    const uint32_t untagged = read_guest_word(BKS_UNTAGGED);
    invoke(candidate::func_800A6B24, {RECEIVER}, who);
    expect_sequence({"func_800C8760", "func_800C89A8", "func_800C8800", "func_800C8898", "func_800EFB24", "sqrtf_recomp",
        "tooie_bk_shadow_route", "func_800EE7F8", "mlAbsF", "func_800F5680", "func_800F53D0", "tooie_bk_shadow_begin",
        "func_800DE448", "tooie_bk_shadow_end", "func_80092738", "tooie_bk_shadow_end", "func_800E4190",
        "tooie_shadow_complete", "func_800C878C"}, who + ": actual route, router and projected draw order");
    expect_extras(one("tooie_bk_shadow_route"), A0, {1u, 6u}, who + ": local route handle 6");
    const auto& begin = one("tooie_bk_shadow_begin");
    const uint32_t key = begin[A1];
    require_stack_address(key, who + ": activation key");
    expect_word(begin[A0], RECEIVER, who + ": body receiver");
    expect_word(begin[A2], SHADOW_PRODUCER_SEAM_BODY, who + ": body seam");
    const auto& draw = one("func_800DE448");
    expect_draw_words(draw, one("func_800C8800")[A1], 0u, fbits(1.25f), MODEL_REQUESTED, who + " body");
    require_admitted(draw, key, who + " body");
    expect_word(draw[DRAW_PROJECTED], 1u, who + ": body projected");
    expect_word(draw[DRAW_BODY_FRAME], key, who + ": tagged body frame");
    expect_word(one("func_800F53D0")[X0], 255u, who + ": accepted light alpha");
    // Maintained bk_shadow_light_slot: a new handle takes the first free slot not drawn this frame; the new
    // identity gets birth 0, skip_until = frame and drawn_frame = frame.
    expect_bks_light(0u, 9u, 0x21u, CASE_FLOAT_FRAME, 0x22u, who + ": reserved slot untouched");
    expect_bks_light(1u, 6u, 0u, CASE_FLOAT_FRAME, CASE_FLOAT_FRAME, who + ": new light identity drawn this frame");
    expect_word(read_guest_word(BKS_ROUTE), 2u, who + ": light route pending");
    expect_word(read_guest_word(BKS_LIGHT), 6u, who + ": light handle");
    expect_word(read_guest_word(BKS_SCOPES), scopes + 1u, who + ": one body scope");
    expect_word(read_guest_word(BKS_UNTAGGED), untagged, who + ": not untagged");
    expect_count("tooie_shadow_rectangle_args", 0u, who + ": early corner refusal");
    expect_word(one("tooie_shadow_complete")[A0], GFX_BUFFER + 64u, who + ": completion once");
    expect_word(read_guest_word(BKS_BODY_FRAME), 0u, who + ": completion clears body frame");
    expect_closed_scope(who);
    expect_receiver_flags(RECEIVER, 0x14u, who);
    check_ram(who);
    done(who);
}

// ---- Families ----
void family_blob() {
    case_blob_admitted();
    case_blob_refused_unlive();
    case_blob_refused_enclosing();
    case_nested_blob_in_outer_body();
}

void family_routing() {
    run_a69f0_route("ground proximity fast path", 0.05f, 0.5f, -1);
    run_a69f0_route("upward direction fast path", 5.0f, 0.995f, -1);
    run_a69f0_route("collision hit at exclusive thresholds", 0.1f, 0.99f, 1);
    run_a69f0_route("collision miss", 0.1f, 0.99f, 0);
}

void family_light_admission() {
    case_a6b24_too_high();
    case_a6b24_two_local_lights();
    case_a6b24_fallback_at_2000();
    case_a6b24_admitted_local_light();
}

// The companion no-attachment A66C4 path runs in the nested blob case.
void family_full_production() {
    case_a6250_full_production();
}

void family_alternate_paths() {
    case_a6250_preloaded_foreign_slot();
    case_a6250_transfer_early_corner();
    case_a6250_shallow_null_transfer_late_corner();
    case_a6250_refused_original_slot();
}

// Early and later corner failures run in the alternate-path family.
void family_completion() {
    case_a6250_dot_refusal();
    case_complete_required_stop();
}

void family_compositor() {
    case_a5ec4_harmless_returns();
    case_a5ec4_rounded_zero_trap();
    case_a5ec4_plain_strips();
    case_a5ec4_composite_mode();
}

void family_light_lifetime() {
    case_light_reuse_and_renewal();
    case_light_append_and_reborn();
    case_light_nonpositive_index();
    case_light_lifetime_ends();
}

int run_all_families() {
    for (FloatMapping mapping : {FloatMapping::Fr0, FloatMapping::Fr1}) {
        float_mapping = mapping;
        family_blob();
        family_routing();
        family_light_admission();
        family_full_production();
        family_alternate_paths();
        family_completion();
        family_compositor();
        family_light_lifetime();
    }
    for (const std::string& name : completed_cases) {
        print_line(stdout, "completed " + name);
    }
    print_line(stdout, "shadow producer operation: " + std::to_string(completed_cases.size()) +
        " cases completed under FR0 and FR1");
    return 0;
}

// Reruns the known composite case with only the expected push literal changed (correct 64000019).
int run_negative_expectation() {
    float_mapping = FloatMapping::Fr0;
    expected_mode_push_word = 0x64000018u;
    try {
        case_a5ec4_composite_mode();
    } catch (const ModeWordMismatch& mismatch) {
        if (mismatch.actual == 0x64000019u && mismatch.expected == 0x64000018u) {
            print_line(stdout, "shadow producer negative expectation refused: expected mode word mismatch: actual " +
                hex_word(mismatch.actual) + " expected " + hex_word(mismatch.expected));
            return 1;
        }
        print_line(stderr, std::string("negative expectation: unexpected mode words: ") + mismatch.what());
        return 1;
    } catch (const std::exception& error) {
        print_line(stderr, std::string("negative expectation: unexpected failure: ") + error.what());
        return 1;
    } catch (...) {
        print_line(stderr, "negative expectation: unexpected non-standard exception");
        return 1;
    }
    print_line(stderr, "negative expectation: the altered mode word was not refused");
    return 1;
}

int main(int argc, char** argv) {
    bool negative = false;
    if (argc == 2 && std::string(argv[1]) == "--negative-expectation") {
        negative = true;
    } else if (argc != 1) {
        print_line(stderr, "usage: baseline_shadow_producer_operation_test [--negative-expectation]");
        return 2;
    }
    try {
        load_fixture_image();
        if (negative) {
            return run_negative_expectation();
        }
        return run_all_families();
    } catch (const std::exception& error) {
        print_line(stderr, std::string("shadow producer operation failed: ") + error.what());
        return 1;
    } catch (const RequiredStop& stop) {
        print_line(stderr, "shadow producer operation failed: unexpected required stop at site " + std::to_string(stop.site));
        return 1;
    } catch (const DivisorTrap& trap) {
        print_line(stderr, "shadow producer operation failed: unexpected divisor trap at " + hex_word(trap.vram));
        return 1;
    } catch (...) {
        print_line(stderr, "shadow producer operation failed: unexpected non-standard exception");
        return 1;
    }
}
