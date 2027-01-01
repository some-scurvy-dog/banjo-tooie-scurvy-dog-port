#include "details_overlay.hpp"
#include "details_present.hpp"
#include "ui_style.hpp"
#include "imgui/imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace baseline::host::details {
namespace {
Clock::time_point rate_start{}, last_render{};
unsigned render_intervals = 0;
uint64_t presented_at_start = 0;
float render_rate = 0.0f, present_rate = 0.0f;

void row(const char* label, const char* value = "--") {
    const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
    ImGui::TextColored(tooie::ui::muted, "%s", label);
    ImGui::SameLine(right - ImGui::CalcTextSize(value).x);
    ImGui::TextUnformatted(value);
}

void number(const char* label, double value, bool available) {
    if (!available || !std::isfinite(value)) return row(label);
    char text[32];
    std::snprintf(text, sizeof(text), std::abs(value) < 1000000.0 ? "%.3f" : "%.4g", value);
    row(label, text);
}

void pair(const char* label, unsigned first, unsigned second, bool available) {
    if (!available) return row(label);
    char text[32];
    std::snprintf(text, sizeof(text), "%u / %u", first, second);
    row(label, text);
}

void air_heights(const AirHeights& air, bool fresh) {
    constexpr auto label = "Last air rise / drop";
    if (!fresh || !air.available) return row(label);
    char text[40];
    std::snprintf(text, sizeof(text), "%.4g / %.4g", air.rise, air.drop);
    if (ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x +
            ImGui::CalcTextSize(text).x > ImGui::GetContentRegionAvail().x)
        std::snprintf(text, sizeof(text), "%.2g / %.2g", air.rise, air.drop);
    row(label, text);
}

void movement(const TooiePlayerDetails& sample, bool fresh) {
    number("Position X", sample.position[0], fresh);
    number("Position Y", sample.position[1], fresh);
    number("Position Z", sample.position[2], fresh);
    const double x = sample.velocity[0], z = sample.velocity[2];
    const double horizontal = std::hypot(x, z);
    number("Horizontal speed", horizontal, fresh);
    number("Vertical speed", sample.velocity[1], fresh);
    number("Facing", sample.facing, fresh);
    number("Target yaw", sample.target, fresh);
    if (fresh && std::isfinite(horizontal) && horizontal > 0) {
        // XZ heading measured clockwise from +Z. The target yaw can differ.
        double heading = std::atan2(x, z) * 180.0 / std::numbers::pi;
        if (heading < 0) heading += 360.0;
        number("Motion XZ", heading, true);
    } else {
        row("Motion XZ");
    }
    pair("State / form", sample.state, sample.form, fresh);
    row("Grounded", fresh ? (sample.grounded ? "Yes" : "No") : "--");
    number("Slope progress", sample.slope_progress,
        fresh && sample.slope_progress >= 0 && sample.slope_progress <= 1);
}
}

void note_render(Clock::time_point now) {
    const auto presented = successful_presents();
    // A hidden/minimized window may stop callbacks. Do not present its gap as
    // current gameplay FPS when callbacks resume.
    if (last_render == Clock::time_point{} || now < last_render ||
            now - last_render > std::chrono::seconds(1)) {
        rate_start = now;
        render_intervals = 0;
        presented_at_start = presented;
        render_rate = present_rate = 0.0f;
    } else {
        ++render_intervals;
        const double seconds = std::chrono::duration<double>(now - rate_start).count();
        if (seconds >= 0.5) {
            render_rate = float(double(render_intervals) / seconds);
            present_rate = float(double(presented - presented_at_start) / seconds);
            presented_at_start = presented;
            rate_start = now;
            render_intervals = 0;
        }
    }
    last_render = now;
}

void draw(const Snapshot& sample) {
    const auto& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) return;

    tooie::ui::ScopedStyle style;
    // Fit the same rows without scrolling even in a small window with
    // enlarged system text. Do not change the rest of the UI's font size.
    constexpr float rows = 21.0f;
    const float base_size = ImGui::GetFontSize();
    const float size = std::min({base_size, io.DisplaySize.y / (rows + 4.0f),
                                 io.DisplaySize.x / 19.0f});
    const float scale = size / 18.f;
    const float margin = 12.0f * scale;
    const float height = io.DisplaySize.y - 2 * margin;
    const float spacing = std::clamp((height - rows * size - 24 * scale) / rows, 0.0f, 3.0f * scale);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f * scale, 9.0f * scale));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f * scale, spacing));
    const float width = std::min(304.0f * scale, io.DisplaySize.x - 2 * margin);
    ImGui::SetNextWindowPos(ImVec2(margin, margin), ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(width, height));
    ImGui::SetNextWindowBgAlpha(1.0f);
    constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    if (ImGui::Begin("Details##game_details", nullptr, flags)) {
        ImGui::SetWindowFontScale(size / base_size);
        ImGui::TextUnformatted("Details");
        ImGui::SameLine();
        ImGui::TextColored(tooie::ui::muted, "F3");

        const auto now = Clock::now();
        const bool fresh = current(sample, now);
        const bool rate_ready = render_rate > 0 && now - last_render <= std::chrono::seconds(1);
        number("Presented FPS", present_rate, rate_ready);
        number("Render calls/s", render_rate, rate_ready);
        number("Player updates/s", sample.updates_per_second, fresh && sample.updates_per_second > 0);
        pair("Map / slot", sample.values.map, sample.values.slot, fresh);
        movement(sample.values, fresh);

        // The remaining unavailable rows need separate gameplay owners.
        row("Floor / normal");
        row("Seam / edge distance");
        air_heights(sample.last_air, fresh);
        row("Wall / flags / distance");
        row("Bomb / interaction");
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
}
}
