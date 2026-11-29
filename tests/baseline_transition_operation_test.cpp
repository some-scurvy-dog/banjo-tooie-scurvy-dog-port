// Transition operations, executable fixture. This file runs the actual selected MIPS-translated authored transition C.
// Root extracts these functions from the generated TU into namespace candidate:
//   gctransitionDll entry 0 (draw), 808000D8 (config), C9214 (registry free), C929C (registry reset),
//   A78E8 submit-current, the actual transition state API, the actual camera admission helper, and
//   their reachable private outlined helpers.
// Original-game callees and the four BK role/menu helpers are recording doubles. The real role helpers are
// covered by baseline_bk_policy_test.
//
// Every double works in three steps:
//   1. It records its arguments.
//   2. It clobbers the caller-saved GPRs (at, v0, v1, a0-a3, t0-t9), f0-f19 and hi/lo.
//   3. It writes only its declared return.
//
// The doubles have these declared stub effects. They are not the original algorithms:
//   - E44FC advances gfx by 24 and mtx by 128.
//   - B99CC advances the cursor it receives by 16.
//   - EFA4C and EFD24 write their vectors.
//   - The 80800098 scale helper doubles *scale.
//   - F1480 returns 0.5f.
//   - D674C, 8008B4D4 and 8008AD80 return fixed tokens.
//   - heap_free poisons the freed 0x34 bytes.
//
// Two things are not observable here:
//   - The store order inside C929C, because no call separates its stores.
//   - The original malformed-count C9214 loop, which is a separately disclosed compiled-behavior limit.
//
// Synthetic 16 MiB RAM only. This fixture makes no game launch, renderer, RT64, asset, pixel or performance claim.
#include "recomp.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>
#include "bk_pipeline.h"
#include "bk_pipeline_selection_layout.h"
#include "camera_identity_layout.h"
#include "camera_identity.h"
#include "transition_selection_layout.h"

#ifndef TRANSITION_FIXTURE_IMAGE_PATH
#error Define TRANSITION_FIXTURE_IMAGE_PATH as the exact linked boot.bin
#endif
#ifndef TRANSITION_FIXTURE_STACK_BYTES
#error Define TRANSITION_FIXTURE_STACK_BYTES as the measured whole call-chain frame bound
#endif
#ifndef TOOIE_TRANSITION_STATE
#error transition_selection_layout.h must provide the linked tooie_transition_state address
#endif
#ifndef TOOIE_TRANSITION_STATE_BYTES
#error transition_selection_layout.h must provide the measured tooie_transition_state extent
#endif

// The generated code relocates section 666 (gctransitionDll) through this table.
static int32_t transition_section_backing[1024];
extern "C" {
int32_t* section_addresses = transition_section_backing;
}

// Recording doubles, declared before the candidate so that its original calls bind here.
// The state API, the camera admission helper, C9214 and the other replacements are never doubled.
extern "C" {
void func_800E41CC(uint8_t*, recomp_context*);
void func_800EFA4C(uint8_t*, recomp_context*);
void func_800EFD24(uint8_t*, recomp_context*);
void func_800E3C8C(uint8_t*, recomp_context*);
void func_800E3BAC(uint8_t*, recomp_context*);
void func_800E3C30(uint8_t*, recomp_context*);
void func_800E3CE8(uint8_t*, recomp_context*);
void func_800E44FC(uint8_t*, recomp_context*);
void func_8008B304(uint8_t*, recomp_context*);
void func_8008B4D4(uint8_t*, recomp_context*);
void func_800DF41C(uint8_t*, recomp_context*);
void func_800DF830(uint8_t*, recomp_context*);
void func_800D674C(uint8_t*, recomp_context*);
void func_80800098_gctransitionDll(uint8_t*, recomp_context*);
void func_800F1480(uint8_t*, recomp_context*);
void func_800DE318(uint8_t*, recomp_context*);
void func_800DE448(uint8_t*, recomp_context*);
void func_800B99CC(uint8_t*, recomp_context*);
void func_800E4208(uint8_t*, recomp_context*);
void func_8008ADBC(uint8_t*, recomp_context*);
void aligned4_memcpy(uint8_t*, recomp_context*);
void func_8008AD80(uint8_t*, recomp_context*);
void anctrl_reset(uint8_t*, recomp_context*);
void anctrl_setIndex(uint8_t*, recomp_context*);
void anctrl_setDuration(uint8_t*, recomp_context*);
void anctrl_setPlaybackType(uint8_t*, recomp_context*);
void func_8008B188(uint8_t*, recomp_context*);
void func_8008B10C(uint8_t*, recomp_context*);
void anctrl_start(uint8_t*, recomp_context*);
void osViBlack(uint8_t*, recomp_context*);
void osViBlack_recomp(uint8_t*, recomp_context*);
void func_80090684(uint8_t*, recomp_context*);
void func_800EA334(uint8_t*, recomp_context*);
void func_800FC6B0(uint8_t*, recomp_context*);
void func_800FCB54(uint8_t*, recomp_context*);
void func_800FCA90(uint8_t*, recomp_context*);
void func_800FC8EC(uint8_t*, recomp_context*);
void _gcaudiolist_entrypoint_0(uint8_t*, recomp_context*);
void heap_free(uint8_t*, recomp_context*);
void tooie_bk_transition_role_begin(uint8_t*, recomp_context*);
void tooie_bk_transition_role_end(uint8_t*, recomp_context*);
void tooie_bk_menu_model_begin(uint8_t*, recomp_context*);
void tooie_bk_menu_model_end(uint8_t*, recomp_context*);
}

namespace candidate {
#include "transition_fixture_declarations.inc"
#include "transition_fixture.inc"
}

