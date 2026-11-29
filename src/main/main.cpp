#include "devices.hpp"
#include "input.hpp"
#include "librecomp/game.hpp"
#include "librecomp/overlays.hpp"
#include "funcs.h"
#include "recomp_overlays.inl"
#include "adapters.h"
#ifdef BASELINE_TERMINAL_FENCE
#include "runtime_lifecycle.hpp"
#endif
#ifdef BASELINE_SAVE_COMPOSITION
#include "save_persistence.hpp"
#endif
#include "player_startup.hpp"
#include "player_version.hpp"
#include "issue_evidence.hpp"
#include "librecomp/mods.hpp"
#include "texture_pack_notice.hpp"
#include <atomic>
#ifdef BASELINE_VI_CONTROLLER_CYCLE
#include "tooie_audio_rsp.hpp"
#include "si_adapter.hpp"
#endif
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace {
std::atomic<bool> runtime_error_reported = false;
std::mutex retained_error_mutex;
std::string retained_error; // First terminal failure text; shown only by main after terminal closure.

struct Options {
    std::filesystem::path rom, profile, input_script;
    std::string condition;
    // Let RT64 select the default backend; explicit QA requests replace it below.
    ultramodern::renderer::GraphicsApi api = ultramodern::renderer::GraphicsApi::Auto;
    baseline::RenderMode render_mode = baseline::RenderMode::Original;
    unsigned seconds = 10;
    bool run = false;
    bool manual = false, reuse_profile = false;
    bool report_at_script_end = false; // QA only; requires an input script.
};

// Strict S0 has no Tooie RSP task provider; the stock worker owns failure/completion.
RspUcodeFunc* reject_rsp(const OSTask* task) {
    std::fprintf(stderr, "baseline unsupported RSP task type=%u ucode=%08x; no completion supplied\n",
        task ? task->t.type : 0, task ? uint32_t(task->t.ucode) : 0);
    std::fflush(stderr);
    return nullptr;
}
void console_error(const char* message) {
    // Stock runtime message boxes arrive here from any thread; a player has no console.
    // Runtime's mod-load report gains its recovery steps before it is logged or shown.
    std::string recovered;
    try {
        recovered = baseline::texture_pack_notice::with_mod_load_recovery(message,
            baseline::texture_pack_notice::path_text(recomp::mods::get_mods_directory()));
        message = recovered.c_str();
    } catch (...) {} // Otherwise logged and shown unchanged.

    std::fprintf(stderr, "baseline runtime error: %s\n", message);
    std::fflush(stderr);
    runtime_error_reported.store(true, std::memory_order_relaxed);
    // Every report is shown on its reporting thread where the platform's dialog allows it
    // (POSIX logs worker-thread reports only); then this function returns, and the caller
    // continues or ends the session itself. QA log-only mode skips the dialog; the exit
    // status still records the report.
    try {
        baseline::player::show_error(message);
    } catch (...) {} // Only the text copy can throw; the report is already logged.
}
Options player_options(const baseline::player::Arguments& arguments, const std::filesystem::path& root) {
    Options options;
    options.profile = root;
    options.condition = "player";
    options.run = true;
    options.reuse_profile = true; // Created, marked and locked by the player startup.
    options.manual = arguments.seconds == 0;
    if (!options.manual) options.seconds = arguments.seconds;
    options.input_script = arguments.input_script;
    options.report_at_script_end = arguments.report_at_script_end;
    // QA control only: an explicit API request replaces the default; without one it stays.
    if (arguments.api == baseline::player::Arguments::Api::D3D12) options.api = ultramodern::renderer::GraphicsApi::D3D12;
    else if (arguments.api == baseline::player::Arguments::Api::Vulkan) options.api = ultramodern::renderer::GraphicsApi::Vulkan;
    // A script needs explicit seconds, never manual.
    baseline::input::require_script_bound(!options.input_script.empty(), !options.manual, options.manual);
    return options;
}
std::string rom_problem(const std::filesystem::path& rom, std::u8string& game_id) {
    std::error_code error;
    const auto size = std::filesystem::file_size(rom, error);
    if (error) return "The ROM file could not be read.";
    // Checked first: the stock selection reads the whole file into memory.
    if (size != 32u * 1024 * 1024) return "This file is not the 32 MB Banjo-Tooie (USA) ROM.";
    switch (recomp::select_rom(rom, game_id)) {
    case recomp::RomValidationError::Good: return {};
    case recomp::RomValidationError::FailedToOpen: return "The ROM file could not be read.";
    case recomp::RomValidationError::NotARom: return "This file is not an N64 ROM.";
    case recomp::RomValidationError::IncorrectVersion: return "This is a different version of Banjo-Tooie; Scurvy Dog Port needs the USA ROM.";
    case recomp::RomValidationError::IncorrectRom: return "This is not a Banjo-Tooie ROM.";
    default: return "This ROM is not supported.";
    }
}
// False only when the player cancels; the marked profile stays reusable.
bool select_player_rom(const baseline::player::Arguments& arguments, std::u8string& game_id) {
    recomp::check_all_stored_roms();
    const bool rom_given_on_command_line = !arguments.rom.empty();
    if (!rom_given_on_command_line && recomp::is_rom_valid(game_id)) return true;

    // A command-line ROM is tried exactly once; only the picker path can repeat.
    auto candidate = arguments.rom;
    while (true) {
        if (candidate.empty()) {
            // Unattended QA never opens the picker.
            if (arguments.qa) throw baseline::player::Failure("QA run has no valid stored ROM; pass --rom FILE.");
            const auto picked = baseline::player::pick_rom();
            if (!picked) return false;
            candidate = *picked;
        }

        auto problem = rom_problem(candidate, game_id);
        if (problem.empty()) {
            recomp::check_all_stored_roms();
            if (recomp::is_rom_valid(game_id)) {
                std::fprintf(stderr, "player ROM accepted: %s\n", baseline::player::utf8(candidate).c_str());
                return true;
            }
            problem = "The ROM was accepted but could not be copied into the profile folder. "
                "Check free disk space and folder permissions.";
        }
        std::fprintf(stderr, "player ROM rejected: %s\n", problem.c_str());

        if (rom_given_on_command_line) throw baseline::player::Failure(problem);
        if (!baseline::player::ask_retry(problem + "\n\nChoose another file?")) return false;
        candidate.clear();
    }
}
// Main thread only, after terminal closure with the watchdog retired.
void show_retained_error() noexcept {
    try {
        std::string text;
        {
            std::lock_guard lock(retained_error_mutex);
            text = retained_error;
        }
        if (!text.empty()) baseline::player::show_error("The game hit a problem and closed.\n\n" + text);
    } catch (...) {
        std::fputs("baseline retained error dialog unavailable\n", stderr);
    }
}
}

