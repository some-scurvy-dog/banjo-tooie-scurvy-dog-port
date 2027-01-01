#include "frontend_input_preference.hpp"
#include "frontend_config.hpp"
#include "json/json.hpp"
#include "frontend_input_host.hpp"
#include "virtual_clock.hpp"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>

// Test-target-only focus admission, selected by baseline_input_focus.h (as in baseline_input_host_test).
// SDL's dummy driver never grants keyboard focus. Synthetic key events never update SDL's internal keyboard
// state, so the all-zero fixture state equals the dummy driver's real state. Real native focus acquisition,
// focus event ordering and SDL keyboard state remain untested here; input policy stays production code.
SDL_Window* fixture_focus = nullptr;
SDL_Window* baseline_fixture_keyboard_focus() noexcept { return fixture_focus; }
std::array<Uint8, SDL_NUM_SCANCODES> fixture_keys{};
const Uint8* baseline_fixture_keyboard_state(int* count) noexcept {
    if (count) *count = SDL_NUM_SCANCODES;
    return fixture_keys.data();
}

namespace {
bool opened = true;
bool started = true;
bool baseline_camera_case = false;
std::unordered_map<std::string, int> saved_ints;
std::unordered_map<std::string, bool> saved_bools;
std::unordered_map<std::string, std::string> saved_strings;
// Keys whose stored value is present but not a string (get_string falls back for them).
std::unordered_set<std::string> non_string_keys;
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
SDL_Event key_event(Uint32 type, SDL_Scancode scan) {
    SDL_Event event{};
    event.type = type;
    event.key.type = type;
    event.key.keysym.scancode = scan;
    return event;
}
struct LegacyFixture {
    std::filesystem::path root = std::filesystem::temp_directory_path() /
        ("tooie-legacy-input-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    LegacyFixture() {
        std::filesystem::create_directories(root);
        std::ofstream output(root / "controls.json");
        output << R"({"profiles":[{"key":"controller_sp","mappings":{"A":[{"input_type":3,"input_id":2}]}},{"key":"aardvark","mappings":{"A":[{"input_type":3,"input_id":3}]}},{"key":"second","mappings":{"A":[{"input_type":3,"input_id":4}]}}],"controllers":[{"guid":{"serial":"","vendor":4660,"product":22136,"version":0,"crc16":0},"profile":"aardvark"},{"guid":{"serial":"","vendor":17186,"product":34662,"version":0,"crc16":0},"profile":"second"}]})";
        require(bool(output), "legacy fixture write failed");
    }
    ~LegacyFixture() { std::error_code ignored; std::filesystem::remove_all(root, ignored); }
};
}

namespace tooie::menu {
bool is_open() noexcept { return opened; }
void set_open(bool value) noexcept { opened = value; }
}
namespace tooie::frontend::settings {
bool get_bool(std::string_view id, bool fallback) {
    const auto it = saved_bools.find(std::string(id));
    return it == saved_bools.end() ? fallback : it->second;
}
int get_int(std::string_view id, int fallback) {
    const auto it = saved_ints.find(std::string(id));
    return it == saved_ints.end() ? fallback : it->second;
}
double get_number(std::string_view, double fallback) { return fallback; }
std::string get_string(std::string_view id, std::string_view fallback) {
    const auto it = saved_strings.find(std::string(id));
    return it == saved_strings.end() ? std::string(fallback) : it->second;
}
void set_int(std::string_view id, int value) { saved_ints[std::string(id)] = value; }
void set_bool(std::string_view id, bool value) { saved_bools[std::string(id)] = value; }
void set_string(std::string_view id, std::string value) { saved_strings[std::string(id)] = std::move(value); }
StoredKind stored_kind(std::string_view id) {
    if (non_string_keys.contains(std::string(id)) || saved_ints.contains(std::string(id)))
        return StoredKind::Other;
    return saved_strings.contains(std::string(id)) ? StoredKind::String : StoredKind::Missing;
}
}

