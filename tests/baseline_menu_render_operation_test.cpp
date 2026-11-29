// tests/baseline_menu_render_operation_test.cpp
// D17 BaselineMenuRenderOperationTest: connected ACTIVE option/zoombox, text, UI and sprite operation fixture.
//
// This fixture runs the actual extracted author12 OPERATION bodies (PROFILE_STATE 0). They run
// inside a disposable 16MiB word-swapped guest RAM that is loaded from the pinned menu_operation.bin.
// The following run exactly as extracted:
//   - the migrated option/zoombox callers and the fxdialog model/sprite callers;
//   - core E30E0/E2E48, DF944, and B798C/B7448/B62CC/B5E04;
//   - the real guest menu/BK/text/UI/camera helpers.
// Every one of the 76 external interfaces is defined below as a fixture boundary (70 controlled original
// services, the three selected E/model component observations and three actual-D forwarders):
//   - Typed controlled services record their actual arguments and apply only their declared effects.
//   - Inactive boundaries throw with their names.
//   - _gczoombox_entrypoint_28/29/38 also throw, except inside the named D20 upper-wrap text case. That case
//     enables them as typed recording doubles:
//       entry29 reads box +0x1BC;
//       entry28 writes only that s16;
//       entry38 records Y. Its layout helper is not emulated.
//   - func_800DE498, func_800E42F0 and func_800E4640 are the three selected E/model component observation
//     boundaries; func_800DE498 records the D->model call. The combined image's authored E-model providers
//     are not executed here; E23 tests the actual model closure. An original interface name is not proof that
//     an original provider runs.
//   - _gczoombox_entrypoint_2 and _fxdialog_entrypoint_3/4 forward the untouched context to their actual
//     extracted counterparts.
//
// Evidence limits:
//   - This file is finite connected operation evidence.
//   - It is not a full-D, renderer, GPU or player PASS.
//   - No original service internals or GPU behavior were executed.
//   - tests/menu_text_contract_cases.inc (D20) adds source cases for the retained text contracts:
//       - primary and upper-wrap occurrence pages, through a complete option draw and its traversal;
//       - direct actual scope/push/record ownership: lines, replacement, construction, close(1), free and relocation;
//       - string bounds and the 128-byte charge;
//       - three-glyph whole-record words, checked by a bounded command reader;
//       - half-scale conversion and decode/foreign refusals;
//       - the 2048 reciprocal pairs and the 220 signed glyph inputs;
//       - an output-data motion arithmetic illustration.
//   - Execution evidence is not embedded in this source: any PASS applies only to the separately pinned binding
//     (tests/menu_operation_bindings.json) and the root execution record made against it.
//   - Still unqualified:
//       - the wrap line's screen position, because entry38's layout helper is not executed;
//       - B5E3C/allocator internals;
//       - any string-read trace or sanitizer;
//       - record-table and frame-cap stress;
//       - RT64/GPU/pixel/interpolation behaviour;
//       - retirement of the old text consumers, which root does after review, rebind and execution.

#include <algorithm>
#include <array>
#include <cfenv>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "recomp.h"
#include "menu_operation_layout.h"

#include "menu_operation_externals.inc"

static_assert(MENU_OPERATION_PROFILE_STATE == 0, "D17 consumes the author12 OPERATION extraction");
static_assert(MENU_OPERATION_BK_FRAMES_ADDRESS == MENU_OPERATION_BK_STATE + 728, "raw BK frames word");
static_assert(MENU_OPERATION_DF944_FRAME_BYTES + 16u + MENU_OPERATION_DF944_STACK_BYTES <= MENU_OPERATION_STACK_BYTES,
              "a complete DF944 child under DE498 fits the operation bound");
static_assert(MENU_OPERATION_FXDIALOG_SECTION == 717, "original fxdialog section");
static_assert(MENU_OPERATION_FXDIALOG_DATA_2A0_OFFSET == MENU_OPERATION_FXDIALOG_DATA_290_OFFSET + 0x10 &&
              MENU_OPERATION_FXDIALOG_DATA_2A4_OFFSET == MENU_OPERATION_FXDIALOG_DATA_290_OFFSET + 0x14,
              "fxdialog placement aliases");

namespace candidate {
#include "menu_operation_declarations.inc"
#include "menu_operation.inc"
}

namespace {

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error(message); }

std::string hex(uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof(text), "0x%08X", unsigned(value));
    return text;
}

[[noreturn]] void unsupported(const char* name) {
    fail(std::string("unexpected original boundary call: ") + name + " is inactive/unsupported in this fixture");
}

// Original-section base storage. Section 717 (fxdialog) is set before every case. Its BSS placement holds
// B_80800290/B_808002A0/B_808002A4, and both fxdialog_entrypoint_3 and fxdialog_entrypoint_4 reference it.
int32_t section_storage[1024] = {};

}  // namespace

int32_t* section_addresses = section_storage;

recomp_func_t* get_function(int32_t vram) {
    fail("unknown dynamic call: get_function(" + hex(uint32_t(vram)) + ") is never resolved in this fixture");
}

void switch_error(const char* func, uint32_t vram, uint32_t jtbl) {
    fail(std::string("switch_error in ") + (func ? func : "?") + " at " + hex(vram) + " table " + hex(jtbl));
}

void do_break(uint32_t vram) { fail("guest break at " + hex(vram)); }

namespace {

void require(bool ok, const std::string& message) {
    if (!ok) fail(message);
}

// ---- Synthetic RAM ------------------------------------------------------------------------------------------

constexpr uint32_t ram_base = 0x80000000u;
constexpr uint32_t ram_bytes = 0x01000000u;
std::vector<uint8_t> ram;
std::vector<uint8_t> pristine;
uint8_t* rdram_ptr = nullptr;

gpr guest_register(uint32_t value) { return gpr(int64_t(int32_t(value))); }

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

uint32_t fw(float value) {
    uint32_t bits = 0u;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

float wf(uint32_t bits) {
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

void put_float(uint32_t address, float value) { put(address, fw(value)); }

bool span_in(uint32_t begin, uint32_t bytes, uint32_t outer, uint32_t outer_bytes) {
    return uint64_t(begin) >= outer && uint64_t(begin) + bytes <= uint64_t(outer) + outer_bytes;
}

bool overlaps(uint32_t a, uint32_t a_bytes, uint32_t b, uint32_t b_bytes) {
    return uint64_t(a) < uint64_t(b) + b_bytes && uint64_t(b) < uint64_t(a) + a_bytes;
}

// ---- Macro-bound layout (generated menu_operation_layout.h only) -------------------------------------------

const uint32_t IMAGE = uint32_t(MENU_OPERATION_IMAGE_ORIGIN);
const uint32_t IMAGE_BYTES = uint32_t(MENU_OPERATION_IMAGE_BYTES);
const uint32_t MENU = uint32_t(MENU_OPERATION_STATE);
const uint32_t MENU_BYTES = uint32_t(MENU_OPERATION_STATE_BYTES);
const uint32_t SCOPE = uint32_t(MENU_OPERATION_SCOPE_STATE);
const uint32_t SCOPE_BYTES = uint32_t(MENU_OPERATION_SCOPE_BYTES);
const uint32_t UI = uint32_t(MENU_OPERATION_UI_STATE);
const uint32_t UI_BYTES = uint32_t(MENU_OPERATION_UI_STATE_BYTES);
const uint32_t BK = uint32_t(MENU_OPERATION_BK_STATE);
const uint32_t BK_BYTES = uint32_t(MENU_OPERATION_BK_STATE_BYTES);
const uint32_t TEXT = uint32_t(MENU_OPERATION_TEXT_STATE);
const uint32_t TEXT_BYTES = uint32_t(MENU_OPERATION_TEXT_STATE_BYTES);
const uint32_t FLOATS = uint32_t(MENU_OPERATION_FLOAT);
const uint32_t FLOATS_BYTES = uint32_t(MENU_OPERATION_FLOAT_BYTES);
const uint32_t CAMERA = uint32_t(MENU_OPERATION_CAMERA_STATE);
const uint32_t CAMERA_BYTES = uint32_t(MENU_OPERATION_CAMERA_STATE_BYTES);
const uint32_t CAMERA_MAIN = uint32_t(MENU_OPERATION_CAMERA_MAIN);
const uint32_t CAMERA_REDIRECTED = uint32_t(MENU_OPERATION_CAMERA_REDIRECTED);
const uint32_t BRIDGE = uint32_t(MENU_OPERATION_BRIDGE_STATE);
const uint32_t BRIDGE_BYTES = uint32_t(MENU_OPERATION_BRIDGE_STATE_BYTES);
const uint32_t STACK_BYTES = uint32_t(MENU_OPERATION_STACK_BYTES);
const uint32_t DF944_FRAME = uint32_t(MENU_OPERATION_DF944_FRAME_BYTES);  // func_800DF944's own frame
const uint32_t DF944_STACK = uint32_t(MENU_OPERATION_DF944_STACK_BYTES);  // deepest direct chain rooted at it

// Shared original fxdialog section 717 (base 0x80800000). Offsets come from the header.
const uint32_t SECTION717 = 0x80800000u;
const uint32_t A_PLACEMENT = SECTION717 + uint32_t(MENU_OPERATION_FXDIALOG_DATA_290_OFFSET);
const uint32_t A_PLACE_SCALE = SECTION717 + uint32_t(MENU_OPERATION_FXDIALOG_DATA_2A0_OFFSET);
const uint32_t A_PLACE_INVERSE = SECTION717 + uint32_t(MENU_OPERATION_FXDIALOG_DATA_2A4_OFFSET);

// Public original fixed globals at their normalized declaration addresses, and the published bk_text constants.
constexpr uint32_t A_WIDESCREEN = 0x800799B8u;     // widescreen_enabled
constexpr uint32_t A_BG_COLOR = 0x8011A620u;       // D_8011A620
constexpr uint32_t A_BUFFERS = 0x80127658u;        // BKT_BUFFERS: word0 Gfx cursor, word4 Mtx cursor
constexpr uint32_t A_FB_WIDTH = 0x80127750u;       // BKT_FB_WIDTH/HEIGHT s16
constexpr uint32_t A_FB_HEIGHT = 0x80127752u;
constexpr uint32_t A_PRINTER = 0x80128180u;        // D_80128180
constexpr uint32_t A_PRINTER_COLOR = 0x801281A4u;  // D_801281A4
constexpr uint32_t A_SPRITE = 0x8012D470u;         // D_8012D470
constexpr uint32_t A_REDIRECT = 0x8012D508u;       // D_8012D508 camera redirect marker

constexpr uint32_t BK_DRAW_DEPTH = 44u, BK_SKIP_ALL = 48u, BK_CUR_ID = 52u, BK_CUR_SKIP = 56u, BK_OFFSET = 60u;
constexpr uint32_t BK_USES_BONES = 64u, BK_ROOT_DEPTH = 68u, BK_SCOPE_DEPTH = 72u, BK_OWNER = 80u;
constexpr uint32_t BK_FRAMES = 728u, BK_ROOT_GROUPS = 736u, BK_GROUPS = 740u, BK_SCOPE_OVERFLOW = 752u;
constexpr uint32_t BK_VIEW = 3412u; // TooieBkState (bk_pipeline.h TOOIE_BK_STATE_BYTES): BK words this operation may write
constexpr uint32_t OWNER_PENDING = 24u, OWNER_ID = 28u;
constexpr uint32_t CAM_CONTROL = 1024u, CAM_ACTIVE = 12u, CAM_MAIN_BASE = 16u, CAM_MAIN_BEGIN = 20u;
constexpr uint32_t CAM_MAIN_END = 24u, CAM_LATCH = 36u;
constexpr uint32_t KEPT = 6400u + 0x76C0u;  // TOOIE_CAMERA_EXTRA_BYTES + TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES
constexpr uint32_t TXT_OWNERS = 8u, TXT_COUNT = 1800u, TXT_FRAME = 1804u, TXT_GENERATION = 1808u;
constexpr uint32_t TXT_PENDING_BASE = 1812u, TXT_PENDING_CUT = 1816u, TXT_PENDING_LINES = 1820u;
constexpr uint32_t TXT_DRAW_BASE = 1824u, TXT_DRAW_GLYPH = 1832u, TXT_DRAW_OPEN = 1836u, TXT_BUFFERS = 1848u;
constexpr uint32_t TXT_SPENT = 1852u, TXT_WIDTH = 1860u, TXT_HEIGHT = 1864u, TXT_LEFT = 1868u;
constexpr uint32_t UI_ACTIVE = 4u, UI_ENTRIES = 8u, UI_ENTRY = 44u;
constexpr uint32_t MENU_ACTIVE = 64u;
// Typed views this operation reads and may write: TooieMenuState (menu_state.h), the four TooieMenuScope words, the eight
// TooieUiState entries (ui_model_patches.c) and bk_text.inc through left. A measured state larger than its view grants
// no further read or write permission here.
constexpr uint32_t MENU_VIEW = MENU_ACTIVE + 8u * 4u, SCOPE_VIEW = 4u * 4u, UI_MODELS = 8u;
constexpr uint32_t UI_VIEW = UI_ENTRIES + UI_MODELS * UI_ENTRY, TEXT_VIEW = TXT_LEFT + 4u;
constexpr uint32_t P_DEF_RGBA = 0x0Cu, P_DEF_UNK10 = 0x10u, P_DEF_FONT = 0x11u, P_DEF_FIXED = 0x12u;
constexpr uint32_t P_DEF_JITTER = 0x13u, P_DEF_GRADIENT = 0x14u, P_DEF_SCALE = 0x18u, P_JITTER = 0x1Eu, P_CENTERED = 0x1Fu;
constexpr uint32_t P_FONT = 0x20u, P_FIXED = 0x21u, P_GRADIENT = 0x22u, P_COLOR = 0x24u, P_BYTES = 0x2Cu;
constexpr uint32_t SPR_SCALE_X = 0x2Cu, SPR_SCALE_Y = 0x30u, SPR_Z = 0x34u, SPR_BYTES = 0x38u;

// ---- Synthetic regions, disjoint from every macro-bound region and from each other (validated) ---------------

constexpr uint32_t OBJ_BYTES = 0x2000u, VEC_BYTES = 0x100u, MTX_BYTES = 0x400u, MTX_HALF = 0x200u;
constexpr uint32_t STK_BELOW = 0x1000u;  // the stack region's bytes below the top SP
static_assert(MENU_OPERATION_STACK_BYTES > 0 && MENU_OPERATION_STACK_BYTES % 8 == 0 &&
              MENU_OPERATION_STACK_BYTES < STK_BELOW, "the operation bound leaves canaries below it in the stack region");
constexpr uint32_t STK_REGION = 0x2000u, OUT_BYTES = 0x1000u, OUT_HALF = 0x800u, REC_CAP = 4u;
constexpr uint32_t ARG_BYTES = 32u;  // 7 words need 28 bytes, rounded up to 16-byte alignment
constexpr uint32_t ASSET_A = 0x0123u, ASSET_B = 0x0456u, GLYPH_IMAGE = 0x00600040u, FONT_HANDLE = 0x7F0F0001u;
constexpr uint32_t SEED_CUR_ID = 0x7E570000u, SEED_OWNER_ID = 0x7E57F000u, SEED_OFFSET = 0x11u;
constexpr uint32_t MATRIX_WORD = 0x4D545800u;
constexpr uint32_t ZOOMBOX_FLAGS = (1u << 28) | (1u << 30);

uint32_t OBJ = 0u, OPTION = 0u, BOX = 0u, GLYPH = 0u, MODEL9F1 = 0u, IMG_A = 0u, FRAME_A = 0u, IMG_B = 0u;
uint32_t FRAME_B = 0u, COORDS = 0u, OFFSET = 0u, COORDS2 = 0u, VIEWPORT = 0u, NODE = 0u, ALT = 0u, STR2 = 0u;
uint32_t VEC = 0u, REC = 0u, MTX = 0u, STK = 0u, STACK_TOP = 0u, OUT = 0u;

uint32_t UI_MODEL(uint32_t index) { return OBJ + 0x0A00u + 0x40u * index; }

// ---- ABI ----------------------------------------------------------------------------------------------------

enum class FloatMode { fr0, fr1 };
FloatMode float_mode = FloatMode::fr0;
constexpr uint32_t status_fr0 = 0x20000000u;
constexpr uint32_t status_fr1 = 0x24000000u;

std::string mode_tag() { return float_mode == FloatMode::fr0 ? "[FR0]" : "[FR1]"; }

using saved_gpr = gpr recomp_context::*;
using saved_fpr = decltype(recomp_context::f20) recomp_context::*;
const saved_gpr callee_gprs[10] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18,
    &recomp_context::r19, &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r30};
const saved_fpr callee_fprs[12] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22,
    &recomp_context::f23, &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};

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
    for (size_t i = 0u; i < 10u; ++i) context.*callee_gprs[i] = guest_register(0x5EED0010u + uint32_t(i) * 0x101u);
    for (size_t i = 0u; i < 12u; ++i) (context.*callee_fprs[i]).u64 = 0x5EEDF00D00000000ull + uint64_t(i) * 0x10001ull;
}

