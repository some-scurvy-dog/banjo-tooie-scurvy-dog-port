// Actual compiled authored guest menu-state helpers: state-profile fixture (D author13).
//
// Executes the 14 .tooie_menu_helpers exports selected by the extractor's --profile state through the
// generated candidate bodies (menu_operation.inc). Synthetic 16 MiB guest RAM is reloaded byte-for-byte
// from the pinned linked image for every scenario through the big-endian MEM_B/MEM_W mapping. The guest
// C source, common.h and menu_state.h are never compiled or included here. The offsets below are the
// fixed serialized port layout, used only for explicit guest-word accessors and literal expectations.
//
// Coverage boundary: this is a state-sequence gate only. It does not execute gcnewoption init/draw/free
// caller ordering, box loops or primary/wrap/extra selection, box teardown 103C, camera MAIN admission,
// BK token or group refusal, root/group delta detection, sprite or UI ownership, seven-word DF944 calls,
// text or rectangle conversion, native retirement or F4 sampling, image/provider registration or
// runtime/player visuals. The no-emission case proves ordinal consumption and freshness policy only. It
// does not prove that actual callers withhold tooie_menu_emitted on token-refused or no-group paths.
// This is not a complete D operation test and not D acceptance. Actual caller and connected render/text/UI
// coverage is in the companion fixtures baseline_menu_callers_test.cpp and
// baseline_menu_render_operation_test.cpp. The bounded entry5/entry7 lifecycle owner-order cases at retained
// original-service boundaries belong to the caller companion.

#include "recomp.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "menu_operation_layout.h"
#include "menu_operation_externals.inc"

namespace candidate {
#include "menu_operation_declarations.inc"
#include "menu_operation.inc"
}

static_assert(MENU_OPERATION_PROFILE_STATE == 1, "the generated extraction must be the state profile");

