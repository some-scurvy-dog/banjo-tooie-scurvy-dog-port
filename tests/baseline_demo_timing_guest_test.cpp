// Replay-cadence (demo timing) operation test (O22).
//
// tests/prepare_baseline_demo_timing_fixture.py copies, from the selected boot.c, the three translated guest helpers
// (tooie_demo_begin, tooie_demo_record, tooie_demo_wait) and the two whole guest owners (func_800151BC, the frame-end
// wait, and func_8001608C, the controller update, as *_candidate). It copies the two pinned base raw originals as
// *_original. There is no C++ timing model here: every expected value is an explicit case, the guest state is read at
// its ELF address, and every original callee is a recording double.
//
// Part 1 drives the helpers directly through the guest ABI (a0/a1 in, v0 out): the clamp family, an EOF record, the
// skipped-wait reset, an extra begin, repeated loop queries and the second-first fallback.
// Part 2 runs each original and its candidate from identical memory and context, for both FR mappings:
//   * with no active divisor the candidate's callee trace and final memory equal the original's;
//   * with a pending divisor d, the candidate wait equals the original run with func_80015184 returning d;
//   * entry remains first, promotion follows func_80013500(0x23) and precedes func_80013488. Only the original's exact
//     yield-refusal instrumentation event is removed for comparison, with its count and position independently checked;
//     the candidate has no refusal. The raw entry/promotion rows see the original's 0x20 frame; typed imports see one frame;
//   * the update clears the divisor on entry and records exactly one clamped divisor per replay read. Its record
//     arguments are observed: (divisor, result) after a successful read and (0, 0) after an unavailable one,
//     whose out-parameter the stub leaves unset (A7 reads it only on success). Every run starts from a poisoned
//     stack window, so an uninitialized read cannot pass as zero.
//
// usage: BaselineDemoTimingGuestTest [--deliberately-wrong-expectation]
// The option replaces one expected value with a wrong one. The root can then confirm that the mismatch is reported:
// the test exits 1 with a specific FAIL line.

#include "recomp.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "demo_timing_fixture_config.h"

namespace {

constexpr std::size_t kRdramBytes = 16u * 1024u * 1024u;
constexpr uint32_t kRdramBase = 0x80000000u;
constexpr uint32_t kStackPointer = 0x80300000u;
constexpr uint32_t kStackWindow = 0x400u;  // frames of both owners and their callees' doubles lie below SP
constexpr uint32_t kPendingVram = DEMO_TIMING_STATE_ADDRESS + 0u;
constexpr uint32_t kActiveVram = DEMO_TIMING_STATE_ADDRESS + 4u;
constexpr const char* kWrongExpectationOption = "--deliberately-wrong-expectation";

// Original data words (A7 1E2C940.c and 1E2D890.c).
constexpr uint32_t kStopQueue = 0x80079010u, kRetraceQueue = 0x80079030u, kRetraces = 0x80079138u;
constexpr uint32_t kExtraRetraces = 0x80079704u, kSkipSwap = 0x80078F62u, kShownIndex = 0x80078F60u;
constexpr uint32_t kFramebuffers = 0x80078F80u, kBlackFrames = 0x80079700u, kLastRetraces = 0x80078F64u;
constexpr uint32_t kControllerThread = 0x80079BA8u, kPads = 0x80079B40u, kPadCopy = 0x80079B58u;
constexpr uint32_t kResponded = 0x80079D6Cu, kComboCounts = 0x800799C0u, kHoldCounts = 0x800799E0u;
constexpr uint32_t kCopyCounts = 0x80079AC0u, kPadStates = 0x80079AF8u, kUpdated = 0x80079D69u;

static_assert(DEMO_TIMING_RDRAM_BYTES == kRdramBytes, "generated config and fixture disagree on RDRAM size");
// The helpers' only state accesses: pending (+0) and active (+4). The measured global may be larger; that is never
// a larger write allowance.
constexpr uint32_t kStateFieldBytes = 8u;
static_assert(DEMO_TIMING_STATE_BYTES >= kStateFieldBytes, "measured demo state covers pending and active");

[[noreturn]] void fail(const std::string& scope, const std::string& message) {
    std::printf("FAIL baseline-demo-timing: [%s] %s\n", scope.c_str(), message.c_str());
    std::fflush(stdout);
    std::exit(1);
}

void expect(bool condition, const std::string& scope, const std::string& message) {
    if (!condition) fail(scope, message);
}

std::string hex32(uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof(text), "0x%08X", static_cast<unsigned>(value));
    return text;
}

// ---------------------------------------------------------------------------------------------------------------
// Recording doubles. One script and one trace per run; the doubles read o32 arguments and write v0/f0 only.
// ---------------------------------------------------------------------------------------------------------------
struct Script {
    int32_t getter = 2;
    std::vector<uint32_t> dp{0}, current{0x80100000u}, next{0x80100000u};
    std::vector<int32_t> busy{1}, overlay{0};
    std::size_t dp_at = 0, current_at = 0, next_at = 0, busy_at = 0, overlay_at = 0;
    int32_t shown_index = 1, thread_priority = 0x50;
    int32_t replay = 0, record_result = 0, record_divisor = 0;
    bool rewrite = false;
    uint16_t rewrite_buttons[4] = {};
    int8_t rewrite_sticks[4][2] = {};
    uint8_t rewrite_errors[4] = {};
};

