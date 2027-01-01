#include "game_test.hpp"
#include "game_moves.hpp"
#include "details_sample.hpp"
#include "details_present.hpp"
#include "frontend_input_preference.hpp"

#include <array>
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>

namespace baseline::game_test {
namespace {
using Clock = std::chrono::steady_clock;

bool usable(const Sample& sample) {
    for (unsigned axis = 0; axis < 3; ++axis) {
        if (!std::isfinite(sample.position[axis]) || !std::isfinite(sample.velocity[axis])) return false;
    }
    return std::isfinite(sample.facing) && std::isfinite(sample.target);
}

// Only created for an explicit QA case. No I/O, allocations or guest memory
// reads in either callback. A serial associates two observations in time,
// without assuming one controller poll per player update.
struct Run {
    Run(std::string_view name, bool toggle_trot, bool show_details)
        : name(name), toggle_trot(toggle_trot), show_details(show_details) {
        records.reserve(65536);
    }
    std::string name;
    const bool toggle_trot, show_details;
    std::mutex mutex;
    std::vector<Record> records;
    Clock::time_point latest{};
    Clock::time_point action_start{};
    uint64_t first_present{}, action_presents{}, action_us{};
    uint64_t reads{};
    std::array<input::State, 64> delivered_states{};
    std::array<uint64_t, 64> counts{};
    unsigned first_step{};
    bool delivery_error{};
    unsigned current_step{}, steady{};
    const input::Step* prior_step{};
    std::size_t first_action{}, after_action{};
    bool qualified{}, gap{}, scored{};
    bool measured{}, ended{}, complete{}, overflow{};

    void observe(const Sample* sample) {
        if (ended || scored || overflow) return;
        if (records.size() == records.capacity()) {
            overflow = true;
            steady = 0;
            return;
        }
        if (!sample || !usable(*sample)) {
            steady = 0;
            if (sample && measured && name == "roundtrip") gap = true;
            if (!records.empty() && records.back().player.update)
                records.push_back({reads, current_step, {}, !sample});
            return;
        }
        const auto now = Clock::now();
        const bool entering = name == "roundtrip" && !records.empty() && records.back().invalidated;
        if (measured && !entering && now - latest > std::chrono::milliseconds(500)) gap = true;
        if (records.empty() || !follows(records.back().player, *sample) ||
                now - latest > std::chrono::milliseconds(500)) steady = 0;
        latest = now;
        if (steady && (distance_xz(records.back().player, *sample) > 0.25f ||
                std::abs(records.back().player.position[1] - sample->position[1]) > 0.25f)) steady = 0;
        steady = village_start(*sample) ? steady + 1 : 0;
        records.push_back({reads, current_step, *sample});
    }

    bool ready() const {
        return steady >= 8 && Clock::now() - latest <= std::chrono::milliseconds(500);
    }

    void read(const input::Step& step, input::State state) {
        if (&step != prior_step) {
            ++current_step;
            prior_step = &step;
            if (!measured && step.read_count) {
                first_action = records.size();
                first_step = current_step;
                action_start = Clock::now();
                first_present = host::details::successful_presents();
                qualified = ready();
                measured = true;
                // Use the same host request as F3. Visibility and input
                // acceptance remain with the SDL owner on its next tick.
                if (qualified && show_details) tooie::input::post_diagnostics_toggle();
            }
            if (measured && step.kind == "checkpoint") {
                scored = true;
                after_action = records.size();
                action_presents = host::details::successful_presents() - first_present;
                action_us = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - action_start).count();
                if (Clock::now() - latest > std::chrono::milliseconds(500)) gap = true;
            }
        }
        if (!current_step || current_step > counts.size() || state.buttons != step.state.buttons ||
                state.x != step.state.x || state.y != step.state.y ||
                state.rx != step.state.rx || state.ry != step.state.ry) {
            delivery_error = true;
            return;
        }
        delivered_states[current_step - 1] = state;
        ++counts[current_step - 1];
        ++reads;
    }

    const char* result() const {
        if (!ended || !complete) return "incomplete";
        if (overflow) return "sample_limit";
        if (delivery_error) return "wrong_delivery";
        if (records.empty()) return "no_player";
        if (name == "observe") return "ok";
        if (!measured || !scored || !first_action || first_action >= after_action) return "no_action";
        if (!qualified) return "wrong_start";
        if (gap) return "discontinuity";
        const auto action = std::span(records).subspan(first_action, after_action - first_action);
        const auto& start = records[first_action - 1].player;
        auto verdict = evaluate(name, start, action, toggle_trot);
        if (std::string_view(verdict) == "discontinuity") return verdict;
        const auto inputs = std::span(delivered_states).subspan(first_step - 1, current_step - first_step);
        if (!matched_controls(start, inputs, action, name == "roundtrip")) return "pad_mismatch";
        if (name == "jump" && inputs.size() && std::none_of(inputs.begin(), inputs.end(),
                [](const input::State& pad) { return pad.nonneutral(); }) &&
                std::string_view(evaluate("neutral", start, action)) != "ok")
            return "control_moved";
        return verdict;
    }

