// Real ImGui frames with authored state; no window, game, runtime or GPU.
#include "main/details_overlay.hpp"
#include "main/details_present.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
namespace details = baseline::host::details;
using namespace std::chrono_literals;

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void layout(ImVec2 size, float font_pixels) {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = size;
    io.DeltaTime = 1.0f / 60.0f;
    ImFontConfig font;
    font.SizePixels = font_pixels;
    require(io.Fonts->AddFontFromFileTTF(TOOIE_UI_FONT_PATH, font_pixels, &font) != nullptr,
        "Production UI font did not load");
    unsigned char* pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    const ImGuiStyle original = ImGui::GetStyle();
    details::Snapshot sample;
    sample.values.map = 999; // Missing availability must never expose this payload.
    std::string text;
    // An in-memory clipboard sink captures ImGui's own rendered text log;
    // no operating-system clipboard is accessed.
    io.ClipboardUserData = &text;
    io.SetClipboardTextFn = [](void* destination, const char* value) {
        *static_cast<std::string*>(destination) = value;
    };

    // Auto-size/table widths settle across real frames. Log the first frame's
    // text, but assess final layout without logging's clipping overrides.
    for (int frame = 0; frame < 4; ++frame) {
        ImGui::NewFrame();
        auto& context = *ImGui::GetCurrentContext();
        const int colors = context.ColorStack.Size;
        const int styles = context.StyleVarStack.Size;
        if (frame == 0) ImGui::LogToClipboard();
        baseline::host::details::draw(sample);
        require(context.ColorStack.Size == colors && context.StyleVarStack.Size == styles,
            "Details must restore style stacks");
        const auto& after = ImGui::GetStyle();
        require(after.WindowPadding.x == original.WindowPadding.x &&
            after.WindowPadding.y == original.WindowPadding.y &&
            after.ItemSpacing.x == original.ItemSpacing.x && after.ItemSpacing.y == original.ItemSpacing.y,
            "Details must restore spacing");
        for (int color = 0; color < ImGuiCol_COUNT; ++color) {
            const auto a = after.Colors[color], b = original.Colors[color];
            require(a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w,
                "Details must restore palette");
        }
        ImGui::Render();
    }

    auto* window = ImGui::FindWindowByName("Details##game_details");
    require(window != nullptr && window->Active, "Details window must be drawn");
    require((window->Flags & ImGuiWindowFlags_NoInputs) == ImGuiWindowFlags_NoInputs &&
        (window->Flags & ImGuiWindowFlags_NoNav) == ImGuiWindowFlags_NoNav,
        "Details must not take gameplay input or navigation");
    require(window->Pos.x >= 0 && window->Pos.y >= 0 &&
        window->Pos.x + window->Size.x <= size.x + 1 &&
        window->Pos.y + window->Size.y <= size.y + 1, "Details must fit the viewport");
    require(window->ScrollMax.y < 1.0f && window->ScrollMax.x < 1.0f,
        "Passive Details cannot hide rows behind scrolling");
    require(text.find("999") == std::string::npos,
        "Unavailable sample must not display numeric payload");
    for (const char* label : {"Position X", "Position Y", "Position Z", "Horizontal speed",
            "Vertical speed", "Facing", "Motion XZ", "Target yaw", "Slope progress", "State / form", "Grounded",
            "Presented FPS", "Render calls/s", "Player updates/s",
            "Floor / normal", "Seam / edge distance", "Last air rise / drop",
            "Wall / flags / distance", "Bomb / interaction"})
        require(text.find(label) != std::string::npos, "Required metric row missing");

    const auto shown = [&](const char* label, const char* expected) {
        const auto start = text.find(label);
        return start != std::string::npos && text.find(expected, start) < text.find('\n', start);
    };
    const auto render = [&](details::Snapshot frame) {
        text.clear();
        ImGui::NewFrame();
        ImGui::LogToClipboard();
        details::draw(frame);
        ImGui::Render();
    };
    require(shown("Player updates/s", "--") && shown("Position X", "--"),
        "A missing player has no measured values");
    if (font_pixels == 18 && size.x == 1280)
        require(shown("Presented FPS", "--"), "No callbacks must not claim zero or measured FPS");

    // Three draw callbacks, one failed and one successful present.
    const auto now = details::Clock::now();
    const auto prior = details::successful_presents();
    details::note_render(now - 500ms);
    details::note_present(false);
    details::note_render(now - 250ms);
    details::note_present(true);
    details::note_render(now);
    require(details::successful_presents() == prior + 1, "A failed present advanced the counter");
    details::set_visible(true);
    TooiePlayerDetails player{};
    player.version = TOOIE_PLAYER_DETAILS_VERSION;
    player.bytes = sizeof(player);
    player.visible = details::requested();
    player.world_revision = player.player_lifetime = 1;
    player.map = 184;
    player.slot = 7;
    player.grounded = 1;
    player.facing = 123;
    player.target = 160;
    player.velocity[1] = -55.125f;
    player.position[0] = -12345.875f;
    player.slope_progress = 0.625f;
    const auto updated = [&] {
        ++player.update;
        details::publish(player.visible, &player);
        render(details::snapshot());
    };
    updated();
    require(shown("Presented FPS", "2.000") && shown("Render calls/s", "4.000"),
        "Render callbacks and successful presentations differ");
    require(shown("Position X", "-12345.875") && shown("Position Z", "0.000") &&
        shown("Grounded", "Yes") && shown("Vertical speed", "-55.125") &&
        shown("Slope progress", "0.625") && shown("Map / slot", "184 / 7"),
        "Controlled update values not shown");
    require(shown("Motion XZ", "--") && shown("Facing", "123.000") && shown("Target yaw", "160.000"),
        "Standing player must not inherit motion from facing or target");
    require(shown("Last air rise / drop", "--"), "Missing air interval displayed as zero");
    player.grounded = 0;
    player.position[1] = 123.5f;
    updated();
    player.grounded = 1;
    player.position[1] = 23.f;
    updated();
    require(shown("Last air rise / drop", "123.5 / 100.5"), "Measured air heights missing");
    struct Cardinal { float x, z; const char* heading; };
    for (const auto axis : {Cardinal{0, 1, "0.000"}, Cardinal{1, 0, "90.000"},
                            Cardinal{0, -1, "180.000"}, Cardinal{-1, 0, "270.000"}}) {
        player.velocity[0] = axis.x;
        player.velocity[2] = axis.z;
        updated();
        require(shown("Motion XZ", axis.heading), "Incorrect XZ heading");
    }
    player.velocity[0] = 3;
    player.velocity[2] = -4;
    player.facing = std::numeric_limits<float>::quiet_NaN();
    player.target = std::numeric_limits<float>::infinity();
    player.slope_progress = 1.01f;
    updated();
    require(shown("Horizontal speed", "5.000") && shown("Facing", "--") &&
        shown("Target yaw", "--") && shown("Slope progress", "--"), "Invalid row handling");
    auto stale = details::snapshot();
    stale.received -= 1s;
    render(stale);
    require(shown("Position X", "--") && shown("Grounded", "--") &&
        shown("Last air rise / drop", "--"), "Expired sample remained visible");
    const auto hidden = details::snapshot();
    details::set_visible(false);
    render(hidden);
    require(shown("Position X", "--"), "Hidden interval retained old values");
    ImGui::DestroyContext();
}
}

int main() {
    try {
        layout(ImVec2(1280, 800), 18.0f);
        layout(ImVec2(640, 480), 18.0f);
        layout(ImVec2(1280, 800), 36.0f);
        layout(ImVec2(640, 480), 36.0f);
        layout(ImVec2(1600, 900), 18.0f);
        std::puts("Details authored ImGui layouts passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Details test: %s\n", error.what());
        return 1;
    }
}
