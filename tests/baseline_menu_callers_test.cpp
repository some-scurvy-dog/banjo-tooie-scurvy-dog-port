// tests/baseline_menu_callers_test.cpp
//
// Option caller/continuity fixture over the actual author12 OPERATION extraction.
// It runs the actual complete gcnewoption_entrypoint_1, including its option_box_draw lowering. The original
// _gczoombox_entrypoint_2 boundary tail-forwards to the actual extracted gczoombox_entrypoint_2. Every test box
// has flags 0, so the actual entry2 takes its original inactive return and no UI/text/model/sprite path runs.
// Original boundaries are deterministic recording doubles. In draw groups 1-4 only the remapper, font get/set and
// Y set effects are active. Every other original throws with its name.
// Lifecycle groups 5/6 run the actual complete gcnewoption_entrypoint_5 (five o32 words, the fifth on the stack)
// and gcnewoption_entrypoint_7. _gldbstring_entrypoint_0/2, _gldialog_entrypoint_0, gcnewoption_entrypoint_40 and
// func_8080103C_gcnewoption are admitted only inside those calls. They are recording doubles with controlled returns.
// They run no original string/dialog/layout/teardown/allocator algorithm and touch no menu state or guest object.
// The groups observe the actual owner registration/retirement at those boundaries.
// Not covered here (followups): automatic token/group->emitted coupling, actual rendering/camera refusal,
// UI history, text/vector/conversion and sprite cases. This is not a UI/render/text/model/RT64/runtime/player result.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "recomp.h"
#include "menu_operation_layout.h"

#include "menu_operation_externals.inc"

namespace candidate {
#include "menu_operation_declarations.inc"
#include "menu_operation.inc"
} // namespace candidate

static_assert(MENU_OPERATION_PROFILE_STATE == 0, "caller fixture consumes the operation profile, not state");
static_assert(MENU_OPERATION_BK_FRAMES_ADDRESS == MENU_OPERATION_BK_STATE + 728, "raw frames are BK+728");

// Host table of original overlay section bases behind the runtime's RELOC_HI16/LO16 (recomp.h). The actual
// extracted bodies use it only for fxdialog_entrypoint_4's original section-717 data relocations. This supports
// linkage of those dormant original-data relocations. The four inactive-box cases do not exercise fxdialog data
// and do not prove overlay relocation behavior. Other entries stay zero. The global keeps the C linkage that
// recomp.h's earlier extern "C" declaration gives it.
static int32_t original_section_bases[(MENU_OPERATION_FXDIALOG_SECTION) + 1] = {};
int32_t* section_addresses = original_section_bases;

namespace {

// ---------------------------------------------------------------------------------------------
// Failure reporting.

[[noreturn]] void fail(const std::string& message) {
    throw std::runtime_error(message);
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        fail(message);
    }
}

std::string hex(uint64_t value) {
    char text[32];
    std::snprintf(text, sizeof(text), "0x%llX", static_cast<unsigned long long>(value));
    return text;
}

void print(const std::string& line) {
    std::puts(line.c_str());
    std::fflush(stdout);
}

// ---------------------------------------------------------------------------------------------
// Layout from the extractor header only.

constexpr uint64_t ram_base = 0x80000000ull;
constexpr uint32_t ram_bytes = 16u * 1024u * 1024u;

constexpr uint32_t image_origin = uint32_t(MENU_OPERATION_IMAGE_ORIGIN);
constexpr uint32_t image_bytes = uint32_t(MENU_OPERATION_IMAGE_BYTES);
constexpr uint32_t stack_bytes = uint32_t(MENU_OPERATION_STACK_BYTES);
constexpr uint32_t menu_state = uint32_t(MENU_OPERATION_STATE);
constexpr uint32_t menu_state_bytes = uint32_t(MENU_OPERATION_STATE_BYTES);
constexpr uint32_t scope_state = uint32_t(MENU_OPERATION_SCOPE_STATE);
constexpr uint32_t scope_state_bytes = uint32_t(MENU_OPERATION_SCOPE_BYTES);
constexpr uint32_t bk_frames = uint32_t(MENU_OPERATION_BK_FRAMES_ADDRESS);

// TooieMenuState view: last_frame, slots of five u32, active context of eight u32.
constexpr uint32_t context_words = 8u;
constexpr uint32_t slot_bytes = 20u;
constexpr uint32_t menu_slots = 3u;  // menu_state.h TOOIE_MENU_SLOTS
constexpr uint32_t menu_view_bytes = 4u + menu_slots * slot_bytes + context_words * 4u;
static_assert(menu_view_bytes <= menu_state_bytes, "the measured menu state covers the 96-byte view");
static_assert(scope_state_bytes >= 16u, "the measured menu scope covers its four u32 words");
constexpr uint32_t active_context = menu_state + 4u + menu_slots * slot_bytes;
const char* const context_field_names[context_words] = {"valid", "slot", "owner", "gfx", "invocation", "box",
    "role", "cut"};

// Nested no-draw child: 16-byte homes given by the clone, then the child's entry1-rooted depth over its RAW calls
// (before the three forwarding substitutions). The three forwarded originals throw while in_child, so the 76
// externals are its terminals. The outer depth is the SP observed in run_nested_child, before the clone.
constexpr uint32_t argument_home_bytes = 16u;
constexpr uint32_t child_stack_bytes = uint32_t(MENU_OPERATION_ENTRY1_UNFORWARDED_STACK_BYTES);

// Object views (patches/menu_patches.c TooieOption 0x260, TooieZoombox 0x1F8).
constexpr uint32_t option_bytes = 0x260u;
constexpr uint32_t option_state = 0x000u;
constexpr uint32_t option_count = 0x002u;
constexpr uint32_t option_spacing = 0x014u;
constexpr uint32_t option_extra = 0x020u;
constexpr uint32_t option_wrap_font = 0x034u;
constexpr uint32_t option_items = 0x03Cu;
constexpr uint32_t option_item_y = 0x080u;
constexpr uint32_t option_base_y = 0x256u;
constexpr uint32_t box_bytes = 0x1F8u;
constexpr uint32_t box_y = 0x1B0u;
constexpr uint32_t box_font = 0x1BCu;
constexpr uint32_t box_flags = 0x1E4u;

// Component arguments of tooie_menu_identity (model, sprite; sprite ID is model ID + 0x100).
constexpr uint32_t component_model = 0u;
constexpr uint32_t component_sprite = 1u;

constexpr uint32_t scope_seed[4] = {0x5C0BE001u, 0x5C0BE002u, 0x5C0BE003u, 0x5C0BE004u};
constexpr uint8_t object_canary = 0xC3u;
constexpr uint8_t stack_canary = 0xE7u;
constexpr uint32_t top_return_address = 0x80000180u;
constexpr uint32_t identity_return_address = 0x80000190u;
constexpr uint32_t nested_return_address = 0x800001A0u;

// ---------------------------------------------------------------------------------------------
// Guest memory through the established big-endian recomp mapping.

std::vector<uint8_t> ram;
uint8_t* rdram_ptr = nullptr;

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

uint16_t half(uint32_t address) {
    uint8_t* rdram = rdram_ptr;
    return uint16_t(MEM_H(0, guest_register(address)));
}

void put_half(uint32_t address, uint16_t value) {
    uint8_t* rdram = rdram_ptr;
    MEM_H(0, guest_register(address)) = int16_t(value);
}

uint8_t byte(uint32_t address) {
    uint8_t* rdram = rdram_ptr;
    return uint8_t(MEM_BU(0, guest_register(address)));
}

void put_byte(uint32_t address, uint8_t value) {
    uint8_t* rdram = rdram_ptr;
    MEM_B(0, guest_register(address)) = int8_t(value);
}

void put_float(uint32_t address, float value) {
    uint32_t bits = 0u;
    std::memcpy(&bits, &value, sizeof(bits));
    put(address, bits);
}