namespace {

// Synthetic guest RAM. Every region the test owns lies below the linked image.
constexpr uint32_t ram_base = 0x80000000u;
constexpr uint32_t ram_bytes = 16u * 1024u * 1024u;
constexpr uint64_t ram_end = uint64_t(ram_base) + uint64_t(ram_bytes);

// Owners and gfx are numeric guest identities. The state helpers never dereference them.
constexpr uint32_t identity_region_begin = 0x80400000u;
constexpr uint32_t identity_region_end = 0x80420000u;
constexpr uint32_t owner_a = 0x80400100u;
constexpr uint32_t owner_b = 0x80400200u;
constexpr uint32_t owner_c = 0x80400300u;
constexpr uint32_t owner_d = 0x80400400u;
constexpr uint32_t owner_e = 0x80400500u;
constexpr uint32_t gfx_a = 0x80410000u;
constexpr uint32_t gfx_b = 0x80410800u;
constexpr uint32_t sprite_buffers_word = 0x80412340u;

// Real aligned 32-byte guest context storage with 16-byte canaries on both sides.
constexpr uint32_t context_region_begin = 0x80600000u;
constexpr uint32_t context_region_end = 0x80600400u;
constexpr uint32_t context_buffer_bytes = 32u;
constexpr uint32_t context_canary_bytes = 16u;
constexpr uint8_t context_canary = 0x5Au;
constexpr uint32_t context_fill_word = 0xCCCCCCCCu;
constexpr uint32_t outer_previous = 0x80600040u;
constexpr uint32_t inner_previous = 0x806000C0u;
constexpr uint32_t second_inner_previous = 0x80600140u;
constexpr uint32_t active_copy = 0x806001C0u;

// Disjoint synthetic stack. The permitted frame span comes only from MENU_OPERATION_STACK_BYTES.
constexpr uint32_t stack_top = 0x80700000u;
constexpr uint32_t stack_guard_bytes = 4096u;
constexpr uint32_t argument_home_bytes = 16u;
constexpr uint32_t home_canary_bytes = 16u;
constexpr uint32_t stack_region_begin = stack_top - stack_guard_bytes;
constexpr uint32_t stack_region_end = stack_top + argument_home_bytes + home_canary_bytes;
constexpr uint8_t stack_canary = 0xA5u;
constexpr uint32_t caller_return_address = 0x80700F00u;

// Register words that no state helper consumes. Getters, no-argument helpers and submit-current
// receive them to show that they read guest memory rather than test-provided arguments.
constexpr uint32_t noise_a0 = 0x7EAD00A0u;
constexpr uint32_t noise_a1 = 0x7EAD00A1u;
constexpr uint32_t noise_a2 = 0x7EAD00A2u;
constexpr uint32_t noise_a3 = 0x7EAD00A3u;

// COP0 status words: CU1 usable with FR clear, and CU1 usable with FR set.
constexpr uint32_t status_fr0 = 0x20000000u;
constexpr uint32_t status_fr1 = 0x24000000u;

// Generated extraction layout. These macros are the only source of image, state and stack values.
const uint32_t image_origin = uint32_t(MENU_OPERATION_IMAGE_ORIGIN);
const uint32_t image_bytes = uint32_t(MENU_OPERATION_IMAGE_BYTES);
const uint32_t stack_bytes = uint32_t(MENU_OPERATION_STACK_BYTES);
const uint32_t menu_state = uint32_t(MENU_OPERATION_STATE);
const uint32_t menu_state_bytes = uint32_t(MENU_OPERATION_STATE_BYTES);
const uint32_t scope_state = uint32_t(MENU_OPERATION_SCOPE_STATE);
const uint32_t scope_state_bytes = uint32_t(MENU_OPERATION_SCOPE_BYTES);
const uint32_t ui_state = uint32_t(MENU_OPERATION_UI_STATE);
const uint32_t ui_state_bytes = uint32_t(MENU_OPERATION_UI_STATE_BYTES);
const uint32_t bk_state = uint32_t(MENU_OPERATION_BK_STATE);
const uint32_t bk_state_bytes = uint32_t(MENU_OPERATION_BK_STATE_BYTES);
const uint32_t bk_frames_address = uint32_t(MENU_OPERATION_BK_FRAMES_ADDRESS);

// Fixed serialized port layout: last raw frame, three 20-byte slots, 32-byte active context.
constexpr uint32_t menu_slots_offset = 4u;
constexpr uint32_t menu_slot_bytes = 20u;
constexpr uint32_t menu_slot_count = 3u;
constexpr uint32_t menu_active_offset = 64u;
constexpr uint32_t menu_word_count = 24u;
constexpr uint32_t menu_active_first_word = 16u;
static_assert(menu_slots_offset + menu_slot_count * menu_slot_bytes == menu_active_offset, "active follows the three slots");
static_assert(menu_active_offset + 8u * 4u == menu_word_count * 4u, "the 96-byte menu ends with the active context");
static_assert(MENU_OPERATION_STATE_BYTES >= menu_word_count * 4u, "the measured menu state covers the 96-byte port view");

// Scope words: box, box_gate, model_gated, sprite_buffers.
constexpr uint32_t scope_box = 0u;
constexpr uint32_t scope_box_gate = 1u;
constexpr uint32_t scope_model_gated = 2u;
constexpr uint32_t scope_sprite_buffers = 3u;
constexpr uint32_t scope_word_count = 4u;
static_assert(MENU_OPERATION_SCOPE_BYTES >= scope_word_count * 4u, "the measured scope covers its four u32 roles");

constexpr uint32_t role_primary = 0u;
constexpr uint32_t role_upper_wrap = 1u;
constexpr uint32_t role_lower_wrap = 2u;
constexpr uint32_t role_extra = 3u;
constexpr uint32_t component_model = 0u;
constexpr uint32_t component_sprite = 1u;
constexpr uint32_t first_menu_identity = 0x30000000u;
constexpr uint32_t menu_identity_end = 0x30060000u;

struct SlotWords {
    uint32_t owner;
    uint32_t frame;
    uint32_t draws;
    uint32_t fresh;
    uint32_t emitted;
};

struct ContextWords {
    uint32_t valid;
    uint32_t slot;
    uint32_t owner;
    uint32_t gfx;
    uint32_t invocation;
    uint32_t box;
    uint32_t role;
    uint32_t cut;
};

using MenuImage = std::array<uint32_t, menu_word_count>;

const SlotWords linked_empty_slot{0u, 0u, 0u, 0u, 0u};
const ContextWords cleared_context{0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};

struct CallArguments {
    uint32_t a0;
    uint32_t a1;
    uint32_t a2;
    uint32_t a3;
};

// The only guest bytes a call may change besides its measured stack frame and argument homes.
struct WritePermission {
    bool menu;
    uint32_t output_buffer;
};

const CallArguments unused_registers{noise_a0, noise_a1, noise_a2, noise_a3};
const WritePermission no_writes{false, 0u};
const WritePermission menu_writes{true, 0u};

enum class FloatMode {
    fr0,
    fr1
};

std::vector<uint8_t> ram;
std::vector<uint8_t> ram_before_call;
uint8_t* rdram_ptr = nullptr;
std::vector<uint8_t> ui_expected;
std::vector<uint8_t> bk_expected;
std::vector<uint8_t> scope_expected;
std::string current_group = "layout validation";
FloatMode float_mode = FloatMode::fr0;

const char* float_mode_name(FloatMode mode) {
    if (mode == FloatMode::fr0) {
        return "FR0 pointer mapping";
    }
    return "FR1 pointer mapping";
}

std::string hex(uint32_t value) {
    std::ostringstream text;
    text << "0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << value;
    return text.str();
}

[[noreturn]] void fail(const std::string& why) {
    throw std::runtime_error(why);
}

void require(bool ok, const std::string& why) {
    if (!ok) {
        fail(why);
    }
}

void expect_word(uint32_t actual, uint32_t expected, const std::string& what) {
    if (actual != expected) {
        fail(what + ": expected " + hex(expected) + ", actual " + hex(actual));
    }
}

// ---------------------------------------------------------------------------------------------
// Guest memory through the established big-endian recomp mapping.

gpr guest_register(uint32_t value) {
    return gpr(int64_t(int32_t(value)));
}

uint32_t word(uint32_t address) {
    uint8_t* rdram = rdram_ptr;
    return uint32_t(MEM_W(0, guest_register(address)));
}

void put(uint32_t address, uint32_t value) {
    uint8_t* rdram = rdram_ptr;
    MEM_W(0, guest_register(address)) = int32_t(value);
}

uint8_t byte(uint32_t address) {
    uint8_t* rdram = rdram_ptr;
    return uint8_t(MEM_BU(0, guest_register(address)));
}

void put_byte(uint32_t address, uint8_t value) {
    uint8_t* rdram = rdram_ptr;
    MEM_B(0, guest_register(address)) = int8_t(value);
}

std::vector<uint8_t> bytes_at(uint32_t address, uint32_t count) {
    std::vector<uint8_t> bytes;
    for (uint32_t offset = 0u; offset < count; ++offset) {
        bytes.push_back(byte(address + offset));
    }
    return bytes;
}

void expect_bytes(uint32_t address, const std::vector<uint8_t>& expected, const std::string& what) {
    for (size_t offset = 0u; offset < expected.size(); ++offset) {
        const uint32_t at = address + uint32_t(offset);
        const uint8_t actual = byte(at);
        if (actual != expected[offset]) {
            fail(what + ": byte " + hex(at) + " expected " + hex(expected[offset]) + ", actual " + hex(actual));
        }
    }
}

bool inside(uint32_t address, uint32_t begin, uint32_t count) {
    return address >= begin && uint64_t(address) < uint64_t(begin) + uint64_t(count);
}

bool span_inside(uint32_t begin, uint32_t count, uint64_t outer_begin, uint64_t outer_end) {
    return uint64_t(begin) >= outer_begin && uint64_t(begin) + uint64_t(count) <= outer_end;
}

bool spans_overlap(uint32_t first, uint32_t first_bytes, uint32_t second, uint32_t second_bytes) {
    const uint64_t first_end = uint64_t(first) + uint64_t(first_bytes);
    const uint64_t second_end = uint64_t(second) + uint64_t(second_bytes);
    return uint64_t(first) < second_end && uint64_t(second) < first_end;
}

std::string region_of(uint32_t address) {
    if (inside(address, menu_state, menu_state_bytes)) {
        return "menu state +" + std::to_string(address - menu_state);
    }
    if (inside(address, scope_state, scope_state_bytes)) {
        return "scope state +" + std::to_string(address - scope_state);
    }
    if (inside(address, ui_state, ui_state_bytes)) {
        return "UI state +" + std::to_string(address - ui_state);
    }
    if (inside(address, bk_state, bk_state_bytes)) {
        return "BK state +" + std::to_string(address - bk_state);
    }
    if (address >= stack_region_begin && address < stack_top - stack_bytes) {
        return "stack guard below the MENU_OPERATION_STACK_BYTES bound";
    }
    if (address >= stack_top + argument_home_bytes && address < stack_region_end) {
        return "canary above the caller argument homes";
    }
    if (address >= context_region_begin && address < context_region_end) {
        return "context buffer region";
    }
    if (inside(address, image_origin, image_bytes)) {
        return "linked image +" + hex(address - image_origin);
    }
    return "synthetic RAM";
}

// ---------------------------------------------------------------------------------------------
// Port-layout accessors.

uint32_t last_raw_frame() {
    return word(menu_state);
}

SlotWords read_slot(uint32_t slot) {
    const uint32_t base = menu_state + menu_slots_offset + slot * menu_slot_bytes;
    SlotWords words{};
    words.owner = word(base + 0u);
    words.frame = word(base + 4u);
    words.draws = word(base + 8u);
    words.fresh = word(base + 12u);
    words.emitted = word(base + 16u);
    return words;
}

ContextWords read_context_at(uint32_t address) {
    ContextWords words{};
    words.valid = word(address + 0u);
    words.slot = word(address + 4u);
    words.owner = word(address + 8u);
    words.gfx = word(address + 12u);
    words.invocation = word(address + 16u);
    words.box = word(address + 20u);
    words.role = word(address + 24u);
    words.cut = word(address + 28u);
    return words;
}

ContextWords read_active() {
    return read_context_at(menu_state + menu_active_offset);
}

MenuImage read_menu() {
    MenuImage image{};
    for (uint32_t index = 0u; index < menu_word_count; ++index) {
        image[index] = word(menu_state + index * 4u);
    }
    return image;
}

std::string menu_word_name(uint32_t index) {
    const char* const slot_fields[] = {"owner", "frame", "draws", "fresh", "emitted"};
    const char* const active_fields[] = {"valid", "slot", "owner", "gfx", "invocation", "box", "role", "cut"};
    if (index == 0u) {
        return "last_raw";
    }
    if (index < menu_active_first_word) {
        const uint32_t slot = (index - 1u) / 5u;
        const uint32_t field = (index - 1u) % 5u;
        return "slot" + std::to_string(slot) + "." + slot_fields[field];
    }
    return std::string("active.") + active_fields[index - menu_active_first_word];
}

void expect_context(const ContextWords& actual, const ContextWords& expected, const std::string& what) {
    expect_word(actual.valid, expected.valid, what + " [valid]");
    expect_word(actual.slot, expected.slot, what + " [slot]");
    expect_word(actual.owner, expected.owner, what + " [owner]");
    expect_word(actual.gfx, expected.gfx, what + " [gfx]");
    expect_word(actual.invocation, expected.invocation, what + " [invocation]");
    expect_word(actual.box, expected.box, what + " [box]");
    expect_word(actual.role, expected.role, what + " [role]");
    expect_word(actual.cut, expected.cut, what + " [cut]");
}

void expect_active(const ContextWords& expected, const std::string& what) {
    expect_context(read_active(), expected, what + " (active context)");
}

void expect_slot(uint32_t slot, const SlotWords& expected, const std::string& what) {
    const SlotWords actual = read_slot(slot);
    const std::string prefix = what + " (physical slot " + std::to_string(slot) + ")";
    expect_word(actual.owner, expected.owner, prefix + " [owner]");
    expect_word(actual.frame, expected.frame, prefix + " [frame]");
    expect_word(actual.draws, expected.draws, prefix + " [draws]");
    expect_word(actual.fresh, expected.fresh, prefix + " [fresh]");
    expect_word(actual.emitted, expected.emitted, prefix + " [emitted]");
}

void expect_menu_words(const MenuImage& expected, uint32_t first, uint32_t last, const std::string& what) {
    const MenuImage actual = read_menu();
    for (uint32_t index = first; index < last; ++index) {
        expect_word(actual[index], expected[index], what + " [" + menu_word_name(index) + "]");
    }
}

void expect_menu_unchanged(const MenuImage& before, const std::string& what) {
    expect_menu_words(before, 0u, menu_word_count, what);
}

void expect_menu_except_last_raw(const MenuImage& before, const std::string& what) {
    expect_menu_words(before, 1u, menu_word_count, what);
}

void expect_slots_unchanged(const MenuImage& before, const std::string& what) {
    expect_menu_words(before, 1u, menu_active_first_word, what);
}

void expect_menu_initial(uint32_t last_raw, const std::string& what) {
    MenuImage initial{};
    initial[0] = last_raw;
    expect_menu_words(initial, 0u, menu_word_count, what);
}

// ---------------------------------------------------------------------------------------------
// Linked image and per-scenario setup.

const std::vector<uint8_t>& linked_image() {
    static std::vector<uint8_t> bytes;
    if (bytes.empty()) {
        std::ifstream input(MENU_OPERATION_IMAGE_PATH, std::ios::binary);
        require(bool(input), std::string("cannot read MENU_OPERATION_IMAGE_PATH ") + MENU_OPERATION_IMAGE_PATH);
        bytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
        require(bytes.size() == size_t(image_bytes), "the pinned image size equals MENU_OPERATION_IMAGE_BYTES");
    }
    return bytes;
}

void require_linked_menu_and_scope_zero(const std::string& what) {
    // Typed first use: the 24 menu view words and the four scope roles start at zero. Bytes past those views are the
    // linked image's (checked against the ELF by the extractor), not a second zero approval.
    expect_menu_initial(0u, what + ": linked menu initializer");
    for (uint32_t field = 0u; field < scope_word_count; ++field) {
        expect_word(word(scope_state + field * 4u), 0u,
            what + ": linked scope initializer word " + std::to_string(field));
    }
}

// Fresh synthetic RAM holding the actual linked image. Menu and scope initializers come only from it.
void load_linked_image() {
    ram.assign(ram_bytes, 0u);
    rdram_ptr = ram.data();
    const std::vector<uint8_t>& image = linked_image();
    for (uint32_t index = 0u; index < image_bytes; ++index) {
        put_byte(image_origin + index, image[index]);
    }
    require_linked_menu_and_scope_zero("reloaded linked image");
    ui_expected = bytes_at(ui_state, ui_state_bytes);
    bk_expected = bytes_at(bk_state, bk_state_bytes);
    scope_expected = bytes_at(scope_state, scope_state_bytes);
}

// Test setup of a scope word. No state-profile helper writes the scope.
void set_scope_word(uint32_t field, uint32_t value) {
    put(scope_state + field * 4u, value);
    scope_expected = bytes_at(scope_state, scope_state_bytes);
}

// Test setup of the actual BK diagnostics.frames raw word at the extractor's bound address.
void set_bk_raw_frames(uint32_t raw_frame) {
    put(bk_frames_address, raw_frame);
    bk_expected = bytes_at(bk_state, bk_state_bytes);
}

void require_group_end_invariants() {
    expect_bytes(ui_state, ui_expected, "UI state outside the state profile is retained");
    expect_bytes(bk_state, bk_expected, "BK state is unchanged apart from the test's frames word");
    expect_bytes(scope_state, scope_expected, "scope state holds only its setup words");
}

// ---------------------------------------------------------------------------------------------
// Context buffers with adjacent canaries.

void arm_context_buffer(uint32_t address) {
    for (uint32_t offset = 0u; offset < context_canary_bytes; ++offset) {
        put_byte(address - context_canary_bytes + offset, context_canary);
        put_byte(address + context_buffer_bytes + offset, context_canary);
    }
    for (uint32_t offset = 0u; offset < context_buffer_bytes; offset += 4u) {
        put(address + offset, context_fill_word);
    }
}

void require_context_canaries(uint32_t address, const std::string& call) {
    for (uint32_t offset = 0u; offset < context_canary_bytes; ++offset) {
        const uint32_t below = address - context_canary_bytes + offset;
        const uint32_t above = address + context_buffer_bytes + offset;
        require(byte(below) == context_canary, call + " wrote " + hex(below) + " below its 32-byte context buffer");
        require(byte(above) == context_canary, call + " wrote " + hex(above) + " above its 32-byte context buffer");
    }
}

// ---------------------------------------------------------------------------------------------
// One actual candidate call with o32 arguments in a0..a3.

using saved_gpr = decltype(&recomp_context::r16);
using saved_fpr = decltype(&recomp_context::f20);
constexpr size_t callee_saved_gpr_count = 10u;
constexpr size_t callee_saved_fpr_count = 12u;
const saved_gpr callee_saved_gprs[callee_saved_gpr_count] = {&recomp_context::r16, &recomp_context::r17,
    &recomp_context::r18, &recomp_context::r19, &recomp_context::r20, &recomp_context::r21, &recomp_context::r22,
    &recomp_context::r23, &recomp_context::r28, &recomp_context::r30};
const char* const callee_saved_gpr_names[callee_saved_gpr_count] = {"r16", "r17", "r18", "r19", "r20", "r21",
    "r22", "r23", "r28", "r30"};
const saved_fpr callee_saved_fprs[callee_saved_fpr_count] = {&recomp_context::f20, &recomp_context::f21,
    &recomp_context::f22, &recomp_context::f23, &recomp_context::f24, &recomp_context::f25, &recomp_context::f26,
    &recomp_context::f27, &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
const char* const callee_saved_fpr_names[callee_saved_fpr_count] = {"f20", "f21", "f22", "f23", "f24", "f25",
    "f26", "f27", "f28", "f29", "f30", "f31"};

void configure_float_mode(recomp_context& context) {
    if (float_mode == FloatMode::fr0) {
        context.status_reg = status_fr0;
        context.f_odd = &context.f0.u32h;
        context.mips3_float_mode = 0;
        return;
    }
    context.status_reg = status_fr1;
    context.f_odd = &context.f1.u32l;
    context.mips3_float_mode = 1;
}

void require_callee_state_preserved(const recomp_context& context, const recomp_context& before, const std::string& call) {
    for (size_t index = 0u; index < callee_saved_gpr_count; ++index) {
        const saved_gpr reg = callee_saved_gprs[index];
        require(context.*reg == before.*reg, call + ": callee-saved " + callee_saved_gpr_names[index] + " changed");
    }
    for (size_t index = 0u; index < callee_saved_fpr_count; ++index) {
        const saved_fpr reg = callee_saved_fprs[index];
        require((context.*reg).u64 == (before.*reg).u64, call + ": callee-saved " + callee_saved_fpr_names[index] + " changed");
    }
    require(context.r29 == before.r29, call + ": SP was not restored");
    require(context.r31 == before.r31, call + ": RA was not preserved");
    require(context.f_odd == before.f_odd, call + ": odd-FPR pointer mapping changed");
    require(context.mips3_float_mode == before.mips3_float_mode, call + ": float mode changed");
    require(context.status_reg == before.status_reg, call + ": status register changed");
}

void arm_stack_canaries() {
    for (uint32_t address = stack_region_begin; address < stack_region_end; ++address) {
        put_byte(address, stack_canary);
    }
}

void require_stack_canaries(const std::string& call) {
    for (uint32_t address = stack_region_begin; address < stack_top - stack_bytes; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) + " below the extractor's MENU_OPERATION_STACK_BYTES bound");
    }
    for (uint32_t address = stack_top + argument_home_bytes; address < stack_region_end; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) + " above the caller argument homes");
    }
}

