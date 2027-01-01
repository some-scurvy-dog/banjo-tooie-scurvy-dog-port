// Shared player storage policy. Windows owns the exclusive marker, Linux the
// directory lock. Keep all game file interpretation on the guest side.
#include "player_startup.hpp"
#include "save_persistence.hpp"
#include <json/json.hpp>
#include <cstring>
#include <fstream>
#include <system_error>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace baseline::player {
namespace fs = std::filesystem;
namespace saves = tooie::save_persistence;
namespace {
// Do not follow a link to a different profile or overwrite a file shared
// with another name. In particular, a dangling link is never "absent".
bool present(const fs::path& path, bool directory = false) {
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    if (error == std::errc::no_such_file_or_directory || (!error && !fs::exists(status))) return false;
    if (error) throw Failure("Cannot inspect " + utf8(path) + " (" + error.message() + ").");
#ifdef _WIN32
    const auto attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
        throw Failure("This profile location is inaccessible or redirected: " + utf8(path));
#endif
    if (directory) {
        if (!fs::is_directory(status)) throw Failure("Expected an ordinary folder at " + utf8(path));
    } else if (!fs::is_regular_file(status) || fs::hard_link_count(path, error) != 1 || error) {
        throw Failure("Expected a separate ordinary file at " + utf8(path));
    }
    return true;
}

bool portable_marker(const fs::path& root) {
    const auto marker = root / "portable.txt";
    if (!present(marker)) return false;
    std::ifstream input(marker, std::ios::binary);
    if (!input) throw Failure("Cannot read the portable marker at " + utf8(marker));
    return true; // Its presence selects portable mode. Empty files are fine.
}

constexpr const char* owned_files[] = {
    "general.json", "graphics.json", "sound.json", "tooie_tools.json", "controls.json",
    "tooie_imgui.json", "tooie_imgui.json.bak", "tooie_imgui.json.tmp", "tooie_imgui.json.bak.tmp",
    "player.log", "player-previous.log", "save-import.txt", "save-import.partial",
    "bt.n64.us.1.0.z64", "bt.n64.us.1.0.z64.new", "mods.json", "mods.json.bak", "mods.json.temp", "mods.json.bak.temp"
};
constexpr const char* owned_folders[] = {"saves", "mods", "mod_config", "rt64", "cache"};

void check_managed_settings(const fs::path& file) {
    if (!present(file)) return;
    std::ifstream input(file, std::ios::binary);
    if (!input) throw Failure("Cannot read the restored settings at " + utf8(file));
    const auto settings = nlohmann::json::parse(input, nullptr, false);
    if (!settings.is_object() || input.bad())
        throw Failure("Expected a complete settings object at " + utf8(file));
    const auto require_number = [&](const char* name, int first, int last) {
        auto value = settings.find(name);
        if (value == settings.end()) return;
        if (!value->is_number_integer() || *value < first || *value > last)
            throw Failure("Invalid launcher setting " + std::string(name) + " in " + utf8(file));
    };
    require_number("baseline_resolution", 1, 8);
    require_number("baseline_fullscreen", 0, 1);
}

struct SaveFiles {
    std::optional<saves::SaveImage> primary;
    std::optional<saves::SaveImage> backup;
    bool operator==(const SaveFiles&) const = default;
};

std::optional<saves::SaveImage> read_save(const fs::path& file) {
    if (!present(file)) return std::nullopt;
    saves::SaveImage bytes{};
    static_assert(save_bytes == bytes.size());
    std::ifstream input(file, std::ios::binary);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) ||
        input.peek() != std::char_traits<char>::eof() || input.bad())
        throw Failure("Cannot read a complete 2,048-byte save at " + utf8(file) +
            ". Check the save and its backup before starting again.");
    return bytes;
}

SaveFiles select_save(const fs::path& root) {
    const auto folder = root / "saves";
    if (!present(folder, true)) return {};
    auto primary = read_save(folder / save_name);
    auto backup = read_save(folder / "bt.n64.us.1.0.bin.bak");
    for (const char* file : {"bt.n64.us.1.0.bin.temp", "bt.n64.us.1.0.bin.bak.temp"}) {
        if (present(folder / file))
            throw Failure("An unfinished save exists at " + utf8(folder / file) +
                ". Preserve the files and check which copy to keep before playing.");
    }
    return {primary, backup};
}

