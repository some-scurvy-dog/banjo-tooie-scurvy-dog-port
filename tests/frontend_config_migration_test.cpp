#include "frontend_config.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
std::string read_file(const std::filesystem::path& file) {
    std::ifstream input(file);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
void write_file(const std::filesystem::path& file, const char* contents) {
    std::ofstream output(file);
    output << contents;
    assert(output.good());
}
}

int main() {
    namespace config = tooie::frontend::settings;
    const auto root = std::filesystem::temp_directory_path() /
        ("tooie-imgui-config-test-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto folder = root / "legacy";
    const auto fresh = root / "fresh";
    const auto partial = root / "partial";
    const auto damaged = root / "damaged";
    std::filesystem::create_directories(folder);
    std::filesystem::create_directories(fresh);
    std::filesystem::create_directories(partial);
    std::filesystem::create_directories(damaged);
    write_file(folder / "general.json", R"({"rumble_strength":25,"tooie_analog_camera_enabled":true,"tooie_preferred_controller_guid":"test-controller"})");
    write_file(folder / "graphics.json", R"JSON({"tooie_vsync":true,"tooie_custom_output_rate":60,"res_option":"4x","msaa_option":"2x","tooie_output_display":"Display 2","tooie_output_resolution":"Default window (960 x 720)","tooie_pacing_preset":"Observed smooth: Display + Present Early (experimental)"})JSON");
    write_file(folder / "sound.json", R"({"main_volume":0,"tooie_music_volume":37})");
    const auto old_general = read_file(folder / "general.json");
    const auto old_graphics = read_file(folder / "graphics.json");
    const auto old_sound = read_file(folder / "sound.json");

    config::initialize(folder);
    assert(config::get_number("rumble_strength", 0) == 25);
    assert(config::get_bool("tooie_analog_camera_enabled", false));
    assert(config::get_string("tooie_preferred_controller_guid") == "test-controller");
    assert(config::get_int("main_volume", 100) == 0);
    assert(config::get_int("tooie_music_volume", 100) == 37);
    assert(config::get_int("res_option", 0) == 4);
    assert(config::get_int("msaa_option", 0) == 2);
    assert(config::get_int("tooie_output_display", 0) == 2);
    assert(config::get_int("tooie_output_resolution", 0) == 6);
    assert(config::get_int("tooie_pacing_preset", 0) == 2);
    config::set_bool("tooie_vsync", false);
    config::set_int("tooie_custom_output_rate", 75);
    assert(config::flush());
    config::initialize(folder);
    assert(!config::get_bool("tooie_vsync", true));
    assert(config::get_int("tooie_custom_output_rate", 60) == 75);
    assert(config::get_int("main_volume", 100) == 0);
    assert(read_file(folder / "general.json") == old_general);
    assert(read_file(folder / "graphics.json") == old_graphics);
    assert(read_file(folder / "sound.json") == old_sound);

    config::initialize(fresh);
    assert(config::get_int("tooie_pacing_preset", -1) == 0);
    assert(!config::get_bool("tooie_vsync", true));
    assert(config::get_int("tooie_output_rate_mode", -1) == 1);
    assert(config::get_int("tooie_presentation_mode", -1) == 1);
    assert(config::recovery_notice().empty());

    write_file(partial / "graphics.json", R"({"tooie_presentation_mode":"Console","tooie_vsync":false})");
    config::initialize(partial);
    assert(config::get_int("tooie_pacing_preset", -1) == 0);
    assert(!config::get_bool("tooie_vsync", true));
    assert(config::get_int("tooie_presentation_mode", -1) == 0);

    // A failed temporary settings write stays visible until an immediate retry succeeds.
    config::initialize(fresh);
    assert(config::flush());
    const auto before_failure = read_file(fresh / "tooie_imgui.json");
    const auto blocked_temp = fresh / "tooie_imgui.json.tmp";
    std::filesystem::create_directory(blocked_temp);
    config::set_int("main_volume", 23);
    assert(!config::flush(true));
    assert(config::has_unsaved_changes());
    assert(!config::recovery_notice().empty());
    assert(read_file(fresh / "tooie_imgui.json") == before_failure);
    assert(config::get_int("main_volume", 0) == 23);
    std::filesystem::remove(blocked_temp);
    assert(!config::flush(true));
    assert(read_file(fresh / "tooie_imgui.json") == before_failure);
    assert(config::flush());
    assert(!config::has_unsaved_changes());
    assert(config::recovery_notice().empty());
    config::initialize(fresh);
    assert(config::get_int("main_volume", 0) == 23);

    // The automatic per-frame path (menu::tick -> flush(true)) honours the retry backoff:
    // after one failed write, repeated ticks perform no write until the window ends, then
    // the same automatic call retries and succeeds.
    {
        config::initialize(fresh);
        const auto primary = fresh / "tooie_imgui.json";
        const auto before_ticks = read_file(primary);
        std::filesystem::create_directory(blocked_temp);
        config::set_int("main_volume", 24);
        assert(!config::flush(true));
        std::filesystem::remove(blocked_temp);
        for (int tick = 0; tick < 240; ++tick) assert(!config::flush(true));
        assert(read_file(primary) == before_ticks);
        assert(!config::recovery_notice().empty());
        std::this_thread::sleep_for(std::chrono::milliseconds(5200));
        assert(config::flush(true));
        assert(config::recovery_notice().empty());
        config::initialize(fresh);
        assert(config::get_int("main_volume", 0) == 24);
    }
#ifdef _WIN32
    // Backup custody in the rename fallback. Handles opened without FILE_SHARE_DELETE make
    // the direct replace fail, which is the only way to reach the fallback on Windows.
    {
        // Locked primary: the prior backup and the primary both survive the refused write.
        const auto locked = root / "locked-primary";
        config::initialize(locked);
        config::set_int("main_volume", 31);
        assert(config::flush());
        const auto primary = locked / "tooie_imgui.json";
        const auto backup = locked / "tooie_imgui.json.bak";
        write_file(backup, R"({"main_volume":7})");
        const auto prior_primary = read_file(primary);
        const auto prior_backup = read_file(backup);
        const HANDLE hold = CreateFileW(primary.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        assert(hold != INVALID_HANDLE_VALUE);
        config::set_int("main_volume", 32);
        const bool saved_while_locked = config::flush();
        CloseHandle(hold);
        assert(!saved_while_locked);
        assert(read_file(primary) == prior_primary);
        assert(read_file(backup) == prior_backup);
        assert(config::flush());
    }
    {
        // Retry after a failed restore: the primary is absent and the backup is the last
        // good copy. A temporary that can be written but not renamed keeps the fallback
        // failing; the backup must remain.
        const auto absent = root / "absent-primary";
        std::filesystem::create_directories(absent);
        const auto backup = absent / "tooie_imgui.json.bak";
        const auto temporary = absent / "tooie_imgui.json.tmp";
        write_file(backup, R"({"main_volume":9})");
        write_file(temporary, "");
        const auto last_copy = read_file(backup);
        config::initialize(absent);
        config::set_int("main_volume", 33);
        const HANDLE hold = CreateFileW(temporary.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        assert(hold != INVALID_HANDLE_VALUE);
        const bool saved_without_primary = config::flush();
        CloseHandle(hold);
        assert(!saved_without_primary);
        assert(!std::filesystem::exists(absent / "tooie_imgui.json"));
        assert(read_file(backup) == last_copy);
    }
#endif

    write_file(damaged / "tooie_imgui.json", "{ damaged canonical settings");
    write_file(damaged / "tooie_imgui.json.bak", R"({"main_volume":41})");
    const auto damaged_primary = read_file(damaged / "tooie_imgui.json");
    const auto damaged_backup = read_file(damaged / "tooie_imgui.json.bak");
    config::initialize(damaged);
    assert(!config::recovery_notice().empty());
    assert(!config::has_unsaved_changes() && config::flush());
    config::set_int("main_volume", 12);
    assert(config::has_unsaved_changes() && !config::flush());
    assert(read_file(damaged / "tooie_imgui.json") == damaged_primary);
    assert(read_file(damaged / "tooie_imgui.json.bak") == damaged_backup);

    // An early complete object followed by garbage must not be overwritten.
    const auto trailing = root / "trailing";
    std::filesystem::create_directories(trailing);
    write_file(trailing / "tooie_imgui.json", "{} broken");
    config::initialize(trailing);
    assert(!config::recovery_notice().empty() && !config::has_unsaved_changes());
    config::set_int("baseline_fullscreen", 1);
    assert(!config::flush() && read_file(trailing / "tooie_imgui.json") == "{} broken");

    // Launcher settings and bindings survive native Unicode staging paths.
    const auto managed = root / u8"Game \u65e5\u672c \u00e9";
    std::filesystem::create_directories(managed);
    write_file(managed / "tooie_imgui.json",
        R"({"baseline_resolution":6,"baseline_fullscreen":0,"tooie_input_profiles_v1":"keep me"})");
    config::initialize(managed);
    assert(config::get_int("baseline_resolution") == 6);
    assert(config::get_int("baseline_fullscreen", -1) == 0);
    config::set_int("baseline_resolution", 8);
    config::set_int("baseline_fullscreen", 1);
    assert(config::has_unsaved_changes() && config::flush());
    config::initialize(managed);
    assert(config::get_int("baseline_resolution") == 8);
    assert(config::get_int("baseline_fullscreen") == 1);
    assert(config::get_string("tooie_input_profiles_v1") == "keep me");
    assert(!config::has_unsaved_changes() && !std::filesystem::exists(managed / "tooie_imgui.json.tmp"));

    std::filesystem::remove_all(root);
    std::cout << "Legacy settings preserved; new profiles receive recommended Display/Early pacing; explicit settings survive migration.\n";
}
