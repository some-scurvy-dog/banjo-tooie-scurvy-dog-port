#include "minimum_host.hpp"
#include "../../include/first_person_aim_abi.h"
#include <cmath>
#include "frontend_input_host.hpp"
#include "frontend_config.hpp"
#include "widescreen.hpp"
#include "game/presentation_config.hpp"
#if BASELINE_PLAYER
#include "virtual_clock.hpp"
#include "player_version.hpp"
#include "issue_evidence.hpp"
#include "json/json.hpp"
#endif
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <optional>
#include <stdexcept>

namespace baseline::host {
namespace {
SDL_Window* window = nullptr; // SDL owner, never dereferenced by Draw.
Uint32 window_id = 0;
bool hidden_game_test = false;
bool silent_test = false;
bool focused = false, previously_ready = false, quarantine = false;
bool reported_unready = false, initialized = false;
// SDL-computed request bits; UINT32_MAX means no publication yet. The callee masks flags.
uint32_t published_live_aspect = UINT32_MAX;
std::atomic<bool> menu{false}, ready{false}, started{false};
std::atomic<bool> launcher_active{false}, sticky_open{false};
bool has_launcher = false; // SDL owner. Direct starts never enter the launcher.
// Only the SDL owner accepts a restart. A window close or explicit Quit
// always wins, including when a renderer request arrives during shutdown.
enum class ExitIntent { None, ReturnPending, ReturnAccepted, Quit };
std::atomic<ExitIntent> exit_intent{ExitIntent::None};
bool details_visible = false; // SDL owner; copied to the immutable render snapshot.
std::atomic<bool> sticky_close{false}, overflow{false};
std::atomic<int> vsync{-1}, resolution{1}, cutscene_aspect{0}, texture_filter{0}, output_filter{0};
std::atomic<bool> quiet_talon_trot{false}, talon_trot_toggle{false};
std::atomic<int> master_volume{100}, music_volume{100};
std::atomic<uint32_t> output_rate{pack_output_rate({})};
Preferences latched, selected;
std::string notice;
bool settings_save_pending = false;
std::chrono::steady_clock::time_point recovered_until{};
SDL_JoystickID rendered_pad_instance = -1;
std::mutex request_mutex, render_mutex;
std::deque<Request> requests;
RenderInput render_input;
constexpr size_t request_limit = 64, event_limit = 1024;
#if BASELINE_PLAYER
unsigned marker_seq = 0;
bool marker_conflict_reported = false;
std::string marker_toast;
std::string report_status;
bool report_log_failed = false;
constexpr const char* marker_log_error = " Marker write to player.log failed.";
bool request_detail = false;
std::chrono::steady_clock::time_point marker_until{};
std::string loaded_profiles; // RAM copy of the string passed to the mapper, before migration.
constexpr uint64_t fingerprint_basis = 1469598103934665603ULL;
uint64_t fingerprint_step(uint64_t hash, uint64_t value) { return (hash ^ value) * 1099511628211ULL; }

// Base six-code rows only. Fingerprints correlate sessions; they are not anonymous or proof.
std::string saved_base_rows(const std::string& source, const std::string& id, std::string& active) {
    if (source.empty()) return "absent";
    try {
        const auto doc = nlohmann::json::parse(source);
        if (!doc.is_object()) return "invalid";
        if (!doc.contains("devices")) return "absent";
        const auto& devices = doc["devices"];
        if (!devices.is_object()) return "invalid";
        if (!devices.contains(id)) return "absent";
        const auto& record = devices[id];
        active = record.value("active", std::string{});
        const auto& rows = record.at("profiles").at(active);
        if (!rows.is_array() || rows.size() != size_t(tooie::input::Action::Count)) return "invalid";
        uint64_t hash = fingerprint_basis;
        for (const auto& row : rows) {
            if (!row.is_array() || row.size() != 6) return "invalid";
            for (const auto& code : row) {
                if (!code.is_number_integer() || (code.is_number_unsigned() && code.get<uint64_t>() > 255)) return "invalid";
                const auto value = code.get<int64_t>();
                if (value < -1 || value > 255) return "invalid";
                hash = fingerprint_step(hash, uint64_t(value + 1));
            }
        }
        char text[17];
        std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(hash));
        return text;
    } catch (...) { return "invalid"; }
}

// SDL owner only; no raw identifier, serial, path, profile name or JSON is logged.
bool log_controller_admission(const char* phase, unsigned seq) {
    using namespace tooie::input;
    const auto pads = controllers();
    const auto pad = std::find_if(pads.begin(), pads.end(), [](const auto& item) { return item.selected; });
    const auto id = selected_device_id();
    uint64_t live = fingerprint_basis, id_fp = fingerprint_basis;
    for (unsigned action = 0; action < unsigned(Action::Count); ++action) {
        for (unsigned device = 1; device <= 3; ++device) {
            for (unsigned slot = 0; slot < 2; ++slot) {
                const auto binding = get_binding(Action(action), Device(device), BindingLayer::Base, slot);
                live = fingerprint_step(live, uint64_t(binding.code + 1));
            }
        }
    }
    for (const unsigned char ch : id) id_fp = fingerprint_step(id_fp, ch);
    std::string loaded_active, current_active;
    const auto loaded = id.empty() ? std::string("none") : saved_base_rows(loaded_profiles, id, loaded_active);
    const auto current = id.empty() ? std::string("none") : saved_base_rows(
        tooie::frontend::settings::get_string("tooie_input_profiles_v1", ""), id, current_active);
    const auto profiles = controller_profiles();
    const auto active = active_controller_profile();
    const auto profile_index = std::find(profiles.begin(), profiles.end(), active) - profiles.begin();
    return std::fprintf(stderr, "baseline controller-admission phase=%s seq=%u controllers=%zu selected=%d auto=%d "
        "preferred_match=%d ambiguous=%d vid=%04x pid=%04x id_fp=%016llx profile=%td/%zu loaded_active_match=%d "
        "live_base=%016llx loaded_base=%s current_base=%s settings_notice=%d profiles_unreadable=%d\n",
        phase, seq, pads.size(), int(pad != pads.end()), int(controller_auto_selection()),
        int(!id.empty() && preferred_device_id() == id), int(pad != pads.end() && pad->ambiguous),
        pad != pads.end() ? unsigned(pad->vendor) : 0u, pad != pads.end() ? unsigned(pad->product) : 0u,
        id.empty() ? 0ULL : static_cast<unsigned long long>(id_fp), profile_index, profiles.size(),
        int(!loaded_active.empty() && loaded_active == active), static_cast<unsigned long long>(live),
        loaded.c_str(), current.c_str(), int(!tooie::frontend::settings::recovery_notice().empty()),
        int(saved_profiles_unreadable())) > 0 &&
        std::fflush(stderr) == 0;
}

const char* f4_owner() {
    using namespace tooie::input;
    for (unsigned action = 0; action <= unsigned(Action::Menu); ++action)
        for (unsigned slot = 0; slot < 2; ++slot)
            if (get_binding(Action(action), Device::Keyboard, BindingLayer::Base, slot).code == SDL_SCANCODE_F4)
                return action_name(Action(action));
    for (unsigned slot = 0; slot < 2; ++slot)
        if (get_binding(Action::FastForward, Device::Keyboard, slot).code == SDL_SCANCODE_F4)
            return action_name(Action::FastForward);
    return nullptr;
}
void write_issue_report();
// F4 key path: its binding guard stays here; the report body below is shared.
void mark_issue() {
    if (const auto* owner = f4_owner()) {
        notice = std::string("F4 is bound to ") + owner + "; issue marker disabled.";
        marker_toast = notice;
        marker_until = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        if (!marker_conflict_reported) {
            std::fprintf(stderr, "baseline issue-marker disabled: F4 is bound to %s\n", owner);
            std::fflush(stderr);
            marker_conflict_reported = true;
        }
        return;
    }
    write_issue_report();
    if (notice.rfind("F4 is bound to ", 0) == 0) notice.clear();
}
// The existing report body (marker line, evidence capture, toast); no key, binding or focus checks.
void write_issue_report() {
    const auto now = std::time(nullptr);
    std::tm local{}, utc{};
#ifdef _WIN32
    localtime_s(&local, &now); gmtime_s(&utc, &now);
#else
    localtime_r(&now, &local); gmtime_r(&now, &utc);
#endif
    char local_stamp[32]{}, utc_stamp[32]{}, clock_stamp[16]{};
    std::strftime(local_stamp, sizeof(local_stamp), "%Y-%m-%d %H:%M:%S", &local);
    std::strftime(utc_stamp, sizeof(utc_stamp), "%Y-%m-%dT%H:%M:%SZ", &utc);
    std::strftime(clock_stamp, sizeof(clock_stamp), "%H:%M:%S", &local);
    std::string controller = "none";
    for (const auto& pad : tooie::input::controllers()) if (pad.selected) {
        controller = pad.friendly_name.empty() ? pad.name : pad.friendly_name;
        break;
    }
    // Keep a hardware-supplied name inside this single quoted log field/line.
    for (auto& ch : controller) if (ch == '\r' || ch == '\n' || ch == '"' || ch == '\\') ch = '?';
    int pixel_width = 0, pixel_height = 0;
    SDL_GetWindowSizeInPixels(window, &pixel_width, &pixel_height);
    ++marker_seq;
    // Guest publication is sampled independently; these fields do not attest displayed pixels.
    bool saved = std::fprintf(stderr, "baseline issue-marker seq=%u local=%s utc=%s version=%s game_started=%d menu=%d "
        "requested_resolution=%d startup_wide=%d startup_aspect=%d startup_cutscene_aspect=%d requested_cutscene_aspect=%d requested_output_rate=%d requested_manual_hz=%d requested_vsync=%d sdl_fullscreen=%d controller=\"%s\" published_aspect_bits=0x%08x requested_aspect=%d drawable=%dx%d requested_wide=%d requested_quiet_trot=%d requested_trot_toggle=%d requested_texture_filter=%d requested_output_filter=%d requested_master_volume=%d requested_music_volume=%d guest_publication=0x%08x\n",
        marker_seq, local_stamp, utc_stamp, baseline::player::build::version,
        int(started.load(std::memory_order_acquire)), int(menu.load(std::memory_order_acquire)),
        selected.resolution, latched.wide, latched.native_aspect, latched.cutscene_aspect, selected.cutscene_aspect,
        selected.output_rate, selected.manual_hz, selected.vsync,
        int((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0), controller.c_str(),
        published_live_aspect, selected.native_aspect, pixel_width, pixel_height,
        selected.wide, selected.quiet_talon_trot, selected.talon_trot_toggle,
        selected.texture_filter, selected.output_filter, selected.master_volume, selected.music_volume,
        render::publication_word()) > 0 && std::fflush(stderr) == 0;
    const bool capturing = issue_evidence::capture(marker_seq);
    const bool admission_saved = log_controller_admission("marker", marker_seq);
    // A buffered stdio implementation can report character counts even if
    // the stream has latched an error while flushing its internal buffer.
    saved = saved && admission_saved && std::ferror(stderr) == 0;
    if (capturing) {
        report_log_failed = !saved;
        report_status = "Saving " + std::string(issue_evidence::detailed() ? "detailed report" : "summary") +
            " #" + std::to_string(marker_seq) + "...";
        if (report_log_failed) report_status += marker_log_error;
        marker_toast = report_status;
    } else if (saved) {
        marker_toast = "Issue marker #" + std::to_string(marker_seq) + (std::string(" saved at ") + clock_stamp + ". Report busy/unavailable; send player.log.");
    } else {
        marker_toast = "Issue marker #" + std::to_string(marker_seq) + (std::string(" at ") + clock_stamp + " could not be written to player.log.");
    }
    marker_until = std::chrono::steady_clock::now() + std::chrono::seconds(4);
}
#endif

void set_menu(bool value) noexcept {
    if (value && !ready.load(std::memory_order_acquire)) {
        if (!reported_unready) {
            std::fputs("baseline menu unavailable until the renderer is ready\n", stderr);
            reported_unready = true;
        }
        return;
    }
    if (!value && menu.load(std::memory_order_acquire)) {
        auto state = BindingEditor::Open;
        if (binding_editor.compare_exchange_strong(state, BindingEditor::Back) ||
            state == BindingEditor::Back)
            return;
    }
    menu.store(value, std::memory_order_release);
}
void close_menu() {
    menu.store(false, std::memory_order_release);
    binding_editor.store(BindingEditor::Closed);
    tooie::input::abandon_baseline_capture();
}
int bounded(int value, int lo, int hi, int fallback) {
    return value < lo || value > hi ? fallback : value;
}
#if BASELINE_PLAYER
void set_fullscreen(bool enabled) {
    if (hidden_game_test) return;
    const int result = SDL_SetWindowFullscreen(window, enabled ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    const std::string error = result != 0 ? SDL_GetError() : "Window flags did not match the request";
    selected.fullscreen = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (result == 0 && selected.fullscreen == int(enabled)) {
        tooie::frontend::settings::set_int("baseline_fullscreen", selected.fullscreen);
        if (notice.rfind("Fullscreen could not be changed:", 0) == 0) notice.clear();
        std::fprintf(stderr, "baseline fullscreen applied=%d owner=SDL\n", selected.fullscreen);
    } else {
        notice = "Fullscreen could not be changed: " + error;
        std::fprintf(stderr, "baseline fullscreen requested=%d actual=%d error=%s\n", int(enabled), selected.fullscreen, error.c_str());
    }
}
#endif
uint32_t pack_first_person_aim(const Preferences& preferences) noexcept {
    return TOOIE_FP_AIM_ENABLED | (uint32_t(preferences.first_person_aim_invert) & 3u) << 1 |
        uint32_t(preferences.first_person_aim_sensitivity) << TOOIE_FP_AIM_SENSITIVITY_SHIFT;
}
uint32_t pack_aim_sample(float x, float y) noexcept {
    const auto axis = [](float value) {
        if (!std::isfinite(value)) value = 0;
        const int16_t quantized = int16_t(std::lround(std::clamp(value, -1.0f, 1.0f) * 32767.0f));
        const uint16_t bits = uint16_t(quantized);
        return uint32_t(bits);
    };
    return axis(x) << 16 | axis(y);
}
void update_preference(Preference key, int value) {
    using namespace tooie::frontend;
    switch (key) {
    case Preference::Resolution:
        if (value < 1 || value > 8) return;
        selected.resolution = value;
        settings::set_int("baseline_resolution", value);
        resolution.store(value, std::memory_order_release);
        break;
    case Preference::OutputRate:
        if (value < 0 || value > 3) return;
        selected.output_rate = value;
        settings::set_int("baseline_output_rate", value);
        output_rate.store(pack_output_rate({selected.output_rate, selected.manual_hz}), std::memory_order_release);
        break;
    case Preference::TextureFilter:
        if (value < 0 || value > 1) return;
        selected.texture_filter = value;
        settings::set_int("baseline_texture_filter", value);
        texture_filter.store(value, std::memory_order_release);
        break;
    case Preference::OutputFilter:
        if (value < 0 || value > 2) return;
        selected.output_filter = value;
        settings::set_int("baseline_output_filter", value);
        output_filter.store(value, std::memory_order_release);
        break;
    case Preference::ManualHz:
        if (value < 20 || value > 360) return;
        selected.manual_hz = value;
        settings::set_int("baseline_manual_hz", value);
        output_rate.store(pack_output_rate({selected.output_rate, selected.manual_hz}), std::memory_order_release);
        break;
    case Preference::Wide:
        if (value < -1 || value > 1) return;
        selected.wide = value;
        settings::set_int("tooie_game_widescreen", value);
        tooie::widescreen::set_live_widescreen_request(value);
        break;
    case Preference::NativeAspect:
        if (value < 0 || value > fit_aspect) return;
        selected.native_aspect = value;
        settings::set_int("tooie_native_aspect", value);
        break;
    case Preference::CutsceneAspect:
        if (value < 0 || value > 1) return;
        selected.cutscene_aspect = value;
        settings::set_int("tooie_cutscene_aspect", value);
        cutscene_aspect.store(value, std::memory_order_release);
        break;
    case Preference::RumbleStrength:
        if (value < 0 || value > 100) return;
        selected.rumble_strength = value;
        settings::set_number("rumble_strength", double(value));
        break;
    case Preference::MasterVolume:
        if (silent_test || value < 0 || value > 100) return;
        selected.master_volume = value;
        settings::set_int("tooie_master_volume_percent", value);
#if BASELINE_PLAYER
        master_volume.store(value, std::memory_order_release);
#endif
        break;
    case Preference::MusicVolume:
        if (value < 0 || value > 100) return;
        selected.music_volume = value;
        settings::set_int("tooie_music_volume_percent", value);
#if BASELINE_PLAYER
        music_volume.store(value, std::memory_order_release);
#endif
        break;
    case Preference::QuietTalonTrot:
        if (value < 0 || value > 1) return;
        selected.quiet_talon_trot = value;
        settings::set_int("tooie_quiet_talon_trot", value);
#if BASELINE_PLAYER
        quiet_talon_trot.store(value != 0, std::memory_order_release);
#endif
        break;
    case Preference::FirstPersonAim:
        if (value < 0 || value > 1) return;
        selected.first_person_aim = value;
        settings::set_int("tooie_first_person_aim", value);
        break;
    case Preference::OrdinaryCamera:
        if (value < 0 || value > 1) return;
        selected.ordinary_camera = value;
        settings::set_int("tooie_ordinary_camera", value);
        break;
    case Preference::CameraSensitivity:
        if (value < 1 || value > 10) return;
        selected.camera_sensitivity = value;
        settings::set_int("tooie_camera_sensitivity", value);
        break;
    case Preference::CameraDeadzone:
        if (value < 0 || value > 99) return;
        selected.camera_deadzone = value;
        settings::set_int("tooie_camera_deadzone", value);
        break;
    case Preference::OrdinaryCameraInvert:
        if (value < 0 || value > 3) return;
        selected.ordinary_camera_invert = value;
        settings::set_int("tooie_ordinary_camera_invert", value);
        break;
    case Preference::FirstPersonAimSensitivity:
        if (value < TOOIE_FP_AIM_SENSITIVITY_MIN || value > TOOIE_FP_AIM_SENSITIVITY_MAX) return;
        selected.first_person_aim_sensitivity = value;
        settings::set_int("tooie_first_person_aim_sensitivity", value);
        break;
    case Preference::FirstPersonAimInvert:
        if (value < 0 || value > 3) return;
        selected.first_person_aim_invert = value;
        settings::set_int("tooie_first_person_aim_invert", value);
        break;
    case Preference::TalonTrotToggle:
        if (value < 0 || value > 1) return;
        selected.talon_trot_toggle = value;
        settings::set_int("tooie_talon_trot_toggle", value);
#if BASELINE_PLAYER
        talon_trot_toggle.store(value != 0, std::memory_order_release);
#endif
        break;
    case Preference::VSync:
        if (value < 0 || value > 1) return;
        selected.vsync = value;
        settings::set_int("baseline_vsync", value);
        vsync.store(value, std::memory_order_release);
        break;
    case Preference::Fullscreen:
#if BASELINE_PLAYER
        if (value < 0 || value > 1) return;
        set_fullscreen(value != 0);
#endif
        break;
    }
}
bool bindable(const Request& request) {
    using namespace tooie::input;
    if (!menu_open() || request.slot >= 2 || request.device > Device::AxisNegative) return false;
    if (request.layer == BindingLayer::Modified)
        return request.action == Action::Menu && request.device != Device::Keyboard;
    return request.layer == BindingLayer::Base && (request.action <= Action::Menu
#if BASELINE_PLAYER
        || request.action == Action::FastForward
#endif
        );
}
constexpr const char* duplicate_failed = "Could not duplicate the controller profile.";
constexpr const char* profiles_unreadable =
    "Saved controller profiles could not be read; controller changes this session will not be saved.";
// Existing mapper API: copies the active base bindings/extras, activates and saves the copy.
bool duplicate_active_profile() {
    const auto active = tooie::input::active_controller_profile();
    if (active.empty() || tooie::input::controller_profile_count() >= 16) return false;
    for (int n = 1; n <= 99; ++n) {
        const std::string suffix = n == 1 ? " copy" : " copy " + std::to_string(n);
        std::string base = active.substr(0, 48 - suffix.size());
        // Never split a UTF-8 sequence: the profile JSON writer rejects invalid UTF-8.
        while (!base.empty() && base.size() < active.size() &&
               (static_cast<unsigned char>(active[base.size()]) & 0xC0) == 0x80)
            base.pop_back();
        if (tooie::input::create_controller_profile(base + suffix)) return true;
    }
    return false;
}
// This shortcut copies the selected profile's L and Start into an explicit
// Menu chord. Keep the original bindings and other modifier slots intact.
bool offers_menu_shortcut() {
    using namespace tooie::input;
    auto* pad = SDL_GameControllerFromInstanceID(selected_controller_instance());
    return pad && SDL_GameControllerGetAttached(pad) &&
        (selected_controller_layout() == ControllerType::N64 || !SDL_GameControllerHasButton(pad, SDL_CONTROLLER_BUTTON_BACK));
}
void apply(Request& request) {
    using namespace tooie::input;
    // A request made for one pad never applies after selection moved to another.
    if (request.controller && *request.controller != selected_controller_instance())
        return;
    if (!request.expected_profile.empty() && request.expected_profile != active_controller_profile())
        return;
    switch (request.kind) {
    case RequestKind::Controller:
        if (!capture_active()) select_controller(request.value);
        break;
    case RequestKind::Profile:
        if (capture_active()) // A pending capture writes into the active profile.
            break;
        select_controller_profile(request.name);
        break;
    case RequestKind::ControllerLabels:
        if (!menu_open() || capture_active() || selected_controller_instance() < 0 ||
            request.value < 0 || request.value > int(ControllerType::SteamDeck) ||
            !offered_controller_labels(ControllerType(request.value)))
            break;
        set_selected_controller_type(ControllerType(request.value));
        break;
    case RequestKind::CreateProfile: {
        if (!menu_open() || capture_active() || selected_controller_instance() < 0 ||
            request.value < 0 || request.value > int(ControllerType::SteamDeck)) break;
        constexpr auto failed = "Could not create a controller profile.";
        if (!create_profile_from_layout(ControllerType(request.value))) notice = failed;
        else if (notice == failed) notice.clear();
        break;
    }
    case RequestKind::DuplicateProfile:
        if (!menu_open() || capture_active() || selected_controller_instance() < 0)
            break;
        if (duplicate_active_profile()) {
            if (notice == duplicate_failed)
                notice.clear();
        } else
            notice = duplicate_failed;
        break;
    case RequestKind::ResetBindings:
        if (capture_active()) break;
        if (request.device == Device::Keyboard)
            reset_keyboard_bindings();
        else if (menu_open() && request.device == Device::Button && selected_controller_instance() >= 0)
            reset_active_controller_profile();
        break;
    case RequestKind::Capture:
        if (bindable(request) && (focused || request.device != Device::Keyboard) && !capture_active())
            begin_capture(request.action, request.device, request.slot, request.layer);
        break;
    case RequestKind::MenuChord:
        if (menu_open() && !capture_active() && offers_menu_shortcut()) set_menu_shortcut(request.value != 0);
        break;
    case RequestKind::ClearBinding:
        if (!bindable(request) || capture_active() ||
            (request.device != Device::Keyboard && selected_controller_instance() < 0))
            break;
        if (request.device == Device::Keyboard) {
            set_binding(request.action, {Device::Keyboard, -1}, request.slot);
        } else {
            // One controller cell represents button and both axis directions.
            for (Device device : {Device::Button, Device::AxisPositive, Device::AxisNegative})
                set_binding(request.action, {device, -1}, request.layer, request.slot);
        }
        break;
    case RequestKind::Modifier:
        if (!menu_open() || capture_active() || selected_controller_instance() < 0)
            break;
        if ((request.device == Device::Button && request.value >= -1 && request.value < SDL_CONTROLLER_BUTTON_MAX) ||
            (request.device == Device::AxisPositive &&
                (request.value == SDL_CONTROLLER_AXIS_TRIGGERLEFT || request.value == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)))
            set_modifier_binding({request.device, request.value});
        break;
    case RequestKind::CancelCapture:
        if (capture_active() && (!request.capture_id || request.capture_id == capture_status().id))
            cancel_capture();
        break;
    case RequestKind::Preference:
        update_preference(request.preference, request.value);
        break;
    case RequestKind::ReportDetail:
#if BASELINE_PLAYER
        if (launcher_active.load() && !started.load() && !capture_active())
            request_detail = request.value != 0;
#endif
        break;
    case RequestKind::OpenReportFolder:
#if BASELINE_PLAYER
        if (menu_open() && !capture_active()) {
            const auto folder = issue_evidence::report_folder_url();
            if (!folder || SDL_OpenURL(folder->c_str()) != 0)
                notice = "Could not open the report folder. Reports are saved beside player.log.";
            else if (notice.starts_with("Could not open the report folder.")) notice.clear();
        }
#endif
        break;
    }
}
bool belongs(const SDL_Event& event) {
    switch (event.type) {
    case SDL_WINDOWEVENT: return event.window.windowID == window_id;
    case SDL_KEYDOWN: case SDL_KEYUP: return event.key.windowID == window_id;
    case SDL_TEXTINPUT: return event.text.windowID == window_id;
    case SDL_MOUSEMOTION: return event.motion.windowID == window_id;
    case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: return event.button.windowID == window_id;
    case SDL_MOUSEWHEEL: return event.wheel.windowID == window_id;
    default: return true;
    }
}
void queue_event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_WINDOWEVENT:
    case SDL_KEYDOWN:
    case SDL_KEYUP:
    case SDL_TEXTINPUT:
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL:
        break;
    default:
        return;
    }
    std::lock_guard lock(render_mutex);
    if (render_input.events.size() == event_limit) {
        render_input.events.clear();
        render_input.reset_input = true;
        overflow.store(true, std::memory_order_release);
    }
    render_input.events.push_back(event);
}
}
void initialize(SDL_Window* target, const std::filesystem::path& profile, bool allow_background_controller,
                int qa_rate, bool qa_trot_toggle, bool qa_hidden, bool qa_silent) {
    if (initialized || !target) throw std::runtime_error("Invalid baseline host initialization");
    hidden_game_test = qa_hidden;
    silent_test = qa_silent || qa_hidden;
    window = target; window_id = SDL_GetWindowID(target);
    focused = (SDL_GetWindowFlags(target) & SDL_WINDOW_INPUT_FOCUS) != 0;
    tooie::frontend::settings::initialize(profile);
    using namespace tooie::frontend;
    const double rumble_strength = settings::get_number("rumble_strength", 100.0);
    selected.rumble_strength = std::isfinite(rumble_strength) ? int(std::clamp(rumble_strength, 0.0, 100.0)) : 100;
    selected.resolution = bounded(settings::get_int("baseline_resolution", 1), 1, 8, 1);
    selected.texture_filter = bounded(settings::get_int("baseline_texture_filter", 0), 0, 1, 0);
    selected.output_filter = bounded(settings::get_int("baseline_output_filter", 0), 0, 2, 0);
    selected.output_rate = bounded(settings::get_int("baseline_output_rate", 0), 0, 3, 0);
    if (qa_rate >= 0) selected.output_rate = qa_rate; // Session only. Do not change saved options.
    selected.manual_hz = bounded(settings::get_int("baseline_manual_hz", 60), 20, 360, 60);
    selected.wide = bounded(settings::get_int("tooie_game_widescreen", -1), -1, 1, -1);
    tooie::widescreen::set_live_widescreen_request(selected.wide);
    selected.native_aspect = bounded(settings::get_int("tooie_native_aspect", 0), 0, fit_aspect, 0);
    selected.cutscene_aspect = bounded(settings::get_int("tooie_cutscene_aspect", 0), 0, 1, 0);
    selected.vsync = bounded(settings::get_int("baseline_vsync", -1), -1, 1, -1);
    selected.fullscreen = hidden_game_test ? 0 : bounded(settings::get_int("baseline_fullscreen", 0), 0, 1, 0);
#if BASELINE_PLAYER
    // Mute scripted tests at the final host gain. Keep the audio clock,
    // queue and saved player preference unchanged.
    selected.master_volume = silent_test ? 0 : std::clamp(settings::get_int("tooie_master_volume_percent", 100), 0, 100);
    selected.music_volume = std::clamp(settings::get_int("tooie_music_volume_percent", 100), 0, 100);
    selected.quiet_talon_trot = bounded(settings::get_int("tooie_quiet_talon_trot", 0), 0, 1, 0);
    selected.talon_trot_toggle = bounded(settings::get_int("tooie_talon_trot_toggle", 0), 0, 1, 0);
    if (qa_trot_toggle) selected.talon_trot_toggle = 1;
    selected.first_person_aim = bounded(settings::get_int("tooie_first_person_aim", 0), 0, 1, 0);
    selected.ordinary_camera = bounded(settings::get_int("tooie_ordinary_camera", 0), 0, 1, 0);
    selected.camera_sensitivity = bounded(settings::get_int("tooie_camera_sensitivity", 3), 1, 10, 3);
    selected.camera_deadzone = bounded(settings::get_int("tooie_camera_deadzone",
        settings::get_int("joystick_deadzone", 5)), 0, 99, 5);
    selected.ordinary_camera_invert = bounded(settings::get_int("tooie_ordinary_camera_invert", 0), 0, 3, 0);
    selected.first_person_aim_sensitivity = bounded(
        settings::get_int("tooie_first_person_aim_sensitivity", TOOIE_FP_AIM_SENSITIVITY_DEFAULT),
        TOOIE_FP_AIM_SENSITIVITY_MIN, TOOIE_FP_AIM_SENSITIVITY_MAX, TOOIE_FP_AIM_SENSITIVITY_DEFAULT);
    selected.first_person_aim_invert = bounded(settings::get_int("tooie_first_person_aim_invert", 0), 0, 3, 0);
#else
    selected.master_volume = 100;
    selected.music_volume = 100;
    selected.quiet_talon_trot = 0;
    selected.talon_trot_toggle = 0;
    selected.first_person_aim = 0;
    selected.ordinary_camera = 0;
#endif
    latched = selected; vsync.store(selected.vsync, std::memory_order_release);
    resolution.store(selected.resolution, std::memory_order_release);
    texture_filter.store(selected.texture_filter, std::memory_order_release);
    output_filter.store(selected.output_filter, std::memory_order_release);
    cutscene_aspect.store(selected.cutscene_aspect, std::memory_order_release);
    master_volume.store(selected.master_volume, std::memory_order_release);
    music_volume.store(selected.music_volume, std::memory_order_release);
    quiet_talon_trot.store(selected.quiet_talon_trot != 0, std::memory_order_release);
    talon_trot_toggle.store(selected.talon_trot_toggle != 0, std::memory_order_release);
    output_rate.store(pack_output_rate({latched.output_rate, latched.manual_hz}), std::memory_order_release);
#if BASELINE_PLAYER
    if (selected.fullscreen) set_fullscreen(true);
#endif
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "baseline mapper keyboard-only: %s\n", SDL_GetError());
    } else {
        // SDL returns the executable directory in UTF-8 with a trailing separator.
        char* folder = SDL_GetBasePath();
        int mappings = -1;
        if (folder) {
            const std::string database = std::string(folder) + "recompcontrollerdb.txt";
            SDL_free(folder);
            mappings = SDL_GameControllerAddMappingsFromFile(database.c_str());
        }
        if (mappings < 0) {
            notice = "Controller mappings unavailable. Using SDL defaults.";
            std::fprintf(stderr, "baseline controller database unavailable: %s\n", SDL_GetError());
        }
    }