uint32_t guest_address_of_raw(size_t index) {
    const size_t word_base = index & ~size_t(3u);
    const size_t lane = (index & size_t(3u)) ^ size_t(3u);
    return ram_base + uint32_t(word_base + lane);
}

// Raw backing comparison is used only for byte equality. Permitted spans are word aligned, so a guest
// span and its raw backing span cover the same bytes.
void require_unchanged_raw_span(size_t first, size_t last, const std::string& call) {
    if (first >= last) {
        return;
    }
    if (std::memcmp(ram.data() + first, ram_before_call.data() + first, last - first) == 0) {
        return;
    }
    for (size_t index = first; index < last; ++index) {
        if (ram[index] != ram_before_call[index]) {
            const uint32_t address = guest_address_of_raw(index);
            fail(call + " wrote " + hex(address) + " (" + region_of(address) + ") outside its permitted ranges");
        }
    }
}

struct GuestSpan {
    uint32_t begin;
    uint32_t end;
};

void require_only_permitted_writes(const std::string& call, const WritePermission& permission) {
    std::vector<GuestSpan> permitted;
    permitted.push_back(GuestSpan{stack_top - stack_bytes, stack_top + argument_home_bytes});
    if (permission.menu) {
        permitted.push_back(GuestSpan{menu_state, menu_state + menu_word_count * 4u});
    }
    if (permission.output_buffer != 0u) {
        permitted.push_back(GuestSpan{permission.output_buffer, permission.output_buffer + context_buffer_bytes});
    }
    std::sort(permitted.begin(), permitted.end(), [](const GuestSpan& left, const GuestSpan& right) {
        return left.begin < right.begin;
    });
    size_t cursor = 0u;
    for (const GuestSpan& span : permitted) {
        const size_t span_first = size_t(span.begin - ram_base);
        const size_t span_last = size_t(span.end - ram_base);
        require_unchanged_raw_span(cursor, span_first, call);
        cursor = std::max(cursor, span_last);
    }
    require_unchanged_raw_span(cursor, ram.size(), call);
}

uint32_t invoke(recomp_func_t* function, const std::string& call, const CallArguments& registers, const WritePermission& permission) {
    arm_stack_canaries();
    ram_before_call = ram;
    recomp_context context{};
    uint32_t seed = 0u;
    for (size_t index = 0u; index < callee_saved_gpr_count; ++index) {
        context.*callee_saved_gprs[index] = guest_register(0x5A5A0010u + seed);
        seed = seed + 1u;
    }
    for (size_t index = 0u; index < callee_saved_fpr_count; ++index) {
        (context.*callee_saved_fprs[index]).u64 = 0x4142434400000000ull + seed;
        seed = seed + 1u;
    }
    context.r29 = guest_register(stack_top);
    context.r31 = guest_register(caller_return_address);
    configure_float_mode(context);
    context.r4 = guest_register(registers.a0);
    context.r5 = guest_register(registers.a1);
    context.r6 = guest_register(registers.a2);
    context.r7 = guest_register(registers.a3);
    const recomp_context before = context;
    function(rdram_ptr, &context);
    require_callee_state_preserved(context, before, call);
    require_stack_canaries(call);
    require_only_permitted_writes(call, permission);
    return uint32_t(context.r2);
}

// ---------------------------------------------------------------------------------------------
// The 14 actual helpers. Each wrapper states exactly which guest bytes the call may write.

uint32_t menu_frame(uint32_t raw_frame) {
    const std::string call = "tooie_menu_frame(raw=" + hex(raw_frame) + ")";
    const CallArguments registers{raw_frame, noise_a1, noise_a2, noise_a3};
    return invoke(candidate::tooie_menu_frame, call, registers, menu_writes);
}

uint32_t menu_initialize(uint32_t owner, uint32_t frame) {
    const std::string call = "tooie_menu_initialize(owner=" + hex(owner) + ", frame=" + hex(frame) + ")";
    const CallArguments registers{owner, frame, noise_a2, noise_a3};
    return invoke(candidate::tooie_menu_initialize, call, registers, menu_writes);
}

void menu_retire(uint32_t owner) {
    const std::string call = "tooie_menu_retire(owner=" + hex(owner) + ")";
    const CallArguments registers{owner, noise_a1, noise_a2, noise_a3};
    invoke(candidate::tooie_menu_retire, call, registers, menu_writes);
}

void menu_enter(uint32_t owner, uint32_t gfx, uint32_t frame, uint32_t previous) {
    const std::string call = "tooie_menu_enter(owner=" + hex(owner) + ", gfx=" + hex(gfx) + ", frame=" + hex(frame) + ", previous=" + hex(previous) + ")";
    arm_context_buffer(previous);
    const CallArguments registers{owner, gfx, frame, previous};
    const WritePermission permission{true, previous};
    invoke(candidate::tooie_menu_enter, call, registers, permission);
    require_context_canaries(previous, call);
}

void menu_leave(uint32_t previous) {
    const std::string call = "tooie_menu_leave(previous=" + hex(previous) + ")";
    const CallArguments registers{previous, noise_a1, noise_a2, noise_a3};
    invoke(candidate::tooie_menu_leave, call, registers, menu_writes);
    require_context_canaries(previous, call);
}

uint32_t menu_occurrence(uint32_t box, uint32_t role) {
    const std::string call = "tooie_menu_occurrence(box=" + std::to_string(box) + ", role=" + std::to_string(role) + ")";
    const CallArguments registers{box, role, noise_a2, noise_a3};
    return invoke(candidate::tooie_menu_occurrence, call, registers, menu_writes);
}

void menu_invalidate_active() {
    invoke(candidate::tooie_menu_invalidate_active, "tooie_menu_invalidate_active()", unused_registers, menu_writes);
}

uint32_t menu_identity(uint32_t gfx, uint32_t component) {
    const std::string call = "tooie_menu_identity(gfx=" + hex(gfx) + ", component=" + hex(component) + ")";
    const CallArguments registers{gfx, component, noise_a2, noise_a3};
    return invoke(candidate::tooie_menu_identity, call, registers, no_writes);
}

void menu_emitted() {
    invoke(candidate::tooie_menu_emitted, "tooie_menu_emitted()", unused_registers, menu_writes);
}