fs::path selected_root;
SaveFiles selected_files;

SaveFiles verify_save(const fs::path& root) {
    if (!saves::expected_save_set || root != selected_root)
        throw Failure("The player does not own the selected save folder.");
    const auto selected = select_save(root);
    if (selected != selected_files)
        throw Failure("The selected save changed after startup. Close the player and check the save folder.");
    return selected;
}

// PI calls this once, before the saver and guest start. Copy the exact bytes
// just verified, without a second open that could silently load a blank save.
void read_initial_save(const fs::path& path, std::span<char> output) {
    if (path != selected_root / "saves" / save_name || output.size() != save_bytes)
        throw Failure("The runtime requested a different save location or size.");
    const auto selected = verify_save(selected_root);
    const auto& image = selected.primary ? selected.primary : selected.backup;
    if (image) {
        std::memcpy(output.data(), image->data(), output.size());
        return;
    }
    // Preserve PI's first-run directory creation. A restored save that went
    // missing never reaches this branch.
    if (!fs::create_directory(path.parent_path())) verify_save(selected_root);
    std::fill(output.begin(), output.end(), 0);
}

void remember(const fs::path& root, const SaveFiles& selection) {
    selected_root = root;
    selected_files = selection;
    saves::read_initial_save = read_initial_save;
    saves::expected_save_set = true;
}

void check_resume(const Arguments& arguments, const ProfileLocation& location) {
    if (arguments.return_identity.empty()) return;
    if (location.root != arguments.return_root ||
        !arguments.return_identity.starts_with(detail::location_name(location.kind) + "-"))
        throw Failure("The profile location changed while returning to the launcher. "
            "Check the data folder and portable.txt before restarting.");
}
}

std::string detail::location_name(Location kind) {
    switch (kind) {
    case Location::Default: return "default";
    case Location::Portable: return "portable";
    case Location::Managed: return "managed";
    case Location::Qa: return "qa";
    }
    throw Failure("Unrecognized profile location.");
}

ProfileLocation choose_location(const Arguments& arguments, const fs::path& executable,
        const std::optional<fs::path>& managed) {
    if (arguments.qa) return {Location::Qa, arguments.profile};
    ProfileLocation location;
    if (managed || !arguments.launcher_data.empty()) {
        // Normal Play passes the folder in the environment. A direct shortcut
        // has only its arguments. Never silently select a different save root.
        if (managed && !managed->is_absolute())
            throw Failure("RECOMPLAUNCHER_DATA must name an absolute data folder.");
        // Profile::root() on return no longer has a trailing separator.
        const auto folder = [](const fs::path& path) {
            const auto normal = path.lexically_normal();
            return normal.has_filename() ? normal : normal.parent_path();
        };
        if (managed && !arguments.launcher_data.empty() &&
            folder(*managed) != folder(arguments.launcher_data))
            throw Failure("--launcher-data and RECOMPLAUNCHER_DATA specify different folders.");
        location = {Location::Managed, folder(managed.value_or(arguments.launcher_data))};
    } else if (arguments.managed_play) {
        throw Failure("--play-rom requires a managed folder from RECOMPLAUNCHER_DATA or --launcher-data.");
    } else {
        if (!executable.is_absolute()) throw Failure("Cannot find the player folder.");
        const auto package = executable.parent_path();
        if (portable_marker(package)) location = {Location::Portable, package};
        else {
            // POSIX default_profile_root may create its data parent. Refuse a
            // missing portable marker before doing even that on a return.
            if (!arguments.return_identity.empty() && !arguments.return_identity.starts_with("default-"))
                throw Failure("The previous portable or managed location is no longer selected.");
            location = {Location::Default, default_profile_root()};
        }
    }
    if (!location.root.has_filename()) location.root = location.root.parent_path();
    if (location.root == location.root.root_path()) throw Failure("The profile requires its own folder.");
    check_resume(arguments, location);
    if (location.kind == Location::Managed || location.kind == Location::Portable) {
        auto folder = location.root.root_path();
        for (const auto& name : location.root.relative_path()) {
            folder /= name;
            if (!present(folder, true) && folder != location.root)
                throw Failure("The profile parent folder is missing: " + utf8(folder));
        }
    }
    return location;
}

