// Authored launcher state/action checks. No window, ROM, runtime or GPU.
#include "main/launcher_menu.hpp"
#include "main/frontend_render.hpp"
#include "main/texture_pack_menu.hpp"
#include "main/minimum_host.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace baseline::host {
int open_requests = 0;
void request_open() noexcept { ++open_requests; }
void request_quit() noexcept {}
}

namespace {
void require(bool value, const char* what) {
    if (!value) throw std::runtime_error(what);
}
}

int main() {
    using namespace baseline::launcher;
    try {
        int imports = 0, starts = 0;
        initialize(false, true, [&] { ++imports; return ImportResult{true, {}}; });
        request(Action::Import);
        tick();
        require(!active() && ready_to_play() && imports == 0, "CLI bypass does not consume UI actions");

        initialize(true, false, [&] { ++imports; return ImportResult{true, "Imported"}; }, [&] { ++starts; });
        request(Action::Play);
        tick();
        require(active() && !ready_to_play() && starts == 0, "No ROM cannot start");
        request(Action::Import);
        require(imports == 0, "Renderer request cannot run main-thread import");
        tick();
        require(imports == 1 && !ready_to_play(), "Import does not automatically play");
        request(Action::Play);
        require(starts == 0, "Renderer request cannot run save preparation");
        tick();
        tick();
        require(ready_to_play() && starts == 1, "Play prepares once on main thread");
        game_started();
        require(!active(), "Launcher withdrawn after actual start");

        initialize(true, false, [] { return ImportResult{false, "Cancelled"}; });
        request(Action::Import); tick();
        request(Action::Play); tick();
        require(!ready_to_play(), "Cancelled import cannot enable Play");

        initialize(true, true, []() -> ImportResult { throw std::runtime_error("Import error"); });
        request(Action::Import); tick();
        request(Action::Play); tick();
        require(ready_to_play(), "Import exception preserves previously validated stored ROM");

        bool blocked = true;
        int prepared = 0;
        initialize(true, true, {}, [&] {
            if (blocked) throw std::runtime_error("Disable the requesting pack");
            ++prepared;
        });
        request(Action::Play); tick();
        require(active() && !ready_to_play() && prepared == 0, "Pack refusal committed Play");
        blocked = false;
        request(Action::Play); tick(); tick();
        require(ready_to_play() && prepared == 1, "Retry after fixing a pack must prepare once");

        initialize(true, true, {}, [] { throw std::runtime_error("Save preparation error"); });
        request(Action::Play); tick();
        require(active() && !ready_to_play(), "Save preparation failure cannot start guest");

        initialize(true, true, [] { return ImportResult{true, {}}; });
        // Real widget tree at handheld and narrow-window sizes, using an authored
        // ImGui context. This checks balanced frame/style lifetime, not pixels/input.
        ImGui::CreateContext();
        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        require(io.Fonts->AddFontFromFileTTF(TOOIE_UI_FONT_PATH, 18.f) != nullptr,
            "Production Inter font loads at 18px");
        unsigned char* pixels; int width, height;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        baseline::host::Snapshot snapshot;
        for (const auto size : {ImVec2(960, 540), ImVec2(640, 480), ImVec2(1600,900), ImVec2(1280, 800)}) {
            io.DisplaySize = size;
            io.DeltaTime = 1.f / 60.f;
            // ImGui resolves content extents/scroll ranges on the next frame.
            for (int frame = 0; frame < 3; ++frame) {
                ImGui::NewFrame();
                draw(snapshot);
                ImGui::Render();
            }
            ImGuiWindow* navigation = nullptr;
            for (auto* window : ImGui::GetCurrentContext()->Windows)
                if (std::strstr(window->Name, "/Launcher navigation_")) navigation = window;
            require(navigation != nullptr, "Real navigation child exists");
            require(navigation->Pos.x == 0.f && navigation->Pos.y == 0.f,
                "Navigation panel is full bleed, not a floating card");
            require(navigation->Size.x >= size.x * .29f && navigation->Size.x <= size.x * .31f,
                "Navigation panel occupies thirty percent of the window");
            require(navigation->Size.y == size.y - 36.f,
                "Navigation panel ends at the fixed footer");
            require(navigation->ScrollMax.y == 0.f, "All launcher actions fit without scrolling");
            // Quit is the final item in the actual navigation child. Its last
            // content extent must be inside the visible clipped region.
            require(navigation->DC.CursorMaxPos.y <= navigation->InnerClipRect.Max.y,
                "Final Quit row is fully visible");
            require(navigation->DC.CursorMaxPos.y > size.y * .60f,
                "Six action rows occupy the centered navigation area");
            require(ImGui::FindWindowByName("##launcher")->ScrollMax.y == 0.f,
                "Launcher footer fits without root scrolling");
        }
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
        const auto frame = [&] {
            ImGui::NewFrame(); draw(snapshot); ImGui::Render();
        };
        // Simulate returning from settings, whose window previously owned focus.
        snapshot.menu = true;
        ImGui::NewFrame(); draw(snapshot);
        ImGui::Begin("settings fixture"); ImGui::SetWindowFocus();
        ImGui::Button("Settings item"); ImGui::End(); ImGui::Render();
        snapshot.menu = false;
        frame(); frame(); frame();
        const auto action_id = [&](int row) {
            ImGuiWindow* navigation = nullptr;
            for (auto* window : ImGui::GetCurrentContext()->Windows)
                if (std::strstr(window->Name, "/Launcher navigation_")) navigation = window;
            require(navigation != nullptr, "Navigation child exists for input");
            const auto row_id = ImHashData(&row, sizeof(row), navigation->ID);
            return ImHashStr("##action", 0, row_id);
        };
        require(ImGui::GetCurrentContext()->NavId == action_id(0), "Launcher must focus Play on entry");
        // Park the mouse on Play. Only new motion may reclaim a later pad selection.
        io.AddMousePosEvent(40.f, 260.f);
        frame();
        io.AddMousePosEvent(42.f, 262.f);
        frame();
        const auto press = [&](ImGuiKey key) {
            io.AddKeyEvent(key, true); frame(); frame();
            io.AddKeyEvent(key, false); frame(); frame();
        };
        baseline::host::render::MenuNavigation navigation;
        snapshot.launcher = true;
        snapshot.focused = false;
        snapshot.gamepad.connected = true;
        const auto stick = [&](float x, float y) {
            snapshot.gamepad.move_x = x;
            snapshot.gamepad.move_y = y;
            navigation.apply(snapshot, 0);
            frame(); frame();
        };
        io.AddFocusEvent(false);
        stick(0.f, .45f);
        require(ImGui::GetCurrentContext()->NavId == action_id(0), "Stick drift must not move selection");
        stick(.6f, .9f);
        require(ImGui::GetCurrentContext()->NavId == action_id(1), "Left stick Down must select Import");
        stick(0.f, .4f);
        stick(0.f, .6f);
        require(ImGui::GetCurrentContext()->NavId == action_id(1), "Stick jitter must not press Down twice");
        stick(0.f, 0.f);
        stick(0.f, -.9f);
        require(ImGui::GetCurrentContext()->NavId == action_id(0), "Left stick Up must select Play");
        stick(0.f, 0.f);
        press(ImGuiKey_GamepadDpadDown);
        require(ImGui::GetCurrentContext()->NavId == action_id(1), "D-pad Down must reach Import ROM");
        press(ImGuiKey_GamepadDpadDown);
        require(ImGui::GetCurrentContext()->NavId == action_id(2), "D-pad Down must reach Settings");
        press(ImGuiKey_GamepadDpadDown);
        require(ImGui::GetCurrentContext()->NavId == action_id(3), "D-pad must reach Mods");
        press(ImGuiKey_GamepadFaceDown);
        require(baseline::host::open_requests == 1 && baseline::packs::open_tab, "A must open the Mods tab");
        press(ImGuiKey_GamepadDpadDown);
        require(ImGui::GetCurrentContext()->NavId == action_id(5), "D-pad must skip Practice to Quit");
        press(ImGuiKey_GamepadDpadUp);
        require(ImGui::GetCurrentContext()->NavId == action_id(3), "D-pad Up must return to Mods");
        press(ImGuiKey_GamepadDpadUp);
        require(ImGui::GetCurrentContext()->NavId == action_id(2), "D-pad Up must return to Settings");
        navigation.apply(snapshot, tooie::input::menu_bit(tooie::input::Action::A));
        frame(); frame();
        navigation.apply(snapshot, 0);
        frame(); frame();
        require(baseline::host::open_requests == 2 && !baseline::packs::open_tab, "A must open Settings");
        // Both edges can arrive between renders. Use the normal ImGui event
        // queue, without setting NavId or directly requesting a menu action.
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.DisplaySize = ImVec2(1600, 900);
        snapshot.launcher = true;
        snapshot.focused = true;
        snapshot.menu = true; frame();
        snapshot.menu = false; frame(); frame(); frame();
        const auto tap = [&](ImGuiKey key) {
            io.AddKeyEvent(key, true);
            io.AddKeyEvent(key, false);
            frame(); frame(); frame();
        };
        require(ImGui::GetCurrentContext()->NavId == action_id(0), "Keyboard must start at Play");
        tap(ImGuiKey_DownArrow);
        require(ImGui::GetCurrentContext()->NavId == action_id(1), "Down must reach Import ROM");
        tap(ImGuiKey_DownArrow);
        require(ImGui::GetCurrentContext()->NavId == action_id(2), "Down must reach Settings");
        require(baseline::host::open_requests == 2, "Navigation opened Settings");
        tap(ImGuiKey_Enter);
        require(baseline::host::open_requests == 3 && !baseline::packs::open_tab,
            "A short Enter must open Settings exactly once");
        press(ImGuiKey_Space);
        require(baseline::host::open_requests == 4 && !baseline::packs::open_tab,
            "Space must still open Settings exactly once");
        int managed_starts = 0;
        initialize(true, true, {}, [&] { ++managed_starts; });
        snapshot.menu = true; frame();
        snapshot.menu = false; frame(); frame(); frame();
        request(Action::Import); tick();
        require(active() && !ready_to_play() && !managed_starts &&
            ImGui::GetCurrentContext()->NavId == action_id(0), "Managed ROM must wait at Play");
        press(ImGuiKey_GamepadDpadDown);
        require(ImGui::GetCurrentContext()->NavId == action_id(2), "Easy Setup owns Import, so Down reaches Settings");
        tap(ImGuiKey_DownArrow);
        require(ImGui::GetCurrentContext()->NavId == action_id(3), "Managed play offers Mods before starting");
        press(ImGuiKey_GamepadDpadUp);
        press(ImGuiKey_GamepadDpadUp);
        require(ImGui::GetCurrentContext()->NavId == action_id(0), "Managed Play remains reachable");
        press(ImGuiKey_GamepadFaceDown); tick(); tick();
        require(ready_to_play() && managed_starts == 1, "Managed Play prepares saves once");
        game_started();

        initialize(true, false, [] { return ImportResult{false, "Invalid ROM"}; });
        snapshot.menu = true; frame();
        snapshot.menu = false; frame(); frame(); frame();
        require(ImGui::GetCurrentContext()->NavId == action_id(1), "Missing ROM must focus Import");
        press(ImGuiKey_GamepadFaceDown); tick(); frame();
        request(Action::Play); tick();
        require(!ready_to_play(), "Invalid ROM enabled Play");

        // The in-game menu also needs controller focus when the OS is sending
        // keyboard input to another app. A tap between renders is still a press.
        snapshot.launcher = false;
        snapshot.menu = true;
        snapshot.focused = false;
        io.AddFocusEvent(false);
        navigation.apply(snapshot, tooie::input::menu_bit(tooie::input::Action::DLeft));
        frame();
        require(ImGui::IsKeyDown(ImGuiKey_GamepadDpadLeft), "Background in-game D-pad press was lost");
        stick(.9f, 0.f);
        require(ImGui::IsKeyDown(ImGuiKey_GamepadDpadRight) && !ImGui::IsKeyDown(ImGuiKey_GamepadDpadLeft),
            "Background in-game stick must navigate horizontally after D-pad release");
        auto& replacement = snapshot.controllers.emplace_back();
        replacement.selected = true;
        replacement.instance = 79;
        stick(.35f, 0.f);
        require(!ImGui::IsKeyDown(ImGuiKey_GamepadDpadRight), "Stick latch transferred to another pad");
        stick(.9f, 0.f);
        snapshot.suppressed = true;
        stick(.9f, 0.f);
        require(!ImGui::IsKeyDown(ImGuiKey_GamepadDpadRight), "Capture must release stick navigation");
        ImGui::DestroyContext();
        std::puts("launcher actions and authored layouts passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "launcher test: %s\n", error.what());
        return 1;
    }
}