struct Run {
    Script script;
    std::vector<std::string> trace;
    std::vector<std::string> records;  // the candidate's tooie_demo_record arguments
    uint32_t enter_sp = 0, promotion_sp = 0;
    int enter_calls = 0, promotion_calls = 0, yield_refusals = 0;
};

Run* active_run = nullptr;

template <class T>
T next_of(const std::vector<T>& values, std::size_t& at) {
    const T value = values[at < values.size() ? at : values.size() - 1];
    ++at;
    return value;
}

uint32_t a(const recomp_context* ctx, int index) {
    const gpr values[4] = {ctx->r4, ctx->r5, ctx->r6, ctx->r7};
    return uint32_t(values[index]);
}

void record(const char* format, uint32_t x = 0, uint32_t y = 0, uint32_t z = 0) {
    char text[160];
    std::snprintf(text, sizeof(text), format, x, y, z);
    active_run->trace.emplace_back(text);
}

std::string stack_or(uint32_t value) {
    return value < kStackPointer && value >= kStackPointer - kStackWindow ? std::string("stack") : hex32(value);
}

}  // namespace

extern "C" {
#define DEMO_DOUBLE(name) void name(uint8_t* rdram, recomp_context* ctx)
#define DEMO_ALIAS(name, target) DEMO_DOUBLE(name) { target(rdram, ctx); }

DEMO_DOUBLE(double_osSetThreadPri) { (void)rdram; record("osSetThreadPri %08x %d", a(ctx, 0), a(ctx, 1)); ctx->r2 = 0; }
DEMO_DOUBLE(double_osGetThreadPri) {
    (void)rdram; record("osGetThreadPri %08x", a(ctx, 0)); ctx->r2 = (gpr)active_run->script.thread_priority;
}
DEMO_DOUBLE(double_osRecvMesg) {
    record("osRecvMesg %08x %08x %d", a(ctx, 0), a(ctx, 1), a(ctx, 2));
    if (a(ctx, 0) == kRetraceQueue) {
        const int32_t valid = MEM_W(8, (gpr)(int32_t)kRetraceQueue);
        if (valid > 0) MEM_W(8, (gpr)(int32_t)kRetraceQueue) = valid - 1;
        if (a(ctx, 2) == 1) MEM_W(0, (gpr)(int32_t)kRetraces) = MEM_W(0, (gpr)(int32_t)kRetraces) + 1;
    }
    ctx->r2 = 0;
}
DEMO_DOUBLE(double_osYieldThread) { (void)rdram; (void)ctx; record("osYieldThread"); }
DEMO_DOUBLE(double_osViBlack) { (void)rdram; record("osViBlack %d", a(ctx, 0) & 0xFF); }
DEMO_DOUBLE(double_osViSwapBuffer) { (void)rdram; record("osViSwapBuffer %08x", a(ctx, 0)); }
DEMO_DOUBLE(double_osViGetCurrentFramebuffer) {
    (void)rdram; const uint32_t value = next_of(active_run->script.current, active_run->script.current_at);
    record("osViGetCurrentFramebuffer %08x", value); ctx->r2 = (gpr)(int32_t)value;
}
DEMO_DOUBLE(double_osViGetNextFramebuffer) {
    (void)rdram; const uint32_t value = next_of(active_run->script.next, active_run->script.next_at);
    record("osViGetNextFramebuffer %08x", value); ctx->r2 = (gpr)(int32_t)value;
}
DEMO_DOUBLE(double_osDpGetStatus) {
    (void)rdram; const uint32_t value = next_of(active_run->script.dp, active_run->script.dp_at);
    record("osDpGetStatus %d", value); ctx->r2 = (gpr)(int32_t)value;
}

DEMO_ALIAS(osSetThreadPri, double_osSetThreadPri)
DEMO_ALIAS(osSetThreadPri_recomp, double_osSetThreadPri)
DEMO_ALIAS(osGetThreadPri, double_osGetThreadPri)
DEMO_ALIAS(osGetThreadPri_recomp, double_osGetThreadPri)
DEMO_ALIAS(osRecvMesg, double_osRecvMesg)
DEMO_ALIAS(osRecvMesg_recomp, double_osRecvMesg)
DEMO_ALIAS(osYieldThread, double_osYieldThread)
DEMO_ALIAS(osYieldThread_recomp, double_osYieldThread)
DEMO_ALIAS(osViBlack, double_osViBlack)
DEMO_ALIAS(osViBlack_recomp, double_osViBlack)
DEMO_ALIAS(osViSwapBuffer, double_osViSwapBuffer)
DEMO_ALIAS(osViSwapBuffer_recomp, double_osViSwapBuffer)
DEMO_ALIAS(osViGetCurrentFramebuffer, double_osViGetCurrentFramebuffer)
DEMO_ALIAS(osViGetCurrentFramebuffer_recomp, double_osViGetCurrentFramebuffer)
DEMO_ALIAS(osViGetNextFramebuffer, double_osViGetNextFramebuffer)
DEMO_ALIAS(osViGetNextFramebuffer_recomp, double_osViGetNextFramebuffer)
DEMO_ALIAS(osDpGetStatus, double_osDpGetStatus)
DEMO_ALIAS(osDpGetStatus_recomp, double_osDpGetStatus)

DEMO_DOUBLE(func_80013500) { (void)rdram; record("func_80013500 %d", a(ctx, 0)); }
DEMO_DOUBLE(func_80013488) { (void)rdram; (void)ctx; record("func_80013488"); }
DEMO_DOUBLE(func_800134C4) {
    (void)ctx; record("func_800134C4 retraces=%d", uint32_t(MEM_W(0, (gpr)(int32_t)kRetraces)));
}
DEMO_DOUBLE(func_80013474) {
    (void)rdram; const int32_t value = next_of(active_run->script.busy, active_run->script.busy_at);
    record("func_80013474 %d", uint32_t(value)); ctx->r2 = (gpr)value;
}
DEMO_DOUBLE(func_80081D28) {
    (void)rdram; const int32_t value = next_of(active_run->script.overlay, active_run->script.overlay_at);
    record("func_80081D28 %d", uint32_t(value)); ctx->r2 = (gpr)value;
}
DEMO_DOUBLE(func_80014F38) { (void)rdram; record("func_80014F38"); ctx->r2 = (gpr)active_run->script.shown_index; }
// The returned target is not traced, so a candidate run with getter g and divisor d can equal an original run with d.
DEMO_DOUBLE(func_80015184) { (void)rdram; record("func_80015184"); ctx->r2 = (gpr)active_run->script.getter; }
DEMO_DOUBLE(func_80015D60) {
    (void)rdram;
    const int32_t value = int32_t(a(ctx, 0));
    record("func_80015D60 %d %d %d", uint32_t(value), a(ctx, 1), a(ctx, 2));
    ctx->f0.fl = float(value * 1000 + int32_t(a(ctx, 1)) * 10 + int32_t(a(ctx, 2)));
}
DEMO_DOUBLE(func_800A9CAC) { (void)rdram; record("func_800A9CAC"); ctx->r2 = (gpr)active_run->script.replay; }
DEMO_DOUBLE(_glrecord_entrypoint_0) {
    const Script& script = active_run->script;
    record("_glrecord_entrypoint_0 %08x", a(ctx, 0));
    active_run->trace.back() += " divisor=" + stack_or(a(ctx, 1));
    if (script.rewrite) {
        for (uint32_t pad = 0; pad < 4; ++pad) {
            const gpr base = (gpr)(int32_t)(a(ctx, 0) + 6u * pad);
            MEM_H(0, base) = script.rewrite_buttons[pad];
            MEM_B(2, base) = script.rewrite_sticks[pad][0];
            MEM_B(3, base) = script.rewrite_sticks[pad][1];
            MEM_B(4, base) = script.rewrite_errors[pad];
        }
    }
    if (script.record_result) MEM_W(0, (gpr)(int32_t)a(ctx, 1)) = script.record_divisor;
    ctx->r2 = (gpr)script.record_result;
}
DEMO_DOUBLE(func_800A9CDC) { (void)rdram; (void)ctx; record("func_800A9CDC"); }
DEMO_DOUBLE(func_800D8FA0) { (void)rdram; record("func_800D8FA0 %d", a(ctx, 0)); }
DEMO_DOUBLE(func_800DC0C0) { (void)rdram; (void)ctx; record("func_800DC0C0"); }

// The base raw original keeps all three instrumentation rows; the candidate retains only entry/promotion imports.
DEMO_DOUBLE(baseline_first_sync_enter) {
    (void)rdram; record("first-sync enter param=%d", a(ctx, 0));
    active_run->enter_sp = uint32_t(ctx->r29); ++active_run->enter_calls;
}
DEMO_DOUBLE(baseline_first_sync_promotion) {
    (void)rdram; record("first-sync promotion");
    active_run->promotion_sp = uint32_t(ctx->r29); ++active_run->promotion_calls;
}
void baseline_overlay_boundary_refusal(uint8_t* rdram, recomp_context* ctx, uint32_t pc) {
    (void)rdram; (void)ctx;
    expect(pc == 0x800153CCu, "original instrumentation", "unexpected refusal PC");
    record("first-sync yield refusal %08X", pc); ++active_run->yield_refusals;
}
DEMO_ALIAS(tooie_first_sync_enter_recomp, baseline_first_sync_enter)
DEMO_ALIAS(tooie_first_sync_promotion_recomp, baseline_first_sync_promotion)

#undef DEMO_ALIAS
#undef DEMO_DOUBLE

void tooie_demo_begin(uint8_t* rdram, recomp_context* ctx);
void tooie_demo_record(uint8_t* rdram, recomp_context* ctx);
void tooie_demo_wait(uint8_t* rdram, recomp_context* ctx);
void func_800151BC_candidate(uint8_t* rdram, recomp_context* ctx);
void func_8001608C_candidate(uint8_t* rdram, recomp_context* ctx);
void func_800151BC_original(uint8_t* rdram, recomp_context* ctx);
void func_8001608C_original(uint8_t* rdram, recomp_context* ctx);

#include "demo_timing_helpers.inc"
// The candidate's record calls are observed (arguments only); the translated helper then runs unchanged.
void tooie_demo_record_observed(uint8_t* rdram, recomp_context* ctx) {
    if (active_run) {
        char text[64];
        std::snprintf(text, sizeof(text), "record divisor=%d available=%d", int(int32_t(a(ctx, 0))), int(int32_t(a(ctx, 1))));
        active_run->records.emplace_back(text);
    }
    tooie_demo_record(rdram, ctx);
}
#define tooie_demo_record tooie_demo_record_observed
#include "demo_timing_bodies.inc"
#undef tooie_demo_record
#include "demo_timing_originals.inc"
}