std::vector<uint8_t> bytes_at(uint32_t address, uint32_t count) {
    std::vector<uint8_t> bytes;
    bytes.reserve(count);
    for (uint32_t offset = 0u; offset < count; ++offset) {
        bytes.push_back(byte(address + offset));
    }
    return bytes;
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

std::array<uint32_t, context_words> active_words() {
    std::array<uint32_t, context_words> words{};
    for (uint32_t index = 0u; index < context_words; ++index) {
        words[index] = word(active_context + index * 4u);
    }
    return words;
}

std::array<uint32_t, 4> scope_words() {
    std::array<uint32_t, 4> words{};
    for (uint32_t index = 0u; index < 4u; ++index) {
        words[index] = word(scope_state + index * 4u);
    }
    return words;
}

// ---------------------------------------------------------------------------------------------
// Synthetic regions: disjoint from every macro-bound region and from each other, inside 16MiB.

struct Region {
    const char* name;
    uint32_t begin;
    uint32_t bytes;
};

constexpr uint32_t object_bytes = 0x2000u;
constexpr uint32_t scratch_bytes = 0x100u;
constexpr uint32_t identity_stack_bytes = 0x1000u;
constexpr uint32_t stack_region_bytes = 0x8000u;
constexpr uint32_t synthetic_bytes = 0x10000u;

uint32_t protected_begin = 0u;
uint32_t protected_end = 0u;
uint32_t object_begin = 0u;
uint32_t scratch_begin = 0u;
uint32_t identity_stack_begin = 0u;
uint32_t identity_stack_end = 0u;
uint32_t identity_stack_top = 0u;
uint32_t stack_region_begin = 0u;
uint32_t stack_region_end = 0u;
uint32_t stack_top = 0u;

uint32_t option_address(uint32_t index) {
    return object_begin + 0x0100u + index * 0x0300u;
}

uint32_t box_address(uint32_t index) {
    return object_begin + 0x0800u + index * 0x0200u;
}

uint32_t gfx_address(uint32_t index) {
    return object_begin + 0x1000u + index * 0x0100u;
}

const std::vector<uint8_t>& linked_image() {
    static const std::vector<uint8_t> image = [] {
        std::ifstream input(MENU_OPERATION_IMAGE_PATH, std::ios::binary);
        require(bool(input), std::string("cannot open the pinned image ") + MENU_OPERATION_IMAGE_PATH);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        require(bytes.size() == image_bytes, "menu_operation.bin size " + std::to_string(bytes.size()) +
            " differs from MENU_OPERATION_IMAGE_BYTES " + std::to_string(image_bytes));
        return bytes;
    }();
    return image;
}

void init_layout() {
    const Region linked[] = {
        {"linked image", image_origin, image_bytes},
        {"menu", menu_state, menu_state_bytes},
        {"scope", scope_state, scope_state_bytes},
        {"ui", uint32_t(MENU_OPERATION_UI_STATE), uint32_t(MENU_OPERATION_UI_STATE_BYTES)},
        {"bk", uint32_t(MENU_OPERATION_BK_STATE), uint32_t(MENU_OPERATION_BK_STATE_BYTES)},
        {"text", uint32_t(MENU_OPERATION_TEXT_STATE), uint32_t(MENU_OPERATION_TEXT_STATE_BYTES)},
        {"float", uint32_t(MENU_OPERATION_FLOAT), uint32_t(MENU_OPERATION_FLOAT_BYTES)},
        {"camera", uint32_t(MENU_OPERATION_CAMERA_STATE), uint32_t(MENU_OPERATION_CAMERA_STATE_BYTES)},
        {"bridge", uint32_t(MENU_OPERATION_BRIDGE_STATE), uint32_t(MENU_OPERATION_BRIDGE_STATE_BYTES)},
    };
    uint64_t begin = ~uint64_t(0);
    uint64_t end = 0u;
    for (const Region& region : linked) {
        require(region.bytes != 0u, std::string(region.name) + " region is empty");
        const uint64_t region_end = uint64_t(region.begin) + uint64_t(region.bytes);
        begin = region.begin < begin ? region.begin : begin;
        end = region_end > end ? region_end : end;
    }
    require(begin >= ram_base && end <= ram_base + ram_bytes, "macro-bound regions are outside synthetic 16MiB RDRAM");
    require(span_inside(menu_state, menu_state_bytes, image_origin, uint64_t(image_origin) + image_bytes) &&
        span_inside(scope_state, scope_state_bytes, image_origin, uint64_t(image_origin) + image_bytes),
        "menu and scope initializers must come from the linked image");
    require(inside(bk_frames, uint32_t(MENU_OPERATION_BK_STATE), uint32_t(MENU_OPERATION_BK_STATE_BYTES) - 3u),
        "BK raw frames word is outside BK state");
    require(inside(uint32_t(MENU_OPERATION_CAMERA_MAIN), uint32_t(begin), uint32_t(end - begin)) &&
        inside(uint32_t(MENU_OPERATION_CAMERA_REDIRECTED), uint32_t(begin), uint32_t(end - begin)),
        "camera buffers are outside the protected linked range");
    protected_begin = uint32_t(begin);
    protected_end = uint32_t(end);

    const uint64_t synthetic = ((end + 0xFFFFull) & ~uint64_t(0xFFFFull)) + 0x10000ull;
    require(synthetic + synthetic_bytes <= ram_base + ram_bytes, "no room for synthetic regions inside 16MiB");
    object_begin = uint32_t(synthetic);
    scratch_begin = object_begin + 0x3000u;
    identity_stack_begin = object_begin + 0x4000u;
    identity_stack_end = identity_stack_begin + identity_stack_bytes;
    identity_stack_top = identity_stack_begin + 0x0800u;
    stack_region_begin = object_begin + 0x8000u;
    stack_region_end = stack_region_begin + stack_region_bytes;
    stack_top = stack_region_end - 0x1000u;

    const Region synthetic_regions[] = {
        {"objects", object_begin, object_bytes},
        {"context scratch", scratch_begin, scratch_bytes},
        {"identity stack", identity_stack_begin, identity_stack_bytes},
        {"stack", stack_region_begin, stack_region_bytes},
    };
    for (const Region& region : synthetic_regions) {
        require(!spans_overlap(region.begin, region.bytes, protected_begin, protected_end - protected_begin),
            std::string(region.name) + " overlaps the macro-bound linked range");
        for (const Region& other : synthetic_regions) {
            require(&region == &other || !spans_overlap(region.begin, region.bytes, other.begin, other.bytes),
                std::string(region.name) + " overlaps " + other.name);
        }
    }
    require(option_address(1u) + option_bytes <= box_address(0u) && box_address(3u) + box_bytes <= gfx_address(0u) &&
        gfx_address(2u) <= object_begin + object_bytes, "object views overlap");
    require(stack_top % 16u == 0u, "stack top is not 16-byte aligned");
    require(stack_top - stack_bytes >= stack_region_begin && stack_top + argument_home_bytes < stack_region_end,
        "stack region cannot hold MENU_OPERATION_STACK_BYTES plus homes and canaries");
    require(identity_stack_top - stack_bytes >= identity_stack_begin &&
        identity_stack_top + argument_home_bytes < identity_stack_end, "identity stack region too small");
    // Original section-717 (fxdialog) RAM base. This is not MENU_OPERATION_IMAGE_ORIGIN. It is set before any candidate call.
    section_addresses[MENU_OPERATION_FXDIALOG_SECTION] = int32_t(0x80800000u);
    (void)linked_image();
}

// Fresh synthetic RAM holding the actual linked image. Menu and scope initializers come only from it.
void load_linked_image() {
    ram.assign(ram_bytes, 0u);
    rdram_ptr = ram.data();
    const std::vector<uint8_t>& image = linked_image();
    for (uint32_t index = 0u; index < image_bytes; ++index) {
        put_byte(image_origin + index, image[index]);
    }
    // Typed first use: the menu view words and the four scope words start at zero; later bytes are the linked image's.
    for (uint32_t offset = 0u; offset < menu_view_bytes; offset += 4u) {
        require(word(menu_state + offset) == 0u, "linked menu view word is not zero at " + hex(menu_state + offset));
    }
    for (uint32_t offset = 0u; offset < 16u; offset += 4u) {
        require(word(scope_state + offset) == 0u, "linked menu scope word is not zero at " + hex(scope_state + offset));
    }
}

// ---------------------------------------------------------------------------------------------
// Case record: deterministic original-boundary observations only.

struct CallRecord {
    std::string name;
    uint32_t a0;
    uint32_t a1;
};

struct BoxObservation {
    uint32_t box = 0u;
    uint32_t gfx = 0u;
    std::array<uint32_t, context_words> active{};
    std::array<uint32_t, 4> scope{};
    int16_t y = 0;
    int16_t font = 0;
    uint32_t model = 0u;
    uint32_t sprite = 0u;
};

// Lifecycle observations hold the actual menu state words (last_frame, slots, active context) at a boundary.
constexpr uint32_t menu_state_words = menu_view_bytes / 4u;
constexpr uint32_t slot_words = slot_bytes / 4u;
constexpr uint32_t active_word_index = (active_context - menu_state) / 4u;
static_assert(menu_view_bytes % 4u == 0u && slot_bytes % 4u == 0u, "menu state view is whole words");
static_assert(slot_words == 5u, "menu slot view is five u32 words");
using MenuWords = std::array<uint32_t, menu_state_words>;

MenuWords menu_snapshot() {
    MenuWords words{};
    for (uint32_t index = 0u; index < menu_state_words; ++index) {
        words[index] = word(menu_state + index * 4u);
    }
    return words;
}

// Off by default (fresh_case resets the fixture), so the five lifecycle doubles throw by name in every draw case.
enum class LifecyclePhase { off, init_services, free_services };

struct LifecycleObservation {
    std::string name;
    std::vector<uint32_t> arguments;
    uint32_t sp = 0u;
    MenuWords menu{};
    std::array<uint32_t, 4> scope{};
};

struct Fixture {
    std::string name;
    bool calls_allowed = false;
    bool in_child = false;
    uint32_t option = 0u;
    std::vector<uint32_t> map;
    std::vector<uint32_t> boxes;
    std::vector<CallRecord> calls;
    std::vector<BoxObservation> observations;
    bool nest_pending = false;
    bool nest_done = false;
    uint32_t child_option = 0u;
    uint32_t child_gfx = 0u;
    LifecyclePhase lifecycle = LifecyclePhase::off;
    uint32_t strings_handle = 0u;
    uint32_t dialog_value = 0u;
    std::vector<LifecycleObservation> lifecycle_calls;
};

Fixture fixture;

const char* const remap_name = "func_80800000_gcnewoption";
const char* const box_draw_name = "_gczoombox_entrypoint_2";
const char* const font_get_name = "_gczoombox_entrypoint_29";
const char* const font_set_name = "_gczoombox_entrypoint_28";
const char* const y_set_name = "_gczoombox_entrypoint_38";

[[noreturn]] void unexpected_original(uint8_t* rdram, const char* name) {
    if (rdram != ram.data()) {
        fail(std::string(name) + ": called with a foreign rdram");
    }
    fail(std::string("unexpected original call ") + name + " in " + fixture.name);
}

void admit_original(uint8_t* rdram, const char* name) {
    if (!fixture.calls_allowed || fixture.in_child) {
        unexpected_original(rdram, name);
    }
    require(rdram == ram.data(), std::string(name) + ": called with a foreign rdram");
}

void note(const char* name, uint32_t a0, uint32_t a1) {
    fixture.calls.push_back(CallRecord{name, a0, a1});
}

void require_known_box(uint32_t box, const char* name) {
    for (uint32_t known : fixture.boxes) {
        if (known == box) {
            return;
        }
    }
    fail(std::string(name) + ": box " + hex(box) + " is not one of the case's boxes");
}

uint32_t arg(const recomp_context* c, int index) {
    switch (index) {
    case 0: return uint32_t(c->r4);
    case 1: return uint32_t(c->r5);
    case 2: return uint32_t(c->r6);
    default: return uint32_t(c->r7);
    }
}

void clobber(recomp_context* c) {
    gpr* scratch[] = {&c->r1, &c->r2, &c->r3, &c->r4, &c->r5, &c->r6, &c->r7, &c->r8, &c->r9, &c->r10,
                      &c->r11, &c->r12, &c->r13, &c->r14, &c->r15, &c->r24, &c->r25};
    uint32_t n = 0;
    for (gpr* r : scratch) *r = guest_register(0xC1A0B000u + n++);
    decltype(&c->f0) floats[] = {&c->f0, &c->f1, &c->f2, &c->f3, &c->f4, &c->f5, &c->f6, &c->f7, &c->f8, &c->f9,
                                 &c->f10, &c->f11, &c->f12, &c->f13, &c->f14, &c->f15, &c->f16, &c->f17, &c->f18, &c->f19};
    for (auto* f : floats) f->u64 = 0x7FF4C1A000000000ull + n++;
    c->hi = guest_register(0xC1A0B0FEu);
    c->lo = guest_register(0xC1A0B0FFu);
}

void give(recomp_context* c, uint32_t v) {
    c->r2 = guest_register(v);
}

// ---------------------------------------------------------------------------------------------
// ABI: float mode, callee-saved state, stack canaries.

enum class FloatMode { fr0, fr1 };
FloatMode float_mode = FloatMode::fr0;
constexpr uint32_t status_fr0 = 0x20000000u;
constexpr uint32_t status_fr1 = 0x24000000u;

using saved_gpr = gpr recomp_context::*;
using saved_fpr = decltype(recomp_context::f20) recomp_context::*;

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

void seed_callee_saved(recomp_context& context) {
    for (size_t index = 0u; index < callee_saved_gpr_count; ++index) {
        context.*callee_saved_gprs[index] = guest_register(0x5EED0010u + uint32_t(index) * 0x101u);
    }
    for (size_t index = 0u; index < callee_saved_fpr_count; ++index) {
        (context.*callee_saved_fprs[index]).u64 = 0x5EEDF00D00000000ull + uint64_t(index) * 0x10001ull;
    }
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

void arm_canaries(uint32_t begin, uint32_t end) {
    for (uint32_t address = begin; address < end; ++address) {
        put_byte(address, stack_canary);
    }
}

void require_canaries(uint32_t begin, uint32_t end, uint32_t top, const std::string& call) {
    for (uint32_t address = begin; address < top - stack_bytes; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) + " below the extractor's MENU_OPERATION_STACK_BYTES bound");
    }
    for (uint32_t address = top + argument_home_bytes; address < end; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) + " above the caller argument homes");
    }
}

