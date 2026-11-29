#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>

struct UltraThreadContext;
namespace tooie::lifecycle {
// App-owned opt-in extension to pinned ultramodern. Diagnostic paths stay off.
struct Counts {
    std::size_t created;
    std::size_t producers;
    std::size_t enqueued;
    std::size_t deleted;
};
void enable(bool reject_tasks = true);
bool enabled() noexcept;
bool stopping() noexcept;
void poll();
void request_stop() noexcept;
void fail(std::exception_ptr error) noexcept;
std::exception_ptr failure();
void created(UltraThreadContext* context);
void launched(UltraThreadContext* context);
void creation_failed(UltraThreadContext* context) noexcept;
void enqueue_completed(UltraThreadContext* context,const std::function<void()>& scheduler_exit);
void deleted(UltraThreadContext* context) noexcept;
bool wait_for_producers(std::chrono::milliseconds timeout);
// A saver can observe ultramodern::exited before the continuous host has
// admitted shutdown. Wait for that admission boundary and producer drain.
bool wait_for_shutdown_quiescence(std::chrono::milliseconds timeout);
// Selected terminal fence only: registered before any worker starts. The saver's final
// tail drain then waits for the fence's single admission (startup joined and producers
// quiescent) instead of bare quiescence; a recorded failure does not revoke it.
void own_final_drain();
void admit_final_drain(bool admitted) noexcept;
// Final tail drain admission: the fence's verdict when owned, else shutdown quiescence.
bool wait_for_final_drain(std::chrono::milliseconds timeout);
Counts counts();
void reject_task(uint32_t type);
// Implemented in the materialized timer.cpp; interrupts a host wait, never
// manufactures a guest OS message or task completion.
void stop_and_join_timer();
// Implemented in the materialized recomp.cpp terminal fence; read by recomp::start's caller
// after it returns: every worker, the saver and the timer were joined and the game reset.
bool terminal_closed() noexcept;
}