namespace {

#define DEMO_SENTINEL_GPR(index) context.r##index = (gpr)(int32_t)(0x5EED0000u + (index))

// Builds a zeroed context with a distinct value in every named GPR, the fixed test stack pointer and the requested FR
// mapping.
void prepare_context(recomp_context& context, int fr_mode) {
    std::memset(&context, 0, sizeof(recomp_context));
    DEMO_SENTINEL_GPR(1); DEMO_SENTINEL_GPR(2); DEMO_SENTINEL_GPR(3); DEMO_SENTINEL_GPR(4); DEMO_SENTINEL_GPR(5);
    DEMO_SENTINEL_GPR(6); DEMO_SENTINEL_GPR(7); DEMO_SENTINEL_GPR(8); DEMO_SENTINEL_GPR(9); DEMO_SENTINEL_GPR(10);
    DEMO_SENTINEL_GPR(11); DEMO_SENTINEL_GPR(12); DEMO_SENTINEL_GPR(13); DEMO_SENTINEL_GPR(14); DEMO_SENTINEL_GPR(15);
    DEMO_SENTINEL_GPR(16); DEMO_SENTINEL_GPR(17); DEMO_SENTINEL_GPR(18); DEMO_SENTINEL_GPR(19); DEMO_SENTINEL_GPR(20);
    DEMO_SENTINEL_GPR(21); DEMO_SENTINEL_GPR(22); DEMO_SENTINEL_GPR(23); DEMO_SENTINEL_GPR(24); DEMO_SENTINEL_GPR(25);
    DEMO_SENTINEL_GPR(26); DEMO_SENTINEL_GPR(27); DEMO_SENTINEL_GPR(28); DEMO_SENTINEL_GPR(30); DEMO_SENTINEL_GPR(31);
    context.r29 = (gpr)(int32_t)kStackPointer;
    context.mips3_float_mode = static_cast<decltype(context.mips3_float_mode)>(fr_mode);
    context.f_odd = fr_mode == 0 ? &context.f0.u32h : &context.f1.u32l;
}

#undef DEMO_SENTINEL_GPR

// The o32 callee-saved state every translated body must restore: s0-s7, sp, fp, ra.
bool callee_saved_equal(const recomp_context& before, const recomp_context& after) {
    return before.r16 == after.r16 && before.r17 == after.r17 && before.r18 == after.r18 && before.r19 == after.r19 &&
           before.r20 == after.r20 && before.r21 == after.r21 && before.r22 == after.r22 && before.r23 == after.r23 &&
           before.r29 == after.r29 && before.r30 == after.r30 && before.r31 == after.r31;
}

class Memory {
public:
    Memory() : bytes_(kRdramBytes, 0) {}
    uint8_t* rdram() { return bytes_.data(); }
    const std::vector<uint8_t>& bytes() const { return bytes_; }
    void word(uint32_t vram, uint32_t value) { uint8_t* rdram = bytes_.data(); MEM_W(0, (gpr)(int32_t)vram) = int32_t(value); }
    uint32_t word(uint32_t vram) { uint8_t* rdram = bytes_.data(); return uint32_t(MEM_W(0, (gpr)(int32_t)vram)); }
    void half(uint32_t vram, uint16_t value) { uint8_t* rdram = bytes_.data(); MEM_H(0, (gpr)(int32_t)vram) = int16_t(value); }
    void byte(uint32_t vram, uint8_t value) { uint8_t* rdram = bytes_.data(); MEM_B(0, (gpr)(int32_t)vram) = int8_t(value); }

private:
    std::vector<uint8_t> bytes_;
};

// ---------------------------------------------------------------------------------------------------------------
// Part 1: the translated helpers through the guest ABI.
// ---------------------------------------------------------------------------------------------------------------
class HelperFixture {
public:
    HelperFixture(int fr_mode, std::string mode) : mode_(std::move(mode)) { prepare_context(ctx_, fr_mode); }

