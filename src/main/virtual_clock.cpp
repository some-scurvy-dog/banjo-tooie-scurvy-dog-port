#include "virtual_clock.hpp"

#include <atomic>
#include <mutex>

namespace {
struct ClockState {
    std::mutex mutex;
    uint32_t rate{1};
};

ClockState clock_state;
std::atomic_uint configured_fast_forward_rate{2};
std::atomic_bool fast_forward_is_held{false};
using RateChangeNotifier = void (*)() noexcept;
std::atomic<RateChangeNotifier> rate_change_notifier{nullptr};

uint32_t clamp_rate(uint32_t value) noexcept {
    switch (value) {
    case 1:
    case 2:
    case 4:
    case 6:
    case 8:
        return value;
    default:
        return 1;
    }
}

} // namespace

namespace tooie::timing {

uint32_t rate() noexcept {
    std::lock_guard lock(clock_state.mutex);
    return clock_state.rate;
}

bool set_rate(uint32_t value) noexcept {
    value = clamp_rate(value);
    std::lock_guard lock(clock_state.mutex);
    if (clock_state.rate == value) return false;
    clock_state.rate = value;
    return true;
}

void set_rate_change_notifier(RateChangeNotifier notifier) noexcept {
    rate_change_notifier.store(notifier, std::memory_order_release);
}

void set_fast_forward_rate(uint32_t value) noexcept {
    configured_fast_forward_rate.store(clamp_rate(value), std::memory_order_release);
    if (fast_forward_is_held.load(std::memory_order_acquire) && set_rate(clamp_rate(value))) {
        if (const auto notifier = rate_change_notifier.load(std::memory_order_acquire)) notifier();
    }
}

uint32_t fast_forward_rate() noexcept {
    return configured_fast_forward_rate.load(std::memory_order_acquire);
}

void set_fast_forward_held(bool held) noexcept {
    const bool changed = fast_forward_is_held.exchange(held, std::memory_order_acq_rel) != held;
    if (changed && set_rate(held ? fast_forward_rate() : 1U)) {
        if (const auto notifier = rate_change_notifier.load(std::memory_order_acquire)) notifier();
    }
}

bool fast_forward_held() noexcept {
    return fast_forward_is_held.load(std::memory_order_acquire);
}

} // namespace tooie::timing
