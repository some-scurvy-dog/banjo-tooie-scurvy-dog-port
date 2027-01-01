#include "details_sample.hpp"
#include "../../include/frame_report.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>

namespace baseline::host::details {
namespace {
std::mutex mutex;
std::atomic<uint32_t> demand{};
uint32_t generation_serial{};
bool showing{};
GameObserver game_observer{};
uint32_t observed_map{}, observed_slot{};
Snapshot latest;
uint64_t revision{};
Clock::time_point rate_start;
unsigned intervals{};
constexpr auto maximum_age = std::chrono::milliseconds(500);

// Display history only. One observation per controlled update, independent
// of how many times the renderer presents it. Contact does not identify water.
struct {
    bool anchored;
    double start, peak;
} air;

void invalidate() {
    air = {};
    latest = {};
    ++revision;
    intervals = 0;
}

void observe_height(const TooiePlayerDetails& sample) {
    const double y = sample.position[1];
    if (!std::isfinite(y) || sample.controller_port >= 4u) {
        air = {};
        if (latest.last_air.available) ++revision;
        latest.last_air = {};
        return;
    }
    if (!sample.grounded) {
        // Withdraw an older result even from a queued renderer snapshot.
        if (latest.last_air.available) ++revision;
        latest.last_air = {};
        if (air.anchored) air.peak = std::max(air.peak, y);
        return;
    }
    if (air.anchored && !latest.values.grounded) {
        const double peak = std::max(air.peak, y);
        latest.last_air = {true, peak - air.start, peak - y};
    }
    air = {true, y, y};
}

void update_demand() {
    const uint32_t mode = game_observer ? TOOIE_DETAILS_GAME_TEST : 0u;
    if (!showing && !game_observer) {
        demand.store(0, std::memory_order_release);
    } else if (!requested() || (requested() & TOOIE_DETAILS_GAME_TEST) != mode) {
        generation_serial = (generation_serial + 1) & ~TOOIE_DETAILS_GAME_TEST;
        if (!generation_serial) ++generation_serial;
        demand.store(generation_serial | mode, std::memory_order_release);
    }
}

bool valid(const TooiePlayerDetails& value, uint32_t generation) {
    return value.version == TOOIE_PLAYER_DETAILS_VERSION && value.bytes == sizeof(value) &&
        value.visible == generation && value.update && value.world_revision && value.player_lifetime &&
        value.map && value.map <= 0xFFFFu && value.slot < 8u && value.grounded <= 1u;
}
}

uint32_t requested() noexcept {
    return demand.load(std::memory_order_acquire);
}

void set_game_observer(GameObserver observer) {
    std::lock_guard lock(mutex);
    game_observer = observer;
    observed_map = 0;
    update_demand();
}

void set_visible(bool visible) {
    std::lock_guard lock(mutex);
    if (showing == visible) return;
    showing = visible;
    invalidate();
    update_demand();
}

static void update_display(const TooiePlayerDetails* sample, Clock::time_point received) {
    const auto& previous = latest.values;
    // The guest's next_serial reserves zero.
    const auto next = previous.update == UINT32_MAX ? 1u : previous.update + 1u;
    if (!previous.update || previous.visible != sample->visible ||
            previous.player_lifetime != sample->player_lifetime ||
            previous.world_revision != sample->world_revision || previous.slot != sample->slot ||
            previous.map != sample->map || next != sample->update ||
            previous.form != sample->form || previous.controller_port != sample->controller_port ||
            received < latest.received || received - latest.received > maximum_age) {
        invalidate();
        rate_start = received;
    } else {
        ++intervals;
        const double seconds = std::chrono::duration<double>(received - rate_start).count();
        if (seconds >= 0.5) {
            latest.updates_per_second = float(double(intervals) / seconds);
            intervals = 0;
            rate_start = received;
        }
    }
    observe_height(*sample);
    latest.received = received;
    latest.values = *sample;
    latest.revision = revision;
}

void publish(uint32_t generation, const TooiePlayerDetails* sample, Clock::time_point received) {
    GameObserver observer;
    {
        std::lock_guard lock(mutex);
        if (!generation || generation != requested()) return;
        if (sample && !valid(*sample, generation)) sample = nullptr;
        if (showing) {
            if (sample) update_display(sample, received);
            else invalidate();
        }
        observer = game_observer;
        if (!observer) return;
        // QA injects pad 0 only. F3 still displays every controlled port.
        if (sample && sample->controller_port != 0) sample = nullptr;
        observed_map = sample ? sample->map : 0;
        observed_slot = sample ? sample->slot : 0;
    }
    observer(sample);
}

void observe_frame_end(uint32_t validity, uint32_t map, uint32_t slot) {
    constexpr uint32_t both = TOOIE_FRAME_REPORT_LAYOUT | TOOIE_FRAME_REPORT_FRAME;
    if ((validity & both) != both || !requested()) return;
    GameObserver observer;
    {
        std::lock_guard lock(mutex);
        if (latest.values.update && (map != latest.values.map || slot != latest.values.slot))
            invalidate();
        if (!observed_map || (map == observed_map && slot == observed_slot)) return;
        observed_map = 0;
        observer = game_observer;
    }
    if (observer) observer(nullptr);
}

Snapshot snapshot() {
    if (!requested()) return {};
    std::lock_guard lock(mutex);
    return latest;
}

bool current(const Snapshot& sample, Clock::time_point now) {
    if (!sample.values.update || sample.received > now || now - sample.received > maximum_age) return false;
    std::lock_guard lock(mutex);
    return sample.values.visible == requested() && sample.revision == revision;
}
}