void require_callee_state_preserved(const recomp_context& c, const recomp_context& before, const std::string& what) {
    for (size_t i = 0u; i < 10u; ++i) {
        require(c.*callee_gprs[i] == before.*callee_gprs[i], what + ": callee-saved GPR #" + std::to_string(i) + " changed");
    }
    for (size_t i = 0u; i < 12u; ++i) {
        require((c.*callee_fprs[i]).u64 == (before.*callee_fprs[i]).u64,
            what + ": callee-saved FPR f" + std::to_string(20u + i) + " changed");
    }
    require(c.r29 == before.r29, what + ": SP was not restored");
    require(c.r31 == before.r31, what + ": RA was not preserved");
    require(c.f_odd == before.f_odd, what + ": odd-FPR pointer mapping changed");
    require(c.mips3_float_mode == before.mips3_float_mode, what + ": float mode changed");
    require(c.status_reg == before.status_reg, what + ": status register changed");
}

// Caller-saved clobber after argument capture, as in the accepted D16 harness.
void clobber(recomp_context* c) {
    gpr* scratch[] = {&c->r1, &c->r2, &c->r3, &c->r4, &c->r5, &c->r6, &c->r7, &c->r8, &c->r9, &c->r10,
                      &c->r11, &c->r12, &c->r13, &c->r14, &c->r15, &c->r24, &c->r25};
    uint32_t n = 0u;
    for (gpr* r : scratch) *r = guest_register(0xC1A0B000u + n++);
    decltype(&c->f0) floats[] = {&c->f0, &c->f1, &c->f2, &c->f3, &c->f4, &c->f5, &c->f6, &c->f7, &c->f8, &c->f9,
        &c->f10, &c->f11, &c->f12, &c->f13, &c->f14, &c->f15, &c->f16, &c->f17, &c->f18, &c->f19};
    for (auto* f : floats) f->u64 = 0x7FF4C1A000000000ull + n++;
    c->hi = guest_register(0xC1A0B0FEu);
    c->lo = guest_register(0xC1A0B0FFu);
}

void ret(recomp_context* c, uint32_t value) { c->r2 = guest_register(value); }
uint32_t arg(gpr value) { return uint32_t(value); }

// ---- Fixture records ----------------------------------------------------------------------------------------

struct CallRecord {
    std::string name;
    std::vector<uint32_t> args;
};

struct DeObs {
    uint32_t buffers, pos[3], rot[3], scale, tr[3], model, sp;
    uint32_t kind, id, cur, skip, pending, ui_active, scope_depth, gated, result;
};

struct Fixture {
    std::vector<CallRecord> calls;
    std::vector<DeObs> de;
    uint32_t de_counter = 0u;
    int32_t glyph_index = 0;
    float step = 0.0f;
    float aspect = 2.0f;
    uint32_t rect_buffers = A_BUFFERS;
    std::array<uint32_t, 6> rect{};
    uint32_t rect_addr = 0u;
    uint32_t rect_captures = 0u;
    bool nest_pending = false;
    bool in_child = false;
    bool nest_done = false;
    std::array<uint32_t, 7> child_args{};
    uint32_t child_r2 = 0u;
    // D20: only the named upper-wrap text case enables the gated zoombox entry28/29/38 recording doubles.
    bool wrap_services = false;
};
Fixture fx;

void note(const char* name, std::vector<uint32_t> args = {}) { fx.calls.push_back({name, std::move(args)}); }

bool in_stack(uint32_t address, uint32_t bytes) {
    return span_in(address, bytes, STACK_TOP - STACK_BYTES, STACK_BYTES + ARG_BYTES);
}

// ---- Lexical words, allowed writes, canaries -------------------------------------------------------------------

const char* const lexical_names[29] = {"draw_depth", "skip_all", "cur_id", "cur_skip", "offset", "uses_bones",
    "root_depth", "scope_depth", "owner.kind", "owner.birth", "owner.view", "owner.phase", "owner.base_attachment",
    "owner.attachments", "owner.own_draw_pending", "owner.id", "scope.box", "scope.box_gate", "scope.model_gated",
    "scope.sprite_buffers", "active.valid", "active.slot", "active.owner", "active.gfx", "active.invocation",
    "active.box", "active.role", "active.cut", "ui.active"};

std::vector<uint32_t> lexical() {
    std::vector<uint32_t> w;
    for (uint32_t offset : {BK_DRAW_DEPTH, BK_SKIP_ALL, BK_CUR_ID, BK_CUR_SKIP, BK_OFFSET, BK_USES_BONES,
                            BK_ROOT_DEPTH, BK_SCOPE_DEPTH}) {
        w.push_back(word(BK + offset));
    }
    for (uint32_t k = 0u; k < 8u; ++k) w.push_back(word(BK + BK_OWNER + 4u * k));
    for (uint32_t k = 0u; k < 4u; ++k) w.push_back(word(SCOPE + 4u * k));
    for (uint32_t k = 0u; k < 8u; ++k) w.push_back(word(MENU + MENU_ACTIVE + 4u * k));
    w.push_back(word(UI + UI_ACTIVE));
    return w;
}

void require_lexical(const std::vector<uint32_t>& before, const std::string& what) {
    const std::vector<uint32_t> after = lexical();
    for (size_t i = 0u; i < after.size(); ++i) {
        require(after[i] == before[i], what + ": lexical " + lexical_names[i] + " is " + hex(after[i]) +
            ", expected restored " + hex(before[i]));
    }
}

struct Range {
    uint32_t begin, bytes;
};
std::vector<Range> allowed;

void require_only_allowed_writes(const std::vector<uint8_t>& before, const std::string& what) {
    for (uint32_t chunk = 0u; chunk < ram_bytes; chunk += 4096u) {
        if (std::memcmp(before.data() + chunk, ram.data() + chunk, 4096u) == 0) continue;
        for (uint32_t i = chunk; i < chunk + 4096u; ++i) {
            if (before[i] == ram[i]) continue;
            const uint32_t address = ram_base + (i ^ 3u);
            bool ok = false;
            for (const Range& r : allowed) {
                if (address - r.begin < r.bytes) {
                    ok = true;
                    break;
                }
            }
            require(ok, what + ": wrote " + hex(address) + " outside every declared mutable port/field/bounded region");
        }
    }
}

constexpr uint8_t stack_canary = 0xA5u;
constexpr uint32_t top_return_address = 0x8000F100u;
constexpr uint32_t nested_return_address = 0x8000F200u;

void arm_stack() {
    for (uint32_t a = STK; a < STK + STK_REGION; ++a) put_byte(a, stack_canary);
}

void require_canaries(const std::string& what) {
    for (uint32_t a = STK; a < STACK_TOP - STACK_BYTES; ++a) {
        require(byte(a) == stack_canary, what + " wrote " + hex(a) + " below the MENU_OPERATION_STACK_BYTES bound");
    }
    for (uint32_t a = STACK_TOP + ARG_BYTES; a < STK + STK_REGION; ++a) {
        require(byte(a) == stack_canary, what + " wrote " + hex(a) + " above the 32-byte top argument area");
    }
}

void require_pattern(uint32_t begin, uint32_t end, uint8_t pattern, const std::string& what) {
    for (uint32_t a = begin; a < end; ++a) {
        require(byte(a) == pattern, what + ": bounded output/matrix canary changed at " + hex(a));
    }
}

// Output and matrix tails beyond the current cursors keep their canaries. Main and alternate buffers each own
// one half of the tested prefix.
void check_canary_tails(const std::string& what) {
    const uint32_t cursor = word(A_BUFFERS), mtx = word(A_BUFFERS + 4u);
    const uint32_t alt_cursor = word(ALT), alt_mtx = word(ALT + 4u);
    require(cursor >= OUT && cursor <= OUT + OUT_HALF && cursor % 8u == 0u, what + ": main Gfx cursor " + hex(cursor));
    require(mtx >= MTX && mtx <= MTX + MTX_HALF && mtx % 8u == 0u, what + ": main Mtx cursor " + hex(mtx));
    require(alt_cursor >= OUT + OUT_HALF && alt_cursor <= OUT + OUT_BYTES, what + ": alternate Gfx cursor");
    require(alt_mtx >= MTX + MTX_HALF && alt_mtx <= MTX + MTX_BYTES, what + ": alternate Mtx cursor");
    require_pattern(cursor, OUT + OUT_HALF, 0xC5u, what);
    require_pattern(alt_cursor, OUT + OUT_BYTES, 0xC5u, what);
    require_pattern(mtx, MTX + MTX_HALF, 0xC6u, what);
    require_pattern(alt_mtx, MTX + MTX_BYTES, 0xC6u, what);
}

using GuestFunction = void (*)(uint8_t*, recomp_context*);

// Top-level o32 word caller:
//   - First four words go in r4..r7.
//   - Words 5..7 go at SP+0x10/+0x14/+0x18.
//   - The top argument area is 32 bytes; canaries sit above it and below STACK_BYTES.
uint32_t call(GuestFunction function, const std::string& name, std::initializer_list<uint32_t> arguments) {
    const std::string what = mode_tag() + " " + name;
    require(arguments.size() <= 7u, what + ": more than seven word arguments");
    arm_stack();
    recomp_context context{};
    configure_float_mode(context);
    seed_callee_saved(context);
    gpr* const registers[4] = {&context.r4, &context.r5, &context.r6, &context.r7};
    uint32_t index = 0u;
    for (uint32_t value : arguments) {
        if (index < 4u) {
            *registers[index] = guest_register(value);
        } else {
            put(STACK_TOP + 0x10u + 4u * (index - 4u), value);
        }
        ++index;
    }
    context.r29 = guest_register(STACK_TOP);
    context.r31 = guest_register(top_return_address);
    const std::vector<uint32_t> lexical_before = lexical();
    const std::vector<uint8_t> before = ram;
    const recomp_context saved = context;
    function(ram.data(), &context);
    require_callee_state_preserved(context, saved, what);
    require_canaries(what);
    require_only_allowed_writes(before, what);
    require_lexical(lexical_before, what);
    check_canary_tails(what);
    return uint32_t(context.r2);
}

// Group 6 child:
//   - Runs a complete actual DF944 in a fresh context.
//   - Retargets the odd-FPR pointer.
//   - childSP = outerSP - 16, with private outgoing homes.
//   - Stack words go at childSP+0x10.
void run_nested(uint8_t* rdram, const recomp_context* outer) {
    const std::string what = mode_tag() + " group6 nested child func_800DF944";
    std::vector<unsigned char> outer_bytes(sizeof(recomp_context));
    std::memcpy(outer_bytes.data(), outer, sizeof(recomp_context));
    const std::vector<uint32_t> lexical_before = lexical();
    const uint32_t outer_sp = uint32_t(outer->r29);
    require(outer_sp == STACK_TOP - DF944_FRAME, what + ": outer DF944 frame is not the measured frame");
    const uint32_t child_sp = outer_sp - 16u;
    // Outer DF944 frame + child outgoing 16 + a complete child: the deepest direct chain rooted at DF944.
    require(child_sp - DF944_STACK >= STACK_TOP - STACK_BYTES,
        what + ": the bounded callback chain exceeds STACK_BYTES");
    recomp_context child = *outer;
    configure_float_mode(child);
    require(child.f_odd != outer->f_odd, what + ": child odd-FPR pointer still targets the outer context");
    seed_callee_saved(child);
    child.r4 = guest_register(fx.child_args[0]);
    child.r5 = guest_register(fx.child_args[1]);
    child.r6 = guest_register(fx.child_args[2]);
    child.r7 = guest_register(fx.child_args[3]);
    put(child_sp + 0x10u, fx.child_args[4]);
    put(child_sp + 0x14u, fx.child_args[5]);
    put(child_sp + 0x18u, fx.child_args[6]);
    child.r29 = guest_register(child_sp);
    child.r31 = guest_register(nested_return_address);
    const recomp_context child_before = child;
    fx.in_child = true;
    candidate::func_800DF944(rdram, &child);
    fx.in_child = false;
    require_callee_state_preserved(child, child_before, what);
    fx.child_r2 = uint32_t(child.r2);
    require(std::memcmp(outer_bytes.data(), outer, sizeof(recomp_context)) == 0, what + ": the live outer context changed");
    require_lexical(lexical_before, what);
    fx.nest_done = true;
}