void menu_submitted(uint32_t frame) {
    const std::string call = "tooie_menu_submitted(frame=" + hex(frame) + ")";
    const CallArguments registers{frame, noise_a1, noise_a2, noise_a3};
    invoke(candidate::tooie_menu_submitted, call, registers, menu_writes);
}

ContextWords menu_active(uint32_t destination) {
    const std::string call = "tooie_menu_active(destination=" + hex(destination) + ")";
    arm_context_buffer(destination);
    const CallArguments registers{destination, noise_a1, noise_a2, noise_a3};
    const WritePermission permission{false, destination};
    invoke(candidate::tooie_menu_active, call, registers, permission);
    require_context_canaries(destination, call);
    return read_context_at(destination);
}

uint32_t menu_model_gated() {
    return invoke(candidate::tooie_menu_model_gated, "tooie_menu_model_gated()", unused_registers, no_writes);
}

uint32_t menu_sprite_buffers() {
    return invoke(candidate::tooie_menu_sprite_buffers, "tooie_menu_sprite_buffers()", unused_registers, no_writes);
}

void menu_submit_current_with_registers(const CallArguments& irrelevant_registers) {
    const std::string call = "tooie_menu_submit_current() with irrelevant a0=" + hex(irrelevant_registers.a0);
    invoke(candidate::tooie_menu_submit_current, call, irrelevant_registers, menu_writes);
}

void menu_submit_current() {
    menu_submit_current_with_registers(unused_registers);
}

// ---------------------------------------------------------------------------------------------
// Short shared setup and assertion helpers.

// The caller contract: derive a construction from a raw diagnostics.frames word.
uint32_t begin_construction(uint32_t raw_frame) {
    const uint32_t frame = menu_frame(raw_frame);
    expect_word(frame, raw_frame + 1u, "construction derived from raw " + hex(raw_frame));
    expect_word(last_raw_frame(), raw_frame, "last_raw records raw " + hex(raw_frame));
    return frame;
}

void expect_identity(uint32_t gfx, uint32_t component, uint32_t expected, const std::string& what) {
    const uint32_t identity = menu_identity(gfx, component);
    expect_word(identity, expected, what);
    require(identity >= first_menu_identity, what + ": identity below 0x30000000");
    require(identity < menu_identity_end, what + ": identity reaches 0x30060000");
}

void enter_emit_leave(uint32_t owner, uint32_t gfx, uint32_t frame) {
    menu_enter(owner, gfx, frame, outer_previous);
    require(read_active().valid == 1u, "setup draw of " + hex(owner) + " in construction " + hex(frame) + " is admitted");
    menu_emitted();
    menu_leave(outer_previous);
}

// ---------------------------------------------------------------------------------------------
// 1. Linked initializer and scope queries.

void group_linked_initializer_and_scope_queries() {
    load_linked_image();
    require_linked_menu_and_scope_zero("group 1");
    expect_word(menu_model_gated(), 0u, "model_gated with the linked zero scope");
    expect_word(menu_sprite_buffers(), 0u, "sprite_buffers with the linked zero scope");

    set_scope_word(scope_model_gated, 1u);
    expect_word(menu_model_gated(), 1u, "model_gated with scope.model_gated 1");
    set_scope_word(scope_model_gated, 0x80000000u);
    expect_word(menu_model_gated(), 1u, "model_gated returns exactly 1 for scope.model_gated 0x80000000");
    set_scope_word(scope_sprite_buffers, sprite_buffers_word);
    expect_word(menu_sprite_buffers(), sprite_buffers_word, "sprite_buffers returns the exact scope word");

    set_scope_word(scope_box, 7u);
    set_scope_word(scope_box_gate, 1u);
    expect_word(menu_model_gated(), 1u, "box 7 and box_gate 1 do not change model_gated 1");
    expect_word(menu_sprite_buffers(), sprite_buffers_word, "box 7 and box_gate 1 do not change sprite_buffers");

    set_scope_word(scope_model_gated, 0u);
    set_scope_word(scope_sprite_buffers, 0u);
    expect_word(menu_model_gated(), 0u, "model_gated 0 while box 7 and box_gate 1 remain");
    expect_word(menu_sprite_buffers(), 0u, "sprite_buffers 0 while box 7 and box_gate 1 remain");

    expect_menu_initial(0u, "scope queries open no menu context and leave the menu image");
    expect_context(menu_active(active_copy), cleared_context, "active getter after the scope queries");
}

// ---------------------------------------------------------------------------------------------
// 2. Raw frame observation.

void group_raw_frame_observation() {
    load_linked_image();
    expect_word(menu_frame(0u), 1u, "raw 0 derives construction 1");
    expect_menu_initial(0u, "raw 0 on the linked image");

    expect_word(menu_initialize(owner_a, 1u), 1u, "populate: initialize A in construction 1");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "populated slot");
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "populated active");
    const MenuImage populated = read_menu();

    expect_word(menu_frame(0u), 1u, "repeating raw 0");
    expect_menu_unchanged(populated, "repeating raw 0 preserves the populated state");

    expect_word(menu_frame(5u), 6u, "raw 5 derives construction 6");
    expect_word(last_raw_frame(), 5u, "raw 5 is recorded");
    expect_menu_except_last_raw(populated, "a raw increase only updates last_raw");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "slot frame stays 1 until another API acts");

    expect_word(menu_frame(0xFFFFFFFEu), 0xFFFFFFFFu, "raw 0xFFFFFFFE derives the valid construction 0xFFFFFFFF");
    expect_word(last_raw_frame(), 0xFFFFFFFEu, "raw 0xFFFFFFFE is recorded");
    expect_menu_except_last_raw(populated, "raw 0xFFFFFFFE keeps the populated fields");

    expect_word(menu_frame(0xFFFFFFFFu), 0u, "raw 0xFFFFFFFF has no construction");
    expect_word(last_raw_frame(), 0xFFFFFFFFu, "raw 0xFFFFFFFF is recorded");
    expect_menu_except_last_raw(populated, "nondecreasing raw 0xFFFFFFFF neither wraps nor resets");

    expect_word(menu_frame(0xFFFFFFFFu), 0u, "repeated raw 0xFFFFFFFF stays invalid");
    expect_word(last_raw_frame(), 0xFFFFFFFFu, "repeated raw 0xFFFFFFFF is recorded");
    expect_menu_except_last_raw(populated, "repeated raw 0xFFFFFFFF keeps the populated fields");

    expect_word(menu_frame(0u), 1u, "raw decrease 0xFFFFFFFF to 0 derives construction 1");
    expect_menu_initial(0u, "raw decrease 0xFFFFFFFF to 0 restores the initial menu image");

    expect_word(menu_frame(10u), 11u, "raw 10 derives construction 11");
    expect_word(menu_initialize(owner_b, 11u), 1u, "populate: initialize B in construction 11");
    menu_enter(owner_b, gfx_b, 11u, outer_previous);
    expect_slot(0u, {owner_b, 11u, 1u, 1u, 0u}, "repopulated slot");
    expect_active({1u, 0u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "repopulated active");
    expect_word(menu_frame(7u), 8u, "ordinary backward raw step 10 to 7 derives construction 8");
    expect_menu_initial(7u, "ordinary backward raw step restores the initial image and records raw 7");
}

// ---------------------------------------------------------------------------------------------
// 3. Registration is bounded and never evicts.

void group_registration_bounded_never_evicts() {
    load_linked_image();
    begin_construction(0u);
    MenuImage before = read_menu();
    expect_word(menu_initialize(0u, 1u), 0u, "initialize refuses owner 0");
    expect_menu_unchanged(before, "owner 0 refusal");
    expect_word(menu_initialize(owner_a, 0u), 0u, "initialize refuses frame 0");
    expect_menu_unchanged(before, "frame 0 refusal");

    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_slot(0u, {owner_a, 1u, 0u, 1u, 0u}, "A takes the first free slot");
    expect_slot(1u, linked_empty_slot, "slot 1 still free after A");
    expect_slot(2u, linked_empty_slot, "slot 2 still free after A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_slot(1u, {owner_b, 1u, 0u, 1u, 0u}, "B takes the next free slot");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "C takes the last free slot");
    expect_active(cleared_context, "registration opens no context");

    before = read_menu();
    expect_word(menu_initialize(owner_d, 1u), 0u, "a fourth owner is refused in the same construction");
    expect_menu_unchanged(before, "fourth owner refusal in construction 1");

    begin_construction(5u);
    before = read_menu();
    expect_word(menu_initialize(owner_d, 6u), 0u, "a fourth owner is refused in a later construction although every registration is stale");
    expect_menu_unchanged(before, "fourth owner refusal in construction 6");

    menu_enter(owner_b, gfx_b, 6u, outer_previous);
    expect_active({1u, 1u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "B draws in construction 6");
    menu_emitted();
    menu_leave(outer_previous);
    menu_submitted(6u);
    expect_slot(1u, {owner_b, 6u, 1u, 0u, 1u}, "B history before reinitialization");

    begin_construction(6u);
    expect_word(menu_initialize(owner_b, 7u), 1u, "reinitialize registered B in construction 7");
    expect_slot(1u, {owner_b, 6u, 1u, 1u, 0u}, "reinitialization sets only fresh 1 and emitted 0, keeping frame 6 and draws 1");
    expect_slot(0u, {owner_a, 1u, 0u, 1u, 0u}, "reinitialization of B keeps A");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "reinitialization of B keeps C");
}

// ---------------------------------------------------------------------------------------------
// 4. Retirement and same-construction reuse.

void group_retirement_and_same_construction_reuse() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    menu_emitted();
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 1u}, "A drew and emitted");

    begin_construction(0u);
    menu_retire(owner_a);
    expect_slot(0u, {0u, 1u, 1u, 1u, 0u}, "retire clears owner and emitted, keeping frame, draws and fresh");
    expect_slot(1u, {owner_b, 1u, 0u, 1u, 0u}, "retiring A keeps B");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "retiring A keeps C");
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "retire does not touch the active context");

    MenuImage before = read_menu();
    menu_retire(owner_d);
    expect_menu_unchanged(before, "retiring an unknown owner has no effect");

    expect_word(menu_initialize(owner_d, 1u), 0u, "initialize cannot reuse slot 0 freed in construction 1");
    expect_menu_unchanged(before, "same-construction initialize refusal");
    menu_enter(owner_d, gfx_b, 1u, inner_previous);
    expect_context(read_context_at(inner_previous), {1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "refused same-construction enter saves the prior context");
    expect_active(cleared_context, "enter cannot reuse slot 0 freed in construction 1");
    expect_slots_unchanged(before, "same-construction enter refusal");
    menu_leave(inner_previous);
    menu_leave(outer_previous);
    expect_active(cleared_context, "both scopes closed");

    begin_construction(1u);
    expect_word(menu_initialize(owner_d, 2u), 1u, "initialize reuses slot 0 in a later construction");
    expect_slot(0u, {owner_d, 2u, 0u, 1u, 0u}, "the reused slot starts a fresh lifetime");

    begin_construction(1u);
    menu_retire(owner_d);
    expect_slot(0u, {0u, 2u, 0u, 1u, 0u}, "D retired in construction 2");
    before = read_menu();
    menu_enter(owner_e, gfx_a, 2u, outer_previous);
    expect_active(cleared_context, "enter cannot reuse slot 0 freed in construction 2 while B and C are previous-construction registrations");
    expect_slots_unchanged(before, "construction 2 enter refusal");
    menu_leave(outer_previous);

    begin_construction(2u);
    menu_enter(owner_e, gfx_a, 3u, outer_previous);
    expect_slot(0u, {owner_e, 3u, 1u, 1u, 0u}, "enter reuses slot 0 in construction 3 with a fresh lifetime");
    expect_slot(1u, {owner_b, 1u, 0u, 1u, 0u}, "stale B is not displaced while a free slot is usable");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "stale C is not displaced while a free slot is usable");
    expect_active({1u, 0u, owner_e, gfx_a, 0u, 0u, 0u, 1u}, "E admitted in construction 3");
    menu_leave(outer_previous);

    // Raw rollover: the caller observes the frame first, then retires.
    load_linked_image();
    begin_construction(0xFFFFFFFDu);
    expect_word(menu_initialize(owner_a, 0xFFFFFFFEu), 1u, "initialize A in construction 0xFFFFFFFE");
    expect_word(menu_frame(0xFFFFFFFFu), 0u, "raw 0xFFFFFFFF has no construction");
    expect_slot(0u, {owner_a, 0xFFFFFFFEu, 0u, 1u, 0u}, "raw 0xFFFFFFFF does not reset registrations");
    expect_word(menu_frame(0u), 1u, "rollover raw 0 derives construction 1");
    expect_menu_initial(0u, "rollover restart before retire");
    menu_retire(owner_a);
    expect_menu_initial(0u, "retire after the rollover restart finds no owner");
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A after the rollover");
    expect_slot(0u, {owner_a, 1u, 0u, 1u, 0u}, "A registered fresh after the rollover");
}