namespace {
constexpr uint32_t bk = TOOIE_BK_STATE, cs = TOOIE_CAMERA_STATE_VRAM, ts = TOOIE_TRANSITION_STATE;
// The measured linked extent of tooie_transition_state. The fixture reads last_frame, then the five views
// {generation, fresh, drawn, emitted, emitted_generation}; bytes after the fifth view are not views.
constexpr uint32_t ts_bytes = TOOIE_TRANSITION_STATE_BYTES;
constexpr uint32_t ts_views = 5u, ts_view_fields = 5u, ts_view_end = 4u + ts_views * ts_view_fields * 4u;
static_assert(ts_view_end <= ts_bytes, "the measured transition state covers last_frame and the five views");
constexpr uint32_t image_load = 0x80801000u;
constexpr uint32_t ram_bytes = 16u * 1024u * 1024u;
constexpr uint64_t ram_end = 0x80000000ull + ram_bytes;
constexpr uint32_t stack = 0x80700000u, guard = 4096u, frame_bound = TRANSITION_FIXTURE_STACK_BYTES;
static_assert(frame_bound > 0u && frame_bound < guard, "finite measured call-chain frames inside the guard");

// Original Tooie addresses. The section-666 placements and the clip float values are synthetic.
constexpr uint32_t transition_base = 0x80200000u, moved_base = 0x80300000u;
constexpr uint32_t clip_lo_offset = 0x10E4u, clip_hi_offset = 0x10E8u;
constexpr uint32_t flash_color_offset = 0x10CCu, fade_color_offset = 0x10D8u;
constexpr uint32_t registry = 0x8012AB40u, registry_count = 0x8012AB54u;
constexpr uint32_t redirect = 0x8012D508u, global_buffers = 0x80127658u; // GC_TRANSITION_GLOBAL_BUFFERS

// Disjoint scratch addresses.
constexpr uint32_t obj_a = 0x80400000u, obj_b = 0x80400100u, obj_c = 0x80400200u, obj_d = 0x80400300u;
constexpr uint32_t config_addr = 0x80401000u, old_anim = 0x80402000u, new_anim = 0x80402100u;
constexpr uint32_t alt_buffers = 0x80403000u, gfx0 = 0x80500000u, mtx0 = 0x80510000u;
constexpr uint32_t image_token = 0x80520000u, pose_token = 0x80520100u;
constexpr uint32_t camera_main_base = 0x80600000u, camera_main_end = camera_main_base + TOOIE_CAMERA_M_BYTES;
static_assert(camera_main_end <= stack - guard, "synthetic MAIN span below the stack guard");
static_assert(bk >= stack + 32u && cs >= stack + 32u && ts >= image_load && uint64_t(ts) + ts_bytes <= ram_end,
    "state spans above the stack and scratch");

// Authored original offsets (transition_layout.h), serialized explicitly: o32, not host pointer sizes.
namespace obj {
constexpr uint32_t view = 0x00u, draw_count = 0x04u, config = 0x08u, state = 0x1Cu, timer_source = 0x1Du;
constexpr uint32_t pad1e = 0x1Eu, pad1f = 0x1Fu, model = 0x20u, rotation = 0x24u, timer = 0x28u;
constexpr uint32_t anctrl = 0x2Cu, substate = 0x30u, bytes = 0x34u;
}
namespace cfg {
constexpr uint32_t uid = 0x00u, state = 0x01u, next_state = 0x02u, unknown3 = 0x03u, duration = 0x04u;
constexpr uint32_t model = 0x08u, animation = 0x0Cu, scale = 0x10u, bytes = 0x14u;
}
enum class Field : uint32_t { generation = 0, fresh = 1, drawn = 2, emitted = 3, emitted_generation = 4 };
constexpr uint32_t f_last_frame = ts;
constexpr uint32_t view_field(uint32_t view, Field f) { return ts + 4u + 20u * view + 4u * uint32_t(f); }

constexpr uint32_t f_diag = bk + offsetof(TooieBkState, diagnostics);
constexpr uint32_t f_frames = f_diag + offsetof(TooieBkDiagnostics, frames);
constexpr uint32_t f_root_groups = f_diag + offsetof(TooieBkDiagnostics, root_groups);
constexpr uint32_t f_groups = f_diag + offsetof(TooieBkDiagnostics, groups);
constexpr uint32_t f_owner_kind = bk + offsetof(TooieBkState, owner) + offsetof(TooieBkOwner, kind);
constexpr uint32_t f_owner_id = bk + offsetof(TooieBkState, owner) + offsetof(TooieBkOwner, id);
constexpr uint32_t f_control = cs + offsetof(TooieCameraState, control);
constexpr uint32_t f_cam_magic = f_control + offsetof(TooieCameraControl, magic);
constexpr uint32_t f_cam_layout = f_control + offsetof(TooieCameraControl, layout);
constexpr uint32_t f_cam_active = f_control + offsetof(TooieCameraControl, active);
constexpr uint32_t f_cam_main_base = f_control + offsetof(TooieCameraControl, main_base);
constexpr uint32_t f_cam_main_begin = f_control + offsetof(TooieCameraControl, main_begin);
constexpr uint32_t f_cam_main_end = f_control + offsetof(TooieCameraControl, main_end);
constexpr uint32_t f_cam_latch = f_control + offsetof(TooieCameraControl, latch);
constexpr uint32_t f_cam_role = f_control + offsetof(TooieCameraControl, role);

constexpr uint32_t enclosing_role = TOOIE_CAMERA_PRE_WORLD;
constexpr uint32_t enclosing_kind = TOOIE_BK_OWNER_ACTOR, enclosing_id = 0x50000100u;
constexpr uint32_t view2_id = 0x30060200u; // TOOIE_TRANSITION_FIRST_ID + 2 * TOOIE_TRANSITION_STRIDE
static_assert(view2_id == TOOIE_BK_MENU_ID_END + 2u * TOOIE_BK_TRANSFORM_ID_COUNT, "transition IDs follow the menu window");
constexpr uint32_t set_filter = 0xE3001201u, filter_point = 0x0u, filter_bilerp = 0x2000u;
constexpr uint32_t set_dither = 0xE3001801u, dither_disable = 0xC0u, dither_magicsq = 0x0u;
constexpr uint32_t role_for(uint32_t view, bool fresh_view) {
    return (TOOIE_CAMERA_TRANSITION_ROLE_FIRST + view) | (fresh_view ? TOOIE_CAMERA_TRANSITION_ROLE_SKIP : 0u);
}

struct Event { std::string name; uint32_t a0, a1, a2, a3; uint32_t gen[5]; };
struct MaskDraw {
    uint32_t position_ptr, rotation_ptr, position[3], rotation[3], scale, fourth, image, sp, role, owner_kind, owner_id;
};
enum class Emit { root, groups, none, at_end };

std::vector<uint8_t> ram;
uint8_t* rdram_ptr = nullptr;
float clip_lo_value = 0.0f, clip_hi_value = 0.0f;
std::vector<Event> events;
std::vector<MaskDraw> masks;
std::string double_failure;
Emit emit_mode = Emit::root;
bool menu_pays = true, menu_open = false, role_open = false;
uint32_t menu_token = 0, menu_issued = 0, menu_saved_kind = 0, menu_saved_id = 0, role_returned = 0;
uint32_t emitted_at_end = 0, watched_self = obj_a, watched_buffers = global_buffers, cursor_gfx = 0, cursor_mtx = 0;

gpr guest(uint32_t a) { return S32(a); }
uint32_t word(uint32_t a) { uint8_t* rdram = rdram_ptr; return uint32_t(MEM_W(0, guest(a))); }
void put(uint32_t a, uint32_t v) { uint8_t* rdram = rdram_ptr; MEM_W(0, guest(a)) = int32_t(v); }
uint8_t byte(uint32_t a) { uint8_t* rdram = rdram_ptr; return uint8_t(MEM_BU(0, guest(a))); }
void put_byte(uint32_t a, uint8_t v) { uint8_t* rdram = rdram_ptr; MEM_B(0, guest(a)) = int8_t(v); }
uint32_t bits(float v) { uint32_t w; std::memcpy(&w, &v, 4); return w; }
float real(uint32_t w) { float v; std::memcpy(&v, &w, 4); return v; }
bool close_to(float a, float b) { return std::fabs(a - b) <= 1e-5f; }
bool on_stack(uint32_t p) { return p >= stack - frame_bound && p < stack; }
void require(bool ok, const std::string& why) { if (!ok) throw std::runtime_error(why); }
void check(bool ok, const char* why) { if (!ok && double_failure.empty()) double_failure = why; }
uint32_t vw(uint32_t view, Field f) { return word(view_field(view, f)); }

std::vector<uint8_t> bytes_at(uint32_t at, uint32_t n) {
    std::vector<uint8_t> v;
    for (uint32_t i = 0; i < n; ++i) v.push_back(byte(at + i));
    return v;
}
std::vector<uint32_t> view_words() {
    std::vector<uint32_t> v;
    for (uint32_t view = 0u; view < ts_views; ++view) {
        for (uint32_t field = 0u; field < ts_view_fields; ++field) v.push_back(vw(view, Field(field)));
    }
    return v;
}
void note(const char* name, uint32_t a0 = 0, uint32_t a1 = 0, uint32_t a2 = 0, uint32_t a3 = 0) {
    Event e{name, a0, a1, a2, a3, {}};
    for (uint32_t v = 0; v < 5u; ++v) e.gen[v] = vw(v, Field::generation);
    events.push_back(e);
}

// The linked image, read once from the local boot.bin. Root executes this fixture; nothing launches the game.
const std::vector<uint8_t>& linked_image() {
    static std::vector<uint8_t> bytes;
    if (bytes.empty()) {
        std::ifstream in(TRANSITION_FIXTURE_IMAGE_PATH, std::ios::binary);
        require(bool(in), "cannot read TRANSITION_FIXTURE_IMAGE_PATH");
        bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    return bytes;
}

void set_registry(std::initializer_list<uint32_t> objects) {
    uint32_t slot = 0;
    for (uint32_t o : objects) put(registry + 4u * slot++, o);
    put_byte(registry_count, uint8_t(slot));
}

// Default A: view, draw count 7, config {uid 0, duration 2, model 0x456, animation 0, scale 3}, state 5, model
// 0x456, rotation 80, timer .5, no animation, substate 3. Config byte +3 and object +0x1E/+0x1F are sentinels.
void default_object(uint32_t at, uint32_t view) {
    put(at + obj::view, view);
    put(at + obj::draw_count, 7u);
    put_byte(at + obj::config + cfg::uid, 0x00);
    put_byte(at + obj::config + cfg::state, 5);
    put_byte(at + obj::config + cfg::next_state, 1);
    put_byte(at + obj::config + cfg::unknown3, 0xC3);
    put(at + obj::config + cfg::duration, bits(2.0f));
    put(at + obj::config + cfg::model, 0x456u);
    put(at + obj::config + cfg::animation, 0u);
    put(at + obj::config + cfg::scale, bits(3.0f));
    put_byte(at + obj::state, 5);
    put_byte(at + obj::timer_source, 0);
    put_byte(at + obj::pad1e, 0x5A);
    put_byte(at + obj::pad1f, 0xA5);
    put(at + obj::model, 0x456u);
    put(at + obj::rotation, bits(80.0f));
    put(at + obj::timer, bits(0.5f));
    put(at + obj::anctrl, 0u);
    put(at + obj::substate, 3u);
}

// Each case starts from fresh synthetic RAM and the actual linked state initializer.
void fresh(uint32_t base = transition_base) {
    ram.assign(ram_bytes, 0);
    rdram_ptr = ram.data();
    events.clear(); masks.clear(); double_failure.clear();
    emit_mode = Emit::root; menu_pays = true; menu_open = false; role_open = false;
    menu_token = 0; menu_issued = 0; menu_saved_kind = 0; menu_saved_id = 0; role_returned = 0; emitted_at_end = 0;
    watched_self = obj_a; watched_buffers = global_buffers;
    for (int32_t& s : transition_section_backing) s = 0;
    transition_section_backing[666] = int32_t(base);

    const std::vector<uint8_t>& image = linked_image();
    require(!image.empty() && image_load + uint64_t(image.size()) <= ram_end, "linked image fits the synthetic RAM");
    require(ts + uint64_t(ts_bytes) <= image_load + uint64_t(image.size()), "transition state lies inside the linked image");
    for (size_t i = 0; i < image.size(); ++i) put_byte(image_load + uint32_t(i), image[i]);
    require(word(f_last_frame) == 0u, "linked initializer: last_frame 0");
    for (uint32_t v = 0; v < 5u; ++v) {
        require(vw(v, Field::generation) == 0u && vw(v, Field::fresh) == 1u && vw(v, Field::drawn) == 0u &&
            vw(v, Field::emitted) == 0u && vw(v, Field::emitted_generation) == 0u, "linked initializer: view {0,1,0,0,0}");
    }

    put(bk, TOOIE_BK_MAGIC); put(bk + 4u, TOOIE_BK_LAYOUT);
    put(f_frames, 9u); put(f_root_groups, 10u); put(f_groups, 20u);
    put(f_owner_kind, enclosing_kind); put(f_owner_id, enclosing_id);
    put(f_cam_magic, TOOIE_CAMERA_MAGIC); put(f_cam_layout, TOOIE_CAMERA_LAYOUT);
    put(f_cam_active, 1u); put(f_cam_latch, 0u);
    put(f_cam_main_base, camera_main_base); put(f_cam_main_begin, camera_main_base); put(f_cam_main_end, camera_main_end);
    put(f_cam_role, enclosing_role);
    put(redirect, 0u);

    clip_lo_value = base == transition_base ? 12.5f : 37.25f;
    clip_hi_value = base == transition_base ? 6000.0f : 9000.0f;
    put(base + clip_lo_offset, bits(clip_lo_value));
    put(base + clip_hi_offset, bits(clip_hi_value));
    put(global_buffers, gfx0); put(global_buffers + 4u, mtx0);
    default_object(obj_a, 2u);
    set_registry({obj_a});
}

using saved_gpr = decltype(&recomp_context::r16);
using saved_fpr = decltype(&recomp_context::f20);
const saved_gpr callee_gprs[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23, &recomp_context::r28,
    &recomp_context::r30};
const saved_fpr callee_fprs[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27, &recomp_context::f28,
    &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};

// One actual candidate call. o32 arguments go in a0..a2. Canaries cover the 4096-byte guard and the caller's homes.
uint32_t call(recomp_func_t* fn, uint32_t a0 = 0, uint32_t a1 = 0, uint32_t a2 = 0) {
    for (uint32_t a = stack - guard; a < stack + 32u; ++a) put_byte(a, 0xA5);
    recomp_context ctx{};
    uint32_t seed = 16u;
    for (saved_gpr r : callee_gprs) ctx.*r = guest(0x5A5A0000u + seed++);
    for (saved_fpr f : callee_fprs) (ctx.*f).u64 = 0x4142434400000000ull + seed++;
    ctx.r29 = guest(stack);
    ctx.r31 = guest(0x8071C2C4u);
    ctx.f_odd = &ctx.f0.u32h;
    ctx.mips3_float_mode = 0;
    ctx.r4 = guest(a0); ctx.r5 = guest(a1); ctx.r6 = guest(a2);
    const recomp_context before = ctx;
    double_failure.clear();
    fn(rdram_ptr, &ctx);
    require(double_failure.empty(), "double: " + double_failure);
    for (saved_gpr r : callee_gprs) require(ctx.*r == before.*r, "callee-saved GPR preserved");
    for (saved_fpr f : callee_fprs) require((ctx.*f).u64 == (before.*f).u64, "callee-saved FPR preserved");
    require(ctx.r29 == before.r29 && ctx.r31 == before.r31, "SP/RA preserved");
    bool below = true, above = true;
    for (uint32_t a = stack - guard; a < stack - frame_bound; ++a) below = below && byte(a) == 0xA5;
    for (uint32_t a = stack + 0x10u; a < stack + 32u; ++a) above = above && byte(a) == 0xA5;
    require(below, "write below the measured call-chain frames");
    require(above, "write above the argument homes");
    return uint32_t(ctx.r2);
}

void draw(uint32_t self, uint32_t buffers = global_buffers) {
    watched_self = self; watched_buffers = buffers;
    cursor_gfx = word(buffers); cursor_mtx = word(buffers + 4u);
    const std::vector<uint8_t> before = bytes_at(self, obj::bytes);
    const uint32_t count = word(self + obj::draw_count);
    call(candidate::gctransitionDll_entrypoint_0, self, buffers);
    require(word(self + obj::draw_count) == count + 1u, "draw_count advances once, modulo 2^32");
    const std::vector<uint8_t> after = bytes_at(self, obj::bytes);
    bool others = true;
    for (uint32_t i = 0; i < obj::bytes; ++i) {
        if (i < obj::draw_count || i >= obj::config) others = others && after[i] == before[i];
    }
    require(others, "the draw stores only draw_count into its object");
    require(word(f_cam_role) == enclosing_role, "enclosing camera role restored");
    require(word(f_owner_kind) == enclosing_kind && word(f_owner_id) == enclosing_id, "enclosing model owner restored");
    require(!role_open && !menu_open, "role and menu scopes closed");
}
void configure(uint32_t self, uint32_t state, uint32_t config) {
    watched_self = self;
    call(candidate::func_808000D8_gctransitionDll, self, state, config);
}
void submit() { call(candidate::tooie_transition_submit_current); }
void next_draw() { events.clear(); masks.clear(); }

std::vector<std::string> event_names() {
    std::vector<std::string> v;
    for (const Event& e : events) v.push_back(e.name);
    return v;
}
void require_events(const std::vector<std::string>& expected, const std::string& why) {
    if (event_names() == expected) return;
    std::string got;
    for (const std::string& n : event_names()) got += (got.empty() ? "" : ",") + n;
    throw std::runtime_error(why + " (got: " + got + ")");
}
size_t occurrences(const char* name) {
    size_t n = 0;
    for (const Event& e : events) n += e.name == name;
    return n;
}
const Event& nth(const char* name, size_t n) {
    for (const Event& e : events) if (e.name == name && n-- == 0) return e;
    throw std::runtime_error(std::string("missing event ") + name);
}
const Event& only(const char* name) {
    require(occurrences(name) == 1u, std::string(name) + " exactly once");
    return nth(name, 0);
}

// The authored draw's event order: camera, projection (role pair when owned), model clear, optional animation
// setup, DF830(0), the branch tail, E4208.
std::vector<std::string> draw_events(bool role, bool animation, std::initializer_list<const char*> tail) {
    std::vector<std::string> v{"E41CC", "EFA4C", "EFD24", "E3C8C", "E3BAC", "E3C30", "E3CE8"};
    if (role) v.push_back("role_begin");
    v.push_back("E44FC");
    if (role) v.push_back("role_end");
    v.push_back("EFD24");
    if (animation) { v.push_back("B304"); v.push_back("B4D4"); v.push_back("DF41C"); }
    v.push_back("DF830");
    for (const char* t : tail) v.push_back(t);
    v.push_back("E4208");
    return v;
}

void require_camera(float z, uint32_t buffers, uint32_t role) {
    const Event& pos = only("EFA4C");
    require(on_stack(pos.a0) && pos.a1 == bits(0.0f) && pos.a2 == bits(0.0f) && pos.a3 == bits(z),
        "EFA4C: stack vector in a0, payload words 0, 0, Z in a1..a3");
    const Event& clip = only("E3C8C");
    require(clip.a0 == bits(clip_lo_value) && clip.a1 == bits(clip_hi_value), "E3C8C: section-666 +0x10E4/+0x10E8 in f12/f14");
    const Event& eye = only("E3BAC");
    require(eye.a0 == pos.a0 && eye.a1 == 0u && eye.a2 == 0u && eye.a3 == bits(z), "E3BAC receives the EFA4C vector");
    const Event& rotation = nth("EFD24", 0);
    require(on_stack(rotation.a0) && only("E3C30").a0 == rotation.a0, "E3C30 receives the cleared view rotation");
    const Event& projection = only("E44FC");
    require(projection.a0 == buffers && projection.a1 == role, "E44FC: buffers and camera role at the call");
    require(on_stack(nth("EFD24", 1).a0), "model position is a stack vector");
    require(only("DF830").a0 == 0u, "DF830(0)");
}

void require_mask(const MaskDraw& m, float rot_z, float scale, bool paid) {
    require(m.rotation_ptr == nth("EFD24", 0).a0 && m.position_ptr == nth("EFD24", 1).a0,
        "DE448 receives the model position and the view rotation");
    require(m.position[0] == 0u && m.position[1] == 0u && m.position[2] == 0u, "DE448 position is zero");
    require(m.rotation[0] == 0u && m.rotation[1] == 0u && close_to(real(m.rotation[2]), rot_z), "DE448 rotation Z");
    require(close_to(real(m.scale), scale), "DE448 scale payload in a2");
    require(m.fourth == 0u, "DE448 fourth argument null");
    require(m.image == image_token && on_stack(m.sp), "DE448 fifth image argument at callee SP+0x10");
    require(m.role == enclosing_role, "projection role closed before DE448");
    if (paid) {
        require(m.owner_kind == TOOIE_BK_OWNER_MENU && m.owner_id == view2_id, "DE448 inside the view-2 menu owner");
    } else {
        require(m.owner_kind == enclosing_kind && m.owner_id == enclosing_id, "DE448 under the enclosing owner");
    }
}

void require_gfx(uint32_t at, uint32_t w0, uint32_t w1, const char* why) {
    require(word(at) == w0 && word(at + 4u) == w1, why);
}

void require_generations(std::initializer_list<uint32_t> expected, const std::string& why) {
    uint32_t v = 0;
    for (uint32_t g : expected) { require(vw(v, Field::generation) == g, why); ++v; }
}

void require_fade(uint32_t alpha, uint32_t color) {
    require_events(draw_events(false, false, {"B99CC"}), "fade order: no role, model, scale or menu scope");
    require_camera(300.0f, global_buffers, enclosing_role);
    const Event& fade = only("B99CC");
    require(fade.a0 == global_buffers && fade.a1 == alpha && fade.a2 == color, "B99CC(cursor address, alpha, resolved color address)");
    require(word(global_buffers) == cursor_gfx + 24u + 16u && word(global_buffers + 4u) == cursor_mtx + 128u,
        "both cursors survive the E44FC and B99CC stubs");
    require(vw(2u, Field::drawn) == 0u, "a fade consumes no owned draw");
}

// ---- Draw table ----
void case_linked_state_image() {
    fresh();
    submit();
    require(word(f_last_frame) == 9u, "submit-current observes BK frame 9");
    for (uint32_t v = 0; v < 5u; ++v) require(vw(v, Field::fresh) == 1u, "nothing emitted: every view stays fresh");
    require(events.empty(), "submit-current calls no original");
}

void case_draw_idle_wraps() {
    fresh();
    put_byte(obj_a + obj::state, 1);
    put(obj_a + obj::draw_count, 0x7FFFFFFFu);
    draw(obj_a);
    require(word(obj_a + obj::draw_count) == 0x80000000u, "draw_count wraps to 0x80000000");
    require(events.empty(), "state 1: no camera, model, fade or owner calls");
    require(word(global_buffers) == gfx0 && word(global_buffers + 4u) == mtx0, "cursors untouched");
    require(word(f_last_frame) == 9u, "the draw observed the construction frame");
}

void case_draw_hold_b45_animated() {
    fresh();
    put_byte(obj_a + obj::state, 2);
    put(obj_a + obj::anctrl, old_anim);
    draw(obj_a);
    require_events(draw_events(true, true, {"D674C", "menu_begin", "DE448", "menu_end"}), "state 2 animated order");
    require_camera(350.0f, global_buffers, role_for(2u, true));
    require(only("B304").a0 == old_anim && only("B4D4").a0 == old_anim && only("DF41C").a0 == pose_token,
        "animation setup transport");
    require(only("D674C").a0 == 0x456u, "D674C receives the object model");
    require(masks.size() == 1u && masks[0].scale == bits(1.0f) && masks[0].rotation[2] == 0u, "one DE448, scale 1, rotation 0");
    require_mask(masks[0], 0.0f, 1.0f, true);
    const uint32_t g = cursor_gfx + 24u;
    require(only("B304").a1 == g + 16u, "POINT and disabled dither precede the animation setup");
    require_gfx(g, set_filter, filter_point, "POINT filter");
    require_gfx(g + 8u, set_dither, dither_disable, "disabled dither");
    require_gfx(g + 16u, set_filter, filter_bilerp, "BILERP filter");
    require_gfx(g + 24u, set_dither, dither_magicsq, "restored dither");
    require(only("E4208").a0 == g + 32u && only("E4208").a1 == cursor_mtx + 128u, "BILERP and restored dither precede E4208");
    require(word(global_buffers) == g + 32u && word(global_buffers + 4u) == cursor_mtx + 128u, "both cursors survive");
}

void case_draw_hold_b46_plain() {
    fresh();
    put_byte(obj_a + obj::state, 7);
    draw(obj_a);
    require_events(draw_events(true, false, {"D674C", "menu_begin", "DE448", "menu_end"}), "state 7 order, no scale helper");
    require_camera(300.0f, global_buffers, role_for(2u, true));
    require(masks.size() == 1u && masks[0].scale == bits(1.0f) && masks[0].rotation[2] == 0u, "one DE448, scale 1, rotation 0");
    require_mask(masks[0], 0.0f, 1.0f, true);
    require(word(global_buffers) == cursor_gfx + 24u && word(cursor_gfx + 24u) == 0u, "no authored filter commands");
}

void case_draw_mask_in_animated() {
    fresh();
    put(obj_a + obj::anctrl, old_anim);
    draw(obj_a);
    require_events(draw_events(true, true, {"scale", "D674C", "menu_begin", "DE448", "menu_end"}), "state 5 animated order");
    require_camera(350.0f, global_buffers, role_for(2u, true));
    const Event& scale = only("scale");
    require(scale.a0 == obj_a && on_stack(scale.a1) && close_to(real(scale.a2), 0.85f), "scale helper: (self, &raw .85)");
    require_mask(masks.at(0), 57.5f, 1.7f, true);
    const uint32_t g = cursor_gfx + 24u;
    require_gfx(g, set_filter, filter_point, "POINT filter");
    require_gfx(g + 8u, set_dither, dither_disable, "disabled dither");
    require_gfx(g + 16u, set_filter, filter_bilerp, "common tail restores filtering");
    require(word(g + 24u) == 0u && word(global_buffers) == g + 24u, "common tail does not restore dither");
}

void case_draw_mask_out_plain() {
    fresh();
    put_byte(obj_a + obj::state, 6);
    draw(obj_a);
    require_events(draw_events(true, false, {"scale", "D674C", "menu_begin", "DE448", "menu_end"}), "state 6 order");
    require_camera(300.0f, global_buffers, role_for(2u, true));
    require(close_to(real(only("scale").a2), 2.35f), "raw scale 2.35");
    require_mask(masks.at(0), 57.5f, 4.7f, true);
}

void case_draw_mask_out_uid11() {
    fresh();
    put_byte(obj_a + obj::state, 6);
    put_byte(obj_a + obj::config + cfg::uid, 0x11);
    put(obj_a + obj::substate, 2u);
    draw(obj_a);
    require_events(draw_events(true, false, {"DE318"}), "substate 2: DE318 only");
    require(vw(2u, Field::drawn) == 0u, "DE318 path consumes no owned draw");
    next_draw();
    put(obj_a + obj::substate, 3u);
    draw(obj_a);
    require_events(draw_events(true, false, {"scale", "D674C", "menu_begin", "DE448", "menu_end"}), "substate 3 order");
    require(only("scale").a2 == bits(3.0f), "raw scale 3");
    require_mask(masks.at(0), 0.0f, 6.0f, true);
}

void case_draw_mask_out_uid_a() {
    fresh();
    put_byte(obj_a + obj::state, 6);
    put_byte(obj_a + obj::config + cfg::uid, 0x0A);
    draw(obj_a);
    require_events(draw_events(true, false, {"F1480", "scale", "D674C", "menu_begin", "DE448", "menu_end"}), "uid 0xA order");
    require(only("F1480").a0 == bits(0.25f), "F1480 receives .25f in f12");
    require(close_to(real(only("scale").a2), 1.6f), "raw scale 1.6 from the .5 f0 result");
    require_mask(masks.at(0), 0.0f, 3.2f, true);
}

void case_draw_fades() {
    struct Row { const char* name; uint8_t state; uint32_t alpha; uint32_t color_offset; };
    const Row rows[] = {{"state 3", 3, 191u, fade_color_offset}, {"state 4", 4, 64u, fade_color_offset},
                        {"state 9", 9, 64u, flash_color_offset}};
    std::string failed;
    for (const Row& row : rows) {
        try {
            fresh();
            put_byte(obj_a + obj::state, row.state);
            draw(obj_a);
            require_fade(row.alpha, transition_base + row.color_offset);
        } catch (const std::exception& e) {
            failed += std::string(" [") + row.name + ": " + e.what() + "]";
        }
    }
    require(failed.empty(), "rows failed:" + failed);
}

void case_draw_flash_in() {
    fresh();
    put_byte(obj_a + obj::state, 8);
    draw(obj_a);
    require_fade(255u, transition_base + flash_color_offset);
    next_draw();
    put(obj_a + obj::timer, bits(1.5f));
    draw(obj_a);
    require_fade(128u, transition_base + flash_color_offset);
}

void case_draw_relocated_section() {
    fresh(moved_base);
    put_byte(obj_a + obj::state, 3);
    draw(obj_a);
    require_fade(191u, moved_base + fade_color_offset);
}

// ---- Ownership refusal and submission ----
void case_admission_refusals() {
    struct Row { const char* name; void (*apply)(); uint32_t buffers; };
    const Row rows[] = {
        {"camera inactive", [] { put(f_cam_active, 0u); }, global_buffers},
        {"camera latched", [] { put(f_cam_latch, 1u); }, global_buffers},
        {"redirect inside MAIN", [] { put(redirect, camera_main_base + 0x40u); }, global_buffers},
        {"foreign buffers", [] { put(alt_buffers, gfx0); put(alt_buffers + 4u, mtx0); }, alt_buffers},
        {"A unlisted", [] { put(obj_b + obj::view, 1u); set_registry({obj_b}); }, global_buffers},
        {"duplicate A", [] { set_registry({obj_a, obj_a}); }, global_buffers},
        {"count 6", [] { put_byte(registry_count, 6); }, global_buffers},
    };
    std::string failed;
    for (const Row& row : rows) {
        try {
            fresh();
            row.apply();
            const std::vector<uint32_t> before = view_words();
            draw(obj_a, row.buffers);
            require_events(draw_events(false, false, {"scale", "D674C", "DE448"}), "one original DE448, no role or menu scope");
            require_camera(300.0f, row.buffers, enclosing_role);
            require_mask(masks.at(0), 57.5f, 1.7f, false);
            require(view_words() == before, "no continuity claim or emission");
        } catch (const std::exception& e) {
            failed += std::string(" [") + row.name + ": " + e.what() + "]";
        }
    }
    require(failed.empty(), "rows failed:" + failed);
}

void case_menu_refused() {
    fresh();
    menu_pays = false;
    draw(obj_a);
    require_events(draw_events(true, false, {"scale", "D674C", "menu_begin", "DE448"}), "refused token: no menu end");
    require_camera(300.0f, global_buffers, role_for(2u, true));
    require(only("menu_begin").a0 == view2_id && only("menu_begin").a1 == 3u, "menu begin was asked");
    require_mask(masks.at(0), 57.5f, 1.7f, false);
    require(vw(2u, Field::drawn) == 9u && vw(2u, Field::emitted) == 0u, "refused token still consumes frame 9");
    next_draw();
    draw(obj_a);
    require_events(draw_events(false, false, {"scale", "D674C", "DE448"}), "same-frame repeat: original DE448 only");
    require_mask(masks.at(0), 57.5f, 1.7f, false);
    submit();
    require(vw(2u, Field::fresh) == 1u && vw(2u, Field::emitted) == 0u, "submit-current leaves fresh without an emission");
}

void paid_draw(Emit mode, bool emits) {
    fresh();
    emit_mode = mode;
    draw(obj_a);
    require_events(draw_events(true, false, {"scale", "D674C", "menu_begin", "DE448", "menu_end"}), "paid mask order");
    require(only("role_begin").a0 == 2u && only("role_begin").a1 == 1u, "role begin(view 2, fresh)");
    require_camera(300.0f, global_buffers, role_for(2u, true));
    require(only("role_end").a0 == enclosing_role, "role end restores the returned enclosing role");
    const Event& begin = only("menu_begin");
    require(begin.a0 == view2_id && begin.a1 == 3u && begin.a2 == enclosing_role, "menu begin: 0x30060200, cut 3, after the pair");
    require(only("menu_end").a0 == menu_token, "menu end receives the paid token");
    require_mask(masks.at(0), 57.5f, 1.7f, true);
    require(emitted_at_end == 0u, "emission is not recorded before the paid menu end");
    require(vw(2u, Field::drawn) == 9u, "frame 9 consumed");
    require(vw(2u, Field::emitted) == (emits ? 9u : 0u) && vw(2u, Field::emitted_generation) == 0u,
        emits ? "emission recorded at frame 9, generation 0" : "no emission recorded");
    submit();
    require(vw(2u, Field::fresh) == (emits ? 0u : 1u), emits ? "submit-current clears fresh" : "submit-current leaves fresh");
}

void case_paid_root_continuity() {
    paid_draw(Emit::root, true);
    require(word(f_root_groups) == 11u && word(f_groups) == 20u, "DE448 emitted one root group");
    put(f_frames, 10u);
    next_draw();
    draw(obj_a);
    require(only("role_begin").a1 == 0u, "continuous view: role begin without fresh");
    require_camera(300.0f, global_buffers, role_for(2u, false));
    require(only("menu_begin").a0 == view2_id && only("menu_begin").a1 == 2u, "frame 10: same ID, cut 2");
    require(vw(2u, Field::drawn) == 10u && vw(2u, Field::emitted) == 10u, "frame 10 consumed and emitted");
}

void case_paid_groups_only() {
    paid_draw(Emit::groups, true);
    require(word(f_root_groups) == 10u && word(f_groups) == 21u, "DE448 emitted one graph group only");
}

void case_paid_no_emission() {
    paid_draw(Emit::none, false);
    require(word(f_root_groups) == 10u && word(f_groups) == 20u, "neither counter changed");
}

void case_paid_counter_after_end() {
    paid_draw(Emit::at_end, true);
    require(word(f_root_groups) == 10u && word(f_groups) == 21u, "only the menu end double changed a counter");
}

void case_config_invalidates_emission() {
    fresh();
    draw(obj_a);
    require(vw(2u, Field::emitted) == 9u, "baseline emission at frame 9");
    next_draw();
    configure(obj_a, 2u, 0u);
    require(events.empty(), "null config to state 2 without animation calls no original");
    require(vw(2u, Field::generation) == 1u && vw(2u, Field::fresh) == 1u, "config advanced view 2");
    require(vw(2u, Field::drawn) == 9u && vw(2u, Field::emitted) == 9u && vw(2u, Field::emitted_generation) == 0u,
        "config changes only generation and fresh: drawn 9, emitted 9, emitted generation 0 remain");
    next_draw();
    draw(obj_a);
    require(occurrences("role_begin") == 0u && occurrences("role_end") == 0u,
        "same-frame draw after config takes no camera role ownership");
    require(occurrences("menu_begin") == 0u && occurrences("menu_end") == 0u,
        "same-frame draw after config takes no menu ownership");
    only("DE448");
    require(masks.size() == 1u, "same-frame draw after config emits exactly one original DE448");
    require(only("E44FC").a0 == global_buffers && only("E44FC").a1 == enclosing_role,
        "E44FC: buffers and the enclosing camera role when not owned");
    require(only("DF830").a0 == 0u, "DF830(0)");
    require_mask(masks.at(0), 0.0f, 1.0f, false);
    require(vw(2u, Field::generation) == 1u && vw(2u, Field::fresh) == 1u,
        "same-frame unowned draw leaves the new generation fresh");
    require(vw(2u, Field::drawn) == 9u && vw(2u, Field::emitted) == 9u && vw(2u, Field::emitted_generation) == 0u,
        "same-frame unowned draw leaves drawn 9, emitted 9, emitted generation 0");
    submit();
    require(vw(2u, Field::fresh) == 1u, "the old generation's emission cannot clear fresh");
    require(vw(2u, Field::emitted) == 9u && vw(2u, Field::emitted_generation) == 0u,
        "submit-current without an owned draw commits nothing");
    put(f_frames, 10u);
    next_draw();
    draw(obj_a);
    require_events(draw_events(true, false, {"D674C", "menu_begin", "DE448", "menu_end"}), "state 2 hold after config");
    require(only("D674C").a0 == 0xB45u, "config forced model 0xB45");
    require(only("menu_begin").a1 == 3u, "next frame stays cut 3");
    require_mask(masks.at(0), 0.0f, 1.0f, true);
    submit();
    require(vw(2u, Field::fresh) == 0u && vw(2u, Field::emitted) == 10u && vw(2u, Field::emitted_generation) == 1u,
        "its own submit-current commits the new generation");
}

void case_relocated_object() {
    fresh();
    draw(obj_a);
    submit();
    require(vw(2u, Field::fresh) == 0u, "baseline continuity established");
    for (uint32_t i = 0; i < obj::bytes; ++i) put_byte(obj_b + i, byte(obj_a + i));
    set_registry({obj_b});
    put(f_frames, 10u);
    next_draw();
    draw(obj_b);
    require(only("role_begin").a0 == 2u && only("role_begin").a1 == 0u, "relocated object keeps view 2 continuity");
    require(only("menu_begin").a0 == view2_id && only("menu_begin").a1 == 2u, "view-2 ID and continuous cut");
    next_draw();
    const std::vector<uint32_t> views = view_words();
    call(candidate::func_800C9214, obj_a);
    require(events.empty(), "freeing the unlisted old A frees nothing");
    require(byte(registry_count) == 1u && word(registry) == obj_b && view_words() == views, "registry and continuity untouched");
}

// ---- Config, free and reset ----
void seed_for_config(uint32_t at) {
    put(at + obj::draw_count, 77u);
    put_byte(at + obj::state, 3);
    put_byte(at + obj::timer_source, 0x3C);
    put(at + obj::model, 0x111u);
    put(at + obj::timer, bits(0.75f));
    put(at + obj::anctrl, 0u);
    put(at + obj::substate, 9u);
    for (uint32_t i = 0; i < cfg::bytes; ++i) put_byte(at + obj::config + i, uint8_t(0x60u + i));
}
void put_config(uint32_t at, uint8_t uid, uint8_t state, float duration, uint32_t model, uint32_t animation, float scale) {
    put_byte(at + cfg::uid, uid);
    put_byte(at + cfg::state, state);
    put_byte(at + cfg::next_state, 1);
    put_byte(at + cfg::unknown3, 0xD7);
    put(at + cfg::duration, bits(duration));
    put(at + cfg::model, model);
    put(at + cfg::animation, animation);
    put(at + cfg::scale, bits(scale));
}
void require_config_stores(uint32_t self, uint8_t state, uint32_t model, uint32_t anctrl) {
    require(word(self + obj::draw_count) == 0u && word(self + obj::timer) == 0u && word(self + obj::substate) == 0u &&
        byte(self + obj::state) == state, "count, timer and substate cleared; state stored");
    require(word(self + obj::model) == model, "object model");
    require(word(self + obj::anctrl) == anctrl, "object animation pointer");
    require(byte(self + obj::timer_source) == 0x3C && byte(self + obj::pad1e) == 0x5A && byte(self + obj::pad1f) == 0xA5 &&
        word(self + obj::rotation) == bits(80.0f), "unknown object bytes survive");
}
void require_music(uint32_t track, float level) {
    require(only("FC6B0").a0 == track, "FC6B0(track)");
    const Event& music = only("FCB54");
    require(music.a0 == track && music.a1 == 0u && music.a2 == 1000u && music.a3 == bits(level),
        "FCB54(track, 0, 1000, level) with the float word in a3");
    require(only("FCA90").a0 == track && only("FC8EC").a0 == track, "FCA90/FC8EC single track word");
}
void require_creation(uint32_t duration_bits) {
    const Event& old = only("ADBC");
    require(old.a0 == old_anim && old.a1 == old_anim && old.gen[2] == 1u, "invalidate, then free the still-present old animation");
    const Event& copy = only("memcpy");
    require(copy.a0 == obj_a + obj::config && copy.a1 == config_addr && copy.a2 == cfg::bytes, "copy20 into the embedded config");
    require(only("AD80").a0 == 0u, "alloc(0)");
    require(only("anctrl_reset").a0 == new_anim && only("anctrl_reset").a1 == new_anim, "reset(new) after self.anctrl = new");
    require(only("anctrl_setIndex").a0 == new_anim && only("anctrl_setIndex").a1 == 0x345u, "index(0x345)");
    require(only("anctrl_setDuration").a0 == new_anim && only("anctrl_setDuration").a1 == duration_bits, "duration payload in a1");
    require(only("anctrl_setPlaybackType").a0 == new_anim && only("anctrl_setPlaybackType").a1 == 1u, "playback(1)");
    require(only("anctrl_start").a0 == new_anim, "start(new)");
}

void case_config_mask_in() {
    fresh();
    seed_for_config(obj_a);
    put(obj_a + obj::anctrl, old_anim);
    put_config(config_addr, 0x00, 5, 1.5f, 0x456u, 0x345u, 2.5f);
    configure(obj_a, 5u, config_addr);
    require_events({"ADBC", "memcpy", "AD80", "anctrl_reset", "anctrl_setIndex", "anctrl_setDuration", "anctrl_setPlaybackType",
                    "osViBlack", "B10C", "anctrl_start", "FC6B0", "FCB54", "FCA90", "FC8EC"}, "state 5 config order");
    require_creation(bits(1.5f));
    require(only("osViBlack").a0 == 1u, "osViBlack(1)");
    require(only("B10C").a0 == new_anim && only("B10C").a1 == bits(0.25f), "B10C(.25f) payload in a1");
    require_music(0x1Du, 0.4f);
    require(bytes_at(obj_a + obj::config, cfg::bytes) == bytes_at(config_addr, cfg::bytes), "the complete 20-byte config");
    require_config_stores(obj_a, 5, 0x456u, new_anim);
    require(word(obj_a + obj::view) == 2u, "view kept");
    require_generations({0u, 0u, 1u, 0u, 0u}, "config invalidates only view 2");
}

void case_config_mask_out_uid_a() {
    fresh();
    seed_for_config(obj_a);
    put(obj_a + obj::anctrl, old_anim);
    put_config(config_addr, 0x0A, 6, 1.5f, 0x456u, 0x345u, 2.5f);
    configure(obj_a, 6u, config_addr);
    require_events({"ADBC", "memcpy", "AD80", "anctrl_reset", "anctrl_setIndex", "anctrl_setDuration", "anctrl_setPlaybackType",
                    "B188", "90684", "EA334", "anctrl_start", "audiolist"}, "state 6 uid 0xA config order");
    require_creation(bits(1.5f));
    require(only("B188").a0 == new_anim && only("B188").a1 == 0u, "B188(new, 0)");
    require(only("90684").a0 == 1u && only("EA334").a0 == 0u && only("audiolist").a0 == 1u, "90684(1), EA334(0), audiolist(1)");
    require_config_stores(obj_a, 6, 0x456u, new_anim);
}

void case_config_mask_out_music() {
    fresh();
    seed_for_config(obj_a);
    put_config(config_addr, 0x03, 6, 1.5f, 0x456u, 0u, 2.5f);
    configure(obj_a, 6u, config_addr);
    require_events({"memcpy", "FC6B0", "FCB54", "FCA90", "FC8EC"}, "state 6 music: copy20, then track 0x1E");
    require_music(0x1Eu, 0.2f);
    require_config_stores(obj_a, 6, 0x456u, 0u);
}

void case_config_hold_null() {
    struct Row { uint8_t state; uint32_t model; };
    for (const Row row : {Row{2, 0xB45u}, Row{7, 0xB46u}}) {
        fresh();
        seed_for_config(obj_a);
        const std::vector<uint8_t> before = bytes_at(obj_a + obj::config, cfg::bytes);
        configure(obj_a, row.state, 0u);
        require(events.empty(), "null config: no animation or audio");
        const std::vector<uint8_t> after = bytes_at(obj_a + obj::config, cfg::bytes);
        require(after[0] == 0u && std::vector<uint8_t>(after.begin() + 1, after.end()) == std::vector<uint8_t>(before.begin() + 1, before.end()),
            "only the embedded UID is cleared");
        require_config_stores(obj_a, row.state, row.model, 0u);
        require_generations({0u, 0u, 1u, 0u, 0u}, "view 2 invalidated");
    }
}

void case_config_idle_listed() {
    fresh();
    seed_for_config(obj_a);
    put_byte(obj_a + obj::state, 5);
    put(obj_a + obj::substate, 4u);
    configure(obj_a, 1u, 0u);
    require_events({"heap_free"}, "listed: actual C9214 frees A");
    require(only("heap_free").a0 == obj_a && only("heap_free").gen[2] == 2u, "config, then free, invalidated view 2 before heap-free");
    bool poisoned = true;
    for (uint32_t i = 0; i < obj::bytes; ++i) poisoned = poisoned && byte(obj_a + i) == 0xDD;
    require(poisoned, "no store into A after its free");
    require(byte(registry_count) == 0u && word(registry) == obj_a, "count 1 -> 0, abandoned slot kept");
    require_generations({0u, 0u, 2u, 0u, 0u}, "view 2 invalidated twice");
}

void case_config_idle_unlisted() {
    fresh();
    seed_for_config(obj_a);
    put_byte(obj_a + obj::state, 5);
    put(obj_a + obj::substate, 4u);
    put(obj_b + obj::view, 1u);
    set_registry({obj_b});
    configure(obj_a, 1u, 0u);
    require(events.empty(), "unlisted: no heap free");
    require(byte(obj_a + obj::state) == 5u && word(obj_a + obj::substate) == 4u, "old state and substate retained");
    require(word(obj_a + obj::draw_count) == 0u && byte(obj_a + obj::config + cfg::uid) == 0u, "config's own stores occurred");
    require(byte(registry_count) == 1u && word(registry) == obj_b, "registry untouched");
    require_generations({0u, 0u, 1u, 0u, 0u}, "only config's invalidation");
}

void case_config_idle_from_zero() {
    fresh();
    seed_for_config(obj_a);
    put_byte(obj_a + obj::state, 0);
    configure(obj_a, 1u, 0u);
    require(events.empty(), "old state 0: no free");
    require(byte(obj_a + obj::state) == 1u && word(obj_a + obj::substate) == 0u, "final state 1 / substate 0 stores");
    require(byte(registry_count) == 1u && word(registry) == obj_a, "registry untouched");
}

void case_free_first_of_three() {
    fresh();
    default_object(obj_b, 1u);
    default_object(obj_c, 4u);
    set_registry({obj_a, obj_b, obj_c});
    const std::vector<uint8_t> b = bytes_at(obj_b, obj::bytes), c = bytes_at(obj_c, obj::bytes);
    call(candidate::func_800C9214, obj_a);
    require_events({"heap_free"}, "heap-free(A) once");
    const Event& f = only("heap_free");
    require(f.a0 == obj_a && f.gen[2] == 1u && f.gen[1] == 0u && f.gen[4] == 0u, "only view 2 invalidated before heap-free");
    require(byte(registry_count) == 2u && word(registry) == obj_c && word(registry + 4u) == obj_b && word(registry + 8u) == obj_c,
        "count 3 -> 2, C moved to slot 0, abandoned slot 2 not cleared");
    require(bytes_at(obj_b, obj::bytes) == b && bytes_at(obj_c, obj::bytes) == c, "B and C untouched");
    require_generations({0u, 0u, 1u, 0u, 0u}, "no other view invalidated");
}

void case_free_unlisted() {
    fresh();
    default_object(obj_b, 1u);
    default_object(obj_c, 4u);
    default_object(obj_d, 3u);
    set_registry({obj_a, obj_b, obj_c});
    const std::vector<uint32_t> views = view_words();
    call(candidate::func_800C9214, obj_d);
    require(events.empty(), "unlisted: no heap free");
    require(byte(registry_count) == 3u && word(registry) == obj_a && word(registry + 4u) == obj_b && word(registry + 8u) == obj_c,
        "count and list untouched");
    require(view_words() == views, "generations untouched");
}

void case_registry_reset() {
    fresh();
    default_object(obj_b, 1u);
    default_object(obj_c, 4u);
    set_registry({obj_a, obj_b, obj_c});
    put(view_field(0u, Field::generation), 5u);
    put(view_field(0u, Field::fresh), 0u);
    put(view_field(3u, Field::fresh), 0u);
    const std::vector<uint8_t> a = bytes_at(obj_a, obj::bytes), b = bytes_at(obj_b, obj::bytes), c = bytes_at(obj_c, obj::bytes);
    call(candidate::func_800C929C);
    require(events.empty(), "reset: no heap free");
    require_generations({6u, 1u, 1u, 1u, 1u}, "all five generations advance");
    for (uint32_t v = 0; v < 5u; ++v) require(vw(v, Field::fresh) == 1u, "all views fresh");
    require(byte(registry_count) == 0u && word(registry) == obj_a && word(registry + 4u) == obj_b && word(registry + 8u) == obj_c,
        "only the count byte is cleared");
    require(bytes_at(obj_a, obj::bytes) == a && bytes_at(obj_b, obj::bytes) == b && bytes_at(obj_c, obj::bytes) == c,
        "objects untouched");
}

void case_config_alias() {
    fresh();
    seed_for_config(obj_a);
    put_config(obj_a + obj::config, 0x00, 3, 1.0f, 0x789u, 0u, 2.0f);
    const std::vector<uint8_t> embedded = bytes_at(obj_a + obj::config, cfg::bytes);
    configure(obj_a, 3u, obj_a + obj::config);
    require_events({"memcpy"}, "alias: copy20 only");
    const Event& copy = only("memcpy");
    require(copy.a0 == obj_a + obj::config && copy.a1 == obj_a + obj::config && copy.a2 == cfg::bytes, "self+8 copy path");
    require(bytes_at(obj_a + obj::config, cfg::bytes) == embedded, "embedded config survives its alias copy");
    require_config_stores(obj_a, 3, 0x789u, 0u);
}

void case_config_model_zero() {
    fresh();
    seed_for_config(obj_a);
    put(obj_a + obj::model, 0x222u);
    put_config(config_addr, 0x00, 3, 1.0f, 0u, 0u, 2.0f);
    configure(obj_a, 3u, config_addr);
    require_events({"memcpy"}, "model 0, no animation: copy20 only");
    require_config_stores(obj_a, 3, 0x222u, 0u);
}

void case_config_view_outside() {
    fresh();
    seed_for_config(obj_a);
    put(obj_a + obj::view, 7u);
    configure(obj_a, 3u, 0u);
    require(events.empty(), "null config, state 3: no originals");
    require_generations({1u, 1u, 1u, 1u, 1u}, "a view outside 0..4 invalidates every view");
    require(byte(obj_a + obj::config + cfg::uid) == 0u, "UID cleared");
    require_config_stores(obj_a, 3, 0x111u, 0u);
}
}

// ---- Recording doubles ----
namespace {
void same_ram(uint8_t* rdram) { check(rdram == rdram_ptr, "double received the fixture RAM"); }
uint32_t arg(const recomp_context* c, unsigned i) {
    const gpr r[4] = {c->r4, c->r5, c->r6, c->r7};
    return uint32_t(r[i]);
}
void clobber(recomp_context* c) {
    gpr* scratch[] = {&c->r1, &c->r2, &c->r3, &c->r4, &c->r5, &c->r6, &c->r7, &c->r8, &c->r9, &c->r10,
                      &c->r11, &c->r12, &c->r13, &c->r14, &c->r15, &c->r24, &c->r25};
    uint32_t n = 0;
    for (gpr* r : scratch) *r = guest(0xC1A0B000u + n++);
    decltype(&c->f0) floats[] = {&c->f0, &c->f1, &c->f2, &c->f3, &c->f4, &c->f5, &c->f6, &c->f7, &c->f8, &c->f9,
                                 &c->f10, &c->f11, &c->f12, &c->f13, &c->f14, &c->f15, &c->f16, &c->f17, &c->f18, &c->f19};
    for (auto* f : floats) f->u64 = 0x7FF4C1A000000000ull + n++;
    c->hi = guest(0xC1A0B0FEu);
    c->lo = guest(0xC1A0B0FFu);
}
void record(uint8_t* rdram, recomp_context* c, const char* name) {
    same_ram(rdram);
    note(name, arg(c, 0), arg(c, 1), arg(c, 2), arg(c, 3));
    clobber(c);
}
void give(recomp_context* c, uint32_t v) { c->r2 = guest(v); }
}

extern "C" void func_800E41CC(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "E41CC"); }
extern "C" void func_800EFA4C(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t out = arg(ctx, 0), x = arg(ctx, 1), y = arg(ctx, 2), z = arg(ctx, 3);
    record(rdram, ctx, "EFA4C");
    put(out, x); put(out + 4u, y); put(out + 8u, z);
}
extern "C" void func_800EFD24(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t out = arg(ctx, 0);
    record(rdram, ctx, "EFD24");
    put(out, 0u); put(out + 4u, 0u); put(out + 8u, 0u);
}
extern "C" void func_800E3C8C(uint8_t* rdram, recomp_context* ctx) {
    same_ram(rdram);
    note("E3C8C", ctx->f12.u32l, ctx->f14.u32l);
    clobber(ctx);
}
extern "C" void func_800E3BAC(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t v = arg(ctx, 0);
    same_ram(rdram);
    note("E3BAC", v, word(v), word(v + 4u), word(v + 8u));
    clobber(ctx);
}
extern "C" void func_800E3C30(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t v = arg(ctx, 0);
    same_ram(rdram);
    note("E3C30", v, word(v), word(v + 4u), word(v + 8u));
    clobber(ctx);
}
extern "C" void func_800E3CE8(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "E3CE8"); }
extern "C" void func_800E44FC(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t buffers = arg(ctx, 0);
    same_ram(rdram);
    note("E44FC", buffers, word(f_cam_role));
    clobber(ctx);
    put(buffers, word(buffers) + 24u);
    put(buffers + 4u, word(buffers + 4u) + 128u);
}
extern "C" void func_8008B304(uint8_t* rdram, recomp_context* ctx) {
    same_ram(rdram);
    note("B304", arg(ctx, 0), word(watched_buffers));
    clobber(ctx);
}
extern "C" void func_8008B4D4(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "B4D4"); give(ctx, pose_token); }
extern "C" void func_800DF41C(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "DF41C"); }
extern "C" void func_800DF830(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "DF830"); }
extern "C" void func_800D674C(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "D674C"); give(ctx, image_token); }
extern "C" void func_80800098_gctransitionDll(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t self = arg(ctx, 0), scale = arg(ctx, 1);
    same_ram(rdram);
    const uint32_t raw = word(scale);
    note("scale", self, scale, raw);
    clobber(ctx);
    put(scale, bits(real(raw) * 2.0f));
}
extern "C" void func_800F1480(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t x = ctx->f12.u32l;
    same_ram(rdram);
    note("F1480", x);
    clobber(ctx);
    ctx->f0.u32l = bits(0.5f);
}
extern "C" void func_800DE318(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "DE318"); }
extern "C" void func_800DE448(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t position = arg(ctx, 0), rotation = arg(ctx, 1), scale = arg(ctx, 2), fourth = arg(ctx, 3);
    const uint32_t sp = uint32_t(ctx->r29);
    same_ram(rdram);
    note("DE448", position, rotation, scale, fourth);
    MaskDraw m{};
    m.position_ptr = position;
    m.rotation_ptr = rotation;
    for (uint32_t i = 0; i < 3u; ++i) { m.position[i] = word(position + 4u * i); m.rotation[i] = word(rotation + 4u * i); }
    m.scale = scale;
    m.fourth = fourth;
    m.image = word(sp + 0x10u);
    m.sp = sp;
    m.role = word(f_cam_role);
    m.owner_kind = word(f_owner_kind);
    m.owner_id = word(f_owner_id);
    masks.push_back(m);
    clobber(ctx);
    if (emit_mode == Emit::root) put(f_root_groups, word(f_root_groups) + 1u);
    if (emit_mode == Emit::groups) put(f_groups, word(f_groups) + 1u);
}
extern "C" void func_800B99CC(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t gdl = arg(ctx, 0);
    record(rdram, ctx, "B99CC");
    put(gdl, word(gdl) + 16u);
}
extern "C" void func_800E4208(uint8_t* rdram, recomp_context* ctx) {
    same_ram(rdram);
    note("E4208", word(watched_buffers), word(watched_buffers + 4u));
    clobber(ctx);
}
extern "C" void func_8008ADBC(uint8_t* rdram, recomp_context* ctx) {
    same_ram(rdram);
    note("ADBC", arg(ctx, 0), word(watched_self + obj::anctrl));
    clobber(ctx);
}
extern "C" void aligned4_memcpy(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t dst = arg(ctx, 0), src = arg(ctx, 1), len = arg(ctx, 2);
    record(rdram, ctx, "memcpy");
    check(len == cfg::bytes, "aligned4_memcpy copies exactly the 20-byte config");
    check(word(watched_self + obj::anctrl) == 0u && word(watched_self + obj::draw_count) == 0u &&
        word(watched_self + obj::timer) == 0u, "pointer, count and timer cleared before the copy");
    uint8_t copy[cfg::bytes];
    for (uint32_t i = 0; i < cfg::bytes; ++i) copy[i] = byte(src + i);
    for (uint32_t i = 0; i < cfg::bytes; ++i) put_byte(dst + i, copy[i]);
}
extern "C" void func_8008AD80(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "AD80"); give(ctx, new_anim); }
extern "C" void anctrl_reset(uint8_t* rdram, recomp_context* ctx) {
    same_ram(rdram);
    note("anctrl_reset", arg(ctx, 0), word(watched_self + obj::anctrl));
    clobber(ctx);
}
extern "C" void anctrl_setIndex(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "anctrl_setIndex"); }
extern "C" void anctrl_setDuration(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "anctrl_setDuration"); }
extern "C" void anctrl_setPlaybackType(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "anctrl_setPlaybackType"); }
extern "C" void func_8008B188(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "B188"); }
extern "C" void func_8008B10C(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "B10C"); }
extern "C" void anctrl_start(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "anctrl_start"); }
extern "C" void osViBlack(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "osViBlack"); }
extern "C" void osViBlack_recomp(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "osViBlack"); }
extern "C" void func_80090684(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "90684"); }
extern "C" void func_800EA334(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "EA334"); }
extern "C" void func_800FC6B0(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "FC6B0"); }
extern "C" void func_800FCB54(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "FCB54"); give(ctx, 0u); }
extern "C" void func_800FCA90(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "FCA90"); }
extern "C" void func_800FC8EC(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "FC8EC"); }
extern "C" void _gcaudiolist_entrypoint_0(uint8_t* rdram, recomp_context* ctx) { record(rdram, ctx, "audiolist"); give(ctx, 0u); }
extern "C" void heap_free(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t object = arg(ctx, 0);
    record(rdram, ctx, "heap_free");
    for (uint32_t i = 0; i < obj::bytes; ++i) put_byte(object + i, 0xDD);
}
extern "C" void tooie_bk_transition_role_begin(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t view = arg(ctx, 0), cut = arg(ctx, 1);
    record(rdram, ctx, "role_begin");
    check(!role_open, "projection roles do not nest");
    role_returned = word(f_cam_role);
    role_open = true;
    put(f_cam_role, role_for(view, cut != 0u));
    give(ctx, role_returned);
}
extern "C" void tooie_bk_transition_role_end(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t previous = arg(ctx, 0);
    record(rdram, ctx, "role_end");
    check(role_open && previous == role_returned, "role end receives exactly the role begin returned");
    role_open = false;
    put(f_cam_role, previous);
}
extern "C" void tooie_bk_menu_model_begin(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t id = arg(ctx, 0), cut = arg(ctx, 1);
    same_ram(rdram);
    note("menu_begin", id, cut, word(f_cam_role), word(f_owner_kind));
    clobber(ctx);
    check(!menu_open, "menu scopes do not nest");
    uint32_t token = 0;
    if (menu_pays) {
        token = 0x7E000001u + menu_issued++;
        menu_token = token;
        menu_open = true;
        menu_saved_kind = word(f_owner_kind);
        menu_saved_id = word(f_owner_id);
        put(f_owner_kind, TOOIE_BK_OWNER_MENU);
        put(f_owner_id, id);
    }
    give(ctx, token);
}
extern "C" void tooie_bk_menu_model_end(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t token = arg(ctx, 0);
    record(rdram, ctx, "menu_end");
    check(menu_open && token == menu_token, "menu end receives the exact paid token");
    const uint32_t view = word(watched_self + obj::view);
    emitted_at_end = view < 5u ? vw(view, Field::emitted) : 0xFFFFFFFFu;
    put(f_owner_kind, menu_saved_kind);
    put(f_owner_id, menu_saved_id);
    menu_open = false;
    if (emit_mode == Emit::at_end) put(f_groups, word(f_groups) + 1u);
}

