// Selected DE498 model operation, executable fixture.
// Runs the ACTUAL compiled selected func_800DE498, extracted by tests/extract_model_operation.py from the pinned
// selected boot.c. It also runs the exact bound authored closure, none of which is a double:
//   - the four generated private model helpers;
//   - the BK frame/scope/root/join/skin/DE448/shadow/branch helpers;
//   - the selected E4640 camera restore;
//   - the actor palette begin and end.
// Declared boundaries are recording doubles with explicit small effects. They do NOT run the original algorithms:
//   - The bound original game and public OS services.
//   - DE2A4 is the one component boundary: the separately qualified current graph provider
//     (separately_tested_graph_component). Its double appends one sentinel command. It may also run a scripted
//     mutation or one controlled nested DE498. It records graph entry effects only. The graph implementation
//     executes only in its separate actual21 fixture, never here.
//   - DE318 (reset) only records state.
//   - The four DE498 dynamic callbacks resolve through get_function's closed synthetic map. Unknown targets fail.
//   - tooie_bridge_required_stop throws before any continuation.
// Synthetic 16 MiB word-swapped RAM. The pinned linked image supplies the BK/shadow/bridge initializers; fresh() asserts
// them (MODEL_INITIALIZERS_01) before the actual frame_begin and never writes or repairs them.
// Every guest call initializes its FINAL recomp_context in place; f_odd and the FR0 mode/status are asserted around it.
// No graph-execution, player, renderer, RT64, pixel, original-callee, game-data or performance claim.
#include "recomp.h"
#include <cmath>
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
#include <utility>
#include <vector>
#include "../patches/silo/render_bridge.h"
#include "../patches/silo/bk_pipeline.h"
#include "../patches/camera/camera_identity.h"
#include "model_fixture_layout.h"

#ifndef MODEL_FIXTURE_IMAGE_PATH
#error model_fixture_layout.h must provide the pinned linked image path
#endif
static_assert(MODEL_FIXTURE_ACTOR_PALETTE == 1 && MODEL_FIXTURE_PRE_BACKGROUND == 1 && MODEL_FIXTURE_BRIDGE_REQUIRED_STOP == 1 &&
    MODEL_FIXTURE_HAND862 == 0, "selected ACTOR1/PRE1/STOP1/HAND0 profile");
static_assert(MODEL_FIXTURE_STACK_BYTES == MODEL_FIXTURE_SINGLE_STACK_BYTES + MODEL_FIXTURE_DE498_FRAME_BYTES && MODEL_FIXTURE_STACK_BYTES < 4096u,
    "one controlled nested DE498 above the measured single chain, inside the guard");
static_assert(MODEL_FIXTURE_BK_STATE_BYTES == sizeof(TooieBkState) && MODEL_FIXTURE_BK_SHADOW_BYTES == sizeof(TooieBkShadow) &&
    MODEL_FIXTURE_CAMERA_STATE_BYTES == sizeof(TooieCameraState) && MODEL_FIXTURE_BRIDGE_STATE_BYTES == sizeof(TooieRenderBridgeState) &&
    MODEL_FIXTURE_BK_CUT_BYTES > 0u, "linked state extents match the shared u32 layouts");
// Current placement: MODEL_INITIALIZERS_CHR (8699498b41c43d7ee3e5fd229711d9ff7833c924bb048a122fc79e7fda6afbd8) measured
// these three state symbols in the current image ad3946cd05437b711a75f761317b5b842d1d2fa44adbd46a0c56e9f9c91e69ee, bound to
// tests/model_operation_bindings.json (90830a19d28a666ad3e2245de64c0d8d8526a0e91ba001375765298785f353ae). The six magic/layout words
// fresh() asserts in the loaded image originate in MODEL_INITIALIZERS_01
// (79396bc944cdd0ff5534802945e72dd7fcd25de2b5e325e7db9272536aad3dd7) and were verified unchanged at this Batch-2 placement;
// the diagnostic below keeps that MODEL_INITIALIZERS_01 symbol provenance.
static_assert(MODEL_FIXTURE_BK_STATE % 4u == 0u && MODEL_FIXTURE_BK_SHADOW % 4u == 0u && MODEL_FIXTURE_BRIDGE_STATE % 4u == 0u &&
    MODEL_FIXTURE_BK_STATE >= MODEL_FIXTURE_IMAGE_ORIGIN && MODEL_FIXTURE_BK_STATE_BYTES <= MODEL_FIXTURE_IMAGE_BYTES &&
    MODEL_FIXTURE_BK_STATE - MODEL_FIXTURE_IMAGE_ORIGIN <= MODEL_FIXTURE_IMAGE_BYTES - MODEL_FIXTURE_BK_STATE_BYTES &&
    MODEL_FIXTURE_BK_SHADOW >= MODEL_FIXTURE_IMAGE_ORIGIN && MODEL_FIXTURE_BK_SHADOW_BYTES <= MODEL_FIXTURE_IMAGE_BYTES &&
    MODEL_FIXTURE_BK_SHADOW - MODEL_FIXTURE_IMAGE_ORIGIN <= MODEL_FIXTURE_IMAGE_BYTES - MODEL_FIXTURE_BK_SHADOW_BYTES &&
    MODEL_FIXTURE_BRIDGE_STATE >= MODEL_FIXTURE_IMAGE_ORIGIN && MODEL_FIXTURE_BRIDGE_STATE_BYTES <= MODEL_FIXTURE_IMAGE_BYTES &&
    MODEL_FIXTURE_BRIDGE_STATE - MODEL_FIXTURE_IMAGE_ORIGIN <= MODEL_FIXTURE_IMAGE_BYTES - MODEL_FIXTURE_BRIDGE_STATE_BYTES,
    "MODEL_INITIALIZERS_01 symbols at their same-run linked addresses inside the image (words checked by fresh())");
