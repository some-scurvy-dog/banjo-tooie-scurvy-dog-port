// The village rest values come from the observed save entrance. The paths
// below are synthetic controlled-player updates, independent of input delivery.
#include "game_moves.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
using baseline::game_test::Record;
using baseline::game_test::Sample;
using baseline::game_test::evaluate;

Sample village() {
    Sample s{};
    s.version = TOOIE_PLAYER_DETAILS_VERSION;
    s.bytes = sizeof(s);
    s.visible = 1;
    s.update = 942;
    s.world_revision = 4;
    s.player_lifetime = 9;
    s.map = 0x142;
    s.slot = s.controller_port = 0;
    s.state = s.form = s.grounded = 1;
    s.position[0] = -8119;
    s.position[1] = -967.230164f;
    s.position[2] = -1034;
    s.velocity[1] = -1;
    s.facing = s.target = 359.188477f;
    return s;
}

struct Course {
    Sample start = village();
    std::vector<Record> rows;

    void add(Sample s) {
        const auto last = std::find_if(rows.rbegin(), rows.rend(), [](const Record& row) {
            return !row.invalidated;
        });
        s.update = baseline::game_test::next_update(last == rows.rend() ? start.update : last->player.update);
        // A retained pad can span updates. This is not a move predicate.
        rows.push_back({4430 + rows.size() / 2, 12, s});
    }

    void air(float height, float speed, unsigned flags = 0) {
        auto s = start;
        s.grounded = 0;
        s.position[1] += height;
        s.velocity[1] = speed;
        s.move_flags = flags;
        if (flags & TOOIE_MOVE_BUSTER) s.state = 0xF;
        add(s);
    }

    void ground(float x, float z, float speed, float yaw, unsigned flags = 0) {
        auto s = start;
        s.position[0] += x;
        s.position[2] += z;
        s.velocity[yaw == 90 ? 0 : 2] = speed;
        s.facing = s.target = yaw;
        s.move_flags = flags;
        add(s);
    }

    void recover(float x = 0, float z = 0, float yaw = 0) {
        for (int i = 0; i < 5; ++i) ground(x, z, 0, yaw);
    }

    void expect(std::string_view kind, std::string_view expected, bool toggle_trot = false) const {
        const char* actual = evaluate(kind, start, rows, toggle_trot);
        if (expected != actual) {
            std::fprintf(stderr, "%s expected %s, got %s\n", kind.data(), expected.data(), actual);
        }
        assert(expected == actual);
    }
};

void egg_controls() {
    constexpr unsigned z = 0x2000, up = 8;
    auto make = [&](bool shot) {
        Course course;
        auto& base = course.start;
        base.egg_valid = base.egg_type = base.pad_responded = 1;
        base.blue_eggs = 15;
        Sample s = base;
        auto add = [&](unsigned state, unsigned buttons) {
            s.state = state;
            s.pad_pressed = buttons & ~s.pad_current;
            s.pad_released = s.pad_current & ~buttons;
            s.pad_current = s.pad_raw_buttons = buttons;
            course.add(s);
        };
        add(7, z);
        if (shot) {
            add(9, z | up);
            --s.blue_eggs;
            add(9, z);
        }
        add(7, z);
        for (int i = 0; i < 5; ++i) add(1, 0);
        return course;
    };
    const auto shot = make(true);
    const auto control = make(false);
    shot.expect("egg", "ok");
    control.expect("crouch", "ok");
    control.expect("egg", "pad_mismatch");
    auto changed = shot;
    for (auto& row : changed.rows) {
        row.player.blue_eggs = 15;
        ++row.player.blue_hud_draws; // Displaying the number cannot prove ammo was spent.
    }
    changed.expect("egg", "missing_egg");
    --changed.rows.back().player.blue_eggs; // Unrelated loss during idle recovery.
    changed.expect("egg", "missing_egg");
    changed = shot;
    changed.rows[0].player.blue_eggs--;
    changed.expect("egg", "missing_egg");
    changed = shot;
    changed.rows[1].player.state = 10;
    changed.expect("egg", "missing_egg");
    changed = shot;
    changed.rows.back().player.blue_eggs--;
    changed.expect("egg", "missing_egg");
    changed = shot;
    changed.rows.back().player.blue_eggs++;
    changed.expect("egg", "missing_egg");
    changed = shot;
    changed.start.blue_eggs = 0;
    changed.expect("egg", "inventory_unavailable");
    changed = shot;
    changed.rows[2].player.egg_type = 2;
    changed.expect("egg", "inventory_unavailable");
    changed = control;
    --changed.rows.back().player.blue_eggs;
    changed.expect("crouch", "crouch_mismatch");
}

