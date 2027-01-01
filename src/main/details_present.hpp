#pragma once

#include <atomic>
#include <cstdint>

namespace baseline::host::details {
// The RT64 present thread supplies a scalar count. The UI owns the clock,
// sampling interval and display. No timing records or presentation waits.
inline std::atomic<std::uint64_t> present_count{};

inline void note_present(bool successful) noexcept {
    if (successful) present_count.fetch_add(1, std::memory_order_relaxed);
}

inline std::uint64_t successful_presents() noexcept {
    return present_count.load(std::memory_order_relaxed);
}
}