using GuestFunction = void (*)(uint8_t*, recomp_context*);

// Top-level guest call: SP at the macro-bounded stack top with 16-byte argument homes above it.
uint32_t call_guest(GuestFunction function, const std::string& name, const std::vector<uint32_t>& arguments) {
    const saved_gpr argument_registers[4] = {&recomp_context::r4, &recomp_context::r5, &recomp_context::r6,
        &recomp_context::r7};
    require(arguments.size() <= 4u, name + ": more than four register arguments");
    recomp_context context{};
    configure_float_mode(context);
    seed_callee_saved(context);
    for (size_t index = 0u; index < arguments.size(); ++index) {
        context.*argument_registers[index] = guest_register(arguments[index]);
    }
    context.r29 = guest_register(stack_top);
    context.r31 = guest_register(top_return_address);
    arm_canaries(stack_region_begin, stack_region_end);
    const recomp_context before = context;
    function(ram.data(), &context);
    require_callee_state_preserved(context, before, name);
    require_canaries(stack_region_begin, stack_region_end, stack_top, name);
    return uint32_t(context.r2);
}

// Actual tooie_menu_identity through a fresh, correctly mapped context on its own stack region.
uint32_t query_identity(uint32_t gfx, uint32_t component, const std::string& what) {
    recomp_context query{};
    configure_float_mode(query);
    seed_callee_saved(query);
    query.r4 = guest_register(gfx);
    query.r5 = guest_register(component);
    query.r29 = guest_register(identity_stack_top);
    query.r31 = guest_register(identity_return_address);
    arm_canaries(identity_stack_begin, identity_stack_end);
    const recomp_context before = query;
    candidate::tooie_menu_identity(ram.data(), &query);
    require_callee_state_preserved(query, before, what + " tooie_menu_identity");
    require_canaries(identity_stack_begin, identity_stack_end, identity_stack_top, what + " tooie_menu_identity");
    return uint32_t(query.r2);
}

// ---------------------------------------------------------------------------------------------
// Observation at the original _gczoombox_entrypoint_2 boundary, and the nested actual child caller.

void observe_occurrence(uint32_t box, uint32_t gfx) {
    BoxObservation observation;
    observation.box = box;
    observation.gfx = gfx;
    observation.active = active_words();
    observation.scope = scope_words();
    if (box != 0u) {
        observation.y = int16_t(half(box + box_y));
        observation.font = int16_t(half(box + box_font));
    }
    const std::string what = fixture.name + " occurrence " + std::to_string(fixture.observations.size());
    observation.model = query_identity(gfx, component_model, what);
    observation.sprite = query_identity(gfx, component_sprite, what);
    fixture.observations.push_back(observation);
}