void roundtrip_controls() {
    Course route;
    route.start.pad_responded = 1;
    auto s = route.start;
    auto move = [&](int input, int z) {
        s.state = 4;
        s.pad_y = input;
        s.velocity[2] = float(z * 10);
        s.position[2] += float(z);
        route.add(s);
    };
    auto settle = [&] {
        s.state = 1;
        s.velocity[2] = 0;
        s.pad_y = 0;
        for (int i = 0; i < 6; ++i) route.add(s);
    };
    auto enter = [&](unsigned map) {
        auto marker = route.rows.size();
        route.rows.push_back({4800, 13, {}, true});
        ++s.world_revision;
        ++s.player_lifetime;
        s.map = map;
        s.state = 152; // The entrance can move without player input.
        s.pad_y = 0;
        s.position[2] += 400;
        route.add(s);
        settle();
        return marker;
    };
    move(-82, -10);
    const auto first = enter(0xAF);
    move(-82, 10);
    const auto second = enter(0x142);
    move(82, 10);
    settle();
    route.expect("roundtrip", "ok");
    route.expect("walk", "discontinuity");
    baseline::input::State callbacks[]{{0, 0, -1}, {}, {0, 0, -1}, {}, {0, 0, 1}, {}};
    auto matches = [&](const Course& c) {
        return baseline::game_test::matched_controls(c.start, callbacks, c.rows, true);
    };
    assert(matches(route));
    assert(!baseline::game_test::matched_controls(route.start, callbacks, route.rows));

    auto wrong = route;
    auto& entry = wrong.rows[second + 1].player;
    entry.pad_y = -82; // The return stick can stay held across the load.
    entry.grounded = 0;
    wrong.expect("roundtrip", "ok");
    assert(matches(wrong));
    wrong = route;
    wrong.rows[first].invalidated = false; // Numeric failure, not invalidation.
    wrong.expect("roundtrip", "discontinuity");
    assert(!matches(wrong));
    wrong = route;
    wrong.rows.erase(wrong.rows.begin() + second);
    wrong.expect("roundtrip", "discontinuity");
    assert(!matches(wrong));
    wrong = route;
    // A missing first update must fail even if all subsequent rows are consecutive.
    for (size_t i = first + 1; i < wrong.rows.size(); ++i)
        if (!wrong.rows[i].invalidated) ++wrong.rows[i].player.update;
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.start.update = UINT32_MAX - 1;
    auto serial = wrong.start.update;
    for (auto& row : wrong.rows) {
        if (row.invalidated) continue;
        serial = serial == UINT32_MAX ? 1u : serial + 1;
        row.player.update = serial;
    }
    wrong.expect("roundtrip", "ok");
    wrong = route;
    wrong.rows[first + 1].player.map = 0x142; // Refreshed the same map.
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows[first + 1].player.player_lifetime = route.start.player_lifetime;
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows[second + 1].player.world_revision = s.world_revision - 1;
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows[second + 1].player.map = 0x141;
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows.erase(wrong.rows.begin() + first + 3); // Lost an ordinary update.
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows[second - 1].player.velocity[2] = -100;
    wrong.expect("roundtrip", "discontinuity");
    wrong = route;
    wrong.rows[second - 2].player.grounded = 0;
    wrong.expect("roundtrip", "unexpected_motion");
    wrong = route;
    wrong.rows[second - 1].player.grounded = 0;
    wrong.expect("roundtrip", "unexpected_motion");
    wrong = route;
    wrong.rows[second - 2].player.velocity[2] = 5;
    wrong.expect("roundtrip", "unsettled_departure");
    wrong = route;
    wrong.rows[wrong.rows.size() - 7].player.state = 152;
    wrong.expect("roundtrip", "missing_roundtrip");
    wrong = route;
    wrong.rows.back().player.velocity[2] = 100;
    wrong.expect("roundtrip", "missing_recovery");
    wrong = route;
    wrong.rows[first + 1].player.pad_released = 1;
    assert(!matches(wrong)); // Preserve edge comparison across the marker.
    callbacks[4].y = -1;
    assert(!matches(route));
}

