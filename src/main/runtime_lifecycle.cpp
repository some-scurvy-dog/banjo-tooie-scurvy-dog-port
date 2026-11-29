#include "runtime_lifecycle.hpp"
#include "runtime_dp.hpp"
#include "ultramodern/ultramodern.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace {

std::atomic_bool lifecycle_enabled{false};
std::atomic_bool stop_requested{false};

bool reject_actual_tasks = true;

std::mutex owner_mutex;
std::condition_variable owners_changed;

std::unordered_map<UltraThreadContext*, bool> producers;

std::exception_ptr first_failure;

std::size_t created_count = 0;
std::size_t enqueued_count = 0;
std::size_t deleted_count = 0;

bool final_drain_owned = false;

constexpr int final_drain_pending = -1;
constexpr int final_drain_refused = 0;
constexpr int final_drain_admitted = 1;
int final_drain_admission = final_drain_pending;

} // namespace

namespace tooie::lifecycle {

void enable(bool reject_tasks) {
    std::lock_guard lock(owner_mutex);

    const bool was_enabled = lifecycle_enabled.exchange(true);
    if (was_enabled) {
        throw std::runtime_error("Continuous lifecycle is single-use per process");
    }

    reject_actual_tasks = reject_tasks;
}

bool enabled() noexcept {
    return lifecycle_enabled.load(std::memory_order_acquire);
}

bool stopping() noexcept {
    return stop_requested.load(std::memory_order_acquire);
}

void poll() {
    if (stopping()) {
        throw ultramodern::thread_terminated{};
    }
}

void request_stop() noexcept {
    // Signal native semaphores here. Only the scheduler may touch guest queues.
    {
        std::lock_guard lock(owner_mutex);

        stop_requested.store(true, std::memory_order_release);

        for (const auto [context, is_launched] : producers) {
            if (is_launched) {
                context->running.signal();
            }
        }

        owners_changed.notify_all();
    }

    dp::notify_stop();
}

void fail(std::exception_ptr error) noexcept {
    {
        std::lock_guard lock(owner_mutex);

        if (!first_failure) {
            first_failure = error;
        }
    }

    request_stop();
}

std::exception_ptr failure() {
    std::lock_guard lock(owner_mutex);
    return first_failure;
}

void created(UltraThreadContext* context) {
    std::lock_guard lock(owner_mutex);

    if (stop_requested.load()) {
        throw ultramodern::thread_terminated{};
    }

    const bool inserted = producers.emplace(context, false).second;
    if (!inserted) {
        throw std::runtime_error("Duplicate continuous worker ownership");
    }

    ++created_count;
}

void launched(UltraThreadContext* context) {
    std::lock_guard lock(owner_mutex);

    producers.at(context) = true;

    if (stop_requested.load()) {
        context->running.signal();
    }
}

void creation_failed(UltraThreadContext* context) noexcept {
    std::lock_guard lock(owner_mutex);

    const bool was_registered = producers.erase(context) != 0;
    if (was_registered) {
        --created_count;
    }

    owners_changed.notify_all();
}

void enqueue_completed(UltraThreadContext* context, const std::function<void()>& scheduler_exit) {
    bool stop_published_here = false;

    {
        std::lock_guard lock(owner_mutex);

        if (!stop_requested.load()) {
            try {
                // Serialize the last scheduler access against the shutdown broadcast.
                scheduler_exit();
            } catch (...) {
                if (!first_failure) {
                    first_failure = std::current_exception();
                }

                stop_requested.store(true, std::memory_order_release);
                stop_published_here = true;

                for (const auto [other, is_launched] : producers) {
                    if (is_launched) {
                        other->running.signal();
                    }
                }
            }
        }

        // Remove and enqueue under the same lock so a broadcast cannot use a retired context.
        const bool retired = producers.erase(context) == 1;
        if (!retired) {
            std::terminate();
        }

        // The native cleaner takes the context here; deletion happens later.
        ultramodern::cleanup_thread(context);
        ++enqueued_count;

        owners_changed.notify_all();
    }

    if (stop_published_here) {
        dp::notify_stop();
    }
}

void deleted(UltraThreadContext*) noexcept {
    if (!enabled()) {
        return;
    }

    std::lock_guard lock(owner_mutex);
    ++deleted_count;
    owners_changed.notify_all();
}

bool wait_for_producers(std::chrono::milliseconds timeout) {
    std::unique_lock lock(owner_mutex);

    auto no_producers_left = [] {
        return producers.empty();
    };

    return owners_changed.wait_for(lock, timeout, no_producers_left);
}

bool wait_for_shutdown_quiescence(std::chrono::milliseconds timeout) {
    std::unique_lock lock(owner_mutex);

    auto stopped_and_no_producers_left = [] {
        const bool stopped = stop_requested.load(std::memory_order_acquire);
        return stopped && producers.empty();
    };

    return owners_changed.wait_for(lock, timeout, stopped_and_no_producers_left);
}

void own_final_drain() {
    std::lock_guard lock(owner_mutex);
    final_drain_owned = true;
}

void admit_final_drain(bool admitted) noexcept {
    std::lock_guard lock(owner_mutex);

    if (final_drain_admission < 0) {
        if (admitted) {
            final_drain_admission = final_drain_admitted;
        } else {
            final_drain_admission = final_drain_refused;
        }
    }

    owners_changed.notify_all();
}

bool wait_for_final_drain(std::chrono::milliseconds timeout) {
    {
        std::unique_lock lock(owner_mutex);

        if (final_drain_owned) {
            auto verdict_given = [] {
                return final_drain_admission >= 0;
            };

            owners_changed.wait_for(lock, timeout, verdict_given);
            return final_drain_admission == final_drain_admitted;
        }
    }

    return wait_for_shutdown_quiescence(timeout);
}

Counts counts() {
    std::lock_guard lock(owner_mutex);

    return {
        created_count,    // created
        producers.size(), // producers
        enqueued_count,   // enqueued
        deleted_count,    // deleted
    };
}

void reject_task(uint32_t type) {
    if (enabled() && reject_actual_tasks) {
        throw std::runtime_error("Headless diagnostic cannot execute actual OSTask type " + std::to_string(type));
    }
}

} // namespace tooie::lifecycle