    // Nonzero state before the first begin: its clears are observed, not inherited from zero RAM.
    void seed(uint32_t pending_value, uint32_t active_value) {
        memory_.word(kPendingVram, pending_value);
        memory_.word(kActiveVram, active_value);
    }
    void begin(const std::string& step) {
        call(step, tooie_demo_begin, "begin");
        expect(pending() == 0u && active() == 0u, scope(step), "begin left pending " + std::to_string(pending()) +
               " active " + std::to_string(active()));
    }
    void record(const std::string& step, int32_t divisor, int32_t available, uint32_t expected_pending) {
        const uint32_t active_before = active();
        ctx_.r4 = (gpr)divisor;
        ctx_.r5 = (gpr)available;
        call(step, tooie_demo_record, "record");
        expect(pending() == expected_pending, scope(step), "record pending expected " +
               std::to_string(expected_pending) + " observed " + std::to_string(pending()));
        expect(active() == active_before, scope(step), "record changed active");
    }
    void first_wait(const std::string& step, int32_t original, int32_t expected_r2, uint32_t expected_active) {
        wait(step, true, original, expected_r2);
        expect(pending() == 0u, scope(step), "first wait left pending " + std::to_string(pending()));
        expect(active() == expected_active, scope(step), "first wait active expected " +
               std::to_string(expected_active) + " observed " + std::to_string(active()));
    }
    void loop_wait(const std::string& step, int32_t original, int32_t expected_r2) {
        const uint32_t pending_before = pending(), active_before = active();
        wait(step, false, original, expected_r2);
        expect(pending() == pending_before && active() == active_before, scope(step), "loop wait changed the state");
    }
    // Only the two state words and the helpers' own frame words below SP may be nonzero.
    void check_untouched_memory() const {
        const std::size_t state = DEMO_TIMING_STATE_ADDRESS - kRdramBase;
        const std::size_t frame = kStackPointer - kStackWindow - kRdramBase;
        const auto& bytes = memory_.bytes();
        for (std::size_t offset = 0; offset < bytes.size(); ++offset) {
            const bool in_state = offset >= state && offset < state + kStateFieldBytes;
            const bool in_frame = offset >= frame && offset < frame + kStackWindow;
            if (!in_state && !in_frame && bytes[offset] != 0)
                fail(mode_ + " memory", "helper wrote outside the state and its stack frame at RDRAM offset " +
                     hex32(static_cast<uint32_t>(offset)));
        }
    }

private:
    void wait(const std::string& step, bool first, int32_t original, int32_t expected_r2) {
        ctx_.r4 = (gpr)original;
        ctx_.r5 = (gpr)(first ? 1 : 0);
        call(step, tooie_demo_wait, first ? "first wait" : "loop wait");
        const int32_t observed = int32_t(ctx_.r2);
        expect(observed == expected_r2, scope(step), std::string(first ? "first" : "loop") + " wait r2 expected " +
               std::to_string(expected_r2) + " observed " + std::to_string(observed));
        expect(ctx_.r2 == (gpr)expected_r2, scope(step), "wait result is not sign-extended");
    }
    void call(const std::string& step, void (*helper)(uint8_t*, recomp_context*), const char* what) {
        const recomp_context before = ctx_;
        helper(memory_.rdram(), &ctx_);
        expect(callee_saved_equal(before, ctx_), scope(step), std::string(what) + " changed a callee-saved register");
    }
    uint32_t pending() { return memory_.word(kPendingVram); }
    uint32_t active() { return memory_.word(kActiveVram); }
    std::string scope(const std::string& step) const { return mode_ + " " + step; }