void controller_delivery() {
    Course route;
    route.start.pad_responded = 1;
    auto pad = route.start;
    route.add(pad);
    pad.pad_raw_buttons = pad.pad_current = pad.pad_pressed = 0x8000;
    pad.pad_y = 42;
    route.add(pad);
    pad.pad_pressed = 0;
    route.add(pad);
    pad.pad_current = pad.pad_raw_buttons = 0;
    pad.pad_y = 0;
    pad.pad_released = 0x8000;
    route.add(pad);
    const baseline::input::State callbacks[]{{0x8000, 0, 0.5f}, {}};
    auto matches = [&] { return baseline::game_test::matched_controls(route.start, callbacks, route.rows); };
    assert(matches());
    route.rows[1].player.pad_pressed = 0;
    assert(!matches());
    route.rows[1].player.pad_pressed = 0x8000;
    route.rows[1].player.pad_y = -42;
    assert(!matches());
    route.rows[1].player.pad_y = 42;
    route.rows[2].player.pad_responded = 0;
    assert(!matches());
    route.rows[2].player.pad_responded = 1;
    route.rows.back().player.pad_released = 0;
    assert(!matches());
    route.rows.pop_back();
    assert(!matches());
}

// The yaw crosses zero deliberately. The child update can lag input and the
// host read/step values stay constant, so only the guest samples can pass.
Course camera_route(bool field) {
    Course route;
    auto& start = route.start;
    start.pad_responded = 1;
    auto& c = start.camera;
    c.flags = TOOIE_CAMERA_WRAPPER | TOOIE_CAMERA_MODE2 | TOOIE_CAMERA_LINKED |
              TOOIE_CAMERA_ENABLED | TOOIE_CAMERA_ROW | TOOIE_CAMERA_CALLBACK |
              TOOIE_CAMERA_PIVOT | TOOIE_CAMERA_ZOOM | TOOIE_CAMERA_DISTANCE |
              TOOIE_CAMERA_FORCED_ZOOM;
    c.mode = 7; // Synthetic row with the required callback and gate.
    c.stick_available = c.gate = 1;
    c.zoom = 1;
    c.distance_low = 100;
    c.distance_high = 200;
    c.angles[1] = 357;
    c.eye[0] = start.position[0];
    c.eye[1] = start.position[1] + 30;
    c.eye[2] = start.position[2] - 150;
    Sample s = start;
    auto command = [&](float rx, float ry, unsigned buttons = 0, int forward = 0) {
        s.camera.stick_x = rx;
        s.camera.stick_y = ry;
        s.pad_raw_buttons = s.pad_current = s.pad_pressed = buttons;
        s.pad_y = forward;
        route.add(s);
    };
    auto settle = [&] {
        s.camera.stick_x = s.camera.stick_y = 0;
        s.pad_released = s.pad_current;
        s.pad_raw_buttons = s.pad_current = s.pad_pressed = s.pad_y = 0;
        for (int i = 0; i < 6; ++i) {
            route.add(s);
            s.pad_released = 0;
        }
    };
    if (field) {
        s.position[2] += 40;
        s.camera.eye[2] += 40;
        s.camera.flags &= ~TOOIE_CAMERA_FORCED_ZOOM;
        s.camera.zoom = 2;
        s.velocity[2] = 80;
        command(0, 0, 0, 75);
        s.velocity[2] = 0;
        settle();
    }
    command(.8f, 0);
    s.camera.angles[1] = 12;
    s.camera.eye[0] -= 40;
    settle();
    if (!field) {
        command(-.8f, 0);
        s.camera.angles[1] = 357;
        s.camera.eye[0] += 40;
        settle();
    }
    command(0, 0, 0x10);
    settle();
    if (field) {
        command(0, 1);
        s.camera.distance_low -= 25;
        s.camera.distance_high -= 50;
        s.camera.eye[2] += 25;
        settle();
    }
    command(0, -1);
    if (field) {
        s.camera.distance_low += 50;
        s.camera.distance_high += 100;
        s.camera.eye[1] += 20;
        s.camera.eye[2] -= 50;
    }
    settle();
    command(0, 1);
    if (field) {
        s.camera.distance_low -= 75;
        s.camera.distance_high -= 150;
        s.camera.eye[1] -= 25;
        s.camera.eye[2] += 75;
    }
    settle();
    if (field) {
        command(0, 0, 4);
        s.camera.zoom = 3;
        s.camera.distance_low += 75;
        s.camera.distance_high += 150;
        s.camera.eye[2] -= 50;
    } else {
        command(-.9f, 0, 1);
        s.camera.angles[1] = 20;
        s.camera.eye[0] -= 60;
    }
    settle();
    return route;
}

