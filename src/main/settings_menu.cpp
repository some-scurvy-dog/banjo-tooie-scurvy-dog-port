// Settings menu widget tree. Everything here draws from one immutable host
// Snapshot and only queues the host's typed Requests; the SDL owner applies and
// persists them. Nothing here reads game state or writes settings directly.
#include "main/settings_menu.hpp"
#include "../../include/first_person_aim_abi.h"
#include "main/frontend_render.hpp"
#include "minimum_host.hpp"
#include "imgui/imgui.h"
#include <algorithm>
#include <initializer_list>
#include <string>
#include <utility>

namespace baseline::host {
namespace {
using tooie::input::Action;
using tooie::input::Binding;
using tooie::input::BindingLayer;
using tooie::input::ControllerType;
using tooie::input::Device;

constexpr ImGuiTableFlags binding_table_flags =
    ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp;

void preference(Preference key, int value) {
    Request request;
    request.kind = RequestKind::Preference;
    request.preference = key;
    request.value = value;
    enqueue(std::move(request));
}

// A controller-scoped request carrying the controller shown when it was queued.
Request controller_request(RequestKind kind, SDL_JoystickID shown_controller) {
    Request request;
    request.kind = kind;
    request.controller = shown_controller;
    return request;
}

// Selects a controller by instance; -1 selects automatic choice.
void choose_controller(int instance) {
    Request request;
    request.kind = RequestKind::Controller;
    request.value = instance;
    enqueue(std::move(request));
}

// Narrow windows shrink this tab's controls so its widest label stays visible
// beside them; wider windows keep ImGui's default width. Pair with PopItemWidth.
void push_label_room(std::initializer_list<const char*> labels) {
    float label = 0;
    for (const char* text : labels) {
        label = std::max(label, ImGui::CalcTextSize(text).x);
    }
    const float room = ImGui::GetContentRegionAvail().x - label - ImGui::GetStyle().ItemInnerSpacing.x;
    ImGui::PushItemWidth(std::max(1.f, std::min(ImGui::CalcItemWidth(), room)));
}

void note(const char* text) {
    ImGui::PushTextWrapPos(0.f);
    ImGui::TextDisabled("%s", text);
    ImGui::PopTextWrapPos();
}

const char* status_text(render::Status value) {
    switch (value) {
    case render::Status::Applied:
        return "Applied";
    case render::Status::Unsupported:
        return "Unavailable";
    default:
        return "Pending";
    }
}

const std::string& display_name(const tooie::input::ControllerInfo& pad) {
    return pad.friendly_name.empty() ? pad.name : pad.friendly_name;
}

const char* label_type_name(ControllerType type) {
    return type == ControllerType::Other ? "Default (SDL)" : tooie::input::controller_type_name(type);
}

std::string binding_name(Binding binding, ControllerType type) {
    return binding.code < 0 ? std::string("None") : controller_binding_label(binding, type);
}

#if BASELINE_PLAYER && BASELINE_FIRST_PERSON_AIM
void aim_options(const Preferences& prefs) {
    bool aim = prefs.first_person_aim != 0;
    if (ImGui::Checkbox("First-person aiming with right stick", &aim)) {
        preference(Preference::FirstPersonAim, int(aim));
    }
    ImGui::TextWrapped("Uses the selected controller's right stick where the game supports it.");
    if (!aim) {
        return;
    }

    int sensitivity = prefs.first_person_aim_sensitivity;
    if (ImGui::SliderInt("Aim sensitivity", &sensitivity, TOOIE_FP_AIM_SENSITIVITY_MIN,
            TOOIE_FP_AIM_SENSITIVITY_MAX, "%d%%")) {
        preference(Preference::FirstPersonAimSensitivity, sensitivity);
    }

    bool invert_x = (prefs.first_person_aim_invert & 1) != 0;
    bool invert_y = (prefs.first_person_aim_invert & 2) != 0;
    // Draw both checkboxes every frame before checking for a change.
    const bool changed_x = ImGui::Checkbox("Invert aim horizontal", &invert_x);
    const bool changed_y = ImGui::Checkbox("Invert aim vertical", &invert_y);
    if (changed_x || changed_y) {
        int invert_bits = 0;
        if (invert_x) {
            invert_bits |= 1; // bit 0: horizontal
        }
        if (invert_y) {
            invert_bits |= 2; // bit 1: vertical
        }
        preference(Preference::FirstPersonAimInvert, invert_bits);
    }
}
#endif

// Draws the controller combo and returns the controller the menu shows, or -1.
SDL_JoystickID controller_choice(const Snapshot& snapshot) {
    SDL_JoystickID shown_controller = -1;
    std::string preview = snapshot.controller_auto ? "Automatic" : "No controller selected";
    for (const auto& pad : snapshot.controllers) {
        if (!pad.selected) {
            continue;
        }
        shown_controller = pad.instance;
        preview = snapshot.controller_auto ? "Automatic: " + display_name(pad) : display_name(pad);
    }

    if (ImGui::BeginCombo("Controller", preview.c_str())) {
        if (ImGui::Selectable("Automatic", snapshot.controller_auto)) {
            choose_controller(-1);
        }
        for (const auto& pad : snapshot.controllers) {
            ImGui::PushID(pad.instance);
            if (ImGui::Selectable(display_name(pad).c_str(), pad.selected && !snapshot.controller_auto)) {
                choose_controller(pad.instance);
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    return shown_controller;
}

#if BASELINE_PLAYER
void rumble_option(const Snapshot& snapshot) {
    const bool selected_rumbles = std::any_of(snapshot.controllers.begin(), snapshot.controllers.end(),
        [](const auto& pad) { return pad.selected && pad.rumble; });
    if (!selected_rumbles) {
        return;
    }

    int strength = snapshot.preferences.rumble_strength;
    if (ImGui::SliderInt("Rumble strength", &strength, 0, 100, "%d%%")) {
        preference(Preference::RumbleStrength, strength);
    }
    ImGui::TextWrapped("Rumble strength is shared by all controllers and applies to the selected one. 0 turns rumble off.");
}
#endif

void profile_options(const Snapshot& snapshot, SDL_JoystickID shown_controller, bool has_controller) {
    ImGui::BeginDisabled(snapshot.capture.active); // The host also refuses this switch during capture.
    if (ImGui::BeginCombo("Controller profile", snapshot.active_profile.c_str())) {
        for (const auto& profile : snapshot.profiles) {
            if (ImGui::Selectable(profile.c_str(), profile == snapshot.active_profile)) {
                Request request = controller_request(RequestKind::Profile, shown_controller);
                request.name = profile;
                enqueue(std::move(request));
            }
        }
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();

    ImGui::BeginDisabled(!has_controller || snapshot.capture.active);
    if (ImGui::Button("Duplicate profile")) {
        enqueue(controller_request(RequestKind::DuplicateProfile, shown_controller));
    }
    // Keep the second button on the same row only when it fits beside the first.
    const auto& style = ImGui::GetStyle();
    const float row_needed = ImGui::GetItemRectSize().x + style.ItemSpacing.x +
        ImGui::CalcTextSize("Create direct-C profile").x + 2 * style.FramePadding.x;
    if (ImGui::GetContentRegionAvail().x >= row_needed) {
        ImGui::SameLine();
    }
    if (ImGui::Button("Create direct-C profile")) {
        enqueue(controller_request(RequestKind::CreateDirectCProfile, shown_controller));
    }
    ImGui::EndDisabled();

    note("Duplicate copies this controller's current bindings into a new profile and switches to it.");
    ImGui::TextWrapped("Creates and selects a new profile with all four C directions on buttons and triggers. Existing profiles and keyboard bindings are unchanged. The right stick does not drive C buttons here; first-person aiming remains its own option.");
}

void label_options(const Snapshot& snapshot, SDL_JoystickID shown_controller, bool has_controller) {
    const ControllerType shown_type =
        offered_controller_labels(snapshot.controller_type) ? snapshot.controller_type : ControllerType::Other;
    ImGui::BeginDisabled(!has_controller || snapshot.capture.active);
    if (ImGui::BeginCombo("Controller button labels", label_type_name(shown_type))) {
        for (auto type : {ControllerType::Other, ControllerType::Xbox, ControllerType::DualSense,
                ControllerType::DualShock, ControllerType::Steam, ControllerType::SteamDeck, ControllerType::N64,
                ControllerType::NintendoPro, ControllerType::GameCube}) {
            if (!offered_controller_labels(type)) {
                continue;
            }
            if (ImGui::Selectable(label_type_name(type), type == shown_type)) {
                Request request = controller_request(RequestKind::ControllerLabels, shown_controller);
                request.value = int(type);
                enqueue(std::move(request));
            }
        }
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();
    note("Changes labels only, for this controller. SDL mappings and bindings stay the same.");
}

void capture_prompt(const tooie::input::CaptureStatus& capture) {
    ImGui::TextWrapped("%s", capture.arming
        ? "Release the controls, then press a new binding. Escape cancels."
        : "Press the new binding. Escape cancels.");
    ImGui::Text("%d seconds remaining", capture.remaining_seconds);
    if (ImGui::Button("Cancel binding")) {
        Request request;
        request.kind = RequestKind::CancelCapture;
        enqueue(std::move(request));
    }
}

// What the binding tables edit during one frame.
struct BindingTarget {
    const Snapshot& snapshot;
    SDL_JoystickID shown_controller;
    bool keyboard;   // Binding type Keyboard; otherwise the shown controller's buttons.
    bool capturable; // Keyboard, or a selected controller exists.
};

// Keyboard cells show one label. Controller cells join the non-empty labels of
// the three controller binding kinds with " / "; row.controller stores two
// slots for each kind at index kind * 2 + slot.
std::string cell_label(const BindingRow& row, unsigned slot, bool keyboard) {
    if (keyboard) {
        return row.keyboard[slot];
    }
    std::string label;
    for (unsigned kind = 0; kind < 3; ++kind) {
        const std::string& binding = row.controller[kind * 2 + slot];
        if (binding.empty()) {
            continue;
        }
        if (!label.empty()) {
            label += " / ";
        }
        label += binding;
    }
    return label;
}

// One Primary/Secondary cell: the binding button arms capture and Clear removes
// the binding. Both address the same action, layer, device and slot.
void binding_cell(const BindingTarget& target, const BindingRow& row, Action action, unsigned slot,
        BindingLayer layer) {
    ImGui::TableSetColumnIndex(int(slot + 1));
    ImGui::PushID(int(slot));
    ImGui::PushID(int(layer));

    const std::string label = cell_label(row, slot, target.keyboard);
    const Device device = target.keyboard ? Device::Keyboard : Device::Button;
    const auto binding_request = [&](RequestKind kind) {
        Request request;
        request.kind = kind;
        if (!target.keyboard) {
            request.controller = target.shown_controller;
        }
        request.action = action;
        request.layer = layer;
        request.device = device;
        request.slot = slot;
        return request;
    };

    ImGui::BeginDisabled(!target.capturable);
    const float clear_width = ImGui::CalcTextSize("Clear").x + 2 * ImGui::GetStyle().FramePadding.x;
    const float binding_width = std::max(1.f,
        ImGui::GetContentRegionAvail().x - clear_width - ImGui::GetStyle().ItemSpacing.x);
    const char* shown_label = label.empty() ? "Unbound" : label.c_str();
    if (ImGui::Button(shown_label, ImVec2(binding_width, 0)) && target.capturable) {
        enqueue(binding_request(RequestKind::Capture));
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(target.snapshot.capture.active);
    if (ImGui::Button("Clear", ImVec2(clear_width, 0)) && target.capturable) {
        enqueue(binding_request(RequestKind::ClearBinding));
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();

    ImGui::PopID();
    ImGui::PopID();
}

void setup_binding_columns(float action_width) {
    ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, action_width);
    ImGui::TableSetupColumn("Primary", ImGuiTableColumnFlags_WidthStretch, 1.f);
    ImGui::TableSetupColumn("Secondary", ImGuiTableColumnFlags_WidthStretch, 1.f);
    ImGui::TableHeadersRow();
}

// Base-layer bindings for every game action, then the player's utility row.
void base_binding_table(const BindingTarget& target) {
    const Snapshot& snapshot = target.snapshot;
    if (!ImGui::BeginTable("bindings", 3, binding_table_flags)) {
        return;
    }

    float action_width = ImGui::CalcTextSize("Action").x;
    for (const auto& row : snapshot.bindings) {
        action_width = std::max(action_width, ImGui::CalcTextSize(row.action.c_str()).x);
    }
#if BASELINE_PLAYER
    action_width = std::max(action_width, ImGui::CalcTextSize(snapshot.fast_forward.action.c_str()).x);
#endif
    setup_binding_columns(action_width);

    unsigned row_count = unsigned(snapshot.bindings.size());
#if BASELINE_PLAYER
    row_count += 1; // The fast-forward utility row follows the game actions.
#endif
    for (unsigned row_index = 0; row_index < row_count; ++row_index) {
        const bool utility = row_index == snapshot.bindings.size();
        const Action action = utility ? Action::FastForward : Action(row_index);
        const BindingRow& row = utility ? snapshot.fast_forward : snapshot.bindings[row_index];
        ImGui::PushID(int(action));
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.action.c_str());
        for (unsigned slot = 0; slot < 2; ++slot) {
            binding_cell(target, row, action, slot, BindingLayer::Base);
        }
        ImGui::PopID();
    }
    ImGui::EndTable();
}

void modifier_option(const BindingTarget& target, Binding binding) {
    const Snapshot& snapshot = target.snapshot;
    const std::string label = binding_name(binding, snapshot.controller_type);
    const bool selected = binding.device == snapshot.modifier.device && binding.code == snapshot.modifier.code;
    if (ImGui::Selectable(label.c_str(), selected)) {
        Request request = controller_request(RequestKind::Modifier, target.shown_controller);
        request.device = binding.device;
        request.value = binding.code;
        enqueue(std::move(request));
    }
}

// The modified-layer Menu row, drawn only while a profile modifier is set.
void held_menu_table(const BindingTarget& target) {
    if (!ImGui::BeginTable("modified-menu", 3, binding_table_flags)) {
        return;
    }
    const char* held_label = "Open Menu (hold modifier)";
    setup_binding_columns(std::max(ImGui::CalcTextSize("Action").x, ImGui::CalcTextSize(held_label).x));
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(held_label);
    for (unsigned slot = 0; slot < 2; ++slot) {
        binding_cell(target, target.snapshot.held_menu, Action::Menu, slot, BindingLayer::Modified);
    }
    ImGui::EndTable();
}

void modifier_options(const BindingTarget& target) {
    const Snapshot& snapshot = target.snapshot;
    const Binding& modifier = snapshot.modifier;
    const std::string current = binding_name(modifier, snapshot.controller_type);

    ImGui::BeginDisabled(snapshot.capture.active);
    if (ImGui::BeginCombo("Profile modifier", current.c_str())) {
        modifier_option(target, {Device::Button, -1});
        for (int button = 0; button < SDL_CONTROLLER_BUTTON_MAX; ++button) {
            modifier_option(target, {Device::Button, button});
        }
        modifier_option(target, {Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERLEFT});
        modifier_option(target, {Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT});
        ImGui::EndCombo();
    }
    ImGui::EndDisabled();
    ImGui::TextWrapped("The modifier applies to the whole controller profile. None disables modified bindings without clearing them.");
    if (modifier.code < 0) {
        return;
    }

    ImGui::TextWrapped("Hold the modifier first; pressing the second control first also sends it to the game. When recording, press only the second control.");
    if (snapshot.modifier_solo == tooie::input::ModifierSoloBehavior::ModifierOnly) {
        ImGui::TextWrapped("This saved profile suppresses the modifier's normal action while it is held.");
    } else {
        ImGui::TextWrapped("The modifier's own action still reaches the game, including during the combination.");
    }
    held_menu_table(target);
}

void binding_options(const Snapshot& snapshot, SDL_JoystickID shown_controller, bool has_controller) {
    // Menu-local choice of binding set (0 Keyboard, 1 Controller); not a saved preference.
    static int binding_type = 0;
    ImGui::Combo("Binding type", &binding_type, "Keyboard\0Controller\0");
    const bool keyboard = binding_type == 0;
    const bool capturable = keyboard || has_controller;
    if (!capturable) {
        ImGui::TextWrapped("Connect or select a controller to change its bindings.");
    }
    if (snapshot.capture.active) {
        capture_prompt(snapshot.capture);
    }

    const BindingTarget target{snapshot, shown_controller, keyboard, capturable};
    base_binding_table(target);
    if (!keyboard && capturable) {
        modifier_options(target);
    }
}

void controls(const Snapshot& snapshot) {
    push_label_room({"Aim sensitivity", "Controller", "Rumble strength", "Controller profile",
        "Controller button labels", "Binding type", "Profile modifier"});
#if BASELINE_PLAYER && BASELINE_FIRST_PERSON_AIM
    aim_options(snapshot.preferences);
#endif
#if BASELINE_PLAYER && BASELINE_TROT_TOGGLE
    bool toggle = snapshot.preferences.talon_trot_toggle != 0;
    if (ImGui::Checkbox("Talon Trot: press Z again to stop", &toggle)) {
        preference(Preference::TalonTrotToggle, int(toggle));
    }
    ImGui::TextWrapped("Turning off restores hold-Z now. Turning on applies when you next enter Talon Trot.");
#endif

    const SDL_JoystickID shown_controller = controller_choice(snapshot);
#if BASELINE_PLAYER
    rumble_option(snapshot);
#endif
    const bool has_controller = std::any_of(snapshot.controllers.begin(), snapshot.controllers.end(),
        [](const auto& pad) { return pad.selected; });
    profile_options(snapshot, shown_controller, has_controller);
    label_options(snapshot, shown_controller, has_controller);
    binding_options(snapshot, shown_controller, has_controller);

#if BASELINE_PLAYER
    ImGui::TextWrapped("Hold Fast-forward for 2x speed with audio muted.");
#endif
    ImGui::TextWrapped("Escape opens and closes this menu. During binding capture it cancels.");
    if (ImGui::Button("Reset bindings")) {
        enqueue(controller_request(RequestKind::ResetBindings, shown_controller));
    }
    ImGui::PopItemWidth();
}

void video(const Snapshot& snapshot) {
    const auto& prefs = snapshot.preferences;
    push_label_room({"Resolution scale", "Output rate", "Manual rate", "Texture filtering", "Output scaling",
        "Widescreen", "Gameplay aspect", "Cutscene aspect"});
#if BASELINE_PLAYER
    ImGui::TextWrapped("Resolution, output rate, texture filtering, output scaling, Widescreen, gameplay aspect, Cutscene aspect, VSync and fullscreen apply now. On/Off overrides the in-game widescreen option; Use game setting follows it.");
    bool fullscreen = prefs.fullscreen != 0;
    if (ImGui::Checkbox("Fullscreen", &fullscreen)) {
        preference(Preference::Fullscreen, int(fullscreen));
    }
#else
    ImGui::TextWrapped("Display settings except VSync take effect next launch.");
#endif

    int resolution = prefs.resolution;
    if (ImGui::SliderInt("Resolution scale", &resolution, 1, 8, "%dx")) {
        preference(Preference::Resolution, resolution);
    }

    // The manual-rate slider follows this frame's combo choice.
    int rate = prefs.output_rate;
    if (ImGui::Combo("Output rate", &rate, "Default (Original)\0Original\0Display\0Manual\0")) {
        preference(Preference::OutputRate, rate);
    }
    const int manual_rate_option = 3;
    if (rate == manual_rate_option) {
        int hz = prefs.manual_hz;
        if (ImGui::SliderInt("Manual rate", &hz, 20, 360, "%d Hz")) {
            preference(Preference::ManualHz, hz);
        }
    }

#if BASELINE_PLAYER
    int texture = prefs.texture_filter;
    if (ImGui::Combo("Texture filtering", &texture, "N64 three-point (original)\0Standard bilinear\0")) {
        preference(Preference::TextureFilter, texture);
    }
    int output = prefs.output_filter;
    if (ImGui::Combo("Output scaling", &output, "Pixel scaling (default)\0Nearest\0Linear\0")) {
        preference(Preference::OutputFilter, output);
    }
    note("Texture filtering smooths game textures; it does not add mipmaps. Output scaling changes only how the final image fits the window.");
#endif

    // Stored -1 use game, 0 off, 1 on; shown as combo entries 0..2.
    int wide = prefs.wide + 1;
    if (ImGui::Combo("Widescreen", &wide, "Use game setting\0Off\0On\0")) {
        preference(Preference::Wide, wide - 1);
    }
    int aspect = prefs.native_aspect;
    if (ImGui::Combo("Gameplay aspect", &aspect,
            "16:9\0" "21:9\0" "32:9\0" "43:18\0" "Fit window (16:9\xe2\x80\x93" "32:9)\0")) {
        preference(Preference::NativeAspect, aspect);
    }
    note("Gameplay aspect is used when the game is widescreen.");
    int cutscene = prefs.cutscene_aspect;
    if (ImGui::Combo("Cutscene aspect", &cutscene, "Original (4:3)\0Match gameplay\0")) {
        preference(Preference::CutsceneAspect, cutscene);
    }

    // Without a saved VSync preference the checkbox shows the backend's current state.
    bool vsync = prefs.vsync < 0 ? render::effective_vsync() : prefs.vsync != 0;
    if (ImGui::Checkbox("VSync", &vsync)) {
        preference(Preference::VSync, int(vsync));
    }
    ImGui::Text("VSync: %s", status_text(render::vsync_status()));
    ImGui::Text("Aspect request: %s", status_text(render::aspect_status()));
    ImGui::PopItemWidth();
}

#if BASELINE_PLAYER
void audio(const Snapshot& snapshot) {
    const auto& prefs = snapshot.preferences;
    int master_volume = prefs.master_volume;
    if (ImGui::SliderInt("Master volume", &master_volume, 0, 100, "%d%%")) {
        preference(Preference::MasterVolume, master_volume);
    }
    ImGui::TextWrapped("Scales all game audio, including music and sound effects. "
        "Music volume below applies on top of this setting. Applies to the next audio the game sends.");

    int music_volume = prefs.music_volume;
    if (ImGui::SliderInt("Music volume", &music_volume, 0, 100, "%d%%")) {
        preference(Preference::MusicVolume, music_volume);
    }
    ImGui::TextWrapped("Scales sequenced music, including jingles and cues. "
        "Positional sound effects are unaffected. The game requests the new volume on its next update. "
        "If its audio queue is full, later music-volume requests still use this setting.");

#if BASELINE_QUIET_TROT
    bool quiet = prefs.quiet_talon_trot != 0;
    if (ImGui::Checkbox("Mute Talon Trot movement sound", &quiet)) {
        preference(Preference::QuietTalonTrot, int(quiet));
    }
    ImGui::TextWrapped("Applies on the next movement sound. Long-legged and stilt movement sounds are unchanged.");
#endif
}
#endif

void settings_tabs(const Snapshot& snapshot) {
    if (!ImGui::BeginTabBar("settings")) {
        return;
    }
    if (ImGui::BeginTabItem("Controls")) {
        controls(snapshot);
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Video")) {
        video(snapshot);
        ImGui::EndTabItem();
    }
#if BASELINE_PLAYER
    if (ImGui::BeginTabItem("Audio")) {
        audio(snapshot);
        ImGui::EndTabItem();
    }
#endif
    ImGui::EndTabBar();
}

// Issue-marker confirmation, bottom-left of the work area; never takes input or focus.
void draw_toast(const std::string& toast) {
    const auto* viewport = ImGui::GetMainViewport();
    const ImVec2 corner(viewport->WorkPos.x + 12.f, viewport->WorkPos.y + viewport->WorkSize.y - 12.f);
    ImGui::SetNextWindowPos(corner, ImGuiCond_Always, ImVec2(0, 1));
    const ImGuiWindowFlags toast_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("##issue-marker-toast", nullptr, toast_flags)) {
        ImGui::TextUnformatted(toast.c_str());
    }
    ImGui::End(); // Paired with Begin even when Begin returns false.
}

// Area available to the settings window: the main viewport's work area less a
// margin of up to 12 px per side, never smaller than 1x1.
struct SettingsArea {
    ImVec2 origin;
    ImVec2 size;
};

SettingsArea settings_area(const ImGuiViewport& viewport) {
    const ImVec2 margin(std::min(12.f, std::max(0.f, (viewport.WorkSize.x - 1.f) / 2.f)),
                        std::min(12.f, std::max(0.f, (viewport.WorkSize.y - 1.f) / 2.f)));
    const ImVec2 size(std::max(1.f, viewport.WorkSize.x - 2 * margin.x),
                      std::max(1.f, viewport.WorkSize.y - 2 * margin.y));
    const ImVec2 origin(viewport.WorkPos.x + margin.x, viewport.WorkPos.y + margin.y);
    return {origin, size};
}

// Keeps the current window inside the area after a move or resize.
void keep_window_inside(const SettingsArea& area) {
    const ImVec2 position = ImGui::GetWindowPos();
    const ImVec2 window_size = ImGui::GetWindowSize();
    const ImVec2 furthest(std::max(area.origin.x, area.origin.x + area.size.x - window_size.x),
                          std::max(area.origin.y, area.origin.y + area.size.y - window_size.y));
    ImGui::SetWindowPos(ImVec2(std::clamp(position.x, area.origin.x, furthest.x),
                               std::clamp(position.y, area.origin.y, furthest.y)));
}
}

void draw_menu(const Snapshot& snapshot) {
    if (!snapshot.toast.empty()) {
        draw_toast(snapshot.toast);
    }
    if (!snapshot.menu) {
        return;
    }

    const SettingsArea area = settings_area(*ImGui::GetMainViewport());
    ImGui::SetNextWindowSizeConstraints(ImVec2(1, 1), area.size);
    ImGui::SetNextWindowSize(ImVec2(std::min(720.f, area.size.x), std::min(620.f, area.size.y)), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(area.origin, ImGuiCond_FirstUseEver);

    bool open = true;
    // A permanent scrollbar keeps tab content width fixed: an automatic one is
    // chosen from the previous frame and resizes stretch columns one frame late.
    const ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysVerticalScrollbar;
    if (ImGui::Begin("Banjo-Tooie settings", &open, window_flags)) {
        keep_window_inside(area);
        if (!snapshot.notice.empty()) {
            ImGui::TextWrapped("%s", snapshot.notice.c_str());
        }
        settings_tabs(snapshot);
        ImGui::Separator();
        if (ImGui::Button("Resume")) {
            request_close();
        }
        ImGui::SameLine();
        if (ImGui::Button("Quit")) {
            request_quit();
        }
    }
    ImGui::End(); // Paired with Begin even when Begin returns false.
    // The window's close button resumes, like Resume.
    if (!open) {
        request_close();
    }
}
}