static_assert(TOOIE_BK_MAGIC == 0x424B5031u && TOOIE_BK_LAYOUT == 1u && TOOIE_BK_SHADOW_MAGIC == 0x424B5331u &&
    TOOIE_BK_SHADOW_LAYOUT == 2u && TOOIE_BRIDGE_MAGIC == 0x42524731u && TOOIE_BRIDGE_LAYOUT == 5u,
    "shared headers agree with the MODEL_INITIALIZERS_01 words");

static int32_t model_section_backing[1024];
extern "C" {
int32_t* section_addresses = model_section_backing;
}

#include "model_fixture_externals.inc"

namespace candidate {
#include "model_fixture_declarations.inc"
#include "model_fixture.inc"
}

namespace mf {
constexpr uint32_t RAM_BYTES = 16u << 20, STACK = 0x80F00000u, GUARD = 4096u, FILL = 0xCDCDCDCDu;
constexpr uint32_t BUF = 0x80127658u, GPOOL = 0x80300000u, G0 = GPOOL + 0x100u, MPOOL = 0x80400000u;
constexpr uint32_t MODEL = 0x80200000u, MODEL2 = 0x80210000u, ALT_TEX = 0x80220000u, OPT = 0x80224000u, ALT_VTX = 0x80226000u;
constexpr uint32_t POS = 0x80280000u, ROT = POS + 16u, EXTRA = POS + 32u, ANIM = 0x80290000u, ANIM2 = 0x80298000u;
constexpr uint32_t CTX = 0x8012C948u, COL = 0x8012C988u, ALPHA = 0x8012C9A4u, PRE = 0x8012C9A8u, PREARG = 0x8012C9ACu;
constexpr uint32_t POST = 0x8012C9B0u, POSTARG = 0x8012C9B4u, XFORM = 0x8012C9B8u, C820 = 0x8012C820u, C824 = 0x8012C824u;
constexpr uint32_t C828 = 0x8012C828u, C82C = 0x8012C82Cu, C830 = 0x8012C830u, C834 = 0x8012C834u, C838 = 0x8012C838u;
constexpr uint32_t C83C = 0x8012C83Cu, C840 = 0x8012C840u, C848 = 0x8012C848u, C940 = 0x8012C940u, CA08 = 0x8012CA08u;
constexpr uint32_t CA0C = 0x8012CA0Cu, CA11 = 0x8012CA11u, CA18 = 0x8012CA18u, CA1C = 0x8012CA1Cu, CA20 = 0x8012CA20u;
constexpr uint32_t CA28 = 0x8012CA28u, LOOK = 0x8012CA40u, CE40 = LOOK + 0x400u, CE58 = 0x8012CE58u, CE98 = 0x8012CE98u;
constexpr uint32_t CEB8 = 0x8012CEB8u, CEC4 = 0x8012CEC4u, ROWS = 0x80122DC8u, APPEAR = 0x80123030u;
constexpr uint32_t D500 = 0x8012D500u, D508 = 0x8012D508u, D558 = 0x8012D558u;
constexpr uint32_t CAM_MATRIX = 0x80230000u, CAM_PTR = 0x80231000u, CAM_ID = 0xA0000010u;
constexpr uint32_t CB_PRE = 0x80FF0010u, CB_POST = 0x80FF0020u, CB_BEGIN0 = 0x80FF0030u, CB_END0 = 0x80FF0040u;
constexpr uint32_t CB_BEGIN1 = 0x80FF0050u, CB_END1 = 0x80FF0060u, PALETTE_PRE = 0x801017D0u, GEO0 = 0x80FF1000u, GEO1 = 0x80FF1100u;
constexpr uint32_t PA_ACTOR = 0x80500000u, PA_MODEL = 0x80620000u, PA_POSE = 0x80510000u, PA_VEC = 0x80520000u;
constexpr uint32_t PA_POOL = 0x80530000u, PA_DATA = 0x80540100u, PA_DISPATCH = 0x80550000u, PA_CLASSES = 0x80136D88u;
constexpr uint32_t DESCR = 0x80132ED0u, ALIVE = 0x80135450u, RCV = 0x80250000u, FRAME_A = 0x807FE000u;
static_assert(MODEL_FIXTURE_ORIGINAL_D_8012C948 == CTX && MODEL_FIXTURE_ORIGINAL_D_8012C988 == COL &&
    MODEL_FIXTURE_ORIGINAL_D_8012C9A4 == ALPHA && MODEL_FIXTURE_ORIGINAL_D_8012CA40 == LOOK && MODEL_FIXTURE_ORIGINAL_D_80122DC8 == ROWS &&
    MODEL_FIXTURE_ORIGINAL_D_80123030 == APPEAR && MODEL_FIXTURE_ORIGINAL_D_8012CA11 == CA11 && MODEL_FIXTURE_ORIGINAL_D_8012D558 == D558,
    "source-backed original addresses match the bound metadata");
static_assert(MODEL_FIXTURE_IMAGE_ORIGIN >= 0x80800000u && MODEL_FIXTURE_IMAGE_ORIGIN + MODEL_FIXTURE_IMAGE_BYTES <= STACK - GUARD,
    "image disjoint from synthetic data and the stack guard");

constexpr uint32_t kBk = MODEL_FIXTURE_BK_STATE, kBkf = MODEL_FIXTURE_BK_FLOAT, kBks = MODEL_FIXTURE_BK_SHADOW;
constexpr uint32_t kCs = MODEL_FIXTURE_CAMERA_STATE, kSs = MODEL_FIXTURE_BRIDGE_STATE;
#define BKW(f) (kBk + uint32_t(offsetof(TooieBkState, f)))
#define OWN(f) (BKW(owner) + uint32_t(offsetof(TooieBkOwner, f)))
#define DIAG(f) (BKW(diagnostics) + uint32_t(offsetof(TooieBkDiagnostics, f)))
#define SHW(f) (kBks + uint32_t(offsetof(TooieBkShadow, f)))
#define CTL(f) (kCs + uint32_t(offsetof(TooieCameraState, control) + offsetof(TooieCameraControl, f)))
#define SAV(f) (kCs + uint32_t(offsetof(TooieCameraState, saved) + offsetof(TooieCameraProduction, f)))
#define FIL(i, f) (kCs + uint32_t(offsetof(TooieCameraState, fill) + (i) * sizeof(TooieCameraFill) + offsetof(TooieCameraFill, f)))
#define CDIAG(f) (kCs + uint32_t(offsetof(TooieCameraState, diagnostics) + offsetof(TooieCameraDiagnostics, f)))
#define BRW(f) (kSs + uint32_t(offsetof(TooieRenderBridgeState, f)))
#define ACW(f) (BRW(palette_context) + uint32_t(offsetof(TooieActorPaletteContext, f)))
// tooie_bk_float layout1 (bk_float.inc): frame 64, skinned 72, velocities 76, redirected 92, capture 96, pos 16640.
constexpr uint32_t KF_FRAME = kBkf + 64u, KF_SKINNED = kBkf + 72u, KF_VELOCITIES = kBkf + 76u, KF_REDIRECTED = kBkf + 92u;
constexpr uint32_t KF_CAP = kBkf + 96u, KF_POS = kBkf + 16640u, KF_VEL = kBkf + 16640u + 2u * 65536u * 4u;
// bk_float.inc is private; its measured extent must cover the skinning arrays' capacity (TOOIE_BK_FLOATS 65536).
static_assert(uint64_t(KF_VEL - kBkf) + 65536u * 4u <= MODEL_FIXTURE_BK_FLOAT_BYTES,
    "measured bk_float covers pos[2][TOOIE_BK_FLOATS] and vel[TOOIE_BK_FLOATS]");

std::vector<uint8_t> ram;
uint8_t* R = nullptr;
std::string failure;
struct Fail : std::runtime_error { using std::runtime_error::runtime_error; };
struct Stop : std::runtime_error { uint32_t site; explicit Stop(uint32_t s) : std::runtime_error("required stop"), site(s) {} };
std::string hex(uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08X", v); return b; }
void req(bool ok, const std::string& why) { if (!ok) throw Fail(why); }
gpr G(uint32_t a) { return S32(a); }
uint32_t rw(uint32_t a) { uint8_t* rdram = R; return uint32_t(MEM_W(0, G(a))); }
void wr(uint32_t a, uint32_t v) { uint8_t* rdram = R; MEM_W(0, G(a)) = int32_t(v); }
uint32_t rh(uint32_t a) { uint8_t* rdram = R; return uint32_t(uint16_t(MEM_HU(0, G(a)))); }
void wh(uint32_t a, uint32_t v) { uint8_t* rdram = R; MEM_H(0, G(a)) = int16_t(uint16_t(v)); }
uint32_t rb(uint32_t a) { uint8_t* rdram = R; return uint32_t(uint8_t(MEM_BU(0, G(a)))); }
void wb(uint32_t a, uint32_t v) { uint8_t* rdram = R; MEM_B(0, G(a)) = int8_t(uint8_t(v)); }
uint32_t fb(float f) { uint32_t u; std::memcpy(&u, &f, 4); return u; }
float bf(uint32_t u) { float f; std::memcpy(&f, &u, 4); return f; }
void wf(uint32_t a, float f) { wr(a, fb(f)); }
void wv(uint32_t a, float x, float y, float z) { wf(a, x); wf(a + 4u, y); wf(a + 8u, z); }
constexpr uint32_t ph(uint32_t v) { return v & 0x1FFFFFFFu; }
constexpr uint32_t rowop(uint32_t d) { return 0x80270000u + 0x100u * d; }
constexpr uint32_t rowtr(uint32_t d) { return 0x80270080u + 0x100u * d; }
bool in_frame(uint32_t v) { return v >= STACK - MODEL_FIXTURE_DE498_FRAME_BYTES && v < STACK; }

// One event per original boundary: name, recorded argument words, then any declared snapshot words.
struct Ev { std::string n; std::vector<uint32_t> w; };
std::vector<Ev> ev;
std::map<std::string, std::function<void(const std::vector<uint32_t>&)>> hook;
struct Script {
    float cam[3] = {0, 0, 0};
    bool diff_set = false;
    uint32_t diff[3] = {0, 0, 0};
    float dist = 100.0f, mult = 1.0f;
    uint32_t visible = 1, resource = 0, db_ok = 0, anim_out = 0, ae598 = 3, view = 0, phase = 0;
    uint32_t demo = 0;
    int32_t db_off[7] = {0, 0, 0, 0, 0, 0, 0};
} s;
uint32_t cur_sp = 0, graphs = 0, depth = 0;
// Graph snapshot word indices.
enum { G_B, G_GEO, G_GFX, G_MTX, G_SCALE, G_POS, G_ROT, G_EXTRA, G_AROT, G_CEC4, G_ROOTS, G_CEB8, G_KEY, G_VALID, G_ID };

std::vector<std::string> seq(std::initializer_list<const char*> only) {
    std::vector<std::string> out;
    for (const Ev& e : ev) {
        bool keep = only.size() == 0;
        for (const char* n : only) keep = keep || e.n == n;
        if (keep) out.push_back(e.n);
    }
    return out;
}
void order(const std::vector<std::string>& expect, std::initializer_list<const char*> only, const std::string& why) {
    const auto got = seq(only);
    std::string text;
    for (const auto& n : got) text += n + " ";
    req(got == expect, why + ": " + text);
}
size_t count(const std::string& n) {
    size_t k = 0;
    for (const Ev& e : ev) {
        if (e.n == n) {
            ++k;
        }
    }
    return k;
}
const std::vector<uint32_t>& nth(const std::string& n, size_t i = 0) {
    for (const Ev& e : ev) {
        if (e.n != n) {
            continue;
        }
        if (i == 0) {
            return e.w;
        }
        --i;
    }
    throw Fail("missing event " + n);
}
const std::vector<uint32_t>& one(const std::string& n) {
    req(count(n) == 1u, "exactly one " + n);
    return nth(n);
}
void words(uint32_t at, std::initializer_list<uint32_t> w, const std::string& why) {
    uint32_t i = 0;
    for (uint32_t v : w) {
        const uint32_t got = rw(at + 4u * i);
        req(got == v, why + " word " + std::to_string(i) + " " + hex(got) + " != " + hex(v));
        ++i;
    }
}
// Is `word` an opcode word (8-byte command stride) anywhere in [from, to)?
bool stream_has(uint32_t from, uint32_t to, uint32_t word) {
    for (uint32_t a = from; a < to; a += 8u) {
        if (rw(a) == word) {
            return true;
        }
    }
    return false;
}

uint32_t arg(const recomp_context* c, int i) { const gpr r[4] = {c->r4, c->r5, c->r6, c->r7}; return uint32_t(r[i]); }
uint32_t stk(const recomp_context* c, uint32_t off) { return rw(uint32_t(c->r29) + off); }
void clobber(recomp_context* c) {
    gpr* scratch[] = {&c->r1, &c->r2, &c->r3, &c->r4, &c->r5, &c->r6, &c->r7, &c->r8, &c->r9, &c->r10, &c->r11, &c->r12,
                      &c->r13, &c->r14, &c->r15, &c->r24, &c->r25};
    uint32_t n = 0;
    for (gpr* r : scratch) *r = G(0xC1A0B000u + n++);
    decltype(&c->f0) floats[] = {&c->f0, &c->f1, &c->f2, &c->f3, &c->f4, &c->f5, &c->f6, &c->f7, &c->f8, &c->f9,
                                 &c->f10, &c->f11, &c->f12, &c->f13, &c->f14, &c->f15, &c->f16, &c->f17, &c->f18, &c->f19};
    for (auto* f : floats) f->u64 = 0x7FF4C1A000000000ull + n++;
    c->hi = G(0xC1A0B0FEu);
    c->lo = G(0xC1A0B0FFu);
}
// Every double follows the same four visible steps:
//   1. capture the declared entry words (arguments, stack words, snapshots) into locals;
//   2. rec(): record that event, then poison the caller-saved (volatile) GPR/FPR/HI/LO state;
//   3. the declared small writes, then the scripted hook;
//   4. the declared return value, written last.
std::vector<uint32_t> rec(uint8_t* rd, recomp_context* c, const char* n, std::vector<uint32_t> w) {
    if (rd != R) {
        failure = std::string("double ") + n + " received foreign RAM";
    }
    cur_sp = uint32_t(c->r29);
    ev.push_back({n, w});
    clobber(c);
    return w;
}
void fire(const char* n, const std::vector<uint32_t>& w) {
    auto h = hook.find(n);
    if (h == hook.end()) {
        return;
    }
    auto f = h->second;   // copy: the hook may re-enter fire() (one controlled nested DE498)
    f(w);
}
void give(recomp_context* c, uint32_t v) {
    c->r2 = G(v);
}
void givef(recomp_context* c, float v) {
    c->f0.u32l = fb(v);
}
// Deform double arguments plus the published BK capture words (key, command, deform, header, pose, entry, valid, model).
std::vector<uint32_t> deform_args(const recomp_context* c) {
    std::vector<uint32_t> w = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    for (uint32_t i = 0; i < 32u; i += 4u) {
        w.push_back(rw(KF_CAP + i));
    }
    return w;
}
void cb_pre(uint8_t* rd, recomp_context* c) {
    const uint32_t argument = arg(c, 0);
    const auto w = rec(rd, c, "PRE", {argument});
    fire("PRE", w);
    give(c, 0);
}
void cb_post(uint8_t* rd, recomp_context* c) {
    const uint32_t argument = arg(c, 0);
    const auto w = rec(rd, c, "POST", {argument});
    fire("POST", w);
    give(c, 0);
}
void cb_begin(uint8_t* rd, recomp_context* c, const char* n) {
    const std::vector<uint32_t> entry = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    const auto w = rec(rd, c, n, entry);
    fire(n, w);
}
void cb_begin0(uint8_t* rd, recomp_context* c) {
    cb_begin(rd, c, "BEGIN0");
}
void cb_begin1(uint8_t* rd, recomp_context* c) {
    cb_begin(rd, c, "BEGIN1");
}
// Appearance end has no defined arguments: incidental a0..a3 are not recorded.
void cb_end0(uint8_t* rd, recomp_context* c) {
    const auto w = rec(rd, c, "END0", std::vector<uint32_t>{});
    fire("END0", w);
}
void cb_end1(uint8_t* rd, recomp_context* c) {
    const auto w = rec(rd, c, "END1", std::vector<uint32_t>{});
    fire("END1", w);
}

using saved_gpr = decltype(&recomp_context::r16);
using saved_fpr = decltype(&recomp_context::f20);
const saved_gpr callee_gprs[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23, &recomp_context::r28, &recomp_context::r30};
const saved_fpr callee_fprs[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27, &recomp_context::f28,
    &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
// Initialize the caller's FINAL context object in place: f_odd addresses this object's own f0 (FR0 mode), so no
// return or copy can leave it pointing into a former temporary.
void seed(recomp_context& c, uint32_t sp) {
    c = recomp_context{};
    uint32_t n = 16u;
    for (saved_gpr r : callee_gprs) {
        c.*r = G(0x5A5A0000u + n++);
    }
    for (saved_fpr f : callee_fprs) {
        (c.*f).u64 = 0x4142434400000000ull + n++;
    }
    c.r29 = G(sp);
    c.r31 = G(0x8071C2C4u);
    c.f_odd = &c.f0.u32h;
    c.mips3_float_mode = 0;
}
// FR0: the odd-half pointer belongs to this final object; the mode and status (FR bit 26 clear) are unchanged.
void fr0(const recomp_context& c, const recomp_context& b, const char* when) {
    req(c.f_odd == &c.f0.u32h, std::string("f_odd addresses the final context's own f0 ") + when);
    req(c.mips3_float_mode == 0 && c.status_reg == b.status_reg && (c.status_reg & 0x04000000u) == 0u,
        std::string("FR0 mode/status ") + when);
}
void preserved(const recomp_context& c, const recomp_context& b) {
    for (saved_gpr r : callee_gprs) {
        req(c.*r == b.*r, "callee-saved GPR preserved");
    }
    for (saved_fpr f : callee_fprs) {
        req((c.*f).u64 == (b.*f).u64, "callee-saved FPR preserved");
    }
    req(c.r29 == b.r29 && c.r31 == b.r31, "SP/RA preserved");
    fr0(c, b, "after the call");
}
void canaries() {
    for (uint32_t a = STACK - GUARD; a < STACK + 0x40u; ++a) {
        wb(a, 0xA5u);
    }
}
void guards(uint32_t above) {
    for (uint32_t a = STACK - GUARD; a < STACK - MODEL_FIXTURE_STACK_BYTES; ++a) {
        req(rb(a) == 0xA5u, "write below the measured frames");
    }
    for (uint32_t a = STACK + above; a < STACK + 0x40u; ++a) {
        req(rb(a) == 0xA5u, "write above the argument words");
    }
    req(failure.empty(), failure);
}
// One actual guest helper call: o32 a0..a3.
uint32_t gcall(recomp_func_t* fn, uint32_t a0 = 0, uint32_t a1 = 0, uint32_t a2 = 0, uint32_t a3 = 0) {
    canaries();
    recomp_context c{};
    seed(c, STACK);
    c.r4 = G(a0);
    c.r5 = G(a1);
    c.r6 = G(a2);
    c.r7 = G(a3);
    const recomp_context before = c;
    fr0(c, before, "before the call");
    fn(R, &c);
    preserved(c, before);
    guards(0x10u);
    return uint32_t(c.r2);
}
// Six o32 words: a0 buffers, a1 position, a2 rotation, a3 scale bits, sp+0x10 extra, sp+0x14 model.
// wrong=true is the test-only negative ABI call: scale goes in f12/f14 and a3 is 0.
uint32_t invoke(uint32_t sp, uint32_t pos, uint32_t rot, uint32_t scale, uint32_t extra, uint32_t model, bool wrong) {
    wr(sp + 0x10u, extra);
    wr(sp + 0x14u, model);
    recomp_context c{};
    seed(c, sp);
    c.r4 = G(BUF);
    c.r5 = G(pos);
    c.r6 = G(rot);
    if (wrong) {
        c.r7 = G(0);
        c.f12.u32l = scale;
        c.f14.u32l = scale;
    } else {
        c.r7 = G(scale);
    }
    const recomp_context before = c;
    fr0(c, before, "before DE498");
    candidate::func_800DE498(R, &c);
    preserved(c, before);
    return uint32_t(c.r2);
}
uint32_t draw(uint32_t model, float scale = 1.25f, uint32_t pos = POS, uint32_t rot = ROT, uint32_t extra = EXTRA, bool wrong = false) {
    canaries();
    const uint32_t r = invoke(STACK, pos, rot, fb(scale), extra, model, wrong);
    guards(0x18u);
    return r;
}
// The single controlled nested DE498, from a graph/callback double; it uses the live parent DE498 SP.
uint32_t nested(uint32_t model) {
    req(depth == 0u, "test-only nesting is limited to one level");
    depth = 1u;
    const uint32_t r = invoke(cur_sp, POS, ROT, fb(1.25f), EXTRA, model, false);
    depth = 0u;
    return r;
}
const std::vector<uint8_t>& image() {
    static const std::vector<uint8_t> bytes = [] {
        std::ifstream f(MODEL_FIXTURE_IMAGE_PATH, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }();
    return bytes;
}
} // namespace mf

using namespace mf;
#define DBL(n) extern "C" void n(uint8_t* rd, recomp_context* c)

// Original/OS service doubles. Each body keeps the four steps in order: capture, rec() (record + poison),
// declared writes then hook, declared return.
DBL(func_800E39A8) {
    const uint32_t position_out = arg(c, 0);
    const uint32_t rotation_out = arg(c, 1);
    const auto w = rec(rd, c, "E39A8", {position_out, rotation_out});
    wv(position_out, s.cam[0], s.cam[1], s.cam[2]);
    wv(rotation_out, 0, 0, 0);
    fire("E39A8", w);
}
DBL(func_800EE7F8) {
    const uint32_t dst = arg(c, 0);
    const uint32_t src = arg(c, 1);
    const auto w = rec(rd, c, "EE7F8", {dst, src});
    for (uint32_t i = 0; i < 12u; i += 4u) {
        wr(dst + i, rw(src + i));
    }
    fire("EE7F8", w);
}
DBL(func_800EFD24) {
    const uint32_t dst = arg(c, 0);
    const auto w = rec(rd, c, "EFD24", {dst});
    wv(dst, 0, 0, 0);
    fire("EFD24", w);
}
DBL(func_800EFB24) {
    const uint32_t dst = arg(c, 0);
    const uint32_t minuend = arg(c, 1);
    const uint32_t subtrahend = arg(c, 2);
    const auto w = rec(rd, c, "EFB24", {dst, minuend, subtrahend});
    for (uint32_t i = 0; i < 3u; ++i) {
        uint32_t value;
        if (s.diff_set) {
            value = s.diff[i];
        } else {
            value = fb(bf(rw(minuend + 4u * i)) - bf(rw(subtrahend + 4u * i)));
        }
        wr(dst + 4u * i, value);
    }
    fire("EFB24", w);
}
DBL(mlAbsF) {
    const uint32_t value = c->f12.u32l;
    const auto w = rec(rd, c, "mlAbsF", {value});
    fire("mlAbsF", w);
    c->f0.u32l = value & 0x7FFFFFFFu;
}
DBL(func_800EEF94) {
    const uint32_t a0 = arg(c, 0);
    const auto w = rec(rd, c, "EEF94", {a0});
    fire("EEF94", w);
    givef(c, s.dist);
}
DBL(func_800E42C0) {
    const auto w = rec(rd, c, "E42C0", std::vector<uint32_t>{});
    fire("E42C0", w);
    givef(c, s.mult);
}
DBL(func_800E3E8C) {
    const uint32_t a0 = arg(c, 0);
    const uint32_t a1 = arg(c, 1);
    const auto w = rec(rd, c, "E3E8C", {a0, a1});
    fire("E3E8C", w);
    give(c, s.visible);
}
DBL(tooie_demo_actor_predraw) {
    const auto w = rec(rd, c, "DEMO_ACTOR", {arg(c, 0)});
    req(rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 1u, "generic preparation is inside extra-demo scope");
    fire("DEMO_ACTOR", w);
}
DBL(func_800A9CAC) {
    const auto w = rec(rd, c, "A9CAC", std::vector<uint32_t>{});
    fire("A9CAC", w);
    give(c, s.demo);
}
DBL(func_800D674C) {
    const uint32_t a0 = arg(c, 0);
    const auto w = rec(rd, c, "D674C", {a0});
    fire("D674C", w);
    give(c, s.resource);
}
DBL(func_800DB9FC) {
    const uint32_t cache = arg(c, 0);
    const uint32_t slot = arg(c, 1);
    const uint32_t out = arg(c, 2);
    const uint32_t cache_byte = rb(CTX + 0x24u);
    const auto w = rec(rd, c, "DB9FC", {cache, slot, cache_byte});
    req(slot < 7u, "seven animated slots");
    wr(out, uint32_t(s.db_off[slot]));
    fire("DB9FC", w);
    give(c, (s.db_ok >> slot) & 1u);
}
DBL(func_80013C80) {
    std::vector<uint32_t> entry = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    for (uint32_t off = 0x10u; off <= 0x28u; off += 4u) {
        entry.push_back(stk(c, off));
    }
    const auto w = rec(rd, c, "13C80", entry);
    fire("13C80", w);
}
DBL(osWritebackDCache) {
    const uint32_t a0 = arg(c, 0);
    const uint32_t a1 = arg(c, 1);
    const auto w = rec(rd, c, "WB", {a0, a1});
    fire("WB", w);
}
DBL(osVirtualToPhysical) {
    const uint32_t virt = arg(c, 0);
    req(virt >= 0x80000000u && virt < 0x81000000u, "VTP stub contract: fixture KSEG0 pointers only " + hex(virt));
    const uint32_t alpha = rw(ALPHA);
    const auto w = rec(rd, c, "VTP", {virt, alpha});
    fire("VTP", w);
    give(c, ph(virt));
}
DBL(func_800D2C54) {
    const uint32_t slot = arg(c, 0);
    const uint32_t gfx = rw(slot);
    const auto w = rec(rd, c, "D2C54", {slot, gfx});
    wr(gfx, 0xD2C54000u);
    wr(gfx + 4u, 0xD2C54001u);
    wr(slot, gfx + 8u);
    fire("D2C54", w);
}
DBL(func_800B27E0) {
    const uint32_t a0 = arg(c, 0);
    const uint32_t c824 = rw(C824);
    const auto w = rec(rd, c, "B27E0", {a0, c824});
    fire("B27E0", w);
    give(c, 0xB27E0000u);
}
DBL(func_800ADCD0) {
    const uint32_t dst = arg(c, 0);
    const uint32_t a1 = arg(c, 1);
    const auto w = rec(rd, c, "ADCD0", {dst, a1});
    wr(dst, s.anim_out);
    fire("ADCD0", w);
}
DBL(func_800AE160) {
    const uint32_t dst = arg(c, 0);
    const uint32_t a1 = arg(c, 1);
    const uint32_t a2 = arg(c, 2);
    const auto w = rec(rd, c, "AE160", {dst, a1, a2});
    wr(dst, s.anim_out);
    fire("AE160", w);
}
DBL(_dbzone_entrypoint_1) {
    const std::vector<uint32_t> entry = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    const auto w = rec(rd, c, "dbzone1", entry);
    fire("dbzone1", w);
}
DBL(_glzone_entrypoint_2) {
    const uint32_t a0 = arg(c, 0);
    const auto w = rec(rd, c, "glzone2", {a0});
    fire("glzone2", w);
}
DBL(_dbanim_entrypoint_0) {
    const std::vector<uint32_t> entry = deform_args(c);
    const auto w = rec(rd, c, "dbanim0", entry);
    fire("dbanim0", w);
}
DBL(_dbanim_entrypoint_1) {
    const std::vector<uint32_t> entry = deform_args(c);
    const auto w = rec(rd, c, "dbanim1", entry);
    fire("dbanim1", w);
}
DBL(func_80019CD4) {
    const auto w = rec(rd, c, "19CD4", std::vector<uint32_t>{});
    fire("19CD4", w);
}
DBL(func_80019750) {
    const std::vector<uint32_t> entry = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    const auto w = rec(rd, c, "19750", entry);
    fire("19750", w);
}
DBL(mlMtxRotatePYR) {
    const std::vector<uint32_t> entry = {c->f12.u32l, c->f14.u32l, arg(c, 2)};
    const auto w = rec(rd, c, "mlMtxRotatePYR", entry);
    fire("mlMtxRotatePYR", w);
}
DBL(mlMtxScale_xyz) {
    const std::vector<uint32_t> entry = {c->f12.u32l, c->f14.u32l, arg(c, 2)};
    const auto w = rec(rd, c, "mlMtxScale_xyz", entry);
    fire("mlMtxScale_xyz", w);
}
DBL(func_80018C50) {
    const uint32_t a0 = arg(c, 0);
    const auto w = rec(rd, c, "18C50", {a0});
    fire("18C50", w);
}
DBL(mlMtxGet) {
    const uint32_t dst = arg(c, 0);
    const auto w = rec(rd, c, "mlMtxGet", {dst});
    for (uint32_t i = 0; i < 16u; ++i) {
        wf(dst + 4u * i, i % 5u ? 0.0f : 1.0f);
    }
    fire("mlMtxGet", w);
}
DBL(mlMtxApply) {
    const uint32_t a0 = arg(c, 0);
    const auto w = rec(rd, c, "mlMtxApply", {a0});
    fire("mlMtxApply", w);
}
DBL(func_800AE598) {
    const uint32_t a0 = arg(c, 0);
    const uint32_t slot = arg(c, 1);
    const uint32_t a2 = arg(c, 2);
    const uint32_t cursor = rw(slot);
    const auto w = rec(rd, c, "AE598", {a0, slot, a2, cursor});
    wr(slot, rw(slot) + 64u * s.ae598);
    fire("AE598", w);
}
// Declared graph-dispatch boundary: snapshot (G_* indices), one sentinel command, optional scripted hook. No traversal.
DBL(func_800DE2A4) {
    const uint32_t b = arg(c, 0);
    const uint32_t geo = arg(c, 1);
    const std::vector<uint32_t> snapshot = {
        b, geo, rw(BUF), rw(BUF + 4u),
        rw(CTX), rw(CTX + 4u), rw(CTX + 8u), rw(CTX + 12u), rw(CTX + 16u),
        rw(CEC4), rw(BKW(root_depth)), rw(CEB8), rw(KF_CAP), rw(KF_CAP + 24u),
        rw(BKW(cur_drawn_model_transform_id))};
    const auto w = rec(rd, c, "DE2A4", snapshot);
    const uint32_t g = rw(b);
    ++graphs;
    wr(g, 0xDE2A4000u + graphs);
    wr(g + 4u, geo);
    wr(b, g + 8u);
    fire("DE2A4", w);
}
// Declared no-op reset boundary: observation only; no original reset or global save/restore.
DBL(func_800DE318) {
    const std::vector<uint32_t> snapshot = {
        rw(BUF), rw(BUF + 4u), rw(C82C), rw(BKW(root_depth)), rw(CEC4), rw(C940), rw(CTX + 4u), rw(ALPHA)};
    const auto w = rec(rd, c, "DE318", snapshot);
    fire("DE318", w);
}
DBL(func_8010EF70) {
    const std::vector<uint32_t> entry = {arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3)};
    const auto w = rec(rd, c, "EF70", entry);
    fire("EF70", w);
}
DBL(func_8010F270) {
    const auto w = rec(rd, c, "F270", std::vector<uint32_t>{});
    fire("F270", w);
}
DBL(func_800A89F8) {
    rec(rd, c, "A89F8", std::vector<uint32_t>{});
    give(c, s.view);
}
DBL(func_800EB854) {
    rec(rd, c, "EB854", std::vector<uint32_t>{});
    give(c, s.phase);
}
DBL(func_80100368) {
    const uint32_t actor = arg(c, 0);
    req(actor == PA_ACTOR, "palette ActorData getter receives the captured actor");
    rec(rd, c, "80100368", {actor});
    give(c, PA_DATA);
}
DBL(func_80104148) {
    const uint32_t i = arg(c, 0);
    req(i < 11u, "palette class getter index within the original 11");
    rec(rd, c, "80104148", {i});
    give(c, PA_CLASSES + 20u * i);
}
DBL(func_80104200) {
    const uint32_t h = arg(c, 0), pool = rw(0x80136E70u);
    req(h > 0u && h < rh(pool + 2u), "bounded controller handle");
    rec(rd, c, "80104200", {h});
    give(c, pool + 4u + h * rh(pool));
}
DBL(func_800AE080) {
    const uint32_t h = arg(c, 0);
    req(h == 1u, "only the seeded pose handle");
    rec(rd, c, "AE080", {h});
    give(c, PA_POSE);
}
// Native termination boundary: never returns to guest code.
DBL(tooie_bridge_required_stop) {
    (void)rd;
    const uint32_t site = arg(c, 0);
    ev.push_back({"STOP", {site}});
    throw Stop(site);
}

// Closed synthetic map of the DE498 dynamic callback words; any other target fails immediately.
extern "C" recomp_func_t* get_function(int32_t vram) {
    switch (uint32_t(vram)) {
    case CB_PRE: case PALETTE_PRE: return cb_pre;
    case CB_POST: return cb_post;
    case CB_BEGIN0: return cb_begin0;
    case CB_BEGIN1: return cb_begin1;
    case CB_END0: return cb_end0;
    case CB_END1: return cb_end1;
    default: break;
    }
    failure = "unknown dynamic callback target " + hex(uint32_t(vram));
    throw Fail(failure);
}

#include "model_operation_cases.inc"

int main() {
    std::cout << "DE498 model operation fixture: actual compiled func_800DE498 and its 22 bound authored guest helpers; "
                 "original/OS services, the DE2A4 graph component boundary, DE318 reset and the four dynamic callbacks are recording doubles "
                 "(no graph execution: graph21 runs only in its separate fixture; no original traversal, reset or callee algorithm ran); synthetic RAM; "
                 "no player/renderer/RT64/original-callee claim." << std::endl;
    int failed = 0;
    for (const mf::Case& c : mf::cases) {
        try {
            c.fn();
            std::cout << "PASS " << c.name << std::endl;
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "FAIL " << c.name << ": " << e.what() << std::endl;
        }
    }
    return failed ? 1 : 0;
}