namespace {
// Stored controller-profile preservation (R16): each readable case loads, makes an edit that
// does not touch the preserved data, saves, reloads and edits again; the preserved values
// must survive both saves. Each fail-closed case must leave both stored strings unchanged.
using Json = nlohmann::json;
const char* const profiles_key = "tooie_input_profiles_v1";
const char* const extras_key = "tooie_input_profile_extras_v1";
std::filesystem::path no_legacy_root() { return std::filesystem::temp_directory_path() / "tooie-input-no-legacy"; }
void require_case(bool condition, const std::string& label, const char* what) {
    if (!condition) throw std::runtime_error(label + ": " + what);
}
std::optional<std::string> stored(const char* key) {
    const auto it = saved_strings.find(key);
    return it == saved_strings.end() ? std::nullopt : std::optional<std::string>(it->second);
}
Json rows_with_a(int a_button) {
    Json rows = Json::array();
    for (size_t action = 0; action < size_t(tooie::input::Action::Count); ++action)
        rows.push_back(Json::array({action == 0 ? a_button : -1, -1, -1, -1, -1, -1}));
    return rows;
}
Json readable_device(const Json& members = Json::object()) {
    Json device = {{"friendly_name", "Pad"}, {"type", 5}, {"active", "Default"},
        {"profiles", {{"Default", rows_with_a(SDL_CONTROLLER_BUTTON_Y)}}}};
    device.update(members);
    return device;
}
void reset_store() {
    saved_strings.clear(); saved_ints.clear(); saved_bools.clear(); non_string_keys.clear();
}
template <typename Check>
void preserved_case(const std::string& label, SDL_JoystickID pad, const Json& profiles, const Json& extras, Check check) {
    reset_store();
    saved_strings[profiles_key] = profiles.dump();
    saved_strings[extras_key] = extras.dump();
    for (int pass = 0; pass < 2; ++pass) {
        tooie::input::initialize_settings(no_legacy_root());
        require_case(tooie::input::select_controller(pad), label, "controller selection failed");
        require_case(!tooie::input::saved_profiles_unreadable(), label, "readable store reported as unreadable");
        if (pass == 0) {
            require_case(tooie::input::set_trigger_thresholds(70, 30), label, "unrelated trigger edit rejected");
        } else {
            require_case(tooie::input::get_trigger_thresholds() == std::pair<int, int>{70, 30}, label,
                "unrelated edit did not survive reload");
            tooie::input::set_binding(tooie::input::Action::B,
                {tooie::input::Device::Button, SDL_CONTROLLER_BUTTON_X});
        }
        require_case(stored(profiles_key) && stored(extras_key), label, "edit was not saved");
        check(Json::parse(*stored(profiles_key)), Json::parse(*stored(extras_key)));
        tooie::input::shutdown();
    }
}
void fail_closed_case(const std::string& label, SDL_JoystickID pad, const std::optional<std::string>& profiles,
        const std::optional<std::string>& extras, const char* non_string_key, bool base_usable) {
    reset_store();
    if (profiles) saved_strings[profiles_key] = *profiles;
    if (extras) saved_strings[extras_key] = *extras;
    if (non_string_key) non_string_keys.insert(non_string_key);
    for (int pass = 0; pass < 2; ++pass) {
        tooie::input::initialize_settings(no_legacy_root());
        require_case(tooie::input::select_controller(pad), label, "controller selection failed");
        require_case(tooie::input::saved_profiles_unreadable(), label, "unreadable store not reported");
        if (base_usable)
            require_case(tooie::input::get_binding(tooie::input::Action::A, tooie::input::Device::Button).code ==
                SDL_CONTROLLER_BUTTON_Y, label, "readable base mapping was not kept for the session");
        tooie::input::set_trigger_thresholds(70, 30);
        tooie::input::set_binding(tooie::input::Action::B, {tooie::input::Device::Button, SDL_CONTROLLER_BUTTON_X});
        tooie::input::create_controller_profile("Session only");
        require_case(stored(profiles_key) == profiles && stored(extras_key) == extras, label,
            "a refused save changed a stored profile string");
        tooie::input::shutdown();
    }
}
void run_profile_preservation_checks(SDL_JoystickID pad) {
    std::string id;
    for (const auto& info : tooie::input::controllers())
        if (info.instance == pad) id = info.stable_id;
    require(!id.empty(), "preservation fixture controller has no stable identity");
    tooie::input::shutdown();
    const auto base = [&](const Json& device, const Json& root = Json::object()) {
        Json doc = root;
        doc["devices"] = {{id, device}};
        return doc;
    };

    preserved_case("unknown root key", pad,
        base(readable_device(), {{"future_root", {{"k", 1}}}}),
        Json{{"devices", Json::object()}, {"future_extras_root", Json::array({1, 2})}},
        [&](const Json& p, const Json& e) {
            require_case(p.at("future_root") == Json{{"k", 1}}, "unknown root key", "profile root member lost");
            require_case(e.at("future_extras_root") == Json::array({1, 2}), "unknown root key", "extras root member lost");
        });

    const Json other = {{"friendly_name", "Other"}, {"type", 2}, {"active", "P"},
        {"profiles", {{"P", rows_with_a(-1)}}}, {"zzz", true}};
    const Json ghost = {{"P", {{"solo", 1}}}};
    Json devices_doc = {{"devices", {{id, readable_device({{"future_device_key", {{"a", 1}}}})}, {"other-device", other}}}};
    preserved_case("unknown device", pad, devices_doc, Json{{"devices", {{"ghost", ghost}}}},
        [&](const Json& p, const Json& e) {
            const auto& d = p.at("devices");
            require_case(d.at(id).at("future_device_key") == Json{{"a", 1}}, "unknown device", "device member lost");
            require_case(d.at("other-device").at("zzz") == true &&
                d.at("other-device").at("profiles").at("P") == rows_with_a(-1), "unknown device", "other device changed");
            require_case(e.at("devices").at("ghost") == ghost && !d.contains("ghost"), "unknown device",
                "extras-only device not kept whole");
        });

    const Json orphan = {{"solo", 1}, {"x", 2}};
    preserved_case("extras-only profile", pad, base(readable_device()), Json{{"devices", {{id, {{"Orphan", orphan}}}}}},
        [&](const Json& p, const Json& e) {
            require_case(e.at("devices").at(id).at("Orphan") == orphan, "extras-only profile", "entry lost");
            require_case(!p.at("devices").at(id).at("profiles").contains("Orphan"), "extras-only profile",
                "entry gained a base profile");
            require_case(!tooie::input::create_controller_profile("Orphan"), "extras-only profile", "name not reserved");
        });

    preserved_case("wrong-type field", pad, base(readable_device({{"friendly_name", 42}, {"active", 7}})),
        Json{{"devices", {{id, {{"Default", {{"solo", "loud"}, {"modifier", "bad"}}}}}}}},
        [&](const Json& p, const Json& e) {
            const auto& d = p.at("devices").at(id);
            require_case(d.at("friendly_name") == 42 && d.at("active") == 7, "wrong-type field", "device field rewritten");
            const auto& x = e.at("devices").at(id).at("Default");
            require_case(x.at("solo") == "loud" && x.at("modifier") == "bad", "wrong-type field", "extras field rewritten");
            require_case(x.at("trigger_press") == 70, "wrong-type field", "edited field not saved");
        });

    preserved_case("out-of-range type", pad, base(readable_device({{"type", 99}})), Json{{"devices", Json::object()}},
        [&](const Json& p, const Json&) {
            require_case(p.at("devices").at(id).at("type") == 99, "out-of-range type", "type rewritten");
            require_case(tooie::input::selected_controller_type() == tooie::input::ControllerType::Other,
                "out-of-range type", "session type not defaulted");
        });

    const Json layered = {{"layers", {{"a", Json::array({1})}}}};
    preserved_case("newer format", pad,
        base(readable_device({{"profiles", {{"Default", rows_with_a(SDL_CONTROLLER_BUTTON_Y)}, {"Layered", layered}}}}),
            {{"format", 2}}),
        Json{{"devices", {{id, {{"Layered", {{"k", 1}}}}}}}},
        [&](const Json& p, const Json& e) {
            require_case(p.at("format") == 2, "newer format", "format member lost");
            require_case(p.at("devices").at(id).at("profiles").at("Layered") == layered, "newer format", "profile changed");
            require_case(e.at("devices").at(id).at("Layered") == Json{{"k", 1}}, "newer format", "extras changed");
            const auto names = tooie::input::controller_profiles();
            require_case(std::find(names.begin(), names.end(), "Layered") == names.end() &&
                !tooie::input::rename_controller_profile("Layered"), "newer format", "unreadable profile exposed");
        });

    fail_closed_case("unreadable profile file", pad, std::string("{not json"), std::nullopt, nullptr, false);
    fail_closed_case("malformed extras file", pad, base(readable_device()).dump(), std::string("{bad"), nullptr, true);
    fail_closed_case("non-string stored profiles", pad, std::nullopt, std::nullopt, profiles_key, false);

    // Known base profile with an opaque (non-object) extras entry: the device is kept whole.
    // Modifier, trigger and modified-layer edits apply for the session only; both stored
    // strings and the opaque value survive byte-for-byte across two sessions.
    {
        const std::string label = "opaque profile extras";
        const Json opaque = Json::array({"future-profile", 1});
        const auto profiles_text = base(readable_device()).dump();
        const auto extras_text = Json{{"devices", {{id, {{"Default", opaque}}}}}}.dump();
        reset_store();
        saved_strings[profiles_key] = profiles_text;
        saved_strings[extras_key] = extras_text;
        for (int pass = 0; pass < 2; ++pass) {
            tooie::input::initialize_settings(no_legacy_root());
            require_case(tooie::input::select_controller(pad), label, "controller selection failed");
            require_case(tooie::input::saved_profiles_unreadable(), label, "session-only device not reported");
            require_case(tooie::input::get_binding(tooie::input::Action::A, tooie::input::Device::Button).code ==
                SDL_CONTROLLER_BUTTON_Y, label, "readable base mapping was not kept for the session");
            tooie::input::set_modifier_binding({tooie::input::Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER});
            require_case(tooie::input::set_trigger_thresholds(70, 30), label, "trigger edit rejected");
            tooie::input::set_binding(tooie::input::Action::CLeft,
                {tooie::input::Device::Button, SDL_CONTROLLER_BUTTON_X}, tooie::input::BindingLayer::Modified);
            require_case(tooie::input::get_trigger_thresholds() == std::pair<int, int>{70, 30} &&
                tooie::input::get_modifier_binding().code == SDL_CONTROLLER_BUTTON_LEFTSHOULDER, label,
                "session edit did not apply");
            require_case(stored(profiles_key) == profiles_text && stored(extras_key) == extras_text, label,
                "a session-only edit changed a stored profile string");
            require_case(Json::parse(*stored(extras_key)).at("devices").at(id).at("Default") == opaque, label,
                "opaque extras value changed");
            tooie::input::shutdown();
        }
    }
    reset_store();
}
}
namespace ultramodern { bool is_game_started() { return started; } }
namespace tooie::timing {
void set_fast_forward_rate(std::uint32_t) noexcept {}
void set_fast_forward_held(bool) noexcept {}
}
namespace tooie::save_progress { void request() noexcept {} }
namespace tooie::cutscene_tools { void request_skip() noexcept {} }
namespace tooie::frontend::cheats { void trigger_graphics_issue_marker() noexcept {} }

namespace tooie::input {
const Host& host() noexcept {
    static constexpr ProductActions product{
        nullptr,                                   // dispatch
        &tooie::timing::set_fast_forward_rate,
        &tooie::timing::set_fast_forward_held,
    };
    static constexpr Host value{
        false,                                     // baseline
        &tooie::menu::is_open,
        &tooie::menu::set_open,
        &ultramodern::is_game_started,
        &product,
    };
    static constexpr Host player{true, value.menu_open, value.set_menu_open, value.game_started, &product};
    return baseline_camera_case ? player : value;
}
}

