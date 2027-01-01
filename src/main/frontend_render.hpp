#pragma once
// Native frontend render owner: the sole RT64 render-hook set, renderer
// publication and the render-thread status read back by the settings menu.
// Status itself is declared once, by the presentation configuration owner.
#include "game/presentation_config.hpp"
#include "main/minimum_host.hpp"
#include "imgui/imgui.h"
#include <cmath>

struct SDL_Window;
namespace RT64 {
struct Application;
}

namespace baseline::host::render {
// ImGui uses the D-pad for selection and the left stick for independent
// scrolling. Give both inputs one selection path, with ImGui owning repeat.
struct MenuNavigation {
    ImGuiKey stick = ImGuiKey_None;
    SDL_JoystickID source = -1;
    std::uint64_t mapping_revision = 0;

    void apply(const Snapshot& snapshot, std::uint32_t presses) {
        auto& io = ImGui::GetIO();
        const auto& pad = snapshot.gamepad;
        const bool active = (snapshot.menu || snapshot.launcher) && pad.connected && !snapshot.suppressed;
        if (active) io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
        else io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
        io.AddFocusEvent(snapshot.focused || active);

        SDL_JoystickID selected = -1;
        for (const auto& controller : snapshot.controllers)
            if (controller.selected) selected = controller.instance;
        if (selected != source || mapping_revision != pad.mapping_revision) stick = ImGuiKey_None;
        mapping_revision = pad.mapping_revision;
        source = selected;
        const float x = active ? pad.move_x : 0.f;
        const float y = active ? pad.move_y : 0.f;
        // Latch one axis through diagonals and threshold jitter. A different
        // direction can take over as soon as the old one is released.
        const bool holding = (stick == ImGuiKey_GamepadDpadLeft && x < -.18f) ||
            (stick == ImGuiKey_GamepadDpadRight && x > .18f) ||
            (stick == ImGuiKey_GamepadDpadUp && y < -.18f) ||
            (stick == ImGuiKey_GamepadDpadDown && y > .18f);
        if (!holding) {
            stick = ImGuiKey_None;
            if (std::abs(x) > .5f && std::abs(x) > std::abs(y))
                stick = x < 0 ? ImGuiKey_GamepadDpadLeft : ImGuiKey_GamepadDpadRight;
            else if (std::abs(y) > .5f)
                stick = y < 0 ? ImGuiKey_GamepadDpadUp : ImGuiKey_GamepadDpadDown;
        }
        using tooie::input::Action;
        const auto actions = active ? (pad.actions | presses) : 0u;
        const auto pressed = [&](Action action) { return (actions & tooie::input::menu_bit(action)) != 0; };
        io.AddKeyEvent(ImGuiKey_GamepadFaceDown, pressed(Action::A));
        io.AddKeyEvent(ImGuiKey_GamepadFaceRight, pressed(Action::B));
        io.AddKeyEvent(ImGuiKey_GamepadStart, pressed(Action::Start));
        io.AddKeyEvent(ImGuiKey_GamepadL1, pressed(Action::L));
        io.AddKeyEvent(ImGuiKey_GamepadR1, pressed(Action::R));
        const auto direction = [&](Action dpad, Action move, ImGuiKey key) {
            io.AddKeyEvent(key, stick == key || pressed(dpad) || pressed(move));
        };
        direction(Action::DLeft, Action::MoveLeft, ImGuiKey_GamepadDpadLeft);
        direction(Action::DRight, Action::MoveRight, ImGuiKey_GamepadDpadRight);
        direction(Action::DUp, Action::MoveUp, ImGuiKey_GamepadDpadUp);
        direction(Action::DDown, Action::MoveDown, ImGuiKey_GamepadDpadDown);
    }
};

// Installs the Init/Draw/Deinit hooks; this is the only SetRenderHooks call.
void install();
// After successful RT64 setup: publish one complete renderer set. Throws for an
// incomplete set or for a repeat before Deinit has withdrawn the previous one.
void publish_renderer(RT64::Application&, SDL_Window*);
// Render-thread observations as of the latest Draw.
Status vsync_status() noexcept;
Status aspect_status() noexcept;
bool effective_vsync() noexcept;
}
