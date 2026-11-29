// E/O21: the selected image's whole guest PRE bodies versus the pinned baseline/raw originals, from identical memory.
// Recording doubles stand in for every original callee and the PRE scope helpers; no render, camera-policy or player verdict.
#include "recomp.h"
#if !defined(TOOIE_PRE_BFD6C_FRAME_BYTES) || !defined(TOOIE_PRE_BFF28_FRAME_BYTES) || !defined(TOOIE_PRE_BFF4C_FRAME_BYTES)
#error Supply the measured PRE body frames from the selected receipt
#endif
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

extern "C" {
void func_800E3CB8(uint8_t*, recomp_context*);
void func_800E3C8C(uint8_t*, recomp_context*);
void func_800E3980(uint8_t*, recomp_context*);
void func_800E44FC(uint8_t*, recomp_context*);
void func_800BFD00(uint8_t*, recomp_context*);
void func_800DF738(uint8_t*, recomp_context*);
void func_800DF7DC(uint8_t*, recomp_context*);
void func_800DF818(uint8_t*, recomp_context*);
void func_800DF4B0(uint8_t*, recomp_context*);
void func_800DE448(uint8_t*, recomp_context*);
void func_800EA340(uint8_t*, recomp_context*);
void _glid_entrypoint_6(uint8_t*, recomp_context*);
void _glid_entrypoint_5(uint8_t*, recomp_context*);
void _gcskyDll_entrypoint_0(uint8_t*, recomp_context*);
void _gcskyDll_entrypoint_1(uint8_t*, recomp_context*);
void tooie_pre_background_begin(uint8_t*, recomp_context*);
void tooie_pre_background_end(uint8_t*, recomp_context*);
void tooie_pre_background_reset(uint8_t*, recomp_context*);
void tooie_bridge_required_stop(uint8_t*, recomp_context*);
}
// The candidates: func_800BFD6C, func_800BFF28 and func_800BFF4C, extracted from the selected image's boot.c.
#include "pre_background_candidate_fixture.inc"
// The originals: the same names from pinned baseline/raw, renamed so both sets link side by side.
#define func_800BFD6C func_800BFD6C_original
#include "original_bfd6c_fixture.inc"
#undef func_800BFD6C
#define func_800BFF28 func_800BFF28_original
#include "original_bff28_fixture.inc"
#undef func_800BFF28
#define func_800BFF4C func_800BFF4C_original
#include "original_bff4c_fixture.inc"
#undef func_800BFF4C