namespace {
void ordinary_camera_checks(SDL_Window* window) {
    using namespace tooie::input;
    reset_store();
    baseline_camera_case = true;
    opened = false;
    started = true;
    fixture_keys.fill(0);
    SDL_VirtualJoystickDesc desc{};
    desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    desc.naxes = SDL_CONTROLLER_AXIS_MAX;
    desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
    desc.axis_mask = (1u << SDL_CONTROLLER_AXIS_MAX) - 1;
    desc.button_mask = (1u << SDL_CONTROLLER_BUTTON_MAX) - 1;
    // Exercise SDL's actual type lookup with a synthetic Xbox VID/PID,
    // then an NSO identity with the same number of reported axes.
    desc.vendor_id = 0x045e;
    desc.product_id = 0x0b12;
    desc.name = "Xbox Series Controller";
    const int xbox = SDL_JoystickAttachVirtualEx(&desc);
    require(xbox >= 0, "camera fixture gamepad unavailable");
    auto* pad = SDL_JoystickOpen(xbox);
    require(pad != nullptr, "camera fixture joystick unavailable");
    char guid[33]{};
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(pad), guid, sizeof(guid));
    const auto layout = std::string(guid) +
        ",Test pad,leftx:a0,lefty:a1,y:b3,b:b1,leftshoulder:b4,rightshoulder:b5,rightstick:b8,righttrigger:a5,rightx:a2,righty:a3,";
    require(SDL_GameControllerAddMapping(layout.c_str()) >= 0, "camera fixture mapping failed");
    require(SDL_JoystickSetVirtualAxis(pad, 5, -32768) == 0, "camera trigger initialization failed");
    desc.vendor_id = 0x057e;
    desc.product_id = 0x2019;
    desc.name = "NSO N64 Controller";
    const int n64 = SDL_JoystickAttachVirtualEx(&desc);
    require(n64 >= 0, "camera fixture N64 pad unavailable");
    auto* classic = SDL_JoystickOpen(n64);
    require(classic != nullptr, "N64 joystick unavailable");
    char classic_guid[33]{};
    SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(classic), classic_guid, sizeof(classic_guid));
    const auto classic_map = std::string(classic_guid) +
        ",8BitDo N64,a:b0,b:b1,leftshoulder:b6,rightshoulder:b7,leftx:a0,lefty:a1,"
        "+rightx:b9,+righty:b3,-rightx:b4,-righty:b8,";
    require(SDL_GameControllerAddMapping(classic_map.c_str()) >= 0, "N64 mapping unavailable");
    // Dummy SDL windows never receive OS focus. Permit SDL to process the
    // virtual axes while the fixture supplies the mapper's focused state.
    initialize_settings(no_legacy_root(), true);
    const auto instance = SDL_JoystickInstanceID(pad);
    require(select_controller(instance), "camera pad selection failed");
    float x = 1, y = 1;
    auto sample = [&](bool enabled = true) {
        tick(window, true, opened);
        const bool eligible = ordinary_camera_stick(enabled, x, y);
        require(eligible || (x == 0 && y == 0), "rejected camera leaked stale axes");
        return eligible;
    };
    auto direct_c = [] {
        set_binding(Action::CLeft, {Device::AxisNegative, -1});
        set_binding(Action::CRight, {Device::AxisPositive, -1});
        set_binding(Action::CUp, {Device::AxisNegative, -1});
        set_binding(Action::CDown, {Device::AxisPositive, -1});
        set_binding(Action::CLeft, {Device::Button, -1});
        set_binding(Action::CLeft, {Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT});
        set_binding(Action::CRight, {Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER});
        set_binding(Action::CUp, {Device::Button, SDL_CONTROLLER_BUTTON_Y});
        set_binding(Action::CDown, {Device::Button, SDL_CONTROLLER_BUTTON_B});
        set_binding(Action::R, {Device::AxisPositive, -1});
        set_binding(Action::R, {Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER});
        set_binding(Action::L, {Device::Button, SDL_CONTROLLER_BUTTON_LEFTSTICK});
        set_binding(Action::B, {Device::Button, SDL_CONTROLLER_BUTTON_X});
    };
    require(sample() && !*ordinary_camera_problem(), "default camera unavailable");
    SDL_Event flick{};
    flick.type = SDL_CONTROLLERAXISMOTION;
    flick.caxis.which = instance;
    flick.caxis.axis = SDL_CONTROLLER_AXIS_RIGHTX;
    flick.caxis.value = 32767;
    handle_event(flick);
    uint16_t independent = 0;
    require(consume_transient_buttons(&independent) == 1 && !independent, "axis tap reached both samples");
    handle_event(flick);
    SDL_Event face{};
    face.type = SDL_CONTROLLERBUTTONDOWN;
    face.cbutton.which = instance;
    face.cbutton.button = SDL_CONTROLLER_BUTTON_B;
    handle_event(face);
    require(consume_transient_buttons(&independent) == 1 && independent == 1, "independent C tap lost");
    flick.caxis.axis = SDL_CONTROLLER_AXIS_RIGHTY;
    for (int value : {25000, -25000}) {
        flick.caxis.value = Sint16(value);
        handle_event(flick);
        const auto expected = value > 0 ? 4 : 8;
        require(consume_transient_buttons(&independent) == expected && !independent, "C vertical tap leaked");
        SDL_JoystickSetVirtualAxis(pad, 3, Sint16(value));
        require(sample() && y * value < 0 && snapshot().buttons == expected && !snapshot().independent_buttons,
                "vertical camera action leaked into a digital command");
        SDL_JoystickSetVirtualAxis(pad, 3, 0);
        sample();
    }
    set_modifier_binding({Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSTICK});
    set_binding(Action::A, {Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTY}, BindingLayer::Modified);
    SDL_Event arrow{};
    arrow.type = SDL_KEYDOWN;
    arrow.key.keysym.scancode = SDL_SCANCODE_DOWN;
    handle_event(arrow);
    flick.caxis.value = 25000;
    handle_event(flick);
    face.cbutton.button = SDL_CONTROLLER_BUTTON_RIGHTSTICK;
    handle_event(face);
    // R3 still sends L because this modifier passes through.
    require(consume_transient_buttons(&independent) == 0x8024 && independent == 0x8024,
            "late modifier erased an independent keyboard tap");
    face.type = SDL_CONTROLLERBUTTONUP;
    handle_event(face);
    flick.caxis.value = 0;
    handle_event(flick);
    set_binding(Action::A, {Device::AxisPositive, -1}, BindingLayer::Modified);
    set_modifier_binding({Device::Button, -1});
    sample();
    require(create_controller_profile("Direct C"), "failed to duplicate the default camera profile");
    direct_c();
    require(!*ordinary_camera_problem(), "Direct C rejected by the menu while gameplay permits it");
    require(select_controller_profile("Default") && sample() && !*ordinary_camera_problem(),
            "editing Direct C changed the original profile");
    require(select_controller_profile("Direct C") && !*ordinary_camera_problem(),
            "reselecting Direct C did not restore camera eligibility");
    require(!sample(false), "camera activated without opt-in");
    require(sample() && x == 0 && y == 0, "neutral Direct C sample rejected");
    require(SDL_JoystickSetVirtualAxis(pad, 2, 16384) == 0 &&
            SDL_JoystickSetVirtualAxis(pad, 3, -16384) == 0 &&
            SDL_JoystickSetVirtualAxis(pad, 5, 32767) == 0, "camera fixture axis update failed");
    require(sample(), "camera rejected an active Direct C stick");
    if (std::abs(x - .4737f) >= .0001f || std::abs(y - .4737f) >= .0001f)
        throw std::runtime_error("filtered camera axes x=" + std::to_string(x) + " y=" + std::to_string(y));
    require(snapshot().buttons & 2, "independent right trigger did not send C-left");
    float aim_x, aim_y;
    get_right_analog(0, &aim_x, &aim_y);
    require(ordinary_camera_stick(true, x, y, nullptr, 25) && std::abs(x - 1.f/3) < .0001f,
            "camera deadzone not applied to raw stick");
    require(std::abs(aim_x-.375f)<.0001f && std::abs(aim_y-.375f)<.0001f && !snapshot().right_x && !snapshot().right_y,
            "camera changed first-person aim or N64 snapshot");
    set_binding(Action::A, {Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTY}, BindingLayer::Modified, 1);
    require(!sample(), "inactive second chord slot shared the right stick");
    set_binding(Action::A, {Device::AxisNegative, -1}, BindingLayer::Modified, 1);
    require(!sample(), "remap leaked a held stick before neutral");
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX, 0);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY, 0);
    SDL_JoystickSetVirtualAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    require(sample(), "camera failed to rearm at neutral");
    set_modifier_binding({Device::AxisPositive, SDL_CONTROLLER_AXIS_RIGHTX});
    require(!sample() && std::string(ordinary_camera_problem()).find("modifier") != std::string::npos,
            "right-stick modifier admitted or not explained");
    set_modifier_binding({Device::Button, -1});
    set_binding(Action::FastForward, {Device::AxisNegative, SDL_CONTROLLER_AXIS_RIGHTX}, 1);
    require(!sample(), "secondary utility axis admitted");
    set_binding(Action::FastForward, {Device::AxisNegative, -1}, 1);
    set_binding(Action::CUp, {Device::Button, -1});
    require(sample(), "custom layout requires a fixed C button");
    direct_c();
    require(sample(), "direct bindings did not recover");
    set_binding(Action::Menu, {Device::Button, SDL_CONTROLLER_BUTTON_Y}, 1);
    require(sample(), "unrelated custom action disabled the camera");
    set_binding(Action::Menu, {Device::Button, -1}, 1);
    set_modifier_binding({Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER});
    require(sample(), "unrelated custom action disabled the camera");
    set_modifier_binding({Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSTICK});
    set_binding(Action::Menu, {Device::Button, SDL_CONTROLLER_BUTTON_B}, BindingLayer::Modified, 1);
    require(sample(), "unrelated custom action disabled the camera");
    set_binding(Action::Menu, {Device::Button, -1}, BindingLayer::Modified, 1);
    set_binding(Action::A, {Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT}, BindingLayer::Modified, 1);
    require(sample(), "unrelated custom action disabled the camera");
    set_binding(Action::A, {Device::AxisPositive, -1}, BindingLayer::Modified, 1);
    require(sample(), "independent modifier incorrectly blocked Direct C");
    set_modifier_binding({Device::Button, -1});
    SDL_Event tap{};
    tap.type = SDL_CONTROLLERBUTTONDOWN;
    tap.cbutton.which = instance;
    tap.cbutton.button = SDL_CONTROLLER_BUTTON_Y;
    handle_event(tap);
    require(sample() && (consume_transient_buttons() & 8), "short independent C press lost");
    require(select_controller(SDL_JoystickGetDeviceInstanceID(n64)), "N64 selection failed");
    sample();
    require(selected_controller_layout() == ControllerType::N64 &&
        get_binding(Action::Menu, Device::Button).code < 0 && get_modifier_binding().code < 0 &&
        get_binding(Action::Menu, Device::Keyboard).code == SDL_SCANCODE_ESCAPE,
        "Fresh N64 layout assigned a menu button or removed keyboard Escape");
    for (auto [button, mask] : {std::pair{1, 0x4000}, {6, 0x20}, {7, 0x10}, {8, 8}, {3, 4}, {4, 2}, {9, 1}}) {
        SDL_JoystickSetVirtualButton(classic, button, 1);
        require(!sample() && snapshot().buttons == mask, "fresh N64 B/L/R or C mapping lost");
        SDL_JoystickSetVirtualButton(classic, button, 0);
        sample();
    }
    reset_active_controller_profile();
    require(get_binding(Action::B, Device::Button).code == SDL_CONTROLLER_BUTTON_B &&
            get_binding(Action::L, Device::Button).code == SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
            "N64 profile reset used a dual-stick layout");
    set_selected_controller_type(ControllerType::Xbox);
    direct_c();
    require(!sample() && std::string(ordinary_camera_problem()).find("axes") != std::string::npos,
            "editable label made an N64 pad eligible or hid the unsupported hardware warning");
    require(select_controller(instance) && sample(), "Xbox did not recover after pad switch");
    for (const char* axes : {"rightx:a2,righty:a2", "+rightx:b7,-rightx:b8,righty:a3",
                            "rightx:a2,righty:a3,+rightx:b8", "rightx:a2,righty:a3,a:+a3",
                            "rightx:a2,righty:a3,back:b3", "rightx:a0,righty:a3",
                            "rightx:a2,righty:a5", "rightx:+a2,righty:a3"}) {
        const auto mapping = std::string(guid) +
            ",Test pad,leftx:a0,lefty:a1,y:b3,b:b1,leftshoulder:b4,righttrigger:a5," + axes + ",";
        require(SDL_GameControllerAddMapping(mapping.c_str()) >= 0, "camera mapping update failed");
        SDL_Event changed{};
        changed.type = SDL_CONTROLLERDEVICEREMAPPED;
        changed.cdevice.which = instance;
        handle_event(changed);
        // Sharing the physical Menu button with a digital face action
        // does not make either independent right axis a button.
        if (std::string_view(axes).ends_with("back:b3"))
            require(sample(), "independent stick rejected for unrelated digital alias");
        else if (sample()) throw std::runtime_error(std::string("bad camera mapping admitted: ") + axes);
    }
    // These are virtual SDL mappings, not physical USB or Bluetooth tests.
    // Exercise arbitrary indices and inversion through SDL's actual axis converter.
    auto dual_stick = [&](Uint16 vendor, Uint16 product, const char* name, int rx, int ry) {
        desc.vendor_id = vendor;
        desc.product_id = product;
        desc.name = name;
        desc.naxes = 12;
        const int index = SDL_JoystickAttachVirtualEx(&desc);
        require(index >= 0, "dual-stick attachment failed");
        auto* joystick = SDL_JoystickOpen(index);
        require(joystick != nullptr, "dual-stick open failed");
        char id[33]{};
        SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(joystick), id, sizeof(id));
        std::string map = std::string(id) + "," + name +
            ",a:b0,b:b1,x:b2,y:b3,leftshoulder:b4,rightshoulder:b5,rightstick:b6,start:b7,back:b8,"
            "dpup:b9,dpdown:b10,dpleft:b11,dpright:b12,leftx:a0,lefty:a1,lefttrigger:a4,righttrigger:a5,"
            "rightx:a" + std::to_string(rx) + ",righty:a" + std::to_string(ry) + "~,";
        require(SDL_GameControllerAddMapping(map.c_str()) >= 0, "dual-stick mapping failed");
        SDL_JoystickSetVirtualAxis(joystick, 4, -32768);
        SDL_JoystickSetVirtualAxis(joystick, 5, -32768);
        SDL_Event added{};
        added.type = SDL_CONTROLLERDEVICEADDED;
        added.cdevice.which = index;
        handle_event(added);
        require(select_controller(SDL_JoystickInstanceID(joystick)), "dual-stick selection failed");
        require(sample() && !*ordinary_camera_problem(), "default dual-stick camera unavailable");
        for (auto [button, mask] : {std::pair{0, 0x8000}, {2, 0x4000}, {6, 0x20}, {7, 0x1000},
                                   {5, 8}, {4, 4}, {3, 2}, {1, 1}, {9, 0x800}, {10, 0x400},
                                   {11, 0x200}, {12, 0x100}}) {
            SDL_JoystickSetVirtualButton(joystick, button, 1);
            sample();
            require(snapshot().buttons == mask, "fresh gameplay face, D-pad or shoulder mapping mismatch");
            SDL_JoystickSetVirtualButton(joystick, button, 0);
            sample();
        }
        for (auto [axis, mask] : {std::pair{4, 0x2000}, {5, 0x10}, {rx, 1}, {ry, 8}}) {
            SDL_JoystickSetVirtualAxis(joystick, axis, 32767);
            sample();
            require(snapshot().buttons == mask && snapshot().independent_buttons == (axis == rx || axis == ry ? 0 : mask),
                    "trigger or alternate C mapping mismatch");
            if (axis == rx) {
                SDL_JoystickSetVirtualButton(joystick, 1, 1);
                require(sample() && snapshot().independent_buttons == 1, "simultaneous digital C lost");
                SDL_JoystickSetVirtualButton(joystick, 1, 0);
            }
            SDL_JoystickSetVirtualAxis(joystick, axis, axis == rx || axis == ry ? 0 : -32768);
            sample();
        }
        require(create_controller_profile("Camera"), "could not copy dual-stick profile");
        for (auto action : {Action::CUp, Action::CDown, Action::CLeft, Action::CRight}) {
            set_binding(action, {Device::AxisNegative, -1});
            set_binding(action, {Device::AxisPositive, -1});
        }
        require(sample() && x == 0 && y == 0, "modern direct C controls not eligible at neutral");
        SDL_JoystickSetVirtualAxis(joystick, rx, 32767);
        SDL_JoystickSetVirtualAxis(joystick, ry, 32767);
        require(sample() && x > .99f && x <= 1 && y > .99f && y <= 1 && !snapshot().buttons,
                "independent right stick or inversion failed");
        float ax{}, ay{};
        get_right_analog(0, &ax, &ay);
        require(x == ax && y == ay, "dual-stick camera changed first-person analog input");
        SDL_JoystickSetVirtualButton(joystick, 5, 1);
        require(sample() && snapshot().buttons == 8, "C Up unavailable during camera use");
        SDL_JoystickSetVirtualButton(joystick, 5, 0);
        require(select_controller_profile("Default") && !sample(), "default profile was overwritten");
        require(select_controller_profile("Camera") && !sample(), "held stick skipped neutral handoff");
        SDL_JoystickSetVirtualAxis(joystick, rx, 0);
        SDL_JoystickSetVirtualAxis(joystick, ry, 0);
        require(sample(), "dual stick did not recover");
        SDL_JoystickClose(joystick);
    };
    require(binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_START}, ControllerType::DualShock)
            == "Options", "DualShock Options label");
    dual_stick(0x045e, 0x02ea, "Xbox One", 2, 3);
    dual_stick(0x054c, 0x09cc, "DualShock 4", 2, 3);
    dual_stick(0x054c, 0x0ce6, "DualSense", 6, 7);
    dual_stick(0x7777, 0x1234, "Generic dual stick", 10, 11);
    shutdown();
    for (int index = SDL_NumJoysticks() - 1; index > n64; --index) SDL_JoystickDetachVirtual(index);
    reset_store();
    saved_ints["input.b.1.0"] = SDL_CONTROLLER_BUTTON_X;
    saved_ints["input.l.1.0"] = -1;
    initialize_settings(no_legacy_root(), true);
    require(select_controller(SDL_JoystickInstanceID(classic)) &&
            get_binding(Action::B, Device::Button).code == SDL_CONTROLLER_BUTTON_X &&
            get_binding(Action::L, Device::Button).code == -1 &&
            get_binding(Action::R, Device::Button).code == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
            "fresh N64 profile lost explicit flat settings or device defaults");
    shutdown();
    SDL_JoystickClose(classic);
    SDL_JoystickDetachVirtual(n64);
    SDL_JoystickClose(pad);
    SDL_JoystickDetachVirtual(xbox);
    baseline_camera_case = false;
}
}