void camera_actions() {
    const auto orbit = camera_route(false);
    const auto field = camera_route(true);
    orbit.expect("orbit", "ok");
    field.expect("zoom", "ok");
    const baseline::input::State controls[] = {
        {0, 0, 0, .8f, 0}, {}, {0, 0, 0, -.8f, 0}, {}, {0x10}, {},
        {0, 0, 0, 0, -1}, {}, {0, 0, 0, 0, 1}, {}, {1, 0, 0, -.9f, 0}, {}};
    auto matches = [&](const Course& route) {
        return baseline::game_test::matched_controls(route.start, controls, route.rows);
    };
    assert(matches(orbit));
    // Each cue in the synthetic fixture is one update plus six released.
    auto changed = orbit;
    changed.rows[0].player.camera.stick_x = .5f;
    assert(!matches(changed)); // Same sign but not the input supplied.
    changed = orbit;
    changed.rows[35].player.camera.stick_x = 0;
    changed.expect("orbit", "pad_mismatch");
    changed = orbit;
    for (auto& row : changed.rows) row.player.camera.angles[1] = 357;
    changed.expect("orbit", "missing_orbit");
    changed = orbit;
    for (auto& row : changed.rows) row.player.camera.eye[0] = orbit.start.camera.eye[0];
    changed.expect("orbit", "missing_orbit");
    changed = orbit;
    for (unsigned i = 36; i < changed.rows.size(); ++i) changed.rows[i].player.camera.angles[1] = 340;
    changed.expect("orbit", "missing_orbit"); // Analog left beat C-right.
    changed = orbit;
    changed.rows[4].player.camera.angles[1] += 10;
    changed.expect("orbit", "missing_orbit"); // Neutral hold drifted.
    changed = orbit;
    changed.rows[23].player.camera.distance_high += 10;
    changed.expect("orbit", "missing_orbit"); // Forced row must stay locked.
    changed = field;
    changed.rows[18].player.camera.flags |= TOOIE_CAMERA_SKIP;
    changed.expect("zoom", "camera_unavailable");
    changed = field;
    changed.rows[15].player.camera.stick_available = 0;
    changed.expect("zoom", "camera_unavailable");
    changed = field;
    for (auto& row : changed.rows) row.player.camera.flags |= TOOIE_CAMERA_FORCED_ZOOM;
    changed.expect("zoom", "missing_zoom");
    changed = field;
    changed.rows[38].player.position[2] += 10;
    changed.expect("zoom", "missing_zoom"); // Player moved independently.
    changed = field;
    for (unsigned i = 29; i <= 34; ++i) changed.rows[i].player.camera.distance_high = field.rows[27].player.camera.distance_high;
    changed.expect("zoom", "missing_zoom"); // Eye motion without far adjustment.
    changed = field;
    for (unsigned i = 29; i <= 34; ++i)
        changed.rows[i].player.camera.distance_low = field.rows[27].player.camera.distance_low;
    changed.expect("zoom", "missing_zoom"); // Only the upper distance limit responded.
    changed = field;
    for (unsigned i = 29; i <= 34; ++i) {
        auto& c = changed.rows[i].player.camera;
        const auto& before = field.rows[27].player.camera;
        c.distance_low = before.distance_low;
        c.eye[1] = before.eye[1] + 25;
        c.eye[2] = before.eye[2] + 9;
    }
    changed.expect("zoom", "missing_zoom"); // Stick down pitched up but moved inward.
    changed = field;
    for (unsigned i = 29; i <= 34; ++i) {
        changed.rows[i].player.camera.eye[2] = field.rows[27].player.camera.eye[2];
        changed.rows[i].player.camera.eye[1] += 70;
    }
    changed.expect("zoom", "missing_zoom"); // Height alone increased the radius.
    changed = field;
    for (unsigned i = 36; i <= 41; ++i) {
        changed.rows[i].player.camera.eye[1] = field.rows[35].player.camera.eye[1];
        changed.rows[i].player.camera.eye[2] = field.rows[35].player.camera.eye[2];
    }
    changed.expect("zoom", "missing_zoom"); // Near adjustment without eye motion.
    changed = field;
    for (auto& row : changed.rows) row.player.camera.zoom = 2;
    changed.expect("zoom", "missing_zoom"); // C-down did not select a new row.
    changed = field;
    changed.rows.resize(40);
    changed.expect("zoom", "missing_recovery");
}