// ---------------------------------------------------------------------------------------------
// 5. Free-first and stale draw-time admission.

void group_free_first_and_stale_admission() {
    load_linked_image();
    begin_construction(0u);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "a draw without initialize takes a free slot");
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "A admitted at draw time");
    menu_leave(outer_previous);

    begin_construction(3u);
    menu_enter(owner_b, gfx_b, 4u, outer_previous);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "stale A is kept while a free slot is usable");
    expect_slot(1u, {owner_b, 4u, 1u, 1u, 0u}, "B takes the free slot first");
    expect_slot(2u, linked_empty_slot, "slot 2 untouched");
    expect_active({1u, 1u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "B admitted into slot 1");
    menu_leave(outer_previous);

    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    enter_emit_leave(owner_a, gfx_a, 1u);
    menu_submitted(1u);
    expect_slot(0u, {owner_a, 1u, 1u, 0u, 1u}, "A history committed in construction 1");

    begin_construction(1u);
    MenuImage before = read_menu();
    menu_enter(owner_d, gfx_b, 2u, outer_previous);
    expect_active(cleared_context, "D is refused in construction 2");
    expect_slots_unchanged(before, "construction 2 refusal keeps every registration");
    menu_leave(outer_previous);

    begin_construction(2u);
    menu_enter(owner_b, gfx_b, 3u, outer_previous);
    expect_slot(1u, {owner_b, 3u, 1u, 1u, 0u}, "B draws in construction 3");
    menu_leave(outer_previous);
    menu_enter(owner_d, gfx_b, 3u, outer_previous);
    expect_active({1u, 0u, owner_d, gfx_b, 0u, 0u, 0u, 1u}, "D replaces the first stale owner");
    expect_slot(0u, {owner_d, 3u, 1u, 1u, 0u}, "D in physical slot 0");
    expect_slot(1u, {owner_b, 3u, 1u, 1u, 0u}, "B drawn in construction 3 is preserved");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "C not yet displaced");
    menu_leave(outer_previous);

    menu_enter(owner_a, gfx_a, 3u, outer_previous);
    expect_active({1u, 2u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "displaced A is readmitted into another stale slot");
    expect_slot(2u, {owner_a, 3u, 1u, 1u, 0u}, "readmitted A starts fresh in physical slot 2");
    expect_slot(0u, {owner_d, 3u, 1u, 1u, 0u}, "D kept in physical slot 0");
    expect_slot(1u, {owner_b, 3u, 1u, 1u, 0u}, "B kept in physical slot 1");
    menu_leave(outer_previous);

    before = read_menu();
    menu_enter(owner_e, gfx_a, 3u, outer_previous);
    expect_active(cleared_context, "E cannot evict construction 3 drawers");
    expect_slots_unchanged(before, "construction 3 refusal");
    menu_leave(outer_previous);

    begin_construction(3u);
    before = read_menu();
    menu_enter(owner_e, gfx_a, 4u, outer_previous);
    expect_active(cleared_context, "E cannot evict previous-construction drawers");
    expect_slots_unchanged(before, "construction 4 refusal");
    menu_leave(outer_previous);
}

// ---------------------------------------------------------------------------------------------
// 6. Two invocations and refusal consumption.

void group_two_invocations_and_refusal_consumption() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "first enter grants invocation 0");
    menu_emitted();
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 1u, 0u, 0u, 1u}, "second enter grants invocation 1");
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_active(cleared_context, "third enter in construction 1 is refused");
    expect_slot(0u, {owner_a, 1u, 2u, 1u, 1u}, "refusal does not count past 2");
    menu_leave(outer_previous);

    // State-sequence proof only: invocation 0 below stands for a later rejected or no-output draw, so
    // the test performs no emitted call for it. No BK token decision is executed here.
    begin_construction(1u);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "construction 2 first admission is invocation 0");
    expect_slot(0u, {owner_a, 2u, 1u, 1u, 0u}, "a new construction resets draws and emitted");
    menu_leave(outer_previous);
    expect_slot(0u, {owner_a, 2u, 1u, 1u, 0u}, "no-output draw consumed its ordinal without emission");
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 1u, 0u, 0u, 1u}, "next admission still uses invocation 1");
    expect_slot(0u, {owner_a, 2u, 2u, 1u, 0u}, "both ordinals consumed");
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active(cleared_context, "third admission in construction 2 is refused");
    expect_slot(0u, {owner_a, 2u, 2u, 1u, 0u}, "refusal in construction 2 does not count past 2");
    menu_leave(outer_previous);
    menu_submitted(2u);
    expect_slot(0u, {owner_a, 2u, 2u, 1u, 0u}, "submission without emission keeps fresh");
}

// ---------------------------------------------------------------------------------------------
// 7. Saved context on every enter path.

void require_refused_nested_enter(uint32_t owner, uint32_t gfx, uint32_t frame, const ContextWords& outer, uint32_t outer_model_identity, const std::string& path) {
    const MenuImage before = read_menu();
    menu_enter(owner, gfx, frame, inner_previous);
    expect_context(read_context_at(inner_previous), outer, path + ": previous receives all eight prior active words");
    expect_active(cleared_context, path + ": refused enter clears the active context");
    expect_slots_unchanged(before, path + ": refused enter keeps slot history");
    expect_word(last_raw_frame(), before[0], path + ": enter does not observe the frame");
    expect_word(menu_identity(gfx_a, component_model), 0u, path + ": refused nested option cannot inherit the outer identity");
    expect_word(menu_identity(gfx, component_model), 0u, path + ": refused nested option issues no identity for its own gfx");
    menu_leave(inner_previous);
    expect_active(outer, path + ": leave restores all eight outer words");
    expect_identity(gfx_a, component_model, outer_model_identity, path + ": outer identity after leave");
}

void group_saved_context_on_every_enter_path() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_context(read_context_at(outer_previous), cleared_context, "first enter saves the cleared linked context");
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_word(menu_occurrence(5u, role_lower_wrap), 1u, "outer occurrence box 5 lower wrap");
    const ContextWords outer{1u, 2u, owner_a, gfx_a, 1u, 5u, 2u, 1u};
    expect_active(outer, "outer context");
    const uint32_t outer_model_identity = 0x30052C00u;
    expect_identity(gfx_a, component_model, outer_model_identity, "outer slot 2 invocation 1 box 5 lower model");
    expect_identity(gfx_a, component_sprite, 0x30052D00u, "outer slot 2 invocation 1 box 5 lower sprite");

    require_refused_nested_enter(0u, gfx_b, 1u, outer, outer_model_identity, "owner 0 path");
    require_refused_nested_enter(owner_d, 0u, 1u, outer, outer_model_identity, "gfx 0 path");
    require_refused_nested_enter(owner_d, gfx_b, 0u, outer, outer_model_identity, "frame 0 path");
    require_refused_nested_enter(owner_d, gfx_b, 1u, outer, outer_model_identity, "full recent slots path");
    require_refused_nested_enter(owner_a, gfx_b, 1u, outer, outer_model_identity, "invocation exhaustion path");
    expect_slot(2u, {owner_a, 1u, 2u, 1u, 0u}, "exhaustion refusal leaves A at 2 draws");

    menu_enter(owner_b, gfx_b, 1u, inner_previous);
    expect_context(read_context_at(inner_previous), outer, "valid nested enter saves the outer context");
    expect_active({1u, 0u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "valid nested B");
    menu_emitted();
    expect_slot(0u, {owner_b, 1u, 1u, 1u, 1u}, "nested emission belongs to B's slot");
    expect_slot(2u, {owner_a, 1u, 2u, 1u, 0u}, "nested emission does not mark the outer slot");
    menu_leave(inner_previous);
    expect_active(outer, "leave after valid nested B restores the outer context");
    expect_slot(0u, {owner_b, 1u, 1u, 1u, 1u}, "restoration keeps B's slot history");
    menu_emitted();
    expect_slot(2u, {owner_a, 1u, 2u, 1u, 1u}, "outer emission after leave belongs to A's slot");
    expect_slot(1u, {owner_c, 1u, 0u, 1u, 0u}, "C untouched");
    menu_leave(outer_previous);
    expect_active(cleared_context, "outer leave restores the cleared context");
}

