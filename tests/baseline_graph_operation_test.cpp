// Focused actual graph-operation fixture: semantic runner for the 21 extracted authored functions.
//
// Subjects: the actual compiled bodies in graph_fixture.inc, unchanged, in namespace candidate.
//   - the sibling-list dispatcher func_800DE2A4;
//   - the billboards func_800DC634, func_800DC740 and func_800DC84C;
//   - the type-12 selector func_800DD56C;
//   - the bone handler func_800DCF48;
//   - 15 BK guest helpers.
// Those bodies produce every ordinal, group, selector, root and branch-history effect asserted below.
// This file contains no graph, selector, reservation or branch-history model.
//
// Boundaries, never subjects:
//   - The 12 extern-C original services are doubles. The pivot and matrix-stack services record only;
//     func_800ADE2C and func_80019AA0 fail on use. No original math runs.
//   - The original point/list/leaf handler words (0x800DD410/0x800DD65C/0x800DD998) are observation doubles.
//     They are reached only through the closed, depth-limited get_function below. They never implement
//     the original handler, traverse a graph or write BK state.
//   - RAM is synthetic: 16 MiB, word-swapped. It holds the authenticated linked image at its origin plus
//     deliberately seeded synthetic table, node, control and context words. No original table or data
//     bytes are present.
// Float mode: default FR0 only.
// Not claimed: native-runtime registry routing, RT64, pixels, a player, original math or the full renderer.
// The stack bound is a finite test-shape bound, not a game graph recursion maximum.

#include "recomp.h"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include "../patches/silo/render_bridge.h"
#include "../patches/silo/bk_pipeline.h"
#include "graph_fixture_layout.h"

// Global extern-C original-service boundaries, defined below as doubles.
#include "graph_fixture_externals.inc"

namespace candidate {
#include "graph_fixture_declarations.inc"
#include "graph_fixture.inc"
}  // namespace candidate

// The body bytes are measured from the current frames; their shape and the fixed stack window are the contract.
static_assert(GRAPH_FIXTURE_STACK_BYTES % 16u == 0u && GRAPH_FIXTURE_DIRECT_STACK_BYTES <= GRAPH_FIXTURE_STACK_BYTES &&
    GRAPH_FIXTURE_STACK_WINDOW_BYTES == 4096u &&
    GRAPH_FIXTURE_STACK_BYTES + GRAPH_FIXTURE_INCOMING_HOME_BYTES <= GRAPH_FIXTURE_STACK_WINDOW_BYTES &&
    GRAPH_FIXTURE_INCOMING_HOME_BYTES == 16u && GRAPH_FIXTURE_MAX_ACTIVE_HANDLERS == 3u &&
    GRAPH_FIXTURE_MAX_DISPATCHERS == 4u, "finite fixture shape: measured body bytes in the 4096-byte window, 16 home bytes, 3 handlers, 4 dispatchers");
static_assert(((GRAPH_FIXTURE_MAX_DISPATCHERS * GRAPH_FIXTURE_DISPATCHER_FRAME_BYTES +
    GRAPH_FIXTURE_MAX_ACTIVE_HANDLERS * GRAPH_FIXTURE_HANDLER_FRAME_BYTES + GRAPH_FIXTURE_DIRECT_STACK_BYTES + 15u) & ~15u) ==
    GRAPH_FIXTURE_STACK_BYTES, "align16(4 * dispatcher frame + 3 * handler frame + direct bound) from the measured frames");
static_assert(GRAPH_FIXTURE_BK_STATE_BYTES == TOOIE_BK_STATE_BYTES && sizeof(TooieBkState) == TOOIE_BK_STATE_BYTES,
    "BK state extent (bk_pipeline.h layout1)");
static_assert(GRAPH_FIXTURE_BK_SHADOW_BYTES == TOOIE_BK_SHADOW_BYTES && sizeof(TooieBkShadow) == TOOIE_BK_SHADOW_BYTES,
    "BK shadow extent (bk_pipeline.h layout2)");
static_assert(GRAPH_FIXTURE_BRIDGE_STATE_BYTES == TOOIE_BRIDGE_STATE_BYTES, "bridge state extent (render_bridge.h)");
// bk_float.inc / bk_cut.inc are private layouts: the measured extents cover the fields read and written here (float
// identity matrix, frame +64, capture valid +120, first segment +128..+144; cut header and view-0 epoch/sticky +48).
static_assert(GRAPH_FIXTURE_BK_FLOAT_BYTES >= 128u + 16u && GRAPH_FIXTURE_BK_CUT_BYTES >= 48u + 4u,
    "measured bk_float/bk_cut extents cover the fields the fixture reads");
static_assert(sizeof(static_cast<TooieBkState*>(nullptr)->handlers[0]) == 8u, "handler entry {sp, opened}");

namespace {

constexpr uint32_t RAM_BASE = 0x80000000u;
constexpr uint32_t RAM_BYTES = 16u * 1024u * 1024u;

// ---- Original data addresses read by the subjects ----
// A7 source names from model_geometry.c, bone_handler.c, bk_select.inc and GRAPH_TABLE_ROUTES_01.
// Their contents here are synthetic test inputs only.
constexpr uint32_t TABLE_POINTER = 0x8012CF8Cu;   // D_8012CF8C: current graph handler table pointer
constexpr uint32_t TABLE_ADDRESS[3] = {0x8012306Cu, 0x801230D0u, 0x80123134u};  // D_8012306C, D_801230D0, D_80123134
constexpr uint32_t CONTROL_WORDS = 0x8012C850u;   // D_8012C850[60]: selector control words
constexpr uint32_t CONTEXT_SCALE = 0x8012C948u;   // D_8012C948: render context, f32 scale at +0
constexpr uint32_t CAMERA_PITCH = 0x8012CEA8u;    // D_8012CEA8
constexpr uint32_t CAMERA_YAW = 0x8012CEACu;      // D_8012CEAC (D_8012CEA8 + 4)
constexpr uint32_t BONE_ANIMATION = 0x8012C968u;  // D_8012C968: stays NULL, so no bone math runs
// Original handler words: rows 0/12 from GRAPH_TABLE_ROUTES_01, rows 2/10/17/24 from the bk_select.inc grammar.
constexpr uint32_t WORD_DC634 = 0x800DC634u;
constexpr uint32_t WORD_DC740 = 0x800DC740u;
constexpr uint32_t WORD_DC84C = 0x800DC84Cu;
constexpr uint32_t WORD_DD56C = 0x800DD56Cu;
constexpr uint32_t WORD_CF48 = 0x800DCF48u;
constexpr uint32_t WORD_POINT = 0x800DD410u;
constexpr uint32_t WORD_LIST = 0x800DD65Cu;
constexpr uint32_t WORD_LEAF = 0x800DD998u;

// ---- Synthetic test memory, below the image and away from every original data address above ----
constexpr uint32_t BUFFERS = 0x80400000u;       // SiloBuffers {gfx, mtx}
constexpr uint32_t CURSOR_SLOT = 0x80400010u;   // the model owner's gfx cursor local (root cases)
constexpr uint32_t GFX = 0x80401000u;
constexpr uint32_t GFX_BYTES = 0x200u;
constexpr uint32_t GFX_SENTINEL = 0xFEED0000u;
constexpr uint32_t MTX = 0x80402000u;
constexpr uint32_t MTX_BYTES = 0x100u;
constexpr uint32_t MTX_SENTINEL = 0xFACE0000u;
constexpr uint32_t NODES = 0x80410000u;
constexpr uint32_t MODEL = 0x80420000u;
constexpr uint32_t SELECTORS = 0x80440000u;
constexpr uint32_t LIVE_SELECTOR = 0x80460000u;
constexpr uint32_t STACK = 0x80700000u;
constexpr uint32_t GUARD = 0x100u;
constexpr uint32_t STACK_LOW = STACK - GRAPH_FIXTURE_STACK_BYTES;
constexpr uint32_t STACK_HIGH = STACK + GRAPH_FIXTURE_INCOMING_HOME_BYTES;
constexpr uint32_t LOOKUP_BUDGET = 256u;          // per operation; every valid case needs at most 4 lookups
constexpr uint32_t OWNED_ID = 0x20000100u;        // synthetic drawn transform ID for owned billboards
constexpr uint32_t PLAYER_ID = TOOIE_BK_PLAYER_ID_START;  // 0x20000000: PLAYER slot0 owner sample
constexpr uint32_t HANDLER_ENTRY = 8u;
static_assert(STACK + 0x40u < GRAPH_FIXTURE_IMAGE_ORIGIN, "synthetic memory lies below the image");
static_assert(GRAPH_FIXTURE_IMAGE_ORIGIN % 4u == 0u && GRAPH_FIXTURE_IMAGE_ORIGIN >= RAM_BASE &&
    GRAPH_FIXTURE_IMAGE_ORIGIN - RAM_BASE + GRAPH_FIXTURE_IMAGE_BYTES <= RAM_BYTES, "image inside 16 MiB");

// ---- Literal expected words ----
// gSPMatrix(MODELVIEW | LOAD | PUSH) per gbi.h F3DEX2 gDma2p: opcode 0xDA, (64 - 1) / 8 << 19 = 0x380000,
// params (2 | 1) ^ G_MTX_PUSH = 2. Word1 is the virtual Mtx address.
// gSPPopMatrix: opcode 0xD8, 0x380000, 2. Word1 is 64.
constexpr uint32_t LOAD_PUSH = 0xDA380002u;
constexpr uint32_t RSP_POP = 0xD8380002u;
constexpr uint32_t RSP_POP_BYTES = 0x40u;
// RT64 extended opcode 0x64. Matrix group V1 (0x0C) writes opcode, id, policy, 0.
// Pop group V1 (0x0D) writes word1 = count 1 | MODELVIEW.
constexpr uint32_t GROUP_OPEN = 0x6400000Cu;
constexpr uint32_t GROUP_CLOSE = 0x6400000Du;
constexpr uint32_t GROUP_CLOSE_COUNT = 1u;
// Policy words, read by hand from the PARAM layout in rt64_extended_gbi.h and the argument lists in bk_pipeline.c:
//   billboard, unskinned, no skip = 0x02008AAD:
//     push 1 | DECOMPOSE << 2 | pos/rot/scale/skew/persp INTERPOLATE | vert SKIP | tile INTERPOLATE << 15
//     | tc SKIP | lookat AUTO << 24;
//   any group under skip_all = 0x00000001: every component SKIP, SIMPLE, push only;
//   stable ordinary root = 0x02408AAD: decomposed, vertices SKIP, texcoords INTERPOLATE << 22.
constexpr uint32_t BILLBOARD_POLICY = 0x02008AADu;
constexpr uint32_t SKIP_POLICY = 0x00000001u;
constexpr uint32_t ROOT_POLICY = 0x02408AADu;
// Synthetic double effects (literal, not math).
constexpr uint32_t MARKER = 0x4C454146u;      // 'LEAF' observation marker; not a GBI command
constexpr uint32_t APPLY_WORD = 0x4D545800u;  // the Apply double writes APPLY_WORD + i, i = 0..15
// Literal f32 bit patterns.
constexpr uint32_t YAW_BITS = 0x3F000000u;    // 0.5f
constexpr uint32_t PITCH_BITS = 0x3E800000u;  // 0.25f
constexpr uint32_t SCALE_BITS = 0x40000000u;  // 2.0f
constexpr uint32_t NODE_PIVOT[3] = {0x00000000u, 0x80000000u, 0x40400000u};          // +0.0f, -0.0f, 3.0f
constexpr uint32_t NEGATED_NODE_PIVOT[3] = {0x80000000u, 0x00000000u, 0xC0400000u};  // -0.0f, +0.0f, -3.0f
constexpr uint32_t PIVOT_DOUBLE[3][3] = {
    {0x3FC00000u, 0xC0100000u, 0x80000000u},   // func_800193C4 double: 1.5, -2.25, -0.0
    {0xC0C00000u, 0x40E80000u, 0x41080000u},   // func_800DC580 double: -6.0, 7.25, 8.5
    {0x411C0000u, 0xC1280000u, 0x41300000u}};  // func_800DC5BC double: 9.75, -10.5, 11.0
constexpr uint32_t MUTATED_SCALE = 0x40400000u;                                       // 3.0f
constexpr uint32_t MUTATED_PIVOT[3] = {0x3F800000u, 0x40000000u, 0x40800000u};       // 1.0f, 2.0f, 4.0f
constexpr uint32_t NEGATED_MUTATED_PIVOT[3] = {0xBF800000u, 0xC0000000u, 0xC0800000u};
const char* const BILLBOARD_EVENT[3] = {"DC634", "DC740", "DC84C"};
const char* const PIVOT_EVENT[3] = {"func_800193C4", "func_800DC580", "func_800DC5BC"};

// ---- Guest state addresses from the shared u32 layout header and generated state ranges ----
#define BK_FIELD(field) (GRAPH_FIXTURE_BK_STATE + uint32_t(offsetof(TooieBkState, field)))
const uint32_t BK_DRAW_DEPTH = BK_FIELD(draw_depth);
const uint32_t BK_SKIP_ALL = BK_FIELD(skip_all_interpolation);
const uint32_t BK_DRAWN_ID = BK_FIELD(cur_drawn_model_transform_id);
const uint32_t BK_OFFSET = BK_FIELD(cur_model_transform_id_offset);
const uint32_t BK_USES_BONES = BK_FIELD(cur_model_uses_bones);
const uint32_t BK_ROOT_DEPTH = BK_FIELD(root_depth);
const uint32_t BK_BODY_ROUTE = BK_FIELD(body_route);
const uint32_t BK_OWNER = BK_FIELD(owner);
const uint32_t BK_ROOTS = BK_FIELD(roots);
const uint32_t BK_HANDLER_DEPTH = BK_FIELD(handler_depth);
const uint32_t BK_HANDLERS = BK_FIELD(handlers);
const uint32_t BK_DIAGNOSTICS = BK_FIELD(diagnostics);
const uint32_t BK_DIAG_GROUPS = BK_DIAGNOSTICS + uint32_t(offsetof(TooieBkDiagnostics, groups));
const uint32_t BK_DIAG_ROOT_OVERFLOW = BK_DIAGNOSTICS + uint32_t(offsetof(TooieBkDiagnostics, root_overflow));
const uint32_t BK_SELECT_ROOTS = BK_FIELD(select_roots);
const uint32_t BK_BRANCH_CUTS = BK_FIELD(branch_cuts);
const uint32_t BK_BRANCH_COMMITS = BK_FIELD(branch_commits);
const uint32_t BK_BRANCH_LATCHES = BK_FIELD(branch_latches);
const uint32_t BK_BRANCHES = BK_FIELD(branches);
const uint32_t BK_SHADOW_BODY_ID = BK_FIELD(shadow_body_id);   // shadow_body_id, shadow_body_snap, shadow_projected
const uint32_t BK_SHADOW_BRANCHES = BK_FIELD(shadow_branches);
const uint32_t BRANCH_STAGED = uint32_t(offsetof(TooieBkBranch, staged));
const uint32_t BRANCH_COMMITTED = uint32_t(offsetof(TooieBkBranch, committed));
const uint32_t BRANCH_STAGED_VALID = uint32_t(offsetof(TooieBkBranch, staged_valid));
const uint32_t BRANCH_COMMITTED_VALID = uint32_t(offsetof(TooieBkBranch, committed_valid));
const uint32_t SIG_MODEL = uint32_t(offsetof(TooieBkBranchSig, model));
const uint32_t SIG_COUNT = uint32_t(offsetof(TooieBkBranchSig, count));
const uint32_t SIG_MASK0 = uint32_t(offsetof(TooieBkBranchSig, masks));
const uint32_t SHADOW_ROUTE = GRAPH_FIXTURE_BK_SHADOW + uint32_t(offsetof(TooieBkShadow, route));
const uint32_t SHADOW_BODY_FRAME = GRAPH_FIXTURE_BK_SHADOW + uint32_t(offsetof(TooieBkShadow, body_frame));
const uint32_t SHADOW_PROJECTION_OPEN = GRAPH_FIXTURE_BK_SHADOW + uint32_t(offsetof(TooieBkShadow, projection_open));
// bk_cut.inc layout1 fields: magic, layout, cuts, initializations, last_id[4], epoch[4], sticky[4]. Only view 0 is used.
const uint32_t CUT_EPOCH0 = GRAPH_FIXTURE_BK_CUT + 32u;
const uint32_t CUT_STICKY0 = GRAPH_FIXTURE_BK_CUT + 48u;
// bk_float.inc layout1 static asserts:
//   frame at 64 (count follows); capture at 96 (valid is word 6); segs at 128 (16 bytes each).
const uint32_t FLOAT_FRAME = GRAPH_FIXTURE_BK_FLOAT + 64u;
const uint32_t FLOAT_CAPTURE_VALID = GRAPH_FIXTURE_BK_FLOAT + 96u + 24u;
const uint32_t FLOAT_SEGMENT0 = GRAPH_FIXTURE_BK_FLOAT + 128u;

struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};
// A harness guard: unknown target, fourth active handler or lookup budget. Expected only in group 8.
struct Negative : std::runtime_error {
    std::string kind;
    Negative(const std::string& guard, const std::string& why) : std::runtime_error(why), kind(guard) {}
};