void setup_and_continuity() {
    Course still;
    still.expect("neutral", "no_action");
    still.recover();
    still.expect("neutral", "ok");
    still.expect("jump", "missing_jump");
    still.expect("unknown", "unqualified");

    auto wrong = still;
    wrong.start.facing = 15;
    wrong.expect("neutral", "wrong_start");
    wrong = still;
    wrong.start.position[2] += 10;
    wrong.expect("neutral", "wrong_start");
    wrong = still;
    wrong.start.grounded = 0;
    wrong.expect("neutral", "wrong_start");
    for (auto field : {&Sample::form, &Sample::slot, &Sample::controller_port, &Sample::map}) {
        wrong = still;
        ++(wrong.start.*field);
        wrong.expect("neutral", "wrong_start");
    }
    for (auto field : {&Sample::player_lifetime, &Sample::world_revision, &Sample::map,
                       &Sample::slot, &Sample::controller_port, &Sample::form, &Sample::update}) {
        auto changed = still;
        ++(changed.rows[2].player.*field);
        changed.expect("neutral", "discontinuity");
    }
    // Even a temporary excursion followed by rest is not stationary.
    still.rows[1].player.position[0] += 2;
    still.expect("neutral", "not_stationary");
}

void jump_and_special_moves() {
    Course jump;
    jump.air(8, 150);
    jump.air(15, 0);
    jump.air(7, -160);
    jump.recover();
    jump.expect("jump", "ok");
    jump.expect("neutral", "not_stationary");
    jump.expect("flip", "missing_flip");
    jump.expect("buster", "missing_buster");

    auto flip = jump;
    flip.rows[0].player.move_flags = TOOIE_MOVE_FLAP_FLIP;
    flip.expect("flip", "ok");
    flip.expect("jump", "missing_jump");
    auto buster = jump;
    buster.rows[2].player.move_flags = TOOIE_MOVE_BUSTER;
    buster.rows[2].player.state = 0xF;
    buster.expect("buster", "missing_buster"); // no impact and rebound
    buster.rows.resize(3);
    auto impact = buster.start;
    impact.state = 0xF;
    impact.move_flags = TOOIE_MOVE_BUSTER;
    buster.add(impact);
    buster.air(12, 200, TOOIE_MOVE_BUSTER);
    buster.air(6, -200, TOOIE_MOVE_BUSTER);
    buster.add(impact);
    buster.recover();
    buster.expect("buster", "ok");
    auto ordinary_second_jump = buster;
    ordinary_second_jump.rows[4].player.move_flags = 0;
    ordinary_second_jump.expect("buster", "missing_buster");
    auto no_dive = buster;
    no_dive.rows[2].player.velocity[1] = 0;
    no_dive.expect("buster", "missing_buster");
    buster.expect("jump", "missing_jump");
    buster.rows[0].player.move_flags = TOOIE_MOVE_FLAP_FLIP;
    buster.expect("flip", "missing_flip");
    buster.expect("buster", "missing_buster");

    auto premature = jump;
    premature.rows[0].player.move_flags = TOOIE_MOVE_BUSTER;
    premature.rows[0].player.state = 0xF;
    premature.expect("jump", "missing_jump");
    premature.expect("buster", "missing_buster");
    auto late = jump;
    late.rows.resize(3);
    late.air(7, 0, TOOIE_MOVE_BUSTER);
    late.recover();
    late.expect("buster", "missing_buster");
    auto other_move = jump;
    other_move.rows[0].player.move_flags = TOOIE_MOVE_TROT;
    other_move.expect("jump", "missing_jump");

    auto no_descent = jump;
    no_descent.rows[2].player.velocity[1] = 0;
    no_descent.expect("jump", "missing_jump");
    auto second_takeoff = jump;
    second_takeoff.air(8, 150);
    second_takeoff.air(3, -120);
    second_takeoff.recover();
    second_takeoff.expect("jump", "missing_jump");
    jump.rows.pop_back(); // Only four consecutive settled updates.
    jump.expect("jump", "missing_recovery");
}