// ---------------------------------------------------------------------------------------------
// 8. Occurrence roles and literal identities.

void require_occurrence(uint32_t box, uint32_t role, const ContextWords& expected, const std::string& what) {
    expect_word(menu_occurrence(box, role), 1u, what + ": occurrence accepted");
    expect_active(expected, what + ": occurrence records box and role");
}

void group_occurrence_roles_and_identities() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");

    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    require_occurrence(2u, role_primary, {1u, 0u, owner_a, gfx_a, 0u, 2u, 0u, 1u}, "slot 0 invocation 0 box 2 primary");
    expect_identity(gfx_a, component_model, 0x30001000u, "slot 0 invocation 0 box 2 primary model");
    expect_identity(gfx_a, component_sprite, 0x30001100u, "slot 0 invocation 0 box 2 primary sprite");
    require_occurrence(2u, role_upper_wrap, {1u, 0u, owner_a, gfx_a, 0u, 2u, 1u, 1u}, "slot 0 invocation 0 box 2 upper wrap");
    expect_identity(gfx_a, component_model, 0x30001200u, "box 2 upper wrap model");
    expect_identity(gfx_a, component_sprite, 0x30001300u, "box 2 upper wrap sprite");
    require_occurrence(2u, role_lower_wrap, {1u, 0u, owner_a, gfx_a, 0u, 2u, 2u, 1u}, "slot 0 invocation 0 box 2 lower wrap");
    expect_identity(gfx_a, component_model, 0x30001400u, "box 2 lower wrap model");
    expect_identity(gfx_a, component_sprite, 0x30001500u, "box 2 lower wrap sprite");
    require_occurrence(2u, role_extra, {1u, 0u, owner_a, gfx_a, 0u, 2u, 3u, 1u}, "slot 0 invocation 0 box 2 extra");
    expect_identity(gfx_a, component_model, 0x30001600u, "box 2 extra model");
    expect_identity(gfx_a, component_sprite, 0x30001700u, "box 2 extra sprite");
    menu_leave(outer_previous);

    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    require_occurrence(2u, role_primary, {1u, 0u, owner_a, gfx_a, 1u, 2u, 0u, 1u}, "slot 0 invocation 1 box 2 primary");
    expect_identity(gfx_a, component_model, 0x30011000u, "slot 0 invocation 1 box 2 primary model");
    expect_identity(gfx_a, component_sprite, 0x30011100u, "slot 0 invocation 1 box 2 primary sprite");
    menu_leave(outer_previous);

    menu_enter(owner_b, gfx_b, 1u, outer_previous);
    expect_active({1u, 1u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "slot 1 starts at box 0 primary");
    expect_identity(gfx_b, component_model, 0x30020000u, "physical slot 1 base model");
    expect_identity(gfx_b, component_sprite, 0x30020100u, "physical slot 1 base sprite");
    require_occurrence(31u, role_extra, {1u, 1u, owner_b, gfx_b, 0u, 31u, 3u, 1u}, "slot 1 invocation 0 box 31 extra");
    expect_identity(gfx_b, component_model, 0x3002FE00u, "slot 1 invocation 0 box 31 extra model");
    expect_identity(gfx_b, component_sprite, 0x3002FF00u, "slot 1 invocation 0 box 31 extra sprite");
    menu_leave(outer_previous);

    menu_enter(owner_c, gfx_a, 1u, outer_previous);
    expect_active({1u, 2u, owner_c, gfx_a, 0u, 0u, 0u, 1u}, "slot 2 starts at box 0 primary");
    expect_identity(gfx_a, component_model, 0x30040000u, "physical slot 2 base model");
    expect_identity(gfx_a, component_sprite, 0x30040100u, "physical slot 2 base sprite");
    menu_leave(outer_previous);
    menu_enter(owner_c, gfx_a, 1u, outer_previous);
    require_occurrence(31u, role_extra, {1u, 2u, owner_c, gfx_a, 1u, 31u, 3u, 1u}, "slot 2 invocation 1 box 31 extra");
    expect_identity(gfx_a, component_model, 0x3005FE00u, "slot 2 invocation 1 box 31 extra model");
    expect_identity(gfx_a, component_sprite, 0x3005FF00u, "last valid component");
    menu_leave(outer_previous);
}

// ---------------------------------------------------------------------------------------------
// 9. Identity refusal and explicit invalidation.

void group_identity_refusal_and_invalidation() {
    load_linked_image();
    begin_construction(0u);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_word(menu_occurrence(3u, role_lower_wrap), 1u, "box 3 lower wrap");
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 3u, 2u, 1u}, "valid box 3 lower wrap");
    expect_identity(gfx_a, component_model, 0x30001C00u, "box 3 lower wrap model");

    MenuImage before = read_menu();
    expect_word(menu_identity(gfx_b, component_model), 0u, "wrong gfx is refused");
    expect_word(menu_identity(gfx_a, 2u), 0u, "component 2 is refused");
    expect_menu_unchanged(before, "identity refusals preserve active and slot history");
    expect_identity(gfx_a, component_sprite, 0x30001D00u, "box 3 lower wrap sprite after refusals");

    expect_word(menu_occurrence(32u, role_primary), 0u, "box 32 is out of range");
    expect_active({0u, 0u, owner_a, gfx_a, 0u, 3u, 2u, 1u}, "box 32 clears only valid");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "box 32 keeps the slot");
    expect_word(menu_identity(gfx_a, component_model), 0u, "identity after box 32 is refused");

    before = read_menu();
    expect_word(menu_occurrence(5u, role_primary), 0u, "occurrence on invalid active is refused");
    expect_menu_unchanged(before, "occurrence on invalid active records no box or role");
    menu_emitted();
    expect_menu_unchanged(before, "emitted on invalid active changes no slot");
    expect_context(menu_active(active_copy), {0u, 0u, owner_a, gfx_a, 0u, 3u, 2u, 1u}, "active getter copies all eight words");
    expect_menu_unchanged(before, "active getter mutates nothing");
    menu_leave(outer_previous);

    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_word(menu_occurrence(4u, role_upper_wrap), 1u, "box 4 upper wrap");
    expect_active({1u, 0u, owner_a, gfx_a, 1u, 4u, 1u, 1u}, "valid invocation 1 box 4 upper wrap");
    expect_word(menu_occurrence(1u, 4u), 0u, "role 4 is out of range");
    expect_active({0u, 0u, owner_a, gfx_a, 1u, 4u, 1u, 1u}, "role 4 clears only valid");
    expect_slot(0u, {owner_a, 1u, 2u, 1u, 0u}, "role 4 keeps the slot");
    expect_word(menu_identity(gfx_a, component_model), 0u, "identity after role 4 is refused");
    menu_leave(outer_previous);

    begin_construction(1u);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_word(menu_occurrence(6u, role_extra), 1u, "box 6 extra");
    expect_identity(gfx_a, component_model, 0x30003600u, "box 6 extra model");
    menu_invalidate_active();
    expect_active({0u, 0u, owner_a, gfx_a, 0u, 6u, 3u, 1u}, "invalidate_active clears only valid");
    expect_slot(0u, {owner_a, 2u, 1u, 1u, 0u}, "invalidate_active keeps the slot");
    expect_word(menu_identity(gfx_a, component_model), 0u, "identity after invalidate_active is refused");
    before = read_menu();
    menu_invalidate_active();
    expect_menu_unchanged(before, "invalidating an invalid context changes nothing");
    menu_leave(outer_previous);
}

// ---------------------------------------------------------------------------------------------
// 10. Emission is separate from admission and submit.

void group_emission_separate_from_admission_and_submit() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_word(menu_occurrence(2u, role_primary), 1u, "A box 2 primary");
    expect_identity(gfx_a, component_model, 0x30001000u, "A identity before leave");
    menu_leave(outer_previous);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "enter, identity and leave neither clear fresh nor mark emitted");
    menu_submitted(1u);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "submission without emission keeps fresh");

    menu_enter(owner_b, gfx_b, 1u, outer_previous);
    menu_emitted();
    expect_slot(1u, {owner_b, 1u, 1u, 1u, 1u}, "emitted marks the current slot");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "emitted marks only the current slot");
    menu_leave(outer_previous);
    menu_submitted(2u);
    expect_slot(1u, {owner_b, 1u, 1u, 1u, 1u}, "submission of a different construction keeps fresh");
    menu_submitted(0u);
    expect_slot(1u, {owner_b, 1u, 1u, 1u, 1u}, "submission of frame 0 matches no slot");
    menu_submitted(1u);
    expect_slot(1u, {owner_b, 1u, 1u, 0u, 1u}, "matching emitted submission commits B");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "matching submission without emission keeps A fresh");

    load_linked_image();
    begin_construction(0u);
    enter_emit_leave(owner_a, gfx_a, 1u);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 1u}, "emitted in unsubmitted construction 1");
    begin_construction(1u);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "emission without submission keeps the lifetime cut into the adjacent draw");
    expect_slot(0u, {owner_a, 2u, 1u, 1u, 0u}, "adjacent construction resets emitted and keeps fresh");
    menu_leave(outer_previous);
}

// ---------------------------------------------------------------------------------------------
// 11. Actual submit-current wrapper.

