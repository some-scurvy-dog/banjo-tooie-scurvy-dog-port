#pragma once
#include <algorithm>
#include <string_view>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// Banjo-Tooie: Scurvy Dog Port player startup (BASELINE_PLAYER only): owned profile,
// ROM picker, one-time copy of an older ordinary save, user log and readable
// failures.
namespace baseline::player {
// Player-readable UTF-8 text.
struct Failure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Arguments {
    std::filesystem::path profile, rom, import_save;
    std::filesystem::path launcher_data; // Direct shortcuts carry the managed root in their arguments.
    bool check_rom = false; // RecompLauncher setup, before any profile or device access.
    bool managed_play = false; // Ordinary RecompLauncher start. Never enables QA controls.
    std::filesystem::path return_root; // Internal handoff, never selects a root by itself.
    std::string return_identity;
    std::filesystem::path input_script;              // QA only, bounded by explicit seconds.
    std::filesystem::path state_mod;              // Trusted QA sample supplied for this launch only.
    std::string game_test;                           // QA case evaluated on actual player updates.
    int game_rate = -1;                              // Optional transient player output rate.
    bool game_trot_toggle = false;
    bool game_details = false; // QA only, asks the SDL owner at the first measured action.
    bool game_hidden = false; // Windows only, fresh QA profile. Explicit DISPLAY2 is optional.
    unsigned seconds = 0;                           // 0 runs until Quit.
    bool report_at_script_end = false;              // QA only: one existing issue report on actual script completion.
    bool qa = false;
    // QA only: an explicit graphics API for a measured control run. Default keeps the player's
    // existing API selection; nothing is stored in the profile.
    enum class Api { Default, Vulkan, D3D12 } api = Api::Default;
};
// No arguments for the launcher. --check-rom=FILE for setup, --play-rom=FILE for managed play.
// QA: --profile-dir FOLDER [--rom FILE] [--import-save FILE]
// [--seconds 1..900 [--input-script FILE [--state-mod FILE] [--game-test CASE [--game-rate original|display]
// [--game-trot toggle] [--game-details yes]] [--game-window hidden] [--report-at-script-end yes]]] [--api vulkan|d3d12].
// Without --game-test, hidden mode is for a new file with an explicit ROM and plain script.
namespace detail {
template <class String>
bool is(const String& text, std::string_view ascii) {
    return text.size() == ascii.size() && std::equal(ascii.begin(), ascii.end(), text.begin(),
        [](char a, typename String::value_type b) { return typename String::value_type(a) == b; });
}
// --seconds value: one to three ASCII digits naming 1..900; nullopt otherwise.
template <class String>
std::optional<unsigned> seconds_value(const String& value) {
    if (value.empty() || value.size() > 3) return std::nullopt;
    unsigned seconds = 0;
    for (const auto c : value) {
        if (c < '0' || c > '9') return std::nullopt;
        seconds = seconds * 10 + unsigned(c - '0');
    }
    if (seconds < 1 || seconds > 900) return std::nullopt;
    return seconds;
}
// One QA grammar for both native argument encodings; values become paths unconverted.
template <class String>
Arguments parse_arguments(const std::vector<String>& arguments) {
    Arguments result;
    if (arguments.empty()) return result;
    const auto usage_failure = [] {
        return Failure("Usage: BanjoTooieScurvyDogPort [--check-rom=FILE | --play-rom=FILE [--launcher-data=FOLDER] | --profile-dir FOLDER [--rom FILE] [--import-save FILE] "
            "[--seconds 1..900 [--input-script FILE [--state-mod FILE] [--game-test CASE [--game-rate original|display] "
            "[--game-trot toggle] [--game-details yes]] [--game-window hidden] [--report-at-script-end yes]]] [--api vulkan|d3d12]]");
    };
    constexpr std::string_view check_prefix = "--check-rom=";
    constexpr std::string_view play_prefix = "--play-rom=";
    result.check_rom = is(arguments.front().substr(0, check_prefix.size()), check_prefix);
    result.managed_play = is(arguments.front().substr(0, play_prefix.size()), play_prefix);
    if (result.check_rom || result.managed_play) {
        const auto prefix = result.check_rom ? check_prefix : play_prefix;
        if (arguments.front().size() == prefix.size()) throw usage_failure();
        result.rom = arguments.front().substr(prefix.size());
        if (arguments.size() != 1) {
            constexpr std::string_view folder = "--launcher-data=";
            if (!result.managed_play || arguments.size() != 2 ||
                !is(arguments[1].substr(0, folder.size()), folder)) throw usage_failure();
            result.launcher_data = arguments[1].substr(folder.size());
            if (!result.launcher_data.is_absolute()) throw Failure("--launcher-data requires an absolute path.");
        }
        return result;
    }
    const bool managed_return = is(arguments.front(), "--return-managed-profile");
    if (managed_return || is(arguments.front(), "--return-profile")) {
        if (arguments.size() != 3 || arguments[2].empty()) throw usage_failure();
        result.return_root = arguments[1];
        if (!result.return_root.is_absolute()) throw usage_failure();
        for (const auto c : arguments[2]) {
            if (!(c == '-' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z'))) throw usage_failure();
            result.return_identity += static_cast<char>(c);
        }
        if (managed_return) {
            // Shortcuts may supply the managed folder only on the command line.
            // A return still has to match the original marker under lock.
            result.launcher_data = result.return_root;
            result.managed_play = true;
        }
        return result;
    }
    bool seconds_seen = false;
    for (std::size_t i = 0; i < arguments.size(); i += 2) {
        const bool value_missing = i + 1 == arguments.size();
        if (value_missing) throw usage_failure();
        const auto& name = arguments[i];
        const auto& value = arguments[i + 1];
        // A path option is accepted once, and only with a non-empty value.
        const auto set_path_once = [&](std::filesystem::path& slot) {
            if (!slot.empty() || value.empty()) throw usage_failure();
            slot = value;
        };
        if (is(name, "--profile-dir")) set_path_once(result.profile);
        else if (is(name, "--rom")) set_path_once(result.rom);
        else if (is(name, "--import-save")) set_path_once(result.import_save);
        else if (is(name, "--input-script")) set_path_once(result.input_script);
        else if (is(name, "--state-mod")) set_path_once(result.state_mod);
        else if (is(name, "--game-test")) {
            if (!result.game_test.empty()) throw usage_failure();
            for (const auto* kind : {"observe", "neutral", "jump", "walk", "flip", "trot", "buster", "orbit", "zoom", "egg", "crouch", "roundtrip"}) {
                if (is(value, kind)) result.game_test = kind;
            }
            if (result.game_test.empty()) throw Failure("Unknown --game-test case.");
        } else if (is(name, "--game-rate")) {
            if (result.game_rate != -1) throw usage_failure();
            if (is(value, "original")) result.game_rate = 1;
            else if (is(value, "display")) result.game_rate = 2;
            else throw Failure("--game-rate must be original or display.");
        } else if (is(name, "--game-trot")) {
            if (result.game_trot_toggle || !is(value, "toggle")) throw usage_failure();
            result.game_trot_toggle = true;
        } else if (is(name, "--game-details")) {
            if (result.game_details || !is(value, "yes")) throw usage_failure();
            result.game_details = true;
        } else if (is(name, "--game-window")) {
#ifdef _WIN32
            if (result.game_hidden || !is(value, "hidden")) throw usage_failure();
            result.game_hidden = true;
#else
            throw Failure("Hidden game tests require Windows.");
#endif
        } else if (is(name, "--seconds")) {
            if (seconds_seen) throw usage_failure();
            seconds_seen = true;
            const auto seconds = seconds_value(value);
            if (!seconds) throw Failure("--seconds must be 1..900");
            result.seconds = *seconds;
        } else if (is(name, "--report-at-script-end")) {
            if (result.report_at_script_end || !is(value, "yes")) throw Failure("--report-at-script-end takes the value yes, once.");
            result.report_at_script_end = true;
        } else if (is(name, "--api")) {
            const bool api_already_chosen = result.api != Arguments::Api::Default;
            if (api_already_chosen) throw usage_failure();
            if (is(value, "vulkan")) result.api = Arguments::Api::Vulkan;
            else if (is(value, "d3d12")) result.api = Arguments::Api::D3D12;
            else throw Failure("--api must be vulkan or d3d12");
        } else throw usage_failure();
    }
    if (result.profile.empty())
        throw Failure("QA options require --profile-dir; start without arguments for normal play.");
    // An input script owns port 0 only for a bounded QA run.
    if (!result.input_script.empty() && result.seconds == 0)
        throw Failure("--input-script requires an explicit --seconds bound.");
    if (!result.state_mod.empty() && result.input_script.empty())
        throw Failure("--state-mod requires --input-script.");
    // The script-end report belongs to a bounded input script only.
    if (result.report_at_script_end && result.input_script.empty())
        throw Failure("--report-at-script-end requires --input-script.");
    if (!result.game_test.empty() && (result.input_script.empty() || result.rom.empty() || result.import_save.empty()))
        throw Failure("--game-test needs --input-script, --rom and --import-save.");
    if (result.game_details && (result.game_hidden || result.game_test.empty() || result.game_test == "observe"))
        throw Failure("--game-details needs a visible measured route.");
    if (result.game_hidden && result.game_test.empty() &&
        (result.rom.empty() || result.input_script.empty() || !result.import_save.empty() ||
         !result.state_mod.empty() || result.report_at_script_end))
        throw Failure("Hidden new-file QA needs --rom and a bounded input script without save, mod or report options.");
    if (result.game_test.empty() && (result.game_rate != -1 || result.game_trot_toggle))
        throw Failure("Game test settings require --game-test.");
    result.qa = true;
    return result;
}
}
#ifdef _WIN32
// Look before parsing. A missing option value can put the pair at an odd index.
inline bool hidden_window_requested(const std::vector<std::wstring>& args) noexcept {
    for (size_t i = 0; i + 1 < args.size(); ++i) {
        if (args[i] == L"--game-window" && args[i + 1] == L"hidden") return true;
    }
    return false;
}

inline Arguments parse_arguments(const std::vector<std::wstring>& arguments) { return detail::parse_arguments(arguments); }
// Wide command line without the executable; Unicode paths survive.
std::vector<std::wstring> command_line();
#else
// Native argv bytes without the executable; paths are never transcoded.
inline Arguments parse_arguments(const std::vector<std::string>& arguments) { return detail::parse_arguments(arguments); }
std::vector<std::string> command_line(int argc, char** argv);
#endif

// Compatibility identifier: the Alpha 4 marker name and bytes, so existing
// explicit --profile-dir profiles and migrated profiles stay valid.
inline constexpr wchar_t marker_name[] = L".encore-profile";
inline constexpr char marker_text[] = "Banjo-Tooie: Encore profile v1\n";
// Unchanged runtime identity: saves/<game_id>.bin, 16 Kbit EEPROM.
inline constexpr wchar_t save_name[] = L"bt.n64.us.1.0.bin";
inline constexpr std::uintmax_t save_bytes = 2048;
inline constexpr wchar_t import_record_name[] = L"save-import.txt";

std::filesystem::path default_profile_root();  // %LOCALAPPDATA%\BanjoTooieScurvyDogPort
std::filesystem::path previous_profile_root(); // %LOCALAPPDATA%\BanjoTooieEncore (Alpha 4); only ever read.
std::filesystem::path legacy_save_path();      // Earlier alpha default save; only ever read.

enum class Location { Default, Qa, Managed, Portable };
struct ProfileLocation {
    Location kind;
    std::filesystem::path root;
};
std::optional<std::filesystem::path> managed_data_path();
ProfileLocation choose_location(const Arguments& arguments, const std::filesystem::path& executable,
    const std::optional<std::filesystem::path>& managed);

// A marked profile is held exclusively. Only a verified portable marker
// or an explicitly managed restore may authorize an unmarked nonempty root.
class Profile {
public:
    static Profile acquire(const std::filesystem::path& root, Location kind = Location::Default,
        const std::string& return_identity = {});
    Profile(Profile&& other) noexcept;
    Profile& operator=(Profile&&) = delete;
    ~Profile();
    const std::filesystem::path& root() const noexcept { return root_; }
    const std::string& identity() const noexcept { return identity_; }
#ifdef _WIN32
    const std::filesystem::path& storage() const noexcept { return root_; }
private:
    Profile(std::filesystem::path root, void* handle) : root_(std::move(root)), handle_(handle) {}
    std::filesystem::path root_;
    void* handle_ = nullptr;
#else
    const std::filesystem::path& storage() const noexcept { return storage_; }
private:
    Profile(std::filesystem::path root, int directory, std::filesystem::path storage);
    std::filesystem::path root_, storage_;
    int directory_ = -1;
#endif
    std::string identity_;
};

// Called only after the runtime, settings, pack and report writers finish.
void return_to_launcher(std::optional<Profile>& profile,
    const std::function<void(const std::filesystem::path&, const std::string&)>& launch);

// Normal play's one-time copy of the previous default profile, made before the
// destination is acquired. Any existing destination wins unchanged, and a
// missing, unmarked or linked source is left alone. Otherwise the source stays
// locked and is only read while its save, save backup, settings, stored ROM
// and import record are verified into a new sibling folder owned by this
// attempt. That folder is marked last and renamed to the absent destination.
// A source in use, or any failure, throws a Failure; a failed attempt keeps
// its folder, unused, and names it.
struct Migration {
    enum Outcome { DestinationExists, SourceMissing, SourceUnrecognized, Migrated } outcome;
    std::string note; // One log line, written once the profile log is open.
};
Migration migrate_profile(const std::filesystem::path& previous, const std::filesystem::path& destination);

enum class ImportResult { Imported, SourceMissing, WrongSize, DestinationNotEmpty };
// Copies one ordinary save into a profile whose saves folder is absent or
// empty. The source is only read and is held against writers until the copy
// verifies; an existing destination is never replaced.
ImportResult import_save(const std::filesystem::path& source, const std::filesystem::path& root);
// One explicit consent per profile, only while it has no saves; the answer is recorded.
bool offer_import(const std::filesystem::path& source, const std::filesystem::path& root,
    const std::function<bool(const std::filesystem::path&)>& ask);
// Confirm the locked selection again at Play. Only an explicit QA copy or
// the default profile's accepted one-time offer may change that selection.
void prepare_saves(const Arguments& arguments, const std::filesystem::path& root, Location kind);

namespace detail {
void check_initial_files(const std::filesystem::path& root, Location kind);
void check_owned_files(const std::filesystem::path& root, Location kind);
void forget_save(const std::filesystem::path& root) noexcept;
bool import_requested_save(const Arguments& arguments, const std::filesystem::path& root);
std::string location_name(Location kind);
}

// Appends stdout/stderr to <profile>\player.log, keeping one previous log.
// Before opening logs, reject a direct input that the profile itself owns.
void check_direct_rom(const std::filesystem::path& input, const std::filesystem::path& root);
void open_log(const std::filesystem::path& root);
void close_log() noexcept;
std::optional<std::filesystem::path> pick_rom(); // Empty when cancelled.
std::optional<std::filesystem::path> pick_texture_pack();
void show_mods_folder(const std::filesystem::path& folder);
bool ask_retry(const std::string& text);
// QA only, once and before any runtime thread: later errors go to the log, never a dialog.
void set_log_only_errors() noexcept;
// Adds the log location; returns whether a dialog was shown.
bool show_error(const std::string& text) noexcept;
std::string utf8(const std::filesystem::path& path);
}
