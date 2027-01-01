// Headless widget checks: real ImGui and settings widgets, no SDL window/game.
#include "main/settings_menu.hpp"
#include "main/texture_pack_menu.hpp"
#include "main/minimum_host.hpp"
#include "main/frontend_render.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::vector<baseline::host::Request> requests;
int close_requests = 0;
int quit_requests = 0;
int launcher_returns = 0;
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}
namespace baseline::host {
bool enqueue(Request request) { requests.push_back(std::move(request)); return true; }
void request_close() noexcept { ++close_requests; }
void request_return_to_launcher() noexcept { ++launcher_returns; }
void request_quit() noexcept { ++quit_requests; }
}
namespace baseline::host::render {
Status vsync_status() noexcept { return Status::Applied; }
Status aspect_status() noexcept { return Status::Applied; }
bool effective_vsync() noexcept { return true; }
}
namespace tooie::input {
std::string binding_label(Binding) { return "Button"; }
std::string binding_label_for_type(Binding, ControllerType) { return "Button"; }
const char* controller_type_name(ControllerType) noexcept { return "Controller"; }
}
namespace {
struct Geometry { ImVec2 position, size; float content_height; };
Geometry child_geometry(const char* name) {
    for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
        if (window->Active && std::string(window->Name).find(name) != std::string::npos) {
            return {window->Pos, window->Size, window->ContentSize.y};
        }
    }
    throw std::runtime_error("Expected live child window missing");
}
void frame(const baseline::host::Snapshot& snapshot, bool before_game = false) {
    ImGui::NewFrame();
    const ImGuiStyle saved = ImGui::GetStyle();
    ImFont* saved_font=ImGui::GetFont();
    baseline::host::draw_menu(snapshot, before_game);
    require(ImGui::GetFont()==saved_font,"Settings font leaked into another screen");
    if(snapshot.menu) {
        ImFont* largest=saved_font;
        for(ImFont* font : ImGui::GetIO().Fonts->Fonts) if(font->FontSize>largest->FontSize) largest=font;
        ImGui::PushFont(largest);
        for(ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
            if(window->Active && std::string(window->Name).find("settings-content")!=std::string::npos) {
                const ImVec2 size=ImGui::GetIO().DisplaySize;
                const float expected=26.f*std::clamp(std::min(size.x/960.f,size.y/540.f),.75f,1.f);
                require(std::abs(window->CalcFontSize()-expected)<.05f,
                    "Actual body font size compounded its parent scale");
            }
        }
        ImGui::PopFont();
    }
    require(ImGui::GetStyle().WindowPadding.x == saved.WindowPadding.x &&
        ImGui::GetStyle().Colors[ImGuiCol_WindowBg].x == saved.Colors[ImGuiCol_WindowBg].x,
        "Settings style leaked outside its scope");
    ImGui::Render();
    const ImDrawData* data = ImGui::GetDrawData();
    require(data->Valid && (!snapshot.menu || data->TotalVtxCount > 0), "Settings produced no draw geometry");
    for (const ImDrawList* list : data->CmdLists) {
        for (const ImDrawCmd& command : list->CmdBuffer) {
            require(std::isfinite(command.ClipRect.x) && std::isfinite(command.ClipRect.y) &&
                std::isfinite(command.ClipRect.z) && std::isfinite(command.ClipRect.w),
                "Non-finite clip rectangle");
        }
    }
}
void settle(const baseline::host::Snapshot& snapshot) { frame(snapshot); frame(snapshot); }
void trigger(const baseline::host::Snapshot& snapshot, ImGuiKey key) {
    ImGui::GetIO().AddKeyAnalogEvent(key, true, 1.f);
    frame(snapshot);
    ImGui::GetIO().AddKeyAnalogEvent(key, false, 0.f);
    settle(snapshot);
}
ImGuiWindow* child_window(const char* name) {
    for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        if (window->Active && std::string(window->Name).find(name) != std::string::npos) return window;
    throw std::runtime_error("Expected child missing");
}
ImGuiID binding_id(ImGuiWindow* content, const baseline::host::Snapshot& snapshot, int action = 0) {
    ImGuiID id=content->ID;
    const int zero=0; // Base layer.
    id=ImHashData(&action,sizeof(action),id);
    id=ImHashData(&zero,sizeof(zero),id);
    id=ImHashStr(snapshot.bindings[action].action.c_str(),0,id);
    return ImHashStr("##option",0,id);
}
void keyboard_activate(ImGuiWindow* window, ImGuiID id, const baseline::host::Snapshot& snapshot) {
    ImGui::FocusWindow(window);
    ImGui::SetFocusID(id,window);
    ImGui::GetCurrentContext()->NavDisableHighlight=false;
    ImGui::GetCurrentContext()->NavDisableMouseHover=true;
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);
    frame(snapshot);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);
    frame(snapshot);
}
void check_initial_focus(baseline::host::Snapshot snapshot, bool before_game) {
    snapshot.menu=false; frame(snapshot,before_game);
    snapshot.menu=true; frame(snapshot,before_game); frame(snapshot,before_game);
    ImGuiWindow* content=child_window("settings-content");
    require(ImGui::GetCurrentContext()->NavWindow==content &&
        ImGui::GetCurrentContext()->NavId==binding_id(content,snapshot),
        "Opening settings did not select the first setting row");
}
std::string rendered_menu_text(const baseline::host::Snapshot& snapshot);
void check_capture_return(baseline::host::Snapshot snapshot) {
    ImGuiWindow* content=child_window("settings-content");
    const ImGuiID id=binding_id(content,snapshot);
    keyboard_activate(content,id,snapshot);
    ImGuiWindow* editor=nullptr;
    for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        if (window->Active && (window->Flags&ImGuiWindowFlags_Popup)) editor=window;
    require(editor!=nullptr,"Binding row did not open its editor");
    const ImGuiID change=ImHashStr("Change",0,editor->ID);
    keyboard_activate(editor,change,snapshot);
    require(!requests.empty() && requests.back().kind==baseline::host::RequestKind::Capture &&
        requests.back().slot==0 && requests.back().action==tooie::input::Action::A,
        "Binding editor did not queue the actual primary capture");
    snapshot.capture.active=true; settle(snapshot);
    snapshot.capture.active=false;
    snapshot.bindings[0].keyboard[0]="New binding";
    settle(snapshot);
    require(ImGui::GetCurrentContext()->NavWindow==editor && ImGui::GetCurrentContext()->NavId==change &&
        rendered_menu_text(snapshot).find("Current: New binding") != std::string::npos,
        "Keyboard capture did not return directly to Change with the new value");
    trigger(snapshot, ImGuiKey_Escape);
    require(ImGui::GetCurrentContext()->NavWindow==content && ImGui::GetCurrentContext()->NavId==id,
        "Capture did not restore the original action row after relabeling");
}
void check_deep_binding(baseline::host::Snapshot snapshot) {
    using namespace baseline::host;
    auto& io = ImGui::GetIO();
    auto& context = *ImGui::GetCurrentContext();
    auto* content = child_window("settings-content");
    constexpr int action = int(tooie::input::Action::MoveLeft);
    const auto target = binding_id(content,snapshot,action);
    for (int step = 0; step < action; ++step)
        trigger(snapshot,ImGuiKey_GamepadDpadDown);
    const float scroll = content->Scroll.y;
    require(context.NavId == target && scroll > 0, "D-pad did not scroll to the deep binding");
    const auto open = [&] {
        trigger(snapshot,ImGuiKey_GamepadFaceDown);
        require(binding_editor.load() == BindingEditor::Open, "A did not open the selected remap dialog");
    };
    const auto returned = [&] {
        require(binding_editor.load() == BindingEditor::Closed && context.NavWindow == content &&
            context.NavId == target && close_requests == 0, "Back escaped the dialog or lost its row");
        require(std::abs(content->Scroll.y - scroll) < 1.f, "Closing the dialog recentered the list");
    };
    open();
    trigger(snapshot,ImGuiKey_GamepadR1);
    trigger(snapshot,ImGuiKey_GamepadFaceRight);
    returned();
    open();
    binding_editor.store(BindingEditor::Back);
    settle(snapshot);
    returned();

    requests.clear();
    open();
    trigger(snapshot,ImGuiKey_GamepadFaceDown);
    require(requests.size() == 1 && requests[0].kind == RequestKind::Capture &&
        int(requests[0].action) == action, "A on Change did not target the deep row");
    snapshot.capture.active = true;
    snapshot.capture.action = tooie::input::Action(action);
    snapshot.capture.id = 37;
    settle(snapshot);
    require(requests.size() == 1, "Waiting for input sent an extra edit");
    snapshot.capture = {};
    snapshot.bindings[action].keyboard[0] = "J";
    settle(snapshot);
    require(binding_editor.load() == BindingEditor::Open && requests.size() == 1,
        "Recorded key closed the dialog or required an extra request");
    trigger(snapshot,ImGuiKey_GamepadFaceRight);
    returned();
    open();
    io.DisplaySize = ImVec2(960,540);
    settle(snapshot);
    trigger(snapshot,ImGuiKey_Escape);
    settle(snapshot);
    require(context.NavId == target && context.NavWindow == content && close_requests == 0,
        "Resize lost the deep action or escaped Settings");
    // The selected ImGui stores navigation rectangles relative to the scrolled
    // content origin. Convert to the same coordinates as the visible bounds.
    const auto rect = ImGui::WindowRectRelToAbs(content, content->NavRectRel[ImGuiNavLayer_Main]);
    require(rect.Min.y >= content->InnerRect.Min.y - 1 && rect.Max.y <= content->InnerRect.Max.y + 1,
        "Restored row is clipped");
    trigger(snapshot,ImGuiKey_GamepadFaceRight);
    require(close_requests == 1, "B outside the editor did not close Settings exactly once");
    io.DisplaySize = ImVec2(1280,800);
    check_initial_focus(snapshot, false);
}
void focus_row(const char* label) {
    ImGuiWindow* content=child_window("settings-content");
    const ImGuiID id=ImHashStr("##option",0,content->GetID(label));
    ImGui::FocusWindow(content); ImGui::SetFocusID(id,content);
    ImGui::GetCurrentContext()->NavDisableHighlight=false;
    ImGui::GetCurrentContext()->NavDisableMouseHover=true;
}
std::string rendered_menu_text(const baseline::host::Snapshot& snapshot) {
    // Capture ImGui's own rendered help in memory. Do not use the system clipboard.
    auto& io = ImGui::GetIO();
    const auto old_callback = io.SetClipboardTextFn;
    void* old_data = io.ClipboardUserData;
    std::string rendered;
    io.ClipboardUserData = &rendered;
    io.SetClipboardTextFn = [](void* target, const char* text) {
        *static_cast<std::string*>(target) = text;
    };
    ImGui::NewFrame();
    ImGui::LogToClipboard();
    baseline::host::draw_menu(snapshot, false);
    ImGui::Render();
    io.SetClipboardTextFn = old_callback;
    io.ClipboardUserData = old_data;
    return rendered;
}
void check_profile_navigation(baseline::host::Snapshot snapshot) {
    using namespace baseline::host;
    using tooie::input::Action;
    snapshot.gamepad.connected = true;
    snapshot.focused = false;
    render::MenuNavigation navigation;
    const auto press = [&](Action action) {
        navigation.apply(snapshot, menu_bit(action));
        frame(snapshot);
        navigation.apply(snapshot, 0);
        settle(snapshot);
    };
    const int before = close_requests;
    requests.clear();
    focus_row("Toggle Talon Trot");
    settle(snapshot);
    press(Action::A);
    require(requests.size() == 1 && requests[0].preference == Preference::TalonTrotToggle &&
        close_requests == before, "Mapped A must change Toggle Talon Trot without closing Settings");
    press(Action::B);
    require(requests.size() == 1 && close_requests == before + 1,
        "Mapped B must go back once without changing the selected option");
    close_requests = before;
    requests.clear();
    const auto game_height = child_geometry("settings-content").content_height;
    press(Action::R);
    require(child_geometry("settings-content").content_height != game_height, "Mapped R did not switch tabs");
    press(Action::L);
    require(child_geometry("settings-content").content_height == game_height, "Mapped L did not return to Game");
}
void check_exit_choices(baseline::host::Snapshot snapshot) {
    using namespace baseline::host;
    snapshot.has_launcher = false;
    settle(snapshot);
    focus_row("Return to launcher");
    trigger(snapshot, ImGuiKey_GamepadFaceDown);
    require(launcher_returns == 0 && binding_editor.load() == BindingEditor::Closed,
        "Direct start offered a launcher it cannot return to");
    snapshot.has_launcher = true;
    snapshot.launcher = true;
    settle(snapshot);
    focus_row("Return to launcher");
    trigger(snapshot, ImGuiKey_GamepadFaceDown);
    require(launcher_returns == 1 && binding_editor.load() == BindingEditor::Closed,
        "Leaving pregame Settings prompted about game progress");
    snapshot.launcher = false;
    settle(snapshot);
    for (const char* action : {"Return to launcher", "Quit game"}) {
        const int returns = launcher_returns;
        const int quits = quit_requests;
        focus_row(action);
        settle(snapshot);
        const auto rendered = rendered_menu_text(snapshot);
        require(rendered.find("Current: >") == std::string::npos,
            "An exit action showed the navigation arrow as a setting");
        require(rendered.find("End this game session") != std::string::npos,
            "Missing explanation for the selected exit action");
        const auto open = [&] {
            focus_row(action);
            trigger(snapshot, ImGuiKey_GamepadFaceDown);
            auto* dialog = child_window("End session");
            require(ImGui::GetCurrentContext()->NavId == dialog->GetID("Cancel") &&
                binding_editor.load() == BindingEditor::Open && launcher_returns == returns &&
                quit_requests == quits, "The exit prompt must start on Cancel without exiting");
        };
        open();
        trigger(snapshot, ImGuiKey_GamepadFaceDown);
        require(binding_editor.load() == BindingEditor::Closed && close_requests == 0 &&
            launcher_returns == returns && quit_requests == quits,
            "A second press must cancel without passing through to Settings");
        open();
        trigger(snapshot, ImGuiKey_Escape);
        require(binding_editor.load() == BindingEditor::Closed && close_requests == 0,
            "Escape dismissed Settings instead of only the prompt");
        open();
        binding_editor.store(BindingEditor::Back);
        settle(snapshot);
        require(binding_editor.load() == BindingEditor::Closed && close_requests == 0,
            "Mapped Menu did not cancel the prompt");
        open();
        trigger(snapshot, ImGuiKey_GamepadDpadRight);
        trigger(snapshot, ImGuiKey_GamepadFaceDown);
        const bool returning = std::string(action) == "Return to launcher";
        require(launcher_returns == returns + int(returning) && quit_requests == quits + int(!returning) &&
            binding_editor.load() == BindingEditor::Closed && close_requests == 0,
            "Explicit confirmation did not submit exactly the chosen exit");
    }
    launcher_returns = quit_requests = 0;
}