std::string format_hex_word(uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof text, "%08X", value);
    return text;
}

void require(bool condition, const std::string& why) {
    if (!condition) {
        throw Fail(why);
    }
}

// ---- Synthetic word-swapped RAM, accessed through the recomp.h MEM_* conventions ----
std::vector<uint8_t> pristine;
std::vector<uint8_t> ram;
uint8_t* guest_ram = nullptr;

gpr sign_extend_guest_word(uint32_t value) {
    return gpr(int64_t(int32_t(value)));
}
void check_access(uint32_t address, uint32_t size) {
    if (address < RAM_BASE || address - RAM_BASE > RAM_BYTES - size || (address & (size - 1u)) != 0u) {
        throw Fail("synthetic RAM access " + format_hex_word(address) + " is outside 16 MiB or misaligned");
    }
}
uint32_t read_guest_word(uint32_t address) {
    check_access(address, 4u);
    uint8_t* rdram = guest_ram;
    return uint32_t(MEM_W(0, sign_extend_guest_word(address)));
}
void write_guest_word(uint32_t address, uint32_t value) {
    check_access(address, 4u);
    uint8_t* rdram = guest_ram;
    MEM_W(0, sign_extend_guest_word(address)) = int32_t(value);
}
void write_guest_halfword(uint32_t address, uint32_t value) {
    check_access(address, 2u);
    uint8_t* rdram = guest_ram;
    MEM_H(0, sign_extend_guest_word(address)) = int16_t(uint16_t(value));
}
uint32_t read_guest_byte(uint32_t address) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    return uint32_t(uint8_t(MEM_BU(0, sign_extend_guest_word(address))));
}
void write_guest_byte(uint32_t address, uint32_t value) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    MEM_B(0, sign_extend_guest_word(address)) = int8_t(uint8_t(value));
}

// ---- Event record ----
// Each event holds one boundary name and its captured words.
// Word layouts:
//   observation double: O_* indices, then six words of the gfx output span;
//   forwarding wrapper: H_* indices;
//   pivot double: V_* indices;
//   CPU pop: P_* indices.
struct Event {
    std::string name;
    std::vector<uint32_t> words;
};
std::vector<Event> events;
std::map<std::string, std::function<void(const std::vector<uint32_t>&)>> hooks;
uint32_t lookups = 0u;
uint32_t active_handlers = 0u;
bool leaf_marker = false;
enum { O_NODE, O_BUFFERS, O_GFX, O_MTX, O_OFFSET, O_USES, O_DEPTH, O_TOP_SP, O_TOP_OPENED, O_SELECT_ROOTS, O_STREAM };
enum { H_NODE, H_DEPTH, H_TOP_SP, H_OFFSET };
enum { V_DEST, V_SOURCE, V_SP };
enum { P_GFX, P_MTX, P_DEPTH, P_TOP_SP, P_TOP_OPENED };

uint32_t handler_sp_at(uint32_t index) {
    return BK_HANDLERS + HANDLER_ENTRY * index;
}
uint32_t handler_opened_at(uint32_t index) {
    return BK_HANDLERS + HANDLER_ENTRY * index + 4u;
}
uint32_t top_handler_sp() {
    const uint32_t depth = read_guest_word(BK_HANDLER_DEPTH);
    return (depth != 0u && depth <= TOOIE_BK_HANDLER_DEPTH) ? read_guest_word(handler_sp_at(depth - 1u)) : 0u;
}
uint32_t top_handler_opened() {
    const uint32_t depth = read_guest_word(BK_HANDLER_DEPTH);
    return (depth != 0u && depth <= TOOIE_BK_HANDLER_DEPTH) ? read_guest_word(handler_opened_at(depth - 1u)) : 0u;
}
bool in_stack(uint32_t address) {
    return address >= STACK_LOW && address < STACK;
}

// ---- Context ABI (corrected E27 utility pattern) ----
using GuestFunction = void (*)(uint8_t*, recomp_context*);
using GprMember = decltype(&recomp_context::r16);
using FprMember = decltype(&recomp_context::f20);
const GprMember CALLEE_GPRS[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23, &recomp_context::r28,
    &recomp_context::r30};
