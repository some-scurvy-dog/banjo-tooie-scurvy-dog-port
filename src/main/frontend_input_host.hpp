#pragma once
#include "frontend_input_preference.hpp"

namespace tooie::input {
// Each executable links one real host adapter. SDL devices remain in the mapper.
// Any callback may be null: that utility is then not offered by this host.
struct ProductActions {
    void (*dispatch)(Action);
    void (*set_fast_forward_rate)(std::uint32_t) noexcept;
    void (*set_fast_forward_held)(bool) noexcept;
};
struct Host {
    bool baseline;
    bool (*menu_open)() noexcept;
    void (*set_menu_open)(bool) noexcept;
    bool (*game_started)();
    const ProductActions* product; // Absent when the host does not offer product utilities.
};
const Host& host() noexcept;
}
