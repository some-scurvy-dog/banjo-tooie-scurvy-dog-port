#pragma once
#include <cmath>
namespace tooie::input {
inline float baseline_axis(int value) noexcept {
    const float scale = value < 0 ? 32768.0f : 32767.0f;
    const float v = float(value) / scale;
    const float magnitude = std::abs(v);
    if (magnitude <= .20f) {
        return 0.0f;
    }
    return std::copysign((magnitude - .20f) / .80f, v);
}
inline float baseline_keyboard_override(float keyboard, float controller) noexcept {
    return keyboard != 0 ? keyboard : controller;
}
}