const FprMember CALLEE_FPRS[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27, &recomp_context::f28,
    &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
const GprMember ARGUMENT_GPRS[] = {&recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7};

// Initialize the caller's FINAL context object in place.
// FR0: f_odd addresses this object's own f0 high half, so no return or copy can leave it stale.
void seed_context(recomp_context& context, uint32_t stack_pointer) {
    context = recomp_context{};
    uint32_t seed_index = 16u;
    for (GprMember member : CALLEE_GPRS) {
        context.*member = sign_extend_guest_word(0x5A5A0000u + seed_index++);
    }
    for (FprMember member : CALLEE_FPRS) {
        (context.*member).u64 = 0x4142434400000000ull + seed_index++;
    }
    context.r29 = sign_extend_guest_word(stack_pointer);
    context.r31 = sign_extend_guest_word(0x80700F00u);   // synthetic return-address word; never executed
    context.f_odd = &context.f0.u32h;
    context.mips3_float_mode = 0;
}
void check_fr0(const recomp_context& context, const recomp_context& before, const std::string& when) {
    require(context.f_odd == &context.f0.u32h, "f_odd addresses the final context's own f0 high half " + when);
    require(context.mips3_float_mode == 0 && context.status_reg == before.status_reg &&
        (context.status_reg & 0x04000000u) == 0u, "FR0 mode and status " + when);
}
void check_preserved(const recomp_context& context, const recomp_context& before, const std::string& who) {
    for (GprMember member : CALLEE_GPRS) {
        require(context.*member == before.*member, who + ": callee-saved GPR preserved");
    }
    for (FprMember member : CALLEE_FPRS) {
        require((context.*member).u64 == (before.*member).u64, who + ": callee-saved FPR preserved");
    }
    require(context.r29 == before.r29 && context.r31 == before.r31, who + ": SP/RA preserved");
    check_fr0(context, before, "after " + who);
}
// Poison the volatile GPR/FPR/HI/LO state after a double has captured and recorded its inputs.
void poison_volatile_context(recomp_context* context) {
    gpr* scratch_gprs[] = {&context->r1, &context->r2, &context->r3, &context->r4, &context->r5, &context->r6,
        &context->r7, &context->r8, &context->r9, &context->r10, &context->r11, &context->r12, &context->r13,
        &context->r14, &context->r15, &context->r24, &context->r25};
    uint32_t poison_index = 0u;
    for (gpr* scratch_gpr : scratch_gprs) {
        *scratch_gpr = sign_extend_guest_word(0xC1A0B000u + poison_index++);
    }
    decltype(&context->f0) scratch_fprs[] = {&context->f0, &context->f1, &context->f2, &context->f3, &context->f4,
        &context->f5, &context->f6, &context->f7, &context->f8, &context->f9, &context->f10, &context->f11,
        &context->f12, &context->f13, &context->f14, &context->f15, &context->f16, &context->f17, &context->f18,
        &context->f19};
    for (auto* scratch_fpr : scratch_fprs) {
        scratch_fpr->u64 = 0x7FF4C1A000000000ull + poison_index++;
    }
    context->hi = sign_extend_guest_word(0xC1A0B0FEu);
    context->lo = sign_extend_guest_word(0xC1A0B0FFu);
}

// ---- Stack canaries and the nonpermitted-write snapshot ----
struct Span {
    uint32_t begin;
    uint32_t end;
};
using Spans = std::vector<Span>;
Span allowed_memory_span(uint32_t begin, uint32_t end) {
    return Span{begin, end};
}
Span allowed_word_span(uint32_t address) {
    return Span{address, address + 4u};
}
void write_canaries() {
    for (uint32_t guest_address = STACK_LOW - GUARD; guest_address < STACK + 0x40u; ++guest_address) {
        write_guest_byte(guest_address, 0xA5u);
    }
}
void check_canaries(const std::string& what) {
    for (uint32_t guest_address = STACK_LOW - GUARD; guest_address < STACK_LOW; ++guest_address) {
        require(read_guest_byte(guest_address) == 0xA5u,
            what + ": write below the finite measured body ceiling at " + format_hex_word(guest_address));
    }
    for (uint32_t guest_address = STACK_HIGH; guest_address < STACK + 0x40u; ++guest_address) {
        require(read_guest_byte(guest_address) == 0xA5u,
            what + ": write above the 16 incoming home bytes at " + format_hex_word(guest_address));
    }
}
// Every changed byte must lie in the bounded guest stack interval or a declared span.
void check_writes(const std::vector<uint8_t>& before, const Spans& allowed_spans, const std::string& what) {
    for (uint32_t chunk_offset = 0u; chunk_offset < RAM_BYTES; chunk_offset += 4096u) {
        if (std::memcmp(&before[chunk_offset], &ram[chunk_offset], 4096u) == 0) {
            continue;
        }
        for (uint32_t host_offset = chunk_offset; host_offset < chunk_offset + 4096u; ++host_offset) {
            if (before[host_offset] == ram[host_offset]) {
                continue;
            }
            const uint32_t guest_address = RAM_BASE + (host_offset ^ 3u);
            bool permitted = guest_address >= STACK_LOW && guest_address < STACK_HIGH;
            for (const Span& allowed_span : allowed_spans) {
                permitted = permitted || (guest_address >= allowed_span.begin && guest_address < allowed_span.end);
            }
            require(permitted, what + ": nonpermitted write at " + format_hex_word(guest_address));
        }
    }
}

// One top-level actual guest call: o32 a0..a3, fresh in-place context, then canary/preservation/write checks.
uint32_t guest_call(GuestFunction function, std::initializer_list<uint32_t> arguments, const Spans& allowed_spans,
                    const std::string& what) {
    require(arguments.size() <= 4u, what + ": at most four register arguments");
    write_canaries();
    const std::vector<uint8_t> before_ram = ram;
    recomp_context context{};
    seed_context(context, STACK);
    size_t index = 0u;
    for (uint32_t argument : arguments) {
        context.*ARGUMENT_GPRS[index++] = sign_extend_guest_word(argument);
    }
    const recomp_context before = context;
    check_fr0(context, before, "before " + what);
    function(guest_ram, &context);
    check_preserved(context, before, what);
    check_canaries(what);
    check_writes(before_ram, allowed_spans, what);
    return uint32_t(context.r2);
}

// ---- Double steps: capture -> record -> poison -> declared bounded effect -> hook -> return ----
void record(uint8_t* rdram, recomp_context* context, const char* name, std::vector<uint32_t> words) {
    require(rdram == guest_ram, std::string(name) + " received foreign RAM");
    events.push_back({name, std::move(words)});
    poison_volatile_context(context);
}
void run_hook(const char* name) {
    const auto found = hooks.find(name);
    if (found == hooks.end()) {
        return;
    }
    const auto hook = found->second;
    hook(events.back().words);
}
// Pivot service double: (f32* destination a0, f32* source a1).
// It writes one literal vector into an aligned caller local, validated inside the active stack BEFORE the write.
void pivot_double(uint8_t* rdram, recomp_context* context, const char* name, const uint32_t (&pivot_vector)[3]) {
    const uint32_t destination = uint32_t(context->r4);
    const uint32_t source = uint32_t(context->r5);
    const uint32_t stack_pointer = uint32_t(context->r29);
    record(rdram, context, name, {destination, source, stack_pointer});
    require((destination & 3u) == 0u && destination >= STACK_LOW && destination >= stack_pointer &&
            destination <= STACK - 12u,
        std::string(name) + " destination " + format_hex_word(destination) +
            " is not an aligned 12-byte local in the active stack");
    for (uint32_t i = 0u; i < 3u; ++i) {
        write_guest_word(destination + 4u * i, pivot_vector[i]);
    }
    run_hook(name);
}
// o32 (f32, f32, f32): f12, f14, a2.
void float3_double(uint8_t* rdram, recomp_context* context, const char* name) {
    const uint32_t x = context->f12.u32l;
    const uint32_t y = context->f14.u32l;
    const uint32_t z = uint32_t(context->r6);
    record(rdram, context, name, {x, y, z});
    run_hook(name);
}
// o32 (f32): f12.
void float1_double(uint8_t* rdram, recomp_context* context, const char* name) {
    const uint32_t value = context->f12.u32l;
    record(rdram, context, name, {value});
    run_hook(name);
}
// Original point/list/leaf handler words: observation only.
// The leaf may append one bounded synthetic marker command in billboard cases.
void observe(uint8_t* rdram, recomp_context* context, const char* name) {
    const uint32_t buffers = uint32_t(context->r4);
    const uint32_t node = uint32_t(context->r5);
    require(buffers == BUFFERS, std::string(name) + " observation received buffers " + format_hex_word(buffers));
    std::vector<uint32_t> words = {node, buffers, read_guest_word(BUFFERS), read_guest_word(BUFFERS + 4u),
        read_guest_word(BK_OFFSET), read_guest_word(BK_USES_BONES), read_guest_word(BK_HANDLER_DEPTH),
        top_handler_sp(), top_handler_opened(), read_guest_word(BK_SELECT_ROOTS)};
    for (uint32_t i = 0u; i < 6u; ++i) {
        words.push_back(read_guest_word(GFX + 4u * i));
    }
    record(rdram, context, name, std::move(words));
    if (leaf_marker && std::strcmp(name, "leaf") == 0) {
        const uint32_t cursor = read_guest_word(BUFFERS);
        require(cursor >= GFX && cursor <= GFX + GFX_BYTES - 8u, "leaf marker outside the declared gfx span");
        write_guest_word(cursor, MARKER);
        write_guest_word(cursor + 4u, node);
        write_guest_word(BUFFERS, cursor + 8u);
    }
    run_hook(name);
}

}  // namespace

// ---- The twelve extern-C original-service boundaries ----
extern "C" void func_800193C4(uint8_t* rdram, recomp_context* ctx) {
    pivot_double(rdram, ctx, "func_800193C4", PIVOT_DOUBLE[0]);
}
extern "C" void func_800DC580(uint8_t* rdram, recomp_context* ctx) {
    pivot_double(rdram, ctx, "func_800DC580", PIVOT_DOUBLE[1]);
}
extern "C" void func_800DC5BC(uint8_t* rdram, recomp_context* ctx) {
    pivot_double(rdram, ctx, "func_800DC5BC", PIVOT_DOUBLE[2]);
}
extern "C" void mlMtx_push_translation(uint8_t* rdram, recomp_context* ctx) {
    float3_double(rdram, ctx, "mlMtx_push_translation");
}
extern "C" void mlMtxTranslate(uint8_t* rdram, recomp_context* ctx) {
    float3_double(rdram, ctx, "mlMtxTranslate");
}
extern "C" void mlMtxRotYaw(uint8_t* rdram, recomp_context* ctx) {
    float1_double(rdram, ctx, "mlMtxRotYaw");
}
extern "C" void mlMtxRotPitch(uint8_t* rdram, recomp_context* ctx) {
    float1_double(rdram, ctx, "mlMtxRotPitch");
}
extern "C" void mlMtxScale(uint8_t* rdram, recomp_context* ctx) {
    float1_double(rdram, ctx, "mlMtxScale");
}
// Apply: captures its Mtx destination and writes one literal 64-byte matrix inside the declared Mtx span.
extern "C" void mlMtxApply(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t destination = uint32_t(ctx->r4);
    const uint32_t gfx = read_guest_word(BUFFERS);
    const uint32_t mtx = read_guest_word(BUFFERS + 4u);
    record(rdram, ctx, "mlMtxApply", {destination, gfx, mtx});
    require((destination & 7u) == 0u && destination >= MTX && destination <= MTX + MTX_BYTES - 64u,
        "Apply destination " + format_hex_word(destination) + " outside the declared Mtx output span");
    for (uint32_t i = 0u; i < 16u; ++i) {
        write_guest_word(destination + 4u * i, APPLY_WORD + i);
    }
    run_hook("mlMtxApply");
}
// CPU Pop: records only.
extern "C" void mlMtxPop(uint8_t* rdram, recomp_context* ctx) {
    const std::vector<uint32_t> words = {read_guest_word(BUFFERS), read_guest_word(BUFFERS + 4u),
        read_guest_word(BK_HANDLER_DEPTH), top_handler_sp(), top_handler_opened()};
    record(rdram, ctx, "mlMtxPop", words);
    run_hook("mlMtxPop");
}
// Bone animation services: fail-on-use. Every case keeps D_8012C968 NULL.
extern "C" void func_800ADE2C(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "func_800ADE2C", {});
    throw Fail("func_800ADE2C is a fail-on-use bone animation boundary; no case requests it");
}
extern "C" void func_80019AA0(uint8_t* rdram, recomp_context* ctx) {
    record(rdram, ctx, "func_80019AA0", {});
    throw Fail("func_80019AA0 is a fail-on-use bone animation boundary; no case requests it");
}