int main() {
    struct Case { const char* name; void (*run)(); };
    const Case cases[] = {
        {"linked transition state image", case_linked_state_image},
        {"draw state 1 wraps draw_count only", case_draw_idle_wraps},
        {"draw state 2 animated hold", case_draw_hold_b45_animated},
        {"draw state 7 plain hold", case_draw_hold_b46_plain},
        {"draw state 5 animated mask in", case_draw_mask_in_animated},
        {"draw state 6 plain mask out", case_draw_mask_out_plain},
        {"draw state 6 uid 0x11 substate 2 then 3", case_draw_mask_out_uid11},
        {"draw state 6 uid 0xA eased", case_draw_mask_out_uid_a},
        {"draw fades 3/4/9", case_draw_fades},
        {"draw flash in, both branches", case_draw_flash_in},
        {"draw with section 666 at 0x80300000", case_draw_relocated_section},
        {"admission refusals", case_admission_refusals},
        {"refused menu token", case_menu_refused},
        {"paid root emission continuity", case_paid_root_continuity},
        {"paid groups-only emission", case_paid_groups_only},
        {"paid draw without emission", case_paid_no_emission},
        {"emission read after menu end", case_paid_counter_after_end},
        {"config invalidates a pending emission", case_config_invalidates_emission},
        {"relocated object keeps view continuity", case_relocated_object},
        {"config state 5 full", case_config_mask_in},
        {"config state 6 uid 0xA", case_config_mask_out_uid_a},
        {"config state 6 music", case_config_mask_out_music},
        {"config states 2/7 null", case_config_hold_null},
        {"config state 1 listed free", case_config_idle_listed},
        {"config state 1 unlisted", case_config_idle_unlisted},
        {"config state 1 from state 0", case_config_idle_from_zero},
        {"free first of three", case_free_first_of_three},
        {"free unlisted", case_free_unlisted},
        {"registry reset", case_registry_reset},
        {"config alias self+8", case_config_alias},
        {"config model 0 retains model", case_config_model_zero},
        {"config view outside 0..4", case_config_view_outside},
    };
    unsigned failed = 0;
    for (const Case& c : cases) {
        try {
            c.run();
            std::cout << "ok   " << c.name << std::endl;
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "FAIL " << c.name << ": " << e.what() << std::endl;
        }
    }
    if (failed) {
        std::cerr << "baseline_transition_operation: " << failed << " named case(s) failed" << std::endl;
        return 1;
    }
    std::cout << "baseline_transition_operation: ok (actual translated transition operations against recording doubles; synthetic RAM only)" << std::endl;
    return 0;
}