void check_profiles(baseline::host::Snapshot snapshot) {
    using namespace baseline::host;
    auto& controller = snapshot.controllers.emplace_back();
    controller.selected = true;
    controller.instance = 42;
    auto* content = child_window("settings-content");
    keyboard_activate(content, content->GetID("Setup"), snapshot);
    settle(snapshot);
    controller.needs_menu_chord = true;
    for (bool enabled : {false, true}) {
        snapshot.menu_shortcut = enabled;
        settle(snapshot);
        focus_row("Use L + Start for Menu");
        requests.clear();
        trigger(snapshot, ImGuiKey_GamepadFaceDown);
        require(requests.size() == 1 && requests[0].kind == RequestKind::MenuChord &&
            requests[0].value == int(!enabled) && requests[0].controller == 42 &&
            requests[0].expected_profile == "Default", "Shortcut toggle lost the selected profile or state");
    }
    controller.needs_menu_chord = false;
    snapshot.menu_shortcut = false;
    snapshot.controller_profile_count = 15;
    snapshot.profiles.resize(15, "Other");
    focus_row("New profile layout");
    requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadRight);
    require(requests.empty(), "Browsing a layout changed the active profile");
    focus_row("Create profile");
    trigger(snapshot, ImGuiKey_GamepadFaceDown);
    require(requests.size() == 1 && requests[0].kind == RequestKind::CreateProfile &&
        requests[0].value == int(tooie::input::ControllerType::N64) &&
        requests[0].controller == 42 && requests[0].expected_profile == "Default",
        "Create did not request the chosen layout on the shown controller");
    focus_row("Duplicate profile");
    requests.clear();
    trigger(snapshot, ImGuiKey_GamepadFaceDown);
    require(requests.size() == 1 && requests[0].kind == RequestKind::DuplicateProfile &&
        requests[0].controller == 42 && requests[0].expected_profile == "Default",
        "Copy lost its source profile or refused the sixteenth slot");
    for (const int count : {16, 17}) {
        snapshot.controller_profile_count = count;
        snapshot.profiles.resize(count);
        snapshot.profiles.back() = "Existing";
        settle(snapshot);
        focus_row("Duplicate profile");
        requests.clear();
        trigger(snapshot, ImGuiKey_GamepadFaceDown);
        focus_row("Create profile");
        trigger(snapshot, ImGuiKey_GamepadFaceDown);
        require(requests.empty(), "Creating or duplicating bypassed the per-controller profile limit");
        focus_row("Controller profile");
        trigger(snapshot, ImGuiKey_GamepadDpadLeft);
        require(requests.size() == 1 && requests[0].kind == RequestKind::Profile &&
            requests[0].controller == 42 && requests[0].name == "Existing" &&
            requests[0].expected_profile == "Default", "Existing profiles above the limit must stay selectable");
    }
    keyboard_activate(content, content->GetID("Controller"), snapshot);
    settle(snapshot);
    requests.clear();
    snapshot.focused = false;
    snapshot.gamepad.connected = true;
    render::MenuNavigation navigation;
    const auto press = [&](tooie::input::Action action) {
        navigation.apply(snapshot, menu_bit(action));
        frame(snapshot);
        navigation.apply(snapshot, 0);
        settle(snapshot);
    };
    press(tooie::input::Action::A);
    press(tooie::input::Action::A);
    require(requests.size() == 1 && requests[0].kind == RequestKind::Capture &&
        requests[0].controller == 42 && requests[0].device == tooie::input::Device::Button,
        "Unfocused in-game pad could not reach Change");
    snapshot.capture.active = true;
    snapshot.capture.device = tooie::input::Device::Button;
    snapshot.suppressed = true;
    navigation.apply(snapshot, 0);
    settle(snapshot);
    snapshot.capture = {};
    snapshot.bindings[0].controller[0] = "Triangle";
    press(tooie::input::Action::B); // Captured button cannot also dismiss the editor.
    snapshot.suppressed = false;
    navigation.apply(snapshot, 0);
    settle(snapshot);
    const auto text = rendered_menu_text(snapshot);
    require(text.find("Current: Triangle") != std::string::npos && text.find("Confirm") == std::string::npos &&
        binding_editor.load() == BindingEditor::Open && requests.size() == 1,
        "Controller capture did not return to Change, Clear and Back");
    press(tooie::input::Action::A);
    require(requests.size() == 2 && requests.back().kind == RequestKind::Capture,
        "After release the controller did not return to Change");
    press(tooie::input::Action::B);
    snapshot.focused = true;
    keyboard_activate(content, content->GetID("Keyboard"), snapshot);
    settle(snapshot);
    requests.clear();
}