namespace {

void observe_point(uint8_t* rdram, recomp_context* context) {
    observe(rdram, context, "point");
}
void observe_list(uint8_t* rdram, recomp_context* context) {
    observe(rdram, context, "list");
}
void observe_leaf(uint8_t* rdram, recomp_context* context) {
    observe(rdram, context, "leaf");
}

// ---- Zero-guest-stack forwarding wrappers ----
// Each wrapper counts and forwards to the unchanged candidate body with the SAME ctx, RAM and SP, and restores
// its host counter on scope exit. It never saves, restores or mutates a guest register; it only verifies
// the callee-preserved state after a normal return.
struct ActiveHandlerScope {
    ActiveHandlerScope() {
        ++active_handlers;
    }
    ~ActiveHandlerScope() {
        --active_handlers;
    }
};
void forward(uint8_t* rdram, recomp_context* context, const char* name, GuestFunction subject) {
    require(rdram == guest_ram, std::string(name) + " forwarded foreign RAM");
    const uint32_t node = uint32_t(context->r5);
    if (active_handlers >= GRAPH_FIXTURE_MAX_ACTIVE_HANDLERS) {
        throw Negative("depth", std::string("fourth active actual handler ") + name + " at " + format_hex_word(node) +
            " rejected before forwarding");
    }
    events.push_back({name, {node, read_guest_word(BK_HANDLER_DEPTH), top_handler_sp(), read_guest_word(BK_OFFSET)}});
    const recomp_context before = *context;
    ActiveHandlerScope scope;
    subject(rdram, context);
    check_preserved(*context, before, name);
}
void forward_DC634(uint8_t* rdram, recomp_context* context) {
    forward(rdram, context, "DC634", candidate::func_800DC634);
}
void forward_DC740(uint8_t* rdram, recomp_context* context) {
    forward(rdram, context, "DC740", candidate::func_800DC740);
}
void forward_DC84C(uint8_t* rdram, recomp_context* context) {
    forward(rdram, context, "DC84C", candidate::func_800DC84C);
}
void forward_DD56C(uint8_t* rdram, recomp_context* context) {
    forward(rdram, context, "DD56C", candidate::func_800DD56C);
}
void forward_CF48(uint8_t* rdram, recomp_context* context) {
    forward(rdram, context, "CF48", candidate::func_800DCF48);
}

}  // namespace

// The fixture's closed dynamic map for the two func_800DE2A4 LOOKUP_FUNC(ctx->r25) sites.
// The finite lookup budget fails cyclic sibling inputs. Unknown words fail.
extern "C" recomp_func_t* get_function(int32_t vram) {
    lookups += 1u;
    if (lookups > LOOKUP_BUDGET) {
        throw Negative("budget", "dynamic lookup budget exhausted at " + format_hex_word(uint32_t(vram)));
    }
    switch (uint32_t(vram)) {
    case WORD_DC634: return forward_DC634;
    case WORD_DC740: return forward_DC740;
    case WORD_DC84C: return forward_DC84C;
    case WORD_DD56C: return forward_DD56C;
    case WORD_CF48: return forward_CF48;
    case WORD_POINT: return observe_point;
    case WORD_LIST: return observe_list;
    case WORD_LEAF: return observe_leaf;
    default: break;
    }
    throw Negative("unknown", "unknown dynamic target " + format_hex_word(uint32_t(vram)));
}

