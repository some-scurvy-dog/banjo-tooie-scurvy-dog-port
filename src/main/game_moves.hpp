#pragma once
#include "input.hpp"
#include "../../include/player_details.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <string_view>

namespace baseline::game_test {
using Sample = TooiePlayerDetails;

// Ordinals describe the most recent port callback. Tooie may consume a retained
// pad, so an ordinal is not the identity of a consumed game edge.
struct Record {
    uint64_t read;
    unsigned step;
    Sample player;
    bool invalidated = false; // Explicit null observer callback, not a rejected numeric sample.
};

inline float distance_xz(const Sample& a, const Sample& b) {
    return std::hypot(a.position[0] - b.position[0], a.position[2] - b.position[2]);
}

inline float horizontal_speed(const Sample& s) {
    return std::hypot(s.velocity[0], s.velocity[2]);
}

inline float heading_change(float a, float b) {
    return std::abs(std::remainder(a - b, 360.0f));
}

inline bool resting(const Sample& sample) {
    // A grounded player has a small downward contact velocity (-1).
    return sample.grounded && std::abs(sample.velocity[1]) <= 1.0f && horizontal_speed(sample) < 1.0f;
}

// The initial supported course is the ordinary Jinjo Village save entrance.
// Small rounding differences are allowed, never a different spawn or heading.
inline bool village_start(const Sample& s) {
    return s.map == 0x142 && s.slot == 0 && s.form == 1 && s.controller_port == 0 && s.state == 1 &&
        resting(s) && std::abs(s.position[0] + 8119) <= 2 && std::abs(s.position[1] + 967.23f) <= 2 &&
        std::abs(s.position[2] + 1034) <= 2 && heading_change(s.facing, 0) <= 2;
}

// This guest serial is global to controlled updates, including new map
// arrivals. An explicit invalidation consumes no update and zero is reserved.
inline uint32_t next_update(uint32_t current) {
    return current == UINT32_MAX ? 1u : current + 1u;
}

inline bool follows(const Sample& prior, const Sample& next) {
    return prior.map == next.map && prior.slot == next.slot && prior.world_revision == next.world_revision &&
        prior.player_lifetime == next.player_lifetime && prior.form == next.form && next.controller_port == 0 &&
        next.update == next_update(prior.update);
}

// The controller updates and the host callbacks can have different cadences.
// Compare the ordered changes that reached the guest, not the duration of a
// button in updates. The game supplies the signed stick bytes. Only direction
// is compared here because the runtime applies the N64 stick geometry.
struct Pad {
    unsigned buttons;
    int x, y;
    // Host-filtered companion axes are copied as floats without N64 geometry.
    float rx, ry;
    bool operator==(const Pad&) const = default;
};

inline int direction(float v) { return (v > 0) - (v < 0); }

inline bool matched_controls(const Sample& start, std::span<const input::State> callbacks,
                             std::span<const Record> action, bool roundtrip = false) {
    if (!start.pad_responded || start.pad_current || start.pad_raw_buttons || start.pad_x || start.pad_y)
        return false;
    Pad last{};
    std::size_t index{};
    unsigned transitions = 0;
    auto skip_unchanged = [&] {
        while (index < callbacks.size()) {
            const auto& state = callbacks[index];
            if (Pad{state.buttons, direction(state.x), direction(state.y), state.rx, state.ry} != last) break;
            ++index;
        }
    };
    skip_unchanged();
    for (const auto& row : action) {
        const auto& s = row.player;
        if (row.invalidated) {
            if (!roundtrip || s.update || ++transitions > 2) return false;
            continue; // Keep the preceding real pad for the next edge comparison.
        }
        if (!s.pad_responded || s.pad_raw_buttons != s.pad_current) return false;
        const Pad observed{s.pad_current, direction(s.pad_x), direction(s.pad_y),
                           s.camera.stick_x, s.camera.stick_y};
        if (observed == last) continue;
        if (index == callbacks.size()) return false;
        const auto& wanted = callbacks[index];
        if (observed != Pad{wanted.buttons, direction(wanted.x), direction(wanted.y), wanted.rx, wanted.ry}) return false;
        if (s.pad_pressed != (observed.buttons & ~last.buttons) ||
            s.pad_released != (last.buttons & ~observed.buttons)) return false;
        last = observed;
        skip_unchanged();
    }
    return index == callbacks.size() && (!roundtrip || transitions == 2);
}

// On the village floor the ground pound has a second airborne phase.
// Contact and rebound stay in the committed Beak Buster state. A second
// ordinary jump, or a dip after leaving that state, is a different action.
inline bool buster_sequence(std::span<const Record> action, const Sample& start) {
    enum class Phase { ready, jumped, diving, hit, rebounding, descending, landed };
    Phase phase = Phase::ready;
    float prior_y = start.position[1];
    for (const auto& row : action) {
        const auto& s = row.player;
        const bool buster = s.move_flags == TOOIE_MOVE_BUSTER;
        if (s.move_flags && !buster) return false;
        const float y = s.position[1];
        const bool up = y > prior_y && s.velocity[1] > 0;
        const bool down = y < prior_y && s.velocity[1] < 0;
        switch (phase) {
        case Phase::ready:
            if (buster) return false;
            if (!s.grounded && up) phase = Phase::jumped;
            break;
        case Phase::jumped:
            if (s.grounded) return false;
            if (buster && down) phase = Phase::diving;
            break;
        case Phase::diving:
            if (!buster) return false;
            if (s.grounded) phase = Phase::hit;
            break;
        case Phase::hit:
            if (!buster) return false;
            if (!s.grounded && up) phase = Phase::rebounding;
            break;
        case Phase::rebounding:
            if (!buster || s.grounded) return false;
            if (down) phase = Phase::descending;
            break;
        case Phase::descending:
            if (s.grounded) phase = Phase::landed;
            else if (!buster || up) return false;
            break;
        case Phase::landed:
            if (!s.grounded) return false;
            break;
        }
        prior_y = y;
    }
    return phase == Phase::landed && action.back().player.move_flags == 0;
}

inline bool jump_sequence(std::span<const Record> action, const Sample& start, std::string_view kind) {
    bool rising = false, falling = false, landed = false, flip = false;
    float prior_y = start.position[1];
    for (const auto& row : action) {
        const auto& s = row.player;
        const float y = s.position[1];
        if (kind == "jump" && s.move_flags) return false;
        if (s.move_flags & TOOIE_MOVE_TROT) return false;
        if (s.move_flags & TOOIE_MOVE_BUSTER) return false;
        if ((s.move_flags & TOOIE_MOVE_FLAP_FLIP) && kind != "flip") return false;
        if (!s.grounded) {
            if (landed) return false; // One takeoff and one landing.
            if (s.move_flags & TOOIE_MOVE_FLAP_FLIP) flip = true;
            if (s.velocity[1] > 0 && y > prior_y && y > start.position[1] + 1.0f) rising = true;
            if (rising && y < prior_y && s.velocity[1] < 0) {
                falling = true;
            }
        } else if (rising) {
            if (!falling) return false;
            landed = true;
        }
        prior_y = y;
    }
    if (!landed) return false;
    return kind == "flip" ? flip : !flip;
}

inline bool walk_sequence(std::span<const Record> action, const Sample& start) {
    // Forward, brake, turn and stop. A change of facing alone is not movement.
    const Sample* stopped = nullptr;
    bool moved = false, turned = false;
    for (const auto& row : action) {
        const auto& s = row.player;
        if (!s.grounded || s.move_flags) return false;
        if (!stopped) {
            if (horizontal_speed(s) > 1 && distance_xz(start, s) > 5) moved = true;
            if (moved && resting(s)) stopped = &s;
        } else if (horizontal_speed(s) > 1 && distance_xz(*stopped, s) > 5 &&
                   heading_change(stopped->facing, s.facing) > 30) {
            turned = true;
        }
    }
    return turned;
}

// The QA option selects the expected course. The controlled guest supplies
// committed family membership, pad edges and displacement independently.
// A retained pad may be seen on several updates, so check edges at changes.
inline bool trot_sequence(std::span<const Record> action, const Sample& start, bool toggle) {
    constexpr unsigned z = 0x2000, c_left = 0x0002;
    // Flat village route. Require the observed walking, idle and exit
    // states as well as the independent guest family classification.
    constexpr unsigned trot_idle = 21, trot_walk = 22, trot_exit = 23;
    if (start.pad_current || start.move_flags) return false;
    unsigned held = 0;
    for (const auto& row : action) {
        const auto& s = row.player;
        if (!s.grounded || !s.pad_responded || s.pad_raw_buttons != s.pad_current ||
            s.pad_x || s.pad_y < 0 || (s.move_flags && s.move_flags != TOOIE_MOVE_TROT)) return false;
        if (s.pad_current != held) {
            if (s.pad_pressed != (s.pad_current & ~held) || s.pad_released != (held & ~s.pad_current))
                return false;
            held = s.pad_current;
        }
    }
    // Consume runs of actual guest input, not a prescribed number of updates.
    auto take = [&](unsigned buttons, bool forward = false) {
        std::size_t count = 0;
        while (count < action.size()) {
            const auto& s = action[count].player;
            if (s.pad_current != buttons || (s.pad_y > 0) != forward) break;
            ++count;
        }
        const auto rows = action.first(count);
        action = action.subspan(count);
        return rows;
    };
    auto in_trot = [](const Record& row) { return row.player.move_flags == TOOIE_MOVE_TROT; };
    auto committed = [&](std::span<const Record> rows) {
        return !rows.empty() && std::all_of(rows.begin(), rows.end(), in_trot);
    };

    const auto idle = take(0);
    const auto crouch = take(z);
    const auto enter = take(z | c_left);
    if (crouch.empty() || enter.empty() || std::any_of(idle.begin(), idle.end(), in_trot) ||
        std::any_of(crouch.begin(), crouch.end(), in_trot)) return false;
    const auto first = std::find_if(enter.begin(), enter.end(), in_trot);
    if (first == enter.end() || !std::all_of(first, enter.end(), in_trot)) return false;

    // Toggle releases Z before travel and stays committed while braking.
    // Hold travels with Z down and releases it to begin its exit.
    if (toggle && !committed(take(0))) return false;
    const auto travel = take(toggle ? 0 : z, true);
    if (!committed(travel) || travel.back().player.state != trot_walk) return false;
    const auto& origin = travel.front().player;
    const bool moved = std::any_of(travel.begin(), travel.end(), [&](const Record& row) {
        return row.player.state == trot_walk && horizontal_speed(row.player) > 1 &&
            row.player.position[2] - origin.position[2] > 5;
    });
    if (!moved) return false;

    bool exited = false;
    auto exit_progress = [&](std::span<const Record> rows) {
        for (const auto& row : rows) {
            if (!in_trot(row)) exited = true;
            else if (exited) return false;
        }
        return true;
    };
    if (toggle) {
        const auto brake = take(0);
        if (!committed(brake) || brake.back().player.state != trot_idle || !resting(brake.back().player))
            return false;
        const auto press = take(z);
        if (press.empty() || press.front().player.state != trot_exit || !in_trot(press.front()) ||
            !exit_progress(press)) return false;
    }
    const auto recovery = take(0);
    if (!toggle && (recovery.empty() || recovery.front().player.state != trot_exit ||
                    !in_trot(recovery.front()))) return false;
    if (!action.empty() || recovery.size() < 5 || !exit_progress(recovery)) return false;
    return std::all_of(recovery.end() - 5, recovery.end(), [&](const Record& row) {
        const auto& s = row.player;
        return !in_trot(row) && s.state == start.state && resting(s) && distance_xz(s, recovery.back().player) <= 1;
    });
}

// BK ec859632 camera_and_axis_inversion_patches.c:240-286,289-353,497-545
// separates orbit, analog zoom and digital zoom. Tooie's pivot can be
// terrain-locked. Observe the actual enabled child and its outputs, never
// the mode number, the rendered picture or a host read as a consumed edge.
inline bool pivot_sample(const TooieCameraSample& c) {
    constexpr unsigned required = TOOIE_CAMERA_WRAPPER | TOOIE_CAMERA_MODE2 | TOOIE_CAMERA_LINKED |
        TOOIE_CAMERA_ENABLED | TOOIE_CAMERA_ROW | TOOIE_CAMERA_CALLBACK | TOOIE_CAMERA_PIVOT |
        TOOIE_CAMERA_DISTANCE | TOOIE_CAMERA_ZOOM;
    return (c.flags & required) == required && !(c.flags & (TOOIE_CAMERA_SKIP | TOOIE_CAMERA_FIRST)) &&
        c.gate && c.stick_available && std::isfinite(c.angles[1]) &&
        std::isfinite(c.eye[0]) && std::isfinite(c.eye[1]) && std::isfinite(c.eye[2]) &&
        c.distance_low > 0 && c.distance_low <= c.distance_high && std::isfinite(c.distance_high);
}

inline float relative_eye_change(const Sample& a, const Sample& b) {
    auto delta = [&](int i) {
        return (b.camera.eye[i] - b.position[i]) - (a.camera.eye[i] - a.position[i]);
    };
    return std::hypot(delta(0), delta(1), delta(2));
}

// For this stationary village view, pitching the eye up can move it a
// considerable distance while leaving it just as close to the player.
inline bool zoom_changed_distance(const Sample& before, const Sample& after, float sign) {
    const auto horizontal = [](const Sample& s) {
        return std::hypot(s.camera.eye[0] - s.position[0], s.camera.eye[2] - s.position[2]);
    };
    const auto radius = [&](const Sample& s) {
        return std::hypot(horizontal(s), s.camera.eye[1] - s.position[1]);
    };
    return (after.camera.distance_low - before.camera.distance_low) * sign > 5 &&
           (after.camera.distance_high - before.camera.distance_high) * sign > 5 &&
           (horizontal(after) - horizontal(before)) * sign > 5 &&
           (radius(after) - radius(before)) * sign > 5;
}

inline const char* camera_sequence(bool field, const Sample& start, std::span<const Record> action) {
    // Match guest-observed controls in order. Each press is followed by a
    // neutral dwell, allowing the original update and damping to take effect.
    const Pad forward{0, 0, 1, 0, 0}, right{0, 0, 0, 1, 0}, left{0, 0, 0, -1, 0};
    const Pad center{0x10, 0, 0, 0, 0}, farther{0, 0, 0, 0, -1}, nearer{0, 0, 0, 0, 1};
    const Pad conflict{1, 0, 0, -1, 0}, down{4, 0, 0, 0, 0};
    const Pad field_cues[] = {forward, right, center, nearer, farther, nearer, down};
    const Pad orbit_cues[] = {right, left, center, farther, nearer, conflict};
    const std::span<const Pad> cues = field ? std::span<const Pad>(field_cues) : std::span<const Pad>(orbit_cues);
    const char* missing = field ? "missing_zoom" : "missing_orbit";
    if (!pivot_sample(start.camera) || !(start.camera.flags & TOOIE_CAMERA_FORCED_ZOOM) ||
        start.camera.stick_x || start.camera.stick_y) return "wrong_start";
    for (const auto& row : action) {
        if (!pivot_sample(row.player.camera)) return "camera_unavailable";
        if (!row.player.grounded || row.player.move_flags) return missing;
    }
    auto controls = [](const Sample& s) {
        return Pad{s.pad_current, direction(s.pad_x), direction(s.pad_y),
                   float(direction(s.camera.stick_x)), float(direction(s.camera.stick_y))};
    };
    const Sample* anchor = &start;
    std::size_t i = 0;
    while (i < action.size() && controls(action[i].player) == Pad{}) {
        if (!village_start(action[i].player)) return "wrong_start";
        ++i;
    }
    for (const auto& cue : cues) {
        const auto begin = i;
        while (i < action.size() && controls(action[i].player) == cue) ++i;
        if (begin == i) return "pad_mismatch";
        const auto release = i;
        while (i < action.size() && controls(action[i].player) == Pad{}) ++i;
        if (i - release < 5) return "missing_recovery";
        const auto& before = begin ? action[begin - 1].player : start;
        const auto& after = action[i - 1].player;
        const auto& a = before.camera;
        const auto& b = after.camera;
        if (cue == forward) {
            // Travel must leave the forced entrance and finish braking.
            const auto& walking = action[release - 1].player;
            if (walking.position[2] - start.position[2] <= 5 || horizontal_speed(walking) <= 1 ||
                after.position[2] - start.position[2] <= 5 || (b.flags & TOOIE_CAMERA_FORCED_ZOOM) ||
                !resting(after)) return missing;
            anchor = &after;
            continue;
        }
        float turn = 0;
        float last = a.angles[1];
        for (auto j = begin; j < i; ++j) {
            const auto& s = action[j].player;
            const auto& c = s.camera;
            if (!resting(s) || distance_xz(*anchor, s) > 1 || std::abs(anchor->position[1] - s.position[1]) > 1)
                return missing;
            if (bool(c.flags & TOOIE_CAMERA_FORCED_ZOOM) == field ||
                (cue != down && c.zoom != anchor->camera.zoom)) return missing;
            if (!field && (std::abs(c.distance_high - start.camera.distance_high) > 1 ||
                           std::abs(c.distance_low - start.camera.distance_low) > 1)) return missing;
            turn += std::remainder(c.angles[1] - last, 360.0f);
            last = c.angles[1];
        }
        // A real turn must clear angular noise and also move the eye relative
        // to the player. Only the tail of the neutral interval must be steady.
        if (cue == right || cue == left || cue == conflict) {
            const float sign = cue == left ? -1.0f : 1.0f; // C-right wins the conflict.
            if (turn * sign <= 2 || relative_eye_change(before, after) <= 5) return missing;
        }
        for (auto j = i - 5; j < i; ++j)
            if (heading_change(action[j].player.camera.angles[1], b.angles[1]) > 1) return missing;
        // R can be a no-op. Never assume it forces a particular yaw.
        if (cue == center && heading_change(b.angles[1], start.camera.angles[1]) >
                             heading_change(a.angles[1], start.camera.angles[1]) + 2) return missing;
        if (field && (cue == farther || cue == nearer || cue == down)) {
            const float sign = cue == nearer ? -1.0f : 1.0f;
            if (!zoom_changed_distance(before, after, sign)) return missing;
            if (cue == down && b.zoom == a.zoom) return missing;
        }
    }
    return i == action.size() ? "ok" : "pad_mismatch";
}

// Ordinary blue egg. The controlled move, the inventory and the HUD are
// separate facts. The D1 counter can already be on screen before the shot.
inline const char* egg_sequence(const Sample& start, std::span<const Record> action, bool shoot) {
    constexpr unsigned z = 0x2000, c_up = 8;
    constexpr unsigned crouch = 7, forward = 9, rear = 10;
    if (!start.egg_valid || start.egg_type != 1 || !start.blue_eggs) return "inventory_unavailable";
    const char* missed = shoot ? "missing_egg" : "crouch_mismatch";
    bool crouched = false, triggered = false, firing = false, spent = false;
    unsigned previous = 0;
    for (const auto& row : action) {
        const auto& s = row.player;
        if (!s.egg_valid || s.egg_type != 1) return "inventory_unavailable";
        if (!s.pad_responded || s.pad_current != s.pad_raw_buttons || s.pad_x || s.pad_y ||
            (s.pad_current & ~(z | c_up))) return "pad_mismatch";
        if (!s.grounded || s.move_flags || s.state == rear) return missed;
        if (s.state == crouch && s.pad_current == z) crouched = true;
        if (s.pad_current & c_up) {
            if (!shoot || !crouched || !(s.pad_current & z)) return "pad_mismatch";
            if (!(previous & c_up)) {
                if (triggered || !(s.pad_pressed & c_up)) return "pad_mismatch";
                triggered = true;
            }
        }
        previous = s.pad_current;
        if (s.state == forward) {
            if (!triggered || (spent && !firing)) return missed;
            firing = true;
        } else if (firing) {
            if (!spent) return missed;
            firing = false;
        }
        if (s.blue_eggs != start.blue_eggs) {
            if ((!firing && !spent) || s.blue_eggs != start.blue_eggs - 1) return missed;
            spent = true;
        } else if (spent) {
            return missed;
        }
    }
    if (previous || shoot != triggered) return "pad_mismatch";
    if (!crouched || action.back().player.state != start.state || spent != shoot) return missed;
    return "ok";
}

// Village -> Spiral Mountain -> village, then walk away from the exit.
// Loading can move the player automatically. Only a fresh stick action
// after settled control can earn movement, never an entrance animation.
inline const char* roundtrip_sequence(const Sample& start, std::span<const Record> action) {
    const Sample* prior = &start;
    unsigned leg = 0, settled = 5; // The starting gate already established rest.
    bool arriving = false, pressed = false, moved = false;
    float origin_z = start.position[2];
    int previous_y = 0;
    for (const auto& row : action) {
        const auto& s = row.player;
        if (row.invalidated) {
            if (s.update || arriving || leg == 2 || !moved) return "discontinuity";
            ++leg;
            arriving = true;
            pressed = moved = false;
            settled = 0;
            continue;
        }
        if (!s.update || s.slot != start.slot || s.controller_port || s.form != start.form ||
            s.map != (leg == 1 ? 0xAFu : 0x142u)) return "discontinuity";
        if (arriving) {
            if (s.update != next_update(prior->update) || !s.world_revision || !s.player_lifetime ||
                s.world_revision == prior->world_revision ||
                s.player_lifetime == prior->player_lifetime || s.world_revision == start.world_revision ||
                s.player_lifetime == start.player_lifetime) return "discontinuity";
        } else if (!follows(*prior, s)) return "discontinuity";

        if (!s.pad_responded || s.pad_raw_buttons || s.pad_current || s.pad_pressed || s.pad_released ||
            s.pad_x || s.camera.stick_x || s.camera.stick_y) return "pad_mismatch";
        // State 152 carries the player through the tunnel, briefly off the ground.
        if (s.state != 152 && (!s.grounded || (s.state != 1 && s.state != 4) || s.move_flags))
            return "unexpected_motion";
        const int y = direction(s.pad_y);
        if (y && y != previous_y) {
            if (pressed || previous_y || y != (leg == 2 ? 1 : -1)) return "pad_mismatch";
            if (settled < 5) return "unsettled_departure";
            pressed = true;
            origin_z = prior->position[2];
        }
        // The camera faces the opposite direction at Spiral Mountain.
        const int forward = leg == 0 ? -1 : 1;
        if (pressed && y && s.state == 4 &&
            forward * s.velocity[2] > 1 && forward * (s.position[2] - origin_z) > 5) moved = true;
        bool stable = !arriving && !y && s.state == 1 && resting(s) &&
            distance_xz(*prior, s) <= 0.25f && std::abs(s.position[1] - prior->position[1]) <= 0.25f;
        settled = stable ? settled + 1 : 0;
        arriving = false;
        previous_y = y;
        prior = &s;
    }
    if (leg != 2 || arriving || !moved) return "missing_roundtrip";
    return settled >= 5 ? "ok" : "missing_recovery";
}

// Evaluate only the fixed action and recovery. Extra checkpoint time cannot
// rescue a missed deadline. Negative controls go through exactly this path.
inline const char* evaluate(std::string_view kind, const Sample& start, std::span<const Record> action,
                            bool toggle_trot = false) {
    if (!village_start(start)) return "wrong_start";
    if (action.empty()) return "no_action";
    if (kind == "roundtrip") return roundtrip_sequence(start, action);
    const Sample* prior = &start;
    unsigned settled = 0;
    for (const auto& row : action) {
        if (!follows(*prior, row.player)) return "discontinuity";
        prior = &row.player;
        settled = resting(*prior) ? settled + 1 : 0;
    }
    if (settled < 5) return "missing_recovery";
    if (kind == "orbit" || kind == "zoom") return camera_sequence(kind == "zoom", start, action);
    if (kind == "egg" || kind == "crouch") return egg_sequence(start, action, kind == "egg");
    if (kind == "neutral") {
        for (const auto& row : action) {
            const auto& s = row.player;
            if (!resting(s) || distance_xz(s, start) > 1 || std::abs(s.position[1] - start.position[1]) > 1)
                return "not_stationary";
        }
        return "ok";
    }
    if (kind == "walk") return walk_sequence(action, start) ? "ok" : "missing_walk";
    if (kind == "trot") return trot_sequence(action, start, toggle_trot) ? "ok" : "missing_trot";
    if (kind == "flip") return jump_sequence(action, start, kind) ? "ok" : "missing_flip";
    if (kind == "buster") return buster_sequence(action, start) ? "ok" : "missing_buster";
    if (kind == "jump") return jump_sequence(action, start, kind) ? "ok" : "missing_jump";
    return "unqualified";
}
}