void return_to_launcher(std::optional<Profile>& profile,
        const std::function<void(const fs::path&, const std::string&)>& launch) {
    const auto root = profile.value().root();
    const auto identity = profile->identity();
    close_log();
    profile.reset();
    launch(root, identity);
}

void check_direct_rom(const fs::path& input, const fs::path& root) {
    std::error_code error;
    if (!fs::is_regular_file(input, error))
        throw Failure("Choose a readable Banjo-Tooie ROM file: " + utf8(input));

    // Resolve the input, not just its spelling. Even an unsupported file
    // must survive startup: opening player.log replaces player-previous.log.
    // Files outside the profile and unrelated names inside it are fine.
    const auto source = fs::canonical(input);
    auto entry = source;
    while (entry.has_filename() && !fs::equivalent(entry.parent_path(), root))
        entry = entry.parent_path();
    if (!entry.has_filename()) return;
    const auto reject_owner = [&](const fs::path& destination, bool directory) {
        if (present(destination, directory) && fs::equivalent(entry, destination))
            throw Failure("The selected ROM is in use by the player profile. "
                          "Choose a separate copy outside " + utf8(destination));
    };
    if (entry == source) {
        for (auto name : owned_files) reject_owner(root / name, false);
    } else {
        for (auto name : owned_folders) reject_owner(root / name, true);
    }
}

void detail::check_initial_files(const fs::path& root, Location kind) {
    if (kind == Location::Portable) {
        if (!portable_marker(root)) throw Failure("The portable marker is missing from " + utf8(root));
        // The executable, libraries and unrelated documents can remain. No
        // existing owned paths can be silently claimed on the first launch.
        for (const auto* name : owned_files)
            if (present(root / name)) throw Failure("A profile file already exists at " + utf8(root / name));
        for (const auto* name : owned_folders)
            if (present(root / name, true)) throw Failure("A profile folder already exists at " + utf8(root / name));
        return;
    }
    if (kind != Location::Managed) {
        throw Failure("The folder " + utf8(root) + " already contains files that are not a Banjo-Tooie: Scurvy Dog Port profile. "
            "Move them elsewhere or choose another folder. Nothing was changed.");
    }
    // RecompLauncher can restore these files to an otherwise new data folder.
    for (const auto& entry : fs::directory_iterator(root)) {
        const auto name = entry.path().filename();
        if (name != "saves" && name != "tooie_imgui.json")
            throw Failure("Unexpected file in the new launcher data folder: " + utf8(entry.path()));
    }
    check_managed_settings(root / "tooie_imgui.json");
    const auto folder = root / "saves";
    if (!present(folder, true)) return;
    for (const auto& entry : fs::directory_iterator(folder)) {
        const auto name = entry.path().filename();
        if (name != save_name && name != "bt.n64.us.1.0.bin.bak")
            throw Failure("Unexpected file in the restored saves folder: " + utf8(entry.path()));
    }
    select_save(root); // Before marking. The locked read below remains authoritative.
}

void detail::check_owned_files(const fs::path& root, Location kind) {
    if (kind == Location::Portable && !portable_marker(root))
        throw Failure("The portable marker is missing from " + utf8(root));
    for (const auto* name : owned_files) present(root / name);
    for (const auto* name : owned_folders) present(root / name, true);
    if (kind == Location::Managed) check_managed_settings(root / "tooie_imgui.json");
    remember(root, select_save(root));
}

void detail::forget_save(const fs::path& root) noexcept {
    if (selected_root != root) return;
    saves::read_initial_save = nullptr;
    saves::expected_save_set = false;
    selected_root.clear();
    selected_files = {};
}

void prepare_saves(const Arguments& arguments, const fs::path& root, Location kind) {
    verify_save(root);
    if (kind != Location::Default && kind != Location::Qa) return;
    if (!detail::import_requested_save(arguments, root)) return;
    const auto imported = select_save(root);
    if (!imported.primary || imported.backup) throw Failure("The imported save could not be verified.");
    remember(root, imported);
}
}
