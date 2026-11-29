#pragma once

#include <chrono>
#include <cstdint>

namespace tooie::timing {

// Requested guest rate and F6 hold. The selected timer child owns guest time and reads
// `rate()` on notification.
uint32_t rate() noexcept;
bool set_rate(uint32_t value) noexcept;
void set_rate_change_notifier(void (*notifier)() noexcept) noexcept;

// UI/input-facing controls. The selected rate is used only while the hold is
// active; releasing it always returns to normal guest time.
void set_fast_forward_rate(uint32_t value) noexcept;
uint32_t fast_forward_rate() noexcept;
void set_fast_forward_held(bool held) noexcept;
bool fast_forward_held() noexcept;

} // namespace tooie::timing