    void report() const {
        for (unsigned i = 0; i < counts.size() && counts[i]; ++i) {
            const auto& state = delivered_states[i];
            char camera[64] = {};
            if (state.rx || state.ry)
                std::snprintf(camera, sizeof(camera), " rx=%.9g ry=%.9g", state.rx, state.ry);
            std::fprintf(stderr, "baseline game-pad step=%u reads=%llu buttons=%04x x=%.9g y=%.9g%s\n",
                i, static_cast<unsigned long long>(counts[i]), unsigned(state.buttons), state.x, state.y, camera);
        }
        for (const auto& row : records) {
            const auto& p = row.player;
            const auto& c = p.camera;
            std::fprintf(stderr,
                "baseline game-sample read=%llu step=%u update=%u world=%u life=%u map=%u slot=%u "
                "state=%u form=%u ground=%u moves=%u x=%.9g y=%.9g z=%.9g vx=%.9g vy=%.9g vz=%.9g yaw=%.9g target=%.9g "
                "responded=%u raw=%u current=%u pressed=%u released=%u sx=%d sy=%d "
                "camera=%u mode=%d zoom=%u gate=%d eye_x=%.9g eye_y=%.9g eye_z=%.9g "
                "camera_pitch=%.9g camera_yaw=%.9g camera_roll=%.9g desired=%.9g operand=%.9g low=%.9g high=%.9g "
                "stick=%u rx=%.9g ry=%.9g egg_valid=%u egg_type=%u blue_eggs=%u blue_hud_draws=%u\n",
                static_cast<unsigned long long>(row.read), row.step, p.update, p.world_revision,
                p.player_lifetime, p.map, p.slot, p.state, p.form, p.grounded, p.move_flags, p.position[0],
                p.position[1], p.position[2], p.velocity[0], p.velocity[1], p.velocity[2], p.facing, p.target,
                p.pad_responded, p.pad_raw_buttons, p.pad_current, p.pad_pressed, p.pad_released, p.pad_x, p.pad_y,
                c.flags, c.mode, c.zoom, c.gate, c.eye[0], c.eye[1], c.eye[2], c.angles[0], c.angles[1],
                c.angles[2], c.desired_yaw, c.yaw_operand, c.distance_low, c.distance_high,
                c.stick_available, c.stick_x, c.stick_y,
                p.egg_valid, p.egg_type, p.blue_eggs, p.blue_hud_draws);
        }
        const auto reason = result();
        std::fprintf(stderr, "baseline game-test case=%s result=%s reason=%s reads=%llu samples=%zu action=%zu "
            "action_us=%llu action_presents=%llu\n",
            name.c_str(), std::string_view(reason) == "ok" ? "pass" : "fail", reason,
            static_cast<unsigned long long>(reads), records.size(), first_action,
            static_cast<unsigned long long>(action_us), static_cast<unsigned long long>(action_presents));
        std::fflush(stderr);
    }
};

// Main publishes this owner before creating workers and clears it after join.
std::unique_ptr<Run> run;
void observe(const Sample* sample) noexcept {
    std::lock_guard lock(run->mutex);
    run->observe(sample);
}
}

void begin(std::string_view name, bool toggle_trot, bool show_details) {
    if (name.empty()) return;
    run = std::make_unique<Run>(name, toggle_trot, show_details);
    host::details::set_game_observer(observe);
}

void validate(const input::Plan& plan) {
    if (!run && plan.camera_script)
        throw std::runtime_error("Right-stick steps require an explicit --game-test.");
    bool gated = false, measured = false;
    for (const auto& step : plan.steps) {
        if (step.kind == "await_ready") {
            if (!run || gated || measured) throw std::runtime_error("Expected one game readiness gate before the action.");
            gated = true;
        }
        if (step.read_count) {
            if (run && run->name != "observe" && !gated)
                throw std::runtime_error("Use await_ready before measured input.");
            measured = true;
        } else if (gated && step.kind != "await_ready" && step.kind != "checkpoint") {
            throw std::runtime_error("Only exact read counts are allowed after await_ready.");
        }
    }
    if (run && run->name != "observe" && (!gated || !measured || plan.steps.size() < 3 ||
            plan.steps[plan.steps.size() - 2].kind != "neutral"))
        throw std::runtime_error("Game tests require await_ready, a fixed action and neutral recovery before checkpoint.");
}

bool ready() noexcept {
    if (!run) return false;
    std::lock_guard lock(run->mutex);
    return run->ready();
}

void delivered(const input::Step* step, input::State state) noexcept {
    if (!run || !step) return;
    std::lock_guard lock(run->mutex);
    run->read(*step, state);
}

void end_script(bool completed) noexcept {
    if (!run) return;
    std::lock_guard lock(run->mutex);
    run->complete = completed;
    run->ended = true;
}

void finish() {
    if (!run) return;
    host::details::set_game_observer(nullptr);
    run->report();
    run.reset();
}
}
