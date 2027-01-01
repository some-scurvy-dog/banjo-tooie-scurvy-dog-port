// The real guest update body with a small synthetic player roster, plus
// the public o32 imports and the actual latest-sample owner. No game, UI
// or GPU required. The o32 component layout is checked by the guest build.
#include "main/details_sample.hpp"
#include "../include/frame_report.h"
#include "recomp.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace details = baseline::host::details;
using namespace std::chrono_literals;

extern "C" void tooie_details_requested(uint8_t*, recomp_context*);
extern "C" void tooie_details_publish(uint8_t*, recomp_context*);

namespace guest {
using u32 = uint32_t;
using s32 = int32_t;
struct PlayerState {
    u32 unk184;
    bool ready = true;
    float vertical = -25;
    float progress = .75f;
    s32 port = 0;
    s32 state = 13;
    bool trot = false;
};

PlayerState* D_80135490[8];
bool D_801354B0[8], demo;
u32 controlled, map = 184, control_reads, getter_reads;

u32 tooie_details_requested() { return details::requested(); }
void tooie_details_publish(u32 generation, const TooiePlayerDetails* sample) {
    details::publish(generation, sample);
}
u32 func_800F54E4() { ++control_reads; return controlled; }
int func_800A9CAC() { return demo; }
int func_800EA05C() { return int(map); }
bool components_ready(PlayerState* self) { return self->ready; }
constexpr s32 BS_STATE_F_BBUSTER = 0x0F;
s32 bs_getCurrentState(PlayerState* self) { ++getter_reads; return self->state; }
s32 func_8009CA70(PlayerState* self, s32 state, s32 mask) {
    assert(state == self->state && mask == 0x40);
    return self->trot;
}
u32 func_800A3274(PlayerState*) { return 8; }
bool func_800A0FCC(PlayerState*) { return true; }
void func_8009C128(PlayerState*, float* p) { p[0] = 250; p[1] = 7; p[2] = 0; }
void func_8009BB24(PlayerState* self, float* v) { v[0] = 3; v[1] = self->vertical; v[2] = -4; }
float yaw_get(PlayerState*) { return 90; }
float yaw_getIdeal(PlayerState*) { return 180; }
float slope_progress(PlayerState* self) { return self->progress; }
s32 bakey_getControllerIndex(PlayerState* self) { return self->port; }
void tooie_camera_sample(void* player, TooieCameraSample* camera) {
    assert(player);
    *camera = {};
    camera->flags = TOOIE_CAMERA_LINKED;
    camera->eye[1] = -17.5f;
}
void tooie_details_pad(TooiePlayerDetails* value) {
    value->pad_responded = 1;
    value->pad_raw_buttons = value->pad_current = value->pad_pressed = 0x8000;
    value->pad_released = 0x2000;
    value->pad_x = 42;
    value->pad_y = -37;
}
static void tooie_details_eggs(PlayerState*, TooiePlayerDetails* value) {
    value->egg_valid = (value->visible & TOOIE_DETAILS_GAME_TEST) != 0;
    value->egg_type = value->egg_valid;
    value->blue_eggs = value->egg_valid ? 10 : 0;
    value->blue_hud_draws = 0;
}
#include "../patches/player_details_update.inc"

void updates() {
    PlayerState first{0}, split{7};
    D_80135490[0] = &first;
    D_80135490[7] = &split;
    tooie_details_update(&first, 1);
    assert(!control_reads && !getter_reads);
    details::set_visible(true);
    tooie_details_update(&split, 1);
    assert(!getter_reads && !details::current(details::snapshot()));
    tooie_details_update(&first, 1);
    const auto before = details::snapshot();
    assert(details::current(before) && before.values.map == 184 && before.values.slot == 0);
    assert(!(before.values.visible & TOOIE_DETAILS_GAME_TEST) && !before.values.egg_valid);
    assert(before.values.grounded && before.values.slope_progress == .75f && before.values.velocity[1] == -25);
    tooie_details_update(&split, 0);
    assert(details::current(before) && getter_reads == 1);
    tooie_details_update(&first, 0);
    assert(!details::current(before) && getter_reads == 1);
    first.progress = 0;
    first.vertical = 10;
    tooie_details_update(&first, 1);
    assert(details::snapshot().values.slope_progress == 0 && details::snapshot().values.velocity[1] == 10);

    controlled = 7;
    tooie_details_update(&first, 1);
    assert(!details::current(details::snapshot()));
    tooie_details_update(&split, 1);
    const auto other = details::snapshot();
    assert(details::current(other) && other.values.slot == 7);
    tooie_details_retire(&split);
    assert(!details::current(other));
    tooie_details_update(&split, 1); // same address after initialization
    const auto reused = details::snapshot();
    assert(reused.values.player_lifetime != other.values.player_lifetime);
    tooie_details_world_changed();
    assert(!details::current(reused));
    tooie_details_update(&split, 1); // same-map dirty notification
    assert(details::snapshot().values.world_revision != reused.values.world_revision);

    PlayerState moved{7};
    tooie_details_retire(&split);
    D_80135490[7] = &moved;
    tooie_details_update(&split, 1);
    assert(!details::current(details::snapshot()));
    tooie_details_update(&moved, 1);
    assert(details::current(details::snapshot()));
    const auto before_move = details::snapshot();
    tooie_details_move(&moved, &split, 7);
    D_80135490[7] = &split;
    tooie_details_update(&split, 1);
    assert(details::snapshot().values.player_lifetime == before_move.values.player_lifetime);
    tooie_details_move(&split, &moved, 0); // Wrong roster entry cannot carry identity.
    assert(!details::current(details::snapshot()));
    D_80135490[7] = &moved;
    tooie_details_update(&moved, 1);
    assert(details::snapshot().values.player_lifetime != before_move.values.player_lifetime);
    tooie_details_move(&moved, nullptr, 7);
    assert(!details::current(details::snapshot()));
    tooie_details_update(&moved, 1);
    const u32 reads = getter_reads;
    demo = true;
    tooie_details_update(&moved, 1);
    assert(!details::current(details::snapshot()));
    demo = false;
    D_801354B0[7] = true;
    tooie_details_update(&moved, 1);
    D_801354B0[7] = false;
    moved.ready = false;
    tooie_details_update(&moved, 1);
    moved.ready = true;
    moved.unk184 = 3;
    tooie_details_update(&moved, 1);
    controlled = 8;
    tooie_details_update(&moved, 1);
    assert(getter_reads == reads && !details::current(details::snapshot()));
}

unsigned samples, withdrawals;
TooiePlayerDetails last_sample;
void observe(const TooiePlayerDetails* sample) noexcept {
    if (!sample) {
        ++withdrawals;
        return;
    }
    ++samples;
    last_sample = *sample;
}

void observe_updates() {
    details::set_visible(false);
    details::set_game_observer(observe);
    const auto generation = details::requested();
    assert(generation && !details::snapshot().values.update);
    PlayerState player{7};
    controlled = 7; // roster index and controller port are independent
    D_80135490[7] = &player;
    tooie_details_update(&player, 1);
    assert(samples == 1 && !withdrawals && last_sample.slot == 7 && last_sample.controller_port == 0);
    assert(generation & TOOIE_DETAILS_GAME_TEST);
    assert(last_sample.egg_valid && last_sample.blue_eggs == 10);
    assert(last_sample.pad_pressed == 0x8000 && last_sample.pad_released == 0x2000 && last_sample.pad_y == -37);
    assert(last_sample.camera.flags == TOOIE_CAMERA_LINKED && last_sample.camera.eye[1] == -17.5f);
    const auto first_update = last_sample.update;
    player.vertical = 17;
    tooie_details_update(&player, 1);
    assert(samples == 2 && last_sample.update == first_update + 1 && last_sample.velocity[1] == 17);
    assert(!details::snapshot().values.update);
    details::set_visible(true);
    assert(!details::snapshot().values.update);
    player.port = 1;
    tooie_details_update(&player, 1);
    const auto displayed = details::snapshot();
    assert(samples == 2 && withdrawals == 1 && details::current(displayed));
    assert(displayed.values.controller_port == 1);
    player.port = 0;
    tooie_details_update(&player, 1);
    details::set_visible(false);
    assert(samples == 3 && withdrawals == 1 && details::requested() == generation);
    assert(!details::current(displayed));

    constexpr u32 valid = TOOIE_FRAME_REPORT_LAYOUT | TOOIE_FRAME_REPORT_FRAME;
    details::observe_frame_end(TOOIE_FRAME_REPORT_FRAME, map + 1, 0);
    details::observe_frame_end(valid, map, 7);
    assert(withdrawals == 1);
    details::observe_frame_end(valid, map, 0);
    assert(withdrawals == 2);
    tooie_details_update(&player, 1);
    details::observe_frame_end(valid, map + 1, 7);
    assert(samples == 4 && withdrawals == 3);
    tooie_details_update(&player, 1);
    tooie_details_update(&player, 0);
    assert(samples == 5 && withdrawals == 4);
    tooie_details_update(&player, 1);
    tooie_details_retire(&player);
    assert(samples == 6 && withdrawals == 5);
    tooie_details_update(&player, 1);
    tooie_details_world_changed();
    assert(samples == 7 && withdrawals == 6);
    details::set_game_observer(nullptr);
    assert(!details::requested());
    details::publish(generation, &last_sample);
    assert(samples == 7 && withdrawals == 6);
}

void move_observations() {
    PlayerState player{0}, other{1};
    controlled = 0;
    D_80135490[0] = &player;
    D_80135490[1] = &other;
    const auto reads = control_reads;
    tooie_details_flap_flip(&player);
    assert(control_reads == reads); // demand is off
    details::set_game_observer(observe);
    auto expect = [&](u32 flags) {
        const auto before = samples;
        tooie_details_update(&player, 1);
        assert(samples == before + 1 && last_sample.move_flags == flags);
    };
    expect(0);
    tooie_details_flap_flip(&other);
    expect(0);
    tooie_details_flap_flip(&player);
    tooie_details_update(&other, 0);
    tooie_details_retire(&other);
    expect(TOOIE_MOVE_FLAP_FLIP);
    expect(0);
    tooie_details_flap_flip(&player);
    player.state = BS_STATE_F_BBUSTER;
    expect(TOOIE_MOVE_FLAP_FLIP | TOOIE_MOVE_BUSTER);
    expect(TOOIE_MOVE_BUSTER);
    player.state = 0xB6; // Bill Drill
    expect(0);
    player.state = 0x15;
    player.trot = true;
    expect(TOOIE_MOVE_TROT);
    player.trot = false;
    expect(0); // same ID, controlled family predicate changed
    tooie_details_flap_flip(&player);
    tooie_details_update(&player, 0);
    expect(0);
    tooie_details_flap_flip(&player);
    tooie_details_retire(&player);
    expect(0);
    tooie_details_flap_flip(&player);
    tooie_details_world_changed();
    expect(0);
    tooie_details_flap_flip(&player);
    details::set_game_observer(nullptr);
    details::set_game_observer(observe);
    expect(0);
    tooie_details_retire(&player);
    details::set_game_observer(nullptr);
}
}

