#include "frontend_input_preference.hpp"
#include "frontend_input_host.hpp"
#include "frontend_input_policy.hpp"
#include "frontend_config.hpp"
#include "json/json.hpp"
#include <algorithm>
#include <charconv>
#include <array>
#include <atomic>
#include <cctype>
#include <climits>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {
using namespace tooie::input;
#if defined(_WIN32)
std::string hid_product_name(const char* path) {
    if (!path || !*path) return {};
    const int path_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, nullptr, 0);
    if (path_length <= 0) return {};
    std::wstring wide_path(static_cast<size_t>(path_length), L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
            wide_path.data(), path_length)) return {};

    // SDL's HID path identifies this exact controller, including duplicate VID/PID devices.
    // Request metadata only; no input or output report is sent to the device.
    HANDLE device = CreateFileW(wide_path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, 0, nullptr);
    if (device == INVALID_HANDLE_VALUE) return {};
    HMODULE hid = LoadLibraryExW(L"hid.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    using GetProductString = BOOLEAN (WINAPI*)(HANDLE, PVOID, ULONG);
    auto get_product_string = hid ? reinterpret_cast<GetProductString>(
        GetProcAddress(hid, "HidD_GetProductString")) : nullptr;
    wchar_t product[128]{};
    const bool found = get_product_string &&
        get_product_string(device, product, sizeof(product)) && product[0] != L'\0';
    if (hid) FreeLibrary(hid);
    CloseHandle(device);
    if (!found) return {};
    product[sizeof(product) / sizeof(product[0]) - 1] = L'\0';
    const int name_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        product, -1, nullptr, 0, nullptr, nullptr);
    if (name_length <= 0) return {};
    std::string name(static_cast<size_t>(name_length), '\0');
    if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, product, -1,
            name.data(), name_length, nullptr, nullptr)) return {};
    name.pop_back(); // Omit the converted terminator.
    return name;
}
#endif
constexpr int baseline_digital_axis_threshold = 16384;
constexpr size_t count = static_cast<size_t>(Action::Count);
// Saved controller rows are positional: row i of every stored base and
// "modified" table holds Action(i), and decode_rows requires exactly `count`
// rows. Keyboard keys (names) and legacy controls.json names (import_legacy)
// use the same order. Inserting, removing, reordering or appending an Action
// changes what existing saves mean and needs a versioned migration first.
constexpr std::array<Action, 31> persisted_rows{{
    Action::A, Action::B, Action::Z, Action::Start, Action::L, Action::R,
    Action::CUp, Action::CDown, Action::CLeft, Action::CRight,
    Action::DUp, Action::DDown, Action::DLeft, Action::DRight,
    Action::MoveUp, Action::MoveDown, Action::MoveLeft, Action::MoveRight,
    Action::Menu, Action::SaveProgress, Action::Diagnostics, Action::IssueMarker,
    Action::FastForward, Action::SkipCutscene, Action::FreeCameraReset,
    Action::FreeCameraLeft, Action::FreeCameraRight, Action::FreeCameraUp,
    Action::FreeCameraDown, Action::FreeCameraForward, Action::FreeCameraBack}};
static_assert(count == persisted_rows.size() && [] {
    for (size_t row = 0; row < persisted_rows.size(); ++row)
        if (static_cast<size_t>(persisted_rows[row]) != row) return false;
    return true;
}(), "Action indices are persisted; change them only with a versioned profile migration");
// Retired detached free camera: the trailing FreeCamera* rows remain persisted
// compatibility data (parsed, stored, copied and serialized) but are inert.
// Runtime chord scans and new captures cover only the rows below this bound.
constexpr size_t live_action_rows = static_cast<size_t>(Action::FreeCameraReset);
static_assert(live_action_rows < count, "retired compatibility rows trail the live actions");
constexpr std::array<std::pair<Action, std::uint16_t>, 14> n64_buttons{{
    {Action::A,0x8000},{Action::B,0x4000},{Action::Z,0x2000},{Action::Start,0x1000},
    {Action::DUp,0x0800},{Action::DDown,0x0400},{Action::DLeft,0x0200},{Action::DRight,0x0100},
    {Action::L,0x0020},{Action::R,0x0010},{Action::CUp,0x0008},{Action::CDown,0x0004},
    {Action::CLeft,0x0002},{Action::CRight,0x0001}}};
constexpr std::array<const char*, count> names{{
    "a","b","z","start","l","r","c_up","c_down","c_left","c_right",
    "d_up","d_down","d_left","d_right","move_up","move_down","move_left","move_right",
    "menu","save_progress","diagnostics","issue_marker","fast_forward","skip_cutscene",
    "free_camera_reset","free_camera_left","free_camera_right","free_camera_up",
    "free_camera_down","free_camera_forward","free_camera_back"
}};
constexpr std::array<const char*, count> labels{{
    "A", "B", "Z", "Start", "L", "R", "C Up", "C Down", "C Left", "C Right",
    "D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right",
    "Move Up", "Move Down", "Move Left", "Move Right",
    "Open Menu", "Save Progress", "Toggle Diagnostics", "Mark Graphics Issue",
    "Fast Forward (Hold)", "Skip Cutscene", "Reset Free Camera",
    "Free Camera Left", "Free Camera Right", "Free Camera Up", "Free Camera Down",
    "Free Camera Forward", "Free Camera Back"
}};
constexpr unsigned index(Device device, unsigned slot) { return unsigned(device) * 2 + slot; }
using BindingTable = std::array<std::array<Binding, 8>, count>;
std::mutex binding_mutex;
BindingTable bindings{};
BindingTable modified_bindings{};
Binding modifier_binding{Device::Button, -1};
ModifierSoloBehavior modifier_solo = ModifierSoloBehavior::PassThrough;
int trigger_press_percent = 50, trigger_release_percent = 45;
BindingLayer scanned_layer = BindingLayer::Base;
std::array<std::array<std::array<bool, 8>, 2>, count> axis_latches{};
bool modifier_axis_latch = false;
std::map<std::pair<unsigned, int>, bool> chord_axis_latches;
std::vector<Binding> chord_suppressed_base;
std::array<bool, SDL_CONTROLLER_BUTTON_MAX> event_buttons_down{};
std::array<Sint16, SDL_CONTROLLER_AXIS_MAX> event_axes_values{};
std::map<std::pair<unsigned, int>, bool> event_axis_latches;
bool event_modifier_axis_latch = false;
SDL_JoystickID event_buttons_device = -1, event_axes_device = -1;
std::atomic_bool scanning{false};
std::atomic_bool suppress_input{false};
std::mutex capture_mutex;
Action scanned_action = Action::A;
Device scanned_device = Device::Keyboard;
unsigned scanned_slot = 0;
bool capture_armed = false;
bool capture_releasing = false;
std::uint64_t capture_id = 0;
std::string capture_profile;
std::atomic<SDL_JoystickID> capture_instance{-1};
std::chrono::steady_clock::time_point capture_deadline{}, release_neutral_since{};
constexpr auto capture_timeout = std::chrono::seconds(8);
constexpr auto release_cooldown = std::chrono::milliseconds(250);
struct OpenController {
    SDL_GameController* handle = nullptr;
    ControllerInfo info;
    std::optional<bool> camera_mapping;
};
std::mutex controller_mutex;
std::vector<OpenController> opened;
std::string wanted_guid;
std::string wanted_device_id;
SDL_JoystickID manual_instance = -1;
bool manual_required = false;
bool wanted_auto = false;
std::atomic<SDL_JoystickID> chosen{-1};
// SDL owner samples once per initialization; formatters on any thread read.
std::atomic_bool nintendo_button_labels{true};
struct DeviceRecord {
    ControllerType detected = ControllerType::Other; // SDL device, independent of user labels.
    std::string friendly_name;
    ControllerType type = ControllerType::Other;
    std::string active = "Default";
    std::map<std::string, BindingTable> profiles;
    struct ProfileExtras {
        // Legacy profiles inherit the connected device's layout and label choice.
        std::optional<ControllerType> layout, labels;
        BindingTable modified{};
        ProfileExtras() {
            for (auto& row : modified)
                for (unsigned i = 2; i < row.size(); ++i) row[i] = {Device(i / 2), -1};
        }
        bool menu_shortcut = false;
        Binding modifier{Device::Button, -1};
        ModifierSoloBehavior solo = ModifierSoloBehavior::PassThrough;
        int trigger_press = 50, trigger_release = 45;
        // Stored fields this build did not read; written back until an edit owns the field.
        // A stored entry that is not an object is kept whole until an extras edit replaces it.
        nlohmann::json retained = nlohmann::json::object();
        // Stored legacy {"base", "modified"} profile whose modified layer could not be read, or
        // could not move to an opaque extras entry; written back with only "base" updated
        // until a modified-layer edit or reset owns it.
        nlohmann::json legacy_base;
    };
    std::map<std::string, ProfileExtras> extras;
    // Stored profiles this build cannot decode, by name: never listed or
    // edited, written back unchanged, and their names stay reserved.
    nlohmann::json unreadable_profiles = nlohmann::json::object();
    nlohmann::json unreadable_extras = nlohmann::json::object();
    // Stored device-level values this build does not own, written back verbatim over the
    // model: unknown members, a wrong-type or out-of-range known field, and an "active" that
    // names no readable profile. An edit of a known field takes it over (own_device_field).
    nlohmann::json retained_fields = nlohmann::json::object();
};
std::map<std::string, DeviceRecord> device_records;
// Stored device entries this build cannot save faithfully, written back unchanged as
// {base if stored, extras if stored}: a non-object base, a base whose profiles member is
// not an object or holds no profile, a readable base whose extras entry is not an object
// or holds a non-object entry for a readable profile, or an extras entry with no base device. A connected device with such an entry edits for
// this session only.
std::map<std::string, std::pair<std::optional<nlohmann::json>, std::optional<nlohmann::json>>> unreadable_devices;
// A stored profile string that is not a profile document, or a stored value that is not a
// string, is never overwritten this session and nothing is decoded from it.
bool profile_store_unreadable = false;
// The extras string could not be read: the readable base stays usable with default extras,
// and saving is refused for the session so neither stored string is rewritten.
bool extras_store_unreadable = false;
// Root members other than "devices" of each stored document, written back verbatim.
nlohmann::json stored_profile_root = nlohmann::json::object();
nlohmann::json stored_extras_root = nlohmann::json::object();
std::string active_device_id;
std::string active_profile_key;
// Caller holds binding_mutex. Old profiles retain the original device-based defaults.
ControllerType active_layout(const DeviceRecord& record) {
    return record.extras.at(record.active).layout.value_or(record.detected);
}
bool uses_n64_layout() {
    return !active_profile_key.empty() && active_layout(device_records.at(active_profile_key)) == ControllerType::N64;
}
bool active_menu_shortcut() {
    if (active_profile_key.empty()) return false;
    const auto& record = device_records.at(active_profile_key);
    return record.extras.at(record.active).menu_shortcut;
}
BindingTable legacy_template{};
BindingTable classic_template{};
std::string legacy_preferred_guid;
std::map<std::string, BindingTable> legacy_profile_tables;
std::map<std::string, std::string> legacy_assignments;
std::atomic_uint64_t published_buttons{0};
// Keep base pad taps by physical source until the poll. A modifier
// arriving last can retract one source without eating a simultaneous key,
// another button, or the action produced by the chord itself.
struct ButtonTaps {
    std::atomic_uint32_t independent{};
    std::atomic_uint32_t buttons[SDL_CONTROLLER_BUTTON_MAX]{};
    std::atomic_uint32_t axes[2][SDL_CONTROLLER_AXIS_MAX]{};

    std::atomic_uint32_t& source(Binding b) {
        if (b.device == Device::Button) return buttons[b.code];
        return axes[b.device == Device::AxisNegative][b.code];
    }
    uint32_t take() {
        auto value = independent.exchange(0);
        for (auto& button : buttons) value |= button.exchange(0);
        for (auto& side : axes) for (auto& axis : side) value |= axis.exchange(0);
        return value;
    }
};
ButtonTaps transient_buttons;
std::atomic_bool mapped_activity{false};
std::atomic<float> baseline_x{0}, baseline_y{0};
std::atomic_int published_x{0}, published_y{0}, published_rx{0}, published_ry{0};
std::atomic_bool published_enabled{false}, published_physical{false}, published_rumble{false};
std::atomic_bool desired_rumble{false};
bool applied_rumble = false;
SDL_JoystickID applied_rumble_device = -1;
std::chrono::steady_clock::time_point last_rumble_update{};
MenuGamepadState published_menu_pad{};
bool controller_menu_edge = false;
std::uint32_t held_menu_buttons = 0;
bool held_menu_stick = false;
std::uint64_t mapping_revision = 0;
ButtonTaps menu_taps;
void menu_bindings_changed() {
    ++mapping_revision;
    menu_taps.take();
}