int main() {
    try {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        // Use only the virtual driver in this fixture, just as in the host test.
        // A physical controller connecting during a capture can reorder SDL's device indices.
        require(SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT,
                "0x1209/0x4200", SDL_HINT_OVERRIDE) == SDL_TRUE &&
            SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_RAWINPUT, "0", SDL_HINT_OVERRIDE) == SDL_TRUE &&
            SDL_SetHintWithPriority("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD", "0",
                SDL_HINT_OVERRIDE) == SDL_TRUE, "fixture controller isolation failed");
        require(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) == 0,
            "SDL dummy initialization failed");
        for (int index = 0; index < SDL_NumJoysticks(); ++index)
            require(!SDL_IsGameController(index), "physical controller admitted before the virtual pads");
        auto* window = SDL_CreateWindow("input test", 0, 0, 64, 64, SDL_WINDOW_SHOWN);
        fixture_focus = window;  // fixture-owned focus admission (baseline_input_focus.h)
        require(window != nullptr && SDL_GetKeyboardFocus() == window, "dummy window lacks keyboard focus");
        const int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
        require(device >= 0 && SDL_IsGameController(device), "virtual SDL controller unavailable");
        auto* virtual_pad = SDL_JoystickOpen(device);
        require(virtual_pad != nullptr, "virtual SDL joystick open failed");

        tooie::input::initialize_settings(std::filesystem::temp_directory_path() / "tooie-input-no-legacy");
        // Each discrete marker press must be delivered, even when the game
        // thread has not polled between the UI-thread posts.
        tooie::input::post_issue_marker();
        tooie::input::post_issue_marker();
        tooie::input::post_issue_marker();
        require(tooie::input::consume_issue_marker() &&
                tooie::input::consume_issue_marker() &&
                tooie::input::consume_issue_marker() &&
                !tooie::input::consume_issue_marker(),
            "multiple issue markers were collapsed before consumption");
        using tooie::input::Action;
        using tooie::input::Device;
        const auto automatic_instance = tooie::input::selected_controller_instance();
        require(tooie::input::controller_auto_selection() && automatic_instance >= 0,
            "no-preference startup did not select a controller in Auto mode");
        SDL_VirtualJoystickDesc hotplug_desc{};
        hotplug_desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        hotplug_desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        hotplug_desc.naxes = SDL_CONTROLLER_AXIS_MAX;
        hotplug_desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        hotplug_desc.vendor_id = 0x2345;
        hotplug_desc.product_id = 0x6789;
        hotplug_desc.name = "Auto hotplug controller";
        const int hotplug_index = SDL_JoystickAttachVirtualEx(&hotplug_desc);
        require(hotplug_index >= 0, "Auto hotplug fixture unavailable");
        SDL_Event hotplug_added{};
        hotplug_added.type = SDL_CONTROLLERDEVICEADDED;
        hotplug_added.cdevice.which = hotplug_index;
        tooie::input::handle_event(hotplug_added);
        require(tooie::input::selected_controller_instance() == automatic_instance,
            "Auto mode dropped or changed the routed controller on hotplug");
        const auto hotplug_instance = SDL_JoystickGetDeviceInstanceID(hotplug_index);
        SDL_JoystickDetachVirtual(hotplug_index);
        SDL_Event hotplug_removed{};
        hotplug_removed.type = SDL_CONTROLLERDEVICEREMOVED;
        hotplug_removed.cdevice.which = hotplug_instance;
        tooie::input::handle_event(hotplug_removed);
        require(tooie::input::get_binding(Action::A, Device::Keyboard).code == SDL_SCANCODE_J,
            "project A default changed");
        require(tooie::input::get_binding(Action::MoveUp, Device::AxisNegative).code == SDL_CONTROLLER_AXIS_LEFTY,
            "left-stick movement is not exposed as a binding");
        require(tooie::input::get_binding(Action::DLeft, Device::Keyboard).code != SDL_SCANCODE_J,
            "D-pad default collides with A");
        require(tooie::input::select_controller(SDL_JoystickInstanceID(virtual_pad)),
            "manual virtual-controller selection failed");
        require(!tooie::input::controller_auto_selection(), "manual selection still reports Auto mode");
        const auto first_info = tooie::input::controllers();
        const auto selected = std::find_if(first_info.begin(), first_info.end(), [](const auto& item) {
            return item.selected;
        });
        require(selected != first_info.end() && !selected->stable_id.empty() &&
            selected->instance == SDL_JoystickInstanceID(virtual_pad),
            "selected controller identity was not retained");
        require(selected->friendly_name == selected->name &&
            tooie::input::selected_friendly_name() == selected->name,
            "fresh controller has no reported-name fallback");
        require(tooie::input::select_controller(-1) && tooie::input::selected_controller_instance() >= 0 &&
            tooie::input::preferred_device_id().empty() && tooie::input::controller_auto_selection(),
            "Auto selection did not clear saved identity");
        require(tooie::input::select_controller(SDL_JoystickInstanceID(virtual_pad)) &&
            !tooie::input::preferred_device_id().empty(), "manual selection did not save stable identity");
        tooie::input::set_selected_controller_type(tooie::input::ControllerType::DualSense);
        tooie::input::set_selected_friendly_name("Blue controller");
        require(tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_A},
            tooie::input::ControllerType::DualSense) == "Cross", "DualSense label missing");
        require(tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_A},
            tooie::input::ControllerType::N64) == "SDL Button 0", "N64 adapter label guesses a button");
        require(tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_START},
            tooie::input::ControllerType::DualSense) == "Options" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_BACK},
            tooie::input::ControllerType::DualSense) == "Create / Share" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER},
            tooie::input::ControllerType::DualSense) == "L1" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_LEFTSTICK},
            tooie::input::ControllerType::DualSense) == "L3" &&
            tooie::input::binding_label_for_type({Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERLEFT},
            tooie::input::ControllerType::DualSense) == "L2 +",
            "DualSense non-face binding labels are generic");
        require(tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_START},
            tooie::input::ControllerType::NintendoPro) == "Plus" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_BACK},
            tooie::input::ControllerType::NintendoPro) == "Minus" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
            tooie::input::ControllerType::NintendoPro) == "R" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_RIGHTSTICK},
            tooie::input::ControllerType::NintendoPro) == "Right Stick Click" &&
            tooie::input::binding_label_for_type({Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT},
            tooie::input::ControllerType::NintendoPro) == "ZR +",
            "Nintendo Pro non-face binding labels are generic");
        require(tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER},
            tooie::input::ControllerType::Steam) == "Left Bumper" &&
            tooie::input::binding_label_for_type({Device::Button, SDL_CONTROLLER_BUTTON_START},
            tooie::input::ControllerType::Xbox) == "Menu" &&
            tooie::input::binding_label_for_type({Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERLEFT},
            tooie::input::ControllerType::N64) == "SDL Axis 4 +",
            "Steam/Xbox/raw adapter labels are generic or misleading");
        require(tooie::input::create_controller_profile("Alternate"), "profile creation failed");
        tooie::input::set_binding(Action::A, {Device::Button, SDL_CONTROLLER_BUTTON_B});
        require(tooie::input::select_controller_profile("Default") &&
            tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_A,
            "profile switch did not restore its own mapping");
        require(tooie::input::select_controller_profile("Alternate") &&
            tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_B,
            "profile switch lost alternate mapping");
        require(tooie::input::rename_controller_profile("Custom") &&
            tooie::input::active_controller_profile() == "Custom", "profile rename failed");
        tooie::input::reset_active_controller_profile();
        require(tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_A,
            "profile reset did not restore controller default");
        require(tooie::input::get_binding(Action::A, Device::Keyboard).code == SDL_SCANCODE_J,
            "controller profile changed keyboard bindings");
        require(tooie::input::create_controller_profile("Disposable"), "disposable profile creation failed");
        require(tooie::input::delete_controller_profile("Disposable") &&
                tooie::input::active_controller_profile() == "Default",
            "deleting the active profile did not select the Default fallback");
        require(tooie::input::delete_controller_profile("Default") &&
                tooie::input::active_controller_profile() == "Custom",
            "deleting Default did not select a remaining profile");
        require(!tooie::input::delete_controller_profile("Custom") &&
                tooie::input::active_controller_profile() == "Custom",
            "deleting the last profile was allowed");
        require(tooie::input::create_controller_profile("Default"),
            "Default could not be recreated after deletion");
        require(tooie::input::select_controller_profile("Custom"),
            "existing profile could not be selected after deletion checks");
        tooie::input::set_binding(Action::B, {Device::Button, SDL_CONTROLLER_BUTTON_X});
        tooie::input::set_binding(Action::CLeft, {Device::Button, SDL_CONTROLLER_BUTTON_X},
            tooie::input::BindingLayer::Modified);
        tooie::input::set_binding(Action::MoveRight, {Device::Button, SDL_CONTROLLER_BUTTON_X},
            tooie::input::BindingLayer::Modified);
        tooie::input::set_modifier_binding({Device::Button, SDL_CONTROLLER_BUTTON_LEFTSHOULDER});
        tooie::input::set_modifier_solo_behavior(tooie::input::ModifierSoloBehavior::ModifierOnly);
        opened = false;
        tooie::input::tick(window, true, false);
        require(SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 1) == 0 &&
                SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 1) == 0,
            "virtual chord press failed");
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0002) != 0 &&
                (tooie::input::snapshot().buttons & 0x4000) == 0 && tooie::input::snapshot().x > 0.5f,
            "modifier chord did not select modified button/movement actions and consume the base action");
        SDL_Event chord_tap{};
        chord_tap.type = SDL_CONTROLLERBUTTONDOWN;
        chord_tap.cbutton.which = SDL_JoystickInstanceID(virtual_pad);
        chord_tap.cbutton.button = SDL_CONTROLLER_BUTTON_X;
        tooie::input::handle_event(chord_tap);
        const auto chord_edges = tooie::input::consume_transient_buttons();
        require((chord_edges & 0x0002) != 0 && (chord_edges & 0x4000) == 0,
            "short modifier chord queued the base face-button action instead of the modified action");
        SDL_Event stale{};
        while (SDL_PollEvent(&stale)) {}
        SDL_Event modifier_down{}; modifier_down.type = SDL_CONTROLLERBUTTONDOWN;
        modifier_down.cbutton.which = SDL_JoystickInstanceID(virtual_pad);
        modifier_down.cbutton.button = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
        SDL_Event face_down{}; face_down.type = SDL_CONTROLLERBUTTONDOWN;
        face_down.cbutton.which = SDL_JoystickInstanceID(virtual_pad);
        face_down.cbutton.button = SDL_CONTROLLER_BUTTON_X;
        SDL_Event face_up = face_down; face_up.type = SDL_CONTROLLERBUTTONUP;
        SDL_Event modifier_up = modifier_down; modifier_up.type = SDL_CONTROLLERBUTTONUP;
        require(SDL_PushEvent(&modifier_down) == 1 && SDL_PushEvent(&face_down) == 1 &&
                SDL_PushEvent(&face_up) == 1 && SDL_PushEvent(&modifier_up) == 1,
            "queued chord tap events were rejected");
        while (SDL_PollEvent(&stale)) tooie::input::handle_event(stale);
        const auto queued_chord_edges = tooie::input::consume_transient_buttons();
        require((queued_chord_edges & 0x0002) != 0 && (queued_chord_edges & 0x4000) == 0,
            "queued chord tap lost the modifier or leaked its base face action after the physical pad returned neutral");
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x4000) == 0,
            "queued chord tap leaked the base action into the first gameplay tick after release");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x4000) == 0 && tooie::input::snapshot().x == 0.0f,
            "releasing the modifier while the face button stayed held triggered its base action");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0);
        SDL_GameControllerUpdate();
        SDL_Event rapid_face_up = face_up;
        SDL_Event rapid_face_down = face_down;
        tooie::input::handle_event(rapid_face_up);
        tooie::input::handle_event(rapid_face_down);
        require((tooie::input::consume_transient_buttons() & 0x4000) != 0,
            "a face-button release and immediate repress stayed suppressed after the modifier was released");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 0);
        tooie::input::tick(window, true, false);
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 1);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x4000) != 0,
            "face button alone did not retain its ordinary action after a chord");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 0);
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0);
        tooie::input::tick(window, true, false);
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 1);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0020) == 0,
            "modifier-only behavior passed through the modifier's ordinary action");
        tooie::input::set_modifier_solo_behavior(tooie::input::ModifierSoloBehavior::PassThrough);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0020) != 0,
            "pass-through modifier behavior swallowed the modifier's ordinary action");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0);
        tooie::input::set_modifier_solo_behavior(tooie::input::ModifierSoloBehavior::ModifierOnly);
        tooie::input::tick(window, true, false);
        require(tooie::input::set_trigger_thresholds(60, 40), "valid trigger hysteresis thresholds were rejected");
        require(saved_strings.at("tooie_input_profiles_v1").find("\"Custom\":[") != std::string::npos &&
                saved_strings.at("tooie_input_profile_extras_v1").find("\"Custom\":{") != std::string::npos,
            "profile extras replaced the Alpha 3 compatible base-profile array schema");
        tooie::input::set_binding(Action::R, {Device::AxisPositive, SDL_CONTROLLER_AXIS_TRIGGERRIGHT});
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -10000);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0010) == 0,
            "trigger crossed the configured press threshold too early");
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 22000);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0010) != 0,
            "trigger did not activate above its configured press threshold");
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 17000);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0010) != 0,
            "trigger did not retain its state between press and release thresholds");
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -20000);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0010) == 0,
            "trigger did not release below its configured release threshold");
        saved_bools["tooie_analog_camera_enabled"] = true;
        tooie::input::set_binding(Action::CRight, {Device::Button, SDL_CONTROLLER_BUTTON_X});
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 1);
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_RIGHTX, 25000);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0001) != 0 && tooie::input::snapshot().right_x > 0.5f,
            "analog camera suppressed a face-button C binding whose number matches a right-stick axis");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_X, 0);
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0001) == 0,
            "analog camera right stick also emitted its default C-right axis binding");
        saved_bools["tooie_analog_camera_enabled"] = false;
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x0001) != 0,
            "right-stick C binding did not return when analog camera was disabled");
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_RIGHTX, 0);
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
        tooie::input::tick(window, true, false);
        const int duplicate = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
            SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
        require(duplicate >= 0, "second virtual controller unavailable");
        auto* duplicate_pad = SDL_JoystickOpen(duplicate);
        require(duplicate_pad != nullptr, "second virtual joystick open failed");
        SDL_Event added{};
        added.type = SDL_CONTROLLERDEVICEADDED;
        added.cdevice.which = duplicate;
        tooie::input::handle_event(added);
        require(tooie::input::select_controller(SDL_JoystickInstanceID(duplicate_pad)),
            "duplicate controller manual selection failed");
        tooie::input::set_binding(Action::A, {Device::Button, SDL_CONTROLLER_BUTTON_Y});
        require(tooie::input::select_controller(SDL_JoystickInstanceID(virtual_pad)) &&
            tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_A,
            "indistinguishable devices shared live mappings");
        tooie::input::begin_capture(Action::B, Device::Button);
        tooie::input::tick(window, false, true);
        SDL_Event foreign_button{};
        foreign_button.type = SDL_CONTROLLERBUTTONDOWN;
        foreign_button.cbutton.which = SDL_JoystickInstanceID(duplicate_pad);
        foreign_button.cbutton.button = SDL_CONTROLLER_BUTTON_Y;
        tooie::input::handle_event(foreign_button);
        require(tooie::input::capture_active(), "another controller stole binding capture");
        tooie::input::cancel_capture();
        tooie::input::tick(window, false, true);
        SDL_Delay(270);
        tooie::input::tick(window, false, true);
        const auto device_index = [](SDL_JoystickID id) {
            for (int i = 0; i < SDL_NumJoysticks(); ++i)
                if (SDL_JoystickGetDeviceInstanceID(i) == id) return i;
            return -1;
        };
        SDL_JoystickClose(duplicate_pad);
        const int remove_index = device_index(foreign_button.cbutton.which);
        require(remove_index >= 0 && SDL_JoystickDetachVirtual(remove_index) == 0,
            "could not detach the duplicate virtual controller");
        SDL_Event duplicate_removed{};
        duplicate_removed.type = SDL_CONTROLLERDEVICEREMOVED;
        duplicate_removed.cdevice.which = foreign_button.cbutton.which;
        tooie::input::handle_event(duplicate_removed);
        require(tooie::input::select_controller(SDL_JoystickInstanceID(virtual_pad)),
            "unique controller selection after duplicate removal failed");
        SDL_Event selected_removed{};
        selected_removed.type = SDL_CONTROLLERDEVICEREMOVED;
        selected_removed.cdevice.which = SDL_JoystickInstanceID(virtual_pad);
        tooie::input::handle_event(selected_removed);
        require(tooie::input::selected_controller_instance() == -1,
            "removed selected device remained routed");
        const int reconnect_index = device_index(selected_removed.cdevice.which);
        require(reconnect_index >= 0, "selected virtual device was not available to reconnect");
        SDL_Event selected_added{};
        selected_added.type = SDL_CONTROLLERDEVICEADDED;
        selected_added.cdevice.which = reconnect_index;
        tooie::input::handle_event(selected_added);
        require(tooie::input::selected_controller_instance() == SDL_JoystickInstanceID(virtual_pad),
            "unique preferred device did not restore after reconnect");

        tooie::input::begin_capture(Action::A, Device::Keyboard);
        tooie::input::handle_event(key_event(SDL_KEYDOWN, SDL_SCANCODE_P));
        require(tooie::input::capture_active(),
            "capture accepted the input that opened it before neutral arming");
        tooie::input::tick(window, false, true);
        require(tooie::input::capture_active() && !tooie::input::capture_status().arming &&
            tooie::input::get_binding(Action::A, Device::Keyboard).code != SDL_SCANCODE_P,
            "Unarmed key was committed after neutral input");
        tooie::input::handle_event(key_event(SDL_KEYDOWN, SDL_SCANCODE_P));
        require(!tooie::input::capture_active() &&
                tooie::input::get_binding(Action::A, Device::Keyboard).code == SDL_SCANCODE_P,
            "keyboard remap capture failed");
        require(tooie::input::input_suppressed(), "capture released navigation before cooldown");
        tooie::input::tick(window, false, true);
        SDL_Delay(270);
        tooie::input::tick(window, false, true);
        require(!tooie::input::input_suppressed(), "capture did not release after neutral cooldown");
        opened = false;
        tooie::input::tick(window, true, false);
        SDL_Event pending{};
        while (SDL_PollEvent(&pending)) {} // Discard setup/hotplug events.
        auto down = key_event(SDL_KEYDOWN, SDL_SCANCODE_P);
        auto up = key_event(SDL_KEYUP, SDL_SCANCODE_P);
        require(SDL_PushEvent(&down) == 1 && SDL_PushEvent(&up) == 1,
            "SDL event queue rejected the key tap");
        while (SDL_PollEvent(&pending)) tooie::input::handle_event(pending);
        tooie::input::tick(window, true, false);
        require((tooie::input::consume_transient_buttons() & 0x8000) != 0,
            "short remapped A tap was lost before guest input");
        require(tooie::input::consume_transient_buttons() == 0, "tap was delivered more than once");

        opened = true;
        tooie::input::tick(window, true, true);
        tooie::input::handle_event(key_event(SDL_KEYDOWN, SDL_SCANCODE_P));
        require(tooie::input::consume_transient_buttons() == 0 &&
                tooie::input::snapshot().buttons == 0, "menu leaked gameplay key input");

        require(SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_A, 1) == 0,
            "virtual controller button press failed");
        tooie::input::tick(window, true, true);
        opened = false;
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x8000) == 0,
            "held menu button leaked into gameplay on close");
        require(SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_A, 0) == 0,
            "virtual controller button release failed");
        tooie::input::tick(window, true, false);
        require(SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_A, 1) == 0,
            "second controller press failed");
        tooie::input::tick(window, true, false);
        require((tooie::input::snapshot().buttons & 0x8000) != 0,
            "fresh controller press was suppressed after release");
        SDL_JoystickSetVirtualButton(virtual_pad, SDL_CONTROLLER_BUTTON_A, 0);

        require(SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_LEFTY, -22000) == 0,
            "virtual left stick update failed");
        tooie::input::tick(window, true, false);
        require(tooie::input::snapshot().y > 0.5f, "left-stick up has wrong N64 sign or magnitude");
        SDL_JoystickSetVirtualAxis(virtual_pad, SDL_CONTROLLER_AXIS_LEFTY, 0);
        tooie::input::tick(window, true, false);

        opened = true;
        tooie::input::begin_capture(Action::B, Device::Button);
        tooie::input::tick(window, false, true);
        SDL_Event axis_event{};
        axis_event.type = SDL_CONTROLLERAXISMOTION;
        axis_event.caxis.which = SDL_JoystickInstanceID(virtual_pad);
        axis_event.caxis.axis = SDL_CONTROLLER_AXIS_RIGHTX;
        axis_event.caxis.value = 25000;
        tooie::input::handle_event(axis_event);
        require(!tooie::input::capture_active() &&
                tooie::input::get_binding(Action::B, Device::AxisPositive).code == SDL_CONTROLLER_AXIS_RIGHTX,
            "controller axis remap capture failed");

        tooie::input::shutdown();
        tooie::input::initialize_settings(std::filesystem::temp_directory_path() / "tooie-input-no-legacy");
        require(tooie::input::select_controller(SDL_JoystickInstanceID(virtual_pad)),
            "selected virtual device was not available after restart");
        require(tooie::input::selected_controller_type() == tooie::input::ControllerType::DualSense &&
            tooie::input::selected_friendly_name() == "Blue controller" &&
            tooie::input::active_controller_profile() == "Custom",
            "controller type/name/profile did not survive settings reload");
        require(tooie::input::get_binding(Action::A, Device::Keyboard).code == SDL_SCANCODE_P,
            "keyboard binding did not survive settings reload");
        require(tooie::input::get_binding(Action::CLeft, Device::Button,
                    tooie::input::BindingLayer::Modified).code == SDL_CONTROLLER_BUTTON_X &&
                tooie::input::get_modifier_binding().code == SDL_CONTROLLER_BUTTON_LEFTSHOULDER &&
                tooie::input::get_modifier_solo_behavior() == tooie::input::ModifierSoloBehavior::ModifierOnly &&
                tooie::input::get_trigger_thresholds() == std::pair<int, int>{60, 40},
            "modified bindings or modifier/threshold settings did not survive settings reload");
        tooie::input::set_binding(Action::A, {Device::Button, SDL_CONTROLLER_BUTTON_Y});
        tooie::input::shutdown();
        SDL_VirtualJoystickDesc fresh_desc{};
        fresh_desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        fresh_desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        fresh_desc.naxes = SDL_CONTROLLER_AXIS_MAX;
        fresh_desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        fresh_desc.vendor_id = 0x4321;
        fresh_desc.product_id = 0x8765;
        fresh_desc.name = "Fresh identity controller";
        const int fresh_index = SDL_JoystickAttachVirtualEx(&fresh_desc);
        require(fresh_index >= 0, "fresh identity virtual controller unavailable");
        auto* fresh_pad = SDL_JoystickOpen(fresh_index);
        require(fresh_pad != nullptr, "fresh identity joystick open failed");
        tooie::input::initialize_settings(std::filesystem::temp_directory_path() / "tooie-input-no-legacy");
        require(tooie::input::select_controller(SDL_JoystickInstanceID(fresh_pad)),
            "fresh identity controller selection failed");
        require(tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_A,
            "new device inherited another controller's global binding");
        run_profile_preservation_checks(SDL_JoystickInstanceID(fresh_pad));
        tooie::input::shutdown();
        SDL_JoystickClose(fresh_pad);
        SDL_JoystickDetachVirtual(fresh_index);
        SDL_JoystickClose(virtual_pad);
        SDL_JoystickDetachVirtual(device);
        saved_strings.clear(); saved_ints.clear(); saved_bools.clear();
        LegacyFixture legacy;
        SDL_VirtualJoystickDesc desc{};
        desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        desc.naxes = SDL_CONTROLLER_AXIS_MAX;
        desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        desc.vendor_id = 0x1234;
        desc.product_id = 0x5678;
        desc.name = "Legacy fixture controller";
        const int legacy_index = SDL_JoystickAttachVirtualEx(&desc);
        require(legacy_index >= 0, "legacy fixture virtual controller unavailable");
        auto* legacy_pad = SDL_JoystickOpen(legacy_index);
        require(legacy_pad != nullptr, "legacy fixture joystick open failed");
        SDL_VirtualJoystickDesc second_desc=desc;
        second_desc.vendor_id=0x4322;
        second_desc.product_id=0x8766;
        second_desc.name="Second legacy controller";
        const int second_index=SDL_JoystickAttachVirtualEx(&second_desc);
        require(second_index>=0,"second legacy controller unavailable");
        auto* second_pad=SDL_JoystickOpen(second_index);
        require(second_pad!=nullptr,"second legacy joystick open failed");
        Uint16 first_vendor=0,first_product=0,first_version=0,first_crc=0;
        Uint16 second_vendor=0,second_product=0,second_version=0,second_crc=0;
        SDL_GetJoystickGUIDInfo(SDL_JoystickGetGUID(legacy_pad),&first_vendor,&first_product,&first_version,&first_crc);
        SDL_GetJoystickGUIDInfo(SDL_JoystickGetGUID(second_pad),&second_vendor,&second_product,&second_version,&second_crc);
        {
            std::ofstream output(legacy.root/"controls.json",std::ios::trunc);
            output << R"({"profiles":[{"key":"controller_sp","mappings":{"A":[{"input_type":3,"input_id":2}]}},{"key":"aardvark","mappings":{"A":[{"input_type":3,"input_id":3}]}},{"key":"second","mappings":{"A":[{"input_type":3,"input_id":4}]}}],"controllers":[{"guid":{"serial":"","vendor":)"
                << first_vendor << R"(,"product":)" << first_product << R"(,"version":)" << first_version
                << R"(,"crc16":)" << first_crc << R"(},"profile":"aardvark"},{"guid":{"serial":"","vendor":)"
                << second_vendor << R"(,"product":)" << second_product << R"(,"version":)" << second_version
                << R"(,"crc16":)" << second_crc << R"(},"profile":"second"}]})";
            require(bool(output),"assigned legacy fixture write failed");
        }
        // Current ImGui settings are newer than controls.json and must seed the
        // migrated Default profile; legacy named profiles remain available.
        saved_ints["input.a.1.0"] = SDL_CONTROLLER_BUTTON_B;
        saved_strings["tooie_preferred_controller_guid"] = "SERIAL__VID_"+
            std::to_string(first_vendor)+"_PID_"+std::to_string(first_product)+"_VERSION_"+
            std::to_string(first_version)+"_CRC16_"+std::to_string(first_crc);
        tooie::input::initialize_settings(legacy.root);
        require(tooie::input::select_controller(SDL_JoystickInstanceID(legacy_pad)),
            "legacy fixture controller selection failed");
        require(tooie::input::active_controller_profile() == "Default" &&
            tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_B,
            "newer ImGui mapping was replaced by stale legacy Default mapping");
        const auto legacy_profiles = tooie::input::controller_profiles();
        require(std::find(legacy_profiles.begin(), legacy_profiles.end(), "aardvark") != legacy_profiles.end() &&
            tooie::input::select_controller_profile("aardvark") &&
            tooie::input::get_binding(Action::A, Device::Button).code == SDL_CONTROLLER_BUTTON_Y,
            "named legacy mapping was not retained for explicit selection");
        require(tooie::input::select_controller(SDL_JoystickInstanceID(second_pad)) &&
            tooie::input::get_binding(Action::A,Device::Button).code==SDL_CONTROLLER_BUTTON_BACK,
            "another device inherited the preferred controller's migrated mapping");
        tooie::input::shutdown();
        SDL_JoystickClose(second_pad);
        SDL_JoystickDetachVirtual(second_index);
        SDL_JoystickClose(legacy_pad);
        SDL_JoystickDetachVirtual(legacy_index);
        saved_strings["tooie_preferred_controller_id"] = "";
        saved_strings["tooie_preferred_controller_guid"] = "";
        saved_bools["tooie_controller_auto"] = false;
        tooie::input::initialize_settings(std::filesystem::temp_directory_path() / "tooie-input-no-legacy");
        require(!tooie::input::controller_auto_selection() &&
            tooie::input::selected_controller_instance() == -1,
            "manual-required selection is falsely reported or routed as Auto");
        tooie::input::shutdown();
        ordinary_camera_checks(window);
        SDL_DestroyWindow(window);
        SDL_Quit();
        std::cout << "frontend input bridge checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "frontend input bridge check failed: " << error.what() << '\n';
        return 1;
    }
}