static void air_heights(TooiePlayerDetails value) {
    details::set_visible(true);
    value.visible = details::requested();
    value.update = UINT32_MAX - 2;
    auto time = details::Clock::now();
    const auto step = [&](bool grounded, float y) {
        if (!++value.update) ++value.update;
        value.grounded = grounded;
        value.position[1] = y;
        time += 50ms;
        details::publish(value.visible, &value, time);
        return details::snapshot().last_air;
    };
    assert(!step(true, 9).available);
    assert(!step(true, 10).available);
    assert(!step(false, 15).available); // FFFFFFFF -> 1
    assert(!step(false, 33.5f).available);
    assert(!step(false, 21).available);
    auto result = step(true, 12);
    assert(result.available && result.rise == 23.5 && result.drop == 21.5);
    const auto completed = details::snapshot();
    assert(step(true, 20).rise == 23.5);
    assert(!step(false, 18).available && !details::current(completed, time));
    result = step(true, -2);
    assert(result.available && result.rise == 0 && result.drop == 22); // walk off
    step(false, -1);
    result = step(true, 8);
    assert(result.available && result.rise == 10 && result.drop == 0);

    const auto interrupted = [&](auto interrupt) {
        step(true, 10);
        step(false, 20);
        interrupt();
        assert(!step(false, 16).available);
        assert(!step(true, 12).available); // no new anchor in midair
    };
    interrupted([&] { ++value.player_lifetime; });
    interrupted([&] { ++value.world_revision; });
    interrupted([&] { ++value.slot; });
    interrupted([&] { ++value.map; });
    interrupted([&] { ++value.form; });
    interrupted([&] { ++value.controller_port; });
    interrupted([&] { ++value.update; });
    interrupted([&] { time += 501ms; });
    interrupted([&] { time -= 100ms; });
    interrupted([&] { details::publish(value.visible, nullptr, time); });
    interrupted([&] { step(false, std::numeric_limits<float>::quiet_NaN()); });
    interrupted([&] {
        details::set_visible(false);
        details::set_visible(true);
        value.visible = details::requested();
    });
    step(false, 30);
    assert(step(true, 10).available);
    assert(!step(true, std::numeric_limits<float>::infinity()).available);
    step(false, 10);
    assert(!step(true, 5).available);
    details::set_visible(false);
}