uint32_t resource_for(uint32_t asset) {
    if (asset == 0x9F1u) return MODEL9F1;
    if (asset == ASSET_A) return IMG_A;
    if (asset == ASSET_B) return IMG_B;
    fail("func_800D674C: unexpected asset " + hex(asset));
}

void require_buffers(uint32_t buffers, const char* name) {
    require(buffers == A_BUFFERS || buffers == ALT, std::string(name) + ": foreign gfx buffers " + hex(buffers));
}

void require_vector(uint32_t vector, const char* name) {
    require(vector == VEC, std::string(name) + ": foreign vector " + hex(vector));
}

}  // namespace

// ---- The 76 original boundaries -----------------------------------------------------------------------------

#define BOUNDARY(name) extern "C" void name([[maybe_unused]] uint8_t* rdram, recomp_context* ctx)
#define FAILING(name) BOUNDARY(name) { (void)ctx; unsupported(#name); }

// Zoombox wrap services (D20). Outside the named upper-wrap text case they fail exactly like the other inactive
// boundaries. Inside it (fx.wrap_services) they are typed recording doubles. Each poisons volatile registers after
// argument capture:
//   - entry29 returns the box's declared s16 +0x1BC (the seeded font 8);
//   - entry28 records the requested font and writes only that declared s16 +0x1BC (the caller restores it);
//   - entry38 records the requested Y only. Its original +0x1B0 store and internal layout helper are not emulated.
// None of them sets identities, ownership, histories or results of a migrated helper.
BOUNDARY(_gczoombox_entrypoint_28) {
    if (!fx.wrap_services) unsupported("_gczoombox_entrypoint_28");
    const uint32_t box = arg(ctx->r4), font = arg(ctx->r5);
    note("_gczoombox_entrypoint_28", {box, font});
    require(box == BOX, "_gczoombox_entrypoint_28: foreign box " + hex(box));
    clobber(ctx);
    put_half(box + 0x1BCu, uint16_t(font));
}

BOUNDARY(_gczoombox_entrypoint_29) {
    if (!fx.wrap_services) unsupported("_gczoombox_entrypoint_29");
    const uint32_t box = arg(ctx->r4);
    require(box == BOX, "_gczoombox_entrypoint_29: foreign box " + hex(box));
    const uint32_t font = uint32_t(int32_t(int16_t(half(box + 0x1BCu))));
    note("_gczoombox_entrypoint_29", {box, font});
    clobber(ctx);
    ret(ctx, font);
}

BOUNDARY(_gczoombox_entrypoint_38) {
    if (!fx.wrap_services) unsupported("_gczoombox_entrypoint_38");
    const uint32_t box = arg(ctx->r4), y = arg(ctx->r5);
    note("_gczoombox_entrypoint_38", {box, y});
    require(box == BOX, "_gczoombox_entrypoint_38: foreign box " + hex(box));
    clobber(ctx);
}
FAILING(_gldbstring_entrypoint_0)
FAILING(_gldbstring_entrypoint_2)
FAILING(_gldialog_entrypoint_0)
FAILING(_glintrosyncDll_entrypoint_5)
FAILING(func_800A8184)
FAILING(func_800A819C)
FAILING(func_800B60C0)
FAILING(func_800B7B38)
FAILING(func_800D35BC)
FAILING(func_800DA298)
FAILING(func_800DC178)
FAILING(func_800E7188)
FAILING(func_800E76A4)
FAILING(func_800E7778)
FAILING(func_8080103C_gcnewoption)
FAILING(gcnewoption_entrypoint_40)
FAILING(mlMtxRotRoll)

// Forwarders: zero extra guest stack. They pass the untouched context and argument slots to the actual body.
BOUNDARY(_gczoombox_entrypoint_2) {
    note("_gczoombox_entrypoint_2");
    candidate::gczoombox_entrypoint_2(rdram, ctx);
}

BOUNDARY(_fxdialog_entrypoint_3) {
    note("_fxdialog_entrypoint_3");
    candidate::fxdialog_entrypoint_3(rdram, ctx);
}

BOUNDARY(_fxdialog_entrypoint_4) {
    note("_fxdialog_entrypoint_4");
    candidate::fxdialog_entrypoint_4(rdram, ctx);
}

// gcnewoption / gczoombox services.
BOUNDARY(func_80800000_gcnewoption) {
    const uint32_t option = arg(ctx->r4), position = arg(ctx->r5);
    note("func_80800000_gcnewoption", {option, position});
    require(option == OPTION && position == 0u, "func_80800000_gcnewoption: unexpected option/position");
    clobber(ctx);
    ret(ctx, 0u);  // the case's fixed identity map
}

BOUNDARY(func_80800E44_gczoombox) {
    const uint32_t box = arg(ctx->r4), buffer = arg(ctx->r5), text = arg(ctx->r6);
    note("func_80800E44_gczoombox", {box, buffer, text});
    require(box == BOX && buffer == BOX + 0x60u && text == BOX, "func_80800E44_gczoombox: unexpected line");
    clobber(ctx);
    put_byte(buffer, 0x41u);
    put_byte(buffer + 1u, 0u);
}

BOUNDARY(func_8080156C_gczoombox) {
    const uint32_t box = arg(ctx->r4), value = arg(ctx->r5);
    note("func_8080156C_gczoombox", {box, value});
    require(box == BOX, "func_8080156C_gczoombox: foreign box");
    clobber(ctx);
}

// Printer default/style services: declared D_80128180 fields only.
BOUNDARY(func_800B7A98) {
    note("func_800B7A98");
    clobber(ctx);
    for (uint32_t k = 0u; k < 4u; ++k) put_byte(A_PRINTER + P_DEF_RGBA + k, 0xFFu);
    put_byte(A_PRINTER + P_DEF_UNK10, 0u);
    put_byte(A_PRINTER + P_DEF_FONT, 0u);
    put_byte(A_PRINTER + P_DEF_FIXED, 0u);
    put_byte(A_PRINTER + P_DEF_JITTER, 0u);
    put_half(A_PRINTER + P_DEF_GRADIENT, 0x8001u);
    put_float(A_PRINTER + P_DEF_SCALE, 1.0f);
}

BOUNDARY(func_800B7B8C) {
    const uint32_t r = arg(ctx->r4), g = arg(ctx->r5), b = arg(ctx->r6);
    note("func_800B7B8C", {r, g, b});
    clobber(ctx);
    put_byte(A_PRINTER + P_DEF_RGBA + 0u, uint8_t(r));
    put_byte(A_PRINTER + P_DEF_RGBA + 1u, uint8_t(g));
    put_byte(A_PRINTER + P_DEF_RGBA + 2u, uint8_t(b));
}

BOUNDARY(func_800B7ADC) {
    const uint32_t value = arg(ctx->r4);
    note("func_800B7ADC", {value});
    clobber(ctx);
    put_byte(A_PRINTER + P_DEF_FONT, uint8_t(value));
}

BOUNDARY(func_800B7B2C) {
    const uint32_t value = arg(ctx->r4);
    note("func_800B7B2C", {value});
    clobber(ctx);
    put_half(A_PRINTER + P_DEF_GRADIENT, uint16_t(value));
}

BOUNDARY(func_800D8FF8) {
    note("func_800D8FF8");
    clobber(ctx);
    ctx->f0.fl = fx.step;
}

// fxdialog placement services: the qualified section-717 fields only.
BOUNDARY(_fxdialog_entrypoint_0) {
    note("_fxdialog_entrypoint_0");
    clobber(ctx);
    put_float(A_PLACEMENT + 0x0u, 0.0f);
    put_float(A_PLACEMENT + 0x4u, 0.0f);
    put(A_PLACEMENT + 0x8u, 0u);
    put(A_PLACEMENT + 0xCu, 0u);
    put_float(A_PLACE_SCALE, 1.0f);
    put_float(A_PLACE_INVERSE, 1.0f);
}

BOUNDARY(_fxdialog_entrypoint_1) {
    const int32_t x = int32_t(arg(ctx->r4)), y = int32_t(arg(ctx->r5));
    note("_fxdialog_entrypoint_1", {uint32_t(x), uint32_t(y)});
    clobber(ctx);
    put_float(A_PLACEMENT + 0x0u, float(x));
    put_float(A_PLACEMENT + 0x4u, float(y));
    put(A_PLACEMENT + 0x8u, uint32_t(x) << 2);
    put(A_PLACEMENT + 0xCu, uint32_t(y) << 2);
}

BOUNDARY(_fxdialog_entrypoint_2) {
    const float scale = ctx->f12.fl;
    note("_fxdialog_entrypoint_2", {fw(scale)});
    require(std::isfinite(scale) && scale != 0.0f, "_fxdialog_entrypoint_2: scale must be finite and nonzero");
    clobber(ctx);
    put_float(A_PLACE_SCALE, scale);
    put_float(A_PLACE_INVERSE, 1.0f / scale);
}

// fxdialog3 / DF944 services.
BOUNDARY(func_801040D0) {
    const uint32_t gfx = arg(ctx->r4);
    note("func_801040D0", {gfx});
    require_buffers(gfx, "func_801040D0");
    clobber(ctx);
    ret(ctx, NODE);
}

BOUNDARY(func_800EFA4C) {
    const uint32_t out = arg(ctx->r4), x = arg(ctx->r5), y = arg(ctx->r6), z = arg(ctx->r7);
    note("func_800EFA4C", {x, y, z});
    require(in_stack(out, 12u), "func_800EFA4C: output outside the guest stack " + hex(out));
    clobber(ctx);
    put(out, x);
    put(out + 4u, y);
    put(out + 8u, z);
}

BOUNDARY(func_800EFD24) {
    const uint32_t out = arg(ctx->r4);
    note("func_800EFD24");
    require(in_stack(out, 12u), "func_800EFD24: output outside the guest stack");
    clobber(ctx);
    put(out, 0u);
    put(out + 4u, 0u);
    put(out + 8u, 0u);
}

BOUNDARY(func_800DFFA0) {
    const uint32_t node = arg(ctx->r4), value = arg(ctx->r5), vector = arg(ctx->r6);
    require(node == NODE && in_stack(vector, 12u), "func_800DFFA0: foreign node/vector");
    note("func_800DFFA0", {node, value, word(vector), word(vector + 4u), word(vector + 8u)});
    clobber(ctx);
}

BOUNDARY(func_800DF41C) {
    const uint32_t node = arg(ctx->r4);
    note("func_800DF41C", {node});
    clobber(ctx);
}

BOUNDARY(func_800DF410) {
    const uint32_t font = arg(ctx->r4);
    note("func_800DF410", {font});
    clobber(ctx);
}

BOUNDARY(func_800D674C) {
    const uint32_t asset = arg(ctx->r4);
    note("func_800D674C", {asset});
    const uint32_t resource = resource_for(asset);
    clobber(ctx);
    ret(ctx, resource);
}

BOUNDARY(func_800E42F0) {
    const uint32_t buffers = arg(ctx->r4), mode = arg(ctx->r5);
    note("func_800E42F0", {buffers, mode});
    require_buffers(buffers, "func_800E42F0");
    clobber(ctx);
}

BOUNDARY(func_800A89F8) {
    note("func_800A89F8");
    clobber(ctx);
    ret(ctx, VIEWPORT);
}

BOUNDARY(func_800A8AF0) {
    const uint32_t viewport = arg(ctx->r4);
    note("func_800A8AF0", {viewport});
    require(viewport == VIEWPORT, "func_800A8AF0: foreign viewport");
    clobber(ctx);
    ctx->f0.fl = fx.aspect;
}

BOUNDARY(func_800DF830) {
    const uint32_t value = arg(ctx->r4);
    note("func_800DF830", {value});
    clobber(ctx);
}

BOUNDARY(func_800DF440) {
    const uint32_t value = arg(ctx->r4);
    note("func_800DF440", {value});
    clobber(ctx);
}

// DE498 boundary:
//   - Prototype arguments: buffers/position/rotation/scale bits in r4..r7, transform/model at callerSP+0x10/+0x14.
//   - It observes the actual guest BK owner, current ID, skip and UI active values, then returns a controlled result.
//   - It never increments groups or impersonates the renderer.
BOUNDARY(func_800DE498) {
    DeObs o{};
    o.buffers = arg(ctx->r4);
    const uint32_t pos = arg(ctx->r5), rot = arg(ctx->r6);
    o.scale = arg(ctx->r7);
    o.sp = arg(ctx->r29);
    const uint32_t tr = word(o.sp + 0x10u);
    o.model = word(o.sp + 0x14u);
    require(in_stack(pos, 12u) && in_stack(rot, 12u) && in_stack(tr, 12u), "func_800DE498: vectors outside the guest stack");
    for (uint32_t k = 0u; k < 3u; ++k) {
        o.pos[k] = word(pos + 4u * k);
        o.rot[k] = word(rot + 4u * k);
        o.tr[k] = word(tr + 4u * k);
    }
    o.kind = word(BK + BK_OWNER);
    o.id = word(BK + BK_OWNER + OWNER_ID);
    o.cur = word(BK + BK_CUR_ID);
    o.skip = word(BK + BK_CUR_SKIP);
    o.pending = word(BK + BK_OWNER + OWNER_PENDING);
    o.ui_active = word(UI + UI_ACTIVE);
    o.scope_depth = word(BK + BK_SCOPE_DEPTH);
    o.gated = word(SCOPE + 8u);
    o.result = 0x0DE40000u + (++fx.de_counter);
    fx.de.push_back(o);
    note("func_800DE498", {o.buffers, o.model});
    if (fx.nest_pending && !fx.in_child) {
        fx.nest_pending = false;
        run_nested(rdram, ctx);
    }
    clobber(ctx);
    ret(ctx, o.result);
}