#if BASELINE_PLAYER
    loaded_profiles = settings::get_string("tooie_input_profiles_v1", "");
#endif
    tooie::input::initialize_settings(profile, allow_background_controller);
#if BASELINE_PLAYER
    log_controller_admission("startup", 0);
#endif
    initialized = true;
}
void shutdown() noexcept {
    if (initialized) {
        if (!tooie::frontend::settings::flush()) {
            std::fputs("baseline settings could not be saved during shutdown\n", stderr);
            std::fflush(stderr);
        }
        tooie::input::shutdown();
    }
    initialized = false;
    notice.clear();
    settings_save_pending = false;
    recovered_until = {};
    rendered_pad_instance = -1;
    binding_editor.store(BindingEditor::Closed);
    window = nullptr;
    window_id = 0;
    overflow = false;
    exit_intent = ExitIntent::None;
    sticky_close = false;
    sticky_open = false;
    launcher_active = false;
    has_launcher = false;
    details_visible = false;
    details::set_visible(false);
    started = false;
    menu = false;
    ready = false;
    reported_unready = false;
    quarantine = false;
    previously_ready = false;
    vsync = -1;
    published_live_aspect = UINT32_MAX;
    tooie::widescreen::set_live_widescreen_request(-1);
    resolution.store(1, std::memory_order_release);
    texture_filter.store(0, std::memory_order_release);
    output_filter.store(0, std::memory_order_release);
    cutscene_aspect.store(0, std::memory_order_release);
    master_volume.store(100, std::memory_order_release);
    music_volume.store(100, std::memory_order_release);
    quiet_talon_trot.store(false, std::memory_order_release);
    talon_trot_toggle.store(false, std::memory_order_release);
    output_rate.store(pack_output_rate({}), std::memory_order_release);
#if BASELINE_PLAYER
    loaded_profiles.clear();
    marker_seq = 0;
    request_detail = false;
    report_status.clear();
    report_log_failed = false;
    marker_conflict_reported = false;
    marker_toast.clear();
    marker_until = {};
    if (notice.rfind("F4 is bound to ", 0) == 0) notice.clear();
#endif
    {
        std::lock_guard lock(request_mutex);
        requests.clear();
    }
    {
        std::lock_guard lock(render_mutex);
        render_input = {};
    }
}
void handle_event(const SDL_Event& event) {
    if (!initialized || !belongs(event)) return;
    if (event.type == SDL_QUIT) request_quit();
    if (event.type == SDL_WINDOWEVENT) {
        if (event.window.event == SDL_WINDOWEVENT_CLOSE) request_quit();
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) focused = false;
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused = true;
    }
    if (!focused) switch (event.type) {
    case SDL_KEYDOWN: case SDL_KEYUP: case SDL_TEXTINPUT:
    case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: case SDL_MOUSEWHEEL:
        return; // Other-app activity must not reach mapper shortcuts or menu UI.
    default: break;
    }
