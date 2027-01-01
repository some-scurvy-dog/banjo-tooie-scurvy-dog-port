// Exercise the selected guest control flow with synchronous game-service
// doubles. u32 is widened only here so the mock can hold host addresses.
// The real guest build asserts o32 layouts. This test does not run physics.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include "../include/camera_sample.h"
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using s16 = std::int16_t;
using s32 = std::int32_t;
using u32 = std::uintptr_t;
using f32 = float;
constexpr int R_TRIG = 0x10, L_CBUTTONS = 2, R_CBUTTONS = 1, U_CBUTTONS = 8, D_CBUTTONS = 4;
constexpr int Z_TRIG = 0x2000;
struct CameraWrapperPrefix { u32 mode2_child; int owner; int mode = 2; };
struct CameraSampleChild {
    CameraWrapperPrefix* wrapper;
    int owner, mode;
    unsigned enabled, first, skip;
    float* distance;
    float* angular;
};
struct CameraModeRow { int gate; u32 update; };
CameraModeRow D_801247A0[27]{};
void _ncbapivot_entrypoint_3(void*) {}
void _ncbaswim_entrypoint_3(void*) {}
void _ncbaclimb_entrypoint_3(void*) {}
void _ncbafly_entrypoint_3(void*) {}
CameraWrapperPrefix* func_800A4C88(void*);
#define CAM_PATCH
#include "../patches/camera/ordinary_stick.inc"
#undef CAM_PATCH