void walk_and_trot() {
    Course walk;
    walk.ground(0, 8, 120, 0);
    walk.ground(0, 9, 0, 0);
    walk.ground(8, 9, 120, 90);
    walk.recover(8, 9, 90);
    walk.expect("walk", "ok");
    walk.expect("trot", "missing_trot");
    auto no_stop = walk;
    no_stop.rows[1].player.velocity[2] = 90;
    no_stop.expect("walk", "missing_walk");
    auto turn_only = walk;
    turn_only.rows.resize(2);
    turn_only.recover(0, 9, 90);
    turn_only.expect("walk", "missing_walk");
    auto still_forward = walk;
    still_forward.rows.resize(2);
    still_forward.ground(0, 17, 120, 359);
    still_forward.recover(0, 17, 359);
    still_forward.expect("walk", "missing_walk");
    walk.air(4, 50);
    walk.recover();
    walk.expect("walk", "missing_walk");

    Course ordinary_then_trot;
    ordinary_then_trot.ground(0, 15, 170, 0);
    ordinary_then_trot.ground(0, 16, 10, 0, TOOIE_MOVE_TROT);
    ordinary_then_trot.recover(0, 16);
    ordinary_then_trot.expect("trot", "missing_trot");
}

// A short synthetic version of the two village tapes. A transition to an
// exit animation is visible before membership ends in either mode.
Course trot_route(bool toggle) {
    Course route;
    route.start.pad_responded = 1;
    unsigned held = 0;
    auto update = [&](unsigned buttons, int stick, unsigned state, bool trotting, float z, float speed) {
        route.ground(0, z, speed, 0, trotting ? TOOIE_MOVE_TROT : 0);
        auto& s = route.rows.back().player;
        s.pad_current = s.pad_raw_buttons = buttons;
        s.pad_pressed = buttons & ~held;
        s.pad_released = held & ~buttons;
        s.pad_y = stick;
        s.state = state;
        held = buttons;
    };
    constexpr unsigned z = 0x2000, c_left = 0x0002;
    update(z, 0, 7, false, 0, 0);
    update(z | c_left, 0, 20, true, 0, 0);
    if (toggle) update(0, 0, 20, true, 0, 0);
    update(toggle ? 0 : z, 41, 22, true, 0, 0);
    update(toggle ? 0 : z, 41, 22, true, 12, 200);
    if (toggle) {
        update(0, 0, 22, true, 14, 40);
        update(0, 0, 21, true, 15, 0);
        update(z, 0, 23, true, 15, 0);
    }
    update(0, 0, 23, true, 15, 0);
    for (int i = 0; i < 5; ++i) update(0, 0, 1, false, 15, 0);
    return route;
}