void group_actual_submit_current() {
    load_linked_image();
    begin_construction(0u);
    enter_emit_leave(owner_c, gfx_b, 1u);
    expect_slot(0u, {owner_c, 1u, 1u, 1u, 1u}, "C emitted in construction 1");
    begin_construction(1u);
    enter_emit_leave(owner_a, gfx_a, 2u);
    menu_enter(owner_b, gfx_b, 2u, outer_previous);
    menu_leave(outer_previous);
    expect_slot(1u, {owner_a, 2u, 1u, 1u, 1u}, "A emitted in construction 2");
    expect_slot(2u, {owner_b, 2u, 1u, 1u, 0u}, "B drew in construction 2 without emission");
    expect_active(cleared_context, "option scope closed before submission");

    set_bk_raw_frames(1u);
    const CallArguments misleading_c{1u, 1u, owner_c, 0xFFFFFFFFu};
    menu_submit_current_with_registers(misleading_c);
    expect_word(last_raw_frame(), 1u, "submit-current observes raw 1");
    expect_slot(1u, {owner_a, 2u, 1u, 0u, 1u}, "matching owned emitted A commits");
    expect_slot(2u, {owner_b, 2u, 1u, 1u, 0u}, "matching B without emission stays fresh");
    expect_slot(0u, {owner_c, 1u, 1u, 1u, 1u}, "stale emitted C with a different frame stays fresh");

    set_bk_raw_frames(4u);
    MenuImage before = read_menu();
    const CallArguments misleading_one{1u, 1u, 1u, 1u};
    menu_submit_current_with_registers(misleading_one);
    expect_word(last_raw_frame(), 4u, "submit-current records raw 4 through frame observation");
    expect_menu_except_last_raw(before, "construction 5 matches no slot");

    load_linked_image();
    begin_construction(0xFFFFFFFEu);
    enter_emit_leave(owner_a, gfx_a, 0xFFFFFFFFu);
    expect_slot(0u, {owner_a, 0xFFFFFFFFu, 1u, 1u, 1u}, "A emitted in construction 0xFFFFFFFF");
    set_bk_raw_frames(0xFFFFFFFFu);
    before = read_menu();
    const CallArguments misleading_invalid{0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu};
    menu_submit_current_with_registers(misleading_invalid);
    expect_word(last_raw_frame(), 0xFFFFFFFFu, "submit-current records raw 0xFFFFFFFF");
    expect_menu_except_last_raw(before, "raw 0xFFFFFFFF commits nothing and does not reset");
    expect_slot(0u, {owner_a, 0xFFFFFFFFu, 1u, 1u, 1u}, "A stays fresh at raw 0xFFFFFFFF");

    set_bk_raw_frames(5u);
    menu_submit_current();
    expect_menu_initial(5u, "raw decrease to 5 through submit-current restarts and records raw 5");
}

// ---------------------------------------------------------------------------------------------
// 12. Continuity, gaps and repeated submission.

void group_continuity_gaps_and_repeated_submission() {
    load_linked_image();
    begin_construction(0u);
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_word(menu_occurrence(2u, role_primary), 1u, "A box 2 primary in construction 1");
    expect_identity(gfx_a, component_model, 0x30001000u, "A identity in construction 1");
    menu_emitted();
    menu_leave(outer_previous);
    menu_enter(owner_b, gfx_b, 1u, outer_previous);
    expect_word(menu_occurrence(2u, role_primary), 1u, "B box 2 primary in construction 1");
    expect_identity(gfx_b, component_model, 0x30021000u, "B identity in construction 1");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 1u, 1u, 0u, 1u}, "A committed in construction 1");
    expect_slot(1u, {owner_b, 1u, 1u, 0u, 1u}, "B committed in construction 1");
    const MenuImage committed = read_menu();
    menu_submit_current();
    expect_menu_unchanged(committed, "repeated submission of construction 1 is harmless");

    begin_construction(1u);
    menu_enter(owner_c, gfx_b, 2u, outer_previous);
    expect_active({1u, 2u, owner_c, gfx_b, 0u, 0u, 0u, 1u}, "new C uses slot 2 with cut 1");
    menu_emitted();
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 0u}, "adjacent A has cut 0 although C used another slot");
    expect_slot(0u, {owner_a, 2u, 1u, 0u, 0u}, "adjacent construction resets A emitted");
    expect_word(menu_occurrence(2u, role_primary), 1u, "A box 2 primary in construction 2");
    expect_identity(gfx_a, component_model, 0x30001000u, "A physical identity is stable");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(1u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 2u, 1u, 0u, 1u}, "A after construction 2 submission");
    expect_slot(2u, {owner_c, 2u, 1u, 0u, 1u}, "C committed in construction 2");
    expect_slot(1u, {owner_b, 1u, 1u, 0u, 1u}, "B history untouched in construction 2");

    begin_construction(2u);
    menu_enter(owner_a, gfx_a, 3u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 0u}, "A continues without a cut in construction 3");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(2u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 3u, 1u, 0u, 1u}, "A after construction 3 submission");

    begin_construction(3u);
    menu_enter(owner_b, gfx_b, 4u, outer_previous);
    expect_active({1u, 1u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "a gap of more than one construction makes B fresh");
    expect_slot(1u, {owner_b, 4u, 1u, 1u, 0u}, "B fresh again with emitted reset");
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 4u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 0u}, "A adjacent to construction 3 keeps cut 0");
    expect_slot(0u, {owner_a, 4u, 1u, 0u, 0u}, "A emitted reset in construction 4");
    menu_leave(outer_previous);
    expect_slot(2u, {owner_c, 2u, 1u, 0u, 1u}, "C history is independent");
}

// ---------------------------------------------------------------------------------------------
// 13. Reinitialization and lifetime freshness.

void group_reinitialization_and_lifetime_freshness() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    enter_emit_leave(owner_a, gfx_a, 1u);
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 1u}, "A emitted");
    expect_word(menu_initialize(owner_a, 1u), 1u, "reinitialize A before submission");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "reinitialization clears emitted and keeps fresh");
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "submission after reinitialization commits nothing");
    begin_construction(1u);
    menu_enter(owner_a, gfx_a, 2u, outer_previous);
    expect_active({1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "A still cut in construction 2");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(1u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 2u, 1u, 0u, 1u}, "a later admitted emitted draw commits A");

    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    enter_emit_leave(owner_a, gfx_a, 1u);
    begin_construction(0u);
    menu_retire(owner_a);
    expect_slot(0u, {0u, 1u, 1u, 1u, 0u}, "emitted A retired before submission");
    MenuImage before = read_menu();
    menu_enter(owner_d, gfx_b, 1u, outer_previous);
    expect_active(cleared_context, "same-frame reuse protection refuses D");
    expect_slots_unchanged(before, "same-frame reuse refusal");
    menu_leave(outer_previous);
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {0u, 1u, 1u, 1u, 0u}, "retired emitted A commits nothing");
    expect_slot(1u, {owner_b, 1u, 0u, 1u, 0u}, "B stays fresh");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "C stays fresh");
    begin_construction(1u);
    menu_enter(owner_d, gfx_b, 2u, outer_previous);
    expect_active({1u, 0u, owner_d, gfx_b, 0u, 0u, 0u, 1u}, "new lifetime in reused slot 0 starts with cut 1");
    expect_slot(0u, {owner_d, 2u, 1u, 1u, 0u}, "no stale commit leaked to D");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(1u);
    menu_submit_current();
    expect_slot(0u, {owner_d, 2u, 1u, 0u, 1u}, "D commits through its own emission");

    load_linked_image();
    begin_construction(0u);
    enter_emit_leave(owner_a, gfx_a, 1u);
    enter_emit_leave(owner_b, gfx_b, 1u);
    enter_emit_leave(owner_c, gfx_b, 1u);
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 1u, 1u, 0u, 1u}, "A committed in physical slot 0");
    begin_construction(1u);
    enter_emit_leave(owner_b, gfx_b, 2u);
    enter_emit_leave(owner_c, gfx_b, 2u);
    set_bk_raw_frames(1u);
    menu_submit_current();
    expect_slot(1u, {owner_b, 2u, 1u, 0u, 1u}, "B committed in construction 2");
    expect_slot(2u, {owner_c, 2u, 1u, 0u, 1u}, "C committed in construction 2");
    begin_construction(2u);
    menu_enter(owner_b, gfx_b, 3u, outer_previous);
    menu_leave(outer_previous);
    menu_enter(owner_d, gfx_b, 3u, outer_previous);
    expect_active({1u, 0u, owner_d, gfx_b, 0u, 0u, 0u, 1u}, "new owner D in A's stale physical slot starts fresh");
    expect_slot(0u, {owner_d, 3u, 1u, 1u, 0u}, "D owns physical slot 0");
    expect_word(menu_occurrence(2u, role_primary), 1u, "D box 2 primary");
    expect_identity(gfx_b, component_model, 0x30001000u, "D reuses A's physical identity");
    menu_leave(outer_previous);
    begin_construction(3u);
    menu_enter(owner_d, gfx_b, 4u, outer_previous);
    expect_active({1u, 0u, owner_d, gfx_b, 0u, 0u, 0u, 1u}, "uncommitted D keeps cut 1");
    menu_leave(outer_previous);
    menu_enter(owner_a, gfx_a, 4u, outer_previous);
    expect_active({1u, 2u, owner_a, gfx_a, 0u, 0u, 0u, 1u}, "displaced A is readmitted fresh into C's stale slot");
    expect_slot(2u, {owner_a, 4u, 1u, 1u, 0u}, "A owns physical slot 2");
    expect_word(menu_occurrence(2u, role_primary), 1u, "A box 2 primary in slot 2");
    expect_identity(gfx_a, component_model, 0x30041000u, "A reuses C's physical identity");
    menu_leave(outer_previous);
    expect_slot(1u, {owner_b, 3u, 1u, 0u, 0u}, "B history unaffected");
}

// ---------------------------------------------------------------------------------------------
// 14. Nested emission and submission isolation.

