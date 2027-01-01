// Real runtime and separately compiled sample. Supply the two guest event inputs,
// version export and numeric receiver here. The player exercises the actual commit site.
#include "librecomp/mods.hpp"
#include "librecomp/addresses.hpp"
#include "librecomp/overlays.hpp"
#include "state_mod.hpp"
#include "player_startup.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace mods = recomp::mods;
namespace fs = std::filesystem;
extern recomp::Version project_version; // Normally set by recomp::start.

namespace {
using Row = std::array<uint32_t, 4>;
std::vector<Row> rows;
unsigned queries = 0;

void version(uint8_t*, recomp_context* ctx) {
    ++queries;
    ctx->r2 = 1;
}

void capture(uint8_t*, recomp_context* ctx) {
    rows.push_back({uint32_t(ctx->r4), uint32_t(ctx->r5), uint32_t(ctx->r6), uint32_t(ctx->r7)});
}

void require(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}

void check_arguments() {
    using namespace baseline::player;
    std::vector<std::string> args{"--profile-dir", "scratch", "--seconds", "10", "--state-mod", "bt_state_sample.nrm"};
    bool rejected = false;
    try {
        detail::parse_arguments(args);
    } catch (const Failure&) {
        rejected = true;
    }
    require(rejected, "Expected script requirement");
    args.insert(args.end(), {"--input-script", "test.tape"});
    const auto parsed = detail::parse_arguments(args);
    require(parsed.qa && parsed.state_mod == "bt_state_sample.nrm", "Expected QA sample path");
}

void run(const fs::path& file, const fs::path& root, const std::string& mode, unsigned tag) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    const std::streamoff size = input.tellg();
    require(size > 0 && size <= 1024 * 1024, "Missing or oversize test sample");
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    input.seekg(0);
    require(bool(input.read(reinterpret_cast<char*>(bytes.data()), size)), "Incomplete sample");

    project_version = recomp::Version(0, 1, 0, "-alpha.5");
    recomp::register_config_path(root);
    mods::initialize_mods();
    const char* events[] = {"bt_state_committed", nullptr};
    recomp::overlays::register_base_events(events);
    recomp::overlays::register_base_export("bt_mod_api_version", version);
    recomp::overlays::register_base_export("bt_report_state", capture);

    mods::ModContext loader;
    loader.register_game("bt");
    loader.set_mods_config_path(root / "mods.json");
    loader.set_mod_config_directory(root / "mod_config");
    const std::string id = baseline::state_mod::id;
    loader.register_embedded_mod(id, bytes);
    const auto scan = loader.scan_mod_folder(root / "mods");
    if (mode == "wrong-game") {
        require(scan.size() == 1 && scan.front().error == mods::ModOpenError::WrongGame, "Expected wrong game");
        return;
    }
    require(scan.empty() && loader.is_mod_enabled(id), "Expected a newly enabled sample");
    if (mode == "disabled") loader.enable_mod(id, false, false);
    const auto problems = loader.check_mod_selection("bt", "");
    if (mode == "future" || mode == "missing") {
        const auto expected = mode == "future" ? mods::ModLoadError::MinimumRecompVersionNotMet :
                                                  mods::ModLoadError::MissingDependency;
        require(problems.size() == 1 && problems.front().error == expected, "Wrong selection error");
        return;
    }
    require(problems.empty(), "Unexpected selection error");

    recomp::GameEntry game{};
    game.mod_game_id = "bt";
    game.has_compressed_code = true; // No decompressor and no ROM.
    if (mode != "disabled") game.embedded_event_mod = id;
    constexpr size_t mod_offset = uint32_t(recomp::mod_rdram_start) - 0x80000000u;
    std::string expected_layout_error;
    if (mode == "footprint") expected_layout_error = "placement exceeds 1 MiB";
    if (mode == "function") expected_layout_error = "invalid function span";
    if (mode == "relocation-end" || mode == "relocation-alignment") expected_layout_error = "invalid relocation word";

    std::vector<uint8_t> memory(mod_offset + 1024 * 1024, 0xA5);
    uint32_t used = 0;
    const auto errors = loader.load_mods(game, "", memory.data(), recomp::mod_rdram_start, used);
    if (!expected_layout_error.empty() || mode == "patch" || mode == "native" || mode == "shadow" || mode == "binary") {
        require(std::all_of(memory.begin(), memory.end(), [](uint8_t value) { return value == 0xA5; }),
                "Rejected sample modified guest memory");
        require(errors.size() == 1 && errors.front().error == mods::ModLoadError::FailedToLoadCode &&
                used == 0, "Unsupported content reached mod placement");
        std::string expected = "Expected the embedded event mod alone";
        if (mode == "binary") expected = mods::error_to_string(mods::CodeModLoadError::HasSymsButNoBinary);
        if (!expected_layout_error.empty())
            expected = mods::error_to_string(mods::CodeModLoadError::UnsupportedEventMod) + ":" + expected_layout_error;
        require(errors.front().error_param == expected, "Wrong code refusal");
        return;
    }
    if (!errors.empty()) throw std::runtime_error(errors.front().error_param);
    const bool enabled = mode == "enabled";
    require(enabled || mode == "disabled", "Unknown case");
    require(used <= 1024 * 1024 && (used % 16) == 0 && (enabled ? used > 0 : used == 0), "Unexpected mod range");

    recomp_context ctx{};
    ctx.r29 = 0xffffffff80010000ULL;
    ctx.f_odd = &ctx.f0.u32h;
    for (unsigned previous : {11u, 12u}) {
        ctx.r4 = previous;
        ctx.r5 = previous + 1;
        ctx.r2 = 99;
        recomp_trigger_event(memory.data(), &ctx, 0);
        require(ctx.r2 == 99 && ctx.r4 == previous && ctx.r5 == previous + 1 &&
                ctx.r29 == 0xffffffff80010000ULL, "Callback changed guest registers");
    }
    const uint32_t label = 0x10000u | tag;
    const std::vector<Row> expected{{1, 11, 12, label}, {2, 12, 13, label}};
    if (enabled) require(queries == 2 && rows == expected, "Wrong state callback, version, count or tag");
    else require(!queries && rows.empty(), "Callback received with sample disabled");
    loader.unload_mods();
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 5, "Expected package, fresh test directory, case and tag");
        check_arguments();
        run(argv[1], argv[2], argv[3], std::stoul(argv[4]));
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