BOUNDARY(func_800E4640) {
    const uint32_t buffers = arg(ctx->r4);
    note("func_800E4640", {buffers});
    require_buffers(buffers, "func_800E4640");
    clobber(ctx);
}

// Sprite services.
BOUNDARY(func_800E2554) {
    const float sx = ctx->f12.fl, sy = ctx->f14.fl;
    note("func_800E2554", {fw(sx), fw(sy)});
    clobber(ctx);
    put_float(A_SPRITE + SPR_SCALE_X, sx);
    put_float(A_SPRITE + SPR_SCALE_Y, sy);
}

BOUNDARY(func_800E257C) {
    const uint32_t alpha = arg(ctx->r4);
    note("func_800E257C", {alpha});
    clobber(ctx);
}

BOUNDARY(func_800AF5FC) {
    const uint32_t image = arg(ctx->r4), frame = arg(ctx->r5);
    note("func_800AF5FC", {image, frame});
    require((image == IMG_A || image == IMG_B) && frame == 0u, "func_800AF5FC: foreign image/frame");
    clobber(ctx);
    ret(ctx, image == IMG_A ? FRAME_A : FRAME_B);
}

BOUNDARY(func_800E2DF0) {
    note("func_800E2DF0");
    const float scale = wf(word(A_SPRITE + SPR_SCALE_X));
    clobber(ctx);
    ctx->f0.fl = scale;
}

BOUNDARY(func_800E1DF4) {
    const uint32_t buffers = arg(ctx->r4), image = arg(ctx->r5);
    note("func_800E1DF4", {buffers, image});
    require_buffers(buffers, "func_800E1DF4");
    clobber(ctx);
}

BOUNDARY(func_80019CD4) {
    note("func_80019CD4");
    clobber(ctx);
}

BOUNDARY(func_800191F8) {
    const float x = ctx->f12.fl, y = ctx->f14.fl;
    const uint32_t z = arg(ctx->r6);
    note("func_800191F8", {fw(x), fw(y), z});
    clobber(ctx);
}

BOUNDARY(mlMtxScale_xyz) {
    const float x = ctx->f12.fl, y = ctx->f14.fl;
    const uint32_t z = arg(ctx->r6);
    note("mlMtxScale_xyz", {fw(x), fw(y), z});
    clobber(ctx);
}

BOUNDARY(mlMtxApply) {
    const uint32_t mtx = arg(ctx->r4);
    note("mlMtxApply", {mtx});
    require(mtx % 8u == 0u && (mtx == word(A_BUFFERS + 4u) || mtx == word(ALT + 4u)) && span_in(mtx, 64u, MTX, MTX_BYTES),
        "mlMtxApply: matrix outside the bounded matrix region " + hex(mtx));
    clobber(ctx);
    for (uint32_t k = 0u; k < 16u; ++k) put(mtx + 4u * k, MATRIX_WORD + k);
}

BOUNDARY(func_800E2180) {
    const uint32_t buffers = arg(ctx->r4), image = arg(ctx->r5), frame = arg(ctx->r6);
    note("func_800E2180", {buffers, image, frame});
    require_buffers(buffers, "func_800E2180");
    require(image == IMG_A || image == IMG_B, "func_800E2180: foreign image");
    const uint32_t cursor = word(buffers);
    require(cursor % 8u == 0u && span_in(cursor, 8u, OUT, OUT_BYTES), "func_800E2180: cursor outside the tested prefix");
    clobber(ctx);
    put(cursor, 0xDE000000u);
    put(cursor + 4u, image);
    put(buffers, cursor + 8u);
}

BOUNDARY(func_800E22F0) {
    const uint32_t buffers = arg(ctx->r4), image = arg(ctx->r5);
    note("func_800E22F0", {buffers, image});
    clobber(ctx);
}

// Controlled print-buffer vector: header stride/begin/end at 0/4/8, records at REC.
BOUNDARY(vector_new) {
    const uint32_t element = arg(ctx->r4), count = arg(ctx->r5);
    note("vector_new", {element, count});
    require(element == 0x14u, "vector_new: element size is not 0x14");
    clobber(ctx);
    put(VEC, 0x14u);
    put(VEC + 4u, REC);
    put(VEC + 8u, REC);
    put(VEC + 12u, REC_CAP);
    ret(ctx, VEC);
}

BOUNDARY(vector_push_back) {
    const uint32_t pointer = arg(ctx->r4);
    note("vector_push_back", {pointer});
    require(pointer == A_PRINTER && word(pointer) == VEC, "vector_push_back: not D_80128180.entries");
    const uint32_t end = word(VEC + 8u);
    require(end + 0x14u <= REC + REC_CAP * 0x14u, "vector_push_back: controlled capacity exceeded");
    clobber(ctx);
    for (uint32_t k = 0u; k < 0x14u; ++k) put_byte(end + k, 0u);
    put(VEC + 8u, end + 0x14u);
    ret(ctx, end);
}

BOUNDARY(vector_size) {
    const uint32_t vector = arg(ctx->r4);
    note("vector_size", {vector});
    require_vector(vector, "vector_size");
    const uint32_t size = (word(VEC + 8u) - word(VEC + 4u)) / 0x14u;
    clobber(ctx);
    ret(ctx, size);
}

BOUNDARY(vector_begin) {
    const uint32_t vector = arg(ctx->r4);
    note("vector_begin", {vector});
    require_vector(vector, "vector_begin");
    clobber(ctx);
    ret(ctx, word(VEC + 4u));
}

BOUNDARY(vector_end) {
    const uint32_t vector = arg(ctx->r4);
    note("vector_end", {vector});
    require_vector(vector, "vector_end");
    clobber(ctx);
    ret(ctx, word(VEC + 8u));
}

BOUNDARY(vector_clear) {
    const uint32_t vector = arg(ctx->r4);
    note("vector_clear", {vector, word(fx.rect_buffers), word(TEXT + TXT_DRAW_OPEN)});
    require_vector(vector, "vector_clear");
    clobber(ctx);
    put(VEC + 8u, word(VEC + 4u));
}

BOUNDARY(vector_free) {
    const uint32_t vector = arg(ctx->r4);
    note("vector_free", {vector});
    require_vector(vector, "vector_free");
    clobber(ctx);
}

// Traversal style/glyph services.
BOUNDARY(func_800B71F4) {
    const uint32_t gfx = arg(ctx->r4), entry = arg(ctx->r5);
    note("func_800B71F4", {gfx, entry});
    require(span_in(entry, 0x14u, REC, REC_CAP * 0x14u), "func_800B71F4: foreign entry");
    clobber(ctx);
}

// Declared original style into the printer view. TextPrintEntry +6 bitfields are MSB-first:
// font:4, fixedSpacing:1, background:1, jitter:1.
BOUNDARY(func_800B7174) {
    const uint32_t entry = arg(ctx->r4);
    note("func_800B7174", {entry});
    require(span_in(entry, 0x14u, REC, REC_CAP * 0x14u), "func_800B7174: foreign entry");
    const uint16_t bits = half(entry + 6u);
    clobber(ctx);
    put_byte(A_PRINTER + P_FONT, uint8_t(bits >> 12));
    put_byte(A_PRINTER + P_FIXED, uint8_t((bits >> 11) & 1u));
    put_byte(A_PRINTER + P_JITTER, uint8_t((bits >> 9) & 1u));
    put_half(A_PRINTER + P_GRADIENT, half(entry + 4u));
    put_byte(A_PRINTER + P_CENTERED, 0u);
    for (uint32_t k = 0u; k < 4u; ++k) put_byte(A_PRINTER + P_COLOR + k, byte(entry + 0x10u + k));
}

BOUNDARY(func_800D3724) {
    const uint32_t font = arg(ctx->r4);
    note("func_800D3724", {font});
    clobber(ctx);
    ret(ctx, FONT_HANDLE);
}

BOUNDARY(func_800B5FE4) {
    const uint32_t letter = arg(ctx->r4) & 0xFFu;
    note("func_800B5FE4", {letter});
    clobber(ctx);
    ret(ctx, uint32_t(fx.glyph_index));
}

BOUNDARY(func_800E7828) {
    const uint32_t gfx = arg(ctx->r4), color = arg(ctx->r5);
    note("func_800E7828", {gfx, color});
    require_buffers(gfx, "func_800E7828");
    clobber(ctx);
}

BOUNDARY(func_800B5C10) {
    const uint32_t font = arg(ctx->r4), index = arg(ctx->r5), format = arg(ctx->r6), image = arg(ctx->r7);
    note("func_800B5C10", {font, index});
    require(in_stack(format, 4u) && in_stack(image, 4u), "func_800B5C10: outputs outside the guest stack");
    clobber(ctx);
    put(format, 0x40u);
    put(image, GLYPH_IMAGE);
    ret(ctx, GLYPH);
}

// Read-only observation:
//   - Captures the published original rectangle before the real helper retires it.
//   - Never writes it.
BOUNDARY(func_800E7694) {
    note("func_800E7694");
    const uint32_t cursor = word(fx.rect_buffers);
    fx.rect_addr = cursor - 24u;
    for (uint32_t k = 0u; k < 6u; ++k) fx.rect[k] = word(cursor - 24u + 4u * k);
    ++fx.rect_captures;
    clobber(ctx);
}

BOUNDARY(func_800E79E8) {
    const uint32_t gfx = arg(ctx->r4);
    require_buffers(gfx, "func_800E79E8");
    note("func_800E79E8", {gfx, word(gfx)});
    clobber(ctx);
}

BOUNDARY(func_800E7988) {
    const uint32_t gfx = arg(ctx->r4), value = arg(ctx->r5);
    note("func_800E7988", {gfx, value});
    clobber(ctx);
}

BOUNDARY(func_800E7A4C) {
    const uint32_t gfx = arg(ctx->r4);
    require_buffers(gfx, "func_800E7A4C");
    note("func_800E7A4C", {gfx, word(gfx)});
    clobber(ctx);
}