namespace {

// ---- Image load and state identity (not a second loader or initializer) ----
void restore_pristine_ram() {
    ram = pristine;
    guest_ram = ram.data();
}
void expect_memory(uint32_t first_address, const std::vector<uint32_t>& want, const std::string& why) {
    for (size_t i = 0u; i < want.size(); ++i) {
        const uint32_t got = read_guest_word(first_address + 4u * uint32_t(i));
        require(got == want[i], why + " word " + std::to_string(i) + " " + format_hex_word(got) + " != " +
            format_hex_word(want[i]));
    }
}
void load_image() {
    std::ifstream file(GRAPH_FIXTURE_IMAGE_PATH, std::ios::binary);
    require(bool(file), std::string("cannot open ") + GRAPH_FIXTURE_IMAGE_PATH);
    const std::vector<uint8_t> image((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    require(image.size() == GRAPH_FIXTURE_IMAGE_BYTES, "image size differs from the generated extent");
    pristine.assign(RAM_BYTES, 0u);
    const uint32_t image_host_offset = GRAPH_FIXTURE_IMAGE_ORIGIN - RAM_BASE;
    for (uint32_t i = 0u; i < GRAPH_FIXTURE_IMAGE_BYTES; ++i) {
        // Big-endian image byte i lands at guest origin + i (MEM_B convention).
        pristine[(image_host_offset + i) ^ 3u] = image[i];
    }
    restore_pristine_ram();
}
void check_loaded_state() {
    struct Range {
        const char* name;
        uint32_t address;
        uint32_t bytes;
    };
    const Range state_ranges[] = {{"tooie_bk_state", GRAPH_FIXTURE_BK_STATE, GRAPH_FIXTURE_BK_STATE_BYTES},
        {"tooie_bk_float", GRAPH_FIXTURE_BK_FLOAT, GRAPH_FIXTURE_BK_FLOAT_BYTES},
        {"tooie_bk_cut", GRAPH_FIXTURE_BK_CUT, GRAPH_FIXTURE_BK_CUT_BYTES},
        {"tooie_bk_shadow", GRAPH_FIXTURE_BK_SHADOW, GRAPH_FIXTURE_BK_SHADOW_BYTES},
        {"tooie_camera_state", GRAPH_FIXTURE_CAMERA_STATE, GRAPH_FIXTURE_CAMERA_STATE_BYTES},
        {"tooie_render_bridge_state", GRAPH_FIXTURE_BRIDGE_STATE, GRAPH_FIXTURE_BRIDGE_STATE_BYTES}};
    for (const Range& state_range : state_ranges) {
        require(state_range.address % 4u == 0u && state_range.address >= GRAPH_FIXTURE_IMAGE_ORIGIN &&
            uint64_t(state_range.address) + state_range.bytes <=
                uint64_t(GRAPH_FIXTURE_IMAGE_ORIGIN) + GRAPH_FIXTURE_IMAGE_BYTES,
            std::string(state_range.name) + " range is not inside the loaded image");
        for (const Range& other_range : state_ranges) {
            require(&other_range == &state_range ||
                    uint64_t(state_range.address) + state_range.bytes <= other_range.address ||
                    uint64_t(other_range.address) + other_range.bytes <= state_range.address,
                std::string(state_range.name) + " overlaps " + other_range.name);
        }
    }
    // Known source initializers only (bk_pipeline.c, bk_cut.inc, bk_float.inc). The whole-image pin binds the rest.
    expect_memory(GRAPH_FIXTURE_BK_STATE, {TOOIE_BK_MAGIC, TOOIE_BK_LAYOUT}, "tooie_bk_state magic/layout");
    expect_memory(GRAPH_FIXTURE_BK_SHADOW, {TOOIE_BK_SHADOW_MAGIC, TOOIE_BK_SHADOW_LAYOUT}, "tooie_bk_shadow magic/layout");
    expect_memory(GRAPH_FIXTURE_BK_CUT, {0x424B4331u, 1u}, "tooie_bk_cut magic/layout");
    expect_memory(GRAPH_FIXTURE_BK_FLOAT, {0x00010000u, 0u, 1u, 0u, 0u, 0x00010000u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
        "tooie_bk_float identity_fixed_mtx");
    require(read_guest_word(BK_ROOT_DEPTH) == 0u && read_guest_word(BK_HANDLER_DEPTH) == 0u &&
        read_guest_word(BK_SELECT_ROOTS) == 0u && read_guest_word(BK_OFFSET) == 0u,
        "zero-initialized BK traversal words");
    require(read_guest_word(TABLE_POINTER) == 0u && read_guest_word(TABLE_ADDRESS[0]) == 0u &&
        read_guest_word(BONE_ANIMATION) == 0u && read_guest_word(CONTEXT_SCALE) == 0u,
        "original data words start as synthetic zero (no original bytes)");
}

// ---- Synthetic inputs ----
void reset_outputs() {
    for (uint32_t i = 0u; i < GFX_BYTES / 4u; ++i) {
        write_guest_word(GFX + 4u * i, GFX_SENTINEL + i);
    }
    for (uint32_t i = 0u; i < MTX_BYTES / 4u; ++i) {
        write_guest_word(MTX + 4u * i, MTX_SENTINEL + i);
    }
    write_guest_word(BUFFERS, GFX);
    write_guest_word(BUFFERS + 4u, MTX);
}
void reset_case() {
    restore_pristine_ram();
    events.clear();
    hooks.clear();
    lookups = 0u;
    active_handlers = 0u;
    leaf_marker = false;
    reset_outputs();
}
// Synthetic table words at the source-qualified table addresses.
// Each table holds its row0 billboard variant, the common row12 selector, and the canonical grammar rows
// 2/10/17/24 used for observation children. Native provider qualification of real tables is separate.
void seed_tables(uint32_t selected_table) {
    const uint32_t billboard_words[3] = {WORD_DC634, WORD_DC740, WORD_DC84C};
    for (uint32_t t = 0u; t < 3u; ++t) {
        const uint32_t table = TABLE_ADDRESS[t];
        write_guest_word(table + 4u * 0u, billboard_words[t]);
        write_guest_word(table + 4u * 2u, WORD_CF48);
        write_guest_word(table + 4u * 10u, WORD_POINT);
        write_guest_word(table + 4u * 12u, WORD_DD56C);
        write_guest_word(table + 4u * 17u, WORD_LIST);
        write_guest_word(table + 4u * 24u, WORD_LEAF);
    }
    write_guest_word(TABLE_POINTER, TABLE_ADDRESS[selected_table]);
}
void seed_camera_context() {
    write_guest_word(CAMERA_YAW, YAW_BITS);
    write_guest_word(CAMERA_PITCH, PITCH_BITS);
    write_guest_word(CONTEXT_SCALE, SCALE_BITS);
}
void list_node(uint32_t node, uint32_t type, int32_t sibling) {
    write_guest_word(node, type);
    write_guest_word(node + 4u, uint32_t(sibling));
}
// Billboard prefix (model_geometry.h): s16 child +8, s16 pitch_suppressed +0x0A, f32 pivot[3] +0x0C. Sibling 0.
void billboard_node(uint32_t node, int32_t child, uint32_t pitch_suppressed, const uint32_t (&pivot)[3]) {
    list_node(node, 0u, 0);
    write_guest_halfword(node + 8u, uint32_t(uint16_t(int16_t(child))));
    write_guest_halfword(node + 10u, pitch_suppressed);
    for (uint32_t i = 0u; i < 3u; ++i) {
        write_guest_word(node + 12u + 4u * i, pivot[i]);
    }
}
// Selector prefix: s16 count +8, s16 control index +0x0A, s32 child offsets from +0x0C. Sibling 0.
void selector_node(uint32_t node, int16_t count, int16_t index, const std::vector<int32_t>& offsets) {
    list_node(node, 12u, 0);
    write_guest_halfword(node + 8u, uint16_t(count));
    write_guest_halfword(node + 10u, uint16_t(index));
    for (size_t i = 0u; i < offsets.size(); ++i) {
        write_guest_word(node + 12u + 4u * uint32_t(i), uint32_t(offsets[i]));
    }
}
// Type-2 bone with u8 child byte +8 = 0 and s8 +9 = 0; D_8012C968 stays NULL.
void bone_node(uint32_t node, int32_t sibling) {
    list_node(node, 2u, sibling);
    write_guest_byte(node + 8u, 0u);
    write_guest_byte(node + 9u, 0u);
}
Spans output_spans() {
    return {allowed_memory_span(BUFFERS, BUFFERS + 8u), allowed_memory_span(GFX, GFX + GFX_BYTES),
        allowed_memory_span(MTX, MTX + MTX_BYTES)};
}
// Graph-only cases: outputs plus the selected traversal words the billboard/bone helpers document.
Spans graph_effects() {
    Spans allowed_spans = output_spans();
    allowed_spans.push_back(allowed_word_span(BK_OFFSET));
    allowed_spans.push_back(allowed_word_span(BK_USES_BONES));
    allowed_spans.push_back(allowed_word_span(BK_HANDLER_DEPTH));
    allowed_spans.push_back(allowed_memory_span(BK_HANDLERS, BK_HANDLERS + 4u * HANDLER_ENTRY));
    allowed_spans.push_back(allowed_word_span(BK_DIAG_GROUPS));
    allowed_spans.push_back(allowed_word_span(BK_DIAG_ROOT_OVERFLOW));
    return allowed_spans;
}
// Root/history cases: the documented fields of frame_begin, root_begin, the graph helpers, root_end and
// branch_submitted. Magic/layout, parsed_*, scopes, draw_roots, roots[1..7], handlers[4..15], shadow cut counters,
// camera, bridge and the rest of the float/cut state stay nonpermitted.
Spans root_effects() {
    Spans allowed_spans = output_spans();
    allowed_spans.push_back(allowed_word_span(CURSOR_SLOT));
    allowed_spans.push_back(allowed_memory_span(BK_DRAW_DEPTH, BK_BODY_ROUTE + 4u));
    allowed_spans.push_back(allowed_memory_span(BK_OWNER, BK_OWNER + uint32_t(sizeof(TooieBkOwner))));
    allowed_spans.push_back(allowed_memory_span(BK_ROOTS, BK_ROOTS + uint32_t(sizeof(TooieBkRootFrame))));
    allowed_spans.push_back(allowed_memory_span(BK_HANDLER_DEPTH, BK_HANDLERS + 4u * HANDLER_ENTRY));
    allowed_spans.push_back(
        allowed_memory_span(BK_DIAGNOSTICS, BK_DIAGNOSTICS + uint32_t(sizeof(TooieBkDiagnostics))));
    allowed_spans.push_back(allowed_memory_span(BK_SELECT_ROOTS, BK_BRANCH_COMMITS + 4u));
    allowed_spans.push_back(allowed_memory_span(BK_BRANCH_LATCHES,
        BK_BRANCHES + TOOIE_BK_BRANCH_ENTRIES * uint32_t(sizeof(TooieBkBranch))));
    allowed_spans.push_back(allowed_memory_span(BK_SHADOW_BODY_ID, BK_SHADOW_BODY_ID + 12u));
    allowed_spans.push_back(allowed_memory_span(BK_SHADOW_BRANCHES,
        BK_SHADOW_BRANCHES + TOOIE_BK_BRANCH_ENTRIES * uint32_t(sizeof(TooieBkBranch))));
    allowed_spans.push_back(allowed_memory_span(SHADOW_ROUTE, SHADOW_ROUTE + 8u));
    allowed_spans.push_back(allowed_memory_span(SHADOW_BODY_FRAME, SHADOW_PROJECTION_OPEN + 4u));
    allowed_spans.push_back(allowed_word_span(CUT_EPOCH0));
    allowed_spans.push_back(allowed_word_span(CUT_STICKY0));
    allowed_spans.push_back(allowed_memory_span(FLOAT_FRAME, FLOAT_FRAME + 8u));
    allowed_spans.push_back(allowed_word_span(FLOAT_CAPTURE_VALID));
    allowed_spans.push_back(allowed_memory_span(FLOAT_SEGMENT0, FLOAT_SEGMENT0 + 16u));
    return allowed_spans;
}
// Every graph shape enters the actual dispatcher.
void run_graph(uint32_t list, const Spans& allowed_spans, const std::string& what) {
    guest_call(candidate::func_800DE2A4, {BUFFERS, list}, allowed_spans, what + " (func_800DE2A4)");
}

// ---- Small expectation helpers ----
std::string event_names() {
    std::string text;
    for (const Event& event : events) {
        text += event.name + " ";
    }
    return text;
}
void expect_events(const std::vector<std::string>& expected, const std::string& why) {
    bool same = events.size() == expected.size();
    for (size_t i = 0u; same && i < expected.size(); ++i) {
        same = events[i].name == expected[i];
    }
    require(same, why + ": events " + event_names());
}
const std::vector<uint32_t>& event_words(size_t index, const std::string& name) {
    require(index < events.size() && events[index].name == name,
        "event " + std::to_string(index) + " is not " + name);
    return events[index].words;
}
size_t count_events(const std::string& name) {
    size_t found = 0u;
    for (const Event& event : events) {
        if (event.name == name) {
            ++found;
        }
    }
    return found;
}
void expect_values(const std::vector<uint32_t>& got, const std::vector<uint32_t>& want, const std::string& why) {
    require(got.size() >= want.size(), why + ": too few captured words");
    for (size_t i = 0u; i < want.size(); ++i) {
        require(got[i] == want[i], why + " word " + std::to_string(i) + " " + format_hex_word(got[i]) + " != " +
            format_hex_word(want[i]));
    }
}
std::vector<uint32_t> observed_stream(const std::vector<uint32_t>& seen) {
    return std::vector<uint32_t>(seen.begin() + O_STREAM, seen.end());
}
void expect_gfx(const std::vector<uint32_t>& commands, const std::string& why) {
    expect_memory(GFX, commands, why + ": gfx commands");
    const uint32_t used = 4u * uint32_t(commands.size());
    require(read_guest_word(GFX + used) == GFX_SENTINEL + used / 4u, why + ": gfx sentinel after the last command");
    require(read_guest_word(BUFFERS) == GFX + used, why + ": gfx cursor advance");
}
void expect_no_matrix(const std::string& why) {
    require(read_guest_word(BUFFERS + 4u) == MTX && read_guest_word(MTX) == MTX_SENTINEL, why + ": no Mtx consumed");
}
void expect_one_matrix(const std::string& why) {
    for (uint32_t i = 0u; i < 16u; ++i) {
        require(read_guest_word(MTX + 4u * i) == APPLY_WORD + i, why + ": Apply matrix word " + std::to_string(i));
    }
    require(read_guest_word(MTX + 64u) == MTX_SENTINEL + 16u, why + ": Mtx sentinel after one matrix");
    require(read_guest_word(BUFFERS + 4u) == MTX + 64u, why + ": one Mtx advance");
}

// ================= Group 1: dispatcher freshness and routing =================
void group_dispatcher() {
    for (uint32_t t = 0u; t < 3u; ++t) {
        const std::string label = "one-node list, table " + std::to_string(t) + " row0";
        reset_case();
        seed_tables(t);
        billboard_node(NODES, 0, 0u, NODE_PIVOT);
        write_guest_word(BK_OFFSET, 4u);
        run_graph(NODES, graph_effects(), label);
        expect_events({BILLBOARD_EVENT[t]}, label);
        require(event_words(0u, BILLBOARD_EVENT[t])[H_NODE] == NODES,
            label + ": the first node runs although its sibling is 0");
        require(read_guest_word(BK_OFFSET) == 5u, label + ": one real ordinal advance");
        require(lookups == 1u, label + ": one dynamic lookup");
        expect_gfx({}, label);
        expect_no_matrix(label);
    }
    for (uint32_t t = 0u; t < 3u; ++t) {
        const std::string label = "one-node list, table " + std::to_string(t) + " row12";
        reset_case();
        seed_tables(t);
        selector_node(NODES, 0, 0, {});
        run_graph(NODES, output_spans(), label);
        expect_events({"DD56C"}, label);
        require(event_words(0u, "DD56C")[H_NODE] == NODES, label + ": actual selector routed");
        expect_gfx({}, label);
    }
    {
        const std::string label = "two-sibling list (second dispatcher call site)";
        reset_case();
        seed_tables(0u);
        list_node(NODES, 10u, 0x10);
        list_node(NODES + 0x10u, 24u, 0);
        run_graph(NODES, output_spans(), label);
        expect_events({"point", "leaf"}, label);
        require(event_words(0u, "point")[O_NODE] == NODES && event_words(1u, "leaf")[O_NODE] == NODES + 0x10u,
            label + ": nodes in sibling order");
        require(lookups == 2u, label + ": two dynamic lookups");
    }
    {
        const std::string label = "fresh table/type/sibling reads after a handler returns";
        reset_case();
        seed_tables(0u);
        const uint32_t point = NODES + 0x40u;
        const uint32_t billboard = point - 32u;
        billboard_node(billboard, 0, 0u, NODE_PIVOT);
        write_guest_word(billboard, 17u);   // initially a plain-list node
        list_node(point, 10u, 0);
        seed_camera_context();
        write_guest_word(BK_OFFSET, 4u);
        hooks["point"] = [point, billboard](const std::vector<uint32_t>& seen) {
            if (seen[O_NODE] != point) {
                return;
            }
            write_guest_word(TABLE_POINTER, TABLE_ADDRESS[1]);   // table0 -> table1
            write_guest_word(point + 4u, 0xFFFFFFE0u);           // sibling 0 -> -32
            write_guest_word(billboard, 0u);                     // type 17 -> 0
        };
        Spans allowed_spans = graph_effects();
        allowed_spans.push_back(allowed_word_span(TABLE_POINTER));
        allowed_spans.push_back(allowed_word_span(point + 4u));
        allowed_spans.push_back(allowed_word_span(billboard));
        run_graph(point, allowed_spans, label);
        expect_events({"point", "DC740"}, label);
        require(event_words(0u, "point")[O_NODE] == point && event_words(1u, "DC740")[H_NODE] == billboard,
            label + ": point(B) then actual DC740(B-32)");
        require(read_guest_word(BK_OFFSET) == 5u, label + ": one real ordinal from the child-0 billboard");
        expect_gfx({}, label);
        expect_no_matrix(label);
    }
}

// ================= Groups 2 and 3: billboards =================
struct BillboardCase {
    uint32_t table = 0u;
    bool owned = true;
    bool pitch_suppressed = false;
    uint32_t initial_offset = 4u;
    uint32_t group_id = 0x20000105u;        // OWNED_ID + the ordinal after the entry advance (4 + 1)
    std::vector<uint32_t> enclosing_keys;   // unrelated live handler entries (opened = 0x700 + index)
    bool sabotage_row0 = false;             // --negative-route only
};

void run_billboard(const BillboardCase& billboard_case, const std::string& label) {
    reset_case();
    seed_tables(billboard_case.table);
    if (billboard_case.sabotage_row0) {
        // Deliberately wrong row0 provider; expectations below stay DC634.
        write_guest_word(TABLE_ADDRESS[0], WORD_DC740);
    }
    const uint32_t node = NODES + 0x100u;
    const uint32_t leaf = node + 0x40u;
    billboard_node(node, 0x40, billboard_case.pitch_suppressed ? 1u : 0u, NODE_PIVOT);
    list_node(leaf, 24u, 0);
    seed_camera_context();
    write_guest_word(BK_DRAWN_ID, billboard_case.owned ? OWNED_ID : 0u);
    write_guest_word(BK_OFFSET, billboard_case.initial_offset);
    const uint32_t base_depth = uint32_t(billboard_case.enclosing_keys.size());
    write_guest_word(BK_HANDLER_DEPTH, base_depth);
    for (uint32_t i = 0u; i < base_depth; ++i) {
        write_guest_word(handler_sp_at(i), billboard_case.enclosing_keys[i]);
        write_guest_word(handler_opened_at(i), 0x700u + i);
    }
    leaf_marker = true;
    const uint32_t groups_before = read_guest_word(BK_DIAG_GROUPS);
    const uint32_t overflow_before = read_guest_word(BK_DIAG_ROOT_OVERFLOW);
    run_graph(node, graph_effects(), label);

    const bool full = base_depth >= TOOIE_BK_HANDLER_DEPTH;
    const bool group = billboard_case.owned && !full;
    std::vector<std::string> expected = {BILLBOARD_EVENT[billboard_case.table], PIVOT_EVENT[billboard_case.table],
        "mlMtx_push_translation", "mlMtxRotYaw"};
    if (!billboard_case.pitch_suppressed) {
        expected.push_back("mlMtxRotPitch");
    }
    for (const char* name : {"mlMtxScale", "mlMtxTranslate", "mlMtxApply", "leaf", "mlMtxPop"}) {
        expected.push_back(name);
    }
    expect_events(expected, label);
    size_t index = 0u;
    require(event_words(index++, BILLBOARD_EVENT[billboard_case.table])[H_NODE] == node, label + ": routed node");
    const std::vector<uint32_t> pivot = event_words(index++, PIVOT_EVENT[billboard_case.table]);
    require(pivot[V_SOURCE] == node + 12u && in_stack(pivot[V_DEST]) && pivot[V_DEST] >= pivot[V_SP],
        label + ": pivot double received the node pivot and a caller stack local");
    expect_values(event_words(index++, "mlMtx_push_translation"),
        {PIVOT_DOUBLE[billboard_case.table][0], PIVOT_DOUBLE[billboard_case.table][1],
            PIVOT_DOUBLE[billboard_case.table][2]},
        label + ": push f12/f14/a2 carry the pivot double's vector, signs kept");
    expect_values(event_words(index++, "mlMtxRotYaw"), {YAW_BITS}, label + ": yaw f12");
    if (!billboard_case.pitch_suppressed) {
        expect_values(event_words(index++, "mlMtxRotPitch"), {PITCH_BITS}, label + ": pitch f12");
    }
    expect_values(event_words(index++, "mlMtxScale"), {SCALE_BITS}, label + ": context scale f12");
    expect_values(event_words(index++, "mlMtxTranslate"),
        {NEGATED_NODE_PIVOT[0], NEGATED_NODE_PIVOT[1], NEGATED_NODE_PIVOT[2]},
        label + ": negative original pivot f12/f14/a2 with signed zeros");
    expect_values(event_words(index++, "mlMtxApply"), {MTX, GFX, MTX},
        label + ": Apply into the current Mtx before any command");
    const std::vector<uint32_t> seen = event_words(index++, "leaf");
    const uint32_t child_cursor = GFX + (group ? 24u : 8u);
    require(seen[O_NODE] == leaf && seen[O_GFX] == child_cursor && seen[O_MTX] == MTX + 64u,
        label + ": the child sees LOAD/PUSH, any group and the Mtx advance published");
    require(seen[O_OFFSET] == billboard_case.initial_offset + 1u, label + ": the child sees the entry ordinal");
    require(seen[O_DEPTH] == (full ? base_depth : base_depth + 1u), label + ": live handler depth at the child");
    uint32_t key = 0u;
    if (full) {
        require(seen[O_TOP_SP] == billboard_case.enclosing_keys.back() &&
            seen[O_TOP_OPENED] == 0x700u + base_depth - 1u, label + ": full capacity keeps the unrelated top entry");
    } else {
        key = seen[O_TOP_SP];
        require(in_stack(key) && seen[O_TOP_OPENED] == (group ? 1u : 0u),
            label + ": this invocation's key is its own stack local");
    }
    if (group) {
        expect_values(observed_stream(seen),
            {LOAD_PUSH, MTX, GROUP_OPEN, billboard_case.group_id, BILLBOARD_POLICY, 0u}, label + ": stream at the child");
    } else {
        expect_values(observed_stream(seen),
            {LOAD_PUSH, MTX, GFX_SENTINEL + 2u, GFX_SENTINEL + 3u, GFX_SENTINEL + 4u, GFX_SENTINEL + 5u},
            label + ": stream at the child, no group");
    }
    const std::vector<uint32_t> pop = event_words(index++, "mlMtxPop");
    require(pop[P_GFX] == child_cursor + 8u && pop[P_MTX] == MTX + 64u && pop[P_DEPTH] == seen[O_DEPTH] &&
        pop[P_TOP_SP] == seen[O_TOP_SP], label + ": CPU pop sees the child result, before the RSP pop and close");
    if (group) {
        expect_gfx({LOAD_PUSH, MTX, GROUP_OPEN, billboard_case.group_id, BILLBOARD_POLICY, 0u, MARKER, leaf, RSP_POP,
            RSP_POP_BYTES, GROUP_CLOSE, GROUP_CLOSE_COUNT}, label);
    } else {
        expect_gfx({LOAD_PUSH, MTX, MARKER, leaf, RSP_POP, RSP_POP_BYTES}, label);
    }
    expect_one_matrix(label);
    require(read_guest_word(BK_OFFSET) == billboard_case.initial_offset + 1u, label + ": exactly one ordinal advance");
    require(read_guest_word(BK_HANDLER_DEPTH) == base_depth, label + ": handler stack balanced");
    for (uint32_t i = 0u; i < base_depth; ++i) {
        require(read_guest_word(handler_sp_at(i)) == billboard_case.enclosing_keys[i] &&
            read_guest_word(handler_opened_at(i)) == 0x700u + i, label + ": unrelated handler entries intact");
    }
    if (!full) {
        require(read_guest_word(handler_sp_at(base_depth)) == key,
            label + ": the popped entry carried this invocation's key");
    }
    require(read_guest_word(BK_DIAG_GROUPS) - groups_before == (group ? 1u : 0u), label + ": group counter");
    require(read_guest_word(BK_DIAG_ROOT_OVERFLOW) - overflow_before == (full ? 1u : 0u),
        label + ": documented overflow counter");
}

void run_billboard_child0(uint32_t table) {
    const std::string label = std::string("child-0 billboard ") + BILLBOARD_EVENT[table];
    reset_case();
    seed_tables(table);
    const uint32_t node = NODES + 0x100u;
    billboard_node(node, 0, 0u, NODE_PIVOT);
    seed_camera_context();
    write_guest_word(BK_DRAWN_ID, OWNED_ID);
    write_guest_word(BK_OFFSET, 4u);
    const uint32_t groups_before = read_guest_word(BK_DIAG_GROUPS);
    run_graph(node, graph_effects(), label);
    expect_events({BILLBOARD_EVENT[table]}, label + ": no math, matrix, group or child");
    require(read_guest_word(BK_OFFSET) == 5u, label + ": one real ordinal");
    require(read_guest_word(BK_HANDLER_DEPTH) == 0u && read_guest_word(BK_DIAG_GROUPS) == groups_before,
        label + ": no handler entry or group");
    expect_gfx({}, label);
    expect_no_matrix(label);
}

void group_billboards() {
    for (uint32_t t = 0u; t < 3u; ++t) {
        run_billboard_child0(t);
    }
    for (uint32_t t = 0u; t < 3u; ++t) {
        BillboardCase billboard_case;
        billboard_case.table = t;
        run_billboard(billboard_case, std::string("owned billboard ") + BILLBOARD_EVENT[t] + " with a child");
    }
}

// The yaw double mutates declared original input spans before the body's later reads.
void billboard_late_reads() {
    const std::string label = "billboard late reads after the yaw boundary";
    reset_case();
    seed_tables(0u);
    const uint32_t node = NODES + 0x100u;
    const uint32_t first_child = node + 0x40u;
    const uint32_t new_child = node + 0x60u;
    billboard_node(node, 0x40, 0u, NODE_PIVOT);
    list_node(first_child, 24u, 0);
    list_node(new_child, 24u, 0);
    seed_camera_context();
    write_guest_word(BK_OFFSET, 4u);   // unowned: drawn ID 0
    hooks["mlMtxRotYaw"] = [node](const std::vector<uint32_t>&) {
        write_guest_halfword(node + 10u, 1u);              // pitch_suppressed
        write_guest_word(CONTEXT_SCALE, MUTATED_SCALE);    // context scale
        for (uint32_t i = 0u; i < 3u; ++i) {
            write_guest_word(node + 12u + 4u * i, MUTATED_PIVOT[i]);   // pivot
        }
        write_guest_halfword(node + 8u, 0x60u);            // child offset
    };
    Spans allowed_spans = graph_effects();
    allowed_spans.push_back(allowed_memory_span(node + 8u, node + 24u));
    allowed_spans.push_back(allowed_word_span(CONTEXT_SCALE));
    run_graph(node, allowed_spans, label);
    expect_events({"DC634", "func_800193C4", "mlMtx_push_translation", "mlMtxRotYaw", "mlMtxScale", "mlMtxTranslate",
        "mlMtxApply", "leaf", "mlMtxPop"}, label + ": pitch absent after the flag change");
    expect_values(event_words(2u, "mlMtx_push_translation"), {PIVOT_DOUBLE[0][0], PIVOT_DOUBLE[0][1], PIVOT_DOUBLE[0][2]},
        label + ": push from the pivot double");
    expect_values(event_words(4u, "mlMtxScale"), {MUTATED_SCALE}, label + ": newly read scale");
    expect_values(event_words(5u, "mlMtxTranslate"),
        {NEGATED_MUTATED_PIVOT[0], NEGATED_MUTATED_PIVOT[1], NEGATED_MUTATED_PIVOT[2]}, label + ": newly read pivot");
    require(event_words(7u, "leaf")[O_NODE] == new_child, label + ": newly read child offset");
    expect_gfx({LOAD_PUSH, MTX, RSP_POP, RSP_POP_BYTES}, label);
    require(read_guest_word(BK_HANDLER_DEPTH) == 0u, label + ": handler stack balanced");
}

// A nested zero-child billboard must not close the enclosing live key/group.
void nested_zero_child() {
    const std::string label = "nested zero-child billboard";
    reset_case();
    seed_tables(0u);
    const uint32_t outer = NODES + 0x100u;
    const uint32_t inner = outer + 0x40u;
    billboard_node(outer, 0x40, 0u, NODE_PIVOT);
    billboard_node(inner, 0, 0u, NODE_PIVOT);
    seed_camera_context();
    write_guest_word(BK_DRAWN_ID, OWNED_ID);
    write_guest_word(BK_OFFSET, 4u);
    run_graph(outer, graph_effects(), label);
    expect_events({"DC634", "func_800193C4", "mlMtx_push_translation", "mlMtxRotYaw", "mlMtxRotPitch", "mlMtxScale",
        "mlMtxTranslate", "mlMtxApply", "DC634", "mlMtxPop"}, label);
    require(event_words(0u, "DC634")[H_DEPTH] == 0u, label + ": handler depth before");
    const std::vector<uint32_t> nested = event_words(8u, "DC634");
    const uint32_t key = nested[H_TOP_SP];
    require(nested[H_NODE] == inner && nested[H_DEPTH] == 1u && in_stack(key) && nested[H_OFFSET] == 5u,
        label + ": the inner handler runs under the outer live entry");
    const std::vector<uint32_t> pop = event_words(9u, "mlMtxPop");
    require(pop[P_DEPTH] == 1u && pop[P_TOP_SP] == key && pop[P_TOP_OPENED] == 1u,
        label + ": the outer key/group is still live after the inner handler");
    expect_gfx({LOAD_PUSH, MTX, GROUP_OPEN, 0x20000105u, BILLBOARD_POLICY, 0u, RSP_POP, RSP_POP_BYTES, GROUP_CLOSE,
        GROUP_CLOSE_COUNT}, label);
    require(read_guest_word(BK_HANDLER_DEPTH) == 0u && read_guest_word(handler_sp_at(0u)) == key &&
        read_guest_word(handler_opened_at(0u)) == 1u,
        label + ": handler depth after; the outer entry carried the outer key");
    require(read_guest_word(BK_OFFSET) == 6u, label + ": one real ordinal per billboard entry");
}

void group_billboard_keys() {
    {
        BillboardCase billboard_case;
        billboard_case.pitch_suppressed = true;
        run_billboard(billboard_case, "pitch-suppressed billboard");
    }
    billboard_late_reads();
    nested_zero_child();
    {
        BillboardCase billboard_case;
        billboard_case.owned = false;
        run_billboard(billboard_case, "ID0/unowned billboard");
    }
    {
        BillboardCase billboard_case;
        for (uint32_t i = 0u; i < TOOIE_BK_HANDLER_DEPTH; ++i) {
            billboard_case.enclosing_keys.push_back(0x5EED0000u + i);
        }
        run_billboard(billboard_case, "billboard at full handler capacity");
    }
    {
        BillboardCase billboard_case;
        billboard_case.enclosing_keys = {0x5EED1000u};
        billboard_case.initial_offset = 9u;
        billboard_case.group_id = 0x2000010Au;   // OWNED_ID + 10: the actual entry ordinal
        run_billboard(billboard_case, "owned billboard inside an unrelated handler");
    }
}

// ================= Group 4: selector branch decisions (deliberately unreserved) =================
uint32_t selector_child(uint32_t node, uint32_t position) {
    return node + 0x200u + 0x10u * position;
}
void run_selector(const std::string& label, uint32_t node, int16_t count, int16_t index, uint32_t control,
                  uint32_t readable_children, const std::vector<uint32_t>& expected_positions) {
    reset_case();
    seed_tables(0u);
    std::vector<int32_t> offsets;
    for (uint32_t i = 0u; i < readable_children; ++i) {
        offsets.push_back(int32_t(0x200u + 0x10u * i));
        list_node(selector_child(node, i), 24u, 0);
    }
    selector_node(node, count, index, offsets);
    write_guest_word(CONTROL_WORDS, 2u);   // control0: nonzero and readable
    if (index > 0) {
        write_guest_word(CONTROL_WORDS + 4u * uint32_t(index), control);
    }
    // One unrelated live handler entry encloses the traversal.
    write_guest_word(BK_HANDLER_DEPTH, 1u);
    write_guest_word(handler_sp_at(0u), 0x5EED2000u);
    write_guest_word(handler_opened_at(0u), 7u);
    run_graph(node, output_spans(), label);   // no BK word may change
    std::vector<std::string> expected = {"DD56C"};
    for (size_t i = 0u; i < expected_positions.size(); ++i) {
        expected.push_back("leaf");
    }
    expect_events(expected, label);
    for (size_t i = 0u; i < expected_positions.size(); ++i) {
        require(events[i + 1u].words[O_NODE] == selector_child(node, expected_positions[i]),
            label + ": selected child " + std::to_string(expected_positions[i]));
    }
    require(read_guest_word(BK_HANDLER_DEPTH) == 1u && read_guest_word(handler_sp_at(0u)) == 0x5EED2000u &&
        read_guest_word(handler_opened_at(0u)) == 7u, label + ": the enclosing handler is preserved");
}
void group_selector_decisions() {
    run_selector("selector positive first", SELECTORS + 0x0000u, 3, 5, 1u, 3u, {0u});
    run_selector("selector positive last", SELECTORS + 0x1000u, 3, 5, 3u, 3u, {2u});
    run_selector("selector out of count", SELECTORS + 0x2000u, 3, 5, 4u, 3u, {});
    run_selector("selector index 0 (control0 = 2)", SELECTORS + 0x3000u, 3, 0, 0u, 3u, {});
    run_selector("selector value 0", SELECTORS + 0x4000u, 3, 6, 0u, 3u, {});
    run_selector("selector mask -5 over three", SELECTORS + 0x5000u, 3, 5, 0xFFFFFFFBu, 3u, {0u, 2u});
    run_selector("selector zero count", SELECTORS + 0x6000u, 0, 5, 0xFFFFFFFFu, 2u, {});
    run_selector("selector negative count", SELECTORS + 0x7000u, -2, 5, 1u, 2u, {});
    // The source negation wraps (INT_MIN stays INT_MIN) and the shift is arithmetic: literal positions 31, 32, 33.
    run_selector("selector INT_MIN over 34", SELECTORS + 0x8000u, 34, 5, 0x80000000u, 34u, {31u, 32u, 33u});
}

// ================= Group 5: selector live count/offset, captured control =================
void group_selector_live() {
    const std::string label = "selector rereads count/offset, keeps the entry mask";
    reset_case();
    seed_tables(0u);
    const uint32_t node = LIVE_SELECTOR;
    const uint32_t replacement = node + 0x300u;
    std::vector<int32_t> offsets;
    for (uint32_t i = 0u; i < 4u; ++i) {
        offsets.push_back(int32_t(0x200u + 0x10u * i));
        list_node(selector_child(node, i), 24u, 0);
    }
    list_node(replacement, 24u, 0);
    selector_node(node, 3, 7, offsets);
    write_guest_word(CONTROL_WORDS + 4u * 7u, 0xFFFFFFF7u);   // -9: entry mask 0b1001
    const uint32_t first = selector_child(node, 0u);
    hooks["leaf"] = [node, first](const std::vector<uint32_t>& seen) {
        if (seen[O_NODE] != first) {
            return;
        }
        write_guest_halfword(node + 8u, 4u);             // count 3 -> 4
        write_guest_word(node + 12u + 12u, 0x300u);      // offset3 -> the new child
        write_guest_word(CONTROL_WORDS + 4u * 7u, 1u);   // control -> +1
    };
    Spans allowed_spans = output_spans();
    allowed_spans.push_back(allowed_memory_span(node + 8u, node + 10u));
    allowed_spans.push_back(allowed_word_span(node + 24u));
    allowed_spans.push_back(allowed_word_span(CONTROL_WORDS + 4u * 7u));
    run_graph(node, allowed_spans, label);
    expect_events({"DD56C", "leaf", "leaf"}, label);
    require(events[1].words[O_NODE] == first && events[2].words[O_NODE] == replacement,
        label + ": child0 then the new child3");
    require(read_guest_word(BK_HANDLER_DEPTH) == 0u, label + ": no BK handler entry");
}

// ================= Groups 6 and 7: real reservation and branch history =================
constexpr uint32_t MODEL_CONTROL_INDEX = 9u;
const uint32_t MODEL_SELECTOR = MODEL + 0x40u;
const uint32_t ALT0 = MODEL_SELECTOR + 0x40u;
const uint32_t ALT0_LEAF = ALT0 + 0x10u;
const uint32_t ALT1 = MODEL_SELECTOR + 0x80u;
const uint32_t ALT1_LEAF = ALT1 + 0x20u;

// One immutable admitted type-12 graph with two physical spans.
//   alternative 0: one zero-child type-2 bone, then a leaf;
//   alternative 1: two zero-child type-2 bones, then a leaf.
void build_model_graph() {
    write_guest_word(MODEL + 4u, 0x40u);   // graph root offset; header u16 +0x0A bit 0x40 clear: ordinary modelview root
    selector_node(MODEL_SELECTOR, 2, int16_t(MODEL_CONTROL_INDEX), {0x40, 0x80});
    bone_node(ALT0, 0x10);
    list_node(ALT0_LEAF, 24u, 0);
    bone_node(ALT1, 0x10);
    bone_node(ALT1 + 0x10u, 0x10);
    list_node(ALT1_LEAF, 24u, 0);
}
// Producer inputs of a PLAYER primary-body draw (TooieBkOwner).
// Values: roster birth 1, view 0, phase 0, attachments 0, owner sample ID == drawn ID, one draw level.
void seed_player_producer() {
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, kind)), TOOIE_BK_OWNER_PLAYER);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, birth)), 1u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, view)), 0u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, phase)), 0u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, base_attachment)), 0u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, attachments)), 0u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, own_draw_pending)), 0u);
    write_guest_word(BK_OWNER + uint32_t(offsetof(TooieBkOwner, id)), PLAYER_ID);
    write_guest_word(BK_DRAWN_ID, PLAYER_ID);
    write_guest_word(BK_DRAW_DEPTH, 1u);
}
void begin_player_root(const std::string& label, bool incoming_context) {
    guest_call(candidate::tooie_bk_frame_begin, {}, root_effects(), label + ": frame_begin");
    seed_player_producer();
    if (incoming_context) {
        write_guest_word(BK_OFFSET, 0x11u);
        write_guest_word(BK_USES_BONES, 1u);
        write_guest_word(BK_SKIP_ALL, 1u);
    }
    write_guest_word(CURSOR_SLOT, GFX);
    guest_call(candidate::tooie_bk_root_begin, {BUFFERS, CURSOR_SLOT, MODEL}, root_effects(), label + ": root_begin");
    require((read_guest_word(BK_SELECT_ROOTS) & 1u) == 1u, label + ": actual root preflight reserved the PLAYER root");
    require(read_guest_word(BK_ROOT_DEPTH) == 1u && read_guest_word(BK_OFFSET) == 0u &&
        read_guest_word(BK_USES_BONES) == 0u, label + ": root traversal reset");
    require(read_guest_word(CURSOR_SLOT) == GFX + 16u && read_guest_word(GFX) == GROUP_OPEN &&
        read_guest_word(GFX + 4u) == PLAYER_ID && read_guest_word(GFX + 12u) == 0u,
        label + ": root group written through the cursor local");
    // DE498 publishes its cursor local to b->gfx after the envelope begins.
    write_guest_word(BUFFERS, read_guest_word(CURSOR_SLOT));
}
void end_player_root(const std::string& label) {
    guest_call(candidate::tooie_bk_root_end, {BUFFERS}, root_effects(), label + ": root_end");
    require(read_guest_word(BK_ROOT_DEPTH) == 0u && (read_guest_word(BK_SELECT_ROOTS) & 1u) == 0u,
        label + ": root closed");
    require(read_guest_word(GFX + 16u) == GROUP_CLOSE && read_guest_word(GFX + 20u) == GROUP_CLOSE_COUNT &&
        read_guest_word(BUFFERS) == GFX + 24u, label + ": root group closed after the graph");
}