OrbitPlayer* D_80135490[8]{};
u8 D_801354B0[8]{}, D_80079D6C[4]{1};
OrbitPad D_80079AF8[4]{};
static OrbitRows rows{};
static OrbitPlayer self{};
static int sensitivity = 3;
int tooie_camera_sensitivity() { return sensitivity; }
OrbitPlayer* func_800F53D0(s32 slot) { return D_80135490[slot]; }
s32 func_80092BC4(OrbitPlayer*) { return 0; }
f32 func_80092BD0(OrbitPlayer*) { return 270; }
f32 func_800F5F24(u32) { return 125; }
// The camera keeps separate row values, live bounds and requested bounds.
static float distances[7];
static CameraWrapperPrefix wrapper{};
static OrbitAngles angles{};
static CameraSampleChild child{&wrapper, 0, 19, 1, 0, 0, distances, (float*)&angles};
static int enabled = 1, port, demo, left, right, recenter, mode_ok = 1;
static int state_allowed = 1, state_queries;
static u32 controlled_slot;
static int command, zoom_calls, publish_calls, restore_calls, yaw_calls, seeds, stops, timer, terrain;
static int disabled_input = -1;
static float x, y, angle, pitch, dt = 1.0f / 30.0f;
CameraWrapperPrefix* func_800A4C88(void*) { return &wrapper; }
CameraSampleChild* func_800A4CA8(OrbitPlayer*) { return &child; }
u32 func_800F54E4() { return controlled_slot; }
int tooie_orbit_state_allows_stick(void* player) {
    ++state_queries;
    return player == &self && state_allowed;
}
int func_800A9CAC() { return demo; }
int bakey_getControllerIndex(OrbitPlayer*) { return port; }
int func_800F3ED0(OrbitPlayer*) { return terrain; }
float _batimer_get(OrbitPlayer*, int i) { return i == 7 ? float(timer) : 0; }
float func_800D8FF8() { return dt; }
int func_800A4D40(OrbitPlayer*) { return mode_ok; }
int func_8009CC68(OrbitPlayer*) { return 0; }
int func_800F65D0(int) { return 1; }
int bainput_func_80097B4C(OrbitPlayer*) { return recenter; }
int bainput_should_rotate_camera_left(OrbitPlayer*) { return left; }
int bainput_should_rotate_camera_right(OrbitPlayer*) { return right; }
int bainput_isEnabled(OrbitPlayer*, int action) { return disabled_input != action; }
int func_80110EFC(CameraSampleChild*, int op) { command = op; return 100 + op; }
float func_800136E4(float v) { return std::fmod(v + 360.0f, 360.0f); }
float func_800F1DCC(float a, float b) { return std::remainder(a - b, 360.0f); }
int func_801111D0(CameraSampleChild*, float delta) {
    ++yaw_calls; ++seeds; angle = delta;
    angles.kind = 1; angles.priority = 2;
    angles.desired = func_800136E4(angles.current + delta);
    return 1;
}
void func_80112D90(CameraSampleChild*, float next, float rate, int kind, int priority) {
    if (rate == 45 && kind == 1 && priority == 2) {
        ++yaw_calls;
        angles.kind = kind;
        angles.priority = priority;
        angles.desired = next;
    }
}
void func_80112E50(CameraSampleChild*, float offset, int priority) {
    if (priority == angles.priority && offset == 0) {
        ++stops;
        angles.desired = angles.current;
    }
}
void func_80110CC0(CameraSampleChild*, float a, float b, float c, float range) {
    ++zoom_calls;
    distances[0] = a; distances[1] = b; distances[2] = c; pitch = range;
    distances[5] = std::hypot(a, c);
    distances[6] = std::hypot(b, c);
}
void func_80115564(CameraSampleChild* camera) {
    ++publish_calls;
    camera->distance[3] = camera->distance[5];
    camera->distance[4] = camera->distance[6];
}
void func_800A3BA8(OrbitPlayer*, int snap) {
    restore_calls += snap ? 100 : 1;
    orbit_target(&rows, float(rows.selected), distances);
}
int tooie_camera_stick(float* horizontal, float* vertical) {
    *horizontal = x; *vertical = y;
    return enabled;
}
static int update(bool calls_camera = true) {
    command = -1;
    // Simulate completion of the previous zero-offset command.
    if (angles.desired == angles.current) angles.kind = 0;
    yaw_calls = zoom_calls = publish_calls = restore_calls = 0;
    tooie_orbit_begin(&self);
    int result = calls_camera ? func_800A4878(&self) : 0;
    tooie_orbit_end(&self);
    return result;
}
#define CHECK(expr) do { if (!(expr)) { std::printf("Camera stick failure at %d: %s\n", __LINE__, #expr); return 1; } } while (0)
static bool neutral_update() {
    float saved_x = x, saved_y = y;
    x = y = 0;
    int ret = update();
    x = saved_x; y = saved_y;
    return ret == 0 && !yaw_calls && !zoom_calls;
}
int main() {
    D_80135490[0] = &self;
    self.controls = &rows;
    wrapper.mode2_child = (u32)&child;
    D_801247A0[19] = {1, (u32)_ncbapivot_entrypoint_3};
    rows.selected = 2;
    rows.horizontal = 2;
    rows.vertical = 0.5f;
    rows.pitch_range = -8;
    for (int i = 0; i < 3; i++) {
        rows.values[i][0] = 100 + i * 100;
        rows.values[i][1] = 150 + i * 100;
        rows.values[i][2] = 20 + i * 40;
    }
    orbit_target(&rows, 2, distances);
    CHECK(orbit_axis(0.2f) == 0 && orbit_axis(-0.2f) == 0);
    CHECK(std::abs(orbit_axis(-0.6f) + .5f) < .0001f);
    x = 0.6f; y = 1;
    CHECK(!tooie_orbit_uses_stick() && !state_queries);
    enabled = 0;
    D_80079AF8[0].current = D_CBUTTONS;
    CHECK(update() == 0 && !orbit.armed && !zoom_calls);
    CHECK(tooie_orbit_uses_stick()); // Reserve immediately on cold attach.
    state_queries = 0;
    D_80079AF8[0].current = 0;
    enabled = 1;
    CHECK(neutral_update());
    // Pre-edge ownership uses the current controlled player and active
    // camera. No player-state query while ownership is invalid.
    controlled_slot = 8;
    CHECK(!tooie_orbit_uses_stick());
    controlled_slot = 0;
    D_80135490[0] = nullptr;
    CHECK(!tooie_orbit_uses_stick());
    D_80135490[0] = &self;
    D_801354B0[0] = 1;
    CHECK(!tooie_orbit_uses_stick());
    D_801354B0[0] = 0;
    self.slot = 1;
    CHECK(!tooie_orbit_uses_stick());
    self.slot = 0;
    child.owner = 1;
    CHECK(!tooie_orbit_uses_stick());
    child.owner = 0;
    wrapper.mode = 3;
    CHECK(!tooie_orbit_uses_stick());
    wrapper.mode = 2;
    child.enabled = 0;
    CHECK(!tooie_orbit_uses_stick());
    child.enabled = 1;
    child.mode = 3;
    CHECK(!tooie_orbit_uses_stick() && !state_queries);
    child.mode = 19;
    state_allowed = 0;
    CHECK(!tooie_orbit_uses_stick());
    state_allowed = 1;
    port = 1;
    CHECK(!tooie_orbit_uses_stick());
    port = 0;
    rows.blocked = 1;
    CHECK(!tooie_orbit_uses_stick());
    rows.blocked = 0;
    CHECK(tooie_orbit_uses_stick() && orbit.armed);
    angles.current = 357;
    CHECK(update() == 1 && seeds == 1 && angle > 1.99f && angle < 2.01f);
    CHECK(zoom_calls == 1 && std::abs(distances[0] - 370) < 0.01f &&
          std::abs(distances[1] - 470) < 0.01f && std::abs(distances[2] - 27) < 0.01f &&
          pitch == -8 && rows.selected == 2);
    y = 0;
    CHECK(update() == 1 && seeds == 1 && yaw_calls == 1 && std::abs(angles.desired - 1) < 0.01f);
    angles.current = 358;
    x = 0;
    CHECK(update() == 0 && !zoom_calls && !restore_calls && stops == 1 && angles.desired == 358);
    const float fraction = distances[0];
    x = 1;
    left = 1;
    D_80079AF8[0].current = L_CBUTTONS;
    CHECK(update() == 100 && !restore_calls && distances[0] == fraction && !orbit.armed);
    left = 0;
    D_80079AF8[0].current = 0;
    CHECK(neutral_update() && distances[0] == fraction);
    recenter = 1;
    D_80079AF8[0].current = R_TRIG;
    CHECK(update() == 102 && !restore_calls && distances[0] == fraction && !orbit.armed);
    recenter = 0;
    D_80079AF8[0].current = 0;
    CHECK(tooie_orbit_uses_stick() && !orbit.armed);
    CHECK(neutral_update() && distances[0] == fraction);
    enabled = 0;
    CHECK(update() == 0 && restore_calls == 1 && distances[0] == 400);
    x = -1; y = -1;
    CHECK(update() == 0 && !restore_calls && !yaw_calls && !zoom_calls);
    enabled = 1;
    CHECK(neutral_update());
    CHECK(update() == 1 && angle < 0 && distances[0] > 400);
    distances[0] = 222; // Collision or another game writer took ownership.
    CHECK(update() == 1 && !zoom_calls && !restore_calls && distances[0] == 222);
    orbit_target(&rows, 2, distances);
    rows.restrict_third = 1;
    CHECK(update() == 1 && !zoom_calls && distances[0] == 400);
    rows.restrict_third = 0;
    rows.locked = 1;
    CHECK(update() == 1 && !zoom_calls);
    rows.locked = 0;
    disabled_input = 5;
    CHECK(update() == 1 && !zoom_calls);
    disabled_input = -1;
    timer = 1;
    CHECK(update() == 1 && !zoom_calls);
    timer = 0; terrain = 4;
    CHECK(update() == 1 && !zoom_calls);
    terrain = 0;
    rows.special = 1;
    CHECK(update() == 102 && !yaw_calls && !zoom_calls);
    rows.special = 0; recenter = 1;
    CHECK(update() == 102 && !yaw_calls && !zoom_calls);
    recenter = 0; left = right = 1;
    CHECK(update() == 100 && !yaw_calls && !zoom_calls);
    left = 0;
    CHECK(update() == 101 && !yaw_calls && !zoom_calls);
    right = 0;
    for (unsigned bit : {R_TRIG, Z_TRIG, U_CBUTTONS, D_CBUTTONS, L_CBUTTONS, R_CBUTTONS}) {
        D_80079AF8[0].current = (u16)bit;
        CHECK(update() == 0 && !yaw_calls && !zoom_calls);
        D_80079AF8[0].current = 0;
        CHECK(neutral_update());
    }
    demo = 1;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    demo = 0;
    CHECK(neutral_update());
    port = 1;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    port = 0;
    CHECK(neutral_update());
    child.first = 1;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    x = y = 0;
    CHECK(update() == 0 && !orbit.armed);
    x = -1; y = -1;
    child.first = 0;
    CHECK(neutral_update());
    child.skip = 1;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    child.skip = 0; child.enabled = 0;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    child.enabled = 1; child.mode = 27;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    child.mode = 3;
    CHECK(update() == 0 && !yaw_calls && !zoom_calls);
    child.mode = 19;
    CHECK(neutral_update());
    CHECK(update() == 1 && zoom_calls == 1);
    CHECK(update(false) == 0 && restore_calls == 1 && !orbit.armed);
    CHECK(neutral_update());
    rows.special = 1;
    CHECK(update() == 102 && !orbit.armed);
    rows.special = 0;
    CHECK(neutral_update());
    recenter = 1;
    CHECK(update() == 102 && !orbit.armed);
    recenter = 0;
    CHECK(neutral_update());
    OrbitPlayer other{};
    other.slot = 1;
    D_80135490[1] = &other;
    tooie_orbit_begin(&other);
    tooie_orbit_end(&other);
    tooie_orbit_cancel(&other);
    tooie_orbit_retire(&other);
    CHECK(update() == 1 && zoom_calls == 1);
    tooie_orbit_cancel(&self);
    CHECK(restore_calls == 1 && distances[0] == 400);
    CHECK(neutral_update());
    CHECK(update() == 1 && zoom_calls == 1);
    int previous_stops = stops;
    angles.kind = 2; // R took over at the same priority.
    angles.desired = 120;
    x = y = 0;
    CHECK(update() == 0 && stops == previous_stops && angles.desired == 120);
    D_80079AF8[0].pressed = D_CBUTTONS;
    CHECK(update() == 0 && restore_calls == 1 && !orbit.zoom_owner);
    tooie_orbit_retire(&self);
    CHECK(!orbit.zoom_owner && !orbit.pending && !orbit.armed);
    CHECK(!tooie_orbit_uses_stick());
    // Large dt and high gain must not drop turns at the old 45 degree boundary.
    D_80079AF8[0].pressed = 0;
    dt = 0.5f;
    angles.desired = angles.current;
    for (int direction : {-1, 1}) {
        x = 0;
        CHECK(update() == 0 && !yaw_calls);
        x = float(direction);
        angles.kind = 0;
        CHECK(update() == 1 && angle == direction * 60.0f);
        const float first = angles.current;
        CHECK(update() == 1 && yaw_calls && angles.current == angles.desired);
        CHECK(std::abs(func_800F1DCC(angles.current, first) - direction * 60) < .001f);
        x = 0;
        CHECK(update() == 0 && angles.desired == angles.current);
    }
    sensitivity = 10;
    x = 1;
    angles.kind = 0;
    CHECK(update() == 1 && angle == 200.0f);
    x = 0;
    CHECK(update() == 0);
    sensitivity = 3;
    // Start close, reverse to full stick-down, then return toward the
    // player. A changed maximum alone still lets the eye stay close.
    dt = 1.0f / 30.0f;
    y = 1.0f;
    for (int i = 0; i < 11; ++i) CHECK(update() == 0);
    CHECK(distances[3] == 100.0f && distances[4] == 200.0f);
    y = -1.0f;
    for (int i = 0; i < 17; ++i) {
        const float low = distances[3], high = distances[4];
        CHECK(update() == 0 && zoom_calls == 1 && publish_calls == 1);
        CHECK(distances[3] > low && distances[4] > high && rows.selected == 2);
    }
    CHECK(distances[3] == std::hypot(600.0f, 50.0f) && distances[4] == std::hypot(700.0f, 50.0f));
    CHECK(update() == 0 && !zoom_calls && !publish_calls);
    // Don't overwrite an adjusted live limit at the end stop or in neutral.
    distances[3] = 500;
    y = 0;
    CHECK(update() == 0 && !publish_calls && distances[3] == 500);
    y = 1;
    for (int i = 0; i < 17; ++i) CHECK(update() == 0 && publish_calls == 1);
    CHECK(distances[3] == 100.0f && distances[4] == 200.0f);
    // Interpolate all three stock values, then restrict to two rows.
    auto curve = rows;
    curve.values[2][0] = 360;
    float value[3];
    orbit_target(&curve, 1.5f, value);
    CHECK(value[0] == 285);
    curve.values[2][0] = 500;
    orbit_target(&curve, .5f, value);
    CHECK(value[0] == value[1] && value[1] == 200);
    curve.restrict_third = 1;
    orbit_target(&curve, 1.5f, value);
    CHECK(value[0] == 300);
    CHECK(orbit_advance(&curve, 1, -1, 1, 10) == 2);
    CHECK(orbit_advance(&curve, 1, 1, 1, 10) == .5f);
    CHECK(orbit_advance(&curve, 1, -1, .5f, 1) == 1.75f);
    // Old distance values on an inactive child confer no right to restore.
    wrapper.mode = 3;
    CHECK(update() == 0 && !restore_calls && !zoom_calls);
    wrapper.mode = 2;
    D_801247A0[2] = {1, (u32)_ncbaswim_entrypoint_3};
    D_801247A0[3] = {0, (u32)_ncbafly_entrypoint_3};
    D_801247A0[12] = {1, (u32)_ncbaclimb_entrypoint_3};
    angles.kind = 0;
    child.mode = 3;
    x = 0; y = 1;
    CHECK(update() == 0 && !zoom_calls && func_801112B0(&child) == 125);
    x = 1;
    CHECK(update(false) == 0 && !zoom_calls && func_801112B0(&child) == 129);
    CHECK(func_801112B0(&child) == 129);
    CHECK(update() == 1 && func_801112B0(&child) == 133);
    x = y = 0;
    CHECK(update() == 1 && func_801112B0(&child) == 133);
    recenter = 1;
    CHECK(update() == 102 && func_801112B0(&child) == 125);
    recenter = 0;
    child.mode = 2;
    x = y = 1;
    CHECK(update() == 1 && yaw_calls && !zoom_calls);
    x = 0;
    CHECK(update() == 1 && !zoom_calls);
    angles.desired = 215;
    angles.kind = 2;
    CHECK(update() == 0 && !orbit.yaw_owner && angles.desired == 215 && !yaw_calls);
    angles.kind = 0;
    x = 1;
    CHECK(update() == 1 && orbit.yaw_owner);
    child.mode = 4;
    CHECK(update() == 0 && !orbit.yaw_owner && !zoom_calls);
    child.mode = 12;
    orbit_target(&rows, 2, distances);
    x = -1;
    CHECK(update() == 1 && !zoom_calls && yaw_calls && distances[0] == 400);
    child.mode = 19;
    x = y = 0;
    CHECK(update() == 0 && !restore_calls && !zoom_calls);
    return 0;
}