void trot_controls() {
    const auto hold = trot_route(false);
    const auto toggle = trot_route(true);
    hold.expect("trot", "ok");
    toggle.expect("trot", "ok", true);
    hold.expect("trot", "missing_trot", true);
    toggle.expect("trot", "missing_trot");

    auto wrong = hold;
    wrong.rows[1].player.pad_pressed = 0; // No C-left edge.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows[4].player.pad_released = 0; // No Z release.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows[3].player.grounded = 0;
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows[3].player.position[2] = hold.start.position[2]; // Drift only after releasing Z.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    for (auto& row : wrong.rows) row.player.move_flags = 0; // Ordinary walking.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    auto early_exit = hold.rows[3];
    early_exit.player.state = 23;
    wrong.rows.insert(wrong.rows.begin() + 4, early_exit);
    for (size_t i = 4; i < wrong.rows.size(); ++i) ++wrong.rows[i].player.update;
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows[4].player.state = 22; // Stayed in the family but did not exit on Z release.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows[3].player.state = 20; // Only the entry animation displaced the player.
    wrong.expect("trot", "missing_trot");
    wrong = hold;
    wrong.rows.back().player.move_flags = TOOIE_MOVE_TROT; // Reentry while settling.
    wrong.expect("trot", "missing_trot");
    wrong = toggle;
    wrong.rows[2].player.pad_released = 2; // Only C-left was released.
    wrong.expect("trot", "missing_trot", true);
    wrong = toggle;
    wrong.rows[5].player.move_flags = 0; // Left Trot before second Z.
    wrong.expect("trot", "missing_trot", true);
    wrong = toggle;
    wrong.rows[7].player.state = 22; // A change unrelated to the exit cannot qualify.
    wrong.expect("trot", "missing_trot", true);
    wrong = toggle;
    wrong.rows[7].player.pad_pressed = 0;
    wrong.expect("trot", "missing_trot", true);
    wrong = toggle;
    wrong.rows[7].player.state = wrong.rows[6].player.state; // No response until second release.
    wrong.expect("trot", "missing_trot", true);
    wrong = toggle;
    wrong.rows[7].player.pad_current = wrong.rows[7].player.pad_raw_buttons = 0;
    wrong.rows[7].player.pad_pressed = wrong.rows[8].player.pad_released = 0;
    wrong.expect("trot", "missing_trot", true);
}
}

int main() {
    roundtrip_controls();
    controller_delivery();
    egg_controls();
    camera_actions();
    setup_and_continuity();
    jump_and_special_moves();
    walk_and_trot();
    trot_controls();
}