void reservation_choice(const std::string& label, uint32_t control, const std::vector<std::string>& expected,
                        const std::vector<uint32_t>& bone_offsets, uint32_t leaf, uint32_t leaf_offset) {
    reset_case();
    seed_tables(0u);
    build_model_graph();
    write_guest_word(CONTROL_WORDS + 4u * MODEL_CONTROL_INDEX, control);
    begin_player_root(label, true);
    const uint32_t root_frame = BK_ROOTS;
    require(read_guest_word(root_frame + uint32_t(offsetof(TooieBkRootFrame, outer_offset))) == 0x11u &&
        read_guest_word(root_frame + uint32_t(offsetof(TooieBkRootFrame, outer_uses_bones))) == 1u &&
        read_guest_word(root_frame + uint32_t(offsetof(TooieBkRootFrame, outer_skip_all))) == 1u,
        label + ": incoming context saved");
    run_graph(MODEL_SELECTOR, root_effects(), label);
    expect_events(expected, label);
    require(event_words(0u, "DD56C")[H_DEPTH] == 0u && event_words(0u, "DD56C")[H_OFFSET] == 0u,
        label + ": the selector starts at base ordinal 0");
    for (size_t i = 0u; i < bone_offsets.size(); ++i) {
        require(event_words(1u + i, "CF48")[H_OFFSET] == bone_offsets[i] && events[1u + i].words[H_DEPTH] == 1u,
            label + ": actual bone " + std::to_string(i) + " entry ordinal");
    }
    if (leaf != 0u) {
        const std::vector<uint32_t>& seen = events.back().words;
        require(events.back().name == "leaf" && seen[O_NODE] == leaf && seen[O_OFFSET] == leaf_offset,
            label + ": choice leaf ordinal");
        require(seen[O_DEPTH] == 1u && seen[O_TOP_OPENED] == 0u && in_stack(seen[O_TOP_SP]) &&
            seen[O_TOP_SP] != CURSOR_SLOT && (seen[O_SELECT_ROOTS] & 1u) == 1u,
            label + ": one live selector frame with its own stack key");
    }
    require(read_guest_word(BK_OFFSET) == 3u, label + ": selector end reserves the final physical span 3");
    require(read_guest_word(BK_HANDLER_DEPTH) == 0u, label + ": handler stack balanced");
    end_player_root(label);
    require(read_guest_word(BK_OFFSET) == 0x11u && read_guest_word(BK_USES_BONES) == 1u &&
        read_guest_word(BK_SKIP_ALL) == 1u, label + ": incoming outer offset/uses/skip restored at root close");
}
void group_reservation() {
    reservation_choice("reserved first choice", 1u, {"DD56C", "CF48", "leaf"}, {0u}, ALT0_LEAF, 1u);
    reservation_choice("reserved second choice", 2u, {"DD56C", "CF48", "CF48", "leaf"}, {1u, 2u}, ALT1_LEAF, 3u);
    reservation_choice("reserved no-child control", 0u, {"DD56C"}, {}, 0u, 0u);
}

