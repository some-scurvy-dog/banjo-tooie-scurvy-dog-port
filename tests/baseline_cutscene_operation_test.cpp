// Full cutscene operation: the three authored callers (glcut command, intro-ticker update and
// destroy) and the four minimum_cutscene policy helpers, compiled from the pinned extracted bodies.
// Only the 29 named external services are recording doubles. Public originals are reference
// contracts for the literal expectations below, never compiled oracles; no image/table contents.
#include "recomp.h"
#include "cutscene_operation_layout.h"
#include "../include/minimum_presentation_abi.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "cutscene_operation_externals.inc"
namespace candidate {
#include "cutscene_operation_declarations.inc"
#include "cutscene_operation.inc"
}  // namespace candidate

// Actual runtime relocation base table; slot 414 alone carries the synthetic ticker section base.
static int32_t section_slots[CUTSCENE_OPERATION_TABLE_SECTION_INDEX + 1];
extern "C" {
int32_t* section_addresses = section_slots;
}
static_assert(sizeof(section_slots) / sizeof(section_slots[0]) >= 415, "relocation slots");

// Runtime failure hooks a translated jump table may reference; reaching one is a fixture failure.
extern "C" void switch_error(const char* function, uint32_t, uint32_t) {
    throw std::runtime_error(std::string("switch_error in ") + function);
}
extern "C" void do_break(uint32_t) { throw std::runtime_error("do_break reached"); }

