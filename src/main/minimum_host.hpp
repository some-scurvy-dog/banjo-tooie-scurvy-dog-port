#pragma once
#include "frontend_input_preference.hpp"
#include "input.hpp"
#include "details_sample.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace baseline::host {
// Pillarbox capability is latched before the guest starts. Widescreen, cutscene
// aspect and other preferences apply at their owner's next safe boundary and
// persist for the next process.
inline constexpr int fit_aspect = 4;
struct Preferences {
    int resolution = 1, output_rate = 0, manual_hz = 60;
    int texture_filter = 0, output_filter = 0; // Current RT64 defaults: three-point and pixel scaling.
    int wide = -1, native_aspect = 0, cutscene_aspect = 0;
    int vsync = -1; // Missing preserves the backend's current value.
    int fullscreen = 0;
    int quiet_talon_trot = 0;
    int talon_trot_toggle = 0;
    int first_person_aim = 0;
    int first_person_aim_sensitivity = 100;
    int first_person_aim_invert = 0; // Bit0 X, bit1 Y.
    int ordinary_camera = 0;
    int camera_sensitivity = 3;
    int camera_deadzone = 5;
    int ordinary_camera_invert = 0; // Bit0 X, bit1 Y.
    int master_volume = 100;
    int music_volume = 100;
    int rumble_strength = 100;
};
enum class Preference { Resolution, OutputRate, ManualHz, Wide, NativeAspect, CutsceneAspect, VSync, Fullscreen, QuietTalonTrot, TalonTrotToggle, FirstPersonAim, FirstPersonAimSensitivity, FirstPersonAimInvert, TextureFilter, OutputFilter, MusicVolume, RumbleStrength, MasterVolume, OrdinaryCamera, CameraSensitivity, CameraDeadzone, OrdinaryCameraInvert };
struct OutputRate { int option = 0, manual_hz = 60; };
inline uint32_t pack_output_rate(OutputRate rate) noexcept {
    return (uint32_t(rate.option) << 16) | uint32_t(rate.manual_hz);
}
inline OutputRate unpack_output_rate(uint32_t rate) noexcept {
    return {int(rate >> 16), int(rate & 0xffffu)};
}
// Types whose legends match SDL's normalized controls here. Other keeps generic SDL names.
inline bool offered_controller_labels(tooie::input::ControllerType type) noexcept {
    using T = tooie::input::ControllerType;
    return type == T::Other || type == T::Xbox || type == T::SteamDeck ||
        type == T::DualSense || type == T::DualShock || type == T::Steam || type == T::NintendoPro;
}
inline std::string controller_binding_label(tooie::input::Binding binding, tooie::input::ControllerType type) {
    return offered_controller_labels(type) && type != tooie::input::ControllerType::Other
        ? tooie::input::binding_label_for_type(binding, type) : tooie::input::binding_label(binding);
}
enum class RequestKind { Controller, Profile, ResetBindings, Capture, CancelCapture, Preference,
    ClearBinding, Modifier, DuplicateProfile, CreateProfile, ControllerLabels,
    MenuChord, ReportDetail, OpenReportFolder };