uint32_t branch_entry(uint32_t id, const std::string& why) {
    uint32_t found = 0u;
    uint32_t matches = 0u;
    for (uint32_t i = 0u; i < TOOIE_BK_BRANCH_ENTRIES; ++i) {
        const uint32_t entry = BK_BRANCHES + uint32_t(sizeof(TooieBkBranch)) * i;
        if (read_guest_word(entry + uint32_t(offsetof(TooieBkBranch, id))) == id) {
            found = entry;
            ++matches;
        }
    }
    require(matches == 1u, why + ": exactly one branch entry for the owner sample");
    return found;
}
uint32_t latch_snap(uint32_t owner, const std::string& why) {
    uint32_t snap = 0u;
    uint32_t matches = 0u;
    for (uint32_t i = 0u; i < TOOIE_BK_BRANCH_LATCHES; ++i) {
        const uint32_t entry = BK_BRANCH_LATCHES + uint32_t(sizeof(TooieBkBranchLatch)) * i;
        if (read_guest_word(entry + uint32_t(offsetof(TooieBkBranchLatch, owner))) == owner) {
            snap = read_guest_word(entry + uint32_t(offsetof(TooieBkBranchLatch, snap)));
            ++matches;
        }
    }
    require(matches == 1u, why + ": exactly one latch for the owner sample");
    return snap;
}

