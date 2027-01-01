#pragma once
#include "input.hpp"
#include <string_view>

namespace baseline::game_test {
// The owner installs QA observation before guest workers start. Finish only
// after their shutdown. The default player never requests QA samples.
void begin(std::string_view name, bool toggle_trot, bool show_details);
void validate(const input::Plan& plan);
bool ready() noexcept;
void delivered(const input::Step* step, input::State state) noexcept;
void end_script(bool completed) noexcept;
void finish();
}