    Memory memory_;
    std::string mode_;
    recomp_context ctx_;
};

struct ClampCase {
    const char* name;
    int32_t divisor;
    int32_t selected;
};

// Recorded divisors are signed. Available records clamp to 1..15, including the INT32 bounds.
constexpr ClampCase kClampCases[] = {
    {"INT32_MIN", INT32_MIN, 1}, {"-1", -1, 1}, {"0", 0, 1}, {"1", 1, 1},
    {"15", 15, 15}, {"16", 16, 15}, {"INT32_MAX", INT32_MAX, 15},
};

void run_helper_cases(HelperFixture& fixture, bool wrong_expectation) {
    fixture.seed(0xFFFFFFFFu, 0x0000000Fu);
    for (const ClampCase& clamp : kClampCases) {
        // Available record: the first wait selects the clamped divisor and the loop wait keeps it.
        const std::string available = std::string("clamp ") + clamp.name;
        int32_t first_expected = clamp.selected;
        if (wrong_expectation && clamp.divisor == INT32_MAX) {
            first_expected = 14;  // Deliberately wrong: the actual helper clamps INT32_MAX to 15.
        }
        fixture.begin(available);
        fixture.record(available, clamp.divisor, 1, static_cast<uint32_t>(clamp.selected));
        fixture.first_wait(available, -7, first_expected, static_cast<uint32_t>(clamp.selected));
        fixture.loop_wait(available, 4, clamp.selected);

        // EOF record (unavailable): pending is 0, so the first wait keeps the original value.
        const std::string end_of_file = std::string("EOF ") + clamp.name;
        fixture.begin(end_of_file);
        fixture.record(end_of_file, clamp.divisor, 0, 0u);
        fixture.first_wait(end_of_file, -7, -7, 0u);
    }
    // Skipped-wait reset: a begin between a record and its first wait discards the divisor.
    fixture.begin("skipped-wait reset");
    fixture.record("skipped-wait reset", 7, 1, 7u);
    fixture.begin("skipped-wait reset");
    fixture.first_wait("skipped-wait reset", -7, -7, 0u);
    // Extra begin: only the record after the extra begin reaches the next first wait.
    fixture.begin("extra begin");
    fixture.record("extra begin", 7, 1, 7u);
    fixture.begin("extra begin");
    fixture.record("extra begin", 3, 1, 3u);
    fixture.first_wait("extra begin", 1, 3, 3u);
    // Repeated loop: loop waits keep the frame's active divisor.
    fixture.loop_wait("repeated loop", 2, 3);
    fixture.loop_wait("repeated loop", -9, 3);
    // Second first: a first wait without a new record falls back to the original value.
    fixture.first_wait("second first fallback", -7, -7, 0u);
}

// ---------------------------------------------------------------------------------------------------------------
// Part 2: whole owners against their pinned originals.
// ---------------------------------------------------------------------------------------------------------------
struct WaitCase {
    const char* name;
    int32_t param;
    int32_t getter;           // candidate getter
    int32_t original_getter;  // the original's oracle getter: the active divisor when one applies
    uint32_t pending, active; // candidate state before the call
    uint32_t retraces, extra, valid;
    uint16_t skip;
    uint32_t black;
    std::vector<uint32_t> dp, current, next;
    std::vector<int32_t> busy, overlay;
    uint32_t expected_active; // candidate state after the call (pending is always 0)
    std::size_t expected_yields = 0; // independent scripted loop count, not learned from either trace
};

struct UpdateCase {
    const char* name;
    int32_t replay, result, divisor;
    bool rewrite;
    uint32_t pending, active;  // candidate state before the call
    uint32_t expected_pending; // candidate state after the call (active is always 0)
};

void seed_common(Memory& memory) {
    memory.word(kFramebuffers + 0, 0x80100000u);
    memory.word(kFramebuffers + 4, 0x80200000u);
    memory.word(kFramebuffers + 8, 0x80300000u - 0x10000u);
    for (uint32_t index = 0; index < 56; ++index) memory.word(kHoldCounts + 4 * index, index % 7);
    for (uint32_t index = 0; index < 14; ++index) memory.word(kCopyCounts + 4 * index, 100 + index);
    for (uint32_t index = 0; index < 8; ++index) memory.word(kComboCounts + 4 * index, 50 + index);
    for (uint32_t pad = 0; pad < 4; ++pad) {
        memory.half(kPadStates + 16 * pad + 0, uint16_t(0x1230 + pad));  // current
        memory.half(kPadStates + 16 * pad + 2, uint16_t(0x0F0F));        // previous
        memory.byte(kResponded + pad, 9);
    }
    memory.word(kControllerThread, 0x7A7A7A7Au);
}

void seed_pads(Memory& memory) {
    const uint16_t buttons[4] = {0x8000 | 0x0020 | 0x0010 | 0x4000, 0x2000 | 0x1000 | 0x0001, 0x0020 | 0x0010, 0x0F0E};
    const int8_t sticks[4][2] = {{70, -70}, {5, -5}, {-128, 127}, {0, 0}};
    const uint8_t errors[4] = {0, 0, 8, 0};
    for (uint32_t pad = 0; pad < 4; ++pad) {
        memory.half(kPads + 6 * pad, buttons[pad]);
        memory.byte(kPads + 6 * pad + 2, uint8_t(sticks[pad][0]));
        memory.byte(kPads + 6 * pad + 3, uint8_t(sticks[pad][1]));
        memory.byte(kPads + 6 * pad + 4, errors[pad]);
    }
}

struct Outcome {
    Run run;
    std::unique_ptr<Memory> memory;
};

template <class Seed>
Outcome execute(void (*body)(uint8_t*, recomp_context*), int fr_mode, const Script& script, Seed seed,
                int32_t param, const std::string& scope) {
    Outcome outcome;
    outcome.run.script = script;
    outcome.memory = std::make_unique<Memory>();
    seed(*outcome.memory);
    // Non-zero garbage below SP for both runs, so a read of an unset stack word cannot pass as zero.
    for (uint32_t vram = kStackPointer - kStackWindow; vram < kStackPointer; vram += 4u) outcome.memory->word(vram, 0xA5A5A5A5u);
    recomp_context ctx;
    prepare_context(ctx, fr_mode);
    ctx.r4 = (gpr)param;
    const recomp_context before = ctx;
    active_run = &outcome.run;
    body(outcome.memory->rdram(), &ctx);
    active_run = nullptr;
    expect(callee_saved_equal(before, ctx), scope, "body changed a callee-saved register");
    return outcome;
}

void compare(const Outcome& original, const Outcome& candidate, const std::string& scope,
             std::size_t expected_yield_refusals = 0) {
    // Remove only the authenticated original instrumentation event. Never filter the candidate or a real call.
    const std::string refusal = "first-sync yield refusal 800153CC";
    std::vector<std::string> expected;
    std::size_t removed = 0;
    for (std::size_t index = 0; index < original.run.trace.size(); ++index) {
        const auto& event = original.run.trace[index];
        if (event == refusal) {
            expect(index + 1 < original.run.trace.size() && original.run.trace[index + 1] == "osYieldThread",
                   scope, "original refusal is not immediately before its yield");
            ++removed;
        } else {
            expected.push_back(event);
        }
    }
    expect(removed == expected_yield_refusals && original.run.yield_refusals == int(expected_yield_refusals),
           scope, "original refusal count differs from the scripted loop count");
    expect(candidate.run.yield_refusals == 0, scope, "candidate called retired refusal instrumentation");
    const auto& observed = candidate.run.trace;
    for (std::size_t index = 0; index < expected.size() || index < observed.size(); ++index) {
        const std::string want = index < expected.size() ? expected[index] : "<end>";
        const std::string have = index < observed.size() ? observed[index] : "<end>";
        expect(want == have, scope, "call " + std::to_string(index) + " expected '" + want + "' observed '" + have + "'");
    }
    // The owners' frames differ; the stack window below SP and the candidate-only two state words are compared apart.
    const std::size_t state = DEMO_TIMING_STATE_ADDRESS - kRdramBase;
    const std::size_t frame = kStackPointer - kStackWindow - kRdramBase;
    const auto& a_bytes = original.memory->bytes();
    const auto& b_bytes = candidate.memory->bytes();
    for (std::size_t offset = 0; offset < a_bytes.size(); ++offset) {
        if ((offset >= state && offset < state + kStateFieldBytes) || (offset >= frame && offset < frame + kStackWindow))
            continue;
        if (a_bytes[offset] != b_bytes[offset])
            fail(scope, "memory differs from the original at RDRAM offset " + hex32(static_cast<uint32_t>(offset)));
    }
}

std::size_t position(const std::vector<std::string>& trace, const std::string& event, std::size_t from = 0) {
    for (std::size_t index = from; index < trace.size(); ++index)
        if (trace[index] == event) return index;
    return trace.size();
}

void run_wait_case(const WaitCase& item, int fr_mode, const std::string& mode) {
    const std::string scope = mode + " " + item.name;
    Script script;
    script.dp = item.dp; script.current = item.current; script.next = item.next;
    if (!item.busy.empty()) script.busy = item.busy;
    if (!item.overlay.empty()) script.overlay = item.overlay;
    const auto seed = [&](Memory& memory) {
        seed_common(memory);
        memory.word(kRetraces, item.retraces);
        memory.word(kExtraRetraces, item.extra);
        memory.word(kRetraceQueue + 8, item.valid);
        memory.half(kSkipSwap, item.skip);
        memory.word(kBlackFrames, item.black);
    };
    Script original_script = script;
    original_script.getter = item.original_getter;
    script.getter = item.getter;
    const Outcome original = execute(func_800151BC_original, fr_mode, original_script, seed, item.param, scope + " original");
    const auto candidate_seed = [&](Memory& memory) {
        seed(memory);
        memory.word(kPendingVram, item.pending);
        memory.word(kActiveVram, item.active);
    };
    Outcome candidate = execute(func_800151BC_candidate, fr_mode, script, candidate_seed, item.param, scope + " candidate");
    compare(original, candidate, scope, item.expected_yields);

    const auto& trace = candidate.run.trace;
    expect(!trace.empty() && trace[0] == "first-sync enter param=" + std::to_string(item.param), scope, "first-sync entry is not first");
    const std::size_t promotion = position(trace, "first-sync promotion");
    expect(promotion > 0 && promotion + 1 < trace.size() && trace[promotion - 1] == "func_80013500 35" &&
           trace[promotion + 1] == "func_80013488", scope, "promotion is not between func_80013500(0x23) and func_80013488");
    std::size_t yields = 0;
    for (std::size_t index = 0; index < trace.size(); ++index) {
        if (trace[index] != "osYieldThread") continue;
        ++yields;
    }
    expect(yields == item.expected_yields, scope, "candidate yield count differs from the scripted loop count");
    expect(candidate.run.enter_calls == 1 && candidate.run.promotion_calls == 1 &&
           candidate.run.yield_refusals == 0, scope, "first-sync call counts");
    // The raw rows see the original's 0x20 frame between entry and promotion; the typed imports see one guest frame.
    expect(original.run.enter_sp == kStackPointer && original.run.promotion_sp + 0x20u == original.run.enter_sp, scope,
           "original raw rows: entry at caller SP and promotion 0x20 below it");
    expect(candidate.run.enter_sp < kStackPointer && candidate.run.promotion_sp == candidate.run.enter_sp, scope,
           "typed imports: one guest frame for entry and promotion");

    expect(candidate.memory->word(kPendingVram) == 0u && candidate.memory->word(kActiveVram) == item.expected_active,
           scope, "demo state after the wait: pending " + std::to_string(candidate.memory->word(kPendingVram)) +
           " active " + std::to_string(candidate.memory->word(kActiveVram)));
}

void run_update_case(const UpdateCase& item, int fr_mode, const std::string& mode) {
    const std::string scope = mode + " " + item.name;
    Script script;
    script.replay = item.replay; script.record_result = item.result; script.record_divisor = item.divisor;
    script.rewrite = item.rewrite;
    const uint16_t rewritten[4] = {0x0010 | 0x0020 | 0x0008, 0, 0x4000, 0xFFFF};
    const int8_t sticks[4][2] = {{12, 34}, {0, 0}, {-1, 1}, {127, -128}};
    const uint8_t errors[4] = {0, 8, 0, 0};
    for (int pad = 0; pad < 4; ++pad) {
        script.rewrite_buttons[pad] = rewritten[pad];
        script.rewrite_sticks[pad][0] = sticks[pad][0];
        script.rewrite_sticks[pad][1] = sticks[pad][1];
        script.rewrite_errors[pad] = errors[pad];
    }
    const auto seed = [&](Memory& memory) { seed_common(memory); seed_pads(memory); };
    const Outcome original = execute(func_8001608C_original, fr_mode, script, seed, 0, scope + " original");
    const auto candidate_seed = [&](Memory& memory) {
        seed(memory);
        memory.word(kPendingVram, item.pending);
        memory.word(kActiveVram, item.active);
    };
    Outcome candidate = execute(func_8001608C_candidate, fr_mode, script, candidate_seed, 0, scope + " candidate");
    compare(original, candidate, scope);
    expect(candidate.run.enter_calls == 0 && candidate.run.promotion_calls == 0 && candidate.run.yield_refusals == 0,
           scope, "the update calls no first-sync service");
    // One record per replay read: (divisor, result) on success, (0, 0) when unavailable (never the unset word).
    std::vector<std::string> expected_records;
    if (item.replay)
        expected_records.push_back("record divisor=" + std::to_string(item.result ? item.divisor : 0) +
                                   " available=" + std::to_string(item.result));
    std::string observed_records;
    for (const std::string& entry : candidate.run.records) observed_records += " '" + entry + "'";
    expect(candidate.run.records == expected_records, scope, "record arguments:" + observed_records);
    expect(candidate.memory->word(kPendingVram) == item.expected_pending && candidate.memory->word(kActiveVram) == 0u,
           scope, "demo state after the update: pending " + std::to_string(candidate.memory->word(kPendingVram)) +
           " active " + std::to_string(candidate.memory->word(kActiveVram)));
}

const std::vector<WaitCase>& wait_cases() {
    static const std::vector<WaitCase> cases = {
        // No active divisor: the candidate equals the original exactly.
        {"wait plain", 1, 2, 2, 0, 0, 0, 0, 1, 0, 0, {0, 0}, {0x80100000u}, {0x80200000u, 0x80100000u}, {}, {}, 0},
        {"wait param0", 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        {"wait enough retraces", 1, 2, 2, 0, 0, 5, 0, 3, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        {"wait extra retrace", 1, 4, 4, 0, 0, 0, 1, 0, 0, 0, {0}, {0x80100000u}, {0x80200000u, 0x80200000u, 0x80100000u}, {}, {}, 0},
        {"wait skip swap", 1, 2, 2, 0, 0, 0, 0, 0, 1, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        {"wait unblank", 1, 2, 2, 0, 0, 0, 0, 0, 0, 1, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        {"wait black countdown", 1, 2, 2, 0, 0, 0, 0, 0, 0, 3, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        {"wait dp frozen", 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, {2}, {0x80100000u}, {0x80200000u}, {}, {}, 0},
        {"wait dp freeze mid", 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, {0, 2}, {0x80100000u}, {0x80200000u}, {}, {}, 0},
        {"wait yield loop", 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {0, 0, 0, 1}, {1, 1, 0}, 0, 2},
        {"wait stale active", 1, 3, 3, 0, 7, 0, 0, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 0},
        // Pending divisor d: the candidate with getter g equals the original with getter d; d becomes active.
        {"divisor 4 over getter 2", 1, 2, 4, 4, 0, 0, 0, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 4},
        {"divisor 1 under getter 3", 1, 3, 1, 1, 9, 0, 0, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 1},
        {"divisor 15 extra 2", 1, 2, 15, 15, 0, 3, 2, 0, 0, 0, {0}, {0x80100000u}, {0x80100000u}, {}, {}, 15},
    };
    return cases;
}

const std::vector<UpdateCase>& update_cases() {
    static const std::vector<UpdateCase> cases = {
        {"update no replay", 0, 0, 0, false, 9, 9, 0},
        {"update replay record 5", 1, 1, 5, true, 9, 9, 5},
        {"update replay record 0", 1, 1, 0, false, 0, 0, 1},
        {"update replay record 99", 1, 1, 99, true, 0, 0, 15},
        {"update replay record -3", 1, 1, -3, true, 0, 0, 1},
        {"update replay end", 1, 0, 7, true, 3, 3, 0},
    };
    return cases;
}

void check_fixture_layout() {
    const std::string scope = "layout";
    const uint64_t state = DEMO_TIMING_STATE_ADDRESS;
    const uint64_t state_end = state + DEMO_TIMING_STATE_BYTES;
    expect(state >= kRdramBase && state_end <= uint64_t(kRdramBase) + kRdramBytes && state % 4u == 0u, scope,
           "ELF state " + hex32(DEMO_TIMING_STATE_ADDRESS) + " is outside the disposable 16 MiB RDRAM or unaligned");
    expect(state_end <= kStackPointer - kStackWindow || state >= kStackPointer, scope,
           "ELF state overlaps the fixture's fixed stack window");
    expect(state_end <= 0x80078F60u || state >= 0x80079F00u, scope, "ELF state overlaps the original data words");
}

}  // namespace

int main(int argc, char** argv) {
    bool wrong_expectation = false;
    if (argc == 2 && std::string_view(argv[1]) == kWrongExpectationOption) {
        wrong_expectation = true;
    } else if (argc != 1) {
        std::fprintf(stderr, "usage: %s [%s]\n", argv[0], kWrongExpectationOption);
        return 2;
    }
    check_fixture_layout();
    struct Mode {
        int fr_mode;
        const char* name;
    };
    const Mode modes[] = {{0, "FR0"}, {1, "FR1"}};
    for (const Mode& mode : modes) {
        auto fixture = std::make_unique<HelperFixture>(mode.fr_mode, mode.name);
        run_helper_cases(*fixture, wrong_expectation);
        fixture->check_untouched_memory();
    }
    for (const Mode& mode : modes) {
        for (const WaitCase& item : wait_cases()) run_wait_case(item, mode.fr_mode, mode.name);
        for (const UpdateCase& item : update_cases()) run_update_case(item, mode.fr_mode, mode.name);
    }
    std::printf("PASS baseline-demo-timing translated_helpers=3 whole_owners=2 pinned_originals=2 fr_mappings=2 "
                "signed_bounds=7 available_EOF=7 skipped_wait_reset=1 extra_begin=1 repeated_loop=2 "
                "second_first_fallback=1 wait_cases=%zu update_cases=%zu state=%s\n",
                wait_cases().size(), update_cases().size(), hex32(DEMO_TIMING_STATE_ADDRESS).c_str());
    return 0;
}