namespace {
constexpr uint32_t table = 0x80128770;      // original D_80128770
constexpr uint32_t image = 0x80801000;      // the selected camera image (the candidate reads its 5.0f literal there)
constexpr uint32_t stack = 0x80600000;
constexpr uint32_t stack_window = 512;
constexpr uint32_t home_bytes = 16;
constexpr uint32_t graphics = 0x80345670;   // A7 param_0, forwarded to func_800E44FC
constexpr uint32_t unused_arg1 = 0x13572468;
constexpr uint32_t stop_site = 7;           // PRE_STOP_SCOPE_CLOSE
// Original frames from the A7 object (addiu sp,-0x78 / -0x18 / -0x18).
constexpr size_t original_frames[3] = {0x78, 0x18, 0x18};
constexpr size_t candidate_frames[3] = {TOOIE_PRE_BFD6C_FRAME_BYTES, TOOIE_PRE_BFF28_FRAME_BYTES,
                                        TOOIE_PRE_BFF4C_FRAME_BYTES};
static_assert(TOOIE_PRE_BFD6C_FRAME_BYTES > 0 && TOOIE_PRE_BFD6C_FRAME_BYTES < stack_window);
static_assert(TOOIE_PRE_BFF28_FRAME_BYTES > 0 && TOOIE_PRE_BFF28_FRAME_BYTES < stack_window);
static_assert(TOOIE_PRE_BFF4C_FRAME_BYTES > 0 && TOOIE_PRE_BFF4C_FRAME_BYTES < stack_window);

gpr recomp_context::* const saved_gpr[] = {
    &recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r29, &recomp_context::r30, &recomp_context::r31};
fpr recomp_context::* const saved_fpr[] = {
    &recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};

gpr guest(uint32_t p) { return S32(p); }
void require(bool value, const char* why) {
    if (!value) throw std::runtime_error(why);
}
uint32_t bits(float value) {
    uint32_t word;
    std::memcpy(&word, &value, sizeof(word));
    return word;
}

// The fields of D_80128770 these bodies read, at their A7 offsets.
struct Layers {
    uint32_t unk0[2] = {0x111, 0x222};                        // 0x000 func_800DF738 argument
    uint32_t handle[2] = {0x80300000, 0x80300100};            // 0x008 _glid_entrypoint_6/5 handle
    uint32_t model[2] = {0x80310000, 0x80310200};             // 0x010 model (D_80128780)
    uint32_t unk18[2] = {0x333, 0x444};                       // 0x018 func_800DF7DC argument
    uint32_t frame[2][2] = {{0xA0, 0}, {0xB0, 0}};            // 0x020 func_800DF818 argument; [1] enables the swap
    float rotation_speed[2] = {1.5f, 2.5f};                   // 0x120
    float scale[2] = {0.75f, 1.25f};                          // 0x128
    float far_plane = 4000.0f;                                // 0x130
    float timer = 2.0f;                                       // 0x134
    uint32_t frame_index[2] = {0, 1};                         // 0x138
};
void write_layers(uint8_t* rdram, const Layers& l) {
    for (uint32_t s = 0; s < 2; s++) {
        MEM_W(0, guest(table + 0x000 + 4 * s)) = int32_t(l.unk0[s]);
        MEM_W(0, guest(table + 0x008 + 4 * s)) = int32_t(l.handle[s]);
        MEM_W(0, guest(table + 0x010 + 4 * s)) = int32_t(l.model[s]);
        MEM_W(0, guest(table + 0x018 + 4 * s)) = int32_t(l.unk18[s]);
        MEM_W(0, guest(table + 0x020 + 8 * s)) = int32_t(l.frame[s][0]);
        MEM_W(0, guest(table + 0x024 + 8 * s)) = int32_t(l.frame[s][1]);
        MEM_W(0, guest(table + 0x120 + 4 * s)) = int32_t(bits(l.rotation_speed[s]));
        MEM_W(0, guest(table + 0x128 + 4 * s)) = int32_t(bits(l.scale[s]));
        MEM_W(0, guest(table + 0x138 + 4 * s)) = int32_t(l.frame_index[s]);
    }
    MEM_W(0, guest(table + 0x130)) = int32_t(bits(l.far_plane));
    MEM_W(0, guest(table + 0x134)) = int32_t(bits(l.timer));
}

struct Event {
    std::string name;
    std::vector<uint32_t> args;
};
bool operator==(const Event& a, const Event& b) { return a.name == b.name && a.args == b.args; }
using Trace = std::vector<Event>;

// Per-run behavior of the doubles.
struct Script {
    std::vector<uint32_t> ea340;                              // func_800EA340 result per call (0 after the list)
    int refuse_end = -1;                                      // index of the end call that reports "cannot close"
    std::vector<std::pair<uint32_t, uint32_t>> glid6_writes;  // per _glid_entrypoint_6 call: (address, word); 0 = none
};
struct StopReached { uint32_t site; };

constexpr float saved_near = 7.0f, saved_far = 9000.0f;
constexpr float view_position[3] = {10.0f, 20.0f, 30.0f};
Trace events;
Script script;
uint32_t position_buffer = 0;
unsigned ea340_calls = 0, end_calls = 0, glid6_calls = 0;

void record(const char* name, std::vector<uint32_t> args = {}) { events.push_back({name, std::move(args)}); }
uint32_t reg_arg(const recomp_context* c, int index) {
    const gpr values[4] = {c->r4, c->r5, c->r6, c->r7};
    return uint32_t(values[index]);
}
void clobber_volatile(recomp_context* c) {
    c->r1 = 0x101; c->r2 = 0x102; c->r3 = 0x103;
    c->r4 = 0x104; c->r5 = 0x105; c->r6 = 0x106; c->r7 = 0x107;
    c->r8 = 0x108; c->r9 = 0x109; c->r10 = 0x10A; c->r11 = 0x10B;
    c->r12 = 0x10C; c->r13 = 0x10D; c->r14 = 0x10E; c->r15 = 0x10F;
    c->r24 = 0x118; c->r25 = 0x119; c->hi = 0x1234; c->lo = 0x5678;
    c->f0.u64 = c->f2.u64 = c->f4.u64 = c->f6.u64 = c->f8.u64 = 0xABCDEF;
    c->f10.u64 = c->f12.u64 = c->f14.u64 = c->f16.u64 = c->f18.u64 = 0xFEDCBA;
}
}  // namespace