namespace {
constexpr uint64_t ram_bytes = 16ull << 20;
constexpr uint32_t kseg0 = 0x80000000u;
constexpr uint32_t INFO = CUTSCENE_OPERATION_INFORMATION;
constexpr uint32_t TOKEN = CUTSCENE_OPERATION_MAP_TOKEN;
constexpr uint32_t WIDE = CUTSCENE_OPERATION_WIDESCREEN;
constexpr uint32_t STATE = CUTSCENE_OPERATION_STATE;
constexpr uint32_t ACTOR = 0x80300000u, OTHER = 0x80301000u, ACTOR_BYTES = 0x80u;
constexpr uint32_t TABLE = 0x80600000u;  // synthetic table; slot 414 = TABLE - offset
constexpr uint32_t ROWS = CUTSCENE_OPERATION_TABLE_ROWS, STRIDE = CUTSCENE_OPERATION_TABLE_STRIDE;
constexpr uint32_t STACK_TOP = 0x80F00000u;
constexpr uint32_t STACK_BYTES = CUTSCENE_OPERATION_STACK_BYTES, HOME_BYTES = CUTSCENE_OPERATION_HOME_BYTES;
constexpr uint32_t STATUS = 0xff01u;
constexpr uint32_t GEN = 7;
constexpr const char* time_oracle = "cutscene sync f12 must receive first time result";
#ifdef CUTSCENE_OPERATION_NEGATIVE_TIME_ABI
constexpr bool negative_time_abi = true;  // first time query answers in f2: subject unchanged
#else
constexpr bool negative_time_abi = false;
#endif
// generation, glcut cause, ticker owner: the policy's only state words. The measured object may be larger; its
// declared growth never widens the permitted writes.
constexpr uint32_t STATE_FIELDS = 12;
constexpr uint8_t state_initial[] = CUTSCENE_OPERATION_STATE_INITIAL;
static_assert(CUTSCENE_OPERATION_STATE_BYTES >= STATE_FIELDS && sizeof(state_initial) == CUTSCENE_OPERATION_STATE_BYTES &&
              ROWS == 28 && STRIDE == 4);
// The authored stack bound is the extractor's measured deepest frame chain, never a fixed figure. It must be a
// positive 8-aligned bound whose canary window stays above the synthetic table (no uint32 wrap in check_layout).
static_assert(STACK_BYTES > 0 && STACK_BYTES % 8 == 0 && HOME_BYTES == 16 && STACK_TOP % 8 == 0 && TABLE % 4 == 0);
static_assert(uint64_t(STACK_BYTES) + 0x40 <= uint64_t(STACK_TOP) - (uint64_t(TABLE) + uint64_t(ROWS + 1) * STRIDE),
              "measured stack bound outside the fixture stack region");
static_assert(CUTSCENE_OPERATION_TABLE_SECTION_INDEX == 414 && CUTSCENE_OPERATION_TABLE_OFFSET == 0x8C4);
static_assert(BASELINE_PRESENT_WIDE_REQUEST_SHIFT == 6 && BASELINE_PRESENT_GENERATION_SHIFT == 8);
static_assert(BASELINE_PUBLISH_PILLARBOX == 1 && BASELINE_PUBLISH_WIDE == 2 && BASELINE_PUBLISH_FLAGS_MASK == 3);

std::vector<uint8_t> memory(ram_bytes);
uint8_t* rdram = memory.data();

void require(bool ok, const char* why) { if (!ok) throw std::runtime_error(why); }
void require(bool ok, const std::string& why) { if (!ok) throw std::runtime_error(why); }
gpr sx(uint32_t value) { return gpr(int64_t(int32_t(value))); }
// 64-bit range arithmetic, alignment and constant upper-minus-width before any guest access.
uint64_t host(uint32_t address, uint32_t width) {
    require(address >= kseg0 && address % width == 0 && uint64_t(address) - kseg0 <= ram_bytes - width,
        "guest access outside fixture RDRAM or misaligned");
    return uint64_t(address) - kseg0;
}
gpr guest(uint32_t address, uint32_t width) { host(address, width); return sx(address); }
uint8_t rb(uint32_t a) { return MEM_BU(0, guest(a, 1)); }
void wb(uint32_t a, uint8_t v) { MEM_BU(0, guest(a, 1)) = v; }
int16_t rh(uint32_t a) { return MEM_H(0, guest(a, 2)); }
void wh(uint32_t a, int16_t v) { MEM_H(0, guest(a, 2)) = v; }
uint32_t rw(uint32_t a) { return uint32_t(MEM_W(0, guest(a, 4))); }
void ww(uint32_t a, uint32_t v) { MEM_W(0, guest(a, 4)) = int32_t(v); }
uint32_t bits(float value) { uint32_t out; std::memcpy(&out, &value, sizeof out); return out; }
float rf(uint32_t a) { const uint32_t raw = rw(a); float out; std::memcpy(&out, &raw, sizeof out); return out; }
void wf(uint32_t a, float v) { ww(a, bits(v)); }

// Host byte spans that one invocation may change. Guest bytes are XOR3, halfwords XOR2 swizzled.
struct Span { uint64_t lo, hi; };
std::vector<Span> declared;
Span span(uint32_t address, uint32_t width) {
    uint64_t at = host(address, width);
    if (width == 1) at ^= 3u; else if (width == 2) at ^= 2u;
    return {at, at + width};
}
Span words(uint32_t address, uint32_t bytes) {
    require(address % 4 == 0 && bytes % 4 == 0, "word span must be aligned");
    const uint64_t at = host(address, 4);
    require(bytes <= ram_bytes - at, "word span outside RDRAM");
    return {at, at + bytes};
}
void declare_b(uint32_t a, uint8_t v) { declared.push_back(span(a, 1)); wb(a, v); }
void declare_h(uint32_t a, int16_t v) { declared.push_back(span(a, 2)); wh(a, v); }

constexpr std::array<gpr recomp_context::*, 12> saved{
    &recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r29, &recomp_context::r30, &recomp_context::r31};
constexpr std::array<fpr recomp_context::*, 12> fsaved{
    &recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
constexpr std::array<gpr recomp_context::*, 17> scratch{
    &recomp_context::r1, &recomp_context::r2, &recomp_context::r3, &recomp_context::r4,
    &recomp_context::r5, &recomp_context::r6, &recomp_context::r7, &recomp_context::r8,
    &recomp_context::r9, &recomp_context::r10, &recomp_context::r11, &recomp_context::r12,
    &recomp_context::r13, &recomp_context::r14, &recomp_context::r15, &recomp_context::r24,
    &recomp_context::r25};
constexpr std::array<fpr recomp_context::*, 20> fscratch{
    &recomp_context::f0, &recomp_context::f1, &recomp_context::f2, &recomp_context::f3,
    &recomp_context::f4, &recomp_context::f5, &recomp_context::f6, &recomp_context::f7,
    &recomp_context::f8, &recomp_context::f9, &recomp_context::f10, &recomp_context::f11,
    &recomp_context::f12, &recomp_context::f13, &recomp_context::f14, &recomp_context::f15,
    &recomp_context::f16, &recomp_context::f17, &recomp_context::f18, &recomp_context::f19};
constexpr std::array<gpr recomp_context::*, 4> arguments{
    &recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7};

// Every legal o32 volatile GPR/FPR plus hi/lo; non-NaN float patterns keep NAN_CHECK quiet.
void clobber(recomp_context* c) {
    uint32_t i = 0;
    for (auto r : scratch) c->*r = sx(0x0BAD0100u + i++);
    i = 0;
    for (auto f : fscratch) { (c->*f).u32l = 0x41500000u + (i << 8); (c->*f).u32h = 0x40A00000u + i; ++i; }
    c->hi = 0x0BAD0000F00D0001ull;
    c->lo = 0x0BAD0000F00D0002ull;
}
void ret_int(recomp_context* c, uint32_t value) { clobber(c); c->r2 = sx(value); }
void ret_float(recomp_context* c, float value, bool wrong_register = false) {
    clobber(c);
    (wrong_register ? c->f2 : c->f0).fl = value;
}

uint32_t settings = 0;
std::map<uint32_t, uint32_t> flags;
uint32_t map_value = 0, da9e4_value = 0, section_value = 0, a8264_value = 0, fa0_value = 0, b30_value = 0;
const float time_first = 0.125f, time_second = -0.25f, time_third = 0.5f;
unsigned time_calls = 0, cases = 0, abi_checks = 0;
using Trace = std::vector<std::string>;
Trace trace;
std::function<void(const std::string&)> hook;
recomp_context* active = nullptr;

std::string E(const char* name, const std::vector<uint32_t>& values = {}) {
    std::string text = std::string(name) + "(";
    for (size_t i = 0; i < values.size(); ++i) {
        char digits[12];
        std::snprintf(digits, sizeof digits, "%X", unsigned(values[i]));
        text += (i ? "," : "") + std::string(digits);
    }
    return text + ")";
}
void enter(uint8_t* base, recomp_context* c, const std::string& event) {
    require(base == rdram && c == active, "external double received foreign rdram/context");
    const uint32_t sp = uint32_t(c->r29);
    require(c->r29 == sx(sp) && sp % 8 == 0 && sp < STACK_TOP && sp >= STACK_TOP - STACK_BYTES,
        "external call outside the measured authored stack bound");
    require(c->f_odd == &c->f0.u32h && c->mips3_float_mode == 0 && c->status_reg == STATUS,
        "FR mapping/status changed before external call");
    trace.push_back(event);
    if (hook) hook(event);
}
uint32_t argument(recomp_context* c, unsigned index) {
    const gpr value = c->*arguments[index];
    require(value == sx(uint32_t(value)), "argument register is not a sign-extended o32 word");
    return uint32_t(value);
}
// Records arguments (before any clobber) and runs the case hook for snapshots/declared effects.
void call(uint8_t* base, recomp_context* c, const char* name, unsigned count) {
    std::vector<uint32_t> values;
    for (unsigned i = 0; i < count; ++i) values.push_back(argument(c, i));
    enter(base, c, E(name, values));
}

struct Info {  // original D_801275E8 fields, written/read by name through guest accessors
    int16_t m0 = 0x21, m2 = 0x21, m4 = 0x1234;
    uint8_t b6 = 0, b7 = 0, b8 = 0, b9 = 0, bA = 0, bB = 0, bC = 0, bD = 0, bE = 0, bF = 0, b10 = 0x33;
};
void write_info(const Info& v) {
    wh(INFO + 0x0, v.m0); wh(INFO + 0x2, v.m2); wh(INFO + 0x4, v.m4);
    wb(INFO + 0x6, v.b6); wb(INFO + 0x7, v.b7); wb(INFO + 0x8, v.b8); wb(INFO + 0x9, v.b9);
    wb(INFO + 0xA, v.bA); wb(INFO + 0xB, v.bB); wb(INFO + 0xC, v.bC); wb(INFO + 0xD, v.bD);
    wb(INFO + 0xE, v.bE); wb(INFO + 0xF, v.bF); wb(INFO + 0x10, v.b10);
}
void info_is(const Info& v, const char* why) {
    require(rh(INFO) == v.m0 && rh(INFO + 2) == v.m2 && rh(INFO + 4) == v.m4 &&
        rb(INFO + 6) == v.b6 && rb(INFO + 7) == v.b7 && rb(INFO + 8) == v.b8 && rb(INFO + 9) == v.b9 &&
        rb(INFO + 0xA) == v.bA && rb(INFO + 0xB) == v.bB && rb(INFO + 0xC) == v.bC &&
        rb(INFO + 0xD) == v.bD && rb(INFO + 0xE) == v.bE && rb(INFO + 0xF) == v.bF &&
        rb(INFO + 0x10) == v.b10, why);
}
uint32_t glcut() { return rw(STATE + 4); }
uint32_t owner() { return rw(STATE + 8); }
uint32_t wide() { return uint16_t(rh(WIDE)); }
void seed_state(uint32_t generation, uint32_t cut, uint32_t own) { ww(STATE, generation); ww(STATE + 4, cut); ww(STATE + 8, own); }
void state_is(uint32_t generation, uint32_t cut, uint32_t own, uint32_t w, const char* why) {
    require(rw(STATE) == generation && glcut() == cut && owner() == own && wide() == w, why);
}
void set_row(uint32_t row, int16_t map, int16_t target) { wh(TABLE + row * STRIDE, map); wh(TABLE + row * STRIDE + 2, target); }
uint32_t request(uint32_t mode, bool original, bool capable, uint32_t generation) {
    return (generation << BASELINE_PRESENT_GENERATION_SHIFT) | (mode << BASELINE_PRESENT_WIDE_REQUEST_SHIFT) |
        (original ? BASELINE_PRESENT_ORIGINAL_CUTSCENE : 0u) | (capable ? BASELINE_PRESENT_PILLARBOX_CAPABLE : 0u) |
        BASELINE_PRESENT_ACTIVE | BASELINE_PRESENT_WIDE;
}
// The owned state starts as its linked initializer (boot.elf == boot.bin, checked by the extractor);
// data, actors and table stay synthetic.
void reset(uint32_t mode = BASELINE_PRESENT_FORCE_ON, bool original = true, bool capable = true, uint32_t generation = GEN) {
    std::fill(memory.begin(), memory.end(), uint8_t(0xCD));
    for (uint32_t o = 0; o < CUTSCENE_OPERATION_STATE_BYTES; ++o) wb(STATE + o, state_initial[o]);
    wh(WIDE, 0);
    wb(TOKEN, 0x2A);
    write_info(Info{});
    for (uint32_t row = 0; row < ROWS; ++row) set_row(row, int16_t(0x100 + row), int16_t(0x200 + row));
    set_row(ROWS, 0x7EEE, 0x7777);  // guard row past the 28-row view
    for (uint32_t actor : {ACTOR, OTHER}) { wf(actor + 0x28, 1.5f); wf(actor + 0x2C, 2.0f); }
    wb(ACTOR + 0x79, 0x25);
    wb(OTHER + 0x79, 0x45);
    std::fill(std::begin(section_slots), std::end(section_slots), 0);
    section_slots[CUTSCENE_OPERATION_TABLE_SECTION_INDEX] = int32_t(TABLE - CUTSCENE_OPERATION_TABLE_OFFSET);
    settings = request(mode, original, capable, generation);
    flags = {{0xA52u, 0u}, {0xD56u, 0u}, {0xBB9u, 0u}};
    map_value = 0x1A1;
    da9e4_value = section_value = a8264_value = fa0_value = b30_value = 0;
    hook = nullptr;
}
void unchanged(const std::vector<uint8_t>& before, uint64_t lo, uint64_t hi) {
    const auto first = memory.begin() + std::ptrdiff_t(lo), last = memory.begin() + std::ptrdiff_t(hi);
    const auto found = std::mismatch(first, last, before.begin() + std::ptrdiff_t(lo)).first;
    if (found != last) {
        char text[96];
        std::snprintf(text, sizeof text, "guest write outside declared regions at host offset 0x%llX",
            static_cast<unsigned long long>(found - memory.begin()));
        throw std::runtime_error(text);
    }
}
enum : unsigned { W_INFO = 1, W_ACTOR = 2 };
void invoke(recomp_func_t* fn, uint32_t word, unsigned writes) {
    recomp_context c{};
    clobber(&c);
    uint32_t i = 0;
    for (auto r : saved) c.*r = sx(0x81230000u + 4 * i++);
    i = 0;
    for (auto f : fsaved) (c.*f).u64 = 0x4008000012340000ull + i++;
    c.r4 = sx(word);
    c.r29 = sx(STACK_TOP);
    c.r31 = sx(0x80045678u);
    c.status_reg = STATUS;
    c.mips3_float_mode = 0;
    c.f_odd = &c.f0.u32h;  // FR0 binding of the executing context itself
    const recomp_context before = c;  // comparison snapshot only; its f_odd is never dereferenced
    const std::vector<uint8_t> bytes = memory;
    declared.clear(); trace.clear(); time_calls = 0; active = &c;
    fn(rdram, &c);
    active = nullptr;
    for (auto r : saved) require(c.*r == before.*r, "callee-saved GPR/SP/RA changed");
    for (auto f : fsaved) require((c.*f).u64 == (before.*f).u64, "callee-saved FPR changed");
    require(c.f_odd == &c.f0.u32h && c.status_reg == STATUS && c.mips3_float_mode == 0, "FR mapping/status changed");
    // Stack canaries below the measured authored bound (STACK_BYTES) and above the 16 home bytes stay 0xCD.
    std::vector<Span> allowed = declared;
    allowed.push_back(words(STACK_TOP - STACK_BYTES, STACK_BYTES + HOME_BYTES));
    allowed.push_back(words(STATE, STATE_FIELDS));
    if (writes & W_INFO) {
        allowed.push_back(span(INFO + 4, 2));
        for (uint32_t offset : {8u, 0xCu, 0xDu, 0xFu}) allowed.push_back(span(INFO + offset, 1));
    }
    if (writes & W_ACTOR) allowed.push_back(words(word + 0x28, 8));
    std::sort(allowed.begin(), allowed.end(), [](const Span& a, const Span& b) { return a.lo < b.lo; });
    uint64_t cursor = 0;
    for (const Span& s : allowed) {
        require(s.lo <= s.hi && s.hi <= ram_bytes, "allowed span outside RDRAM");
        if (s.lo > cursor) unchanged(bytes, cursor, s.lo);
        cursor = std::max(cursor, s.hi);
    }
    unchanged(bytes, cursor, ram_bytes);
    ++abi_checks;
}
void command(uint32_t value) { invoke(candidate::func_80800018_glcutDll, value, W_INFO); }
void update(uint32_t actor) { invoke(candidate::func_808005AC_chintroticker, actor, W_ACTOR); }
void destroy(uint32_t actor) { invoke(candidate::func_808003BC_chintroticker, actor, 0); }
void frame() { invoke(candidate::tooie_baseline_widescreen_frame, 0, 0); }

Trace cat(std::initializer_list<Trace> parts) {
    Trace all;
    for (const Trace& part : parts) all.insert(all.end(), part.begin(), part.end());
    return all;
}
std::string joined(const Trace& t) { std::string s; for (const auto& e : t) s += " " + e; return s; }
void expect(const Trace& want, const char* why) {
    if (trace != want) throw std::runtime_error(std::string(why) + ":\n got" + joined(trace) + "\n want" + joined(want));
}
Trace policy_trace() {
    Trace kept;
    for (const auto& e : trace)
        if (e.rfind("settings(", 0) == 0 || e.rfind("set(", 0) == 0 || e.rfind("publish(", 0) == 0 || e == "DA298(BB9)")
            kept.push_back(e);
    return kept;
}
void expect_policy(const Trace& want, const char* why) {
    const Trace got = policy_trace();
    if (got != want) throw std::runtime_error(std::string(why) + ":\n got" + joined(got) + "\n want" + joined(want));
}
// Literal policy events: settings sample, optional BB9 query, optional setter, publication.
Trace pol(int set, uint32_t published, bool game = false) {
    Trace t{E("settings")};
    if (game) t.push_back(E("DA298", {0xBB9}));
    if (set >= 0) t.push_back(E("set", {uint32_t(set)}));
    t.push_back(E("publish", {GEN, published}));
    return t;
}
Trace tail() { return {E("D9004"), E("sync", {bits(time_first)}), E("D9004"), E("D8FF8")}; }

void check_layout() {
    struct Region { uint32_t lo; uint64_t bytes; };
    const Region regions[] = {
        {CUTSCENE_OPERATION_IMAGE_ORIGIN, CUTSCENE_OPERATION_IMAGE_BYTES}, {INFO, 0x12}, {TOKEN, 1}, {WIDE, 2},
        {ACTOR, ACTOR_BYTES}, {OTHER, ACTOR_BYTES}, {TABLE, uint64_t(ROWS + 1) * STRIDE},
        {STACK_TOP - STACK_BYTES - 0x40, uint64_t(STACK_BYTES) + HOME_BYTES + 0x80}};
    for (const Region& r : regions)
        require(r.lo >= kseg0 && uint64_t(r.lo) - kseg0 <= ram_bytes && r.bytes <= ram_bytes - (uint64_t(r.lo) - kseg0),
            "fixture region outside RDRAM");
    for (size_t i = 0; i < std::size(regions); ++i)
        for (size_t j = i + 1; j < std::size(regions); ++j)
            require(uint64_t(regions[i].lo) + regions[i].bytes <= regions[j].lo ||
                uint64_t(regions[j].lo) + regions[j].bytes <= regions[i].lo, "fixture regions overlap");
    require(STATE % 4 == 0 && STATE >= CUTSCENE_OPERATION_IMAGE_ORIGIN &&
        uint64_t(STATE) + CUTSCENE_OPERATION_STATE_BYTES <= uint64_t(CUTSCENE_OPERATION_IMAGE_ORIGIN) + CUTSCENE_OPERATION_IMAGE_BYTES,
        "state outside the attested image");
    require(INFO % 2 == 0 && WIDE % 2 == 0, "halfword data targets misaligned");
}

void glcut_command1() {
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    Info in; in.b6 = 1; in.b9 = 1; in.bC = 1; in.b8 = 2; in.bA = 0x5A; in.bE = 0x6B; write_info(in);
    hook = [](const std::string& e) {
        if (e == "glcutC(0)") require(wide() == 1 && glcut() == 0, "command1 policy must restore before the first original effect");
        if (e == "FE734(0)") require(rb(INFO + 0xC) == 0 && rb(INFO + 6) == 0 && rb(INFO + 9) == 0 && owner() == 0,
            "command1 FE734 must observe C/6/9 cleared");
    };
    command(1);
    expect(cat({pol(1, 2), {E("glcutC", {0}), E("glcut0", {0}), E("FE734", {0})}}), "command1 trace");
    Info out = in; out.b6 = 0; out.b9 = 0; out.bC = 0; out.b8 = 1;
    info_is(out, "command1 information effects");
    state_is(GEN, 0, 0, 1, "command1 must clear the glcut cause and restore");

    reset(); seed_state(GEN, 1, ACTOR); wh(WIDE, 0); write_info(in);
    command(1);
    expect(cat({pol(-1, 1), {E("glcutC", {0}), E("glcut0", {0}), E("FE734", {0})}}), "command1 with ticker owner");
    info_is(out, "command1 with owner information effects");
    state_is(GEN, 0, ACTOR, 0, "command1 must not clear the ticker cause");
    ++cases;
}

void glcut_command2() {
    // Map differs: A52 getter short-circuited; A=1 notifications; resolver equal; C78CC(1).
    reset(); wh(WIDE, 1);
    Info in; in.m2 = 0x22; in.bA = 1; write_info(in); section_value = 0x2A;
    hook = [](const std::string& e) {
        if (e == "FE844(2)") require(rw(STATE) == GEN && glcut() == 1 && wide() == 0,
            "command2 policy must initialize and suppress before originals");
        if (e == "C78CC(1)") require(rb(INFO + 0xF) == 0, "command2 C78CC must see the old F");
    };
    command(2);
    expect(cat({pol(0, 1), {E("FE844", {2}), E("FE734", {1}), E("section4", {0x21}), E("A7990", {0x21, 0, 0x33}),
        E("DA544", {0x641}), E("C78CC", {1})}}), "command2 map-differs trace");
    Info out = in; out.bF = 1; out.bC = 1; out.b8 = 2;
    info_is(out, "command2 map-differs effects");
    state_is(GEN, 1, 0, 0, "command2 must set the glcut cause");

    // Maps equal, A52 false: resource branch absent; B nonzero declines C78CC.
    reset(); wh(WIDE, 1);
    in = Info{}; in.bA = 1; in.bB = 1; write_info(in);
    command(2);
    expect(cat({pol(0, 1), {E("DA298", {0xA52}), E("DA544", {0x641})}}), "command2 maps-equal A52-false trace");
    out = in; out.bC = 1; out.b8 = 2;
    info_is(out, "command2 maps-equal effects");

    // Maps equal, A52 true, resolver differs: A8230 changes the map; A7990 must read it afresh.
    reset(); wh(WIDE, 1);
    in = Info{}; in.bF = 1; in.b10 = 0xC8; write_info(in);
    flags[0xA52] = 1; section_value = 7;
    hook = [](const std::string& e) { if (e == "A8230()") declare_h(INFO, -5); };
    command(2);
    expect(cat({pol(0, 1), {E("DA298", {0xA52}), E("section4", {0x21}), E("A8230"),
        E("A7990", {0xFFFFFFFBu, 0, 0xC8}), E("DA544", {0x641})}}), "command2 A52-true fresh-map trace");
    out = in; out.m0 = -5; out.bC = 1; out.b8 = 2;
    info_is(out, "command2 A52-true effects");

    // Signed map and unsigned resident byte: resolver 200 equals byte 0xC8.
    reset(); wh(WIDE, 1);
    in = Info{}; in.m0 = -2; in.m2 = 5; write_info(in); wb(TOKEN, 0xC8); section_value = 200;
    hook = [](const std::string& e) { if (e == "C78CC(1)") require(rb(INFO + 0xF) == 0, "command2 C78CC must see the old F"); };
    command(2);
    expect(cat({pol(0, 1), {E("section4", {0xFFFFFFFEu}), E("A7990", {0xFFFFFFFEu, 0, 0x33}), E("DA544", {0x641}),
        E("C78CC", {1})}}), "command2 signed-map unsigned-token trace");
    out = in; out.bF = 1; out.bC = 1; out.b8 = 2;
    info_is(out, "command2 signed-map effects");
    ++cases;
}

void glcut_command3() {
    struct Case { uint8_t old; int16_t m2; uint32_t a52; uint8_t b7; bool queried, positive; };
    const Case table[] = {
        {1, 0x22, 1, 1, false, false},  // old byte8 != 2 skips everything
        {2, 0x21, 0, 1, true, false},   // maps equal, A52 false
        {2, 0x22, 0, 0, false, false},  // map differs, byte7 zero
        {2, 0x21, 1, 0, true, false},   // A52 true, byte7 zero
        {2, 0x21, 1, 1, true, true},    // A52 true, byte7 nonzero
        {2, 0x22, 0, 1, false, true},   // map differs (A52 short-circuited), byte7 nonzero
    };
    for (const Case& v : table) {
        reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
        Info in; in.b8 = v.old; in.m2 = v.m2; in.b7 = v.b7; in.b9 = 1; write_info(in);
        flags[0xA52] = v.a52;
        command(3);
        Trace want = pol(-1, 1);
        if (v.queried) want.push_back(E("DA298", {0xA52}));
        if (v.positive) want = cat({want, {E("glcut0", {1}), E("glcutC", {0}), E("D9290"), E("D9330", {1})}});
        expect(want, "command3 trace");
        Info out = in; out.b8 = 3;
        if (v.positive) { out.b6 = 1; out.b9 = 0; }
        info_is(out, "command3 effects");
        state_is(GEN, 1, 0, 0, "command3 must keep glcut suppression");
    }
    ++cases;
}

void glcut_command4() {
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    Info in; in.b6 = 1; in.bF = 1; in.bE = 1; in.b8 = 2; write_info(in);
    hook = [](const std::string& e) {
        if (e == "C78CC(0)") require(rb(INFO + 0xF) == 1, "command4 C78CC must see the old F");
        if (e == "DA524(A52)") require(rh(INFO + 4) == 0 && rb(INFO + 8) == 2 && rb(INFO + 0xF) == 0,
            "command4 must clear field4 before A52 while byte8 keeps the prior command");
    };
    command(4);
    expect(cat({pol(1, 2), {E("D92F4"), E("DA524", {0x641}), E("C78CC", {0}), E("90708", {0}), E("glcutC", {0}),
        E("DA524", {0xA52})}}), "command4 trace");
    Info out = in; out.bF = 0; out.m4 = 0; out.b8 = 4;
    info_is(out, "command4 effects");
    state_is(GEN, 0, 0, 1, "command4 must clear the glcut cause");

    // B declines C78CC; the ticker cause is not cleared by the command helper.
    reset(); seed_state(GEN, 1, ACTOR); wh(WIDE, 0);
    in = Info{}; in.bB = 1; in.bF = 1; in.b9 = 1; in.b8 = 3; write_info(in);
    command(4);
    expect(cat({pol(-1, 1), {E("DA524", {0x641}), E("glcutC", {0}), E("DA524", {0xA52})}}), "command4 B-declines trace");
    out = in; out.b9 = 0; out.m4 = 0; out.b8 = 4;
    info_is(out, "command4 B-declines effects");
    state_is(GEN, 0, ACTOR, 0, "command4 must not clear the ticker cause");

    // F zero declines C78CC; E nonzero calls 90708.
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    in = Info{}; in.bE = 1; write_info(in);
    command(4);
    expect(cat({pol(1, 2), {E("DA524", {0x641}), E("90708", {0}), E("glcutC", {0}), E("DA524", {0xA52})}}),
        "command4 F-zero trace");
    out = in; out.m4 = 0; out.b8 = 4;
    info_is(out, "command4 F-zero effects");
    ++cases;
}

void glcut_command5() {
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    Info in; in.bA = 1; in.m2 = -7; in.bF = 1; in.b6 = 1; in.b8 = 2; write_info(in); section_value = 0x2A;
    hook = [](const std::string& e) {
        if (e == "C78CC(0)") require(rb(INFO + 0xF) == 1, "command5 C78CC must see the old F");
        if (e == "DA524(A52)") require(rh(INFO + 4) == 0 && rb(INFO + 0xD) == 1 && rb(INFO + 8) == 2,
            "command5 must store field4/D before A52 while byte8 keeps the prior command");
    };
    command(5);
    expect(cat({pol(1, 2), {E("FE844", {2}), E("FE734", {1}), E("section4", {0xFFFFFFF9u}),
        E("A7990", {0xFFFFFFF9u, 0, 0x33}), E("DA524", {0x641}), E("C78CC", {0}), E("glcutC", {1}),
        E("DA524", {0xA52})}}), "command5 trace");
    Info out = in; out.bF = 0; out.b9 = 1; out.m4 = 0; out.bD = 1; out.b8 = 5;
    info_is(out, "command5 effects");
    state_is(GEN, 0, 0, 1, "command5 must clear the glcut cause");

    // Resolver differs (A8230), F zero, field6 off.
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    in = Info{}; in.m2 = 0x44; write_info(in); section_value = 9;
    command(5);
    expect(cat({pol(1, 2), {E("section4", {0x44}), E("A8230"), E("A7990", {0x44, 0, 0x33}), E("DA524", {0x641}),
        E("DA524", {0xA52})}}), "command5 resolver-differs trace");
    out = in; out.m4 = 0; out.bD = 1; out.b8 = 5;
    info_is(out, "command5 resolver-differs effects");

    // B nonzero declines C78CC although F is set.
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    in = Info{}; in.bB = 1; in.bF = 1; write_info(in); section_value = 0x2A;
    command(5);
    expect(cat({pol(1, 2), {E("section4", {0x21}), E("A7990", {0x21, 0, 0x33}), E("DA524", {0x641}),
        E("DA524", {0xA52})}}), "command5 B-declines trace");
    out = in; out.m4 = 0; out.bD = 1; out.b8 = 5;
    info_is(out, "command5 B-declines effects");
    ++cases;
}

void glcut_command6() {
    struct Case { uint8_t b9, bC, bD; };
    for (const Case& v : {Case{1, 1, 0}, Case{0, 0, 1}, Case{0, 1, 1}}) {
        reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
        Info in; in.b9 = v.b9; in.bC = v.bC; in.bD = v.bD; in.b6 = 1; in.b8 = 2; write_info(in);
        command(6);
        Trace want = pol(-1, 1);
        if (v.b9) want = cat({want, {E("D92F4"), E("glcut0", {0}), E("glcutC", {0}), E("FE734", {0})}});
        expect(want, "command6 trace");
        Info out = in; out.bC = 0; out.bD = 0; out.b8 = 6;
        if (v.b9) { out.b6 = 0; out.b9 = 0; }
        info_is(out, "command6 effects");
        state_is(GEN, 1, 0, 0, "command6 must keep the glcut cause");
    }
    ++cases;
}

void glcut_full_word() {
    for (uint32_t word : {0u, 0x102u, 0xFFFFFFFFu}) {
        reset(); seed_state(GEN, 0, 0); wh(WIDE, 1);
        Info in; in.bA = 1; in.bC = 1; in.m2 = 0x22; in.b8 = 4; write_info(in);
        command(word);
        expect(pol(-1, 2), "non-command word must only notify the policy");
        Info out = in; out.b8 = uint8_t(word);
        info_is(out, "non-command word narrows only byte8");
        state_is(GEN, 0, 0, 1, "low byte2 word must not become command2");
    }
    reset(); seed_state(GEN, 1, 0); wh(WIDE, 0);
    Info in; in.b6 = 1; in.b9 = 1; in.bC = 1; in.b8 = 2; write_info(in);
    command(0x101);
    expect(pol(-1, 1), "low byte1 word must only notify the policy");
    Info out = in; out.b8 = 1;
    info_is(out, "low byte1 word narrows only byte8");
    state_is(GEN, 1, 0, 0, "low byte1 word must not clear the glcut cause");
    ++cases;
}

void generation_zero() {
    reset(BASELINE_PRESENT_FORCE_ON, true, true, 0); wh(WIDE, 1);
    Info in; in.m2 = 0x22; in.bA = 1; write_info(in); section_value = 0x2A;
    command(2);
    expect({E("settings"), E("FE844", {2}), E("FE734", {1}), E("section4", {0x21}), E("A7990", {0x21, 0, 0x33}),
        E("DA544", {0x641}), E("C78CC", {1})}, "generation0 command2 must run the full original");
    Info out = in; out.bF = 1; out.bC = 1; out.b8 = 2;
    info_is(out, "generation0 command2 effects");
    state_is(0, 0, 0, 1, "generation0 policy must be inert");
    update(ACTOR);
    expect(cat({{E("EA05C"), E("DA9E4", {0, 0}), E("settings"), E("16B30", {0, 1})}, tail()}),
        "generation0 ticker update");
    state_is(0, 0, 0, 1, "generation0 ticker claim must be inert");
    ++cases;
}

void ticker_tail_and_claim() {
    reset(); seed_state(GEN, 0, 0); wh(WIDE, 1);
    set_row(3, 0x1A1, 0x33);  // matches the map, but the DA9E4 gate is false
    hook = [](const std::string& e) {
        if (e == "D8FF8()") require(bits(rf(ACTOR + 0x28)) == bits(1.25f) && bits(rf(ACTOR + 0x2C)) == bits(2.0f),
            "actor+0x28 must be stored before D8FF8 and +0x2C not yet");
    };
    update(ACTOR);
    expect(cat({{E("EA05C"), E("DA9E4", {0, 0})}, pol(0, 1), {E("16B30", {0, 1})}, tail()}),
        "mode2 update with false trigger gate");
    require(bits(rf(ACTOR + 0x28)) == bits(1.25f) && bits(rf(ACTOR + 0x2C)) == bits(2.5f), "time tail accumulators");
    state_is(GEN, 0, ACTOR, 0, "eligible mode2 update must claim at once");
    ++cases;
}

void ticker_triggers() {
    reset(); seed_state(GEN, 0, ACTOR); wh(WIDE, 0);
    map_value = 0xA1; da9e4_value = 1; b30_value = 1;
    set_row(0, 0xA1, -3); set_row(13, 0xA2, 0x0D); set_row(27, 0xA1, 0x1B); set_row(ROWS, 0xA1, 0x7777);
    hook = [](const std::string& e) {
        if (e == "trigger(80300000,FFFFFFFD)") declare_h(TABLE + 27 * STRIDE + 2, 0x55);
    };
    update(ACTOR);
    expect(cat({{E("EA05C"), E("DA9E4", {0, 0}), E("trigger", {ACTOR, 0xFFFFFFFDu}), E("trigger", {ACTOR, 0x55}),
        E("16B30", {0, 1}), E("530", {ACTOR, 0xA1})}, tail()}), "physical-order triggers, live target, guard row");
    require(rh(TABLE + ROWS * STRIDE) == 0xA1 && rh(TABLE + ROWS * STRIDE + 2) == 0x7777, "guard row changed");
    state_is(GEN, 0, ACTOR, 0, "owned ticker update must not re-claim");

    // Negative signed maps; another live owner is not stolen; mode3 still runs the default path.
    reset(); seed_state(GEN, 0, OTHER); wh(WIDE, 0);
    wb(ACTOR + 0x79, 0x3C);
    map_value = 0xFFFFFFFEu; da9e4_value = 1; b30_value = 1;
    set_row(5, -2, 7); set_row(6, 0x7FFE, 8); set_row(7, -1, 9);
    update(ACTOR);
    expect(cat({{E("EA05C"), E("DA9E4", {0, 0}), E("trigger", {ACTOR, 7}), E("16B30", {0, 1}),
        E("530", {ACTOR, 0xFFFFFFFEu})}, tail()}), "negative map trigger");
    state_is(GEN, 0, OTHER, 0, "second eligible ticker must not steal");

    // A callback changes the classifier from mode1 to mode2 before the claim and the switch read.
    reset(); seed_state(GEN, 0, 0); wh(WIDE, 1);
    wb(ACTOR + 0x79, 0x15); map_value = 0xA1; da9e4_value = 1; set_row(3, 0xA1, 0x30);
    hook = [](const std::string& e) { if (e == "trigger(80300000,30)") declare_b(ACTOR + 0x79, 0x2A); };
    update(ACTOR);
    expect(cat({{E("EA05C"), E("DA9E4", {0, 0}), E("trigger", {ACTOR, 0x30})}, pol(0, 1), {E("16B30", {0, 1})}, tail()}),
        "claim follows all triggers and precedes the classifier decision");
    state_is(GEN, 0, ACTOR, 0, "classifier changed by trigger must be claimed");
    ++cases;
}

void ticker_title_path() {
    struct Case { uint8_t cls; uint32_t d56, a8264, fa0; unsigned depth; };
    for (const Case& v : {Case{0x10, 0, 1, 1, 1}, Case{0x1F, 1, 1, 1, 2}, Case{0x13, 1, 0, 2, 3}, Case{0x1A, 1, 0, 1, 4}}) {
        reset(); seed_state(GEN, 0, 0); wh(WIDE, 1);
        wb(ACTOR + 0x79, v.cls); flags[0xD56] = v.d56; a8264_value = v.a8264; fa0_value = v.fa0; b30_value = 1;
        update(ACTOR);
        Trace want{E("EA05C"), E("DA9E4", {0, 0}), E("DA298", {0xD56})};
        if (v.depth >= 2) want.push_back(E("A8264"));
        if (v.depth >= 3) want.push_back(E("15FA0", {0}));
        if (v.depth >= 4) want.push_back(E("frontend10"));
        expect(cat({want, tail()}), "mode1 title path");
        state_is(GEN, 0, 0, 1, "mode1 must never claim");
    }
    ++cases;
}

void ticker_default_modes() {
    struct Case { uint8_t cls; uint32_t b30; bool claims; };
    for (const Case& v : {Case{0x25, 1, true}, Case{0x3C, 0, true}, Case{0x5F, 1, true}, Case{0x60, 1, false},
             Case{0xF1, 0, false}, Case{0x07, 1, false}}) {
        reset(); seed_state(GEN, 0, 0); wh(WIDE, 1);
        wb(ACTOR + 0x79, v.cls); b30_value = v.b30;
        update(ACTOR);
        Trace want{E("EA05C"), E("DA9E4", {0, 0})};
        if (v.claims) want = cat({want, pol(0, 1)});
        want.push_back(E("16B30", {0, 1}));
        if (v.b30) want.push_back(E("530", {ACTOR, 0x1A1}));
        expect(cat({want, tail()}), "default-path mode");
        state_is(GEN, 0, v.claims ? ACTOR : 0, v.claims ? 0 : 1, "only modes2..5 claim");
    }
    ++cases;
}

void ticker_destroy() {
    reset(); seed_state(GEN, 1, ACTOR); wh(WIDE, 0);
    destroy(OTHER); expect({}, "destroy is state-only");
    state_is(GEN, 1, ACTOR, 0, "non-owner destroy changed state");
    destroy(ACTOR); expect({}, "destroy is state-only");
    state_is(GEN, 1, 0, 0, "owner destroy clears only the ticker cause");
    destroy(ACTOR); expect({}, "destroy is state-only");
    state_is(GEN, 1, 0, 0, "retired destroy changed state");
    ++cases;
}

void sequences() {
    reset();
    frame(); expect(pol(1, 2), "frame ON");
    update(ACTOR); expect_policy(pol(0, 1), "T1 claim");
    command(2); expect_policy(pol(-1, 1), "command2 under T1");
    command(1); expect_policy(pol(-1, 1), "command1 leaves T1 suppression");
    destroy(OTHER); expect({}, "T2 destroy"); state_is(GEN, 0, ACTOR, 0, "T2 destroy must leave T1");
    destroy(ACTOR); expect({}, "T1 destroy"); state_is(GEN, 0, 0, 0, "T1 destroy keeps live wide0");
    frame(); expect(pol(1, 2), "next frame restores"); state_is(GEN, 0, 0, 1, "frame restore");
    ++cases;

    for (uint32_t end : {1u, 4u, 5u}) {
        reset(); frame();
        command(2); expect_policy(pol(0, 1), "command2 suppresses");
        update(ACTOR); expect_policy(pol(-1, 1), "T1 claims during glcut");
        destroy(ACTOR);
        frame(); expect(pol(-1, 1), "glcut keeps suppression after T1 retires");
        command(end); expect_policy(pol(1, 2), "glcut end restores");
        state_is(GEN, 0, 0, 1, "glcut end state");
    }
    ++cases;

    // One owner; handover before the next frame emits no restore/suppress pair.
    reset(); frame();
    update(ACTOR); expect_policy(pol(0, 1), "T1 claim");
    update(OTHER); expect_policy({}, "second live ticker must not steal");
    state_is(GEN, 0, ACTOR, 0, "T1 keeps ownership");
    destroy(ACTOR);
    update(OTHER); expect_policy(pol(-1, 1), "handover must not toggle wide");
    state_is(GEN, 0, OTHER, 0, "T2 claims after T1 retires");
    ++cases;

    // Match-gameplay / incapable presentation, then Use-game representative.
    for (bool original : {false, true}) {
        reset(BASELINE_PRESENT_FORCE_ON, original, !original);
        frame(); expect(pol(1, 2), "frame ON");
        update(ACTOR); expect_policy(pol(-1, 2), "non-suppressing presentation keeps wide");
        state_is(GEN, 0, ACTOR, 1, "claim recorded without suppression");
    }
    reset(BASELINE_PRESENT_USE_GAME); flags[0xBB9] = 1;
    frame(); expect(pol(1, 2, true), "Use game frame");
    update(ACTOR); expect_policy(pol(0, 1, true), "Use game ticker claim");
    destroy(ACTOR); expect({}, "destroy is state-only");
    frame(); expect(pol(1, 2, true), "Use game restore");
    ++cases;
}
}  // namespace

// Recording doubles for exactly the 29 external services; each records before clobbering.
#define CUTSCENE_VOID_DOUBLE(symbol, label, count) \
    extern "C" void symbol(uint8_t* base, recomp_context* c) { call(base, c, label, count); clobber(c); }
#define CUTSCENE_INT_DOUBLE(symbol, label, count, value) \
    extern "C" void symbol(uint8_t* base, recomp_context* c) { call(base, c, label, count); ret_int(c, value); }
CUTSCENE_VOID_DOUBLE(func_80090708, "90708", 1)
CUTSCENE_VOID_DOUBLE(func_800A7990, "A7990", 3)
CUTSCENE_VOID_DOUBLE(func_800A8230, "A8230", 0)
CUTSCENE_VOID_DOUBLE(func_800C78CC, "C78CC", 1)
CUTSCENE_VOID_DOUBLE(func_800D9290, "D9290", 0)
CUTSCENE_VOID_DOUBLE(func_800D92F4, "D92F4", 0)
CUTSCENE_VOID_DOUBLE(func_800D9330, "D9330", 1)
CUTSCENE_VOID_DOUBLE(func_800DA524, "DA524", 1)
CUTSCENE_VOID_DOUBLE(func_800DA544, "DA544", 1)
CUTSCENE_VOID_DOUBLE(func_800FE734, "FE734", 1)
CUTSCENE_VOID_DOUBLE(func_800FE844, "FE844", 1)
CUTSCENE_VOID_DOUBLE(func_808004A8_chintroticker, "trigger", 2)
CUTSCENE_VOID_DOUBLE(func_80800530_chintroticker, "530", 2)
CUTSCENE_INT_DOUBLE(_gcfrontend_entrypoint_10, "frontend10", 0, 0x5Au)
CUTSCENE_INT_DOUBLE(_gcsectionDll_entrypoint_4, "section4", 1, section_value)
CUTSCENE_INT_DOUBLE(func_80015FA0, "15FA0", 1, fa0_value)
CUTSCENE_INT_DOUBLE(func_80016B30, "16B30", 2, b30_value)
CUTSCENE_INT_DOUBLE(func_800A8264, "A8264", 0, a8264_value)
CUTSCENE_INT_DOUBLE(func_800DA9E4, "DA9E4", 2, da9e4_value)
CUTSCENE_INT_DOUBLE(func_800EA05C, "EA05C", 0, map_value)
CUTSCENE_INT_DOUBLE(tooie_baseline_presentation_settings, "settings", 0, settings)

extern "C" void func_800DA298(uint8_t* base, recomp_context* c) {
    call(base, c, "DA298", 1);
    const auto found = flags.find(uint32_t(c->r4));
    require(found != flags.end(), "unexpected original flag query");
    ret_int(c, found->second);
}
// Declared one-off effects of the two public glcut setters: unk6 / unk9 = low byte of arg0.
extern "C" void func_80800000_glcutDll(uint8_t* base, recomp_context* c) {
    call(base, c, "glcut0", 1);
    declare_b(INFO + 6, uint8_t(c->r4));
    clobber(c);
}
extern "C" void func_8080000C_glcutDll(uint8_t* base, recomp_context* c) {
    call(base, c, "glcutC", 1);
    declare_b(INFO + 9, uint8_t(c->r4));
    clobber(c);
}
extern "C" void set_widescreen(uint8_t* base, recomp_context* c) {
    const uint32_t value = argument(c, 0);
    require(value <= 1, "set_widescreen requires a boolean");
    call(base, c, "set", 1);
    declare_h(WIDE, int16_t(value));
    clobber(c);
}
extern "C" void tooie_baseline_presentation_publish(uint8_t* base, recomp_context* c) {
    const uint32_t published = argument(c, 1);
    require((published & ~uint32_t(BASELINE_PUBLISH_FLAGS_MASK)) == 0 && published != 3, "publication flags not exclusive");
    call(base, c, "publish", 2);
    clobber(c);
}
extern "C" void func_800D9004(uint8_t* base, recomp_context* c) {
    call(base, c, "D9004", 0);
    require(time_calls < 2, "more than two D9004 time queries in one update");
    const bool first = time_calls++ == 0;
    ret_float(c, first ? time_first : time_second, negative_time_abi && first);
}
extern "C" void _glintrosyncDll_entrypoint_4(uint8_t* base, recomp_context* c) {
    require(time_calls == 1, "sync must follow exactly one time query");
    const uint32_t f12 = c->f12.u32l;
    require(f12 == bits(time_first), time_oracle);
    enter(base, c, E("sync", {f12}));
    clobber(c);
}
extern "C" void func_800D8FF8(uint8_t* base, recomp_context* c) {
    call(base, c, "D8FF8", 0);
    require(time_calls == 2, "D8FF8 must follow both D9004 queries");
    ret_float(c, time_third);
}

int main() try {
    check_layout();
    glcut_command1();
    glcut_command2();
    glcut_command3();
    glcut_command4();
    glcut_command5();
    glcut_command6();
    glcut_full_word();
    generation_zero();
    ticker_tail_and_claim();
    ticker_triggers();
    ticker_title_path();
    ticker_default_modes();
    ticker_destroy();
    sequences();
#ifdef CUTSCENE_OPERATION_NEGATIVE_TIME_ABI
    std::cerr << "cutscene operation NEGATIVE NOT DETECTED: f2 time result was accepted\n";
    return 0;  // WILL_FAIL convention: a passing negative run fails the negative test
#else
    std::cout << "cutscene operation PASS: " << cases << " cases, " << abi_checks
        << " ABI/memory checks; translated authored providers with recording service doubles, no gameplay acceptance\n";
    return 0;
#endif
} catch (const std::exception& error) {
    std::cerr << "cutscene operation FAIL: " << error.what() << '\n';
#ifdef CUTSCENE_OPERATION_NEGATIVE_TIME_ABI
    // WILL_FAIL accepts only the exact sync-f12 oracle, never another diagnostic.
    return std::string(error.what()) == time_oracle ? 1 : 0;
#else
    return 1;
#endif
}