void group_nested_emission_and_submission_isolation() {
    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    expect_word(menu_initialize(owner_c, 1u), 1u, "initialize C");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    const ContextWords outer_a{1u, 0u, owner_a, gfx_a, 0u, 0u, 0u, 1u};
    expect_active(outer_a, "outer A");
    menu_enter(owner_b, gfx_b, 1u, inner_previous);
    expect_context(read_context_at(inner_previous), outer_a, "inner B saves outer A");
    expect_active({1u, 1u, owner_b, gfx_b, 0u, 0u, 0u, 1u}, "inner B");
    menu_emitted();
    expect_slot(1u, {owner_b, 1u, 1u, 1u, 1u}, "inner B emitted");
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 0u}, "outer A not marked by inner emission");
    menu_leave(inner_previous);
    expect_active(outer_a, "leave restores outer A");
    expect_slot(1u, {owner_b, 1u, 1u, 1u, 1u}, "restoration keeps B's emission");
    menu_emitted();
    expect_slot(0u, {owner_a, 1u, 1u, 1u, 1u}, "outer A emitted");
    menu_leave(outer_previous);
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 1u, 1u, 0u, 1u}, "A commits independently");
    expect_slot(1u, {owner_b, 1u, 1u, 0u, 1u}, "B commits independently");
    expect_slot(2u, {owner_c, 1u, 0u, 1u, 0u}, "C without emission stays fresh");

    load_linked_image();
    begin_construction(0u);
    expect_word(menu_initialize(owner_a, 1u), 1u, "initialize A");
    expect_word(menu_initialize(owner_b, 1u), 1u, "initialize B");
    menu_enter(owner_a, gfx_a, 1u, outer_previous);
    expect_active(outer_a, "outer A");
    menu_enter(owner_b, 0u, 1u, inner_previous);
    expect_context(read_context_at(inner_previous), outer_a, "refused inner B saves outer A");
    expect_active(cleared_context, "refused inner B");
    MenuImage before = read_menu();
    menu_emitted();
    expect_menu_unchanged(before, "emitted during a refused inner scope marks no slot");
    menu_leave(inner_previous);
    expect_active(outer_a, "leave after refused inner restores outer A");
    menu_enter(owner_c, gfx_b, 1u, second_inner_previous);
    expect_context(read_context_at(second_inner_previous), outer_a, "admitted inner C saves outer A");
    expect_active({1u, 2u, owner_c, gfx_b, 0u, 0u, 0u, 1u}, "admitted inner C without an emitted call");
    menu_leave(second_inner_previous);
    expect_active(outer_a, "leave after inner C restores outer A");
    expect_slot(2u, {owner_c, 1u, 1u, 1u, 0u}, "inner C drew without emission");
    menu_emitted();
    menu_leave(outer_previous);
    set_bk_raw_frames(0u);
    menu_submit_current();
    expect_slot(0u, {owner_a, 1u, 1u, 0u, 1u}, "only actually emitted A commits");
    expect_slot(1u, {owner_b, 1u, 0u, 1u, 0u}, "refused B stays fresh");
    expect_slot(2u, {owner_c, 1u, 1u, 1u, 0u}, "non-emitting C stays fresh");
}

// ---------------------------------------------------------------------------------------------
// Layout validation and suite driver.

void validate_layout() {
    const uint64_t image_begin = uint64_t(image_origin);
    const uint64_t image_end = uint64_t(image_origin) + uint64_t(image_bytes);
    require(image_bytes > 0u, "MENU_OPERATION_IMAGE_BYTES is nonzero");
    require(image_origin >= ram_base, "MENU_OPERATION_IMAGE_ORIGIN lies in synthetic KSEG0 RAM");
    require(image_end <= ram_end, "the linked image fits the 16 MiB synthetic RAM");
    require(span_inside(menu_state, menu_state_bytes, image_begin, image_end), "MENU_OPERATION_STATE lies inside the linked image");
    require(span_inside(scope_state, scope_state_bytes, image_begin, image_end), "MENU_OPERATION_SCOPE_STATE lies inside the linked image");
    require(span_inside(ui_state, ui_state_bytes, image_begin, image_end), "MENU_OPERATION_UI_STATE lies inside the linked image");
    require(span_inside(bk_state, bk_state_bytes, image_begin, image_end), "MENU_OPERATION_BK_STATE lies inside the linked image");
    require(menu_state % 4u == 0u, "MENU_OPERATION_STATE is word aligned");
    require(scope_state % 4u == 0u, "MENU_OPERATION_SCOPE_STATE is word aligned");
    require(!spans_overlap(menu_state, menu_state_bytes, scope_state, scope_state_bytes), "menu and scope do not overlap");
    require(!spans_overlap(menu_state, menu_state_bytes, ui_state, ui_state_bytes), "menu and UI do not overlap");
    require(!spans_overlap(scope_state, scope_state_bytes, ui_state, ui_state_bytes), "scope and UI do not overlap");
    require(!spans_overlap(menu_state, menu_state_bytes, bk_state, bk_state_bytes), "menu and BK do not overlap");
    require(!spans_overlap(scope_state, scope_state_bytes, bk_state, bk_state_bytes), "scope and BK do not overlap");
    require(!spans_overlap(ui_state, ui_state_bytes, bk_state, bk_state_bytes), "UI and BK do not overlap");
    require(span_inside(bk_frames_address, 4u, uint64_t(bk_state), uint64_t(bk_state) + uint64_t(bk_state_bytes)), "MENU_OPERATION_BK_FRAMES_ADDRESS lies inside BK state");
    require(bk_frames_address % 4u == 0u, "MENU_OPERATION_BK_FRAMES_ADDRESS is word aligned");
    require(stack_bytes > 0u, "MENU_OPERATION_STACK_BYTES is nonzero");
    require(stack_bytes % 8u == 0u, "MENU_OPERATION_STACK_BYTES keeps o32 stack alignment");
    require(stack_bytes < stack_guard_bytes, "MENU_OPERATION_STACK_BYTES leaves canaries below the measured bound");
    require(identity_region_end <= context_region_begin, "identity region lies below the context region");
    require(context_region_end <= stack_region_begin, "context region lies below the stack region");
    require(uint64_t(stack_region_end) <= image_begin, "synthetic stack and canaries lie below the linked image");
    const uint32_t identities[] = {owner_a, owner_b, owner_c, owner_d, owner_e, gfx_a, gfx_b};
    for (uint32_t identity : identities) {
        require(identity >= identity_region_begin && identity < identity_region_end, "identity " + hex(identity) + " lies in the identity region");
    }
    const uint32_t buffers[] = {outer_previous, inner_previous, second_inner_previous, active_copy};
    for (uint32_t buffer : buffers) {
        require(buffer % context_buffer_bytes == 0u, "context buffer " + hex(buffer) + " is 32-byte aligned");
        require(buffer - context_canary_bytes >= context_region_begin, "context buffer " + hex(buffer) + " lower canary lies in the context region");
        require(buffer + context_buffer_bytes + context_canary_bytes <= context_region_end, "context buffer " + hex(buffer) + " upper canary lies in the context region");
    }
    for (uint32_t first : buffers) {
        for (uint32_t second : buffers) {
            if (first == second) {
                continue;
            }
            const uint32_t first_begin = first - context_canary_bytes;
            const uint32_t second_begin = second - context_canary_bytes;
            const uint32_t guarded_bytes = context_buffer_bytes + 2u * context_canary_bytes;
            require(!spans_overlap(first_begin, guarded_bytes, second_begin, guarded_bytes), "context buffers and their canaries are disjoint");
        }
    }
}

struct NamedGroup {
    const char* name;
    void (*run)();
};

const NamedGroup named_groups[] = {
    {"1 linked initializer and scope queries", group_linked_initializer_and_scope_queries},
    {"2 raw frame observation", group_raw_frame_observation},
    {"3 registration is bounded and never evicts", group_registration_bounded_never_evicts},
    {"4 retirement and same-construction reuse", group_retirement_and_same_construction_reuse},
    {"5 free-first and stale draw-time admission", group_free_first_and_stale_admission},
    {"6 two invocations and refusal consumption", group_two_invocations_and_refusal_consumption},
    {"7 saved context on every enter path", group_saved_context_on_every_enter_path},
    {"8 occurrence roles and literal identities", group_occurrence_roles_and_identities},
    {"9 identity refusal and explicit invalidation", group_identity_refusal_and_invalidation},
    {"10 emission is separate from admission and submit", group_emission_separate_from_admission_and_submit},
    {"11 actual submit-current wrapper", group_actual_submit_current},
    {"12 continuity, gaps and repeated submission", group_continuity_gaps_and_repeated_submission},
    {"13 reinitialization and lifetime freshness", group_reinitialization_and_lifetime_freshness},
    {"14 nested emission and submission isolation", group_nested_emission_and_submission_isolation}
};

int run_named_groups(FloatMode mode) {
    float_mode = mode;
    int executed = 0;
    for (const NamedGroup& group : named_groups) {
        current_group = group.name;
        group.run();
        require_group_end_invariants();
        executed = executed + 1;
    }
    current_group = "completed";
    return executed;
}

} // namespace

// recomp.h declares the indirect-call resolver. The closed state profile makes no indirect calls, so any
// lookup is an extraction mismatch. This guard fails fast and never dispatches.
recomp_func_t* get_function(int32_t vram) {
    throw std::runtime_error("unexpected indirect call get_function(" + hex(uint32_t(vram)) + ") from the closed state profile");
}

int main() {
    int fr0_groups = 0;
    int fr1_groups = 0;
    try {
        validate_layout();
        fr0_groups = run_named_groups(FloatMode::fr0);
        fr1_groups = run_named_groups(FloatMode::fr1);
        require(fr0_groups == fr1_groups, "both FR mappings ran the same named groups");
    } catch (const std::exception& error) {
        std::cerr << "baseline_menu_operation_test FAILED [" << float_mode_name(float_mode) << "] group '" << current_group << "': " << error.what() << std::endl;
        return 1;
    }
    std::cout << "baseline_menu_operation_test: " << fr0_groups << " named state groups passed under the FR0 pointer mapping and again under the FR1 pointer mapping (the same scenarios, not new ones)." << std::endl;
    std::cout << "scope: actual state-profile helpers only; not a complete D operation test and not D acceptance." << std::endl;
    return 0;
}