#if BASELINE_PLAYER
    if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.scancode == SDL_SCANCODE_F4 &&
        !(event.key.keysym.mod & (KMOD_SHIFT | KMOD_ALT | KMOD_CTRL | KMOD_GUI)) && focused &&
        !tooie::input::input_suppressed() && !tooie::input::capture_active()) mark_issue();
#endif
    const bool in_menu = menu_open();
    const bool in_launcher = launcher_active.load(std::memory_order_acquire);
    const bool recording = tooie::input::input_suppressed();
    tooie::input::handle_event(event, in_menu || in_launcher);
#if BASELINE_PLAYER
    if (event.type == SDL_CONTROLLERDEVICEADDED || event.type == SDL_CONTROLLERDEVICEREMOVED)
        log_controller_admission(event.type == SDL_CONTROLLERDEVICEADDED ? "added" : "removed", 0);
#endif
    // Do not replay the opening key or the recorded key into another UI layer.
    if ((event.type == SDL_KEYDOWN || event.type == SDL_TEXTINPUT) &&
        (recording || tooie::input::input_suppressed() || in_menu != menu_open() ||
            binding_editor.load() == BindingEditor::Back)) return;
    queue_event(event);
}
InputPublication tick(bool gameplay) {
    if (!initialized) throw std::runtime_error("Baseline host tick before initialization");
#if BASELINE_PLAYER
    if (auto completed = issue_evidence::poll()) {
        report_status = "Report #" + std::to_string(completed->marker) + (completed->success
            ? " saved: " + completed->filename + " (beside player.log)"
            : " failed: " + completed->error + ". Keep player.log.");
        if (report_log_failed) report_status += marker_log_error;
        report_log_failed = false;
        marker_toast = report_status;
        marker_until = std::chrono::steady_clock::now() + std::chrono::seconds(8);
        std::fprintf(stderr, "baseline issue-report marker=%u success=%u file=%s bytes=%llu error=%s\n",
            completed->marker, unsigned(completed->success), completed->filename.c_str(),
            static_cast<unsigned long long>(completed->bytes), completed->error.c_str());
    }
#endif
    const bool usable = ready.load(std::memory_order_acquire);
    if (!usable && (previously_ready || menu_open() || tooie::input::capture_active())) {
        close_menu();
        notice = "Menu renderer became unavailable.";
        std::fputs("baseline menu ready lost; capture and menu ownership released\n", stderr);
    }
    previously_ready = usable;
    const bool overloaded = overflow.exchange(false, std::memory_order_acq_rel);
    std::deque<Request> pending;
    {
        std::lock_guard lock(request_mutex);
        pending.swap(requests);
    }
    if (overloaded) {
        pending.clear();
        close_menu();
        quarantine = true;
        notice = "Menu input queue overflowed; release controls to continue.";
        std::lock_guard lock(render_mutex);
        render_input.events.clear();
        render_input.reset_input = true;
    }
    if (sticky_open.exchange(false, std::memory_order_acq_rel) && !overloaded) set_menu(true);
    if (sticky_close.exchange(false, std::memory_order_acq_rel)) {
        close_menu();
    }
    if (!overloaded) {
        for (auto& request : pending) {
            apply(request);
        }
    }
    const bool in_launcher = launcher_active.load(std::memory_order_acquire);
    tooie::input::tick(window, gameplay, menu_open(), in_launcher);
    if (tooie::input::consume_diagnostics_toggle() && gameplay && usable)
        details_visible = !details_visible;
    const auto mapped = tooie::input::snapshot();
    bool activity = tooie::input::consume_mapped_activity();
    input::State physical{mapped.buttons, mapped.x, mapped.y};
    uint16_t independent_taps = 0;
    physical.buttons |= tooie::input::consume_transient_buttons(&independent_taps);
    physical.independent_buttons = mapped.independent_buttons | independent_taps;
    float aim_x = 0, aim_y = 0;
    tooie::input::get_right_analog(0, &aim_x, &aim_y);
    // Enhanced axes participate in the existing release/script owner even
    // when a custom binding profile maps neither axis to N64 C buttons.
    activity |= selected.first_person_aim && mapped.game_enabled &&
        tooie::input::physical_controller() && (aim_x != 0 || aim_y != 0);
    // The guest selects the matching button sample before forming edges.
    // The mapper verifies the actual selected device and binding conflicts.
    const bool camera_available = tooie::input::ordinary_camera_stick(
        selected.ordinary_camera && gameplay && mapped.game_enabled, physical.rx, physical.ry, &physical.reserve_stick,
        selected.camera_deadzone);
    physical.camera_sensitivity = selected.camera_sensitivity;
    if (selected.ordinary_camera_invert & 1) physical.rx = -physical.rx;
    if (selected.ordinary_camera_invert & 2) physical.ry = -physical.ry;
    activity |= physical.rx != 0 || physical.ry != 0;
    if (quarantine && !activity && !physical.nonneutral()) quarantine = false;
    auto intent = exit_intent.load();
    if (intent == ExitIntent::ReturnPending)
        exit_intent.compare_exchange_strong(intent, ExitIntent::ReturnAccepted);
    const bool quit = intent != ExitIntent::None;
    const bool withheld = quarantine || menu_open() || in_launcher || quit;
    if (withheld) physical = {};
#if BASELINE_PLAYER
    const bool aim_admitted = selected.first_person_aim && mapped.game_enabled &&
        tooie::input::physical_controller() && !withheld;
#else
    constexpr bool aim_admitted = false;
#endif
    auto snapshot = std::make_shared<Snapshot>();
    SDL_GetWindowSize(window, &snapshot->width, &snapshot->height);
    SDL_GetWindowSizeInPixels(window, &snapshot->pixel_width, &snapshot->pixel_height);
    if (started.load(std::memory_order_acquire) && !(SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) &&
        snapshot->pixel_width > 0 && snapshot->pixel_height > 0) {
        uint32_t live_aspect_bits;
        if (selected.native_aspect == fit_aspect) {
            live_aspect_bits = tooie::widescreen::fit_aspect_bits(snapshot->pixel_width, snapshot->pixel_height);
        } else {
            live_aspect_bits = uint32_t(selected.native_aspect) << TOOIE_WIDESCREEN_SETTINGS_ASPECT_SHIFT;
        }
        if (live_aspect_bits != published_live_aspect) {
            published_live_aspect = live_aspect_bits;
            tooie::widescreen::set_live_aspect_bits(live_aspect_bits);
        }
    }
    snapshot->focused = focused;
    snapshot->minimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
    snapshot->menu = menu_open();
    snapshot->details = details_visible;
    const bool show_details = details_visible && gameplay && usable && !in_launcher &&
        !snapshot->menu && !snapshot->minimized && !quit;
    details::set_visible(show_details);
    if (show_details) snapshot->player_details = details::snapshot();
    snapshot->launcher = in_launcher;
    snapshot->has_launcher = has_launcher;
    snapshot->suppressed = tooie::input::input_suppressed();
    snapshot->gamepad = tooie::input::menu_gamepad_state();
    snapshot->capture = tooie::input::capture_status();
    snapshot->controllers = tooie::input::controllers();
    for (auto& pad : snapshot->controllers)
        if (pad.selected && snapshot->menu) pad.needs_menu_chord = offers_menu_shortcut();
    snapshot->controller_auto = tooie::input::controller_auto_selection();
    snapshot->profiles = tooie::input::controller_profiles();
    snapshot->controller_profile_count = tooie::input::controller_profile_count();
    snapshot->active_profile = tooie::input::active_controller_profile();
    snapshot->preferences = selected;
    if (selected.ordinary_camera && (in_launcher || menu_open()))
        snapshot->ordinary_camera_problem = tooie::input::ordinary_camera_problem();
    snapshot->notice = notice;
#if BASELINE_PLAYER
    issue_evidence::HostRecord evidence{};
    evidence.width = snapshot->pixel_width;
    evidence.height = snapshot->pixel_height;
    evidence.wide = selected.wide;
    evidence.aspect = selected.native_aspect;
    evidence.cutscene_aspect = selected.cutscene_aspect;
    evidence.resolution = selected.resolution;
    evidence.output_rate = selected.output_rate;
    evidence.manual_hz = selected.manual_hz;
    evidence.vsync = selected.vsync;
    evidence.texture_filter = selected.texture_filter;
    evidence.output_filter = selected.output_filter;
    evidence.published_aspect = published_live_aspect;
    evidence.guest_publication = render::publication_word();
    evidence.buttons = physical.buttons;
    const uint32_t axes = pack_aim_sample(physical.x, physical.y);
    // Signed Q15.
    evidence.stick_x = int16_t(axes >> 16);
    evidence.stick_y = int16_t(axes & 0xFFFFu);
    evidence.flags = uint32_t(focused) | uint32_t(menu_open()) << 1 |
        uint32_t(snapshot->suppressed) << 2 | uint32_t(mapped.game_enabled) << 3 |
        uint32_t(withheld) << 4 | uint32_t((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) << 5;
    issue_evidence::record(evidence); // Existing mapped state; no extra device poll.
    snapshot->detailed_reports = request_detail || issue_evidence::detailed();
    snapshot->report_status = report_status;
    if (std::chrono::steady_clock::now() < marker_until) snapshot->toast = marker_toast;
#endif
    const bool saved = tooie::frontend::settings::flush(true);
    const auto recovery = tooie::frontend::settings::recovery_notice();
    const auto append_notice = [&](std::string_view text) {
        if (!snapshot->notice.empty()) snapshot->notice += '\n';
        snapshot->notice += text;
    };
    if (!recovery.empty()) {
        append_notice(recovery);
        recovered_until = {};
    } else if (!saved) {
        append_notice("Settings changed for this session. Saving is pending.");
    } else {
        if (settings_save_pending) recovered_until = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        if (std::chrono::steady_clock::now() < recovered_until) append_notice("Settings saved after retry.");
    }
    settings_save_pending = !saved;
    if (tooie::input::saved_profiles_unreadable())
        append_notice(profiles_unreadable);
    snapshot->controller_layout = tooie::input::selected_controller_layout();
    snapshot->controller_type = tooie::input::selected_controller_type();
    const auto fill_binding = [type = snapshot->controller_type](BindingRow& row, tooie::input::Action action,
            tooie::input::BindingLayer layer = tooie::input::BindingLayer::Base) {
        row.action = tooie::input::action_name(action);
        for (unsigned slot = 0; slot < 2; ++slot) {
            row.keyboard[slot] = tooie::input::binding_label(tooie::input::get_binding(action, tooie::input::Device::Keyboard, slot));
            for (unsigned device = 1; device <= 3; ++device) {
                const auto binding = tooie::input::get_binding(action, tooie::input::Device(device), layer, slot);
                row.controller[(device - 1) * 2 + slot] = binding.code < 0 ? std::string{} : controller_binding_label(binding, type);
            }
        }
    };
    for (unsigned i = 0; i < snapshot->bindings.size(); ++i)
        fill_binding(snapshot->bindings[i], tooie::input::Action(i));
#if BASELINE_PLAYER
    fill_binding(snapshot->fast_forward, tooie::input::Action::FastForward);
#endif
    fill_binding(snapshot->held_menu, tooie::input::Action::Menu, tooie::input::BindingLayer::Modified);
    snapshot->modifier = tooie::input::get_modifier_binding();
    snapshot->menu_shortcut = tooie::input::menu_shortcut_enabled();
    snapshot->modifier_solo = tooie::input::get_modifier_solo_behavior();
    {
        std::lock_guard lock(render_mutex);
        const auto pad = tooie::input::selected_controller_instance();
        if (rendered_pad_instance != pad || !snapshot->gamepad.connected || !render_input.snapshot ||
            render_input.snapshot->gamepad.mapping_revision != snapshot->gamepad.mapping_revision ||
            render_input.snapshot->menu != snapshot->menu || render_input.snapshot->launcher != snapshot->launcher)
            render_input.pad_presses = 0;
        rendered_pad_instance = pad;
        if (snapshot->gamepad.connected && (snapshot->menu || snapshot->launcher) &&
            binding_editor.load() != BindingEditor::Back)
            render_input.pad_presses |= snapshot->gamepad.presses;
        render_input.snapshot = std::move(snapshot);
    }
    return {physical, activity, focused, quit, mapped.game_enabled,
        aim_admitted ? pack_aim_sample(aim_x, aim_y) : 0u,
        aim_admitted ? pack_first_person_aim(selected) : 0u, camera_available && !withheld};
}
const Preferences& latched_preferences() noexcept { return latched; }
void note_game_started() noexcept {
#if BASELINE_PLAYER
    // The launcher may change its mind until Play. Direct QA sessions arm
    // independently at startup, before the renderer exists.
    if (request_detail) issue_evidence::enable_detail();
    request_detail = false;
#endif
    started.store(true, std::memory_order_release);
}
bool menu_open() noexcept { return menu.load(std::memory_order_acquire); }
bool enqueue(Request request) {
    if (request.name.size() > 128) return false;
    std::lock_guard lock(request_mutex);
    if (requests.size() == request_limit) {
        requests.clear();
        overflow.store(true, std::memory_order_release);
        return false;
    }
    requests.push_back(std::move(request));
    return true;
}
void request_close() noexcept { sticky_close.store(true, std::memory_order_release); }
void request_open() noexcept { sticky_open.store(true, std::memory_order_release); }
void set_launcher_active(bool value) noexcept {
    if (value) has_launcher = true;
    launcher_active.store(value, std::memory_order_release);
}
void request_return_to_launcher() noexcept {
    if (launcher_active.load(std::memory_order_acquire)) { request_close(); return; }
    auto expected = ExitIntent::None;
    exit_intent.compare_exchange_strong(expected, ExitIntent::ReturnPending);
}
bool return_to_launcher_requested() noexcept { return exit_intent.load() == ExitIntent::ReturnAccepted; }
void request_quit() noexcept { exit_intent.store(ExitIntent::Quit); }
void issue_report_now(const char* source) noexcept {
#if BASELINE_PLAYER
    if (!initialized) return;
    std::fprintf(stderr, "baseline issue-marker request=%s\n", source);
    std::fflush(stderr);
    try {
        write_issue_report();
    } catch (...) {
        std::fputs("baseline issue-marker request failed\n", stderr);
        std::fflush(stderr);
    }
#else
    (void)source;
#endif
}
void publish_ready(bool value) noexcept { ready.store(value, std::memory_order_release); }
RenderInput take_render_input() {
    std::lock_guard lock(render_mutex);
    RenderInput out{render_input.snapshot, {}, render_input.reset_input, render_input.pad_presses};
    render_input.pad_presses = 0;
    out.events.swap(render_input.events);
    render_input.reset_input = false;
    return out;
}
int requested_vsync() noexcept { return vsync.load(std::memory_order_acquire); }
int requested_resolution() noexcept { return resolution.load(std::memory_order_acquire); }
int requested_texture_filter() noexcept { return texture_filter.load(std::memory_order_acquire); }
int requested_output_filter() noexcept { return output_filter.load(std::memory_order_acquire); }
int requested_cutscene_aspect() noexcept { return cutscene_aspect.load(std::memory_order_acquire); }
bool requested_quiet_talon_trot() noexcept { return quiet_talon_trot.load(std::memory_order_acquire); }
bool requested_talon_trot_toggle() noexcept { return talon_trot_toggle.load(std::memory_order_acquire); }
int requested_music_volume() noexcept { return music_volume.load(std::memory_order_acquire); }
int requested_master_volume() noexcept { return master_volume.load(std::memory_order_acquire); }
OutputRate requested_output_rate() noexcept { return unpack_output_rate(output_rate.load(std::memory_order_acquire)); }
}
namespace tooie::input {
const Host& host() noexcept {
#if BASELINE_PLAYER
    // Only Details and the supported 2x hold are exposed through this adapter.
    static const ProductActions player_actions{[](Action action) {
            if (action == Action::Diagnostics) {
                post_diagnostics_toggle();
                note_discrete_action(DiscreteInputAction::ToggleDiagnostics);
            }
        }, nullptr,
        [](bool held) noexcept {
            tooie::timing::set_fast_forward_rate(2U); // tooie_fast_forward_rate is never read here
            tooie::timing::set_fast_forward_held(held);
        }};
    static const Host value{true, baseline::host::menu_open,
        [](bool open) noexcept { baseline::host::set_menu(open); },
        []() { return baseline::host::started.load(std::memory_order_acquire); }, &player_actions};
#else
    static const Host value{true, baseline::host::menu_open,
        [](bool open) noexcept { baseline::host::set_menu(open); },
        []() { return baseline::host::started.load(std::memory_order_acquire); }, nullptr};
#endif
    return value;
}
}
