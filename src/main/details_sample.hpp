#pragma once

#include "../../include/player_details.h"
#include <chrono>
#include <cstdint>

namespace baseline::host::details {
using Clock = std::chrono::steady_clock;

struct AirHeights {
    bool available{};
    double rise{}, drop{};
};

struct Snapshot {
    TooiePlayerDetails values{};
    Clock::time_point received{};
    uint64_t revision{};
    float updates_per_second{};
    AirHeights last_air{};
};

// Install before starting guest workers and clear after they stop. The guest
// synchronously supplies each port-0 sample (borrowed for this call only),
// or nullptr on invalidation. Keep the observer bounded and nonblocking.
using GameObserver = void (*)(const TooiePlayerDetails*) noexcept;
void set_game_observer(GameObserver observer);

// SDL owns visibility. Zero combined demand avoids additional guest reads.
void set_visible(bool visible);
uint32_t requested() noexcept;
Snapshot snapshot();

// Synchronous guest import. Zero address, bad packet or invalidation
// withdraws the sample from the matching demand generation.
void publish(uint32_t generation, const TooiePlayerDetails* sample,
             Clock::time_point received = Clock::now());
void observe_frame_end(uint32_t validity, uint32_t map, uint32_t slot);
bool current(const Snapshot& sample, Clock::time_point now = Clock::now());
}
