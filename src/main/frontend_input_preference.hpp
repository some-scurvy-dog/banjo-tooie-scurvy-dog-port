#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#include "SDL.h"

namespace tooie::input {
enum class Action : std::uint8_t {
    A, B, Z, Start, L, R, CUp, CDown, CLeft, CRight,
    DUp, DDown, DLeft, DRight, MoveUp, MoveDown, MoveLeft, MoveRight,
    Menu, SaveProgress, Diagnostics, IssueMarker, FastForward, SkipCutscene,
    // Retired detached free camera: persisted profile-compatibility slots only.
    // Keep values/order; they are parsed and stored but drive no live behavior.
    FreeCameraReset, FreeCameraLeft, FreeCameraRight, FreeCameraUp,
    FreeCameraDown, FreeCameraForward, FreeCameraBack, Count
};
enum class Device : std::uint8_t { Keyboard, Button, AxisPositive, AxisNegative };
struct Binding { Device device = Device::Keyboard; int code = -1; };
enum class BindingLayer : std::uint8_t { Base, Modified };
enum class ModifierSoloBehavior : std::uint8_t { PassThrough, ModifierOnly };
// Keep existing persisted enum values stable; new labels are appended.
enum class ControllerType : std::uint8_t { N64, DualSense, Xbox, NintendoPro, Steam, Other, DualShock, GameCube, SteamDeck };
struct ControllerInfo {
    SDL_JoystickID instance = -1;
    std::string guid, name; // Legacy identity and hardware product name (SDL fallback).
    bool selected = false, rumble = false;
    std::string stable_id, friendly_name, serial, path;
    std::string mapping_name; // SDL mapping name, also identifies classic controller mappings.
    std::string sdl_guid;
    std::uint16_t vendor = 0, product = 0;
    bool ambiguous = false; // Identical identities cannot be restored individually.
    bool needs_menu_chord = false; // Host offers the selected profile's L + Start shortcut.
};
struct CaptureStatus {
    bool active = false, arming = false;
    int remaining_seconds = 0;
    Action action = Action::A;
    Device device = Device::Keyboard;
    unsigned slot = 0;
    std::uint64_t id = 0; // Ignore cancellations queued for an older recording.
};
struct Snapshot { std::uint16_t buttons = 0; float x = 0, y = 0, right_x = 0, right_y = 0; bool game_enabled = false; std::uint16_t independent_buttons = 0; };
// Both held input and taps carry the selected profile's logical actions.
constexpr std::uint32_t menu_bit(Action action) { return 1u << unsigned(action); }
struct MenuGamepadState {
    bool connected = false;
    std::uint32_t actions = 0, presses = 0;
    float move_x = 0, move_y = 0;
    std::uint64_t mapping_revision = 0;
};
const char* action_name(Action action) noexcept;
Binding get_binding(Action action, Device device, unsigned slot = 0);
void set_binding(Action action, Binding binding, unsigned slot = 0);
Binding get_binding(Action action, Device device, BindingLayer layer, unsigned slot = 0);
void set_binding(Action action, Binding binding, BindingLayer layer, unsigned slot = 0);
void reset_keyboard_bindings();
std::string binding_label(Binding binding);
std::string binding_label_for_type(Binding binding, ControllerType type);
const char* controller_type_name(ControllerType type) noexcept;
void begin_capture(Action action, Device device, unsigned slot = 0);
void begin_capture(Action action, Device device, unsigned slot, BindingLayer layer);
void cancel_capture() noexcept;
// SDL baseline owner: release capture only, preserving focus/menu release guards.
void abandon_baseline_capture() noexcept;
bool capture_active() noexcept;
CaptureStatus capture_status() noexcept;
bool input_suppressed() noexcept;
std::vector<ControllerInfo> controllers();
SDL_JoystickID selected_controller_instance() noexcept;
bool select_controller(SDL_JoystickID instance);
std::string selected_device_id();
std::string preferred_device_id(); // Saved identity, even while the device is missing.
bool controller_auto_selection() noexcept;
std::string selected_friendly_name();
void set_selected_friendly_name(std::string name);
ControllerType selected_controller_layout();
ControllerType selected_controller_type();
void set_selected_controller_type(ControllerType type);
std::vector<std::string> controller_profiles();
size_t controller_profile_count();
std::string active_controller_profile();
// True when this session's controller profile edits are not saved: a stored profile string
// could not be read or kept exactly (saving is refused and both strings stay unchanged), or
// the selected controller's stored entry is kept verbatim. The mapping UI shows a notice.
bool saved_profiles_unreadable();
bool create_controller_profile(std::string name);
bool create_profile_from_layout(ControllerType layout);
bool select_controller_profile(std::string name);
bool rename_controller_profile(std::string name);
void reset_active_controller_profile();
bool delete_controller_profile(std::string name);
bool menu_shortcut_enabled();
void set_menu_shortcut(bool enabled);
Binding get_modifier_binding();
void set_modifier_binding(Binding binding);
ModifierSoloBehavior get_modifier_solo_behavior();
void set_modifier_solo_behavior(ModifierSoloBehavior behavior);
bool set_trigger_thresholds(int press_percent, int release_percent);
std::pair<int, int> get_trigger_thresholds();
std::string preferred_guid();
void set_preferred_guid(std::string guid);
void initialize_settings(const std::filesystem::path& config_root, bool baseline_background_controller = false);
void shutdown() noexcept;
void handle_event(const SDL_Event& event, bool menu_navigation = false);
void tick(SDL_Window* window, bool gameplay, bool menu_open, bool launcher_open = false);
Snapshot snapshot() noexcept;
std::uint16_t consume_transient_buttons(std::uint16_t* independent = nullptr) noexcept;
// SDL owner consumes mapped edges/held activity once per Player publication.
bool consume_mapped_activity() noexcept;
MenuGamepadState menu_gamepad_state() noexcept;
bool game_input_disabled() noexcept;
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
// May be requested off the SDL thread while the guest lease is held; the UI
// thread applies edge/capture cleanup before its next event or input poll.
void persistent_reset_transients() noexcept;
#endif
void get_right_analog(int port, float* x, float* y) noexcept;
// SDL owner only. Empty when the selected pad and profile support the
// ordinary camera. Menus and gameplay state gate delivery separately.
const char* ordinary_camera_problem() noexcept;
// SDL owner, immediately after tick. Uses that tick's gated, positive-up
// sample. False clears both outputs. Does not consume or suppress any C input.
bool ordinary_camera_stick(bool opted_in, float& x, float& y, bool* reserve = nullptr, int deadzone_percent = 5) noexcept;
void set_rumble(int port, bool enabled) noexcept;
bool physical_controller() noexcept;
bool rumble_capable() noexcept;
void post_diagnostics_toggle() noexcept;
bool consume_diagnostics_toggle() noexcept;
void post_issue_marker() noexcept;
bool consume_issue_marker() noexcept;
enum class DiscreteInputAction : std::uint32_t { SaveProgress, ToggleDiagnostics, MarkIssue, FastForward, SkipCutscene };
struct InputDebugSnapshot {
    std::uint64_t total_keydowns = 0, relevant_keydowns = 0, escape_keydowns = 0,
        return_keydowns = 0, function_keydowns = 0, accepted_save_progress = 0,
        accepted_diagnostics = 0, accepted_issue_markers = 0,
        accepted_fast_forward = 0, accepted_cutscene_skips = 0;
    std::uint32_t last_scancode = 0;
    bool last_repeat = false, last_game_started = false, last_keyboard_focus = false,
        last_all_input_disabled = false, last_context_capture = false,
        last_binding_scan = false, last_skip_events = false;
};
void note_relevant_keydown(std::uint32_t scancode, bool repeat, bool game_started,
    bool keyboard_focus, bool all_input_disabled, bool context_capture,
    bool binding_scan, bool skip_events) noexcept;
void note_discrete_action(DiscreteInputAction action) noexcept;
InputDebugSnapshot input_debug_snapshot() noexcept;
} // namespace tooie::input