void run_nested_child(uint8_t* rdram, const recomp_context* outer, uint32_t gfx) {
    const std::string what = fixture.name + " nested child entry1";
    const std::array<uint32_t, context_words> active_before = active_words();
    const std::array<uint32_t, 4> scope_before = scope_words();
    const uint32_t model_before = query_identity(gfx, component_model, what + " pre");
    const size_t calls_before = fixture.calls.size();
    const uint32_t outer_sp = uint32_t(outer->r29);
    const uint32_t lower_protected = stack_top - stack_bytes;  // the bound require_canaries enforces, not protected_begin
    require(outer_sp % 8u == 0u && outer_sp >= stack_region_begin && outer_sp <= stack_top,
        what + ": observed outer SP " + hex(outer_sp) + " is misaligned or outside the caller stack region");
    require(uint64_t(outer_sp) >= uint64_t(lower_protected) + argument_home_bytes + uint64_t(child_stack_bytes),
        what + ": observed outer SP " + hex(outer_sp) + " leaves less than 16 + " +
        std::to_string(child_stack_bytes) + " bytes above the protected bound " + hex(lower_protected));

    recomp_context child = *outer;
    configure_float_mode(child);
    require(child.f_odd != outer->f_odd, what + ": clone odd-FPR pointer still targets the caller");
    child.r4 = guest_register(fixture.child_option);
    child.r5 = guest_register(fixture.child_gfx);
    child.r29 = guest_register(outer_sp - argument_home_bytes);
    child.r31 = guest_register(nested_return_address);
    const recomp_context child_before = child;

    fixture.in_child = true;
    candidate::gcnewoption_entrypoint_1(rdram, &child);
    fixture.in_child = false;

    require_callee_state_preserved(child, child_before, what);
    require(fixture.calls.size() == calls_before, what + ": the no-draw child made an original call");
    const std::array<uint32_t, context_words> active_after = active_words();
    for (uint32_t index = 0u; index < context_words; ++index) {
        require(active_after[index] == active_before[index], what + ": outer active." + context_field_names[index] +
            " is " + hex(active_after[index]) + " after the child, expected " + hex(active_before[index]));
    }
    const std::array<uint32_t, 4> scope_after = scope_words();
    for (uint32_t index = 0u; index < 4u; ++index) {
        require(scope_after[index] == scope_before[index], what + ": outer scope word " + std::to_string(index) +
            " is " + hex(scope_after[index]) + " after the child, expected " + hex(scope_before[index]));
    }
    require(query_identity(gfx, component_model, what + " post") == model_before,
        what + ": outer actual identity changed across the child");
    fixture.nest_done = true;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Original boundaries. Arguments are captured before the clobber; controlled r2 is returned afterward.

extern "C" void func_80800000_gcnewoption(uint8_t* rdram, recomp_context* ctx) {
    admit_original(rdram, remap_name);
    const uint32_t option = arg(ctx, 0);
    const uint32_t physical = arg(ctx, 1);
    note(remap_name, option, physical);
    require(option == fixture.option, std::string(remap_name) + ": option " + hex(option) + ", expected " + hex(fixture.option));
    require(physical < fixture.map.size(), std::string(remap_name) + ": physical index " + hex(physical) + " out of the case map");
    const uint32_t mapped = fixture.map[physical];
    clobber(ctx);
    give(ctx, mapped);
}

extern "C" void _gczoombox_entrypoint_29(uint8_t* rdram, recomp_context* ctx) {
    admit_original(rdram, font_get_name);
    const uint32_t box = arg(ctx, 0);
    note(font_get_name, box, 0u);
    require_known_box(box, font_get_name);
    const int16_t font = int16_t(half(box + box_font));
    clobber(ctx);
    give(ctx, uint32_t(int32_t(font)));
}

extern "C" void _gczoombox_entrypoint_28(uint8_t* rdram, recomp_context* ctx) {
    admit_original(rdram, font_set_name);
    const uint32_t box = arg(ctx, 0);
    const uint32_t value = arg(ctx, 1);
    note(font_set_name, box, value);
    require_known_box(box, font_set_name);
    put_half(box + box_font, uint16_t(value));
    clobber(ctx);
}

extern "C" void _gczoombox_entrypoint_38(uint8_t* rdram, recomp_context* ctx) {
    admit_original(rdram, y_set_name);
    const uint32_t box = arg(ctx, 0);
    const uint32_t y = arg(ctx, 1);
    note(y_set_name, box, y);
    require_known_box(box, y_set_name);
    put_half(box + box_y, uint16_t(y));
    clobber(ctx);
}

// The only activated forwarder: observe, optionally run the one-shot nested actual caller, then tail-forward
// the untouched original context to the actual extracted gczoombox_entrypoint_2.
extern "C" void _gczoombox_entrypoint_2(uint8_t* rdram, recomp_context* ctx) {
    admit_original(rdram, box_draw_name);
    const uint32_t box = uint32_t(ctx->r4);
    const uint32_t gfx = uint32_t(ctx->r5);
    note(box_draw_name, box, gfx);
    if (box != 0u) {
        require_known_box(box, box_draw_name);
        require(word(box + box_flags) == 0u, std::string(box_draw_name) + ": box " + hex(box) + " is not inactive");
    }
    observe_occurrence(box, gfx);
    if (fixture.nest_pending) {
        fixture.nest_pending = false;
        run_nested_child(rdram, ctx, gfx);
    }
    require(uint32_t(ctx->r4) == box && uint32_t(ctx->r5) == gfx, std::string(box_draw_name) + ": arguments changed before forwarding");
    candidate::gczoombox_entrypoint_2(rdram, ctx);
}

// Unsupported in every caller case here: the guard throws before the actual forwarding.
extern "C" void _fxdialog_entrypoint_3(uint8_t* rdram, recomp_context* ctx) {
    unexpected_original(rdram, "_fxdialog_entrypoint_3");
    candidate::fxdialog_entrypoint_3(rdram, ctx);
}

extern "C" void _fxdialog_entrypoint_4(uint8_t* rdram, recomp_context* ctx) {
    unexpected_original(rdram, "_fxdialog_entrypoint_4");
    candidate::fxdialog_entrypoint_4(rdram, ctx);
}

namespace {

// Lifecycle original boundaries. Each is admitted only in its own lifecycle phase. The phase is off in every draw
// case, where the double throws by name as before. Arguments, the current service SP and the actual menu/scope
// words are captured before the clobber. Only the controlled return word is applied afterward. No double touches
// menu state, guest objects, frames or identities.
const char* const string_init_name = "_gldbstring_entrypoint_0";
const char* const dialog_name = "_gldialog_entrypoint_0";
const char* const layout_name = "gcnewoption_entrypoint_40";
const char* const teardown_name = "func_8080103C_gcnewoption";
const char* const string_release_name = "_gldbstring_entrypoint_2";

void admit_lifecycle(uint8_t* rdram, const char* name, LifecyclePhase phase) {
    if (fixture.lifecycle != phase || fixture.in_child) {
        unexpected_original(rdram, name);
    }
    require(rdram == ram.data(), std::string(name) + ": called with a foreign rdram");
}

void note_lifecycle(const char* name, uint32_t sp, const std::vector<uint32_t>& arguments) {
    LifecycleObservation observation;
    observation.name = name;
    observation.arguments = arguments;
    observation.sp = sp;
    observation.menu = menu_snapshot();
    observation.scope = scope_words();
    fixture.lifecycle_calls.push_back(observation);
}

} // namespace

extern "C" void _gldbstring_entrypoint_0(uint8_t* rdram, recomp_context* ctx) {
    admit_lifecycle(rdram, string_init_name, LifecyclePhase::init_services);
    note_lifecycle(string_init_name, uint32_t(ctx->r29), {arg(ctx, 0), arg(ctx, 1)});
    clobber(ctx);
    give(ctx, fixture.strings_handle);
}

extern "C" void _gldialog_entrypoint_0(uint8_t* rdram, recomp_context* ctx) {
    admit_lifecycle(rdram, dialog_name, LifecyclePhase::init_services);
    note_lifecycle(dialog_name, uint32_t(ctx->r29), {});
    clobber(ctx);
    give(ctx, fixture.dialog_value);
}

// (u8 *option, s32, s32, s32, f32, f32). The first argument is a pointer, so both floats are the o32 stack words at
// this service's own SP+0x10/+0x14, not f12/f14. Observe only; the private original layout is not emulated.
extern "C" void gcnewoption_entrypoint_40(uint8_t* rdram, recomp_context* ctx) {
    admit_lifecycle(rdram, layout_name, LifecyclePhase::init_services);
    const uint32_t sp = uint32_t(ctx->r29);
    require(sp % 8u == 0u && sp >= stack_top - stack_bytes && uint64_t(sp) + 0x18u <= uint64_t(stack_top),
        std::string(layout_name) + ": service SP " + hex(sp) + " is not inside the lifecycle caller's own frame");
    note_lifecycle(layout_name, sp,
        {arg(ctx, 0), arg(ctx, 1), arg(ctx, 2), arg(ctx, 3), word(sp + 0x10u), word(sp + 0x14u)});
    clobber(ctx);
}

extern "C" void func_8080103C_gcnewoption(uint8_t* rdram, recomp_context* ctx) {
    admit_lifecycle(rdram, teardown_name, LifecyclePhase::free_services);
    note_lifecycle(teardown_name, uint32_t(ctx->r29), {arg(ctx, 0)});
    clobber(ctx);
}

extern "C" void _gldbstring_entrypoint_2(uint8_t* rdram, recomp_context* ctx) {
    admit_lifecycle(rdram, string_release_name, LifecyclePhase::free_services);
    note_lifecycle(string_release_name, uint32_t(ctx->r29), {arg(ctx, 0)});
    clobber(ctx);
}

// Every other original operation of the exact 76-name roster fails with its name.
#define MENU_CALLER_FAILING_ORIGINALS(X) \
    X(_fxdialog_entrypoint_0) X(_fxdialog_entrypoint_1) X(_fxdialog_entrypoint_2) \
    X(_glintrosyncDll_entrypoint_5) X(func_800191F8) X(func_80019CD4) X(func_800A8184) X(func_800A819C) \
    X(func_800A89F8) X(func_800A8AF0) X(func_800AF5FC) X(func_800B5C10) X(func_800B5FE4) X(func_800B60C0) \
    X(func_800B7174) X(func_800B71F4) X(func_800B7A98) X(func_800B7ADC) X(func_800B7B2C) X(func_800B7B38) \
    X(func_800B7B8C) X(func_800D35BC) X(func_800D3724) X(func_800D674C) X(func_800D8FF8) X(func_800DA298) \
    X(func_800DC178) X(func_800DE498) X(func_800DF410) X(func_800DF41C) X(func_800DF440) X(func_800DF830) \
    X(func_800DFFA0) X(func_800E1DF4) X(func_800E2180) X(func_800E22F0) X(func_800E2554) X(func_800E257C) \
    X(func_800E2DF0) X(func_800E42F0) X(func_800E4640) X(func_800E7188) X(func_800E7694) X(func_800E76A4) \
    X(func_800E7778) X(func_800E7828) X(func_800E7988) X(func_800E79E8) X(func_800E7A4C) X(func_800EFA4C) \
    X(func_800EFD24) X(func_801040D0) X(func_80800E44_gczoombox) \
    X(func_8080156C_gczoombox) X(mlMtxApply) X(mlMtxRotRoll) X(mlMtxScale_xyz) \
    X(vector_begin) X(vector_clear) X(vector_end) X(vector_free) X(vector_new) X(vector_push_back) X(vector_size)

#define MENU_CALLER_DEFINE_FAILING(name) \
    extern "C" void name(uint8_t* rdram, recomp_context* ctx) { (void)ctx; unexpected_original(rdram, #name); }
MENU_CALLER_FAILING_ORIGINALS(MENU_CALLER_DEFINE_FAILING)
#undef MENU_CALLER_DEFINE_FAILING

#define MENU_CALLER_COUNT_ORIGINAL(name) +1
constexpr int failing_original_count = 0 MENU_CALLER_FAILING_ORIGINALS(MENU_CALLER_COUNT_ORIGINAL);
#undef MENU_CALLER_COUNT_ORIGINAL
// 64 failing + remapper + entry28/29/38 + three forwarders (7) + five lifecycle doubles = the exact 76 roster.
constexpr int lifecycle_double_count = 5;
static_assert(failing_original_count == 64, "64 failing original names");
static_assert(failing_original_count + 7 + lifecycle_double_count == 76, "exact external roster is 76 names");

// No dynamic guest registry or dispatch.
extern "C" recomp_func_t* get_function(int32_t vram) {
    throw std::runtime_error("get_function(" + hex(uint32_t(vram)) + ") called: no dynamic guest dispatch in this fixture");
}

namespace {

// ---------------------------------------------------------------------------------------------
// Case setup and checked calls.

struct OptionSeed {
    int16_t state;
    int16_t count;
    float spacing;
    int16_t base_y;
    int16_t wrap_font;
    std::vector<uint32_t> items;
    std::vector<float> item_y;
    uint32_t extra;
};

void seed_option(uint32_t option, const OptionSeed& seed) {
    for (uint32_t offset = 0u; offset < option_bytes; ++offset) {
        put_byte(option + offset, uint8_t(0xA0u ^ (offset & 0x5Fu)));
    }
    put_half(option + option_state, uint16_t(seed.state));
    put_half(option + option_count, uint16_t(seed.count));
    put_float(option + option_spacing, seed.spacing);
    put(option + option_extra, seed.extra);
    put_half(option + option_wrap_font, uint16_t(seed.wrap_font));
    for (uint32_t index = 0u; index < 5u; ++index) {
        put(option + option_items + index * 4u, index < seed.items.size() ? seed.items[index] : 0u);
        put_float(option + option_item_y + index * 4u, index < seed.item_y.size() ? seed.item_y[index] : 0.0f);
    }
    put_half(option + option_base_y, uint16_t(seed.base_y));
}

// flags 0: the actual entry2 takes its original inactive-box return.
void seed_box(uint32_t box, int16_t y, int16_t font) {
    for (uint32_t offset = 0u; offset < box_bytes; ++offset) {
        put_byte(box + offset, uint8_t(0x30u + offset % 0x4Bu));
    }
    put(box + box_flags, 0u);
    put_half(box + box_y, uint16_t(y));
    put_half(box + box_font, uint16_t(font));
}

void fresh_case(const std::string& name) {
    fixture = Fixture{};
    fixture.name = name;
    load_linked_image();
    for (uint32_t address = object_begin; address < object_begin + object_bytes; ++address) {
        put_byte(address, object_canary);
    }
    for (uint32_t index = 0u; index < 4u; ++index) {
        put(scope_state + index * 4u, scope_seed[index]);
    }
    put(bk_frames, 0u);
}

void require_same_bytes(uint32_t begin, const std::vector<uint8_t>& before, uint32_t skip_begin, uint32_t skip_bytes,
    const std::string& what) {
    for (uint32_t offset = 0u; offset < uint32_t(before.size()); ++offset) {
        const uint32_t address = begin + offset;
        if (skip_bytes != 0u && inside(address, skip_begin, skip_bytes)) {
            continue;
        }
        const uint8_t actual = byte(address);
        require(actual == before[offset], what + ": byte " + hex(address) + " changed from " + hex(before[offset]) +
            " to " + hex(actual));
    }
}

// Guest call with memory checks: the linked range (except menu96) and every object byte must be unchanged,
// the scope words restored, and, for caller/submit calls, the active context restored.
uint32_t checked_call(GuestFunction function, const std::string& name, const std::vector<uint32_t>& arguments,
    bool restores_active) {
    const std::vector<uint8_t> linked_before = bytes_at(protected_begin, protected_end - protected_begin);
    const std::vector<uint8_t> objects_before = bytes_at(object_begin, object_bytes);
    const std::array<uint32_t, context_words> active_before = active_words();
    const std::array<uint32_t, 4> scope_before = scope_words();
    const uint32_t result = call_guest(function, name, arguments);
    require_same_bytes(protected_begin, linked_before, menu_state, menu_view_bytes, name + " linked range");
    require_same_bytes(object_begin, objects_before, 0u, 0u, name + " option/box/gfx objects");
    const std::array<uint32_t, 4> scope_after = scope_words();
    for (uint32_t index = 0u; index < 4u; ++index) {
        require(scope_after[index] == scope_before[index], name + ": scope word " + std::to_string(index) + " is " +
            hex(scope_after[index]) + ", expected " + hex(scope_before[index]));
    }
    if (restores_active) {
        const std::array<uint32_t, context_words> active_after = active_words();
        for (uint32_t index = 0u; index < context_words; ++index) {
            require(active_after[index] == active_before[index], name + ": active." + context_field_names[index] +
                " is " + hex(active_after[index]) + ", expected the enclosing " + hex(active_before[index]));
        }
    }
    return result;
}

void option_draw(uint32_t option, uint32_t gfx, const std::string& what) {
    fixture.calls.clear();
    fixture.observations.clear();
    checked_call(candidate::gcnewoption_entrypoint_1, what, {option, gfx}, true);
}

void submit_current(const std::string& what) {
    checked_call(candidate::tooie_menu_submit_current, what, {}, true);
}

uint32_t state_call(GuestFunction function, const std::string& what, const std::vector<uint32_t>& arguments) {
    return checked_call(function, what, arguments, false);
}

// ---------------------------------------------------------------------------------------------
// Observations of actual port state.

struct SlotView {
    uint32_t index;
    uint32_t owner;
    uint32_t frame;
    uint32_t draws;
    uint32_t fresh;
    uint32_t emitted;
};

SlotView owner_slot(uint32_t owner) {
    SlotView found{};
    bool seen = false;
    for (uint32_t index = 0u; index < menu_slots; ++index) {
        const uint32_t entry = menu_state + 4u + index * slot_bytes;
        if (word(entry) != owner) {
            continue;
        }
        require(!seen, "owner " + hex(owner) + " holds two menu slots");
        seen = true;
        found = SlotView{index, word(entry), word(entry + 4u), word(entry + 8u), word(entry + 12u), word(entry + 16u)};
    }
    require(seen, "owner " + hex(owner) + " holds no menu slot");
    return found;
}

void expect_slot(uint32_t owner, uint32_t draws, uint32_t emitted, uint32_t fresh, const std::string& what) {
    const SlotView slot = owner_slot(owner);
    require(slot.draws == draws, what + ": draws " + hex(slot.draws) + ", expected " + hex(draws));
    require(slot.emitted == emitted, what + ": emitted " + hex(slot.emitted) + ", expected " + hex(emitted));
    require(slot.fresh == fresh, what + ": fresh " + hex(slot.fresh) + ", expected " + hex(fresh));
}

void expect_calls(const std::vector<CallRecord>& expected, const std::string& what) {
    std::string seen;
    for (const CallRecord& call : fixture.calls) {
        seen += " " + call.name + "(" + hex(call.a0) + "," + hex(call.a1) + ")";
    }
    require(fixture.calls.size() == expected.size(), what + ": expected " + std::to_string(expected.size()) +
        " original calls, saw" + seen);
    for (size_t index = 0u; index < expected.size(); ++index) {
        const CallRecord& actual = fixture.calls[index];
        require(actual.name == expected[index].name && actual.a0 == expected[index].a0 && actual.a1 == expected[index].a1,
            what + ": call " + std::to_string(index) + " expected " + expected[index].name + "(" +
            hex(expected[index].a0) + "," + hex(expected[index].a1) + "), saw" + seen);
    }
}

void expect_scope_during(const BoxObservation& o, uint32_t box, const std::string& what) {
    require(o.scope[0] == box, what + ": scope.box " + hex(o.scope[0]) + ", expected drawn box " + hex(box));
    require(o.scope[1] == 0u, what + ": scope.box_gate " + hex(o.scope[1]) + ", expected 0");
    require(o.scope[2] == scope_seed[2] && o.scope[3] == scope_seed[3], what + ": model_gated/sprite_buffers changed");
}

void expect_refused(const BoxObservation& o, const std::string& what) {
    require(o.active[0] == 0u, what + ": active context valid, expected refused");
    require(o.model == 0u && o.sprite == 0u, what + ": identity " + hex(o.model) + "/" + hex(o.sprite) + ", expected 0/0");
}

void expect_admitted(const BoxObservation& o, uint32_t slot, uint32_t owner, uint32_t gfx, uint32_t box_index,
    uint32_t role, uint32_t cut, uint32_t model_id, const std::string& what) {
    const std::array<uint32_t, context_words> expected = {1u, slot, owner, gfx, 0u, box_index, role, cut};
    for (uint32_t index = 0u; index < context_words; ++index) {
        require(o.active[index] == expected[index], what + ": active." + context_field_names[index] + " is " +
            hex(o.active[index]) + ", expected " + hex(expected[index]));
    }
    require(o.model == model_id, what + ": model ID " + hex(o.model) + ", expected " + hex(model_id));
    require(o.sprite == model_id + 0x100u, what + ": sprite ID " + hex(o.sprite) + ", expected " + hex(model_id + 0x100u));
}

uint32_t s32(int32_t value) {
    return uint32_t(value);
}

// ---------------------------------------------------------------------------------------------
// Group 1: caller state gate; a refused invocation still calls through.

void group_state_gate() {
    fresh_case("group 1");
    const uint32_t option = option_address(0u);
    const uint32_t box = box_address(0u);
    const uint32_t gfx = gfx_address(0u);
    seed_box(box, 0x0040, 0x0011);
    seed_option(option, OptionSeed{0, 1, 10.0f, 30, -9, {box}, {10.0f}, 0u});
    fixture.option = option;
    fixture.map = {0u};
    fixture.boxes = {box};

    fixture.calls_allowed = false;
    option_draw(option, gfx, "group 1 invocation 1 (state 0)");
    require(fixture.calls.empty(), "group 1 invocation 1: state 0 made an original call");
    expect_slot(option, 1u, 0u, 1u, "group 1 after invocation 1");
    option_draw(option, gfx, "group 1 invocation 2 (state 0)");
    require(fixture.calls.empty(), "group 1 invocation 2: state 0 made an original call");
    expect_slot(option, 2u, 0u, 1u, "group 1 after invocation 2");

    put_half(option + option_state, 2u);
    fixture.calls_allowed = true;
    option_draw(option, gfx, "group 1 invocation 3 (state 2)");
    expect_calls({{remap_name, option, 0u}, {box_draw_name, box, gfx}}, "group 1 invocation 3");
    require(fixture.observations.size() == 1u, "group 1 invocation 3: one box occurrence expected");
    expect_refused(fixture.observations[0], "group 1 invocation 3");
    expect_scope_during(fixture.observations[0], box, "group 1 invocation 3");
    expect_slot(option, 2u, 0u, 1u, "group 1 after refused invocation 3");
}

// ---------------------------------------------------------------------------------------------
// Group 2: physical/remapped wraps and extra; null-box invalidation does not leak.

struct OccurrenceRow {
    const char* label;
    uint32_t box;
    uint32_t physical;
    uint32_t role;
    uint32_t model;
    int16_t y;
    int16_t font;
};

void wraps_case() {
    fresh_case("group 2 wraps");
    const uint32_t option = option_address(0u);
    const uint32_t a = box_address(0u);
    const uint32_t b = box_address(1u);
    const uint32_t x = box_address(2u);
    const uint32_t gfx = gfx_address(0u);
    seed_box(a, 55, 42);
    seed_box(b, 35, -7);
    seed_box(x, 0x0123, 7);
    seed_option(option, OptionSeed{2, 2, 10.0f, 30, -9, {a, b}, {25.0f, 5.0f}, x});
    fixture.option = option;
    fixture.map = {1u, 0u};
    fixture.boxes = {a, b, x};
    fixture.calls_allowed = true;

    option_draw(option, gfx, "group 2 wraps caller");
    expect_calls({
        {remap_name, option, 0u}, {box_draw_name, a, gfx},
        {font_get_name, b, 0u}, {font_set_name, b, s32(-9)}, {y_set_name, b, 55u}, {box_draw_name, b, gfx},
        {y_set_name, b, 35u}, {font_set_name, b, s32(-7)},
        {remap_name, option, 1u}, {box_draw_name, b, gfx},
        {font_get_name, a, 0u}, {font_set_name, a, s32(-9)}, {y_set_name, a, 35u}, {box_draw_name, a, gfx},
        {y_set_name, a, 55u}, {font_set_name, a, s32(42)},
        {box_draw_name, x, gfx},
    }, "group 2 wraps caller");

    const OccurrenceRow rows[] = {
        {"primary A", a, 0u, 0u, 0x30000000u, 55, 42},
        {"upper wrap B", b, 0u, 1u, 0x30000200u, 55, -9},
        {"primary B", b, 1u, 0u, 0x30000800u, 35, -7},
        {"lower wrap A", a, 1u, 2u, 0x30000C00u, 35, -9},
        {"extra X", x, 0u, 3u, 0x30000600u, 0x0123, 7},
    };
    require(fixture.observations.size() == 5u, "group 2 wraps caller: five box occurrences expected");
    for (size_t index = 0u; index < 5u; ++index) {
        const OccurrenceRow& row = rows[index];
        const BoxObservation& o = fixture.observations[index];
        const std::string what = std::string("group 2 ") + row.label;
        require(o.box == row.box && o.gfx == gfx, what + ": wrong box/gfx forwarded");
        expect_admitted(o, 0u, option, gfx, row.physical, row.role, 1u, row.model, what);
        expect_scope_during(o, row.box, what);
        require(o.y == row.y, what + ": box y " + std::to_string(o.y) + ", expected " + std::to_string(row.y));
        require(o.font == row.font, what + ": box font " + std::to_string(o.font) + ", expected " + std::to_string(row.font));
    }
    expect_slot(option, 1u, 0u, 1u, "group 2 wraps after caller");
}

void null_box_case() {
    fresh_case("group 2 null box");
    const uint32_t option = option_address(0u);
    const uint32_t c = box_address(0u);
    const uint32_t gfx = gfx_address(0u);
    seed_box(c, 0x0044, 0x0005);
    seed_option(option, OptionSeed{2, 2, 10.0f, 30, -9, {0u, c}, {15.0f, 15.0f}, 0u});
    fixture.option = option;
    fixture.map = {0u, 1u};
    fixture.boxes = {c};
    fixture.calls_allowed = true;

    option_draw(option, gfx, "group 2 null-box caller");
    expect_calls({{remap_name, option, 0u}, {box_draw_name, 0u, gfx}, {remap_name, option, 1u}, {box_draw_name, c, gfx}},
        "group 2 null-box caller (extra null skipped)");
    require(fixture.observations.size() == 2u, "group 2 null-box caller: two occurrences expected");
    expect_refused(fixture.observations[0], "group 2 null occurrence");
    expect_scope_during(fixture.observations[0], 0u, "group 2 null occurrence");
    expect_admitted(fixture.observations[1], 0u, option, gfx, 1u, 0u, 1u, 0x30000800u, "group 2 nonnull after null");
    expect_scope_during(fixture.observations[1], c, "group 2 nonnull after null");
    expect_slot(option, 1u, 0u, 1u, "group 2 null-box after caller");
}

void group_wraps_and_null() {
    wraps_case();
    null_box_case();
}

// ---------------------------------------------------------------------------------------------
// Group 3: actual caller continuity and the no-output actual submit wrapper.

void caller_through_one_box(uint32_t option, uint32_t box, uint32_t gfx, uint32_t raw_frame, uint32_t cut,
    uint32_t model_id, const std::string& what) {
    put(bk_frames, raw_frame);
    option_draw(option, gfx, what);
    expect_calls({{remap_name, option, 0u}, {box_draw_name, box, gfx}}, what);
    require(fixture.observations.size() == 1u, what + ": one box occurrence expected");
    const SlotView slot = owner_slot(option);
    expect_admitted(fixture.observations[0], slot.index, option, gfx, 0u, 0u, cut, model_id, what);
    expect_scope_during(fixture.observations[0], box, what);
    require(slot.draws == 1u && slot.emitted == 0u, what + ": expected draws 1 and emitted 0");
}

void continuity_lifetime(bool committed) {
    const std::string label = committed ? "group 3 committed lifetime" : "group 3 uncommitted lifetime";
    fresh_case(label);
    const uint32_t option = option_address(0u);
    const uint32_t box = box_address(0u);
    const uint32_t gfx = gfx_address(0u);
    const uint32_t previous = scratch_begin;
    seed_box(box, 0x0050, 0x0012);
    seed_option(option, OptionSeed{2, 1, 10.0f, 30, -9, {box}, {10.0f}, 0u});
    fixture.option = option;
    fixture.map = {0u};
    fixture.boxes = {box};

    // Setup through actual state APIs only: one lifetime drawn in the raw0 construction.
    const uint32_t frame0 = state_call(candidate::tooie_menu_frame, label + " setup tooie_menu_frame(raw0)", {0u});
    require(frame0 != 0u, label + ": setup frame for raw0 is 0");
    require(state_call(candidate::tooie_menu_initialize, label + " setup tooie_menu_initialize", {option, frame0}) == 1u,
        label + ": setup registration refused");
    state_call(candidate::tooie_menu_enter, label + " setup tooie_menu_enter", {option, gfx, frame0, previous});
    const uint32_t lifetime_model = query_identity(gfx, component_model, label + " setup");
    require(lifetime_model == 0x30000000u, label + ": setup physical model ID " + hex(lifetime_model));
    if (committed) {
        state_call(candidate::tooie_menu_emitted, label + " setup tooie_menu_emitted", {});
    }
    state_call(candidate::tooie_menu_leave, label + " setup tooie_menu_leave", {previous});
    state_call(candidate::tooie_menu_submitted, label + " setup tooie_menu_submitted", {frame0});
    require(owner_slot(option).fresh == (committed ? 0u : 1u), label + ": setup precondition fresh");

    fixture.calls_allowed = true;
    const uint32_t adjacent_cut = committed ? 0u : 1u;
    caller_through_one_box(option, box, gfx, 1u, adjacent_cut, lifetime_model, label + " adjacent caller raw1");
    submit_current(label + " submit after adjacent caller");
    expect_slot(option, 1u, 0u, adjacent_cut, label + " after no-output submit");
    if (!committed) {
        return;
    }

    put(bk_frames, 2u);
    submit_current(label + " submit observing the skipped raw2 construction");
    caller_through_one_box(option, box, gfx, 3u, 1u, lifetime_model, label + " gap caller raw3");
    submit_current(label + " submit after gap caller");
    expect_slot(option, 1u, 0u, 1u, label + " after gap submit");
}

void group_continuity() {
    continuity_lifetime(true);
    continuity_lifetime(false);
}

// ---------------------------------------------------------------------------------------------
// Group 4: nested actual no-draw caller inside the outer box boundary restores lexical state.

void group_nested() {
    fresh_case("group 4");
    const uint32_t outer = option_address(0u);
    const uint32_t child = option_address(1u);
    const uint32_t box = box_address(0u);
    const uint32_t child_box = box_address(1u);
    const uint32_t outer_gfx = gfx_address(0u);
    const uint32_t child_gfx = gfx_address(1u);
    seed_box(box, 0x0060, 0x0013);
    seed_box(child_box, 0x0061, 0x0014);
    seed_option(outer, OptionSeed{2, 1, 10.0f, 30, -9, {box}, {10.0f}, 0u});
    seed_option(child, OptionSeed{0, 1, 10.0f, 30, -9, {child_box}, {10.0f}, 0u});
    fixture.option = outer;
    fixture.map = {0u};
    fixture.boxes = {box};
    fixture.calls_allowed = true;
    fixture.nest_pending = true;
    fixture.child_option = child;
    fixture.child_gfx = child_gfx;

    option_draw(outer, outer_gfx, "group 4 outer caller");
    require(fixture.nest_done && !fixture.nest_pending, "group 4: nested child did not run exactly once");
    expect_calls({{remap_name, outer, 0u}, {box_draw_name, box, outer_gfx}}, "group 4 outer caller");
    require(fixture.observations.size() == 1u, "group 4: one outer box occurrence expected");
    expect_admitted(fixture.observations[0], 0u, outer, outer_gfx, 0u, 0u, 1u, 0x30000000u, "group 4 outer occurrence");
    expect_scope_during(fixture.observations[0], box, "group 4 outer occurrence");
    require(owner_slot(outer).index != owner_slot(child).index, "group 4: child shares the outer slot");
    expect_slot(outer, 1u, 0u, 1u, "group 4 outer owner");
    expect_slot(child, 1u, 0u, 1u, "group 4 child owner (invocation consumed)");
    submit_current("group 4 submit");
    expect_slot(outer, 1u, 0u, 1u, "group 4 outer owner after submit");
    expect_slot(child, 1u, 0u, 1u, "group 4 child owner after submit");
}

// ---------------------------------------------------------------------------------------------
// Lifecycle ABI: a separate top-level call for the actual five-word entry5 and one-word entry7. The top incoming
// argument area is 32 bytes: o32 homes plus the stacked fifth word, stored after the canaries are armed.
// call_guest, its 16-byte home checks and the nested child's observed-SP check stay unchanged for groups 1-4.

constexpr uint32_t lifecycle_home_bytes = 32u;
constexpr uint32_t lifecycle_fifth_word = 0x10u;

void require_lifecycle_canaries(const std::string& call) {
    for (uint32_t address = stack_region_begin; address < stack_top - stack_bytes; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) +
            " below the extractor's MENU_OPERATION_STACK_BYTES bound");
    }
    for (uint32_t address = stack_top + lifecycle_home_bytes; address < stack_region_end; ++address) {
        require(byte(address) == stack_canary, call + " wrote " + hex(address) +
            " above the 32-byte lifecycle argument area");
    }
}

uint32_t call_lifecycle_guest(GuestFunction function, const std::string& name, const std::vector<uint32_t>& arguments) {
    const saved_gpr argument_registers[4] = {&recomp_context::r4, &recomp_context::r5, &recomp_context::r6,
        &recomp_context::r7};
    require(arguments.size() == 5u || arguments.size() == 1u,
        name + ": lifecycle calls take five (init) or one (free) o32 words");
    require(stack_top - stack_bytes >= stack_region_begin && stack_top + lifecycle_home_bytes < stack_region_end,
        name + ": stack region cannot hold the lifecycle argument area and canaries");
    recomp_context context{};
    configure_float_mode(context);
    seed_callee_saved(context);
    const size_t in_registers = arguments.size() < 4u ? arguments.size() : 4u;
    for (size_t index = 0u; index < in_registers; ++index) {
        context.*argument_registers[index] = guest_register(arguments[index]);
    }
    context.r29 = guest_register(stack_top);
    context.r31 = guest_register(top_return_address);
    arm_canaries(stack_region_begin, stack_region_end);
    if (arguments.size() == 5u) {
        put(stack_top + lifecycle_fifth_word, arguments[4]);
    }
    const recomp_context before = context;
    function(ram.data(), &context);
    require_callee_state_preserved(context, before, name);
    require_lifecycle_canaries(name);
    return uint32_t(context.r2);
}

// Option fields written by the actual entry5 (patches/menu_patches.c TooieOption view).
constexpr uint32_t option_dialog = 0x00Cu;
constexpr uint32_t option_unk018 = 0x018u;
constexpr uint32_t option_flags = 0x01Cu;
constexpr uint32_t option_unk0b0 = 0x0B0u;
constexpr uint32_t option_text_index = 0x0ECu;
constexpr uint32_t option_color = 0x128u;
constexpr uint32_t option_item_type = 0x1DCu;
constexpr uint32_t option_unk218 = 0x218u;
constexpr uint32_t option_unk236 = 0x236u;
constexpr uint32_t option_unk238 = 0x238u;
constexpr uint32_t option_strings = 0x23Cu;
constexpr uint32_t option_strings_id = 0x240u;
constexpr uint32_t option_callback_244 = 0x244u;
constexpr uint32_t option_callback_248 = 0x248u;
constexpr uint32_t option_callback_arg = 0x24Cu;
constexpr uint32_t option_unk250 = 0x250u;

struct ByteSpan {
    uint32_t offset;
    uint32_t bytes;
};

// entry5's own store spans. Padding 0x23A-0x23B, 0x242-0x243, 0x251 onward and every other field stay protected.
const ByteSpan entry5_write_spans[] = {
    {0x000u, 2u}, {0x00Cu, 2u}, {0x018u, 8u}, {0x0B0u, 0x23Au - 0x0B0u}, {0x23Cu, 0x242u - 0x23Cu},
    {0x244u, 0x251u - 0x244u},
};

bool entry5_write_byte(uint32_t address, uint32_t option) {
    if (option == 0u) {
        return false;
    }
    for (const ByteSpan& span : entry5_write_spans) {
        if (inside(address, option + span.offset, span.bytes)) {
            return true;
        }
    }
    return false;
}

// Like checked_call: the linked range except menu96 is unchanged, the scope words are unchanged and the enclosing
// active context is unchanged. Objects are unchanged except, for init only, the target option's entry5 write
// spans. This is an allowed-byte mask, not an expected-state model.
uint32_t checked_lifecycle_call(GuestFunction function, const std::string& name, const std::vector<uint32_t>& arguments,
    uint32_t init_option) {
    require(init_option == 0u ||
        span_inside(init_option, option_bytes, object_begin, uint64_t(object_begin) + uint64_t(object_bytes)),
        name + ": init option is not inside the synthetic objects");
    const std::vector<uint8_t> linked_before = bytes_at(protected_begin, protected_end - protected_begin);
    const std::vector<uint8_t> objects_before = bytes_at(object_begin, object_bytes);
    const std::array<uint32_t, context_words> active_before = active_words();
    const std::array<uint32_t, 4> scope_before = scope_words();
    const uint32_t result = call_lifecycle_guest(function, name, arguments);
    require_same_bytes(protected_begin, linked_before, menu_state, menu_view_bytes, name + " linked range");
    for (uint32_t offset = 0u; offset < object_bytes; ++offset) {
        const uint32_t address = object_begin + offset;
        if (entry5_write_byte(address, init_option)) {
            continue;
        }
        const uint8_t actual = byte(address);
        require(actual == objects_before[offset], name + " option/box/gfx objects: byte " + hex(address) +
            " changed from " + hex(objects_before[offset]) + " to " + hex(actual));
    }
    const std::array<uint32_t, 4> scope_after = scope_words();
    for (uint32_t index = 0u; index < 4u; ++index) {
        require(scope_after[index] == scope_before[index], name + ": scope word " + std::to_string(index) + " is " +
            hex(scope_after[index]) + ", expected " + hex(scope_before[index]));
    }
    const std::array<uint32_t, context_words> active_after = active_words();
    for (uint32_t index = 0u; index < context_words; ++index) {
        require(active_after[index] == active_before[index], name + ": active." + context_field_names[index] +
            " is " + hex(active_after[index]) + ", expected the unchanged " + hex(active_before[index]));
    }
    return result;
}

// ---------------------------------------------------------------------------------------------
// Lifecycle observation checks: literal postconditions over actual menu words captured at the boundaries.

constexpr uint32_t slot_owner_word = 0u;
constexpr uint32_t slot_frame_word = 1u;
constexpr uint32_t slot_fresh_word = 3u;
constexpr uint32_t slot_emitted_word = 4u;

uint32_t menu_slot_word(uint32_t slot, uint32_t field) {
    return 1u + slot * slot_words + field;
}

std::string menu_word_name(uint32_t index) {
    static const char* const slot_field_names[5] = {"owner", "frame", "draws", "fresh", "emitted"};
    if (index == 0u) {
        return "last_frame";
    }
    if (index >= active_word_index) {
        return std::string("active.") + context_field_names[index - active_word_index];
    }
    return "slot " + std::to_string((index - 1u) / slot_words) + "." + slot_field_names[(index - 1u) % slot_words];
}

void expect_menu(const MenuWords& actual, const MenuWords& expected, const std::string& what) {
    for (uint32_t index = 0u; index < menu_state_words; ++index) {
        require(actual[index] == expected[index], what + ": menu " + menu_word_name(index) + " is " +
            hex(actual[index]) + ", expected " + hex(expected[index]));
    }
}

void expect_scope_seed(const LifecycleObservation& o, const std::string& what) {
    for (uint32_t index = 0u; index < 4u; ++index) {
        require(o.scope[index] == scope_seed[index], what + ": scope word " + std::to_string(index) + " is " +
            hex(o.scope[index]) + ", expected " + hex(scope_seed[index]));
    }
}

std::string words_text(const std::vector<uint32_t>& words) {
    std::string text = "(";
    for (size_t index = 0u; index < words.size(); ++index) {
        text += (index == 0u ? "" : ",") + hex(words[index]);
    }
    return text + ")";
}

void expect_lifecycle_calls(const std::vector<std::string>& names, const std::string& what) {
    std::string seen;
    for (const LifecycleObservation& o : fixture.lifecycle_calls) {
        seen += " " + o.name + words_text(o.arguments);
    }
    require(fixture.lifecycle_calls.size() == names.size(), what + ": expected " + std::to_string(names.size()) +
        " original calls, saw" + seen);
    for (size_t index = 0u; index < names.size(); ++index) {
        require(fixture.lifecycle_calls[index].name == names[index], what + ": call " + std::to_string(index) +
            " expected " + names[index] + ", saw" + seen);
    }
}

void expect_arguments(const LifecycleObservation& o, const std::vector<uint32_t>& expected, const std::string& what) {
    require(o.arguments == expected, what + ": " + o.name + words_text(o.arguments) + ", expected" +
        words_text(expected));
}

void expect_half(uint32_t address, uint16_t expected, const std::string& what) {
    require(half(address) == expected, what + " is " + hex(half(address)) + ", expected " + hex(expected));
}

void expect_word(uint32_t address, uint32_t expected, const std::string& what) {
    require(word(address) == expected, what + " is " + hex(word(address)) + ", expected " + hex(expected));
}

// Distinct words. The stacked fifth word equals none of r4..r7. The controlled returns differ in both halves, so
// the s16 narrowing of strings_id and of the dialog value is explicit.
constexpr uint32_t init_callback_244 = 0x2440C0DEu;
constexpr uint32_t init_callback_248 = 0x2480C0DEu;
constexpr uint32_t init_strings_id = 0x5A17C3E5u;      // stored as s16 0xC3E5
constexpr uint32_t init_callback_arg = 0xF1F7A26Cu;    // fifth o32 word at the top caller's SP+0x10
constexpr uint32_t init_old_strings = 0x0B1DB0FFu;
constexpr uint32_t init_strings_handle = 0x7E57A11Cu;  // controlled _gldbstring_entrypoint_0 return
constexpr uint32_t init_dialog_value = 0x13579BDFu;    // controlled _gldialog_entrypoint_0 return, stored as s16 0x9BDF
constexpr uint32_t lifecycle_raw_frame = 0x41u;
constexpr uint32_t float_one_bits = 0x3F800000u;

void seed_lifecycle_option(uint32_t option, int16_t state, uint16_t strings_id) {
    seed_option(option, OptionSeed{state, 1, 10.0f, 30, -9, {}, {}, 0u});
    put(option + option_flags, 0xFFFFFFFFu);
    put(option + option_strings, init_old_strings);
    put_half(option + option_strings_id, strings_id);
    put(option + option_callback_244, 0x0DDC0244u);
    put(option + option_callback_248, 0x0DDC0248u);
    put(option + option_callback_arg, 0x0DDC024Cu);
}

void expect_init_stores(uint32_t option, const std::string& what) {
    expect_half(option + option_state, 0x0000u, what + ": state");
    expect_word(option + option_strings, init_strings_handle, what + ": strings handle");
    expect_half(option + option_strings_id, 0xC3E5u, what + ": narrowed strings_id");
    expect_word(option + option_callback_244, init_callback_244, what + ": callback_244");
    expect_word(option + option_callback_248, init_callback_248, what + ": callback_248");
    expect_word(option + option_callback_arg, init_callback_arg, what + ": callback_arg (stacked fifth word)");
    expect_half(option + option_dialog, 0x9BDFu, what + ": narrowed dialog value");
    expect_word(option + option_flags, 0xE701FFFFu, what + ": flags after the original clears");
    expect_half(option + option_unk236, 0x000Du, what + ": unk236");
    expect_half(option + option_unk238, 0x0000u, what + ": unk238");
    require(byte(option + option_unk250) == 0u, what + ": unk250 was not cleared");
    expect_word(option + option_unk018, 0u, what + ": unk018");
    // Retained continuation: first and last rows of the original 30-row loop only.
    for (uint32_t row : {0u, 29u}) {
        const std::string at = what + " row " + std::to_string(row);
        expect_half(option + option_unk0b0 + row * 2u, 0x0000u, at + " unk0B0");
        expect_half(option + option_text_index + row * 2u, 0xFFFFu, at + " text_index");
        expect_half(option + option_color + row * 6u, 0x00FFu, at + " color[0]");
        expect_half(option + option_color + row * 6u + 4u, 0x00FFu, at + " color[2]");
        expect_half(option + option_item_type + row * 2u, 0x000Cu, at + " item_type");
        require(byte(option + option_unk218 + row) == 0u, at + " unk218 was not cleared");
    }
}

void run_actual_init(uint32_t option, const std::string& what) {
    fixture.lifecycle_calls.clear();
    fixture.strings_handle = init_strings_handle;
    fixture.dialog_value = init_dialog_value;
    fixture.lifecycle = LifecyclePhase::init_services;
    checked_lifecycle_call(candidate::gcnewoption_entrypoint_5, what,
        {option, init_callback_244, init_callback_248, init_strings_id, init_callback_arg}, option);
    fixture.lifecycle = LifecyclePhase::off;
    expect_lifecycle_calls({string_init_name, dialog_name, layout_name}, what);
    expect_arguments(fixture.lifecycle_calls[0], {init_old_strings, init_strings_id}, what);
    expect_arguments(fixture.lifecycle_calls[1], {}, what);
    expect_arguments(fixture.lifecycle_calls[2], {option, 0x2Cu, 0x1Cu, 0x32u, float_one_bits, float_one_bits}, what);
    expect_init_stores(option, what);
}

void run_actual_free(uint32_t option, const std::string& what) {
    fixture.lifecycle_calls.clear();
    fixture.lifecycle = LifecyclePhase::free_services;
    checked_lifecycle_call(candidate::gcnewoption_entrypoint_7, what, {option}, 0u);
    fixture.lifecycle = LifecyclePhase::off;
}

uint32_t setup_frame(const std::string& label) {
    put(bk_frames, lifecycle_raw_frame);
    const uint32_t frame = state_call(candidate::tooie_menu_frame, label + " setup tooie_menu_frame",
        {lifecycle_raw_frame});
    require(frame == lifecycle_raw_frame + 1u, label + ": setup frame " + hex(frame));
    return frame;
}

void setup_initialize(uint32_t owner, uint32_t frame, const std::string& label) {
    require(state_call(candidate::tooie_menu_initialize, label + " setup tooie_menu_initialize(" + hex(owner) + ")",
        {owner, frame}) == 1u, label + ": setup registration of " + hex(owner) + " refused");
}

// The target slot after the actual retire: only its owner and emitted words are cleared.
MenuWords retired_from(const MenuWords& before, uint32_t slot) {
    MenuWords after = before;
    after[menu_slot_word(slot, slot_owner_word)] = 0u;
    after[menu_slot_word(slot, slot_emitted_word)] = 0u;
    return after;
}

// ---------------------------------------------------------------------------------------------
// Group 5: actual entry5 registers before its original services; refused registration still initializes.

void init_registered_case() {
    const std::string label = "group 5 registered init";
    fresh_case(label);
    const uint32_t option = option_address(0u);
    seed_lifecycle_option(option, 7, 0x1D1Du);
    put(bk_frames, lifecycle_raw_frame);

    run_actual_init(option, label + " entry5");
    // Fresh linked state: slot 0 holds the owner with frame raw+1, draws 0, fresh 1, emitted 0 at every boundary.
    MenuWords registered{};
    registered[0] = lifecycle_raw_frame;
    registered[menu_slot_word(0u, slot_owner_word)] = option;
    registered[menu_slot_word(0u, slot_frame_word)] = lifecycle_raw_frame + 1u;
    registered[menu_slot_word(0u, slot_fresh_word)] = 1u;
    for (const LifecycleObservation& o : fixture.lifecycle_calls) {
        const std::string at = label + " at " + o.name;
        expect_menu(o.menu, registered, at);
        expect_scope_seed(o, at);
    }
    expect_menu(menu_snapshot(), registered, label + " after entry5");
}

void init_refused_case() {
    const std::string label = "group 5 refused init";
    fresh_case(label);
    const uint32_t target = option_address(1u);
    // Setup-only owner keys in the synthetic object tail after the gfx views. No original service dereferences them.
    std::array<uint32_t, menu_slots> keys{};
    for (uint32_t index = 0u; index < menu_slots; ++index) {
        keys[index] = gfx_address(2u) + 0x0400u + index * 0x40u;
        require(keys[index] >= gfx_address(2u) + 0x0100u &&
            uint64_t(keys[index]) + 0x40u <= uint64_t(object_begin) + uint64_t(object_bytes),
            label + ": owner key " + hex(keys[index]) + " is outside the synthetic object tail");
        require(!spans_overlap(keys[index], 0x40u, option_address(0u), option_bytes) &&
            !spans_overlap(keys[index], 0x40u, target, option_bytes),
            label + ": owner key " + hex(keys[index]) + " overlaps an option view");
    }
    seed_lifecycle_option(target, 9, 0x2E2Eu);
    const uint32_t frame = setup_frame(label);
    for (uint32_t key : keys) {
        setup_initialize(key, frame, label);
        (void)owner_slot(key);
    }
    const MenuWords full = menu_snapshot();
    for (uint32_t index = 0u; index < menu_slots; ++index) {
        const uint32_t owner = full[menu_slot_word(index, slot_owner_word)];
        require(owner != 0u && owner != target, label + ": setup slot " + std::to_string(index) + " owner " + hex(owner));
    }

    run_actual_init(target, label + " entry5");
    for (const LifecycleObservation& o : fixture.lifecycle_calls) {
        const std::string at = label + " at " + o.name;
        for (uint32_t index = 0u; index < menu_slots; ++index) {
            require(o.menu[menu_slot_word(index, slot_owner_word)] != target, at + ": the refused target holds slot " +
                std::to_string(index));
        }
        expect_menu(o.menu, full, at);
        expect_scope_seed(o, at);
    }
    expect_menu(menu_snapshot(), full, label + " after entry5");
}

void group_lifecycle_init() {
    init_registered_case();
    init_refused_case();
}

// ---------------------------------------------------------------------------------------------
// Group 6: actual entry7 retires before teardown and string release; the skipped teardown still retires.

void free_teardown_case() {
    const std::string label = "group 6 free with teardown";
    fresh_case(label);
    const uint32_t option = option_address(0u);
    const uint32_t other = option_address(1u);
    const uint32_t gfx = gfx_address(0u);
    const uint32_t other_gfx = gfx_address(1u);
    const uint32_t previous = scratch_begin;
    seed_lifecycle_option(option, 2, 0x8E21u);
    seed_lifecycle_option(other, 2, 0x4E21u);

    // Setup through actual state APIs only.
    const uint32_t frame = setup_frame(label);
    setup_initialize(option, frame, label);
    setup_initialize(other, frame, label);
    state_call(candidate::tooie_menu_enter, label + " setup tooie_menu_enter(target)", {option, gfx, frame, previous});
    state_call(candidate::tooie_menu_emitted, label + " setup tooie_menu_emitted", {});
    state_call(candidate::tooie_menu_leave, label + " setup tooie_menu_leave", {previous});
    // Another owner's actual lexical context stays open across the free: retire neither clears nor recreates it.
    state_call(candidate::tooie_menu_enter, label + " setup tooie_menu_enter(other)", {other, other_gfx, frame, previous});
    const SlotView target = owner_slot(option);
    require(target.emitted != 0u, label + ": setup did not mark the target emitted");
    const std::array<uint32_t, context_words> active = active_words();
    require(active[0] == 1u && active[2] == other, label + ": setup did not open the other owner's context");
    const MenuWords retired = retired_from(menu_snapshot(), target.index);

    run_actual_free(option, label + " entry7");
    expect_lifecycle_calls({teardown_name, string_release_name}, label);
    expect_arguments(fixture.lifecycle_calls[0], {option}, label);
    expect_arguments(fixture.lifecycle_calls[1], {0xFFFF8E21u}, label + " (s16 strings_id sign-extended)");
    for (const LifecycleObservation& o : fixture.lifecycle_calls) {
        const std::string at = label + " at " + o.name;
        expect_menu(o.menu, retired, at);
        expect_scope_seed(o, at);
    }
    expect_menu(menu_snapshot(), retired, label + " after entry7");
}

void free_skip_case() {
    const std::string label = "group 6 free skipping teardown";
    fresh_case(label);
    const uint32_t option = option_address(0u);
    seed_lifecycle_option(option, 0x0D, 0xF00Du);
    const uint32_t frame = setup_frame(label);
    setup_initialize(option, frame, label);
    const SlotView target = owner_slot(option);
    const MenuWords retired = retired_from(menu_snapshot(), target.index);

    run_actual_free(option, label + " entry7");
    expect_lifecycle_calls({string_release_name}, label + " (state 0xD, extra NULL: no 8080103C)");
    expect_arguments(fixture.lifecycle_calls[0], {0xFFFFF00Du}, label + " (s16 strings_id sign-extended)");
    const LifecycleObservation& release = fixture.lifecycle_calls[0];
    expect_menu(release.menu, retired, label + " at " + release.name);
    expect_scope_seed(release, label + " at " + release.name);
    expect_menu(menu_snapshot(), retired, label + " after entry7");
}

void group_lifecycle_free() {
    free_teardown_case();
    free_skip_case();
}

struct Group {
    const char* name;
    void (*run)();
};

const Group groups[] = {
    {"caller group 1: state gate, refused invocation still calls through", group_state_gate},
    {"caller group 2: physical/remapped wraps, extra, null-box restoration", group_wraps_and_null},
    {"caller group 3: adjacent/gap caller continuity and no-output submit", group_continuity},
    {"caller group 4: nested no-draw caller restores lexical state", group_nested},
    {"caller group 5: actual entry5 registers before its original services; refused registration still initializes",
        group_lifecycle_init},
    {"caller group 6: actual entry7 retires before teardown/string release; skipped teardown still retires",
        group_lifecycle_free},
};

} // namespace

int main() {
    try {
        init_layout();
    } catch (const std::exception& error) {
        print(std::string("FAIL layout: ") + error.what());
        return 1;
    }
    print("Scope: actual gcnewoption_entrypoint_1 with its option_box_draw lowering over inactive (flags 0) boxes;");
    print("  _gczoombox_entrypoint_2 tail-forwards to the actual gczoombox_entrypoint_2; no UI/text/model/sprite path runs.");
    print("Lifecycle: actual gcnewoption_entrypoint_5/7 owner registration/retirement order at five case-gated");
    print("  recording original-service doubles; original string/dialog/layout/teardown/allocator bodies do not run.");
    print("Not covered (followups): automatic token/group->emitted coupling, rendering/camera refusal,");
    print("  UI history, text/vector/conversion and sprite cases; not a UI/render/text/model/RT64/runtime/player result.");

    int failures = 0;
    const FloatMode modes[] = {FloatMode::fr0, FloatMode::fr1};
    for (FloatMode mode : modes) {
        float_mode = mode;
        const std::string mode_label = mode == FloatMode::fr0 ? "FR0" : "FR1 repeat (ABI mode, same groups)";
        for (const Group& group : groups) {
            try {
                group.run();
                print(mode_label + " " + group.name + ": ok");
            } catch (const std::exception& error) {
                ++failures;
                print("FAIL " + mode_label + " " + group.name + ": " + error.what());
            }
        }
    }
    print(std::to_string(sizeof(groups) / sizeof(groups[0])) +
        " caller groups; the FR1 pass repeats them as an ABI-mode check, not as additional coverage.");
    if (failures != 0) {
        print(std::to_string(failures) + " caller group run(s) failed");
        return 1;
    }
    return 0;
}