void baseline::retain_terminal_error(const char* message) noexcept {
    std::fprintf(stderr, "baseline runtime error: %s\n", message);
    std::fflush(stderr);
    runtime_error_reported.store(true, std::memory_order_relaxed);
    // No dialog while workers may still be joining: main shows the first retained text
    // only after terminal closure.
    try {
        std::lock_guard lock(retained_error_mutex);
        if (retained_error.empty()) retained_error = message;
    } catch (...) {
        std::fputs("baseline runtime error text could not be retained\n", stderr);
        std::fflush(stderr);
    }
}

int main(int argc, char** argv) {
    // Retain stock fatal diagnostics when stdout is redirected to a run receipt.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        // Zero-argument play or an explicit QA folder; the profile stays owned until exit.
#ifdef _WIN32
        const auto player_arguments = baseline::player::parse_arguments(baseline::player::command_line());
#else
        const auto player_arguments = baseline::player::parse_arguments(baseline::player::command_line(argc, argv));
#endif
        // Unattended QA reports every later failure in the log and exit code, never a dialog.
        if (player_arguments.qa) baseline::player::set_log_only_errors();
        auto profile_root = player_arguments.profile;
        std::string migration_note;
        if (profile_root.empty()) {
            // Normal play only: copy the Alpha 4 default profile before its successor exists.
            profile_root = baseline::player::default_profile_root();
            migration_note = baseline::player::migrate_profile(baseline::player::previous_profile_root(), profile_root).note;
        }
        const auto player_profile = baseline::player::Profile::acquire(profile_root);
        baseline::player::open_log(player_profile.root());
        // Reports belong beside player.log, not in the nested settings directory.
        baseline::issue_evidence::start(player_profile.root(), baseline::player::build::version);
        struct DiagnosticLifetime {
            ~DiagnosticLifetime() { baseline::issue_evidence::stop(); }
        } diagnostic_lifetime;
        if (!migration_note.empty()) std::fprintf(stderr, "%s\n", migration_note.c_str());
        const auto options = player_options(player_arguments, player_profile.storage());
        baseline::load_input_script(options.input_script);
        baseline::set_report_at_script_end(options.report_at_script_end);
        std::fprintf(stderr, "baseline condition=%s api=%d run=%d bounded_seconds=%u manual=%d reuse_profile=%d render_mode=%s\n",
            options.condition.c_str(), int(options.api), int(options.run), options.manual ? 0 : options.seconds,
            int(options.manual), int(options.reuse_profile),
            options.render_mode == baseline::RenderMode::Display ? "display" : "original");
        recomp::register_config_path(options.profile);
        // Game identity and the unmodified raw entry/registry are supported startup inputs.
        const recomp::GameEntry game{
            .rom_hash = 0x00F70DE5F2D70EA2,
            .internal_name = "BANJO TOOIE",
            .display_name = "Banjo-Tooie: Scurvy Dog Port",
            .game_id = u8"bt.n64.us.1.0",
            .mod_game_id = "bt",
            .save_type = recomp::SaveType::Eep16k, .thumbnail_bytes = {}, .is_enabled = true,
            .decompression_routine = nullptr, .has_compressed_code = true,
            .entrypoint_address = gpr(int32_t(0x80000400)), .entrypoint = recomp_entrypoint,
#ifdef BASELINE_VI_CONTROLLER_CYCLE
            .thread_create_callback = baseline::seed_thread_status,
#else
            .thread_create_callback = nullptr,
#endif
#ifdef BASELINE_CIC_OBSERVER
            .on_init_callback = baseline::apply_boot_scatter,
#else
            .on_init_callback = nullptr,
#endif
        };
        if (!recomp::register_game(game)) throw std::runtime_error("Game registration failed");
        baseline::register_texture_packs();
#ifdef BASELINE_BOOT_PATCH
        baseline::register_boot_patch(section_table, ARRLEN(section_table));
#endif
#ifdef BASELINE_IMPORT_recomp_syscall_handler
        baseline::register_overlay_metadata(section_table, overlay_sections_by_index, num_sections);
#endif
        recomp::overlays::register_overlays(
            {section_table, ARRLEN(section_table), num_sections},
            {overlay_sections_by_index, ARRLEN(overlay_sections_by_index)});
        auto game_id = game.game_id;
        if (!select_player_rom(player_arguments, game_id)) {
            std::fprintf(stderr, "player ROM selection cancelled; nothing started\n");
            return 0;
        }
        recomp::check_all_stored_roms();
        if (!recomp::is_rom_valid(game_id)) throw std::runtime_error("Stored ROM did not validate");
        // QA --import-save, or the one-time offer of an older default save.
        baseline::player::prepare_saves(player_arguments, options.profile);
        if (!options.run) {
            std::fprintf(stderr, "baseline admission complete; no runtime started\n");
            return 0;
        }
        recomp::Version project_version;
        if (!recomp::Version::from_string(baseline::player::build::version, project_version) ||
            project_version.to_string() != baseline::player::build::version)
            throw std::runtime_error(std::string("Invalid player version ") + baseline::player::build::version);
        const auto handle = baseline::open_devices(options.profile, options.api, options.manual ? 0 : options.seconds, options.render_mode);
        // A stuck guest/join ends as process failure; this is not a graceful-quit claim.
        std::mutex deadline_mutex;
        std::condition_variable deadline_cv;
        bool watchdog_disarmed = false;
        std::thread watchdog([&] {
            std::unique_lock lock(deadline_mutex);
            // A manual run has no deadline until quit is requested; the grace wait then starts.
            if (options.manual) {
                while (!watchdog_disarmed && !baseline::quit_was_requested())
                    deadline_cv.wait_for(lock, std::chrono::milliseconds(20));
            }
            const auto grace = std::chrono::seconds(options.manual ? 5 : options.seconds + 5);
            if (!deadline_cv.wait_for(lock, grace, [&] { return watchdog_disarmed; })) {
                std::fprintf(stderr, "baseline hard deadline: standard start/quit did not return; process failure, saves/joins unaccepted\n");
                std::fflush(stderr);
                std::quick_exit(124);
            }
        });
        try {
            recomp::rsp::callbacks_t rsp_callbacks{reject_rsp};
#ifdef BASELINE_VI_CONTROLLER_CYCLE
            rsp_callbacks = tooie::audio_rsp::callbacks();
            // An audio RSP failure always ends in a lifecycle stop, so its reason is retained
            // for the after-closure dialog rather than shown on the SP task thread.
            tooie::audio_rsp::configure([](const char* event, const nlohmann::json& data) {
                std::fprintf(stderr, "baseline %s %s\n", event, data.dump().c_str()); std::fflush(stderr);
            }, [](const std::string& reason) { baseline::retain_terminal_error(reason.c_str()); }, false);
            tooie::si::reset();
#endif
            recomp::start(project_version, handle,
                rsp_callbacks, baseline::renderer_callbacks(), baseline::audio_callbacks(),
                baseline::input_callbacks(), {nullptr, nullptr, baseline::update_gfx},
                {baseline::vi_complete, nullptr}, {console_error}, {});
        } catch (const std::exception& error) {
            // Runtime-owned failure without established closure: log only, never a dialog.
            std::fprintf(stderr, "baseline standard start threw: %s; process failure, ownership unaccepted\n", error.what());
            std::fflush(stderr);
            std::quick_exit(EXIT_FAILURE);
        }
#if defined(BASELINE_VI_CONTROLLER_CYCLE) && defined(BASELINE_TERMINAL_FENCE)
        // The fence alone reports closure: every worker, the saver and the timer joined.
        const bool closed = tooie::lifecycle::terminal_closed();
#ifdef BASELINE_SAVE_COMPOSITION
        // Saver join and closure are claimed only from the fence's closure proof; generation
        // confirmation is a separate counter fact.
        const auto latest_save = tooie::save_persistence::generation();
        std::fprintf(stderr, "baseline saver receipt: runtime_returned=1 saver_joined=%d closure=%d written=%llu persisted=%llu failed=%llu confirmed=%d\n",
            int(closed), int(closed),
            static_cast<unsigned long long>(tooie::save_persistence::written.load(std::memory_order_acquire)),
            static_cast<unsigned long long>(tooie::save_persistence::persisted.load(std::memory_order_acquire)),
            static_cast<unsigned long long>(tooie::save_persistence::failed.load(std::memory_order_acquire)),
            int(latest_save == 0 || tooie::save_persistence::complete(latest_save)));
#endif
        std::fprintf(stderr, "baseline terminal: %s; closure=%d; save generation confirmation is separate\n",
            closed ? "RDRAM released by the runtime; returning" : "standard-start allocation retained; process ending via _Exit", int(closed));
        if (!closed) {
            // Workers may be live: retain everything, no dialog, failure exit under the armed watchdog.
            std::fputs("baseline terminal: closure not established; resources retained, graceful completion not claimed\n", stderr);
            std::fflush(nullptr);
            std::_Exit(1);
        }
#if TOOIE_BASELINE_HOST
        baseline::close_devices();
#endif
        // This closure path returns; the evidence thread is stopped and joined explicitly here (idempotent).
        baseline::issue_evidence::stop();
        std::fflush(nullptr);
        {
            std::lock_guard lock(deadline_mutex);
            watchdog_disarmed = true;
        }
        deadline_cv.notify_one();
        watchdog.join();
        show_retained_error();
        return (runtime_error_reported.load(std::memory_order_relaxed) || tooie::lifecycle::failure()) ? 1 : 0;
#else
#error The player requires the VI/controller cycle with the terminal fence; configure refuses any other composition
#endif
    } catch (const std::exception& error) {
        std::fprintf(stderr, "baseline admission failed: %s\n", error.what());
        baseline::player::show_error(std::string("Banjo-Tooie: Scurvy Dog Port could not start.\n\n") + error.what());
        baseline::close_devices();
        return 1;
    }
}