int main() {
    guest::updates();
    recomp_context ctx{};
    tooie_details_requested(nullptr, &ctx);
    assert(ctx.r2 != 0);
    TooiePlayerDetails value{};
    value.version = TOOIE_PLAYER_DETAILS_VERSION;
    value.bytes = sizeof(value);
    value.visible = uint32_t(ctx.r2);
    value.world_revision = value.player_lifetime = value.update = 1;
    value.map = 184;
    value.controller_port = 2;
    value.move_flags = TOOIE_MOVE_BUSTER;
    value.pad_y = -82;
    value.camera.distance_high = 325.5f;
    value.camera.stick_available = 1;
    value.camera.stick_y = 0.875f;
    value.velocity[1] = -0.75f;
    value.position[0] = 256.25f;
    std::vector<uint8_t> memory(0x1000000);
    const uint32_t end = uint32_t(memory.size() - sizeof(value));
    auto submit = [&](uint32_t address) {
        ctx.r4 = value.visible;
        ctx.r5 = (gpr)(int32_t)address;
        tooie_details_publish(memory.data(), &ctx);
    };
    std::memcpy(memory.data() + end, &value, sizeof(value));
    submit(0x80000000u + end); // last fitting word-aligned packet
    auto copied = details::snapshot();
    assert(details::current(copied) && copied.values.position[0] == 256.25f && copied.values.velocity[1] == -.75f);
    assert(copied.values.controller_port == 2);
    assert(copied.values.move_flags == TOOIE_MOVE_BUSTER);
    assert(copied.values.pad_y == -82);
    assert(copied.values.camera.distance_high == 325.5f);
    assert(copied.values.camera.stick_available && copied.values.camera.stick_y == 0.875f);
    std::memset(memory.data() + end, 0, sizeof(value));
    assert(details::snapshot().values.position[0] == 256.25f);
    details::observe_frame_end(0, 0, 1);
    details::observe_frame_end(TOOIE_FRAME_REPORT_LAYOUT, 0, 1);
    details::observe_frame_end(TOOIE_FRAME_REPORT_FRAME, 0, 1);
    assert(details::current(copied));
    constexpr uint32_t valid = TOOIE_FRAME_REPORT_LAYOUT | TOOIE_FRAME_REPORT_FRAME;
    details::observe_frame_end(valid, value.map, value.slot);
    assert(details::current(copied));
    details::observe_frame_end(valid, value.map, 1);
    assert(!details::current(copied));
    for (uint32_t address : {0u, 0x80000002u, 0x80000000u + end + 4u, 0x80000000u + end}) {
        details::publish(value.visible, &value);
        assert(details::current(details::snapshot()));
        submit(address); // explicit retirement, unaligned, truncated or bad version
        assert(!details::current(details::snapshot()));
    }
    const auto t = details::Clock::now();
    for (unsigned i = 0; i <= 10; ++i) {
        value.update = 1 + i;
        details::publish(value.visible, &value, t + 50ms * i);
    }
    const auto timed = details::snapshot();
    assert(timed.updates_per_second == 20 && details::current(timed, t + 500ms));
    assert(!details::current(timed, t + 1001ms));
    details::observe_frame_end(valid, value.map + 1, value.slot);
    assert(!details::current(timed, t + 500ms));
    details::publish(value.visible, &value);
    copied = details::snapshot();
    details::set_visible(false);
    tooie_details_requested(nullptr, &ctx);
    assert(!ctx.r2 && !details::current(copied));
    details::set_visible(true);
    details::publish(value.visible, &value); // late response from old visible interval
    assert(!details::current(details::snapshot()) && details::requested() != value.visible);
    air_heights(value);
    guest::observe_updates();
    guest::move_observations();
    std::puts("Details controlled player, validity, transport and timing checks passed.");
}