// ---- Recording doubles of the original callees, then of the PRE scope helpers and the stop service.
extern "C" void func_800E3CB8(uint8_t* rdram, recomp_context* c) {
    MEM_W(0, c->r4) = int32_t(bits(saved_near));
    MEM_W(0, c->r5) = int32_t(bits(saved_far));
    record("func_800E3CB8");
    clobber_volatile(c);
}
extern "C" void func_800E3C8C(uint8_t*, recomp_context* c) {
    record("func_800E3C8C", {c->f12.u32l, c->f14.u32l});
    clobber_volatile(c);
}
extern "C" void func_800E3980(uint8_t* rdram, recomp_context* c) {
    position_buffer = reg_arg(c, 0);
    for (uint32_t k = 0; k < 3; k++) MEM_W(4 * k, c->r4) = int32_t(bits(view_position[k]));
    record("func_800E3980");
    clobber_volatile(c);
}
extern "C" void func_800E44FC(uint8_t*, recomp_context* c) {
    record("func_800E44FC", {reg_arg(c, 0)});
    clobber_volatile(c);
}
extern "C" void func_800BFD00(uint8_t*, recomp_context* c) {
    record("func_800BFD00");
    clobber_volatile(c);
}
extern "C" void func_800DF738(uint8_t*, recomp_context* c) { record("func_800DF738", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void func_800DF7DC(uint8_t*, recomp_context* c) { record("func_800DF7DC", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void func_800DF818(uint8_t*, recomp_context* c) { record("func_800DF818", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void func_800DF4B0(uint8_t*, recomp_context* c) { record("func_800DF4B0", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void func_800DE448(uint8_t* rdram, recomp_context* c) {
    // Values, not stack addresses: position words, "position is the func_800E3980 buffer", rotation words,
    // scale bits (a2), arg3 (a3) and the fifth (stack) argument, the model.
    record("func_800DE448", {
        uint32_t(MEM_W(0, c->r4)), uint32_t(MEM_W(4, c->r4)), uint32_t(MEM_W(8, c->r4)),
        uint32_t(reg_arg(c, 0) == position_buffer),
        uint32_t(MEM_W(0, c->r5)), uint32_t(MEM_W(4, c->r5)), uint32_t(MEM_W(8, c->r5)),
        reg_arg(c, 2), reg_arg(c, 3), uint32_t(MEM_W(0x10, c->r29))});
    clobber_volatile(c);
}
extern "C" void func_800EA340(uint8_t*, recomp_context* c) {
    const uint32_t result = ea340_calls < script.ea340.size() ? script.ea340[ea340_calls] : 0;
    ea340_calls++;
    record("func_800EA340");
    clobber_volatile(c);
    c->r2 = result;
}
extern "C" void _glid_entrypoint_6(uint8_t* rdram, recomp_context* c) {
    record("_glid_entrypoint_6", {reg_arg(c, 0), reg_arg(c, 1)});
    if (glid6_calls < script.glid6_writes.size() && script.glid6_writes[glid6_calls].first) {
        MEM_W(0, guest(script.glid6_writes[glid6_calls].first)) = int32_t(script.glid6_writes[glid6_calls].second);
    }
    glid6_calls++;
    clobber_volatile(c);
}
extern "C" void _glid_entrypoint_5(uint8_t*, recomp_context* c) { record("_glid_entrypoint_5", {reg_arg(c, 0), reg_arg(c, 1)}); clobber_volatile(c); }
extern "C" void _gcskyDll_entrypoint_0(uint8_t*, recomp_context* c) { record("_gcskyDll_entrypoint_0", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void _gcskyDll_entrypoint_1(uint8_t*, recomp_context* c) { record("_gcskyDll_entrypoint_1", {reg_arg(c, 0)}); clobber_volatile(c); }
extern "C" void tooie_pre_background_begin(uint8_t*, recomp_context* c) {
    record("begin", {reg_arg(c, 0), reg_arg(c, 1)});
    clobber_volatile(c);
}
extern "C" void tooie_pre_background_end(uint8_t*, recomp_context* c) {
    const bool refuse = int(end_calls) == script.refuse_end;
    end_calls++;
    record("end");
    clobber_volatile(c);
    c->r2 = refuse ? 1 : 0;
}
extern "C" void tooie_pre_background_reset(uint8_t*, recomp_context* c) {
    record("reset");
    clobber_volatile(c);
}
extern "C" void tooie_bridge_required_stop(uint8_t*, recomp_context* c) {
    record("stop", {reg_arg(c, 0)});
    throw StopReached{reg_arg(c, 0)};
}

namespace {
std::vector<uint8_t> image_memory;   // 16 MiB of 0xCD with the selected image words at 0x80801000

void load_image(const char* path) {
    std::ifstream file(path, std::ios::binary);
    const std::vector<char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    require(!bytes.empty() && bytes.size() % 4 == 0 && bytes.size() <= 0x7FF000, "selected camera image boot.bin");
    image_memory.assign(16 * 1024 * 1024, 0xCD);
    uint8_t* rdram = image_memory.data();
    for (size_t i = 0; i < bytes.size(); i += 4) {
        const uint32_t word = uint32_t(uint8_t(bytes[i])) << 24 | uint32_t(uint8_t(bytes[i + 1])) << 16 |
                              uint32_t(uint8_t(bytes[i + 2])) << 8 | uint32_t(uint8_t(bytes[i + 3]));
        MEM_W(0, guest(image + uint32_t(i))) = int32_t(word);
    }
}

void put(std::vector<uint8_t>& memory, uint32_t address, uint32_t word) {
    uint8_t* rdram = memory.data();
    MEM_W(0, guest(address)) = int32_t(word);
}

struct Outcome {
    Trace events;
    bool stopped = false;
    uint32_t site = 0;
};
unsigned invocations = 0;

// One body from identical memory. A returning body must restore callee-saved state, stay inside its measured frame
// and change nothing outside it but the expected table words.
Outcome invoke(recomp_func_t* body, size_t frame, const Layers& layers, const Script& s,
               const std::vector<std::pair<uint32_t, uint32_t>>& table_writes) {
    std::vector<uint8_t> memory = image_memory;
    uint8_t* rdram = memory.data();
    write_layers(rdram, layers);
    const std::vector<uint8_t> before_memory = memory;
    std::vector<uint8_t> expected_memory = memory;
    for (const auto& write : table_writes) put(expected_memory, write.first, write.second);

    recomp_context c{};
    unsigned index = 0;
    for (auto reg : saved_gpr) c.*reg = guest(0x81230000u + 4u * index++);
    index = 0;
    for (auto reg : saved_fpr) (c.*reg).u64 = 0xCAFEBABE12340000ull + index++;
    c.r4 = guest(graphics);
    c.r5 = guest(unused_arg1);
    c.r29 = guest(stack);
    c.r31 = guest(0x80045678);
    c.status_reg = 0xFF01;
    c.mips3_float_mode = 0;
    c.f_odd = &c.f0.u32h;
    const recomp_context before = c;

    events.clear();
    script = s;
    position_buffer = 0;
    ea340_calls = end_calls = glid6_calls = 0;
    Outcome outcome;
    try {
        body(rdram, &c);
    } catch (const StopReached& stop) {
        outcome.stopped = true;
        outcome.site = stop.site;
    }
    outcome.events = events;
    invocations++;
    if (outcome.stopped) return outcome;

    for (auto reg : saved_gpr) require(c.*reg == before.*reg, "callee-saved GPR/SP/RA restored");
    for (auto reg : saved_fpr) require((c.*reg).u64 == (before.*reg).u64, "callee-saved FPR bits restored");
    require(c.f_odd == before.f_odd && c.mips3_float_mode == before.mips3_float_mode &&
            c.status_reg == before.status_reg, "float mapping/mode and status preserved");
    const size_t low = (stack & 0x1FFFFFFFu) - stack_window;
    const size_t high = (stack & 0x1FFFFFFFu) + home_bytes;
    require(std::equal(memory.begin(), memory.begin() + low, expected_memory.begin()),
            "memory below the stack window: only the expected table words change");
    require(std::equal(memory.begin() + high, memory.end(), expected_memory.begin() + high),
            "memory above the stack/home window: only the expected table words change");
    require(std::equal(memory.begin() + low, memory.begin() + ((stack & 0x1FFFFFFFu) - frame), before_memory.begin() + low),
            "no spill below the measured guest frame");
    return outcome;
}

Trace without_scope(const Trace& trace) {
    Trace kept;
    for (const auto& event : trace) {
        if (event.name != "begin" && event.name != "end" && event.name != "reset") kept.push_back(event);
    }
    return kept;
}

// The expected original sequence of one admitted slot, with the scope calls when scoped.
void slot_block(Trace& t, const Layers& l, uint32_t s, bool scoped, bool swap, uint32_t handle_after_glid6) {
    t.push_back({"func_800BFD00", {}});
    t.push_back({"func_800DF738", {l.unk0[s]}});
    t.push_back({"func_800DF7DC", {l.unk18[s]}});
    t.push_back({"func_800DF818", {l.frame[s][l.frame_index[s]]}});
    t.push_back({"func_800DF4B0", {2}});
    if (scoped) t.push_back({"begin", {s, l.model[s]}});
    t.push_back({"func_800DE448", {bits(view_position[0]), bits(view_position[1]), bits(view_position[2]), 1,
                                   bits(0.0f), bits(l.rotation_speed[s] * l.timer), bits(0.0f),
                                   bits(l.scale[s]), 0, l.model[s]}});
    if (scoped) t.push_back({"end", {}});
    if (!l.frame[s][1]) return;
    t.push_back({"func_800EA340", {}});
    if (!swap) return;
    if (l.handle[s]) t.push_back({"_glid_entrypoint_6", {l.handle[s], l.frame[s][l.frame_index[s]]}});
    const uint32_t handle = l.handle[s] ? handle_after_glid6 : 0;
    if (handle) t.push_back({"_glid_entrypoint_5", {handle, l.frame[s][l.frame_index[s] ^ 1]}});
}
Trace head(const Layers& l) {
    return {{"func_800E3CB8", {}}, {"func_800E3C8C", {bits(5.0f), bits(l.far_plane)}}, {"func_800E3980", {}},
            {"func_800E44FC", {graphics}}};
}
Event restore() { return {"func_800E3C8C", {bits(saved_near), bits(saved_far)}}; }

unsigned cases = 0;
// Original and candidate from identical memory: exact expected sequences, the scope adjacent to each draw.
void parity(const char* label, const Layers& l, const Script& s, const Trace& expected_original,
            const Trace& expected_candidate, const std::vector<std::pair<uint32_t, uint32_t>>& writes) {
    const Outcome original = invoke(func_800BFD6C_original, original_frames[0], l, s, writes);
    const Outcome candidate = invoke(func_800BFD6C, candidate_frames[0], l, s, writes);
    if (!(original.events == expected_original)) throw std::runtime_error(std::string(label) + ": original sequence");
    if (!(candidate.events == expected_candidate)) throw std::runtime_error(std::string(label) + ": candidate sequence");
    require(!original.stopped && !candidate.stopped, "no stop on an admitted scope");
    require(without_scope(candidate.events) == original.events, "candidate equals original apart from the scope calls");
    for (size_t i = 0; i < candidate.events.size(); i++) {
        if (candidate.events[i].name != "func_800DE448") continue;
        require(i > 0 && candidate.events[i - 1].name == "begin", "begin immediately before each func_800DE448");
        require(i + 1 < candidate.events.size() && candidate.events[i + 1].name == "end",
                "end immediately after each func_800DE448");
    }
    cases++;
}
uint32_t frame_index_word(uint32_t s) { return table + 0x138 + 4 * s; }
uint32_t handle_word(uint32_t s) { return table + 0x008 + 4 * s; }
}  // namespace

int main(int argc, char** argv) try {
    require(argc == 2, "usage: test.exe <selected camera image boot.bin>");
    load_image(argv[1]);
    const Layers base;

    // (1) Slot 0's model gates the pass: no callee, no scope, no change.
    {
        Layers l = base;
        l.model[0] = 0;
        parity("gate", l, {}, {}, {}, {});
    }
    // (2) Both slots admitted without a swap: exact order, scope brackets, begin (slot, model), rotation[1] =
    // speed * timer, scale, near 5.0f with far_plane, then the saved pair restored.
    {
        Trace original = head(base), candidate = head(base);
        for (uint32_t s = 0; s < 2; s++) {
            slot_block(original, base, s, false, false, 0);
            slot_block(candidate, base, s, true, false, 0);
        }
        original.push_back(restore());
        candidate.push_back(restore());
        parity("admitted", base, {}, original, candidate, {});
    }
    // (3) Slot 1's model is zero: only slot 0 runs.
    {
        Layers l = base;
        l.model[1] = 0;
        Trace original = head(l), candidate = head(l);
        slot_block(original, l, 0, false, false, 0);
        slot_block(candidate, l, 0, true, false, 0);
        original.push_back(restore());
        candidate.push_back(restore());
        parity("slot1 empty", l, {}, original, candidate, {});
    }
    // (4) Swap paths. Swap enabled on both slots: _glid_6 with the old frame, toggle, _glid_5 with the new frame.
    Layers swap = base;
    swap.frame[0][1] = 0xA1;
    swap.frame[1][1] = 0xB1;
    const std::vector<std::pair<uint32_t, uint32_t>> both_toggled = {{frame_index_word(0), 1}, {frame_index_word(1), 0}};
    {
        Trace original = head(swap), candidate = head(swap);
        for (uint32_t s = 0; s < 2; s++) {
            slot_block(original, swap, s, false, true, swap.handle[s]);
            slot_block(candidate, swap, s, true, true, swap.handle[s]);
        }
        original.push_back(restore());
        candidate.push_back(restore());
        parity("swap", swap, Script{{1, 1}, -1, {}}, original, candidate, both_toggled);
    }
    // func_800EA340 refuses slot 0: no glid call and no toggle there; slot 1 swaps.
    {
        Trace original = head(swap), candidate = head(swap);
        slot_block(original, swap, 0, false, false, 0);
        slot_block(candidate, swap, 0, true, false, 0);
        slot_block(original, swap, 1, false, true, swap.handle[1]);
        slot_block(candidate, swap, 1, true, true, swap.handle[1]);
        original.push_back(restore());
        candidate.push_back(restore());
        parity("ea340 refuses slot0", swap, Script{{0, 1}, -1, {}}, original, candidate, {{frame_index_word(1), 0}});
    }
    // A zero handle skips both glid calls but still toggles.
    {
        Layers l = swap;
        l.handle[0] = 0;
        Trace original = head(l), candidate = head(l);
        for (uint32_t s = 0; s < 2; s++) {
            slot_block(original, l, s, false, true, l.handle[s]);
            slot_block(candidate, l, s, true, true, l.handle[s]);
        }
        original.push_back(restore());
        candidate.push_back(restore());
        parity("zero handle", l, Script{{1, 1}, -1, {}}, original, candidate, both_toggled);
    }
    // The handle is reread after _glid_6: cleared on slot 0 (no _glid_5), replaced on slot 1 (_glid_5 gets the new one).
    {
        const uint32_t replaced = 0x80300300;
        Script s{{1, 1}, -1, {{handle_word(0), 0}, {handle_word(1), replaced}}};
        Trace original = head(swap), candidate = head(swap);
        slot_block(original, swap, 0, false, true, 0);
        slot_block(candidate, swap, 0, true, true, 0);
        slot_block(original, swap, 1, false, true, replaced);
        slot_block(candidate, swap, 1, true, true, replaced);
        original.push_back(restore());
        candidate.push_back(restore());
        parity("handle reread", swap, s, original, candidate,
               {{frame_index_word(0), 1}, {frame_index_word(1), 0}, {handle_word(0), 0}, {handle_word(1), replaced}});
    }
    // (5) A scope that cannot close reaches tooie_bridge_required_stop(7); nothing after it runs.
    for (int refused = 0; refused < 2; refused++) {
        Script s{{1, 1}, refused, {}};
        Trace expected = head(swap);
        for (int slot = 0; slot < refused; slot++) slot_block(expected, swap, uint32_t(slot), true, true, swap.handle[slot]);
        const uint32_t s_refused = uint32_t(refused);
        expected.push_back({"func_800BFD00", {}});
        expected.push_back({"func_800DF738", {swap.unk0[s_refused]}});
        expected.push_back({"func_800DF7DC", {swap.unk18[s_refused]}});
        expected.push_back({"func_800DF818", {swap.frame[s_refused][swap.frame_index[s_refused]]}});
        expected.push_back({"func_800DF4B0", {2}});
        expected.push_back({"begin", {s_refused, swap.model[s_refused]}});
        expected.push_back({"func_800DE448", {bits(view_position[0]), bits(view_position[1]), bits(view_position[2]), 1,
                                              bits(0.0f), bits(swap.rotation_speed[s_refused] * swap.timer), bits(0.0f),
                                              bits(swap.scale[s_refused]), 0, swap.model[s_refused]}});
        expected.push_back({"end", {}});
        expected.push_back({"stop", {stop_site}});
        const Outcome candidate = invoke(func_800BFD6C, candidate_frames[0], swap, s, {});
        require(candidate.stopped && candidate.site == stop_site, "refused scope stops at site 7");
        require(candidate.events == expected, "nothing in or after the refused slot runs past the stop");
        cases++;
    }
    // (6) Each gcsky notification resets the PRE scope first, then calls its entry with &D_80128770.
    {
        const Trace original0 = {{"_gcskyDll_entrypoint_0", {table}}};
        const Trace candidate0 = {{"reset", {}}, {"_gcskyDll_entrypoint_0", {table}}};
        require(invoke(func_800BFF28_original, original_frames[1], base, {}, {}).events == original0, "original BFF28");
        require(invoke(func_800BFF28, candidate_frames[1], base, {}, {}).events == candidate0, "candidate BFF28");
        const Trace original1 = {{"_gcskyDll_entrypoint_1", {table}}};
        const Trace candidate1 = {{"reset", {}}, {"_gcskyDll_entrypoint_1", {table}}};
        require(invoke(func_800BFF4C_original, original_frames[2], base, {}, {}).events == original1, "original BFF4C");
        require(invoke(func_800BFF4C, candidate_frames[2], base, {}, {}).events == candidate1, "candidate BFF4C");
        cases += 2;
    }
    require(cases == 11 && invocations == 20, "exact case and invocation totals");
    std::cout << "{\"status\":\"PASS\",\"cases\":11,\"invocations\":20,\"rdram_bytes\":16777216,"
        "\"stack_window_below\":512,\"o32_home_bytes\":16,\"memory_outside_stack_only_expected_table_words\":true,"
        "\"measured_frame_lower_guard\":true,\"callee_saved_gpr_fpr_restored\":true,"
        "\"scope\":\"translated PRE whole bodies vs pinned originals with recording doubles; no render, camera-policy, "
        "integration or player acceptance\"}\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
}
