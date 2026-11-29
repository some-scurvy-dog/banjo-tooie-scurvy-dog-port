#pragma once
#include "runtime_lifecycle.hpp"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>

// App-owned continuous RDP FREEZE admission. This is not an RDP cycle model:
// an admitted parser runs to completion, then admission is checked again for DP.
namespace tooie::dp {
inline std::atomic<uint32_t> status{0x80}; // Pinned runtime BufferReady initial state.
inline std::mutex admission_mutex;
inline std::condition_variable changed;

inline void notify_stop() noexcept {
    // Empty critical section: a waiter cannot be between its predicate check and blocking.
    {
        std::lock_guard lock(admission_mutex);
    }
    changed.notify_all();
}
enum class Stage { parse, completion };

inline std::atomic<uint64_t> parse_waits{0}, completion_waits{0}, released{0}, aborted{0};
inline std::atomic<uint64_t> freeze_sets{0}, freeze_clears{0};

struct Counts {
    uint64_t parse_waits, completion_waits, released, aborted, freeze_sets, freeze_clears;
    uint32_t status;
};

inline Counts counts() noexcept {
    return {parse_waits.load(), completion_waits.load(), released.load(), aborted.load(),
            freeze_sets.load(), freeze_clears.load(), status.load()};
}
// The action must be short (empty parser admission or DP-message enqueue).
// Status writes use the same lock, so DP admission/enqueue has a defined order
// relative to FREEZE set/clear. On the enabled path the action runs under
// admission_mutex; waiting temporarily releases it. No lock is held while parsing.
template <class Stop, class Action>
bool admit(Stage stage, Stop&& stop, Action&& action) {
    if (!lifecycle::enabled()) {
        action();
        return true;
    }

    std::unique_lock lock(admission_mutex);
    if (!(status.load(std::memory_order_acquire) & 2u)) {
        action();
        return true;
    }

    if (stage == Stage::parse) {
        ++parse_waits;
    } else {
        ++completion_waits;
    }
    changed.wait(lock, [&] {
        return !(status.load(std::memory_order_acquire) & 2u) || stop();
    });

    // Re-checked after waking: stop takes priority over a cleared FREEZE.
    if (stop()) {
        ++aborted;
        return false;
    }
    action();
    ++released;
    return true;
}
} // namespace tooie::dp