// The render owner opens and closes the modal. SDL can direct a mapped Menu
// press to it even before a recording request has been made.
enum class BindingEditor { Closed, Open, Back };
inline std::atomic<BindingEditor> binding_editor{BindingEditor::Closed};
struct Request {
    RequestKind kind{};
    int value = 0;
    tooie::input::Action action = tooie::input::Action::A;
    tooie::input::Device device = tooie::input::Device::Keyboard;
    unsigned slot = 0;
    tooie::input::BindingLayer layer = tooie::input::BindingLayer::Base;
    Preference preference{};
    std::string name;
    std::optional<SDL_JoystickID> controller; // Selected pad shown when this controller-scoped request was queued.
    std::string expected_profile;
    std::uint64_t capture_id = 0;
};
struct BindingRow {
    std::string action;
    std::array<std::string, 2> keyboard;
    std::array<std::string, 6> controller; // Button, positive axis, negative axis; two slots each.
};
struct Snapshot {
    int width = 0, height = 0, pixel_width = 0, pixel_height = 0;
    bool focused = false, minimized = false, menu = false, suppressed = false;
    baseline::host::details::Snapshot player_details;
    bool details = false, launcher = false, detailed_reports = false;
    bool has_launcher = false;
    tooie::input::MenuGamepadState gamepad;
    tooie::input::CaptureStatus capture;
    std::vector<tooie::input::ControllerInfo> controllers;
    bool controller_auto = false;
    tooie::input::ControllerType controller_layout = tooie::input::ControllerType::Other;
    tooie::input::ControllerType controller_type = tooie::input::ControllerType::Other;
    std::vector<std::string> profiles;
    size_t controller_profile_count = 0;
    std::string active_profile, notice, toast, report_status;
    std::string ordinary_camera_problem;
    std::array<BindingRow, unsigned(tooie::input::Action::Menu) + 1> bindings;
    BindingRow fast_forward; // Explicit utility row; hidden actions are not exposed.
    BindingRow held_menu; // Modified-layer Menu; controller cells only.
    tooie::input::Binding modifier{tooie::input::Device::Button, -1};
    bool menu_shortcut = false;
    tooie::input::ModifierSoloBehavior modifier_solo = tooie::input::ModifierSoloBehavior::PassThrough;
    Preferences preferences;
};
struct RenderInput {
    std::shared_ptr<const Snapshot> snapshot;
    std::deque<SDL_Event> events;
    bool reset_input = false;
    std::uint32_t pad_presses = 0; // Selected-pad taps since the last presented UI frame.
};
struct InputPublication {
    input::State physical;
    bool activity = false, focused = false, quit = false;
    bool physical_admitted = false; // Mapper admission, distinct from actual window focus.
    uint32_t aim_sample = 0, aim_policy = 0; // One admitted publication; zero when unavailable.
    bool camera_admitted = false; // Independent of first-person aim. A centered stick is still eligible.
};
// SDL owner only, except the explicitly identified render-thread methods.
void initialize(SDL_Window*, const std::filesystem::path& profile, bool allow_background_controller = false,
    int qa_rate = -1, bool qa_trot_toggle = false, bool qa_hidden = false, bool qa_silent = false);
void shutdown() noexcept;
void handle_event(const SDL_Event&);
InputPublication tick(bool gameplay);
const Preferences& latched_preferences() noexcept;
void note_game_started() noexcept;
bool menu_open() noexcept;
// Render thread: queue mutations; sticky actions survive a full queue.
bool enqueue(Request);
void request_close() noexcept;
void request_open() noexcept;
void set_launcher_active(bool) noexcept; // Main thread; pregame input belongs to the launcher.
void request_quit() noexcept;
void request_return_to_launcher() noexcept;
bool return_to_launcher_requested() noexcept;
// Main thread only (QA --report-at-script-end): the existing issue report, without the F4 key/binding/focus path.
void issue_report_now(const char* source) noexcept;
void publish_ready(bool) noexcept;
RenderInput take_render_input();
int requested_vsync() noexcept;
int requested_resolution() noexcept; // Graphics owner; range 1..8.
int requested_texture_filter() noexcept; // Graphics owner; 0 three-point, 1 bilinear.
int requested_output_filter() noexcept; // Graphics owner; 0 pixel scaling, 1 nearest, 2 linear.
int requested_cutscene_aspect() noexcept; // Guest frame/cutscene boundary.
bool requested_quiet_talon_trot() noexcept; // Guest sound-call boundary.
bool requested_talon_trot_toggle() noexcept; // Guest input/state boundary.
int requested_music_volume() noexcept; // Requested percent; guest music-update boundary.
int requested_master_volume() noexcept; // Requested percent; audio sink chunk boundary.
// Graphics owner only: consume the SDL owner's atomic requested pair.
OutputRate requested_output_rate() noexcept;
// Audio sink only: in-place master gain for one queued S16 chunk. 100 or more is
// exact identity, so the default leaves samples bit-identical; lower values
// truncate toward zero and never exceed the original magnitude.
inline void apply_master_volume(int16_t* samples, size_t count, int percent) noexcept {
    if (percent >= 100) return;
    const int32_t gain = percent > 0 ? percent : 0;
    for (size_t i = 0; i < count; ++i)
        samples[i] = int16_t(int32_t(samples[i]) * gain / 100);
}
}