void check_sensitivity(baseline::host::Snapshot snapshot) {
    using namespace baseline::host;
    snapshot.preferences.first_person_aim=1;
    trigger(snapshot,ImGuiKey_GamepadR1); // Controls -> Camera
    require(snapshot.preferences.ordinary_camera == 0 && snapshot.preferences.ordinary_camera_invert == 0,
        "Third-person camera should default off and uninverted");
    settle(snapshot); focus_row("Right-stick camera"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadRight);
    require(requests.size() == 1 && requests[0].kind == RequestKind::Preference &&
        requests[0].preference == Preference::OrdinaryCamera && requests[0].value == 1,
        "Opt-in changed aim or implicitly modified a controller profile");
    snapshot.preferences.ordinary_camera = 1;
    snapshot.preferences.first_person_aim_invert = 3;
    snapshot.ordinary_camera_problem = "The right stick is bound to another action.";
    settle(snapshot);
    require(requests.size() == 1, "Enabling the camera requested a controller profile change");
    snapshot.ordinary_camera_problem.clear();
    settle(snapshot); focus_row("Camera sensitivity"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadRight);
    require(requests.size() == 1 && requests[0].preference == Preference::CameraSensitivity &&
        requests[0].value == 4, "Camera sensitivity did not advance from 3");
    settle(snapshot); focus_row("Camera deadzone"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadLeft);
    require(requests.size() == 1 && requests[0].preference == Preference::CameraDeadzone &&
        requests[0].value == 4, "Camera deadzone did not decrease from 5%");
    settle(snapshot); focus_row("Invert camera vertical"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadRight);
    require(requests.size() == 1 && requests[0].preference == Preference::OrdinaryCameraInvert &&
        requests[0].value == 2, "Camera vertical inversion inherited first-person settings");
    snapshot.preferences.ordinary_camera_invert = 2;
    settle(snapshot); focus_row("Invert camera horizontal"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadRight);
    require(requests.size() == 1 && requests[0].preference == Preference::OrdinaryCameraInvert &&
        requests[0].value == 3, "Camera horizontal inversion cleared vertical inversion");
    settle(snapshot); focus_row("Right-stick camera"); requests.clear();
    trigger(snapshot, ImGuiKey_GamepadDpadLeft);
    require(requests.size() == 1 && requests[0].preference == Preference::OrdinaryCamera &&
        requests[0].value == 0, "Turning off the camera changed the profile or aiming policy");
    snapshot.preferences.ordinary_camera = 0;
    settle(snapshot); focus_row("Aim sensitivity"); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadDpadRight);
    require(requests.size()==1 && requests.back().preference==baseline::host::Preference::FirstPersonAimSensitivity &&
        requests.back().value==101,"Actual gamepad right did not adjust sensitivity exactly once");
    snapshot.preferences.first_person_aim=0;
    settle(snapshot); focus_row("Aim sensitivity"); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadDpadRight);
    require(requests.empty(),"Disabled aim setting accepted a gamepad change");
}
void check_gamepad_settings(baseline::host::Snapshot snapshot) {
    using P=baseline::host::Preference;
    trigger(snapshot,ImGuiKey_GamepadR1); // Camera -> Display
    settle(snapshot); focus_row("Fullscreen"); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadDpadRight);
    require(requests.size()==1 && requests.back().preference==P::Fullscreen && requests.back().value==1,
        "Right did not enable the real fullscreen toggle exactly once");
    snapshot.preferences.fullscreen=1; settle(snapshot); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadDpadLeft);
    require(requests.size()==1 && requests.back().preference==P::Fullscreen && requests.back().value==0,
        "Left did not disable the real fullscreen toggle");
    settle(snapshot); focus_row("Resolution scale");
    for(int value=2;value<=8;++value) {
        requests.clear();
        if (value == 3) {
            baseline::host::render::MenuNavigation navigation;
            snapshot.gamepad.connected = true;
            snapshot.gamepad.move_x = .9f;
            navigation.apply(snapshot, 0);
            frame(snapshot);
            snapshot.gamepad.move_x = 0.f;
            navigation.apply(snapshot, 0);
            settle(snapshot);
        } else trigger(snapshot, ImGuiKey_GamepadDpadRight);
        require(requests.size()==1 && requests.back().preference==P::Resolution && requests.back().value==value,
            "Resolution skipped an integer or stepped twice");
        snapshot.preferences.resolution=value; settle(snapshot);
    }
    requests.clear(); trigger(snapshot,ImGuiKey_GamepadDpadRight);
    require(requests.empty(),"Resolution exceeded 8x");
    for(int value=7;value>=1;--value) {
        requests.clear(); trigger(snapshot,ImGuiKey_GamepadDpadLeft);
        require(requests.size()==1 && requests.back().preference==P::Resolution && requests.back().value==value,
            "Resolution did not visit every descending integer");
        snapshot.preferences.resolution=value; settle(snapshot);
    }
    focus_row("Output rate"); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadFaceDown);
    require(requests.size()==1 && requests.back().preference==P::OutputRate && requests.back().value==1,
        "A did not activate the actual output-rate cycle");
    snapshot.preferences.output_rate=1; settle(snapshot); requests.clear();
    trigger(snapshot,ImGuiKey_GamepadDpadLeft);
    require(requests.size()==1 && requests.back().preference==P::OutputRate && requests.back().value==0,
        "Left did not cycle the actual output rate back");
    for(ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
        require(!window->Active || !(window->Flags&ImGuiWindowFlags_Popup),"Choice opened a forbidden dropdown");
}
void check_mods(baseline::host::Snapshot snapshot) {
    namespace packs = baseline::packs;
    // Single-threaded fixture. No runtime, file system or dialog.
    auto page = std::make_shared<packs::Page>();
    packs::Row row;
    row.kind = "Texture pack";
    row.texture = true;
    row.enabled = true;
    for (const char* stem : {"A###icons", "B###icons"}) {
        row.id = row.title = stem;
        row.file = row.id + ".rtz";
        page->rows.push_back(row);
    }
    packs::detail::page = page;
    snapshot.launcher = true;
    packs::open_tab = true;
    settle(snapshot);
    trigger(snapshot, ImGuiKey_GamepadFaceDown);
    auto& pending = packs::detail::pending;
    require(!packs::open_tab && pending && pending->action == packs::Action::Import,
        "Mods shortcut did not focus and queue Import");
    pending.reset();
    packs::detail::busy = false;
    auto* window = child_window("settings-content");
    ImGuiID toggle = 0;
    for (const auto& pack : page->rows) {
        const auto row_id = ImHashData(pack.id.data(), pack.id.size(), window->ID);
        const auto title_id = ImHashStr(pack.title.c_str(), 0, row_id);
        const auto header = ImHashStr("##option", 0, title_id);
        keyboard_activate(window, header, snapshot);
        settle(snapshot);
        const auto controls = ImHashStr("pack controls", 0, row_id);
        toggle = ImHashStr("##option", 0, ImHashStr("Enabled", 0, controls));
        keyboard_activate(window, toggle, snapshot);
        require(pending && pending->action == packs::Action::Enable && pending->id == pack.id &&
            !pending->value && pack.enabled, "Pack controls must edit the selected full ID and leave the snapshot alone");
        pending.reset();
        packs::detail::busy = false;
        keyboard_activate(window, header, snapshot);
        settle(snapshot);
    }
    focus_row("Import texture pack");
    settle(snapshot);
    require(rendered_menu_text(snapshot).find("Copy an RTZ") != std::string::npos,
        "Launcher lost the pack import explanation");
    snapshot.launcher = false;
    settle(snapshot);
    const auto locked = rendered_menu_text(snapshot);
    require(locked.find("Return to the launcher") != std::string::npos &&
            locked.find("Copy an RTZ") == std::string::npos &&
            locked.find("IMPORT TEXTURE PACK") == std::string::npos,
        "In-game Mods still advertises the last launcher action");
    keyboard_activate(window, toggle, snapshot);
    require(!pending, "Mods controls must be unavailable during a game");
}