namespace {

// ---- Expectations -------------------------------------------------------------------------------------------

void eq(uint32_t got, uint32_t want, const std::string& what) {
    require(got == want, mode_tag() + " " + what + ": got " + hex(got) + ", expected " + hex(want));
}

void expect_words(uint32_t at, const std::vector<uint32_t>& want, const std::string& what) {
    for (uint32_t i = 0u; i < want.size(); ++i) {
        eq(word(at + 4u * i), want[i], what + " word " + std::to_string(i) + " at " + hex(at + 4u * i));
    }
}

void expect_names(const std::vector<std::string>& want, const std::string& what) {
    bool same = fx.calls.size() == want.size();
    for (size_t i = 0u; same && i < want.size(); ++i) same = fx.calls[i].name == want[i];
    if (same) return;
    std::string got;
    for (const CallRecord& c : fx.calls) got += c.name + " ";
    std::string expected;
    for (const std::string& n : want) expected += n + " ";
    fail(mode_tag() + " " + what + ": original call order differs. got [" + got + "] expected [" + expected + "]");
}

const CallRecord& nth(const std::string& name, size_t k, const std::string& what) {
    size_t seen = 0u;
    for (const CallRecord& c : fx.calls) {
        if (c.name == name && seen++ == k) return c;
    }
    fail(mode_tag() + " " + what + ": no call #" + std::to_string(k) + " of " + name);
}

void expect_args(const std::string& name, size_t k, const std::vector<uint32_t>& want, const std::string& what) {
    const CallRecord& c = nth(name, k, what);
    require(c.args.size() == want.size(), mode_tag() + " " + what + ": " + name + " argument count");
    for (size_t i = 0u; i < want.size(); ++i) {
        eq(c.args[i], want[i], what + " " + name + "#" + std::to_string(k) + " arg " + std::to_string(i));
    }
}

void expect_vec3(const uint32_t* got, float x, float y, float z, const std::string& what) {
    eq(got[0], fw(x), what + " x");
    eq(got[1], fw(y), what + " y");
    eq(got[2], fw(z), what + " z");
}

std::vector<std::string> sprite_names(bool centered) {
    std::vector<std::string> s = {"_fxdialog_entrypoint_4", "func_800E2554", "func_800E257C", "func_800D674C",
        "func_800AF5FC"};
    if (centered) s.push_back("func_800E2DF0");
    s.insert(s.end(), {"func_800E42F0", "func_800E1DF4", "func_800E2DF0", "func_800EFA4C", "func_80019CD4",
        "func_800191F8", "mlMtxApply", "func_800E2180", "func_800E22F0", "func_800E4640"});
    return s;
}

std::vector<std::string> chain_names(bool new_vector, int sprites) {
    std::vector<std::string> s = {"func_80800000_gcnewoption", "_gczoombox_entrypoint_2", "func_800B7A98",
        "func_800B7B8C", "func_800B7ADC", "func_80800E44_gczoombox"};
    if (new_vector) s.push_back("vector_new");
    s.insert(s.end(), {"vector_push_back", "func_800D8FF8", "_fxdialog_entrypoint_0", "_fxdialog_entrypoint_1",
        "_fxdialog_entrypoint_2", "_fxdialog_entrypoint_3", "func_801040D0", "func_800EFA4C", "func_800DFFA0",
        "func_800DF41C", "func_800DF410", "func_800D674C", "func_800E42F0", "func_800EFA4C", "func_800EFA4C",
        "func_800EFA4C", "func_800DF830", "func_800DF440", "func_800DE498", "func_800E4640",
        "func_8080156C_gczoombox"});
    const std::vector<std::string> first = sprite_names(true);
    s.insert(s.end(), first.begin(), first.end());
    if (sprites == 2) {
        const std::vector<std::string> second = sprite_names(false);
        s.insert(s.end(), second.begin(), second.end());
    }
    return s;
}

std::vector<std::string> text_names(bool glyph) {
    std::vector<std::string> s = {"vector_size", "func_800E79E8", "func_800E7988", "vector_begin", "vector_end",
        "func_800D3724", "func_800B71F4", "func_800B7174", "func_800B5FE4"};
    if (glyph) s.insert(s.end(), {"func_800E7828", "func_800B5C10", "func_800E7694"});
    s.insert(s.end(), {"func_800E7A4C", "vector_clear", "func_800B7A98"});
    return s;
}

std::vector<std::string> ui_names(bool offset, bool widescreen) {
    std::vector<std::string> s = {"func_800E42F0", "func_800EFA4C"};
    if (widescreen) s.insert(s.end(), {"func_800A89F8", "func_800A8AF0"});
    s.push_back("func_800EFA4C");
    s.push_back(offset ? "func_800EFA4C" : "func_800EFD24");
    s.insert(s.end(), {"func_800DF830", "func_800DF440", "func_800DE498", "func_800E4640"});
    return s;
}

// Published word contracts (bk_text.inc, bk_pipeline.c, RT64 macros, original sprite words).
std::vector<uint32_t> open_words(uint32_t at) {
    return {0xDE010000u, at + 88u, 0x028001E0u, 0x01FF0000u, 0x028001E0u, 0x01FF0000u,
        0x3ACCCCCDu, 0u, 0u, 0u, 0u, 0x3B088889u, 0u, 0u, 0u, 0u, 0x3F800000u, 0u, 0u, 0u, 0u, 0x3F800000u,
        0x64000015u, 0u, 0xDC080008u, at + 8u, 0x6400001Du, 0u, 0x6400000Cu, 0x30230000u, 0x00200003u, 0u,
        0x64000030u, 7u, 0u, at + 24u, 0x64000029u, 0u, 0xD9F0F9FEu, 0x00200004u};
}

std::vector<uint32_t> close_words() {
    return {0x6400002Au, 0u, 0x6400000Du, 0x101u, 0x6400001Eu, 0u, 0x64000016u, 0u};
}

// One I8 8x8 glyph load: SetTextureImage, SetTile(load), LoadSync, LoadTile, PipeSync, SetTile(render),
// SetTileSize.
std::vector<uint32_t> texture_words() {
    return {0xFD880007u, GLYPH_IMAGE + 0x80000000u, 0xF5880200u, 0x07080200u, 0xE6000000u, 0u, 0xF4000000u,
        0x0701C01Cu, 0xE7000000u, 0u, 0xF5880200u, 0x00080200u, 0xF2000000u, 0x0001C01Cu};
}

std::vector<uint32_t> glyph_words(uint32_t at, uint32_t flags, const std::array<uint32_t, 4>& xy,
                                  const std::array<uint32_t, 4>& st) {
    std::vector<uint32_t> w = {0xDE010000u, at + 72u};
    for (uint32_t k = 0u; k < 4u; ++k) {
        w.insert(w.end(), {xy[k], 0u, st[k], 0xFFFFFFFFu});
    }
    w.insert(w.end(), {0xDA380002u, FLOATS, 0x6400000Cu, 0x30200000u, flags, 0u, 0xE3000C00u, 0x00080000u,
        0x01004008u, at + 8u, 0x07000206u, 0x00000604u, 0xE3000C00u, 0u, 0x6400000Du, 1u, 0xD8380002u, 64u});
    return w;
}

const std::array<uint32_t, 6> RECT_NORMAL = {0xE4080020u, 0x00060000u, 0xE1000000u, 0u, 0xF1000000u, 0x04000400u};
const std::array<uint32_t, 6> RECT_CLIPPED = {0xE4008020u, 0u, 0xE1000000u, 0x00C00000u, 0xF1000000u, 0x04000400u};
const std::array<uint32_t, 6> RECT_MOVED = {0xE4084020u, 0x00064000u, 0xE1000000u, 0u, 0xF1000000u, 0x04000400u};
const std::array<uint32_t, 4> XY_NORMAL = {0xFDE001E0u, 0xFE0001E0u, 0xFDE001C0u, 0xFE0001C0u};
const std::array<uint32_t, 4> ST_NORMAL = {0u, 0x02000000u, 0x00000200u, 0x02000200u};
const std::array<uint32_t, 4> XY_CLIPPED = {0xFD8001E0u, 0xFD8801E0u, 0xFD8001C0u, 0xFD8801C0u};
const std::array<uint32_t, 4> ST_CLIPPED = {0x01800000u, 0x02000000u, 0x01800200u, 0x02000200u};

void expect_sprite(uint32_t at, uint32_t mtx, uint32_t image, bool owned, uint32_t flags, const std::string& what) {
    if (owned) {
        expect_words(at, {0xDA380002u, mtx, 0x6400000Cu, 0x30000100u, flags, 0u, 0xDE000000u, image, 0xD8380002u,
            0x40u, 0x6400000Du, 1u}, what + " owned sprite MTX/group/draw/pop/group-pop");
    } else {
        expect_words(at, {0xDA380002u, mtx, 0xDE000000u, image, 0xD8380002u, 0x40u}, what + " refused sprite original words");
    }
    for (uint32_t k = 0u; k < 16u; ++k) eq(word(mtx + 4u * k), MATRIX_WORD + k, what + " applied matrix");
}

void expect_sprite_args(size_t k, uint32_t alpha, uint32_t asset, uint32_t image, float tx, float ty, uint32_t mtx,
                        const std::string& what) {
    expect_args("func_800E2554", k, {fw(1.0f), fw(1.0f)}, what);
    expect_args("func_800E257C", k, {alpha}, what);
    expect_args("func_800D674C", k + 1u, {asset}, what);
    expect_args("func_800AF5FC", k, {image, 0u}, what);
    expect_args("func_800E42F0", k + 1u, {A_BUFFERS, 0u}, what);
    expect_args("func_800E1DF4", k, {A_BUFFERS, image}, what);
    expect_args("func_800EFA4C", k + 4u, {fw(tx), fw(ty), fw(0.5f)}, what);
    expect_args("func_800191F8", k, {fw(tx), fw(ty), fw(0.5f)}, what);
    expect_args("mlMtxApply", k, {mtx}, what);
    expect_args("func_800E2180", k, {A_BUFFERS, image, 0u}, what);
    expect_args("func_800E22F0", k, {A_BUFFERS, image}, what);
    expect_args("func_800E4640", k + 1u, {A_BUFFERS}, what);
}

void expect_menu_model(const DeObs& o, uint32_t skip, const std::string& what) {
    eq(o.kind, 4u, what + " DE498 BK owner kind MENU");
    eq(o.id, 0x30000000u, what + " DE498 owner id");
    eq(o.cur, 0x30000000u, what + " DE498 current transform id");
    eq(o.skip, skip, what + " DE498 skip interpolation");
    eq(o.pending, 0u, what + " DE498 own_draw_pending");
    eq(o.ui_active, 0u, what + " DE498 UI active");
    eq(o.scope_depth, 1u, what + " DE498 scope depth");
    eq(o.gated, 1u, what + " DE498 model_gated");
    eq(o.model, MODEL9F1, what + " DE498 model");
    eq(o.buffers, A_BUFFERS, what + " DE498 buffers");
    expect_vec3(o.pos, -608.0f, 456.0f, -10.0f, what + " DE498 position");
    expect_vec3(o.rot, 0.0f, 0.0f, 0.0f, what + " DE498 rotation");
    eq(o.scale, fw(4.0f), what + " DE498 scale");
    expect_vec3(o.tr, 0.0f, -24.0f, 0.0f, what + " DE498 transform");
}

void expect_ui_owned(const DeObs& o, uint32_t id, uint32_t cut, const std::string& what) {
    eq(o.kind, 4u, what + " UI owner kind MENU");
    eq(o.id, id, what + " UI owner id");
    eq(o.cur, id, what + " UI current id");
    eq(o.skip, cut & 1u, what + " UI cut skip");
    eq(o.pending, cut >> 1, what + " UI own_draw_pending");
    eq(o.ui_active, 1u, what + " UI active during DE498");
    eq(o.scope_depth, 1u, what + " UI scope depth");
    eq(o.gated, 0u, what + " UI not menu gated");
}

void expect_ui_refused(const DeObs& o, uint32_t kind, const std::string& what) {
    eq(o.kind, kind, what + " refused owner kind");
    eq(o.id, SEED_OWNER_ID, what + " refused owner id unchanged");
    eq(o.cur, SEED_CUR_ID, what + " refused current id unchanged");
    eq(o.ui_active, 0u, what + " refused UI inactive");
}

uint32_t slot_word(uint32_t slot, uint32_t field) { return word(MENU + 4u + 20u * slot + 4u * field); }

void expect_slot(uint32_t frame, uint32_t draws, uint32_t fresh, uint32_t emitted, const std::string& what) {
    eq(slot_word(0u, 0u), OPTION, what + " menu slot owner");
    eq(slot_word(0u, 1u), frame, what + " menu slot frame");
    eq(slot_word(0u, 2u), draws, what + " menu slot draws");
    eq(slot_word(0u, 3u), fresh, what + " menu slot fresh");
    eq(slot_word(0u, 4u), emitted, what + " menu slot emitted");
}

std::vector<uint32_t> ui_entries() {
    std::vector<uint32_t> w;
    for (uint32_t a = UI + UI_ENTRIES; a < UI + UI_VIEW; a += 4u) w.push_back(word(a));
    return w;
}

void expect_ui_entry(uint32_t slot, uint32_t model, uint32_t frame, uint32_t count, const std::string& what) {
    const uint32_t base = UI + UI_ENTRIES + UI_ENTRY * slot;
    eq(word(base), model, what + " UI entry model");
    eq(word(base + 4u), frame, what + " UI entry frame");
    eq(word(base + 8u), count, what + " UI entry count");
}

// ---- Case setup: public preconditions and authored synthetic inputs only ------------------------------------

struct Setup {
    bool camera = true;
    uint32_t raw = 10u;
    bool crossfade = false;
    int16_t box_x = 0;
    uint32_t scope_depth = 0u;
};

void write_objects(const Setup& s) {
    for (uint32_t a = OBJ; a < OBJ + OBJ_BYTES; ++a) put_byte(a, 0u);
    for (uint32_t a = VEC; a < VEC + VEC_BYTES; ++a) put_byte(a, 0u);
    put_half(OPTION + 0x000u, 2u);
    put_half(OPTION + 0x002u, 1u);
    put_float(OPTION + 0x014u, 10.0f);
    put(OPTION + 0x020u, 0u);
    put_half(OPTION + 0x034u, 0x0BADu);
    put(OPTION + 0x03Cu, BOX);
    put_float(OPTION + 0x080u, 10.0f);
    put_half(OPTION + 0x256u, 0u);
    put_byte(BOX + 0x000u, 0x41u);
    put_half(BOX + 0x140u, uint16_t(ASSET_A));
    put_half(BOX + 0x142u, uint16_t(ASSET_B));
    put_byte(BOX + 0x171u, 1u);
    put_half(BOX + 0x172u, 0u);
    put_byte(BOX + 0x176u, 2u);
    put_float(BOX + 0x1A4u, 4.0f);
    put_half(BOX + 0x1ACu, 255u);
    put_half(BOX + 0x1AEu, uint16_t(s.box_x));
    put_half(BOX + 0x1B0u, 0u);
    for (uint32_t k = 0u; k < 3u; ++k) put_byte(BOX + 0x1B4u + k, 0xFFu);
    put_byte(BOX + 0x1B7u, s.crossfade ? 2u : 0u);
    put_byte(BOX + 0x1B8u, s.crossfade ? uint8_t(0xFDu) : 0u);
    put_byte(BOX + 0x1B9u, 1u);
    put_byte(BOX + 0x1BAu, 1u);
    put_half(BOX + 0x1BCu, 8u);
    put_float(BOX + 0x1C0u, 0.25f);
    put_byte(BOX + 0x1CFu, 0u);
    put_float(BOX + 0x1DCu, 1.0f);
    put(BOX + 0x1E4u, ZOOMBOX_FLAGS | (s.crossfade ? (1u << 13) : 0u));
    put_float(BOX + 0x1E8u, 1.0f);
    put_float(BOX + 0x1ECu, 1.0f);
    for (uint32_t k = 0u; k < 4u; ++k) put_byte(GLYPH + k, 8u);
    for (uint32_t k = 0u; k < 4u; ++k) put(MODEL9F1 + 4u * k, 0x9F100000u + k);
    for (uint32_t i = 1u; i <= 9u; ++i) put(UI_MODEL(i), 0x0D100000u + i);
    for (uint32_t image : {IMG_A, IMG_B}) {
        put_half(image + 4u, 32u);
        put_half(image + 6u, 32u);
        put_half(image + 8u, 8u);
        put_half(image + 0xAu, 8u);
    }
    put_half(FRAME_B, 3u);
    put_half(FRAME_B + 2u, 5u);
    put_float(COORDS, 10.0f);
    put_float(COORDS + 4u, 20.0f);
    put_float(OFFSET, 1.0f);
    put_float(OFFSET + 4u, 2.0f);
    put_float(COORDS2, 30.0f);
    put_float(COORDS2 + 4u, 40.0f);
    put(VIEWPORT, 0x56500001u);
    put(NODE, 0x4E0D0001u);
    put_byte(STR2, 0x41u);
}

void setup(const Setup& s) {
    ram = pristine;
    rdram_ptr = ram.data();
    fx = Fixture{};
    section_storage[MENU_OPERATION_FXDIALOG_SECTION] = int32_t(SECTION717);
    const uint32_t control = CAMERA + CAM_CONTROL;
    put(control + CAM_ACTIVE, s.camera ? 1u : 0u);
    put(control + CAM_LATCH, 0u);
    put(control + CAM_MAIN_BASE, CAMERA_MAIN);
    put(control + CAM_MAIN_BEGIN, CAMERA_MAIN);
    put(control + CAM_MAIN_END, CAMERA_REDIRECTED);
    put(A_REDIRECT, 0u);
    put(BK + BK_FRAMES, s.raw);
    put(BK + BK_DRAW_DEPTH, 0u);
    put(BK + BK_ROOT_DEPTH, 0u);
    put(BK + BK_SCOPE_DEPTH, s.scope_depth);
    put(BK + BK_SKIP_ALL, 0u);
    put(BK + BK_USES_BONES, 0u);
    put(BK + BK_CUR_SKIP, 0u);
    put(BK + BK_CUR_ID, SEED_CUR_ID);
    put(BK + BK_OFFSET, SEED_OFFSET);
    // Distinctive outer lexical words. owner.kind stays NONE as the admission precondition.
    const uint32_t owner[8] = {0u, 0x0B1A0001u, 2u, 3u, 1u, 3u, 1u, SEED_OWNER_ID};
    for (uint32_t k = 0u; k < 8u; ++k) put(BK + BK_OWNER + 4u * k, owner[k]);
    const uint32_t scope[4] = {0x80EEEE00u, 0x5Au, 0u, 0x80EEEE08u};
    for (uint32_t k = 0u; k < 4u; ++k) put(SCOPE + 4u * k, scope[k]);
    const uint32_t active[8] = {0u, 2u, 0x80EEE000u, 0x80EEE008u, 1u, 9u, 3u, 1u};
    for (uint32_t k = 0u; k < 8u; ++k) put(MENU + MENU_ACTIVE + 4u * k, active[k]);
    put_half(A_FB_WIDTH, 320u);
    put_half(A_FB_HEIGHT, 240u);
    put_half(A_WIDESCREEN, 0u);
    put(A_BG_COLOR, 0x10203040u);
    for (uint32_t a = A_PRINTER; a < A_PRINTER + P_BYTES; ++a) put_byte(a, 0u);
    put_half(A_PRINTER + P_GRADIENT, 0x8001u);
    for (uint32_t a = A_SPRITE; a < A_SPRITE + SPR_BYTES; ++a) put_byte(a, 0u);
    put_float(A_SPRITE + SPR_SCALE_X, 1.0f);
    put_float(A_SPRITE + SPR_SCALE_Y, 1.0f);
    put_float(A_SPRITE + SPR_Z, 0.5f);
    for (uint32_t k = 0u; k < 6u; ++k) put(A_PLACEMENT + 4u * k, 0x5EED0290u + k);
    for (uint32_t a = OUT; a < OUT + OUT_BYTES; ++a) put_byte(a, 0xC5u);
    for (uint32_t a = MTX; a < MTX + MTX_BYTES; ++a) put_byte(a, 0xC6u);
    write_objects(s);
    put(A_BUFFERS, OUT);
    put(A_BUFFERS + 4u, MTX);
    put(ALT, OUT + OUT_HALF);
    put(ALT + 4u, MTX + MTX_HALF);
}

void run_option(const std::string& what) {
    fx.calls.clear();
    fx.de.clear();
    call(candidate::gcnewoption_entrypoint_1, what + " gcnewoption_entrypoint_1", {OPTION, A_BUFFERS});
}

void submit(const std::string& what) {
    fx.calls.clear();
    call(candidate::tooie_menu_submit_current, what + " tooie_menu_submit_current", {});
    require(fx.calls.empty(), what + ": submission made an original call");
}

void traverse(uint32_t buffers, const std::string& what) {
    fx.calls.clear();
    fx.rect_buffers = buffers;
    fx.rect_captures = 0u;
    call(candidate::func_800B7448, what + " func_800B7448", {buffers});
}

void expect_text_exit(const std::string& what) {
    eq(word(TEXT + TXT_COUNT), 0u, what + " text count cleared at common exit");
    eq(word(TEXT + TXT_DRAW_OPEN), 0u, what + " draw_open cleared");
    eq(word(TEXT + TXT_BUFFERS), 0u, what + " buffers cleared");
    eq(word(TEXT + TXT_LEFT), 0u, what + " left cleared");
    eq(word(TEXT + TXT_DRAW_BASE), 0u, what + " draw_base cleared");
    eq(word(TEXT + TXT_DRAW_GLYPH), 0u, what + " draw_glyph cleared");
    eq(word(VEC + 8u), word(VEC + 4u), what + " vector cleared");
}

void check_converted(uint32_t c, uint32_t flags, const std::array<uint32_t, 6>& rect, const std::array<uint32_t, 4>& xy,
                     const std::array<uint32_t, 4>& st, const std::string& what) {
    expect_names(text_names(true), what);
    expect_words(c, open_words(c), what + " projection open (160 bytes)");
    expect_words(c + 160u, texture_words(), what + " I8 texture commands (56 bytes)");
    expect_words(c + 216u, {0u, 0u, 0u, 0u, 0u, 0u}, what + " retired original rectangle (24 bytes)");
    expect_words(c + 240u, glyph_words(c + 240u, flags, xy, st), what + " converted quad (144 bytes)");
    expect_words(c + 384u, close_words(), what + " balanced close (32 bytes)");
    eq(word(A_BUFFERS), c + 416u, what + " cursor after 416 output bytes");
    eq(fx.rect_captures, 1u, what + " published rectangle observations");
    eq(fx.rect_addr, c + 216u, what + " published rectangle address");
    for (uint32_t k = 0u; k < 6u; ++k) eq(fx.rect[k], rect[k], what + " published original rectangle word " + std::to_string(k));
    eq(word(TEXT + TXT_SPENT), 336u, what + " spent");
    eq(word(TEXT + TXT_WIDTH), 320u, what + " width");
    eq(word(TEXT + TXT_HEIGHT), 240u, what + " height");
    expect_text_exit(what);
    expect_args("func_800E79E8", 0u, {A_BUFFERS, c}, what);
    expect_args("func_800E7988", 0u, {A_BUFFERS, 0u}, what);
    expect_args("vector_size", 0u, {VEC}, what);
    expect_args("func_800D3724", 0u, {8u}, what);
    expect_args("func_800B71F4", 0u, {A_BUFFERS, REC}, what);
    expect_args("func_800B7174", 0u, {REC}, what);
    expect_args("func_800B5FE4", 0u, {0x41u}, what);
    expect_args("func_800E7828", 0u, {A_BUFFERS, A_PRINTER_COLOR}, what);
    expect_args("func_800B5C10", 0u, {8u, 0u}, what);
    expect_args("func_800E7A4C", 0u, {A_BUFFERS, c + 416u}, what);
    expect_args("vector_clear", 0u, {VEC, c + 416u, 0u}, what + " (vector_clear after close)");
}

void check_original(uint32_t c, const std::array<uint32_t, 6>& rect, uint32_t buffers, const std::string& what) {
    expect_names(text_names(true), what);
    expect_words(c, texture_words(), what + " original texture commands");
    expect_words(c + 56u, std::vector<uint32_t>(rect.begin(), rect.end()), what + " original rectangle kept");
    eq(word(buffers), c + 80u, what + " cursor after 80 original bytes");
    eq(fx.rect_captures, 1u, what + " published rectangle observations");
    eq(fx.rect_addr, c + 56u, what + " published rectangle address");
    expect_text_exit(what);
    expect_args("func_800E79E8", 0u, {buffers, c}, what);
    expect_args("vector_clear", 0u, {VEC, c + 80u, 0u}, what);
}

// ---- Group 1 --------------------------------------------------------------------------------------------------

void group1() {
    const std::string g = "group1";
    Setup s;
    setup(s);
    const uint32_t c0 = word(A_BUFFERS), m0 = word(A_BUFFERS + 4u);
    const uint32_t groups0 = word(BK + BK_GROUPS), roots0 = word(BK + BK_ROOT_GROUPS);
    const uint32_t generation = word(TEXT + TXT_GENERATION);
    const std::string a = g + " frame A";
    run_option(a);
    expect_names(chain_names(true, 1), a);
    require(fx.de.size() == 1u, a + ": one model DE498 expected");
    expect_menu_model(fx.de[0], 1u, a);
    expect_args("func_80800000_gcnewoption", 0u, {OPTION, 0u}, a);
    expect_args("func_800B7B8C", 0u, {255u, 255u, 255u}, a);
    expect_args("func_800B7ADC", 0u, {8u}, a);
    expect_args("func_80800E44_gczoombox", 0u, {BOX, BOX + 0x60u, BOX}, a);
    expect_args("vector_new", 0u, {0x14u, 8u}, a);
    expect_args("vector_push_back", 0u, {A_PRINTER}, a);
    expect_args("_fxdialog_entrypoint_1", 0u, {0u, 0u}, a);
    expect_args("_fxdialog_entrypoint_2", 0u, {fw(1.0f)}, a);
    expect_args("func_801040D0", 0u, {A_BUFFERS}, a);
    expect_args("func_800EFA4C", 0u, {fw(7.0f), 0u, 0u}, a);
    expect_args("func_800DFFA0", 0u, {NODE, 0x2Au, fw(7.0f), 0u, 0u}, a);
    expect_args("func_800DF41C", 0u, {NODE}, a);
    expect_args("func_800DF410", 0u, {8u}, a);
    expect_args("func_800D674C", 0u, {0x9F1u}, a);
    expect_args("func_800E42F0", 0u, {A_BUFFERS, 0u}, a);
    expect_args("func_800EFA4C", 1u, {fw(-608.0f), fw(456.0f), fw(-10.0f)}, a);
    expect_args("func_800EFA4C", 2u, {0u, 0u, 0u}, a);
    expect_args("func_800EFA4C", 3u, {0u, fw(-24.0f), 0u}, a);
    expect_args("func_800DF830", 0u, {0u}, a);
    expect_args("func_800DF440", 0u, {0u}, a);
    expect_args("func_800E4640", 0u, {A_BUFFERS}, a);
    expect_args("func_8080156C_gczoombox", 0u, {BOX, 0u}, a);
    expect_sprite_args(0u, 8u, ASSET_A, IMG_A, -624.0f, 472.0f, m0, a);
    eq(word(A_BUFFERS), c0 + 48u, a + " one owned sprite consumes 48 output bytes");
    eq(word(A_BUFFERS + 4u), m0 + 64u, a + " one matrix");
    expect_sprite(c0, m0, IMG_A, true, 1u, a);
    eq(word(BK + BK_GROUPS), groups0 + 1u, a + " real group count");
    eq(word(BK + BK_ROOT_GROUPS), roots0, a + " root groups");
    expect_slot(11u, 1u, 1u, 1u, a);
    eq(word(TEXT + TXT_COUNT), 1u, a + " owned text rows");
    expect_words(TEXT + TXT_OWNERS, {0u, 10u, generation, BOX + 0x60u, 0x001C0004u, 0x30200000u, 1u}, a + " text owner");
    expect_words(TEXT + TXT_PENDING_BASE, {0u, 0u, 0u}, a + " text scope closed");
    eq(word(REC), 0x001C0004u, a + " record x/y");
    eq(half(REC + 4u), 0x8001u, a + " record gradientY");
    eq(word(REC + 8u), fw(1.0f), a + " record scale");
    eq(word(REC + 0xCu), BOX + 0x60u, a + " record string");
    eq(word(REC + 0x10u), 0xFFFFFFFFu, a + " record rgba");
    eq(half(BOX + 0x1ACu), 239u, a + " box alpha after the selected fade path");
    eq(word(BOX + 0x1E8u), fw(1.0f), a + " box phase with step 0");
    eq(word(BOX + 0x1E4u), ZOOMBOX_FLAGS, a + " box flags");
    expect_words(A_PLACEMENT, {0u, 0u, 0u, 0u, fw(1.0f), fw(1.0f)}, a + " fxdialog placement");
    submit(a);
    eq(slot_word(0u, 3u), 0u, a + " actual submission commits fresh 1->0");

    const std::string b = g + " frame B";
    put(BK + BK_FRAMES, 11u);
    const uint32_t c1 = word(A_BUFFERS), m1 = word(A_BUFFERS + 4u);
    run_option(b);
    expect_names(chain_names(false, 1), b);
    require(fx.de.size() == 1u, b + ": one model DE498 expected");
    expect_menu_model(fx.de[0], 0u, b);
    expect_sprite(c1, m1, IMG_A, true, 0x02008AADu, b + " cut0 group flags");
    expect_sprite(c0, m0, IMG_A, true, 1u, b + " prior frame output retained");
    eq(word(A_BUFFERS), c1 + 48u, b + " cursor");
    eq(word(BK + BK_GROUPS), groups0 + 2u, b + " groups");
    expect_slot(12u, 1u, 0u, 1u, b);
    expect_words(TEXT + TXT_OWNERS, {1u, 11u, generation, BOX + 0x60u, 0x001C0004u, 0x30200000u, 0u}, b + " text owner");
    eq(half(BOX + 0x1ACu), 223u, b + " box alpha");

    const std::string x = g + " crossfade";
    Setup cf;
    cf.crossfade = true;
    setup(cf);
    const uint32_t groups2 = word(BK + BK_GROUPS);
    run_option(x);
    expect_names(chain_names(true, 2), x);
    expect_menu_model(fx.de[0], 1u, x);
    expect_sprite_args(0u, 6u, ASSET_A, IMG_A, -616.0f, 484.0f, MTX, x + " source sprite (centered)");
    expect_sprite_args(1u, 2u, ASSET_B, IMG_B, -604.0f, 452.0f, MTX + 64u, x + " target sprite (frame offset)");
    expect_sprite(OUT, MTX, IMG_A, true, 1u, x + " source");
    expect_sprite(OUT + 48u, MTX + 64u, IMG_B, true, 1u, x + " target, same component");
    eq(word(A_BUFFERS), OUT + 96u, x + " cursor");
    eq(word(A_BUFFERS + 4u), MTX + 128u, x + " matrices");
    eq(word(BK + BK_GROUPS), groups2 + 2u, x + " two balanced groups");
    expect_slot(11u, 1u, 1u, 1u, x);
    eq(half(BOX + 0x1ACu), 239u, x + " box alpha");
}

// ---- Group 2 --------------------------------------------------------------------------------------------------

void group2() {
    const std::string a = "group2 camera inactive";
    Setup s;
    s.camera = false;
    setup(s);
    const uint32_t groups0 = word(BK + BK_GROUPS);
    const std::vector<uint32_t> ui0 = ui_entries();
    run_option(a);
    expect_names(chain_names(true, 1), a);
    require(fx.de.size() == 1u, a + ": model DE498 still runs");
    expect_menu_model(fx.de[0], 1u, a + " (fxdialog3 gate/token are not camera gated)");
    eq(word(TEXT + TXT_COUNT), 0u, a + " text ownership refused");
    expect_sprite(OUT, MTX, IMG_A, false, 0u, a);
    eq(word(A_BUFFERS), OUT + 24u, a + " refused sprite consumes the original 24 bytes");
    eq(word(A_BUFFERS + 4u), MTX + 64u, a + " matrix");
    eq(word(BK + BK_GROUPS), groups0, a + " no group");
    expect_slot(11u, 1u, 1u, 0u, a);
    require(ui_entries() == ui0, a + ": UI history absorbed the menu draw");
    submit(a);
    eq(slot_word(0u, 3u), 1u, a + " submission leaves fresh 1");

    const std::string b = "group2 scope capacity";
    Setup q;
    q.scope_depth = 8u;
    setup(q);
    const uint32_t overflow0 = word(BK + BK_SCOPE_OVERFLOW), groups1 = word(BK + BK_GROUPS);
    run_option(b);
    expect_names(chain_names(true, 1), b);
    require(fx.de.size() == 1u, b + ": model DE498 still runs");
    const DeObs& o = fx.de[0];
    eq(o.kind, 0u, b + " model token refused");
    eq(o.id, SEED_OWNER_ID, b + " owner id");
    eq(o.cur, SEED_CUR_ID, b + " current id");
    eq(o.gated, 1u, b + " still menu gated");
    eq(o.ui_active, 0u, b + " UI did not take the gated menu draw");
    eq(o.scope_depth, 8u, b + " scope depth");
    eq(word(BK + BK_SCOPE_OVERFLOW), overflow0 + 2u, b + " model and sprite capacity diagnostics");
    expect_sprite(OUT, MTX, IMG_A, false, 0u, b);
    eq(word(A_BUFFERS), OUT + 24u, b + " cursor");
    eq(word(BK + BK_GROUPS), groups1, b + " no group");
    expect_slot(11u, 1u, 1u, 0u, b);
    require(ui_entries() == std::vector<uint32_t>(UI_VIEW / 4u - 2u, 0u), b + ": UI history absorbed the menu draw");
    // The actual text scope consults camera/owner/draw/root, not BK scope capacity.
    eq(word(TEXT + TXT_COUNT), 1u, b + " text row owned");
    submit(b);
    eq(slot_word(0u, 3u), 1u, b + " submission leaves fresh 1");
}

// ---- Group 3 --------------------------------------------------------------------------------------------------

void group3() {
    const std::string g = "group3";
    Setup s;
    setup(s);
    run_option(g + " frame A option");
    const uint32_t c1 = word(A_BUFFERS);
    eq(c1, OUT + 48u, g + " cursor after option");
    traverse(A_BUFFERS, g + " frame A");
    check_converted(c1, 1u, RECT_NORMAL, XY_NORMAL, ST_NORMAL, g + " fresh traversal");
    expect_sprite(OUT, MTX, IMG_A, true, 1u, g + " prior sprite output retained");
    submit(g);
    put(BK + BK_FRAMES, 11u);
    run_option(g + " frame B option");
    const uint32_t c2 = word(A_BUFFERS);
    eq(c2, c1 + 416u + 48u, g + " frame B cursor");
    traverse(A_BUFFERS, g + " frame B");
    check_converted(c2, 0x0240AAA9u, RECT_NORMAL, XY_NORMAL, ST_NORMAL, g + " continued traversal");

    Setup k;
    k.box_x = -30;
    setup(k);
    run_option(g + " clipped option");
    eq(word(TEXT + TXT_OWNERS + 16u), 0xFFFE0004u, g + " clipped record x/y");
    const uint32_t c3 = word(A_BUFFERS);
    traverse(A_BUFFERS, g + " clipped");
    check_converted(c3, 1u, RECT_CLIPPED, XY_CLIPPED, ST_CLIPPED, g + " clipped traversal");

    setup(s);
    run_option(g + " free option");
    const uint32_t generation = word(TEXT + TXT_GENERATION);
    eq(word(TEXT + TXT_COUNT), 1u, g + " owned before free");
    fx.calls.clear();
    call(candidate::func_800B5E04, g + " func_800B5E04", {});
    expect_names({"vector_free"}, g + " free");
    expect_args("vector_free", 0u, {VEC}, g + " free sees the old pointer");
    eq(word(TEXT + TXT_GENERATION), generation + 1u, g + " generation");
    eq(word(TEXT + TXT_COUNT), 0u, g + " count");
    eq(word(A_PRINTER), 0u, g + " entries cleared");
    fx.calls.clear();
    call(candidate::func_800B798C, g + " func_800B798C reuse", {28u, 4u, BOX + 0x60u});
    expect_names({"vector_new", "vector_push_back"}, g + " reuse");
    eq(word(A_PRINTER), VEC, g + " same vector address");
    eq(word(VEC + 4u), REC, g + " same record address");
    eq(word(REC), 0x001C0004u, g + " identical x/y");
    eq(word(REC + 0xCu), BOX + 0x60u, g + " identical string");
    eq(word(TEXT + TXT_COUNT), 0u, g + " reused row stays unowned");
    const uint32_t c4 = word(A_BUFFERS);
    traverse(A_BUFFERS, g + " reuse");
    check_original(c4, RECT_NORMAL, A_BUFFERS, g + " unowned reuse");
    eq(word(TEXT + TXT_SPENT), 0u, g + " no charge");
}

// ---- Group 4 --------------------------------------------------------------------------------------------------

void group4() {
    const std::string g = "group4";
    Setup s;
    setup(s);
    run_option(g + " reserve option");
    const uint32_t c1 = word(A_BUFFERS);
    const uint32_t end = c1 + KEPT + 300u;
    require(end <= CAMERA_REDIRECTED, g + ": reserve case end outside the MAIN allocation");
    put(CAMERA + CAM_CONTROL + CAM_MAIN_END, end);
    traverse(A_BUFFERS, g + " reserve");
    check_original(c1, RECT_NORMAL, A_BUFFERS, g + " insufficient tail reserve");
    eq(word(TEXT + TXT_SPENT), 0u, g + " reserve no charge");

    setup(s);
    run_option(g + " xy option");
    put(REC, 0x001D0004u);
    const uint32_t c2 = word(A_BUFFERS);
    traverse(A_BUFFERS, g + " changed xy");
    check_original(c2, RECT_MOVED, A_BUFFERS, g + " changed xy word");

    setup(s);
    run_option(g + " string option");
    put(REC + 0xCu, STR2);
    const uint32_t c3 = word(A_BUFFERS);
    traverse(A_BUFFERS, g + " changed string");
    check_original(c3, RECT_NORMAL, A_BUFFERS, g + " changed string word");

    setup(s);
    run_option(g + " buffers option");
    const uint32_t main_cursor = word(A_BUFFERS);
    traverse(ALT, g + " wrong buffers");
    check_original(OUT + OUT_HALF, RECT_NORMAL, ALT, g + " wrong gfx buffers");
    eq(word(A_BUFFERS), main_cursor, g + " main cursor untouched");

    setup(s);
    run_option(g + " control option");
    fx.glyph_index = -1;
    const uint32_t c4 = word(A_BUFFERS);
    traverse(A_BUFFERS, g + " control glyph");
    expect_names(text_names(false), g + " control glyph");
    expect_words(c4, open_words(c4), g + " prepaid open");
    expect_words(c4 + 160u, close_words(), g + " balanced close");
    eq(word(A_BUFFERS), c4 + 192u, g + " no fake glyph");
    eq(fx.rect_captures, 0u, g + " no rectangle");
    eq(word(TEXT + TXT_SPENT), 336u, g + " admitted charge");
    expect_text_exit(g + " control glyph");

    recomp_context probe{};
    configure_float_mode(probe);
    bool threw = false;
    try {
        func_800DC178(ram.data(), &probe);
    } catch (const std::runtime_error& error) {
        threw = std::string(error.what()).find("func_800DC178") != std::string::npos;
    }
    require(threw, g + ": an unrecognized original did not fail with its name");
    threw = false;
    try {
        (void)get_function(int32_t(0x800DC178u));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    require(threw, g + ": get_function did not fail");
}

// ---- Group 5 --------------------------------------------------------------------------------------------------

uint32_t ui_call(uint32_t model, uint32_t coords, uint32_t offset, uint32_t mode, const std::string& what) {
    fx.calls.clear();
    fx.de.clear();
    const uint32_t result = call(candidate::func_800DF944, what + " func_800DF944",
        {A_BUFFERS, coords, fw(45.0f), fw(0.5f), offset, mode, model});
    require(fx.de.size() == 1u, mode_tag() + " " + what + ": exactly one DE498 expected");
    eq(result, fx.de[0].result, what + " DE498 result propagated");
    require(!fx.calls.empty() && fx.calls.back().name == "func_800E4640", what + ": E4640 did not run last");
    eq(word(UI + UI_ACTIVE), 0u, what + " UI active cleared");
    eq(fx.de[0].model, model, what + " DE498 model");
    return result;
}

void group5() {
    const std::string g = "group5";
    const uint32_t M1 = UI_MODEL(1u);
    Setup s;
    s.raw = 20u;

    setup(s);
    ui_call(M1, COORDS, OFFSET, 0u, g + " concrete");
    expect_names(ui_names(true, false), g + " concrete");
    expect_args("func_800E42F0", 0u, {A_BUFFERS, 0u}, g);
    expect_args("func_800EFA4C", 0u, {fw(-568.0f), fw(376.0f), fw(-10.0f)}, g);
    expect_args("func_800EFA4C", 1u, {0u, 0u, fw(45.0f)}, g);
    expect_args("func_800EFA4C", 2u, {fw(1.0f), fw(2.0f), 0u}, g);
    expect_args("func_800DF830", 0u, {0u}, g);
    expect_args("func_800DF440", 0u, {0u}, g);
    {
        const DeObs& o = fx.de[0];
        expect_vec3(o.pos, -568.0f, 376.0f, -10.0f, g + " position");
        expect_vec3(o.rot, 0.0f, 0.0f, 45.0f, g + " rotation");
        eq(o.scale, fw(2.0f), g + " scale");
        expect_vec3(o.tr, 1.0f, 2.0f, 0.0f, g + " transform");
        expect_ui_owned(o, 0x30100000u, 1u, g + " first ordinal");
    }
    ui_call(M1, COORDS, OFFSET, 0u, g + " second ordinal");
    expect_ui_owned(fx.de[0], 0x30100200u, 1u, g + " second ordinal");
    expect_ui_entry(0u, M1, 21u, 2u, g);

    setup(s);
    ui_call(M1, 0u, 0u, 0u, g + " null coords/offset");
    expect_names(ui_names(false, false), g + " null");
    expect_vec3(fx.de[0].pos, 0.0f, 0.0f, -10.0f, g + " null position");
    expect_vec3(fx.de[0].tr, 0.0f, 0.0f, 0.0f, g + " null transform");

    setup(s);
    put_half(A_WIDESCREEN, 1u);
    ui_call(M1, COORDS, OFFSET, 1u, g + " widescreen");
    expect_names(ui_names(true, true), g + " widescreen");
    expect_args("func_800E42F0", 0u, {A_BUFFERS, 1u}, g);
    expect_args("func_800A8AF0", 0u, {VIEWPORT}, g);
    expect_vec3(fx.de[0].pos, -852.0f, 376.0f, -10.0f, g + " widescreen position");

    setup(s);
    ui_call(M1, COORDS, OFFSET, 0u, g + " history base");
    expect_ui_owned(fx.de[0], 0x30100000u, 1u, g + " history base");
    put(BK + BK_FRAMES, 21u);
    ui_call(M1, COORDS, OFFSET, 0u, g + " adjacent");
    expect_ui_owned(fx.de[0], 0x30100000u, 0u, g + " adjacent keeps history");
    put(BK + BK_FRAMES, 23u);
    ui_call(M1, COORDS, OFFSET, 0u, g + " gap");
    expect_ui_owned(fx.de[0], 0x30100000u, 1u, g + " gap cuts");
    ui_call(UI_MODEL(2u), COORDS, OFFSET, 0u, g + " second slot");
    put(BK + BK_FRAMES, 5u);
    ui_call(M1, COORDS, OFFSET, 0u, g + " decrease");
    expect_ui_owned(fx.de[0], 0x30100000u, 1u, g + " decrease restarts");
    expect_ui_entry(0u, M1, 6u, 1u, g + " decrease");
    expect_ui_entry(1u, 0u, 0u, 0u, g + " decrease clears every slot");

    setup(s);
    for (uint32_t k = 0u; k < 8u; ++k) {
        ui_call(M1, COORDS, OFFSET, 0u, g + " ordinal " + std::to_string(k));
        expect_ui_owned(fx.de[0], 0x30100000u + 0x200u * k, 1u, g + " ordinal " + std::to_string(k));
    }
    {
        const std::vector<uint32_t> entries = ui_entries();
        ui_call(M1, COORDS, OFFSET, 0u, g + " ninth ordinal");
        expect_names(ui_names(true, false), g + " ninth still draws");
        expect_ui_refused(fx.de[0], 0u, g + " ninth ordinal");
        require(ui_entries() == entries, g + ": ninth refusal changed history");
    }

    setup(s);
    for (uint32_t m = 0u; m < 8u; ++m) {
        ui_call(UI_MODEL(1u + m), COORDS, OFFSET, 0u, g + " slot " + std::to_string(m));
        expect_ui_owned(fx.de[0], 0x30100000u + 0x1000u * m, 1u, g + " slot " + std::to_string(m));
    }
    for (uint32_t raw : {20u, 21u}) {
        put(BK + BK_FRAMES, raw);
        const std::vector<uint32_t> entries = ui_entries();
        ui_call(UI_MODEL(9u), COORDS, OFFSET, 0u, g + " protected slots");
        expect_ui_refused(fx.de[0], 0u, g + " protected slots");
        require(ui_entries() == entries, g + ": protected slot refusal changed history");
    }
    put(BK + BK_FRAMES, 22u);
    ui_call(M1, COORDS, OFFSET, 0u, g + " keep slot");
    expect_ui_owned(fx.de[0], 0x30100000u, 1u, g + " keep slot");
    ui_call(UI_MODEL(9u), COORDS, OFFSET, 0u, g + " stale replacement");
    expect_ui_owned(fx.de[0], 0x30101000u, 1u, g + " stale replacement");
    expect_ui_entry(1u, UI_MODEL(9u), 23u, 1u, g + " stale replacement");

    const char* const labels[6] = {"null model", "invalid raw frame", "MAIN off", "foreign owner", "open draw", "open root"};
    for (int which = 0; which < 6; ++which) {
        const std::string w = g + " eligibility " + labels[which];
        setup(s);
        uint32_t model = M1;
        uint32_t kind = 0u;
        if (which == 0) model = 0u;
        if (which == 1) put(BK + BK_FRAMES, 0xFFFFFFFFu);
        if (which == 2) put(CAMERA + CAM_CONTROL + CAM_ACTIVE, 0u);
        if (which == 3) {
            put(BK + BK_OWNER, 1u);
            kind = 1u;
        }
        if (which == 4) put(BK + BK_DRAW_DEPTH, 1u);
        if (which == 5) put(BK + BK_ROOT_DEPTH, 1u);
        const std::vector<uint32_t> entries = ui_entries();
        ui_call(model, COORDS, OFFSET, 0u, w);
        expect_ui_refused(fx.de[0], kind, w);
        require(ui_entries() == entries, w + ": eligibility refusal consumed UI history");
        put(BK + BK_FRAMES, 20u);
        put(CAMERA + CAM_CONTROL + CAM_ACTIVE, 1u);
        put(BK + BK_OWNER, 0u);
        put(BK + BK_DRAW_DEPTH, 0u);
        put(BK + BK_ROOT_DEPTH, 0u);
        ui_call(M1, COORDS, OFFSET, 0u, w + " follow-up");
        expect_ui_owned(fx.de[0], 0x30100000u, 1u, w + " follow-up uses ordinal 0");
    }

    setup(s);
    put(BK + BK_SCOPE_DEPTH, 8u);
    const uint32_t overflow0 = word(BK + BK_SCOPE_OVERFLOW);
    ui_call(M1, COORDS, OFFSET, 0u, g + " capacity");
    expect_ui_refused(fx.de[0], 0u, g + " capacity token refusal");
    eq(fx.de[0].scope_depth, 8u, g + " capacity depth");
    eq(word(BK + BK_SCOPE_OVERFLOW), overflow0 + 1u, g + " capacity diagnostic");
    expect_ui_entry(0u, M1, 21u, 1u, g + " source-eligible ordinal recorded");
    put(BK + BK_SCOPE_DEPTH, 0u);
    ui_call(M1, COORDS, OFFSET, 0u, g + " after capacity release");
    expect_ui_owned(fx.de[0], 0x30100200u, 1u, g + " next draw uses ordinal 1");
}

// ---- Group 6 --------------------------------------------------------------------------------------------------

void group6() {
    const std::string g = "group6";
    const uint32_t M1 = UI_MODEL(1u), M2 = UI_MODEL(2u);
    Setup s;
    s.raw = 20u;
    setup(s);
    fx.child_args = {A_BUFFERS, COORDS2, fw(45.0f), fw(0.5f), 0u, 0u, M2};
    fx.nest_pending = true;
    fx.calls.clear();
    fx.de.clear();
    const uint32_t result = call(candidate::func_800DF944, g + " outer func_800DF944",
        {A_BUFFERS, COORDS, fw(45.0f), fw(0.5f), OFFSET, 0u, M1});
    require(fx.nest_done, g + ": nested child did not run");
    expect_names({"func_800E42F0", "func_800EFA4C", "func_800EFA4C", "func_800EFA4C", "func_800DF830",
        "func_800DF440", "func_800DE498", "func_800E42F0", "func_800EFA4C", "func_800EFA4C", "func_800EFD24",
        "func_800DF830", "func_800DF440", "func_800DE498", "func_800E4640", "func_800E4640"}, g);
    require(fx.de.size() == 2u, g + ": two original draws expected");
    expect_ui_owned(fx.de[0], 0x30100000u, 1u, g + " outer");
    const DeObs& child = fx.de[1];
    eq(child.kind, 4u, g + " child sees the outer owner");
    eq(child.id, 0x30100000u, g + " child sees the outer id");
    eq(child.cur, 0x30100000u, g + " child current id");
    eq(child.ui_active, 1u, g + " child sees outer UI active");
    eq(child.scope_depth, 1u, g + " child scope depth");
    eq(child.model, M2, g + " child model");
    eq(child.sp, STACK_TOP - DF944_FRAME - 16u - DF944_FRAME, g + " child DF944 frame");
    expect_vec3(child.pos, -488.0f, 296.0f, -10.0f, g + " child position");
    expect_vec3(child.tr, 0.0f, 0.0f, 0.0f, g + " child transform");
    eq(result, fx.de[0].result, g + " outer result");
    eq(fx.child_r2, fx.de[1].result, g + " child result");
    expect_ui_entry(0u, M1, 21u, 1u, g + " outer history");
    expect_ui_entry(1u, 0u, 0u, 0u, g + " child consumed no ordinal");
    ui_call(M2, COORDS, OFFSET, 0u, g + " follow-up child model");
    expect_ui_owned(fx.de[0], 0x30101000u, 1u, g + " child model first ordinal");
}

// ---- D20 supplemental text contracts (companion include; uses the helpers above) ------------------------------

#include "menu_text_contract_cases.inc"

// ---- Layout -------------------------------------------------------------------------------------------------

void init_layout() {
    struct Named {
        const char* name;
        uint32_t begin, bytes;
    };
    const Named linked[] = {{"image", IMAGE, IMAGE_BYTES}, {"menu", MENU, MENU_BYTES}, {"scope", SCOPE, SCOPE_BYTES},
        {"ui", UI, UI_BYTES}, {"bk", BK, BK_BYTES}, {"text", TEXT, TEXT_BYTES}, {"float", FLOATS, FLOATS_BYTES},
        {"camera", CAMERA, CAMERA_BYTES}, {"camera main", CAMERA_MAIN, CAMERA_REDIRECTED - CAMERA_MAIN},
        {"bridge", BRIDGE, BRIDGE_BYTES}};
    require(MENU_BYTES >= MENU_VIEW && SCOPE_BYTES >= SCOPE_VIEW && UI_BYTES >= UI_VIEW &&
        BK_BYTES >= BK_VIEW && BK_BYTES >= BK_SCOPE_OVERFLOW + 4u && TEXT_BYTES >= TEXT_VIEW && FLOATS_BYTES >= 12u &&
        CAMERA_BYTES >= CAM_CONTROL + CAM_LATCH + 4u, "a measured region does not cover the fields this fixture reads");
    require(CAMERA_REDIRECTED > CAMERA_MAIN, "camera MAIN allocation is empty");
    uint64_t begin = ~uint64_t(0), end = 0u;
    for (const Named& r : linked) {
        require(r.bytes != 0u, std::string(r.name) + " region is empty");
        begin = std::min<uint64_t>(begin, r.begin);
        end = std::max<uint64_t>(end, uint64_t(r.begin) + r.bytes);
    }
    require(begin >= ram_base && end <= uint64_t(ram_base) + ram_bytes, "macro regions outside synthetic RDRAM");
    const uint32_t protected_begin = uint32_t(begin), protected_bytes = uint32_t(end - begin);
    OBJ = uint32_t(((end + 0xFFFFu) & ~uint64_t(0xFFFFu)) + 0x10000u);
    require(uint64_t(OBJ) + 0x5000u <= uint64_t(ram_base) + ram_bytes, "no room for synthetic regions");
    OPTION = OBJ;
    BOX = OBJ + 0x0400u;
    GLYPH = OBJ + 0x0800u;
    MODEL9F1 = OBJ + 0x0900u;
    IMG_A = OBJ + 0x1000u;
    FRAME_A = OBJ + 0x1040u;
    IMG_B = OBJ + 0x1080u;
    FRAME_B = OBJ + 0x10C0u;
    COORDS = OBJ + 0x1100u;
    OFFSET = OBJ + 0x1108u;
    COORDS2 = OBJ + 0x1110u;
    VIEWPORT = OBJ + 0x1120u;
    NODE = OBJ + 0x1140u;
    ALT = OBJ + 0x1180u;
    STR2 = OBJ + 0x11C0u;
    VEC = OBJ + 0x2000u;
    REC = VEC + 0x20u;
    MTX = OBJ + 0x2400u;
    STK = OBJ + 0x3000u;
    STACK_TOP = STK + STK_BELOW;
    OUT = (CAMERA_MAIN + 7u) & ~7u;
    require(UI_MODEL(9u) + 0x40u <= IMG_A, "UI models overlap images");
    require(STACK_TOP % 16u == 0u && STACK_TOP - STACK_BYTES >= STK && STACK_TOP + ARG_BYTES < STK + STK_REGION,
        "stack region cannot hold STACK_BYTES plus the argument area and canaries");
    require(span_in(OUT, OUT_BYTES, CAMERA_MAIN, CAMERA_REDIRECTED - CAMERA_MAIN - KEPT),
        "tested output prefix does not fit before the kept MAIN reserve");
    const Named synthetic[] = {{"objects", OBJ, OBJ_BYTES}, {"vector", VEC, VEC_BYTES}, {"matrices", MTX, MTX_BYTES},
        {"stack", STK, STK_REGION}};
    const Named fixed[] = {{"widescreen_enabled", A_WIDESCREEN, 2u}, {"D_8011A620", A_BG_COLOR, 4u},
        {"BKT buffers", A_BUFFERS, 8u}, {"framebuffer size", A_FB_WIDTH, 4u}, {"D_80128180", A_PRINTER, 0x50u},
        {"D_8012D470", A_SPRITE, 0x9Cu}, {"fxdialog section 717 BSS", A_PLACEMENT, 32u}};
    for (const Named& r : synthetic) {
        require(!overlaps(r.begin, r.bytes, protected_begin, protected_bytes), std::string(r.name) + " overlaps macro regions");
        for (const Named& o : synthetic) {
            require(&r == &o || !overlaps(r.begin, r.bytes, o.begin, o.bytes), std::string(r.name) + " overlaps " + o.name);
        }
    }
    for (const Named& f : fixed) {
        require(span_in(f.begin, f.bytes, ram_base, ram_bytes), std::string(f.name) + " outside RDRAM");
        require(!overlaps(f.begin, f.bytes, protected_begin, protected_bytes), std::string(f.name) + " overlaps macro regions");
        for (const Named& r : synthetic) {
            require(!overlaps(f.begin, f.bytes, r.begin, r.bytes), std::string(f.name) + " overlaps " + r.name);
        }
        for (const Named& o : fixed) {
            require(&f == &o || !overlaps(f.begin, f.bytes, o.begin, o.bytes), std::string(f.name) + " overlaps " + o.name);
        }
    }
    section_storage[MENU_OPERATION_FXDIALOG_SECTION] = int32_t(SECTION717);

    std::ifstream input(MENU_OPERATION_IMAGE_PATH, std::ios::binary);
    require(bool(input), std::string("cannot open the pinned image ") + MENU_OPERATION_IMAGE_PATH);
    const std::vector<uint8_t> image((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    require(image.size() == IMAGE_BYTES, "menu_operation.bin size differs from MENU_OPERATION_IMAGE_BYTES");
    ram.assign(ram_bytes, 0u);
    rdram_ptr = ram.data();
    for (uint32_t i = 0u; i < IMAGE_BYTES; ++i) put_byte(IMAGE + i, image[i]);
    // Typed first use: every menu, scope and UI view word starts at zero; later bytes are the linked image's.
    for (uint32_t o = 0u; o < MENU_VIEW; o += 4u) require(word(MENU + o) == 0u, "linked menu view word is not zero");
    for (uint32_t o = 0u; o < SCOPE_VIEW; o += 4u) require(word(SCOPE + o) == 0u, "linked menu scope word is not zero");
    for (uint32_t o = 0u; o < UI_VIEW; o += 4u) require(word(UI + o) == 0u, "linked UI view word is not zero");
    require(word(TEXT) == 0x424B5431u && word(TEXT + 4u) == 1u, "linked text owner is not BKT1 layout1");
    require(word(FLOATS) == 0x00010000u && word(FLOATS + 8u) == 1u, "linked float identity differs");
    pristine = ram;

    allowed = {{MENU, MENU_VIEW}, {SCOPE, SCOPE_VIEW}, {UI, UI_VIEW}, {BK, BK_VIEW}, {TEXT, TEXT_VIEW},
        {A_PRINTER, P_BYTES}, {A_SPRITE + SPR_SCALE_X, 8u}, {A_PLACEMENT, 24u}, {A_BUFFERS, 8u}, {OUT, OUT_BYTES},
        {MTX, MTX_BYTES}, {VEC, VEC_BYTES}, {BOX + 0x60u, 0x60u}, {BOX + 0x1ACu, 2u}, {BOX + 0x1E4u, 8u}, {ALT, 8u},
        {STACK_TOP - STACK_BYTES, STACK_BYTES + ARG_BYTES}};
}

}  // namespace

int main() {
    try {
        init_layout();
        struct Group {
            const char* name;
            void (*run)();
        };
        const Group groups[] = {
            {"1 ACTIVE CONNECTED MENU, SPRITE EMISSION, SUBMISSION", group1},
            {"2 REFUSAL STILL RUNS THE CONNECTED ORIGINAL OPERATIONS", group2},
            {"3 ACTUAL TEXT ENQUEUE/TRAVERSE/GLYPH/FREE", group3},
            {"4 TEXT FALLBACK/NO-DRAW, ORIGINAL OUTPUT RETAINED", group4},
            {"5 REAL DF944 UI HISTORY AND TOKEN VS ELIGIBILITY", group5},
            {"6 NESTED ACTIVE UI RESTORATION", group6},
            {"7 TEXT OCCURRENCE PAGES (PRIMARY/UPPER WRAP) AND DIRECT OWNERSHIP", text_group1},
            {"8 TEXT BOUNDED STRINGS AND ADMITTED CHARGE", text_group2},
            {"9 TEXT WHOLE RECORD, DECODE REFUSALS, MOTION ARITHMETIC ILLUSTRATION", text_group3},
            {"10 TEXT RETAINED 2048 RECIPROCAL OPEN/CLOSE PAIRS", text_group4},
            {"11 TEXT RETAINED 220 SIGNED GLYPH INPUTS", text_group5},
        };
        for (const Group& group : groups) {
            std::puts((std::string("=== group ") + group.name + " ===").c_str());
            for (FloatMode mode : {FloatMode::fr0, FloatMode::fr1}) {
                float_mode = mode;
                group.run();
            }
            std::puts((std::string("--- group ") + group.name + ": executed under FR0 and FR1 (same coverage) ---").c_str());
        }
        std::puts("D20 connected operation fixture: six D19 groups and five supplemental text-contract groups ran to completion under FR0 and FR1.");
        std::puts("Text contracts exercised: occurrence pages, direct ownership, string bounds/charge, whole-record words, decode refusals, 2048 reciprocal pairs, 220 signed glyph inputs, motion arithmetic illustration (output data only).");
        std::puts("Not covered: wrap screen position (entry38 layout not executed), B5E3C internals, string-read trace, record-table/frame-cap stress, RT64/GPU/pixel interpolation.");
        std::puts("This is not a full-D, renderer, GPU or player PASS; retirement of the old text consumers stays with root.");
        return 0;
    } catch (const std::exception& error) {
        std::fputs((std::string("D17 baseline_menu_render_operation_test FAILED: ") + error.what()).c_str(), stderr);
        std::fputc(10, stderr);
        return 1;
    }
}