// Menu tabs use the bumpers on modern pads. If a player repurposes a
// bumper for Select, Back or navigation, let that action own the press.
template<typename Pressed, typename Shoulder>
std::uint32_t menu_actions(const BindingTable& base, bool n64, Pressed pressed, Shoulder shoulder) {
    std::uint32_t actions = 0;
    for (Action action : {Action::A, Action::B, Action::Start,
             Action::DUp, Action::DDown, Action::DLeft, Action::DRight})
        if (pressed(action)) actions |= menu_bit(action);
    const auto tab = [&](Action action, SDL_GameControllerButton button) {
        if (n64) return pressed(action);
        if (!shoulder(button)) return false;
        for (Action other : {Action::A, Action::B, Action::Start, Action::Menu,
                 Action::DUp, Action::DDown, Action::DLeft, Action::DRight,
                 Action::MoveUp, Action::MoveDown, Action::MoveLeft, Action::MoveRight}) {
            for (const auto& binding : base[size_t(other)])
                if (binding.device == Device::Button && binding.code == button) return false;
        }
        return true;
    };
    if (tab(Action::L, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) actions |= menu_bit(Action::L);
    if (tab(Action::R, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) actions |= menu_bit(Action::R);
    // A and B can temporarily share a source halfway through a swap.
    // Keep Select usable to finish the edit without also closing Settings.
    if (actions & menu_bit(Action::A)) actions &= ~menu_bit(Action::B);
    return actions;
}
bool last_fast_forward = false;
bool last_menu_binding = false;
bool last_focused = false;
bool focus_transition_pending = false;
SDL_Window* frontend_window = nullptr; // SDL/UI thread only.
bool background_hint_initialized = false;
bool last_background_hint = false;
bool baseline_background_controller = false; // Immutable session policy, SDL owner only.
bool was_menu_open = true;
std::uint16_t suppressed_buttons = 0;
std::uint16_t suppressed_keyboard_buttons = 0;
bool suppress_move = false, suppress_camera = false;
// SDL owner only. Selection, profile and mapping changes need a fresh
// neutral publication before an old held direction may become a camera move.
SDL_JoystickID camera_sample_device = -1;
float camera_raw_x = 0, camera_raw_y = 0;
bool camera_needs_neutral = true;
bool suppress_keyboard_move = false;
bool suppress_fast_forward = false;
bool suppress_fast_key = false;
std::array<bool, count> last_utility_binding{};
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
std::atomic_bool persistent_input_reset_pending{false};
bool persistent_input_quarantine = false; // SDL/UI thread only.
#endif
std::atomic_bool diagnostics_toggle_pending{false};
std::atomic_uint32_t issue_marker_pending{0};
std::atomic_uint64_t total_keydowns{0}, relevant_keydowns{0}, escape_keydowns{0}, return_keydowns{0},
    function_keydowns{0}, accepted_save_progress{0}, accepted_diagnostics{0}, accepted_issue_markers{0},
    accepted_fast_forward{0}, accepted_cutscene_skips{0};
std::atomic_uint32_t last_scancode{0};
std::atomic_bool last_repeat{false}, last_game_started{false}, last_keyboard_focus{false},
    last_all_input_disabled{false}, last_context_capture{false}, last_binding_scan{false}, last_skip_events{false};

bool background_input_enabled() {
    return host().baseline ? baseline_background_controller :
        tooie::frontend::settings::get_bool("background_input_mode", true);
}
bool analog_camera_input_enabled() {
    return !host().baseline && tooie::frontend::settings::get_bool("tooie_analog_camera_enabled", false);
}
void sync_background_joystick_events(bool enabled) {
    if (!background_hint_initialized || last_background_hint != enabled) {
        // SDL's default is off. This must be set before polling/updating the
        // controller; publishing its cached state alone cannot restore input.
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, enabled ? "1" : "0");
        last_background_hint = enabled;
        background_hint_initialized = true;
    }
}

std::string setting_key(Action action, Device device, unsigned slot) {
    return std::string("input.") + names[static_cast<size_t>(action)] + "." +
        std::to_string(unsigned(device)) + "." + std::to_string(slot);
}
void put(BindingTable& table, Action action, Device device, int code, unsigned slot = 0) {
    table[static_cast<size_t>(action)][index(device, slot)] = {device, code};
}
BindingTable defaults(bool n64_layout = false) {
    BindingTable table{};
    for (auto& row : table) for (unsigned i = 0; i < row.size(); ++i) row[i] = {Device(i / 2), -1};
    put(table, Action::A, Device::Keyboard, SDL_SCANCODE_J);
    put(table, Action::B, Device::Keyboard, SDL_SCANCODE_K);
    put(table, Action::Z, Device::Keyboard, SDL_SCANCODE_SPACE);
    put(table, Action::Start, Device::Keyboard, SDL_SCANCODE_RETURN);
    put(table, Action::L, Device::Keyboard, SDL_SCANCODE_Q);
    put(table, Action::R, Device::Keyboard, SDL_SCANCODE_E);
    put(table, Action::CUp, Device::Keyboard, SDL_SCANCODE_UP);
    put(table, Action::CDown, Device::Keyboard, SDL_SCANCODE_DOWN);
    put(table, Action::CLeft, Device::Keyboard, SDL_SCANCODE_LEFT);
    put(table, Action::CRight, Device::Keyboard, SDL_SCANCODE_RIGHT);
    put(table, Action::DUp, Device::Keyboard, SDL_SCANCODE_T);
    put(table, Action::DDown, Device::Keyboard, SDL_SCANCODE_G);
    put(table, Action::DLeft, Device::Keyboard, SDL_SCANCODE_F);
    put(table, Action::DRight, Device::Keyboard, SDL_SCANCODE_H);
    put(table, Action::MoveUp, Device::Keyboard, SDL_SCANCODE_W);
    put(table, Action::MoveDown, Device::Keyboard, SDL_SCANCODE_S);
    put(table, Action::MoveLeft, Device::Keyboard, SDL_SCANCODE_A);
    put(table, Action::MoveRight, Device::Keyboard, SDL_SCANCODE_D);
    put(table, Action::Menu, Device::Keyboard, SDL_SCANCODE_ESCAPE);
    if (host().baseline) {
        put(table, Action::A, Device::Button, SDL_CONTROLLER_BUTTON_A);
        put(table, Action::B, Device::Button, n64_layout ? SDL_CONTROLLER_BUTTON_B : SDL_CONTROLLER_BUTTON_X);
        put(table, Action::Start, Device::Button, SDL_CONTROLLER_BUTTON_START);
        if (n64_layout) {
            put(table, Action::L, Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            put(table, Action::R, Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        } else {
            put(table, Action::L, Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSTICK);
            put(table, Action::R, Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            put(table, Action::CUp, Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            put(table, Action::CDown, Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            put(table, Action::CLeft, Device::Button, SDL_CONTROLLER_BUTTON_Y);
            put(table, Action::CRight, Device::Button, SDL_CONTROLLER_BUTTON_B);
        }
        if (!n64_layout) put(table, Action::Menu, Device::Button, SDL_CONTROLLER_BUTTON_BACK);
        put(table, Action::DUp, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_UP);
        put(table, Action::DDown, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        put(table, Action::DLeft, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        put(table, Action::DRight, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        put(table, Action::MoveUp, Device::AxisNegative, SDL_CONTROLLER_AXIS_LEFTY);
        put(table, Action::MoveDown, Device::AxisPositive, SDL_CONTROLLER_AXIS_LEFTY);
        put(table, Action::MoveLeft, Device::AxisNegative, SDL_CONTROLLER_AXIS_LEFTX);
        put(table, Action::MoveRight, Device::AxisPositive, SDL_CONTROLLER_AXIS_LEFTX);
        put(table, Action::Z, Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
        put(table, Action::CLeft, Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTX);
        put(table, Action::CRight, Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTX);
        put(table, Action::CUp, Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTY);
        put(table, Action::CDown, Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTY);
        // Player F6 hold; inert unless the host offers set_fast_forward_held.
        if (const auto* product = host().product; product && product->set_fast_forward_held)
            put(table, Action::FastForward, Device::Keyboard, SDL_SCANCODE_F6);
        if (const auto* product = host().product; product && product->dispatch)
            put(table, Action::Diagnostics, Device::Keyboard, SDL_SCANCODE_F3);
        return table;
    }
    put(table, Action::Diagnostics, Device::Keyboard, SDL_SCANCODE_F3);
    put(table, Action::IssueMarker, Device::Keyboard, SDL_SCANCODE_F4);
    put(table, Action::SaveProgress, Device::Keyboard, SDL_SCANCODE_F5);
    put(table, Action::FastForward, Device::Keyboard, SDL_SCANCODE_F6);
    put(table, Action::SkipCutscene, Device::Keyboard, SDL_SCANCODE_F7);
    // Retired free-camera defaults: inert compatibility data with no live consumer.
    put(table, Action::FreeCameraReset, Device::Keyboard, SDL_SCANCODE_KP_5);
    put(table, Action::FreeCameraLeft, Device::Keyboard, SDL_SCANCODE_KP_4);
    put(table, Action::FreeCameraRight, Device::Keyboard, SDL_SCANCODE_KP_6);
    put(table, Action::FreeCameraUp, Device::Keyboard, SDL_SCANCODE_KP_9);
    put(table, Action::FreeCameraDown, Device::Keyboard, SDL_SCANCODE_KP_3);
    put(table, Action::FreeCameraForward, Device::Keyboard, SDL_SCANCODE_KP_8);
    put(table, Action::FreeCameraBack, Device::Keyboard, SDL_SCANCODE_KP_2);
    put(table, Action::A, Device::Button, SDL_CONTROLLER_BUTTON_A);
    put(table, Action::B, Device::Button, SDL_CONTROLLER_BUTTON_X);
    put(table, Action::Start, Device::Button, SDL_CONTROLLER_BUTTON_START);
    put(table, Action::L, Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    put(table, Action::CLeft, Device::Button, SDL_CONTROLLER_BUTTON_Y);
    put(table, Action::CRight, Device::Button, SDL_CONTROLLER_BUTTON_B);
    put(table, Action::CUp, Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSTICK);
    put(table, Action::CDown, Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    put(table, Action::DUp, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_UP);
    put(table, Action::DDown, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    put(table, Action::DLeft, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    put(table, Action::DRight, Device::Button, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    put(table, Action::Menu, Device::Button, SDL_CONTROLLER_BUTTON_BACK);
    put(table, Action::MoveUp, Device::AxisNegative, SDL_CONTROLLER_AXIS_LEFTY);
    put(table, Action::MoveDown, Device::AxisPositive, SDL_CONTROLLER_AXIS_LEFTY);
    put(table, Action::MoveLeft, Device::AxisNegative, SDL_CONTROLLER_AXIS_LEFTX);
    put(table, Action::MoveRight, Device::AxisPositive, SDL_CONTROLLER_AXIS_LEFTX);
    put(table, Action::Z, Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    put(table, Action::R, Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    put(table, Action::CLeft, Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTX);
    put(table, Action::CRight, Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTX);
    put(table, Action::CUp, Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTY);
    put(table, Action::CDown, Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTY);
    return table;
}
void reset_input_latches() {
    menu_bindings_changed();
    camera_needs_neutral = true;
    axis_latches = {}; modifier_axis_latch = false; chord_axis_latches.clear(); chord_suppressed_base.clear();
    event_buttons_down.fill(false); event_axes_values.fill(0); event_axis_latches.clear();
    event_modifier_axis_latch = false; event_buttons_device = event_axes_device = -1;
}
void copy_controller_bindings(BindingTable& to, const BindingTable& from) {
    for (size_t a = 0; a < count; ++a)
        for (unsigned i = 2; i < 8; ++i) to[a][i] = from[a][i];
}
// Caller holds binding_mutex; profile and latch ownership stay with the caller.
void apply_profile_extras(const DeviceRecord::ProfileExtras& extra) {
    menu_bindings_changed();
    camera_needs_neutral = true;
    modified_bindings = extra.modified;
    modifier_binding = extra.modifier;
    modifier_solo = extra.solo;
    trigger_press_percent = extra.trigger_press;
    trigger_release_percent = extra.trigger_release;
}
bool profile_name_taken(const DeviceRecord& record, const std::string& name) {
    return record.profiles.contains(name) || record.unreadable_profiles.contains(name) ||
        record.unreadable_extras.contains(name);
}
// An explicit edit owns these stored extras fields. A stored entry that is not
// an object cannot hold them, so the edit replaces that entry whole.
void own_fields(DeviceRecord::ProfileExtras& extra, std::initializer_list<const char*> fields) {
    if (!extra.retained.is_object()) extra.retained = nlohmann::json::object();
    for (const char* field : fields) extra.retained.erase(field);
}
// A modified-layer edit or reset owns the stored legacy object's "modified" member. Its
// other members stay; an object left holding only "base" returns to the array schema.
void own_legacy_modified(DeviceRecord::ProfileExtras& extra) {
    if (!extra.legacy_base.is_object()) {
        extra.legacy_base = nullptr;
        return;
    }
    extra.legacy_base.erase("modified");
    if (extra.legacy_base.size() == 1 && extra.legacy_base.contains("base")) extra.legacy_base = nullptr;
}
// An explicit edit of a device-level field replaces the stored value it retained.
void own_device_field(DeviceRecord& record, const char* field) {
    record.retained_fields.erase(field);
}
DeviceRecord& record_for(const std::string& id) {
    auto& record = device_records[id];
    if (record.profiles.empty()) {
        std::string name = "Default";
        for (int n = 2; profile_name_taken(record, name); ++n) name = "Default " + std::to_string(n);
        record.profiles.emplace(std::move(name), legacy_template);
    }
    if (!record.profiles.contains(record.active)) record.active = record.profiles.begin()->first;
    record.extras.try_emplace(record.active);
    return record;
}
void save_profiles() {
    // Fail closed: when either stored string could not be read, both stay exactly as loaded.
    if (profile_store_unreadable || extras_store_unreadable) return;
    // While the selected controller's stored entry is kept verbatim, its edits are session-only
    // and no save runs at all. Otherwise this save would also serialize other in-memory records,
    // such as the default record connect() creates for another connected controller, and
    // rewrite the stored strings.
    if (!active_profile_key.empty() && unreadable_devices.contains(active_profile_key)) return;
    nlohmann::json devices = nlohmann::json::object();
    nlohmann::json extra_devices = nlohmann::json::object();
    for (auto& [id, record] : device_records) {
        if (id.find("|live-instance:") != std::string::npos || unreadable_devices.contains(id)) continue;
        if (id == active_profile_key && record.profiles.contains(record.active)) {
            auto& extra = record.extras[record.active];
            extra.modified = modified_bindings; extra.modifier = modifier_binding; extra.solo = modifier_solo;
            extra.trigger_press = trigger_press_percent; extra.trigger_release = trigger_release_percent;
        }
        nlohmann::json profiles = nlohmann::json::object();
        nlohmann::json extras = nlohmann::json::object();
        auto encode_rows = [](const BindingTable& table) {
            nlohmann::json rows = nlohmann::json::array();
            for (const auto& row : table) {
                nlohmann::json codes = nlohmann::json::array();
                for (unsigned i = 2; i < 8; ++i) codes.push_back(row[i].code);
                rows.push_back(std::move(codes));
            }
            return rows;
        };
        for (const auto& [name, table] : record.profiles) {
            const auto extra_it = record.extras.find(name);
            const DeviceRecord::ProfileExtras extra = extra_it == record.extras.end()
                ? DeviceRecord::ProfileExtras{} : extra_it->second;
            // Alpha 3 and earlier read these arrays directly; keep this schema stable.
            nlohmann::json encoded_rows = encode_rows(table);
            if (extra.legacy_base.is_null()) {
                profiles[name] = std::move(encoded_rows);
            } else {
                nlohmann::json legacy = extra.legacy_base;
                nlohmann::json& profile = profiles[name];
                profile = std::move(legacy);
                profile["base"] = std::move(encoded_rows);
            }
            if (!extra.retained.is_object()) {
                extras[name] = extra.retained;
                continue;
            }
            extras[name] = {{"modified", encode_rows(extra.modified)},
                {"modifier", {unsigned(extra.modifier.device), extra.modifier.code}},
                {"solo", unsigned(extra.solo)}, {"trigger_press", extra.trigger_press},
                {"trigger_release", extra.trigger_release}};
            if (extra.menu_shortcut) extras[name]["menu_shortcut"] = true;
            if (extra.layout) extras[name]["layout"] = unsigned(*extra.layout);
            if (extra.labels) extras[name]["labels"] = unsigned(*extra.labels);
            extras[name].update(extra.retained);
        }
        profiles.update(record.unreadable_profiles);
        extras.update(record.unreadable_extras);
        nlohmann::json device = {{"friendly_name", record.friendly_name},
            {"type", unsigned(record.type)}, {"active", record.active}, {"profiles", std::move(profiles)}};
        device.update(record.retained_fields); // Stored values this build does not own win.
        devices[id] = std::move(device);
        extra_devices[id] = std::move(extras);
    }
    for (const auto& [id, stored] : unreadable_devices) {
        if (stored.first) devices[id] = *stored.first;
        if (stored.second) extra_devices[id] = *stored.second;
    }
    nlohmann::json profile_doc = stored_profile_root;
    profile_doc["devices"] = std::move(devices);
    nlohmann::json extras_doc = stored_extras_root;
    extras_doc["devices"] = std::move(extra_devices);
    tooie::frontend::settings::set_string("tooie_input_profiles_v1", profile_doc.dump());
    tooie::frontend::settings::set_string("tooie_input_profile_extras_v1", extras_doc.dump());
}
// Stored-schema integer read: values outside [lo, hi] never wrap into a valid code. Requires hi >= 0.
bool stored_int(const nlohmann::json& value, int lo, int hi, int& out) {
    if (!value.is_number_integer()) return false;
    if (value.is_number_unsigned() && value.get<std::uint64_t>() > std::uint64_t(hi)) return false;
    const auto checked = value.get<std::int64_t>();
    if (checked < lo || checked > hi) return false;
    out = int(checked);
    return true;
}
void load_profiles() {
    device_records.clear();
    unreadable_devices.clear();
    profile_store_unreadable = false;
    extras_store_unreadable = false;
    stored_profile_root = nlohmann::json::object();
    stored_extras_root = nlohmann::json::object();
    try {
        // Both strings are checked even when the base is empty: either one that
        // cannot be read stays unchanged, including through startup legacy import.
        // A present stored value that is not a string is unreadable, never absent.
        using tooie::frontend::settings::StoredKind;
        const auto profiles_kind = tooie::frontend::settings::stored_kind("tooie_input_profiles_v1");
        const auto extras_kind = tooie::frontend::settings::stored_kind("tooie_input_profile_extras_v1");
        const auto source = tooie::frontend::settings::get_string("tooie_input_profiles_v1", "");
        const auto extra_source = tooie::frontend::settings::get_string("tooie_input_profile_extras_v1", "");
        const auto doc = source.empty() ? nlohmann::json::object() : nlohmann::json::parse(source, nullptr, false);
        const auto extra_doc = extra_source.empty() ? nlohmann::json::object() :
            nlohmann::json::parse(extra_source, nullptr, false);
        const auto unreadable = [](const nlohmann::json& stored) {
            return !stored.is_object() || (stored.contains("devices") && !stored["devices"].is_object());
        };
        profile_store_unreadable = profiles_kind == StoredKind::Other || unreadable(doc);
        extras_store_unreadable = extras_kind == StoredKind::Other || unreadable(extra_doc);
        if (profile_store_unreadable) return;
        stored_profile_root = doc;
        stored_profile_root.erase("devices");
        if (!extras_store_unreadable) {
            stored_extras_root = extra_doc;
            stored_extras_root.erase("devices");
        }
        // An unreadable extras string contributes nothing: the readable base still loads,
        // with default extras, and save_profiles refuses to write either string.
        const auto extra_devices = extras_store_unreadable ? nlohmann::json::object()
            : extra_doc.value("devices", nlohmann::json::object());
        const auto base_devices = doc.value("devices", nlohmann::json::object());
        // An extras entry whose device has no base entry is kept whole.
        for (auto stored = extra_devices.begin(); stored != extra_devices.end(); ++stored)
            if (!base_devices.contains(stored.key()))
                unreadable_devices.emplace(stored.key(), std::pair{std::optional<nlohmann::json>{},
                    std::optional<nlohmann::json>(stored.value())});
        if (!doc.contains("devices")) return;
        auto decode_rows = [](const nlohmann::json& rows, BindingTable& table) {
            if (!rows.is_array() || rows.size() != count) return false;
            BindingTable decoded = table;
            for (size_t a = 0; a < count; ++a) {
                const auto& row = rows[a];
                if (!row.is_array() || row.size() != 6) return false;
                for (unsigned i = 2; i < 8; ++i) {
                    int code;
                    if (!stored_int(row[i - 2], -1, 255, code)) return false;
                    decoded[a][i].code = code;
                }
            }
            table = std::move(decoded);
            return true;
        };
        for (auto it = doc["devices"].begin(); it != doc["devices"].end(); ++it) {
            const auto& entry = it.value();
            const auto stored_extras = extra_devices.find(it.key());
            const auto profiles = entry.find("profiles");
            const auto keep_stored = [&] {
                unreadable_devices.emplace(it.key(), std::pair{std::optional<nlohmann::json>(entry),
                    stored_extras == extra_devices.end() ? std::optional<nlohmann::json>{}
                        : std::optional<nlohmann::json>(*stored_extras)});
            };
            if (!entry.is_object() || (profiles != entry.end() && !profiles->is_object())) {
                keep_stored();
                continue;
            }
            // Readable mappings stay usable; the device's opaque extras entry is never overwritten.
            if (stored_extras != extra_devices.end() && !stored_extras->is_object())
                keep_stored();
            DeviceRecord record;
            for (auto member = entry.begin(); member != entry.end(); ++member) {
                const auto& key = member.key();
                if (key != "friendly_name" && key != "type" && key != "active" && key != "profiles")
                    record.retained_fields[key] = member.value(); // Unknown device member.
            }
            // A present field of the wrong type, or an out-of-range type, is kept verbatim and
            // never treated as absent; the session uses the default until an edit owns it.
            if (const auto name = entry.find("friendly_name"); name != entry.end()) {
                if (name->is_string()) record.friendly_name = name->get<std::string>();
                else record.retained_fields["friendly_name"] = *name;
            }
            if (const auto stored_type = entry.find("type"); stored_type != entry.end()) {
                int type;
                if (stored_int(*stored_type, 0, int(ControllerType::SteamDeck), type)) record.type = ControllerType(type);
                else record.retained_fields["type"] = *stored_type;
            }
            const auto active = entry.find("active");
            if (active != entry.end()) {
                if (active->is_string()) record.active = active->get<std::string>();
                else record.retained_fields["active"] = *active;
            }
            const auto device_extras = stored_extras != extra_devices.end() && stored_extras->is_object()
                ? *stored_extras : nlohmann::json::object();
            if (profiles != entry.end())
                for (auto profile = profiles->begin(); profile != profiles->end(); ++profile) {
                    BindingTable base = legacy_template;
                    DeviceRecord::ProfileExtras extra;
                    const auto stored = device_extras.find(profile.key());
                    const bool opaque_extras = stored != device_extras.end() && !stored->is_object();
                    bool valid = false;
                    if (profile.value().is_array()) {
                        // Schema 1 stored only the base layer as rows of six codes.
                        valid = decode_rows(profile.value(), base);
                    } else if (profile.value().is_object() && profile.value().contains("base")) {
                        // Read the short-lived development shape defensively, then write Alpha 3 compatible arrays.
                        // Embedded modified data that cannot move to the extras entry (unreadable here,
                        // or that entry is opaque and written back whole) keeps this stored form instead.
                        // Members this build does not read, or a modified layer also present in the
                        // extras entry (which takes effect), keep the stored object as well.
                        valid = decode_rows(profile.value()["base"], base);
                        bool other_members = false;
                        for (auto member = profile.value().begin(); member != profile.value().end(); ++member)
                            other_members = other_members || (member.key() != "base" && member.key() != "modified");
                        const bool has_modified = profile.value().contains("modified");
                        const bool modified_read = has_modified && decode_rows(profile.value()["modified"], extra.modified);
                        const bool both_modified = has_modified && stored != device_extras.end() &&
                            stored->is_object() && stored->contains("modified");
                        if (valid && (other_members || both_modified || (has_modified && (!modified_read || opaque_extras))))
                            extra.legacy_base = profile.value();
                    }
                    if (!valid || profile.key().empty()) {
                        record.unreadable_profiles[profile.key()] = profile.value();
                        if (stored != device_extras.end()) record.unreadable_extras[profile.key()] = *stored;
                        continue;
                    }
                    if (opaque_extras) {
                        // Opaque entry for a readable profile: base mappings stay usable and the
                        // defaults apply, but no edit can be saved without replacing the stored
                        // value, so the whole device is kept verbatim and edits are session-only.
                        extra.retained = *stored;
                        keep_stored();
                    } else if (stored != device_extras.end()) {
                        // Each field read here moves into this build's model; the rest stays as stored.
                        auto& fields = extra.retained = *stored;
                        if (fields.contains("modified") && decode_rows(fields["modified"], extra.modified))
                            fields.erase("modified");
                        const auto read_type = [&](const char* key, std::optional<ControllerType>& target) {
                            int value;
                            const auto it = fields.find(key);
                            if (it != fields.end() && stored_int(*it, 0, int(ControllerType::SteamDeck), value) &&
                                value != int(ControllerType::GameCube)) {
                                target = ControllerType(value);
                                fields.erase(it);
                            }
                        };
                        read_type("layout", extra.layout);
                        read_type("labels", extra.labels);
                        if (auto it = fields.find("menu_shortcut"); it != fields.end() && it->is_boolean()) {
                            extra.menu_shortcut = it->get<bool>();
                            fields.erase(it);
                        }
                        int d, code, solo, press, release;
                        if (const auto modifier = fields.find("modifier"); modifier != fields.end() &&
                            modifier->is_array() && modifier->size() == 2 &&
                            stored_int((*modifier)[0], int(Device::Button), int(Device::AxisNegative), d) &&
                            stored_int((*modifier)[1], -1, 255, code)) {
                            extra.modifier = {Device(d), code};
                            fields.erase(modifier);
                        }
                        if (fields.contains("solo") &&
                            stored_int(fields["solo"], 0, int(ModifierSoloBehavior::ModifierOnly), solo)) {
                            extra.solo = ModifierSoloBehavior(solo);
                            fields.erase("solo");
                        }
                        // Checked before narrowing; stored integers keep the existing clamps.
                        if (fields.contains("trigger_press") &&
                            stored_int(fields["trigger_press"], INT_MIN, INT_MAX, press)) {
                            extra.trigger_press = std::clamp(press, 1, 100);
                            fields.erase("trigger_press");
                        }
                        if (fields.contains("trigger_release") &&
                            stored_int(fields["trigger_release"], INT_MIN, INT_MAX, release)) {
                            extra.trigger_release = release;
                            fields.erase("trigger_release");
                        }
                        extra.trigger_release = std::clamp(extra.trigger_release, 0, extra.trigger_press - 1);
                    }
                    record.profiles.emplace(profile.key(), std::move(base));
                    record.extras.emplace(profile.key(), std::move(extra));
                }
            // Extras entries with no base profile are kept whole; their names stay reserved.
            for (auto stored = device_extras.begin(); stored != device_extras.end(); ++stored)
                if (profiles == entry.end() || !profiles->contains(stored.key()))
                    record.unreadable_extras[stored.key()] = stored.value();
            // An "active" naming no readable profile is kept verbatim; the session falls back.
            if (active != entry.end() && active->is_string() && !record.profiles.contains(record.active))
                record.retained_fields["active"] = *active;
            if (!record.profiles.empty() || !record.unreadable_profiles.empty())
                device_records.emplace(it.key(), std::move(record));
            else
                keep_stored(); // Nothing to own: the whole stored device stays as it is.
        }
    } catch (const std::exception&) {
        // Fail closed: nothing from this load is written over the stored strings.
        device_records.clear();
        unreadable_devices.clear();
        profile_store_unreadable = true;
    }
}
void activate_device(const ControllerInfo* info) {
    std::string next_profile_key = info ? info->stable_id : "";
    if (info && info->ambiguous)
        next_profile_key += "|live-instance:" + std::to_string(info->instance);

    if (next_profile_key != active_profile_key)
        reset_input_latches();

    std::lock_guard lock(binding_mutex);
    active_device_id = info ? info->stable_id : "";
    active_profile_key = next_profile_key;

    if (info && info->ambiguous && !device_records.contains(active_profile_key))
        device_records.emplace(active_profile_key, record_for(active_device_id));

    if (!active_profile_key.empty()) {
        auto& record = record_for(active_profile_key);
        copy_controller_bindings(bindings, record.profiles.at(record.active));

        const auto& extra = record.extras.at(record.active);
        apply_profile_extras(extra);
    } else {
        copy_controller_bindings(bindings, legacy_template);
        modified_bindings = {};
        modifier_binding = {Device::Button, -1};
        modifier_solo = ModifierSoloBehavior::PassThrough;
        trigger_press_percent = 50;
        trigger_release_percent = 45;
    }
}

// SDL owner, with controller_mutex held: stop the old handle before it can close.
void stop_rumble() {
    const auto it = std::find_if(opened.begin(), opened.end(), [](const auto& entry) {
        return entry.info.instance == applied_rumble_device;
    });
    if (applied_rumble && it != opened.end())
        SDL_GameControllerRumble(it->handle, 0, 0, 0);
    applied_rumble = false;
    applied_rumble_device = -1;
    last_rumble_update = {};
    desired_rumble.store(false, std::memory_order_release);
}
void choose_controller() {
    std::sort(opened.begin(), opened.end(), [](const auto& a, const auto& b) {
        return std::tie(a.info.guid, a.info.instance) < std::tie(b.info.guid, b.info.instance);
    });

    for (auto& entry : opened)
        entry.info.ambiguous = std::count_if(opened.begin(), opened.end(), [&](const auto& other) {
            return other.info.stable_id == entry.info.stable_id;
        }) > 1;

    auto it = manual_instance < 0 ? opened.end() :
        std::find_if(opened.begin(), opened.end(), [](const auto& entry) {
            return entry.info.instance == manual_instance;
        });

    if (it == opened.end() && !manual_required && !wanted_device_id.empty()) {
        const auto matches = std::count_if(opened.begin(), opened.end(), [](const auto& entry) {
            return entry.info.stable_id == wanted_device_id;
        });
        if (matches == 1)
            it = std::find_if(opened.begin(), opened.end(), [](const auto& entry) {
                return entry.info.stable_id == wanted_device_id;
            });
    }

    if (it == opened.end() && !manual_required && wanted_device_id.empty() && !wanted_guid.empty()) {
        const auto matches = std::count_if(opened.begin(), opened.end(), [](const auto& entry) {
            return entry.info.guid == wanted_guid;
        });
        if (matches == 1)
            it = std::find_if(opened.begin(), opened.end(), [](const auto& entry) {
                return entry.info.guid == wanted_guid;
            });
    }

    if (it == opened.end() && !manual_required && wanted_device_id.empty() &&
        wanted_guid.empty() && opened.size() == 1)
        it = opened.begin();

    if (it == opened.end() && !manual_required && wanted_auto) {
        const auto previous = chosen.load(std::memory_order_acquire);
        it = std::find_if(opened.begin(), opened.end(), [previous](const auto& entry) {
            return entry.info.instance == previous;
        });
        if (it == opened.end() && !opened.empty())
            it = opened.begin();
    }

    const auto selected = it == opened.end() ? -1 : it->info.instance;
    if (selected != chosen.load(std::memory_order_acquire)) stop_rumble();
    chosen.store(selected, std::memory_order_release);
    for (auto& entry : opened)
        entry.info.selected = entry.info.instance == selected;

    published_physical.store(selected >= 0, std::memory_order_release);
    published_rumble.store(it != opened.end() && it->info.rumble, std::memory_order_release);
    activate_device(it == opened.end() ? nullptr : &it->info);
}
bool n64_mapping(const ControllerInfo& info) {
    if (info.vendor == 0x057e && info.product == 0x2019) return true;
    auto name = info.name + " " + info.mapping_name;
    for (char& c : name) c = char(std::tolower(static_cast<unsigned char>(c)));
    return name.find("n64") != name.npos || name.find("nintendo 64") != name.npos ||
        name.find("nso ") != name.npos;
}

ControllerType detect_layout(SDL_GameController* pad, const ControllerInfo& info) {
    if (n64_mapping(info)) return ControllerType::N64;
    if (info.name.find("Steam Deck") != std::string::npos) return ControllerType::SteamDeck;
    if (info.name.find("Steam Controller") != std::string::npos) return ControllerType::Steam;
    switch (SDL_GameControllerGetType(pad)) {
    case SDL_CONTROLLER_TYPE_PS4: return ControllerType::DualShock;
    case SDL_CONTROLLER_TYPE_PS5: return ControllerType::DualSense;
    case SDL_CONTROLLER_TYPE_XBOX360:
    case SDL_CONTROLLER_TYPE_XBOXONE: return ControllerType::Xbox;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: return ControllerType::NintendoPro;
    default: return ControllerType::Other;
    }
}

void connect(int device_index) {
    if (!SDL_IsGameController(device_index)) return;
    auto* handle = SDL_GameControllerOpen(device_index);
    if (!handle) return;
    auto* joystick = SDL_GameControllerGetJoystick(handle);
    if (!joystick) { SDL_GameControllerClose(handle); return; }
    const auto instance = SDL_JoystickInstanceID(joystick);
    if (std::any_of(opened.begin(), opened.end(), [instance](const auto& e) { return e.info.instance == instance; })) {
        SDL_GameControllerClose(handle); return;
    }
    Uint16 vendor = 0, product = 0, version = 0, crc16 = 0;
    SDL_GetJoystickGUIDInfo(SDL_JoystickGetGUID(joystick), &vendor, &product, &version, &crc16);
    const char* serial = SDL_JoystickGetSerial(joystick);
    const char* path = SDL_JoystickPath(joystick);
    char guid_text[33]{};
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joystick), guid_text, sizeof(guid_text));
    // Keep the saved preferred-controller identity format used by older profiles.
    const std::string guid = "SERIAL_" + std::string(serial ? serial : "") +
        "_VID_" + std::to_string(vendor) + "_PID_" + std::to_string(product) +
        "_VERSION_" + std::to_string(version) + "_CRC16_" + std::to_string(crc16);
    const char* hardware_name = SDL_JoystickName(joystick);
    const char* mapping_name = SDL_GameControllerName(handle);
    const std::string serial_text = serial ? serial : "";
    const std::string path_text = path ? path : "";
    std::string device_name;
#if defined(_WIN32)
    device_name = hid_product_name(path);
#endif
    if (device_name.empty()) device_name = hardware_name ? hardware_name : "Controller";
    const std::string stable = std::string(guid_text) + ":" + std::to_string(vendor) + ":" +
        std::to_string(product) + (serial_text.empty() ? (path_text.empty() ? "" : ":path:" + path_text)
            : ":serial:" + serial_text);
    ControllerInfo info{instance, guid, std::move(device_name), false,
        SDL_JoystickHasRumble(joystick) == SDL_TRUE};
    info.stable_id = stable; info.serial = serial_text; info.path = path_text;
    info.mapping_name = mapping_name ? mapping_name : "";
    info.sdl_guid = guid_text;
    info.vendor = vendor; info.product = product;
    {
        std::lock_guard lock(binding_mutex);
        if (!device_records.contains(stable) && !legacy_profile_tables.empty()) {
            DeviceRecord migrated;
            BindingTable initial=legacy_template;
            // Only the old preferred device receives the canonical input.*
            // overlay. Other known devices retain their own old assignment (or
            // the shared mapping), rather than inheriting the preferred pad.
            if (!legacy_preferred_guid.empty() && guid!=legacy_preferred_guid) {
                const auto assignment=legacy_assignments.find(guid);
                const auto selected=assignment==legacy_assignments.end()
                    ? legacy_profile_tables.end():legacy_profile_tables.find(assignment->second);
                const auto shared=legacy_profile_tables.find("controller_sp");
                initial=selected!=legacy_profile_tables.end()?selected->second:
                    shared!=legacy_profile_tables.end()?shared->second:defaults();
            }
            migrated.profiles.emplace("Default",std::move(initial));
            migrated.extras.emplace("Default", DeviceRecord::ProfileExtras{});
            for (const auto& [key, table] : legacy_profile_tables) {
                if (key == "controller_sp") continue;
                const auto profile_name = key == "Default" ? "Default (legacy)" : key;
                migrated.profiles.emplace(profile_name, table);
                migrated.extras.emplace(profile_name, DeviceRecord::ProfileExtras{});
            }
            device_records.emplace(stable, std::move(migrated));
            save_profiles();
        }
        const bool fresh = !device_records.contains(stable);
        auto& device = record_for(stable);
        if (host().baseline) device.detected = detect_layout(handle, info);
        if (fresh) {
            device.type = device.detected;
            if (device.detected == ControllerType::N64)
                copy_controller_bindings(device.profiles.at(device.active), classic_template);
        }
        const auto& configured_name = device.friendly_name;
        info.friendly_name = configured_name.empty() ? info.name : configured_name;
    }
    opened.push_back({handle, std::move(info)});
    choose_controller();
}
SDL_GameController* selected_controller() {
    const auto wanted = chosen.load(std::memory_order_acquire);
    const auto it = std::find_if(opened.begin(), opened.end(), [wanted](const auto& e) { return e.info.instance == wanted; });
    return it == opened.end() ? nullptr : it->handle;
}
bool same_binding(Binding a, Binding b) { return a.device == b.device && a.code == b.code; }

// Inspect the actual SDL mapping, independent of vendor, controller family
// and the editable label. A pair of button-backed C axes is not a stick.
bool has_camera_mapping(const OpenController& pad) {
    auto* controller = pad.handle;
    auto* stick = SDL_GameControllerGetJoystick(controller);
    if (!stick || n64_mapping(pad.info)) return false;
    const int axes = SDL_JoystickNumAxes(stick);
    const auto axis = [&](SDL_GameControllerAxis id) {
        const auto bind = SDL_GameControllerGetBindForAxis(controller, id);
        return bind.bindType == SDL_CONTROLLER_BINDTYPE_AXIS ? bind.value.axis : -1;
    };
    const int x = axis(SDL_CONTROLLER_AXIS_RIGHTX), y = axis(SDL_CONTROLLER_AXIS_RIGHTY);
    const int left_x = axis(SDL_CONTROLLER_AXIS_LEFTX), left_y = axis(SDL_CONTROLLER_AXIS_LEFTY);
    if (x < 0 || y < 0 || x >= axes || y >= axes || x == y ||
        left_x < 0 || left_y < 0 || left_x >= axes || left_y >= axes || left_x == left_y)
        return false;

    // GetBindForAxis reports one source. The full mapping also exposes
    // split directions, duplicate sources and aliases to buttons/triggers.
    char* mapping = SDL_GameControllerMapping(controller);
    if (!mapping) return false;
    // SDL ignores spaces in binding fields. Normalize them before checking
    // aliases so an alternate spelling cannot hide a shared axis.
    char* end = mapping;
    for (char* cur = mapping; *cur; ++cur)
        if (*cur != ' ') *end++ = char(std::tolower(static_cast<unsigned char>(*cur)));
    std::string_view fields(mapping, size_t(end - mapping));
    unsigned found_x = 0, found_y = 0;
    bool valid = true;
    while (!fields.empty()) {
        const auto end = fields.find(',');
        const auto field = fields.substr(0, end);
        fields.remove_prefix(end == fields.npos ? fields.size() : end + 1);
        const auto colon = field.find(':');
        if (colon == field.npos) continue;
        const auto target = field.substr(0, colon);
        // A hexadecimal controller CRC can also begin with a followed by digits.
        if (target == "crc" || target == "platform" || target == "hint" || target == "type") continue;
        auto source = field.substr(colon + 1);
        const bool split = source.starts_with('+') || source.starts_with('-');
        if (split) source.remove_prefix(1);
        if (source.ends_with('~')) source.remove_suffix(1);
        int raw = -1;
        if (source.starts_with('a') && source.size() > 1 && source[1] >= '0' && source[1] <= '9') {
            source.remove_prefix(1);
            const auto result = std::from_chars(source.data(), source.data() + source.size(), raw);
            if (result.ec != std::errc{} || result.ptr != source.data() + source.size()) valid = false;
        }
        if (target == "rightx" || target == "righty") {
            const bool horizontal = target == "rightx";
            if (split || raw != (horizontal ? x : y)) valid = false;
            if (horizontal) ++found_x;
            else ++found_y;
        } else if (target.ends_with("rightx") || target.ends_with("righty") || raw == x || raw == y) {
            valid = false;
        }
    }
    SDL_free(mapping);
    return valid && found_x == 1 && found_y == 1;
}

bool right_axis(Binding binding) {
    return (binding.device == Device::AxisPositive || binding.device == Device::AxisNegative) &&
        (binding.code == SDL_CONTROLLER_AXIS_RIGHTX || binding.code == SDL_CONTROLLER_AXIS_RIGHTY);
}
bool c_direction(Action action) {
    return action >= Action::CUp && action <= Action::CRight;
}
const char* camera_profile_problem() {
    if (right_axis(modifier_binding)) return "The right stick is this profile's modifier.";
    for (size_t row = 0; row < live_action_rows; ++row) {
        if (!c_direction(Action(row)) &&
            std::any_of(bindings[row].begin(), bindings[row].end(), right_axis))
            return "The right stick is bound to a non-camera action.";
    }
    return "";
}
bool digital_axis_down(int magnitude, bool was_latched) {
    const int press = trigger_press_percent * 32767 / 100;
    const int release = trigger_release_percent * 32767 / 100;
    if (host().baseline) {
        return magnitude > baseline_digital_axis_threshold;
    }
    if (was_latched) {
        return magnitude > release;
    }
    return magnitude >= press;
}
// Resolve the two actions on the selected profile each time. A single
// physical input bound to both actions cannot count as a chord.
template<class Held>
bool menu_shortcut_down(const BindingTable& table, Held held) {
    for (const auto l : table[static_cast<size_t>(Action::L)]) {
        if (l.device == Device::Keyboard || l.code < 0 || !held(l)) continue;
        for (const auto start : table[static_cast<size_t>(Action::Start)]) {
            if (start.device != Device::Keyboard && start.code >= 0 &&
                !same_binding(l, start) && held(start)) return true;
        }
    }
    return false;
}
bool physical_binding_down(Binding binding, SDL_GameController* controller, bool& latched) {
    if (!controller || binding.code < 0) return false;
    if (binding.device == Device::Button && binding.code < SDL_CONTROLLER_BUTTON_MAX)
        return SDL_GameControllerGetButton(controller, SDL_GameControllerButton(binding.code)) != 0;
    if ((binding.device == Device::AxisPositive || binding.device == Device::AxisNegative) &&
        binding.code < SDL_CONTROLLER_AXIS_MAX) {
        const int value = SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis(binding.code));
        const int magnitude = binding.device == Device::AxisPositive ? value : -value;
        latched = digital_axis_down(magnitude, latched);
        return latched;
    }
    return false;
}
bool down(const BindingTable& table, Action action, const Uint8* keys, SDL_GameController* controller,
    BindingLayer layer = BindingLayer::Base, const std::vector<Binding>* suppressed = nullptr,
    bool analog_camera_enabled = false) {
    const auto& row = table[static_cast<size_t>(action)];
    for (unsigned slot = 0; slot < row.size(); ++slot) {
        const Binding binding = row[slot];
        if (binding.code < 0) continue;
        if (suppressed && std::any_of(suppressed->begin(), suppressed->end(),
                [&](Binding blocked) { return same_binding(binding, blocked); })) continue;
        if (analog_camera_enabled &&
            (action == Action::CUp || action == Action::CDown || action == Action::CLeft || action == Action::CRight) &&
            (binding.device == Device::AxisPositive || binding.device == Device::AxisNegative) &&
            (binding.code == SDL_CONTROLLER_AXIS_RIGHTX || binding.code == SDL_CONTROLLER_AXIS_RIGHTY)) continue;
        switch (binding.device) {
        case Device::Keyboard:
            if (keys && binding.code < SDL_NUM_SCANCODES && keys[binding.code]) return true;
            break;
        case Device::Button:
            if (controller && binding.code < SDL_CONTROLLER_BUTTON_MAX &&
                SDL_GameControllerGetButton(controller, SDL_GameControllerButton(binding.code))) return true;
            break;
        case Device::AxisPositive:
        case Device::AxisNegative:
            if (controller && binding.code < SDL_CONTROLLER_AXIS_MAX) {
                const auto value = SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis(binding.code));
                bool& latched = axis_latches[static_cast<size_t>(action)][static_cast<size_t>(layer)][slot];
                const int magnitude = binding.device == Device::AxisPositive ? value : -value;
                latched = digital_axis_down(magnitude, latched);
                if (latched) return true;
            }
            break;
        }
    }
    return false;
}
// Baseline precedence for a shared input: gameplay keeps it and fast-forward
// is withheld, as the F4 marker is. Bindings themselves are never changed.
bool fast_forward_shares_gameplay_binding(const BindingTable& table) {
    const auto& fast = table[static_cast<size_t>(Action::FastForward)];
    for (size_t action = 0; action <= static_cast<size_t>(Action::Menu); ++action)
        for (const Binding binding : table[action])
            if (binding.code >= 0 && std::any_of(fast.begin(), fast.end(),
                    [&](Binding held) { return same_binding(held, binding); })) return true;
    return false;
}
float axis(SDL_GameController* controller, SDL_GameControllerAxis which, float deadzone) {
    if (!controller) return 0;
    const int raw = SDL_GameControllerGetAxis(controller, which);
    if (host().baseline) return baseline_axis(raw);
    const float value = std::clamp(float(raw) / 32767.0f, -1.0f, 1.0f);
    return std::abs(value) < deadzone ? 0.0f : value;
}
float direction(const BindingTable& table, Action action, const Uint8* keys,
    SDL_GameController* controller, float deadzone, const std::vector<Binding>* suppressed = nullptr) {
    float amount = 0;
    for (const auto binding : table[static_cast<size_t>(action)]) {
        if (binding.code < 0 || (suppressed && std::any_of(suppressed->begin(), suppressed->end(),
                [&](Binding blocked) { return same_binding(binding, blocked); }))) continue;
        if (binding.device == Device::Keyboard && keys && binding.code < SDL_NUM_SCANCODES && keys[binding.code])
            amount = 1;
        else if (binding.device == Device::Button && controller && binding.code < SDL_CONTROLLER_BUTTON_MAX &&
            SDL_GameControllerGetButton(controller, SDL_GameControllerButton(binding.code))) amount = 1;
        else if (controller && (binding.device == Device::AxisPositive || binding.device == Device::AxisNegative) &&
            binding.code < SDL_CONTROLLER_AXIS_MAX) {
            const float value = axis(controller, SDL_GameControllerAxis(binding.code), deadzone);
            if (binding.device == Device::AxisPositive) amount = std::max(amount, value);
            else amount = std::max(amount, -value);
        }
    }
    return amount;
}
bool movement_held(const BindingTable& table, const Uint8* keys, SDL_GameController* controller,
    float deadzone, const std::vector<Binding>* suppressed = nullptr) {
    return direction(table, Action::MoveRight, keys, controller, deadzone, suppressed) > 0 ||
        direction(table, Action::MoveLeft, keys, controller, deadzone, suppressed) > 0 ||
        direction(table, Action::MoveUp, keys, controller, deadzone, suppressed) > 0 ||
        direction(table, Action::MoveDown, keys, controller, deadzone, suppressed) > 0;
}
void import_legacy(const std::filesystem::path& root, const std::string& preferred, BindingTable& table) {
    std::ifstream source(root / "controls.json");
    if (!source) return;
    try {
        nlohmann::json doc; source >> doc;
        constexpr std::array<const char*, count> legacy_names{{
            "A","B","Z","START","L","R","C_UP","C_DOWN","C_LEFT","C_RIGHT",
            "DPAD_UP","DPAD_DOWN","DPAD_LEFT","DPAD_RIGHT",
            "Y_AXIS_POS","Y_AXIS_NEG","X_AXIS_NEG","X_AXIS_POS",
            "TOGGLE_MENU","SAVE_PROGRESS","TOGGLE_DIAGNOSTICS","MARK_ISSUE","FAST_FORWARD","SKIP_CUTSCENE",
            "RESET_FREE_CAMERA","FREE_CAMERA_LEFT","FREE_CAMERA_RIGHT","FREE_CAMERA_UP",
            "FREE_CAMERA_DOWN","FREE_CAMERA_FORWARD","FREE_CAMERA_BACK"}};
        auto apply_profile = [&](const nlohmann::json& mappings, bool keyboard, BindingTable& target) {
            if (!mappings.is_object()) return;
            for (size_t a = 0; a < count; ++a) {
                auto it = mappings.find(legacy_names[a]);
                if (it == mappings.end() || !it->is_array()) continue;
                for (unsigned d = keyboard ? 0 : 1; d < (keyboard ? 1U : 4U); ++d)
                    for (unsigned s = 0; s < 2; ++s) put(target, Action(a), Device(d), -1, s);
                for (unsigned s = 0; s < std::min<size_t>(2, it->size()); ++s) {
                    const auto& field = (*it)[s];
                    if (!field.is_object()) continue;
                    int type = 0, id = -1;
                    if (!field.contains("input_type") || !field.contains("input_id") ||
                        !stored_int(field["input_type"], 1, 4, type) ||
                        !stored_int(field["input_id"], -int(SDL_CONTROLLER_AXIS_MAX), int(SDL_NUM_SCANCODES) - 1, id))
                        continue;
                    if (keyboard && type == 1 && id >= 0) put(target, Action(a), Device::Keyboard, id, s);
                    else if (!keyboard && type == 3 && id >= 0 && id < SDL_CONTROLLER_BUTTON_MAX)
                        put(target, Action(a), Device::Button, id, s);
                    else if (!keyboard && type == 4 && id != 0 && id <= SDL_CONTROLLER_AXIS_MAX) put(target, Action(a),
                        id > 0 ? Device::AxisPositive : Device::AxisNegative, std::abs(id) - 1, s);
                }
            }
        };
        if (doc.contains("profiles") && doc["profiles"].is_array()) {
            for (const auto& profile : doc["profiles"]) {
                const auto key = profile.value("key", std::string{});
                if (key == "keyboard_sp") apply_profile(profile.value("mappings", nlohmann::json::object()), true, table);
                if (key == "controller_sp") apply_profile(profile.value("mappings", nlohmann::json::object()), false, table);
                if (key != "keyboard_sp" && !key.empty()) {
                    BindingTable migrated = defaults();
                    apply_profile(profile.value("mappings", nlohmann::json::object()), false, migrated);
                    legacy_profile_tables.emplace(key, std::move(migrated));
                }
            }
            // A device assigned its own profile in the old menu overrides the
            // shared single-player controller map for the saved preferred GUID.
            if (doc.contains("controllers") && doc["controllers"].is_array()) {
                std::string assigned_profile;
                for (const auto& controller : doc["controllers"]) {
                    if (!controller.is_object() || !controller.contains("guid") ||
                        !controller["guid"].is_object()) continue;
                    const auto& guid = controller["guid"];
                    // SDL supplies Uint16 identity parts; omitted fields retain their zero defaults.
                    int vendor = 0, product = 0, version = 0, crc16 = 0;
                    const auto identity_part = [&](const char* name, int& out) {
                        const auto field = guid.find(name);
                        return field == guid.end() || stored_int(*field, 0, 0xFFFF, out);
                    };
                    if (!identity_part("vendor", vendor) || !identity_part("product", product) ||
                        !identity_part("version", version) || !identity_part("crc16", crc16)) continue;
                    const std::string identity = "SERIAL_" + guid.value("serial", std::string{}) +
                        "_VID_" + std::to_string(vendor) +
                        "_PID_" + std::to_string(product) +
                        "_VERSION_" + std::to_string(version) +
                        "_CRC16_" + std::to_string(crc16);
                    const auto profile_key = controller.value("profile", std::string{});
                    if (!profile_key.empty()) legacy_assignments.emplace(identity, profile_key);
                    if (identity == preferred) assigned_profile = profile_key;
                }
                if (!preferred.empty() && !assigned_profile.empty())
                    for (const auto& profile : doc["profiles"])
                        if (profile.is_object() && profile.value("key", std::string{}) == assigned_profile)
                            apply_profile(profile.value("mappings", nlohmann::json::object()), false, table);
            }
        } else {
            if (doc.contains("keyboard")) apply_profile(doc["keyboard"], true, table);
            if (doc.contains("controller")) apply_profile(doc["controller"], false, table);
        }
    } catch (const std::exception&) {
        // The old file is untouched; a later error can leave earlier mappings applied.
    }
}
void dispatch(Action action) {
    const auto* product = host().product;
    if (product && product->dispatch) product->dispatch(action);
}
void set_fast_forward_rate(std::uint32_t rate) noexcept {
    const auto* product = host().product;
    if (product && product->set_fast_forward_rate) product->set_fast_forward_rate(rate);
}
void set_fast_forward_held(bool held) noexcept {
    const auto* product = host().product;
    if (product && product->set_fast_forward_held) product->set_fast_forward_held(held);
}

#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
void apply_persistent_input_reset() noexcept {
    // This is the SDL/UI thread. Cross-thread restore only publishes the
    // request and zeroes atomic gameplay output; it never touches SDL state.
    if (!persistent_input_reset_pending.exchange(false, std::memory_order_acq_rel))
        return;
    persistent_input_quarantine = true;
    {
        std::lock_guard lock(capture_mutex);
        scanning.store(false, std::memory_order_release);
        capture_releasing = capture_armed = false;
        release_neutral_since = {};
        suppress_input.store(false, std::memory_order_release);
    }
    transient_buttons.take();
    published_buttons.store(0, std::memory_order_release);
    published_x.store(0, std::memory_order_release);
    published_y.store(0, std::memory_order_release);
    published_rx.store(0, std::memory_order_release);
    published_ry.store(0, std::memory_order_release);
    published_enabled.store(false, std::memory_order_release);
    published_menu_pad = {};
    controller_menu_edge = false;
    held_menu_buttons = 0;
    held_menu_stick = false;
    last_menu_binding = false;
    last_focused = false;
    focus_transition_pending = true;
    was_menu_open = true;
    suppressed_buttons = suppressed_keyboard_buttons = 0;
    suppress_move = suppress_camera = suppress_keyboard_move = false;
    suppress_fast_forward = true;
    last_utility_binding.fill(false);
    last_fast_forward = false;
    set_fast_forward_held(false);
}
#endif
}

namespace tooie::input {
const char* action_name(Action action) noexcept {
    const auto i = static_cast<size_t>(action);
    return i < labels.size() ? labels[i] : "Unknown";
}
Binding get_binding(Action action, Device device, unsigned slot) {
    return get_binding(action, device, BindingLayer::Base, slot);
}
void set_binding(Action action, Binding binding, unsigned slot) {
    set_binding(action, binding, BindingLayer::Base, slot);
}
Binding get_binding(Action action, Device device, BindingLayer layer, unsigned slot) {
    if (action >= Action::Count || slot > 1) return {device, -1};
    std::lock_guard lock(binding_mutex);
    const auto& table = layer == BindingLayer::Modified ? modified_bindings : bindings;
    return table[static_cast<size_t>(action)][index(device, slot)];
}
void set_binding(Action action, Binding binding, BindingLayer layer, unsigned slot) {
    if (action >= Action::Count || slot > 1 || binding.device == Device::Keyboard && layer == BindingLayer::Modified) return;
    {
        std::lock_guard lock(binding_mutex);
        auto& table = layer == BindingLayer::Modified ? modified_bindings : bindings;
        axis_latches[static_cast<size_t>(action)][static_cast<size_t>(layer)][index(binding.device, slot)] = false;
        table[static_cast<size_t>(action)][index(binding.device, slot)] = binding;
        reset_input_latches();
        if (binding.device != Device::Keyboard && !active_profile_key.empty()) {
            auto& record = record_for(active_profile_key);
            auto& saved = record.profiles.at(record.active);
            auto& extra = record.extras.at(record.active);
            (layer == BindingLayer::Modified ? extra.modified : saved)[static_cast<size_t>(action)][index(binding.device, slot)] = binding;
            if (layer == BindingLayer::Modified) {
                own_fields(extra, {"modified"});
                own_legacy_modified(extra);
            }
            save_profiles();
        }
    }
    if (binding.device == Device::Keyboard && layer == BindingLayer::Base)
        tooie::frontend::settings::set_int(setting_key(action, binding.device, slot), binding.code);
}
void reset_keyboard_bindings() {
    const auto next = defaults();
    {
        std::lock_guard lock(binding_mutex);
        for (size_t a = 0; a < count; ++a)
            for (unsigned slot = 0; slot < 2; ++slot)
                bindings[a][index(Device::Keyboard, slot)] = next[a][index(Device::Keyboard, slot)];
    }
    for (size_t a = 0; a < count; ++a)
        for (unsigned s = 0; s < 2; ++s)
            tooie::frontend::settings::set_int(setting_key(Action(a), Device::Keyboard, s),
                next[a][index(Device::Keyboard, s)].code);
}
std::string binding_label(Binding binding) {
    if (binding.code < 0) return "Unbound";
    if (binding.device == Device::Keyboard) {
        // UI may ask from the render thread, so do not call SDL name helpers here.
        switch (binding.code) {
        case SDL_SCANCODE_ESCAPE: return "Escape";
        case SDL_SCANCODE_RETURN: return "Enter";
        case SDL_SCANCODE_SPACE: return "Space";
        case SDL_SCANCODE_LSHIFT: return "Left Shift";
        case SDL_SCANCODE_RSHIFT: return "Right Shift";
        case SDL_SCANCODE_UP: return "Up Arrow";
        case SDL_SCANCODE_DOWN: return "Down Arrow";
        case SDL_SCANCODE_LEFT: return "Left Arrow";
        case SDL_SCANCODE_RIGHT: return "Right Arrow";
        case SDL_SCANCODE_F3: return "F3";
        case SDL_SCANCODE_F4: return "F4";
        case SDL_SCANCODE_F5: return "F5";
        case SDL_SCANCODE_F6: return "F6";
        case SDL_SCANCODE_F7: return "F7";
        default: break;
        }
        if (binding.code >= SDL_SCANCODE_A && binding.code <= SDL_SCANCODE_Z)
            return std::string(1, char('A' + binding.code - SDL_SCANCODE_A));
        return "Key " + std::to_string(binding.code);
    }
    if (binding.device == Device::Button) {
        constexpr std::array<const char*, 21> labels{{
            "A", "B", "X", "Y", "Back", "Guide", "Start", "Left Stick", "Right Stick",
            "Left Shoulder", "Right Shoulder", "D-pad Up", "D-pad Down", "D-pad Left",
            "D-pad Right", "Misc", "Paddle 1", "Paddle 2", "Paddle 3", "Paddle 4", "Touchpad"}};
        return binding.code < int(labels.size()) ? labels[binding.code] : "Button " + std::to_string(binding.code);
    }
    constexpr std::array<const char*, 6> axes{{"Left X", "Left Y", "Right X", "Right Y", "Left Trigger", "Right Trigger"}};
    return (binding.code < int(axes.size()) ? std::string(axes[binding.code]) : "Axis " + std::to_string(binding.code)) +
        (binding.device == Device::AxisPositive ? " +" : " -");
}
const char* controller_type_name(ControllerType type) noexcept {
    switch (type) {
    case ControllerType::N64: return "N64";
    case ControllerType::DualSense: return "DualSense";
    case ControllerType::Xbox: return "Xbox";
    case ControllerType::NintendoPro: return "Nintendo Pro Controller";
    case ControllerType::Steam: return "Steam Controller";
    case ControllerType::DualShock: return "DualShock";
    case ControllerType::GameCube: return "GameCube Controller";
    case ControllerType::SteamDeck: return "Steam Deck Controller";
    default: return "Other";
    }
}
std::string binding_label_for_type(Binding binding, ControllerType type) {
    if (binding.code < 0 || binding.device == Device::Keyboard) return binding_label(binding);
    const bool raw = type == ControllerType::N64 || type == ControllerType::Other;
    if (binding.device != Device::Button) {
        const auto sign = binding.device == Device::AxisPositive ? " +" : " -";
        if (raw) return "SDL Axis " + std::to_string(binding.code) + sign;
        if (binding.code == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
            switch (type) {
            case ControllerType::DualSense: case ControllerType::DualShock: return std::string("L2") + sign;
            case ControllerType::NintendoPro: return std::string("ZL") + sign;
            default: return std::string("LT") + sign;
            }
        }
        if (binding.code == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
            switch (type) {
            case ControllerType::DualSense: case ControllerType::DualShock: return std::string("R2") + sign;
            case ControllerType::NintendoPro: return std::string("ZR") + sign;
            default: return std::string("RT") + sign;
            }
        }
        return binding_label(binding);
    }
    if (raw) return "SDL Button " + std::to_string(binding.code);
    constexpr std::array<const char*, 4> dualsense{{"Cross", "Circle", "Square", "Triangle"}};
    constexpr std::array<const char*, 4> xbox{{"A", "B", "X", "Y"}};
    constexpr std::array<const char*, 4> nintendo{{"B (south)", "A (east)", "Y (west)", "X (north)"}};
    constexpr std::array<const char*, 4> steam{{"A (south)", "B (east)", "X (west)", "Y (north)"}};
    if (binding.code <= SDL_CONTROLLER_BUTTON_Y) {
        const auto i = size_t(binding.code);
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return dualsense[i];
        case ControllerType::GameCube: return std::array<const char*,4>{{"A", "B", "X", "Y"}}[i];
        case ControllerType::SteamDeck: return xbox[i];
        case ControllerType::Xbox: return xbox[i];
        case ControllerType::NintendoPro:
            return nintendo_button_labels.load(std::memory_order_relaxed) ? xbox[i] : nintendo[i];
        case ControllerType::Steam: return steam[i];
        default: break;
        }
    }
    switch (binding.code) {
    case SDL_CONTROLLER_BUTTON_BACK:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "Create / Share";
        case ControllerType::Xbox: return "View";
        case ControllerType::NintendoPro: return "Minus";
        case ControllerType::Steam: return "Back";
        default: break;
        }
        break;
    case SDL_CONTROLLER_BUTTON_GUIDE:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "PS";
        case ControllerType::Xbox: return "Xbox";
        case ControllerType::NintendoPro: return "Home";
        case ControllerType::Steam: return "Steam";
        default: break;
        }
        break;
    case SDL_CONTROLLER_BUTTON_START:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "Options";
        case ControllerType::Xbox: return "Menu";
        case ControllerType::NintendoPro: return "Plus";
        case ControllerType::Steam: return "Start";
        default: break;
        }
        break;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "L3";
        case ControllerType::Xbox: case ControllerType::SteamDeck: return "LS";
        default: return "Left Stick Click";
        }
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "R3";
        case ControllerType::Xbox: case ControllerType::SteamDeck: return "RS";
        default: return "Right Stick Click";
        }
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "L1";
        case ControllerType::Xbox: return "LB";
        case ControllerType::NintendoPro: return "L";
        case ControllerType::Steam: return "Left Bumper";
        default: break;
        }
        break;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        switch (type) {
        case ControllerType::DualSense: case ControllerType::DualShock: return "R1";
        case ControllerType::Xbox: return "RB";
        case ControllerType::NintendoPro: return "R";
        case ControllerType::Steam: return "Right Bumper";
        default: break;
        }
        break;
    default: break;
    }
    return binding_label(binding);
}
void begin_capture(Action action, Device device, unsigned slot) {
    begin_capture(action, device, slot, BindingLayer::Base);
}
void begin_capture(Action action, Device device, unsigned slot, BindingLayer layer) {
    // Retired free-camera compatibility rows keep stored bindings but accept no new capture.
    if (action >= Action::Count || static_cast<size_t>(action) >= live_action_rows || slot > 1 ||
        (layer == BindingLayer::Modified && device == Device::Keyboard)) return;
    const auto instance = chosen.load(std::memory_order_acquire);
    if (device != Device::Keyboard && instance < 0) return;
    std::lock_guard lock(capture_mutex);
    if (scanning.load(std::memory_order_acquire)) return;
    ++capture_id;
    capture_profile = device == Device::Keyboard ? "" : active_controller_profile();
    scanned_action = action; scanned_device = device; scanned_slot = slot; scanned_layer = layer;
    capture_instance = instance;
    capture_armed = false;
    capture_releasing = false;
    capture_deadline = std::chrono::steady_clock::now() + capture_timeout;
    release_neutral_since = {};
    suppress_input.store(true, std::memory_order_release);
    scanning.store(true, std::memory_order_release);
}
static bool capture_target_current() {
    return scanned_device == Device::Keyboard ||
        (capture_instance.load() == selected_controller_instance() &&
            capture_profile == active_controller_profile());
}
static void save_capture(Binding binding) {
    // One controller slot combines button and both axis directions.
    if (scanned_device != Device::Keyboard) {
        for (const auto device : {Device::Button, Device::AxisPositive, Device::AxisNegative})
            set_binding(scanned_action, {device, -1}, scanned_layer, scanned_slot);
    }
    set_binding(scanned_action, binding, scanned_layer, scanned_slot);
}
void cancel_capture() noexcept {
    std::lock_guard lock(capture_mutex);
    scanning.store(false, std::memory_order_release);
    suppress_input.store(true, std::memory_order_release);
    capture_releasing = true;
    release_neutral_since = {};
}
void abandon_baseline_capture() noexcept {
    if (!host().baseline) return;
    std::lock_guard lock(capture_mutex);
    scanning.store(false, std::memory_order_release);
    capture_releasing = capture_armed = false;
    release_neutral_since = {};
    suppress_input.store(false, std::memory_order_release);
}
bool capture_active() noexcept { return scanning.load(std::memory_order_acquire); }
CaptureStatus capture_status() noexcept {
    std::lock_guard lock(capture_mutex);
    const auto remaining = std::chrono::duration_cast<std::chrono::seconds>(
        capture_deadline - std::chrono::steady_clock::now()).count();
    return {scanning.load(std::memory_order_acquire), !capture_armed,
        scanning.load(std::memory_order_acquire) ? int(std::max<std::int64_t>(0, remaining + 1)) : 0,
        scanned_action, scanned_device, scanned_slot, capture_id};
}
bool input_suppressed() noexcept { return suppress_input.load(std::memory_order_acquire); }
std::vector<ControllerInfo> controllers() {
    std::vector<ControllerInfo> out;
    std::lock_guard lock(controller_mutex);
    for (const auto& e : opened) out.push_back(e.info);
    return out;
}
SDL_JoystickID selected_controller_instance() noexcept { return chosen.load(std::memory_order_acquire); }
bool select_controller(SDL_JoystickID instance) {
    if (instance < 0) { set_preferred_guid(""); return true; }
    std::lock_guard lock(controller_mutex);
    const auto it = std::find_if(opened.begin(), opened.end(), [instance](const auto& item) {
        return item.info.instance == instance;
    });
    if (it == opened.end()) return false;
    manual_instance = instance;
    manual_required = false;
    wanted_auto = false;
    wanted_device_id = it->info.stable_id;
    wanted_guid = it->info.guid;
    choose_controller();
    // The live instance is only a routing hint. An indistinguishable pair needs
    // another explicit selection after restart rather than a guessed restore.
    tooie::frontend::settings::set_string("tooie_preferred_controller_id", it->info.ambiguous ? "" : wanted_device_id);
    tooie::frontend::settings::set_string("tooie_preferred_controller_guid", it->info.ambiguous ? "" : wanted_guid);
    tooie::frontend::settings::set_bool("tooie_controller_auto", false);
    return true;
}
std::string selected_device_id() {
    std::lock_guard lock(binding_mutex);
    return active_device_id;
}
std::string preferred_device_id() {
    std::lock_guard lock(controller_mutex);
    return wanted_device_id;
}
bool controller_auto_selection() noexcept {
    std::lock_guard lock(controller_mutex);
    return wanted_auto;
}
std::string selected_friendly_name() {
    std::lock_guard lock(controller_mutex);
    const auto selected = chosen.load(std::memory_order_acquire);
    const auto it = std::find_if(opened.begin(), opened.end(), [selected](const auto& entry) {
        return entry.info.instance == selected;
    });
    return it == opened.end() ? "" : it->info.friendly_name;
}
void set_selected_friendly_name(std::string name) {
    if (name.size() > 64) name.resize(64);
    std::string id;
    {
        std::lock_guard lock(binding_mutex);
        if (active_device_id.empty()) return;
        id = active_profile_key;
        auto& record = record_for(id);
        record.friendly_name = name;
        own_device_field(record, "friendly_name");
        save_profiles();
    }
    std::lock_guard controller_lock(controller_mutex);
    for (auto& entry : opened)
        if ((id.find("|live-instance:") == std::string::npos && entry.info.stable_id == id) ||
            id == entry.info.stable_id + "|live-instance:" + std::to_string(entry.info.instance))
            entry.info.friendly_name = name.empty() ? entry.info.name : name;
}
ControllerType selected_controller_layout() {
    std::lock_guard lock(binding_mutex);
    return active_profile_key.empty() ? ControllerType::Other : active_layout(record_for(active_profile_key));
}
ControllerType selected_controller_type() {
    std::lock_guard lock(binding_mutex);
    if (active_profile_key.empty()) return ControllerType::Other;
    const auto& record = record_for(active_profile_key);
    const auto& extra = record.extras.at(record.active);
    return extra.labels.value_or(extra.layout.value_or(record.type));
}
void set_selected_controller_type(ControllerType type) {
    if (type > ControllerType::SteamDeck) return;
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return;
    auto& record = record_for(active_profile_key);
    auto& extra = record.extras.at(record.active);
    if (extra.layout) {
        extra.labels = type;
        own_fields(extra, {"labels"});
    } else {
        record.type = type;
        own_device_field(record, "type");
    }
    save_profiles();
}
std::vector<std::string> controller_profiles() {
    std::lock_guard lock(binding_mutex);
    std::vector<std::string> out;
    if (!active_profile_key.empty()) for (const auto& [name, table] : record_for(active_profile_key).profiles)
        out.push_back(name);
    return out;
}
size_t controller_profile_count() {
    std::lock_guard lock(binding_mutex);
    if (active_profile_key.empty()) return 0;
    const auto& record = record_for(active_profile_key);
    return record.profiles.size() + record.unreadable_profiles.size();
}
std::string active_controller_profile() {
    std::lock_guard lock(binding_mutex);
    return active_profile_key.empty() ? "" : record_for(active_profile_key).active;
}
bool saved_profiles_unreadable() {
    std::lock_guard lock(binding_mutex);
    return profile_store_unreadable || extras_store_unreadable ||
        (!active_profile_key.empty() && unreadable_devices.contains(active_profile_key));
}
bool create_controller_profile(std::string name) {
    if (name.empty() || name.size() > 48) return false;
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return false;
    auto& record = record_for(active_profile_key);
    if (record.profiles.size() + record.unreadable_profiles.size() >= 16 || profile_name_taken(record, name)) return false;
    record.profiles.emplace(name, bindings);
    auto& copy = record.extras[name] = record.extras.at(record.active);
    copy.retained = nlohmann::json::object(); // The copy holds only settings in effect.
    copy.legacy_base = nullptr;
    record.active = name;
    own_device_field(record, "active");
    save_profiles();
    return true;
}
bool create_profile_from_layout(ControllerType layout) {
    if (layout > ControllerType::SteamDeck || layout == ControllerType::GameCube) return false;
    std::lock_guard lock(binding_mutex);
    if (active_profile_key.empty()) return false;
    auto& record = record_for(active_profile_key);
    if (record.profiles.size() + record.unreadable_profiles.size() >= 16) return false;
    const std::string base = layout == ControllerType::Other ? "Generic" : controller_type_name(layout);
    std::string name = base;
    for (int n = 2; profile_name_taken(record, name); ++n) name = base + " " + std::to_string(n);

    const auto table = defaults(layout == ControllerType::N64);
    record.profiles.emplace(name, table);
    auto& extra = record.extras[name];
    extra.layout = layout;
    record.active = name;
    own_device_field(record, "active");
    reset_input_latches();
    copy_controller_bindings(bindings, table);
    apply_profile_extras(extra);
    save_profiles();
    return true;
}

bool select_controller_profile(std::string name) {
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return false;
    auto& record = record_for(active_profile_key);
    const auto it = record.profiles.find(name);
    if (it == record.profiles.end()) return false;
    record.active = name;
    own_device_field(record, "active");
    reset_input_latches();
    copy_controller_bindings(bindings, it->second);
    auto& extra = record.extras[name];
    apply_profile_extras(extra);
    save_profiles();
    return true;
}
bool rename_controller_profile(std::string name) {
    if (name.empty() || name.size() > 48) return false;
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return false;
    auto& record = record_for(active_profile_key);
    if (profile_name_taken(record, name)) return false;
    auto node = record.profiles.extract(record.active);
    node.key() = name;
    record.profiles.insert(std::move(node));
    auto extra_node = record.extras.extract(record.active);
    extra_node.key() = name;
    record.extras.insert(std::move(extra_node));
    record.active = name;
    own_device_field(record, "active");
    save_profiles();
    return true;
}
void reset_active_controller_profile() {
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return;
    auto& record = record_for(active_profile_key);
    record.profiles.at(record.active) = defaults(active_layout(record) == ControllerType::N64);
    auto& extra = record.extras.at(record.active);
    // The reset owns every modelled field; unknown stored members and the legacy object stay.
    auto retained = std::move(extra.retained);
    auto legacy = std::move(extra.legacy_base);
    const auto layout = extra.layout;
    const auto labels = extra.labels;
    extra = DeviceRecord::ProfileExtras{};
    extra.layout = layout;
    extra.labels = labels;
    extra.retained = std::move(retained);
    extra.legacy_base = std::move(legacy);
    own_fields(extra, {"menu_shortcut", "modified", "modifier", "solo", "trigger_press", "trigger_release"});
    own_legacy_modified(extra);
    copy_controller_bindings(bindings, record.profiles.at(record.active));
    apply_profile_extras(extra);
    save_profiles();
}
bool delete_controller_profile(std::string name) {
    std::lock_guard lock(binding_mutex);
    if (active_device_id.empty()) return false;
    auto& record = record_for(active_profile_key);
    if (!record.profiles.contains(name) || record.profiles.size() <= 1) return false;
    if (record.active == name) {
        auto fallback = record.profiles.find("Default");
        if (fallback == record.profiles.end() || fallback->first == name) {
            fallback = std::find_if(record.profiles.begin(), record.profiles.end(),
                [&](const auto& entry) { return entry.first != name; });
        }
        if (fallback == record.profiles.end()) return false;
        record.active = fallback->first;
        own_device_field(record, "active");
        reset_input_latches();
        copy_controller_bindings(bindings, fallback->second);
        const auto& extra = record.extras.at(record.active);
        apply_profile_extras(extra);
    }
    record.profiles.erase(name);
    record.extras.erase(name);
    save_profiles();
    return true;
}
bool menu_shortcut_enabled() {
    std::lock_guard lock(binding_mutex);
    return active_menu_shortcut();
}
void set_menu_shortcut(bool enabled) {
    std::lock_guard lock(binding_mutex);
    if (active_profile_key.empty()) return;
    auto& record = record_for(active_profile_key);
    auto& extra = record.extras.at(record.active);
    extra.menu_shortcut = enabled;
    own_fields(extra, {"menu_shortcut"});
    reset_input_latches();
    save_profiles();
}
Binding get_modifier_binding() { std::lock_guard lock(binding_mutex); return modifier_binding; }
void set_modifier_binding(Binding binding) {
    if (binding.device == Device::Keyboard || binding.code < -1 || binding.code > 255) return;
    std::lock_guard lock(binding_mutex);
    camera_needs_neutral = true;
    menu_bindings_changed();
    modifier_binding = binding;
    modifier_axis_latch = false; chord_suppressed_base.clear(); chord_axis_latches.clear();
    if (!active_profile_key.empty()) {
        auto& record = record_for(active_profile_key);
        auto& extra = record.extras.at(record.active);
        extra.modifier = binding;
        own_fields(extra, {"modifier"});
    }
    save_profiles();
}
ModifierSoloBehavior get_modifier_solo_behavior() {
    std::lock_guard lock(binding_mutex); return modifier_solo;
}
void set_modifier_solo_behavior(ModifierSoloBehavior behavior) {
    if (behavior > ModifierSoloBehavior::ModifierOnly) return;
    std::lock_guard lock(binding_mutex); modifier_solo = behavior;
    menu_bindings_changed();
    if (!active_profile_key.empty()) {
        auto& record = record_for(active_profile_key);
        auto& extra = record.extras.at(record.active);
        extra.solo = behavior;
        own_fields(extra, {"solo"});
    }
    save_profiles();
}
bool set_trigger_thresholds(int press_percent, int release_percent) {
    if (press_percent < 1 || press_percent > 100 || release_percent < 0 || release_percent >= press_percent) return false;
    std::lock_guard lock(binding_mutex);
    reset_input_latches();
    trigger_press_percent = press_percent; trigger_release_percent = release_percent;
    if (!active_profile_key.empty()) {
        auto& record = record_for(active_profile_key);
        auto& extra = record.extras.at(record.active);
        extra.trigger_press = press_percent; extra.trigger_release = release_percent;
        own_fields(extra, {"trigger_press", "trigger_release"});
    }
    save_profiles(); return true;
}
std::pair<int, int> get_trigger_thresholds() {
    std::lock_guard lock(binding_mutex); return {trigger_press_percent, trigger_release_percent};
}
std::string preferred_guid() {
    std::lock_guard lock(controller_mutex);
    return wanted_guid;
}
void set_preferred_guid(std::string guid) {
    {
        std::lock_guard lock(controller_mutex);
        wanted_guid = guid;
        wanted_device_id.clear();
        manual_instance = -1;
        manual_required = false;
        wanted_auto = guid.empty();
        choose_controller();
    }
    tooie::frontend::settings::set_string("tooie_preferred_controller_guid", guid);
    tooie::frontend::settings::set_string("tooie_preferred_controller_id", "");
    tooie::frontend::settings::set_bool("tooie_controller_auto", guid.empty());
}
void initialize_settings(const std::filesystem::path& config_root, bool allow_background_controller) {
    baseline_background_controller = allow_background_controller;
    sync_background_joystick_events(background_input_enabled());
    nintendo_button_labels.store(
        SDL_GetHintBoolean(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, SDL_TRUE), std::memory_order_relaxed);
    auto next = defaults();
    const auto saved_guid = tooie::frontend::settings::get_string("tooie_preferred_controller_guid", "");
    legacy_preferred_guid=saved_guid;
    const bool profiles_present = !tooie::frontend::settings::get_string("tooie_input_profiles_v1", "").empty();
    legacy_profile_tables.clear();
    legacy_assignments.clear();
    import_legacy(config_root, saved_guid, next);
    auto classic = defaults(true);
    for (size_t a = 0; a < count; ++a)
        for (unsigned d = 0; d < 4; ++d)
            for (unsigned s = 0; s < 2; ++s) {
                if (d != unsigned(Device::Keyboard) && profiles_present) continue;
                auto& b = next[a][index(Device(d), s)];
                const auto key = setting_key(Action(a), Device(d), s);
                b.code = tooie::frontend::settings::get_int(key, b.code);
                // Preserve explicitly saved flat bindings even when the value
                // happens to match a different device's default.
                if (d != unsigned(Device::Keyboard) &&
                    tooie::frontend::settings::stored_kind(key) != tooie::frontend::settings::StoredKind::Missing)
                    classic[a][index(Device(d), s)] = b;
            }
    {
        std::lock_guard lock(binding_mutex);
        bindings = next;
        modified_bindings = {};
        modifier_binding = {Device::Button, -1}; modifier_solo = ModifierSoloBehavior::PassThrough;
        trigger_press_percent = 50; trigger_release_percent = 45;
        reset_input_latches();
        legacy_template = next;
        classic_template = classic;
        load_profiles();
    }
    {
        std::lock_guard lock(controller_mutex);
        wanted_guid = saved_guid;
        wanted_device_id = tooie::frontend::settings::get_string("tooie_preferred_controller_id", "");
        wanted_auto = tooie::frontend::settings::get_bool("tooie_controller_auto",
            wanted_device_id.empty() && wanted_guid.empty());
        manual_required = !wanted_auto && wanted_device_id.empty() && wanted_guid.empty();
        manual_instance = -1;
        for (int i = 0, n = SDL_NumJoysticks(); i < n; ++i) connect(i);
        choose_controller();
    }
    if (const auto* product = host().product; product && product->set_fast_forward_rate)
        set_fast_forward_rate(tooie::frontend::settings::get_int("tooie_fast_forward_rate", 2));
}
void shutdown() noexcept {
    mapped_activity.store(false, std::memory_order_release);
    baseline_x.store(0, std::memory_order_release); baseline_y.store(0, std::memory_order_release);
    std::lock_guard lock(controller_mutex);
    stop_rumble();
    for (auto& e : opened) SDL_GameControllerClose(e.handle);
    opened.clear(); chosen = -1;
    camera_sample_device = -1;
    camera_needs_neutral = true;
    published_enabled.store(false); published_physical.store(false); published_rumble.store(false);
    transient_buttons.take(); scanning.store(false); suppress_input.store(false);
    capture_profile.clear();
    capture_releasing = capture_armed = false;
    last_menu_binding = false; last_focused = false; focus_transition_pending = false;
    published_menu_pad = {};
    held_menu_buttons = 0;
    menu_taps.take();
    controller_menu_edge = held_menu_stick = false;
    frontend_window = nullptr;
    background_hint_initialized = false;
    baseline_background_controller = false;
    was_menu_open = true; suppressed_buttons = suppressed_keyboard_buttons = 0;
    suppress_move = suppress_camera = suppress_keyboard_move = false;
    suppress_fast_key = suppress_fast_forward = false;
    last_utility_binding.fill(false); last_fast_forward = false;
    set_fast_forward_held(false);
}
void handle_event(const SDL_Event& event, bool menu_navigation) {
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
    apply_persistent_input_reset();
    if (persistent_input_quarantine && event.type != SDL_CONTROLLERDEVICEADDED &&
        event.type != SDL_CONTROLLERDEVICEREMOVED && event.type != SDL_WINDOWEVENT)
        return;
#endif
    if (event.type == SDL_WINDOWEVENT &&
        (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
         event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)) {
        focus_transition_pending = true;
        // Loss discards old foreground edges. A selected-controller gameplay
        // edge received while unfocused must survive a subsequent gain in the
        // same poll batch; keyboard/capture/utility events never enter that path.
        if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
            !background_input_enabled())
            transient_buttons.take();
        return;
    }
    if (event.type == SDL_CONTROLLERDEVICEADDED) {
        std::lock_guard lock(controller_mutex);
        connect(event.cdevice.which);
        return;
    }
    if (event.type == SDL_CONTROLLERDEVICEREMAPPED) {
        std::lock_guard lock(controller_mutex);
        for (auto& pad : opened) {
            if (pad.info.instance != event.cdevice.which) continue;
            if (const char* name = SDL_GameControllerName(pad.handle)) pad.info.mapping_name = name;
            pad.camera_mapping.reset();
            if (pad.info.selected) camera_needs_neutral = true;
        }
        return;
    }
    if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
        if (event.cdevice.which == capture_instance.load(std::memory_order_acquire) && capture_active()) cancel_capture();
        std::lock_guard lock(controller_mutex);
        if (event.cdevice.which == chosen.load(std::memory_order_acquire)) {
            stop_rumble();
            const auto removed = std::find_if(opened.begin(), opened.end(), [&](const auto& entry) {
                return entry.info.instance == event.cdevice.which;
            });
            manual_required = removed != opened.end() && removed->info.ambiguous;
            manual_instance = -1;
        }
        std::erase_if(opened, [&](auto& e) {
            if (e.info.instance != event.cdevice.which) return false;
            SDL_GameControllerClose(e.handle);
            return true;
        });
        choose_controller();
        return;
    }
    const bool key = event.type == SDL_KEYDOWN && !event.key.repeat;
    const bool button_event = event.type == SDL_CONTROLLERBUTTONDOWN || event.type == SDL_CONTROLLERBUTTONUP;
    const bool button = event.type == SDL_CONTROLLERBUTTONDOWN;
    if ((button_event && event.cbutton.button >= SDL_CONTROLLER_BUTTON_MAX) ||
        (event.type == SDL_CONTROLLERAXISMOTION && event.caxis.axis >= SDL_CONTROLLER_AXIS_MAX)) return;
    const bool axis_motion = event.type == SDL_CONTROLLERAXISMOTION;
    const bool axis_event = axis_motion && (host().baseline ? baseline_axis(event.caxis.value) != 0 :
        std::abs(int(event.caxis.value)) >= trigger_press_percent * 32767 / 100);
    const bool capture_axis_event = axis_motion && std::abs(int(event.caxis.value)) > 22000;
    if (button_event && event.cbutton.which == chosen.load() && event.cbutton.button < SDL_CONTROLLER_BUTTON_MAX) {
        if (event_buttons_device != event.cbutton.which) {
            event_buttons_down.fill(false);
            event_buttons_device = event.cbutton.which;
        }
        event_buttons_down[event.cbutton.button] = button;
    }
    bool axis_press = false;
    if (axis_motion && event.caxis.which == chosen.load() && event.caxis.axis < SDL_CONTROLLER_AXIS_MAX) {
        if (event_axes_device != event.caxis.which) {
            event_axes_values.fill(0);
            event_axis_latches.clear();
            event_modifier_axis_latch = false;
            event_axes_device = event.caxis.which;
        }
        const int prior = event_axes_values[event.caxis.axis];
        const int current = event.caxis.value;
        axis_press = (current > baseline_digital_axis_threshold && prior <= baseline_digital_axis_threshold) ||
            (current < -baseline_digital_axis_threshold && prior >= -baseline_digital_axis_threshold);
        event_axes_values[event.caxis.axis] = Sint16(current);
    }
    if (button_event && event.cbutton.which == chosen.load() && !button) {
        const Binding released{Device::Button, event.cbutton.button};
        std::erase_if(chord_suppressed_base, [&](Binding binding) { return same_binding(binding, released); });
    }
    if (axis_motion && event.caxis.which == chosen.load()) {
        const int value = event.caxis.value;
        const int release = host().baseline ? baseline_digital_axis_threshold : trigger_release_percent * 32767 / 100;
        std::erase_if(chord_suppressed_base, [&](Binding binding) {
            if (binding.code != event.caxis.axis ||
                (binding.device != Device::AxisPositive && binding.device != Device::AxisNegative)) return false;
            const int magnitude = binding.device == Device::AxisPositive ? value : -value;
            if (magnitude > release) return false;
            const auto key = std::pair<unsigned, int>{unsigned(binding.device), binding.code};
            event_axis_latches[key] = false;
            chord_axis_latches[key] = false;
            return true;
        });
    }
    const bool analog_camera_enabled = analog_camera_input_enabled();
    if (!key && !button && !axis_event) return;
    const bool focused = frontend_window && SDL_GetKeyboardFocus() == frontend_window;
    const bool selected_event = key || (button_event ? event.cbutton.which : event.caxis.which) == chosen.load();
    const bool background_pad = !focused && selected_event && (button || axis_event) &&
        background_input_enabled() && (host().game_started() || menu_navigation);
    if (!focused && !background_pad) return;
    if (focused && focus_transition_pending) return;
    // Selected-pad events can reach an open menu in the background. Desktop
    // input always requires real focus. Capture owns both Menu and Back.
    if (input_suppressed() || capture_active()) {
        if (key && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
            cancel_capture(); // Takes capture_mutex itself: stays outside capture_lock.
            return;
        }
        std::lock_guard capture_lock(capture_mutex);
        if (!scanning.load(std::memory_order_acquire)) return;
        if (!capture_armed || !capture_target_current() ||
            std::chrono::steady_clock::now() >= capture_deadline) return;
        Binding found{scanned_device, -1};
        if (key && scanned_device == Device::Keyboard &&
            event.key.keysym.scancode > SDL_SCANCODE_UNKNOWN && event.key.keysym.scancode < SDL_NUM_SCANCODES)
            found.code = event.key.keysym.scancode;
        if (button && scanned_device != Device::Keyboard && event.cbutton.which == capture_instance.load())
            found.code = event.cbutton.button;
        if (capture_axis_event && event.caxis.which == capture_instance.load() && scanned_device != Device::Keyboard) {
            found.device = event.caxis.value > 0 ? Device::AxisPositive : Device::AxisNegative;
            found.code = event.caxis.axis;
        }
        if (found.code < 0) return; // Unmatched: capture stays open; event consumed.
        save_capture(found);
        scanning.store(false, std::memory_order_release);
        capture_releasing = true;    // tick() ends suppression after neutral cooldown.
        release_neutral_since = {};
        return;
    }
    BindingTable table, modified_table;
    Binding active_modifier;
    ModifierSoloBehavior solo_behavior;
    bool n64, shortcut;
    {
        std::lock_guard lock(binding_mutex);
        n64 = uses_n64_layout();
        shortcut = active_menu_shortcut();
        table = bindings;
        modified_table = modified_bindings;
        active_modifier = modifier_binding;
        solo_behavior = modifier_solo;
    }
    SDL_GameController* controller = nullptr;
    {
        std::lock_guard lock(controller_mutex);
        controller = selected_controller();
    }
    const Binding event_binding = key ? Binding{Device::Keyboard, event.key.keysym.scancode} :
        button ? Binding{Device::Button, event.cbutton.button} :
        Binding{event.caxis.value > 0 ? Device::AxisPositive : Device::AxisNegative, event.caxis.axis};
    auto event_hits = [&](Binding binding) {
        if (!selected_event) return false;
        if (key) return binding.device == Device::Keyboard && binding.code == event_binding.code;
        return same_binding(binding, event_binding) && (!host().baseline || !axis_event ||
            std::abs(int(event.caxis.value)) > baseline_digital_axis_threshold);
    };
    const bool modifier_event = event_hits(active_modifier);
    const bool modifier_button_down = active_modifier.device == Device::Button && active_modifier.code >= 0 &&
        active_modifier.code < SDL_CONTROLLER_BUTTON_MAX && active_modifier.code < int(event_buttons_down.size()) &&
        event_buttons_device == chosen.load() && event_buttons_down[active_modifier.code];
    auto event_axis_down = [&](Binding binding, bool& latched) {
        if ((binding.device != Device::AxisPositive && binding.device != Device::AxisNegative) ||
            binding.code < 0 || binding.code >= SDL_CONTROLLER_AXIS_MAX || event_axes_device != chosen.load()) return false;
        const int value = event_axes_values[binding.code];
        const int magnitude = binding.device == Device::AxisPositive ? value : -value;
        latched = digital_axis_down(magnitude, latched);
        return latched;
    };
    // Use the ordered event state for taps shorter than a poll interval.
    const bool shortcut_press = shortcut && !key && selected_event && !last_menu_binding &&
        menu_shortcut_down(table, [&](Binding b) {
            if (b.device == Device::Button)
                return b.code < int(event_buttons_down.size()) && event_buttons_device == chosen.load() &&
                    event_buttons_down[b.code];
            return event_axis_down(b, event_axis_latches[{unsigned(b.device), b.code}]);
        });
    const bool modifier_axis_down = event_axis_down(active_modifier, event_modifier_axis_latch);
    const bool modifier_down = modifier_event || modifier_button_down || modifier_axis_down ||
        physical_binding_down(active_modifier, controller, modifier_axis_latch);
    // Modified-layer inputs held with the modifier become chords and leave the base layer.
    std::vector<Binding> active_chords;
    if (modifier_down) {
        // Retired compatibility rows are stored but never form live chords.
        for (size_t live_row = 0; live_row < live_action_rows; ++live_row) {
            const auto& row = modified_table[live_row];
            for (const auto binding : row) {
                if (binding.code < 0 || binding.device == Device::Keyboard ||
                    binding.code >= (binding.device == Device::Button ? int(SDL_CONTROLLER_BUTTON_MAX) : int(SDL_CONTROLLER_AXIS_MAX))) continue;
                auto& latch = chord_axis_latches[{unsigned(binding.device), binding.code}];
                const bool event_button_down = binding.device == Device::Button && binding.code >= 0 &&
                    binding.code < int(event_buttons_down.size()) &&
                    event_buttons_device == chosen.load() && event_buttons_down[binding.code];
                auto& event_latch = event_axis_latches[{unsigned(binding.device), binding.code}];
                const bool event_axis_held = event_axis_down(binding, event_latch);
                // Short-circuits: the SDL poll and its latch update run only without an event-side hit.
                const bool chord_input_down = event_hits(binding) || event_button_down || event_axis_held ||
                    physical_binding_down(binding, controller, latch);
                if (chord_input_down && std::none_of(active_chords.begin(), active_chords.end(),
                        [&](Binding prior) { return same_binding(prior, binding); })) {
                    active_chords.push_back(binding);
                }
            }
        }
    }
    for (const auto binding : active_chords) {
        if (std::none_of(chord_suppressed_base.begin(), chord_suppressed_base.end(),
                [&](Binding prior) { return same_binding(prior, binding); })) {
            chord_suppressed_base.push_back(binding);
        }
    }
    const auto consumed_chord = [&](Binding binding) {
        return std::any_of(active_chords.begin(), active_chords.end(),
                [&](Binding active) { return same_binding(binding, active); }) ||
            std::any_of(chord_suppressed_base.begin(), chord_suppressed_base.end(),
                [&](Binding active) { return same_binding(binding, active); });
    };
    auto matches_layer = [&](const BindingTable& source, Action action, BindingLayer layer) {
        if (layer == BindingLayer::Modified && !modifier_down) return false;
        for (const auto binding : source[static_cast<size_t>(action)]) {
            bool hit = event_hits(binding);
            // Baseline movement axes register at the analog deadzone, below the digital threshold.
            if (host().baseline && axis_event && action >= Action::MoveUp && action <= Action::MoveRight)
                hit = selected_event && same_binding(binding, event_binding) && baseline_axis(event.caxis.value) != 0;
            if (!hit) continue;

            if (layer == BindingLayer::Base && solo_behavior == ModifierSoloBehavior::ModifierOnly &&
                modifier_down && same_binding(binding, active_modifier)) continue;
            if (layer == BindingLayer::Base && consumed_chord(binding)) continue;

            // With analog camera enabled, a right-stick axis hit does not trigger a C-direction action.
            if (analog_camera_enabled &&
                (binding.device == Device::AxisPositive || binding.device == Device::AxisNegative) &&
                (action == Action::CUp || action == Action::CDown ||
                 action == Action::CLeft || action == Action::CRight) &&
                (binding.code == SDL_CONTROLLER_AXIS_RIGHTX || binding.code == SDL_CONTROLLER_AXIS_RIGHTY)) continue;
            return true;
        }
        // A modifier press also fires modified actions whose input a chord already consumed.
        if (layer == BindingLayer::Modified && modifier_event &&
            std::any_of(source[static_cast<size_t>(action)].begin(),
                source[static_cast<size_t>(action)].end(),
                [&](Binding binding) { return binding.code >= 0 && consumed_chord(binding); })) return true;
        return false;
    };
    const auto matches = [&](Action action) {
        return matches_layer(table, action, BindingLayer::Base) ||
            matches_layer(modified_table, action, BindingLayer::Modified);
    };
    if (host().baseline) {
        for (unsigned a = 0; a <= unsigned(Action::Menu); ++a)
            if (matches(Action(a))) mapped_activity.store(true, std::memory_order_release);
    }
    // The baseline/player reserves Escape even when every Menu cell is cleared.
    // Capture cancellation above keeps ownership of Escape while recording.
    const bool escape_menu = host().baseline && key && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE;
    if ((!axis_event || (host().baseline && axis_press && !last_menu_binding)) &&
        (focused || background_pad) && (escape_menu || shortcut_press || matches(Action::Menu))) {
        if (!key) controller_menu_edge = true;
        last_menu_binding = true;
        menu_taps.take();
        transient_buttons.take();
        host().set_menu_open(!host().menu_open());
        return;
    }
    if (menu_navigation && !key && selected_event) {
        // Axis-bound buttons can also be tapped between frames. Analog
        // movement keeps the menu's direction latch and repeat timing.
        if (!button && !axis_press) return;
        const auto taps = [&](const BindingTable& source, BindingLayer layer) {
            const auto hit = [&](Action action) { return matches_layer(source, action, layer); };
            const auto shoulder = [&](SDL_GameControllerButton code) {
                if (!button || layer != BindingLayer::Base || event.cbutton.button != code) return false;
                const Binding source{Device::Button, code};
                return !consumed_chord(source) && !(modifier_down &&
                    solo_behavior == ModifierSoloBehavior::ModifierOnly && same_binding(source, active_modifier));
            };
            auto actions = menu_actions(table, n64, hit, shoulder);
            if (button) {
                for (Action action : {Action::MoveUp, Action::MoveDown, Action::MoveLeft, Action::MoveRight})
                    if (hit(action)) actions |= menu_bit(action);
            }
            return actions;
        };
        menu_taps.source(event_binding).fetch_or(taps(table, BindingLayer::Base));
        if (modifier_down)
            menu_taps.independent.fetch_or(taps(modified_table, BindingLayer::Modified));
        if (modifier_event)
            for (Binding source : active_chords) menu_taps.source(source).store(0);
        return;
    }
    if (!host().game_started() || host().menu_open()) return;
    for (const auto [action, mask] : n64_buttons) {
        if (!matches(action)) continue;
        // Keep complete and camera-safe samples separate even for a tap
        // between polls. A modified chord is an independent action.
        const bool separate = key || matches_layer(modified_table, action, BindingLayer::Modified);
        const bool camera_axis = !separate && right_axis(event_binding) && c_direction(action);
        auto& taps = separate ? transient_buttons.independent : transient_buttons.source(event_binding);
        taps.fetch_or(mask | (camera_axis ? 0u : std::uint32_t(mask) << 16), std::memory_order_release);
    }
    if (modifier_event)
        for (Binding source : active_chords) transient_buttons.source(source).store(0);
    for (Action action : {Action::SaveProgress, Action::Diagnostics, Action::IssueMarker,
                          Action::SkipCutscene})
        if (focused && !axis_event && matches(action)) {
            last_utility_binding[static_cast<size_t>(action)] = true;
            dispatch(action);
        }
}
void tick(SDL_Window* window, bool gameplay, bool menu_open, bool launcher_open) {
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
    apply_persistent_input_reset();
#endif
    frontend_window = window;
    const bool background_controller = background_input_enabled();
    sync_background_joystick_events(background_controller);
    SDL_GameControllerUpdate();
    const bool focused = window && SDL_GetKeyboardFocus() == window;
    const auto previous_pad = published_menu_pad;
    std::uint64_t revision;
    BindingTable table, modified_table;
    Binding active_modifier;
    ModifierSoloBehavior solo_behavior;
    bool n64, shortcut;
    {
        std::lock_guard lock(binding_mutex);
        n64 = uses_n64_layout();
        shortcut = active_menu_shortcut();
        revision = mapping_revision;
        table = bindings;
        modified_table = modified_bindings;
        active_modifier = modifier_binding;
        solo_behavior = modifier_solo;
    }
    SDL_GameController* controller;
    {
        std::lock_guard lock(controller_mutex);
        controller = selected_controller();
        const double raw_strength = tooie::frontend::settings::get_number("rumble_strength", 100.0);
        const double strength = std::isfinite(raw_strength) ? std::clamp(raw_strength, 0.0, 100.0) : 100.0;
        const bool capable = controller && published_rumble.load(std::memory_order_acquire);
        const bool allowed = capable && focused && gameplay && !menu_open &&
            !input_suppressed() && strength > 0;
        if (!allowed) desired_rumble.store(false, std::memory_order_release);
        const bool wanted = allowed && desired_rumble.load(std::memory_order_acquire);
        const auto intensity = static_cast<Uint16>(std::lround(strength * 655.35));
        const auto now = std::chrono::steady_clock::now();
        if (capable && (wanted != applied_rumble || chosen.load() != applied_rumble_device ||
            (wanted && now - last_rumble_update > std::chrono::milliseconds(500)))) {
            SDL_GameControllerRumble(controller, wanted ? intensity : 0, wanted ? intensity : 0, 1000);
            applied_rumble = wanted;
            applied_rumble_device = chosen.load();
            last_rumble_update = now;
        }
        published_menu_pad = {};
        published_menu_pad.connected = controller && (focused || background_controller);
        published_menu_pad.mapping_revision = revision;
    }
    const Uint8* keys = focused ? SDL_GetKeyboardState(nullptr) : nullptr;
    // Binding capture arms on neutral input and ends suppression after a neutral cooldown.
    {
        bool neutral = true;
        if (keys) {
            for (int i = 0; i < SDL_NUM_SCANCODES; ++i) {
                if (keys[i]) {
                    neutral = false;
                    break;
                }
            }
        }
        if (controller) {
            for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; ++i)
                if (SDL_GameControllerGetButton(controller, SDL_GameControllerButton(i))) neutral = false;
            for (int i = 0; i < SDL_CONTROLLER_AXIS_MAX; ++i)
                if (std::abs(int(SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis(i)))) > 16000)
                    neutral = false;
        }
        const auto now = std::chrono::steady_clock::now();
        std::lock_guard lock(capture_mutex);
        if (scanning.load(std::memory_order_acquire)) {
            if (now >= capture_deadline || !capture_target_current()) {
                scanning.store(false, std::memory_order_release);
                suppress_input.store(true, std::memory_order_release);
                capture_releasing = true;
                release_neutral_since = {};
            } else if (!focused && (scanned_device == Device::Keyboard || !background_controller)) {
                capture_armed = false;
            } else if (neutral) {
                capture_armed = true;
            }
        }
        if (capture_releasing) {
            if (!neutral || (!focused && scanning.load())) release_neutral_since = {};
            else if (release_neutral_since == std::chrono::steady_clock::time_point{})
                release_neutral_since = now;
            else if (now - release_neutral_since >= release_cooldown) {
                capture_releasing = false;
                suppress_input.store(false, std::memory_order_release);
            }
        }
    }
    if (input_suppressed()) published_menu_pad = {};
    const bool modifier_down = physical_binding_down(active_modifier, controller, modifier_axis_latch);
    // Chord inputs stay blocked from the base layer until they are released.
    std::vector<Binding> currently_chorded;
    if (modifier_down) {
        // Retired compatibility rows are stored but never form live chords.
        for (size_t live_row = 0; live_row < live_action_rows; ++live_row) {
            const auto& row = modified_table[live_row];
            for (const auto binding : row) {
                if (binding.code < 0 || binding.device == Device::Keyboard) continue;
                auto& latch = chord_axis_latches[{unsigned(binding.device), binding.code}];
                if (physical_binding_down(binding, controller, latch) &&
                    std::none_of(currently_chorded.begin(), currently_chorded.end(),
                        [&](Binding prior) { return same_binding(prior, binding); })) {
                    currently_chorded.push_back(binding);
                }
            }
        }
    }
    std::vector<Binding> retained_chords;
    for (const auto binding : chord_suppressed_base) {
        if (std::any_of(currently_chorded.begin(), currently_chorded.end(),
                [&](Binding active) { return same_binding(active, binding); })) continue;
        auto& latch = chord_axis_latches[{unsigned(binding.device), binding.code}];
        if (physical_binding_down(binding, controller, latch)) retained_chords.push_back(binding);
    }
    for (const auto binding : currently_chorded) {
        if (std::none_of(retained_chords.begin(), retained_chords.end(),
                [&](Binding prior) { return same_binding(prior, binding); })) {
            retained_chords.push_back(binding);
        }
    }
    chord_suppressed_base = std::move(retained_chords);
    std::vector<Binding> blocked_base = chord_suppressed_base;
    if (solo_behavior == ModifierSoloBehavior::ModifierOnly && modifier_down && active_modifier.code >= 0)
        blocked_base.push_back(active_modifier);
    const bool analog_camera_enabled = analog_camera_input_enabled();
    auto pad_down = [&](Action action) {
        return down(table, action, nullptr, controller, BindingLayer::Base, &blocked_base, analog_camera_enabled) ||
            (modifier_down && down(modified_table, action, nullptr, controller, BindingLayer::Modified));
    };
    auto is_down = [&](Action action) {
        return down(table, action, keys, nullptr, BindingLayer::Base) || pad_down(action);
    };
    const bool focus_regained = focused && (!last_focused || focus_transition_pending);
    last_focused = focused;
    focus_transition_pending = false;
    // Background permission leaves gameplay active. It never clears a held
    // launcher/menu control's release guard. Only real neutral input does.
    const bool menu_pressed = is_down(Action::Menu) || (shortcut &&
        menu_shortcut_down(table, [&](Binding b) {
            return physical_binding_down(b, controller, chord_axis_latches[{unsigned(b.device), b.code}]);
        }));
    if ((focused || background_controller) && !focus_regained && menu_pressed && !last_menu_binding &&
        !input_suppressed() && !capture_active()) {
        controller_menu_edge = true;
        transient_buttons.take();
        host().set_menu_open(!host().menu_open());
    }
    last_menu_binding = menu_pressed;
    auto& pad = published_menu_pad;
    if (host().menu_open() || launcher_open || was_menu_open)
        pad.presses = menu_taps.take();
    if (pad.connected && (host().menu_open() || launcher_open)) {
        const auto shoulder = [&](SDL_GameControllerButton code) {
            return SDL_GameControllerGetButton(controller, code) &&
                std::none_of(blocked_base.begin(), blocked_base.end(), [&](Binding blocked) {
                    return same_binding(blocked, {Device::Button, code});
                });
        };
        pad.actions = menu_actions(table, n64, [&](Action action) {
            return down(table, action, nullptr, controller, BindingLayer::Base, &blocked_base) ||
                (modifier_down && down(modified_table, action, nullptr, controller, BindingLayer::Modified));
        }, shoulder);
        const auto movement = [&](Action action) {
            const float base = direction(table, action, nullptr, controller, 0.f, &blocked_base);
            if (!modifier_down) return base;
            return std::max(base, direction(modified_table, action, nullptr, controller, 0.f));
        };
        pad.move_x = movement(Action::MoveRight) - movement(Action::MoveLeft);
        pad.move_y = movement(Action::MoveDown) - movement(Action::MoveUp);
    }
    // Opening Settings or changing profile must not reinterpret a held
    // control as a fresh navigation action under the new bindings.
    const bool changed_while_held = previous_pad.connected && previous_pad.mapping_revision != revision &&
        (previous_pad.actions || previous_pad.move_x != 0 || previous_pad.move_y != 0);
    if ((controller_menu_edge && host().baseline) || changed_while_held) {
        pad.presses = 0;
        held_menu_buttons = pad.actions;
        held_menu_stick = std::abs(pad.move_x) > .18f || std::abs(pad.move_y) > .18f;
    }
    controller_menu_edge = false;
    held_menu_buttons &= pad.actions;
    pad.actions &= ~held_menu_buttons;
    if (std::abs(pad.move_x) <= .18f && std::abs(pad.move_y) <= .18f) held_menu_stick = false;
    if (held_menu_stick) pad.move_x = pad.move_y = 0.f;
    if (!focused && !launcher_open && !host().menu_open()) pad = {};
    const bool enabled = gameplay && !host().menu_open() && !launcher_open && !input_suppressed() &&
        (focused || background_controller);
    const bool utility_allowed = gameplay && focused && !focus_regained &&
        !host().menu_open() && !launcher_open && !input_suppressed();
    for (Action action : {Action::SaveProgress, Action::Diagnostics, Action::IssueMarker,
                          Action::SkipCutscene}) {
        const bool pressed = is_down(action);
        auto& previous = last_utility_binding[static_cast<size_t>(action)];
        if (utility_allowed && pressed && !previous) dispatch(action);
        previous = pressed;
    }
    // Baseline axis() applies baseline_axis and never reads this value.
    const float deadzone = host().baseline ? 0.0f :
        std::clamp(float(tooie::frontend::settings::get_number("joystick_deadzone", 5.0)) / 100.0f, 0.0f, 0.9f);
    // The caller also owns pregame launcher input. Its Play transition must
    // release held buttons/axes just like returning from settings.
    const bool current_menu_open = host().menu_open() || launcher_open;
    const bool menu_closed = was_menu_open && !current_menu_open;
    if (menu_closed || (focus_regained && !background_controller)) {
        for (const auto [action, mask] : n64_buttons)
            if (is_down(action)) suppressed_buttons |= mask;
        suppress_move = movement_held(table, keys, controller, deadzone);
        suppress_camera = std::abs(axis(controller, SDL_CONTROLLER_AXIS_RIGHTX, deadzone)) > 0 ||
            std::abs(axis(controller, SDL_CONTROLLER_AXIS_RIGHTY, deadzone)) > 0;
    } else if (focus_regained) {
        // Suppress keys held while typing in another app, but do not suppress
        // the simultaneously held physical controller source for that action.
        for (const auto [action, mask] : n64_buttons)
            if (down(table, action, keys, nullptr)) suppressed_keyboard_buttons |= mask;
        suppress_keyboard_move = movement_held(table, keys, nullptr, deadzone);
    }
    was_menu_open = current_menu_open;
    std::uint16_t bits = 0, independent = 0;
    float x = 0, y = 0, rx = 0, ry = 0;
    if (enabled) {
        std::uint16_t keyboard_bits = 0, controller_bits = 0;
        for (const auto [action, mask] : n64_buttons) {
            if (down(table, action, keys, nullptr, BindingLayer::Base)) keyboard_bits |= mask;
            const bool modified = modifier_down && down(modified_table, action, nullptr, controller, BindingLayer::Modified);
            if (modified || down(table, action, nullptr, controller, BindingLayer::Base, &blocked_base, true))
                independent |= mask;
            if (modified || down(table, action, nullptr, controller, BindingLayer::Base, &blocked_base, analog_camera_enabled))
                controller_bits |= mask;
        }
        suppressed_keyboard_buttons &= keyboard_bits;
        bits = (keyboard_bits & ~suppressed_keyboard_buttons) | controller_bits;
        suppressed_buttons &= bits;
        bits &= ~suppressed_buttons;
        independent |= keyboard_bits & ~suppressed_keyboard_buttons;
        independent &= ~suppressed_buttons;
        const bool keyboard_move_held =
            movement_held(table, keys, nullptr, deadzone);
        if (!keyboard_move_held) suppress_keyboard_move = false;
        const Uint8* move_keys = suppress_keyboard_move ? nullptr : keys;
        if (host().baseline) {
            const float kx = direction(table, Action::MoveRight, move_keys, nullptr, deadzone) -
                direction(table, Action::MoveLeft, move_keys, nullptr, deadzone);
            const float ky = direction(table, Action::MoveUp, move_keys, nullptr, deadzone) -
                direction(table, Action::MoveDown, move_keys, nullptr, deadzone);
            float px = direction(table, Action::MoveRight, nullptr, controller, deadzone, &blocked_base) -
                direction(table, Action::MoveLeft, nullptr, controller, deadzone, &blocked_base);
            float py = direction(table, Action::MoveUp, nullptr, controller, deadzone, &blocked_base) -
                direction(table, Action::MoveDown, nullptr, controller, deadzone, &blocked_base);
            if (modifier_down) {
                px += direction(modified_table, Action::MoveRight, nullptr, controller, deadzone) -
                    direction(modified_table, Action::MoveLeft, nullptr, controller, deadzone);
                py += direction(modified_table, Action::MoveUp, nullptr, controller, deadzone) -
                    direction(modified_table, Action::MoveDown, nullptr, controller, deadzone);
            }
            x = baseline_keyboard_override(kx, std::clamp(px, -1.0f, 1.0f));
            y = baseline_keyboard_override(ky, std::clamp(py, -1.0f, 1.0f));
        } else {
            x = direction(table, Action::MoveRight, move_keys, controller, deadzone, &blocked_base) -
                direction(table, Action::MoveLeft, move_keys, controller, deadzone, &blocked_base);
            y = direction(table, Action::MoveUp, move_keys, controller, deadzone, &blocked_base) -
                direction(table, Action::MoveDown, move_keys, controller, deadzone, &blocked_base);
            if (modifier_down) {
                x += direction(modified_table, Action::MoveRight, nullptr, controller, deadzone) -
                    direction(modified_table, Action::MoveLeft, nullptr, controller, deadzone);
                y += direction(modified_table, Action::MoveUp, nullptr, controller, deadzone) -
                    direction(modified_table, Action::MoveDown, nullptr, controller, deadzone);
            }
            const float length = std::hypot(x, y);
            if (length > 1.0f) { x /= length; y /= length; }
        }
        if (suppress_move) {
            if (x == 0 && y == 0) suppress_move = false;
            else x = y = 0;
        }
        if (host().baseline && controller) {
            camera_raw_x = std::clamp(SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.f, -1.f, 1.f);
            camera_raw_y = std::clamp(-SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.f, -1.f, 1.f);
        }
        rx = axis(controller, SDL_CONTROLLER_AXIS_RIGHTX, deadzone);
        ry = -axis(controller, SDL_CONTROLLER_AXIS_RIGHTY, deadzone);
        if (suppress_camera) {
            if (rx == 0 && ry == 0) suppress_camera = false;
            else rx = ry = 0;
        }
    }
    if (host().baseline) {
        // Held opposing keys still count as activity, even when their output cancels.
        bool mapped_button_held = false;
        for (unsigned i = 0; i <= unsigned(Action::Menu); ++i)
            mapped_button_held |= is_down(Action(i));
        if (focused && (mapped_button_held || movement_held(table, keys, controller, deadzone, &blocked_base)))
            mapped_activity.store(true, std::memory_order_release);
        baseline_x.store(x, std::memory_order_release);
        baseline_y.store(y, std::memory_order_release);
    }
    published_buttons.store(bits | (std::uint32_t(independent) << 16), std::memory_order_release);
    if (!enabled) transient_buttons.take();
    published_x.store(int(std::lround(x * 32767)), std::memory_order_release);
    published_y.store(int(std::lround(y * 32767)), std::memory_order_release);
    published_rx.store(int(std::lround(rx * 32767)), std::memory_order_release);
    published_ry.store(int(std::lround(ry * 32767)), std::memory_order_release);
    const bool axis_chord = std::any_of(blocked_base.begin(), blocked_base.end(), right_axis);
    camera_sample_device = enabled && controller && !axis_chord ? chosen.load() : -1;
    if (camera_sample_device < 0) camera_needs_neutral = true;
    published_enabled.store(enabled, std::memory_order_release);
    // A controller hold follows gameplay admission across focus changes.
    // A key held in a different application must be released on return.
    const bool fast_key = down(table, Action::FastForward, keys, nullptr);
    const bool fast_pad = pad_down(Action::FastForward);
    const bool allow_background_fast = host().baseline && background_controller;
    if (!fast_key) suppress_fast_key = false;
    if (focus_regained) {
        suppress_fast_key = fast_key;
        if (!allow_background_fast) suppress_fast_forward = fast_pad;
    }
    const bool fast_pressed = (fast_key && !suppress_fast_key) || fast_pad;
    if (!fast_pressed) suppress_fast_forward = false;
    // Baseline: release is required after menu close, after a modified keyboard
    // press, or while a gameplay action shares the input.
    if (host().baseline && fast_pressed && !suppress_fast_forward) {
        if (menu_closed ||
            fast_forward_shares_gameplay_binding(table) ||
            (fast_key && !suppress_fast_key &&
             (SDL_GetModState() & (KMOD_SHIFT | KMOD_ALT | KMOD_CTRL | KMOD_GUI)))) {
            suppress_fast_forward = true;
        }
    }
    const bool fast = !suppress_fast_forward &&
        ((utility_allowed && fast_pressed) || (allow_background_fast && enabled && fast_pad));
    if (fast && !last_fast_forward) note_discrete_action(DiscreteInputAction::FastForward);
    last_fast_forward = fast;
    if (const auto* product = host().product; product && product->set_fast_forward_rate)
        set_fast_forward_rate(tooie::frontend::settings::get_int("tooie_fast_forward_rate", 2));
    set_fast_forward_held(fast);
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
    persistent_input_quarantine = false;
    // A restore may have arrived while this poll was publishing old physical
    // state. Re-apply its atomic neutral gate before returning to the guest.
    apply_persistent_input_reset();
#endif
}
Snapshot snapshot() noexcept {
    const auto buttons = published_buttons.load(std::memory_order_acquire);
    if (host().baseline) return {static_cast<std::uint16_t>(buttons),
        baseline_x.load(std::memory_order_acquire), baseline_y.load(std::memory_order_acquire), 0, 0,
        published_enabled.load(std::memory_order_acquire), static_cast<std::uint16_t>(buttons >> 16)};
    return {static_cast<std::uint16_t>(published_buttons.load(std::memory_order_acquire)),
        published_x.load(std::memory_order_acquire) / 32767.0f,
        published_y.load(std::memory_order_acquire) / 32767.0f,
        published_rx.load(std::memory_order_acquire) / 32767.0f,
        published_ry.load(std::memory_order_acquire) / 32767.0f,
        published_enabled.load(std::memory_order_acquire)};
}
std::uint16_t consume_transient_buttons(std::uint16_t* independent) noexcept {
    const auto taps = transient_buttons.take();
    if (independent) *independent = static_cast<std::uint16_t>(taps >> 16);
    return static_cast<std::uint16_t>(taps);
}
bool consume_mapped_activity() noexcept { return mapped_activity.exchange(false, std::memory_order_acq_rel); }
MenuGamepadState menu_gamepad_state() noexcept { return published_menu_pad; }
bool game_input_disabled() noexcept { return !published_enabled.load(std::memory_order_acquire); }
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
void persistent_reset_transients() noexcept {
    persistent_input_reset_pending.store(true, std::memory_order_release);
    // The UI tick will observe this and send a zero-strength update to stop
    // any pre-restore pulse; the next guest rumble command may enable it again.
    desired_rumble.store(false, std::memory_order_release);
    transient_buttons.take();
    published_buttons.store(0, std::memory_order_release);
    published_x.store(0, std::memory_order_release);
    published_y.store(0, std::memory_order_release);
    published_rx.store(0, std::memory_order_release);
    published_ry.store(0, std::memory_order_release);
    published_enabled.store(false, std::memory_order_release);
}
#endif
void get_right_analog(int port, float* x, float* y) noexcept {
    // Baseline snapshot keeps N64 right axes at zero. This separate sample
    // reads the existing gated mapper publication; no new controller poll.
    const bool enabled = port == 0 && published_enabled.load(std::memory_order_acquire);
    if (x) *x = enabled ? published_rx.load(std::memory_order_acquire) / 32767.0f : 0;
    if (y) *y = enabled ? published_ry.load(std::memory_order_acquire) / 32767.0f : 0;
}
const char* ordinary_camera_problem() noexcept {
    std::lock_guard devices(controller_mutex);
    const auto selected = chosen.load();
    auto pad = std::find_if(opened.begin(), opened.end(), [selected](const auto& entry) {
        return entry.info.instance == selected;
    });
    if (pad == opened.end() || !pad->info.selected || !SDL_GameControllerGetAttached(pad->handle))
        return "Select a dual-stick controller in Controls > Setup.";
    if (pad->info.ambiguous)
        return "Two controllers share an identity. Disconnect the duplicate.";
    if (!pad->camera_mapping) pad->camera_mapping = has_camera_mapping(*pad);
    if (!*pad->camera_mapping)
        return "Requires separate left and right stick axes in the SDL mapping.";
    std::lock_guard profile(binding_mutex);
    if (active_profile_key != pad->info.stable_id || profile_store_unreadable ||
        extras_store_unreadable || unreadable_devices.contains(active_profile_key))
        return "The selected controller profile could not be verified.";
    if (uses_n64_layout()) return "The N64 layout reserves the C buttons for game controls.";
    return camera_profile_problem();
}
bool ordinary_camera_stick(bool opted_in, float& x, float& y, bool* reserve, int deadzone_percent) noexcept {
    if (reserve) *reserve = false;
    x = y = 0;
    if (!opted_in || !host().baseline || camera_sample_device < 0 ||
        camera_sample_device != chosen.load() || game_input_disabled() ||
        input_suppressed() || capture_active() || *ordinary_camera_problem()) {
        camera_needs_neutral = true;
        return false;
    }
    if (reserve) *reserve = true;
    if (suppress_camera) {
        camera_needs_neutral = true;
        return false;
    }
    const float deadzone = std::clamp(deadzone_percent, 0, 99) * .01f;
    const auto filtered = [deadzone](float value) {
        if (std::abs(value) <= deadzone) return 0.f;
        return std::copysign((std::abs(value) - deadzone) / (1.f - deadzone), value);
    };
    x = filtered(camera_raw_x);
    y = filtered(camera_raw_y);
    if (camera_needs_neutral && (std::abs(x) > .2f || std::abs(y) > .2f)) {
        x = y = 0;
        return false;
    }
    camera_needs_neutral = false;
    return true;
}
void set_rumble(int port, bool enabled) noexcept {
    if (port == 0) desired_rumble.store(enabled, std::memory_order_release);
}
bool physical_controller() noexcept { return published_physical.load(std::memory_order_acquire); }
bool rumble_capable() noexcept { return published_rumble.load(std::memory_order_acquire); }
void post_diagnostics_toggle() noexcept { diagnostics_toggle_pending.store(true, std::memory_order_release); }
bool consume_diagnostics_toggle() noexcept { return diagnostics_toggle_pending.exchange(false, std::memory_order_acq_rel); }
void post_issue_marker() noexcept {
    auto pending = issue_marker_pending.load(std::memory_order_relaxed);
    while (pending != UINT32_MAX && !issue_marker_pending.compare_exchange_weak(
        pending, pending + 1U, std::memory_order_release, std::memory_order_relaxed)) {}
}
bool consume_issue_marker() noexcept {
    auto pending = issue_marker_pending.load(std::memory_order_acquire);
    while (pending != 0U) {
        if (issue_marker_pending.compare_exchange_weak(
            pending, pending - 1U, std::memory_order_acq_rel, std::memory_order_acquire)) return true;
    }
    return false;
}
void note_relevant_keydown(std::uint32_t scancode, bool repeat, bool game_started,
    bool keyboard_focus, bool all_input_disabled, bool context_capture, bool binding_scan, bool skip_events) noexcept {
    total_keydowns.fetch_add(1, std::memory_order_relaxed);
    const bool escape = scancode == SDL_SCANCODE_ESCAPE;
    const bool enter = scancode == SDL_SCANCODE_RETURN;
    const bool function = scancode >= SDL_SCANCODE_F3 && scancode <= SDL_SCANCODE_F7;
    if (!escape && !enter && !function) return;
    relevant_keydowns.fetch_add(1); if (escape) escape_keydowns.fetch_add(1);
    if (enter) return_keydowns.fetch_add(1); if (function) function_keydowns.fetch_add(1);
    last_scancode.store(scancode); last_repeat.store(repeat); last_game_started.store(game_started);
    last_keyboard_focus.store(keyboard_focus); last_all_input_disabled.store(all_input_disabled);
    last_context_capture.store(context_capture); last_binding_scan.store(binding_scan);
    last_skip_events.store(skip_events);
}
void note_discrete_action(DiscreteInputAction action) noexcept {
    switch (action) {
    case DiscreteInputAction::SaveProgress: accepted_save_progress.fetch_add(1); break;
    case DiscreteInputAction::ToggleDiagnostics: accepted_diagnostics.fetch_add(1); break;
    case DiscreteInputAction::MarkIssue: accepted_issue_markers.fetch_add(1); break;
    case DiscreteInputAction::FastForward: accepted_fast_forward.fetch_add(1); break;
    case DiscreteInputAction::SkipCutscene: accepted_cutscene_skips.fetch_add(1); break;
    }
}
InputDebugSnapshot input_debug_snapshot() noexcept {
    return {total_keydowns.load(), relevant_keydowns.load(), escape_keydowns.load(),
        return_keydowns.load(), function_keydowns.load(), accepted_save_progress.load(),
        accepted_diagnostics.load(), accepted_issue_markers.load(), accepted_fast_forward.load(),
        accepted_cutscene_skips.load(), last_scancode.load(), last_repeat.load(),
        last_game_started.load(), last_keyboard_focus.load(), last_all_input_disabled.load(),
        last_context_capture.load(), last_binding_scan.load(), last_skip_events.load()};
}
} // namespace tooie::input