void check_viewport(const baseline::host::Snapshot& snapshot, ImVec2 size) {
    ImGui::GetIO().DisplaySize = size;
    settle(snapshot);
    const Geometry content = child_geometry("settings-content");
    const Geometry footer = child_geometry("settings-footer");
    const bool wide=size.x>=1100.f;
    const Geometry help=child_geometry("settings-help");
    require(content.size.y>=120.f,"Options list lost its usable height");
    if(wide) {
        require(content.size.x>size.x*.54f && content.size.x<size.x*.61f,
            "Wide options list does not use the requested 65/35 split");
        require(help.position.x>=content.position.x+content.size.x && help.size.y==content.size.y,
            "Wide help overlaps the list or has a different height");
    } else {
        require(content.size.x>=size.x*.85f && content.size.x<=size.x*.92f,
            "Compact options list is not full width");
        require(help.position.y>=content.position.y+content.size.y && help.size.y>40.f,
            "Compact help was not reserved below the list");
    }
    ImGuiWindow* options = child_window("settings-content");
    if (options->ScrollMax.x != 0) {
        std::cerr << "viewport=" << size.x << 'x' << size.y << " optionWidth=" << options->Size.x
            << " innerWidth=" << options->InnerRect.GetWidth() << " contentWidth=" << options->ContentSize.x
            << " scrollX=" << options->ScrollMax.x << " padding=" << options->WindowPadding.x << '\n';
    }
    require(options->ScrollMax.x == 0, "Options require horizontal scrolling");
    require(footer.position.y >= content.position.y + content.size.y,
        "Footer overlaps scrolling settings");
    require(footer.position.x >= 0 && footer.position.y >= 0 &&
        footer.position.x + footer.size.x <= size.x + 1 &&
        footer.position.y + footer.size.y <= size.y + 1,
        "Footer escaped the viewport");
    auto capture = snapshot;
    capture.capture.active = true;
    capture.capture.arming = true;
    capture.capture.remaining_seconds = 10;
    settle(capture);
    const Geometry captured = child_geometry("settings-content");
    const Geometry capture_footer = child_geometry("settings-footer");
    require(capture_footer.content_height <= capture_footer.size.y,
        "Capture prompt needs scrolling in its reserved footer");
    require(captured.position.x == content.position.x && captured.position.y == content.position.y &&
        captured.size.x == content.size.x && captured.size.y == content.size.y &&
        capture_footer.position.y == footer.position.y,
        "Binding capture moved the setting rows or footer");
    // Mapped tab actions must not change pages while recording a binding.
    trigger(capture, ImGuiKey_GamepadR1);
    require(child_geometry("settings-content").content_height == captured.content_height,
        "Capture admitted tab navigation");
    settle(snapshot);
    trigger(snapshot, ImGuiKey_Escape);
}
}
int main() {
    try {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.DeltaTime = 1.f / 60.f;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
        require(io.Fonts->AddFontFromFileTTF(TOOIE_UI_FONT_PATH, 18.f) != nullptr,
            "Production UI font failed to load");
        require(io.Fonts->AddFontFromFileTTF(TOOIE_UI_FONT_PATH,48.f)!=nullptr,
            "Large production UI font failed to load");
        unsigned char* pixels = nullptr;
        int width = 0, height = 0;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        baseline::host::Snapshot snapshot;
        snapshot.menu = true;
        snapshot.focused = true;
        snapshot.active_profile = "Default";
        snapshot.profiles = {"Default"};
        for (auto& row : snapshot.bindings) {
            row.action = "Game action";
            row.keyboard[0] = "Space";
        }
        snapshot.fast_forward.action = "Fast-forward";
        for (ImVec2 size : {ImVec2(960,540), ImVec2(1600,900), ImVec2(1280,720), ImVec2(640,480),
                ImVec2(1099,720), ImVec2(1100,720), ImVec2(1280,800), ImVec2(1920,1080)}) {
            check_viewport(snapshot, size);
        }
        io.DisplaySize = ImVec2(1280,800);
        settle(snapshot);
        snapshot.launcher = true;
        settle(snapshot);
        // Forward one brief Ctrl chord as the SDL backend does, including
        // the modifier bit; the following render consumes the release.
        io.DisplaySize = ImVec2(1600,900);
        settle(snapshot);
        const float game_page = child_geometry("settings-content").content_height;
        const auto ctrl_tap = [&](ImGuiKey key) {
            io.AddKeyEvent(ImGuiMod_Ctrl, true);
            io.AddKeyEvent(ImGuiKey_LeftCtrl, true);
            io.AddKeyEvent(key, true);
            io.AddKeyEvent(key, false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
            io.AddKeyEvent(ImGuiKey_LeftCtrl, false);
            frame(snapshot, true); frame(snapshot, true); frame(snapshot, true);
        };
        ctrl_tap(ImGuiKey_PageDown);
        auto* controls_page = child_window("settings-content");
        require(ImGui::GetCurrentContext()->NavId == ImHashStr("##option",0,controls_page->GetID("Controller")),
            "Ctrl+Page Down must reach the Setup controller selector first");
        require(controls_page->ContentSize.y != game_page, "Keyboard tab did not change content");
        ctrl_tap(ImGuiKey_PageUp);
        require(child_geometry("settings-content").content_height == game_page,
            "Ctrl+Page Up must return to Game");
        io.DisplaySize = ImVec2(1280,800);
        settle(snapshot);
        focus_row("Detailed F4 reports");
        trigger(snapshot,ImGuiKey_GamepadDpadRight);
        require(requests.size() == 1 && requests[0].kind == baseline::host::RequestKind::ReportDetail &&
            requests[0].value == 1, "Launcher did not offer detailed reports");
        requests.clear();
        snapshot.launcher = false;
        settle(snapshot);
        focus_row("F4 reports");
        trigger(snapshot,ImGuiKey_GamepadFaceDown);
        require(requests.empty(), "Ordinary play offered a late change to recording");
        check_profile_navigation(snapshot);
        check_exit_choices(snapshot);
        focus_row("Open report folder");
        trigger(snapshot,ImGuiKey_GamepadFaceDown);
        require(requests.size() == 1 && requests[0].kind == baseline::host::RequestKind::OpenReportFolder,
            "Folder action not queued on the host");
        requests.clear();
        trigger(snapshot,ImGuiKey_GamepadR1); // Game -> Controls
        const float controls_height=child_geometry("settings-content").content_height;
        trigger(snapshot,ImGuiKey_GamepadR1); // Camera
        const float camera_height=child_geometry("settings-content").content_height;
        require(controls_height!=camera_height,"Shoulder navigation did not reach Camera");
        trigger(snapshot,ImGuiKey_GamepadR1); // Display
        const float display_height=child_geometry("settings-content").content_height;
        require(display_height>camera_height,"Display page missing actual settings");
        trigger(snapshot,ImGuiKey_GamepadL1); // Camera
        require(child_geometry("settings-content").content_height==camera_height,
            "Mapped L did not return to Camera");
        trigger(snapshot,ImGuiKey_GamepadL1); // Controls
        require(requests.empty() && close_requests==0 && quit_requests==0,
            "Drawing or tab navigation mutated settings");
        keyboard_activate(controls_page, controls_page->GetID("Keyboard"), snapshot);
        settle(snapshot);
        check_initial_focus(snapshot, false);
        check_initial_focus(snapshot, true);
        check_capture_return(snapshot);
        check_deep_binding(snapshot);
        check_profiles(snapshot);
        check_sensitivity(snapshot);
        check_gamepad_settings(snapshot);
        check_mods(snapshot);
        ImGui::DestroyContext();
        std::cout << "Settings geometry, capture isolation, tabs and style checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
        return 1;
    }
}