// Four connected constructions on one RAM.
// Certified appearance: mode D_8012C838 = 0 and installed leaf D_8012CEC4 = 0 (synthetic zero).
void group_branch_history() {
    const uint32_t controls[4] = {1u, 1u, 2u, 2u};
    const uint32_t snaps[4] = {1u, 0u, 1u, 0u};
    const uint32_t masks[4] = {1u, 1u, 2u, 2u};
    const uint32_t leaves[4] = {ALT0_LEAF, ALT0_LEAF, ALT1_LEAF, ALT1_LEAF};
    const uint32_t leaf_offsets[4] = {1u, 1u, 3u, 3u};
    const char* const names[4] = {"construction 1 (unknown baseline)", "construction 2 (same choice)",
        "construction 3 (changed visible choice)", "construction 4 (same changed choice)"};
    reset_case();
    seed_tables(0u);
    build_model_graph();
    for (uint32_t k = 0u; k < 4u; ++k) {
        const std::string label = std::string("branch history ") + names[k];
        events.clear();
        lookups = 0u;
        reset_outputs();
        write_guest_word(CONTROL_WORDS + 4u * MODEL_CONTROL_INDEX, controls[k]);
        const uint32_t cuts_before = read_guest_word(BK_BRANCH_CUTS);
        const uint32_t commits_before = read_guest_word(BK_BRANCH_COMMITS);
        begin_player_root(label, false);
        expect_memory(GFX, {GROUP_OPEN, PLAYER_ID, snaps[k] != 0u ? SKIP_POLICY : ROOT_POLICY, 0u},
            label + ": root group policy");
        require(read_guest_word(BK_SKIP_ALL) == snaps[k], label + ": root skip_all follows the branch decision");
        require(read_guest_word(BK_BRANCH_CUTS) - cuts_before == snaps[k], label + ": branch cut delta");
        require(latch_snap(PLAYER_ID, label) == snaps[k], label + ": owner latch");
        const uint32_t entry = branch_entry(PLAYER_ID, label);
        require(read_guest_word(entry + BRANCH_STAGED_VALID) != 0u &&
            read_guest_word(entry + BRANCH_STAGED + SIG_MODEL) == MODEL &&
            read_guest_word(entry + BRANCH_STAGED + SIG_COUNT) == 1u &&
            read_guest_word(entry + BRANCH_STAGED + SIG_MASK0) == masks[k], label + ": staged choice mask");
        run_graph(MODEL_SELECTOR, root_effects(), label);
        require(count_events("leaf") == 1u && events.back().name == "leaf" &&
            events.back().words[O_NODE] == leaves[k] && events.back().words[O_OFFSET] == leaf_offsets[k],
            label + ": connected traversal leaf ordinal");
        end_player_root(label);
        require(read_guest_word(BK_SKIP_ALL) == 0u, label + ": outer skip restored");
        guest_call(candidate::tooie_bk_branch_submitted, {}, root_effects(), label + ": branch_submitted");
        require(read_guest_word(BK_BRANCH_COMMITS) - commits_before == 1u, label + ": one commit");
        require(read_guest_word(entry + BRANCH_COMMITTED_VALID) != 0u &&
            read_guest_word(entry + BRANCH_COMMITTED + SIG_COUNT) == 1u &&
            read_guest_word(entry + BRANCH_COMMITTED + SIG_MASK0) == masks[k], label + ": committed choice mask");
    }
}

// ================= Group 8: fail-closed harness controls =================
uint32_t expected_negatives = 0u;
void expect_negative(const std::string& kind, const std::string& label, const std::function<uint32_t()>& build) {
    reset_case();
    const uint32_t list = build();
    bool caught = false;
    try {
        run_graph(list, graph_effects(), label);
    } catch (const Negative& negative) {
        require(negative.kind == kind,
            label + ": expected a " + kind + " guard, got " + negative.kind + " (" + negative.what() + ")");
        caught = true;
    }
    require(caught, label + ": the harness guard did not fire");
    require(active_handlers == 0u, label + ": host handler counter restored on scope exit");
    // The exception discarded the guest context. Guest unwinding is not claimed to restore SP; RAM is reloaded.
    restore_pristine_ram();
    require(std::memcmp(ram.data(), pristine.data(), RAM_BYTES) == 0, label + ": pristine RAM reloaded");
    ++expected_negatives;
}
void group_fail_closed() {
    expected_negatives = 0u;
    expect_negative("unknown", "unknown dynamic target", [] {
        seed_tables(0u);
        write_guest_word(TABLE_ADDRESS[0] + 4u * 5u, 0x80055550u);   // a word outside the closed map
        list_node(NODES, 5u, 0);
        return NODES;
    });
    require(events.empty(), "unknown target: nothing was forwarded or observed");
    expect_negative("depth", "fourth active actual handler", [] {
        seed_tables(0u);
        seed_camera_context();
        for (uint32_t i = 0u; i < 4u; ++i) {
            billboard_node(NODES + 0x100u * i, 0x100, 0u, NODE_PIVOT);
        }
        return NODES;
    });
    require(count_events("DC634") == 3u, "depth: exactly three actual handlers were forwarded before the rejection");
    expect_negative("budget", "cyclic sibling list", [] {
        seed_tables(0u);
        list_node(NODES, 10u, 0x10);
        list_node(NODES + 0x10u, 10u, -0x10);
        return NODES;
    });
    require(lookups == LOOKUP_BUDGET + 1u, "budget: the lookup budget stopped the cycle");
    require(expected_negatives == 3u, "three expected negatives counted");
    std::cout << "  expected negatives counted: " << expected_negatives << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    const bool negative_route = argc == 2 && std::strcmp(argv[1], "--negative-route") == 0;
    if (argc > 2 || (argc == 2 && !negative_route)) {
        std::cerr << "usage: baseline_graph_operation_test [--negative-route]\n";
        return 2;
    }
    std::cout << "graph operation fixture: 21 actual compiled authored functions (func_800DE2A4, three billboards, "
                 "func_800DD56C, func_800DCF48, 15 BK helpers)\n"
                 "  synthetic 16 MiB RAM with the authenticated linked image; synthetic table/node/control words; "
                 "closed depth-limited lookup (3 handlers, 4 dispatchers, 256 lookups); FR0 only\n"
                 "  boundary doubles: original pivot/matrix math and point/list/leaf handlers\n"
                 "  not claimed: native-runtime registry, RT64, pixels, player, original math, full renderer\n";
    try {
        load_image();
        check_loaded_state();
    } catch (const std::exception& error) {
        std::cout << "FAIL image/state: " << error.what() << '\n';
        return 1;
    }
    if (negative_route) {
        try {
            BillboardCase sabotaged;
            sabotaged.sabotage_row0 = true;
            run_billboard(sabotaged, "negative route (table0 row0 seeded with DC740)");
        } catch (const std::exception& error) {
            std::cout << "negative-route: route assertion fired as required: " << error.what() << '\n';
            return 1;
        }
        std::cout << "negative-route: route assertion did NOT fire\n";
        return 0;
    }
    struct Group {
        const char* name;
        void (*run)();
    };
    const Group groups[] = {
        {"1 dispatcher freshness and routing", group_dispatcher},
        {"2 billboard effects and float ABI", group_billboards},
        {"3 billboard late reads, nested keys and refusal", group_billboard_keys},
        {"4 selector branch decisions", group_selector_decisions},
        {"5 selector live count/offset and captured control", group_selector_live},
        {"6 real physical reservation", group_reservation},
        {"7 connected branch-history submission", group_branch_history},
        {"8 fail-closed harness controls", group_fail_closed}};
    for (const Group& group : groups) {
        try {
            group.run();
        } catch (const std::exception& error) {
            std::cout << "FAIL " << group.name << ": " << error.what() << '\n';
            return 1;
        } catch (...) {
            std::cout << "FAIL " << group.name << ": unknown exception\n";
            return 1;
        }
        std::cout << "PASS " << group.name << '\n';
    }
    std::cout << "graph operation fixture: all 8 groups passed\n";
    return 0;
}
