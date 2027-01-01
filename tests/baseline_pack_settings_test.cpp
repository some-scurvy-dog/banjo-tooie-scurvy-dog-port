// Uses the selected runtime's real scanner, deferred writer and public startup APIs.
// Only the game files below are synthetic. No player, display or personal data involved.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Load the writer declarations before mods.hpp requests miniz's read-only surface.
#include "miniz.h"
#include "miniz_zip.h"
#include "librecomp/mods.hpp"
#include "texture_pack_option.hpp"
#include "texture_pack_menu.hpp"

namespace fs = std::filesystem;
namespace mods = recomp::mods;
namespace packs = baseline::packs;
using Json = nlohmann::json;
using Error = mods::ModOpenError;
using LoadError = mods::ModLoadError;

// The runtime sets this in start(), before initialize_mods. No game is started here.
extern recomp::Version project_version;

namespace {
void require(bool result, const char* reason) {
    if (!result) throw std::runtime_error(reason);
}

void put(const fs::path& file, const std::string& data) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(data.data(), data.size());
    out.close();
    require(out.good(), "fixture write failed");
}

std::string read(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    require(in.good(), "missing settings file");
    return std::string(std::istreambuf_iterator<char>(in), {});
}

Json manifest(const std::string& id) {
    return {
        {"id", id}, {"game_id", "bt"}, {"display_name", id}, {"authors", {"example"}},
        {"version", "1.0.0"}, {"minimum_recomp_version", "0.1.0"}
    };
}

const auto& hd = baseline::texture_pack_option::id;

void loose(const fs::path& folder, Json info) {
    fs::create_directories(folder);
    put(folder / "mod.json", info.dump());
    put(folder / "rt64.json", "{}");
}

// Two real ZIP cases matter here. A missing manifest is legitimate. An unreadable
// entry must never take that same default-enabled path.
void pack(const fs::path& file, const Json& info = nullptr, bool texture = true, bool corrupt = false) {
    mz_zip_archive archive{};
    require(mz_zip_writer_init_heap(&archive, 0, 0), "ZIP initialization");
    const auto bytes = info.dump();
    if (!info.is_null()) {
        require(mz_zip_writer_add_mem(&archive, "mod.json", bytes.data(), bytes.size(), 0), "manifest entry");
    }
    require(mz_zip_writer_add_mem(&archive, texture ? "rt64.json" : "other.txt", "{}", 2, 0), "pack entry");
    void* output = nullptr;
    size_t size = 0;
    require(mz_zip_writer_finalize_heap_archive(&archive, &output, &size), "ZIP finalization");
    mz_zip_writer_end(&archive);
    std::string data(static_cast<const char*>(output), size);
    mz_free(output);
    if (corrupt) {
        const auto index = data.find(bytes);
        require(index != std::string::npos, "expected a stored manifest");
        data[index] ^= 1;
    }
    put(file, data);
}

bool has(const std::vector<mods::ModOpenErrorDetails>& errors, Error error) {
    return std::any_of(errors.begin(), errors.end(), [=](const auto& item) { return item.error == error; });
}

bool has(const std::vector<mods::ModLoadErrorDetails>& errors, const std::string& id, LoadError error) {
    return std::any_of(errors.begin(), errors.end(), [&](const auto& item) {
        return item.mod_id == id && item.error == error;
    });
}

void scan() { require(mods::scan_mods().empty(), "unexpected scan error"); }

const std::string plain = "Caf\xc3\xa9-\xe6\xb0\xb4";
const std::string option_id = "icons";
const std::string old_mode = "old-choice";

Json order() {
    return {
        {"enabled_mods", {option_id}},
        {"mod_order", {option_id, plain}},
        {"latest_game_mode", old_mode}
    };
}

void pair(const fs::path& root) {
    auto info = manifest(option_id);
    info["config_schema"]["options"] = Json::array({
        {{"id", hd}, {"type", "Bool"}, {"name", "HD"}, {"default", true}}
    });
    loose(root / "mods" / "icons", info);
    pack(root / "mods" / fs::u8path(plain + ".rtz"));
}

bool allows_hd() {
    return baseline::texture_pack_option::allows(mods::get_mod_config_schema(option_id),
        [](const std::string& option) { return mods::get_mod_config_value(option_id, option); });
}

void round_trip(const fs::path& root, mods::ModContentTypeId texture) {
    pair(root);
    loose(root / "mods" / "removed", manifest("removed"));
    scan();
    const auto item = mods::get_details_for_mod(plain);
    require(item && item->content_types == std::vector{texture} && mods::is_mod_enabled(plain), "fresh RTZ");
    require(allows_hd(), "initial HD");
    mods::set_mod_index("bt", plain, 0);
    mods::set_mod_index("bt", option_id, 1);
    mods::enable_mod(plain, false);
    mods::set_mod_config_value(option_id, hd, false);
    mods::set_mod_config_value(option_id, hd, true);
    mods::set_mod_config_value(option_id, hd, false);
    mods::set_latest_game_mode_id("before-rescan");
    fs::rename(root / "mods" / "removed", root / "removed");
    scan();
    require(!mods::is_mod_enabled(plain) && mods::get_mod_order_index(plain) == 0, "lost disabled RTZ or order");
    require(!mods::get_details_for_mod("removed") && !allows_hd(), "stale pack or lost HD setting");
    require(mods::get_latest_game_mode_id() == "before-rescan", "lost mode on immediate rescan");

    // Windows may keep a scanned ZIP open. Close the list before changing it
    // on disk, exactly as a restart with an externally damaged file would.
    mods::set_latest_game_mode_id("complete-list");
    require(mods::close_mods(), "release pack before repair");
    const auto file = root / "mods" / fs::u8path(plain + ".rtz");
    pack(file, nullptr, false);
    require(has(mods::scan_mods(), Error::MissingContent), "missing rt64.json not reported");
    require(mods::get_details_for_mod(option_id).has_value() && !mods::get_details_for_mod(plain),
        "missing content hid the valid pack");
    mods::set_latest_game_mode_id("during-repair");
    require(mods::close_mods(), "save with skipped pack");
    const auto partial = Json::parse(read(root / "mods.json"));
    require(partial.at("mod_order") == Json::array({plain, option_id}) &&
        partial.at("enabled_mods") == Json::array({option_id}) && partial.at("latest_game_mode") == "during-repair",
        "Play erased the skipped pack's order or enabled state");
    pack(file);
    scan();
    require(!mods::is_mod_enabled(plain) && mods::get_mod_order_index(plain) == 0,
        "repaired pack was enabled as new");

    mods::set_mod_index("bt", plain, 1);
    mods::set_mod_config_value(option_id, hd, true);
    mods::set_latest_game_mode_id(old_mode);
    std::string message;
    require(mods::finish_mod_writes(message) && message.empty(), "immediate terminal drain failed");
    require(mods::finish_mod_writes(message), "second shutdown");
    mods::set_latest_game_mode_id("late");
    require(Json::parse(read(root / "mods.json")) == order(), "terminal order, enabled state or mode wrong");
    require(Json::parse(read(root / "mod_config" / "icons.json")).at("storage").at(hd) == true, "lost last HD");
}

// Both the direct start and ordinary Play consult start_problem. The latter
// also displays the copied page and can rescan before committing any save.
void check_start(size_t type, bool allowed) {
    if (auto page = packs::view(); page.page)
        require(packs::request(page, {packs::Action::Rescan}), "request rescan");
    packs::tick(type, nullptr, nullptr);
    const auto state = packs::view();
    require(state.page && !state.busy && !state.page->notices.empty(), "missing launcher scan notice");
    require(state.page->editable == allowed && state.page->problem.empty() == allowed &&
        packs::start_problem(type).empty() == allowed, "direct and launcher scan admission disagree");
}

void read_failures(const fs::path& root, mods::ModContentTypeId texture) {
    const auto list = root / "mods.json";
    const auto backup = root / "mods.json.bak";
    const auto data = order().dump();
    put(list, data);
    put(root / "mods", "not a directory");
    require(has(mods::scan_mods(), Error::FileError), "folder open failure ignored");
    check_start(texture.value, false);
    mods::set_latest_game_mode_id("play");
    std::string reason;
    require(mods::flush_mod_writes(reason) && read(list) == data, "failed scan replaced known choices");
    fs::rename(root / "mods", root / "blocked-folder");
    pair(root);
    put(list, "{}");
    require(has(mods::scan_mods(), Error::SettingsReadFailed), "missing fields classified as first use");
    check_start(texture.value, false);
    require(mods::get_all_mod_details("bt").empty(), "first failed read enabled defaults");
    put(list, data);
    scan();
    require(!mods::is_mod_enabled(plain) && mods::get_mod_order_index(plain) == 1, "previous order unavailable");

    auto bad_order = order();
    bad_order["mod_order"] = {plain, 4};
    put(list, bad_order.dump());
    require(has(mods::scan_mods(), Error::SettingsReadFailed), "invalid order accepted");
    require(has(mods::get_mod_scan_errors(), Error::SettingsReadFailed), "host lost scan failure");
    require(!mods::is_mod_enabled(plain) && mods::get_mod_order_index(plain) == 1, "bad scan replaced state");
    mods::set_latest_game_mode_id("play");
    require(mods::flush_mod_writes(reason) && read(list) == bad_order.dump(), "Play rewrote failed order");
    put(backup, data);
    require(has(mods::scan_mods(), Error::SettingsRecovered), "good order backup unused");
    check_start(texture.value, true);
    mods::set_latest_game_mode_id("after-recovery");
    require(mods::flush_mod_writes(reason) && read(backup) == data, "failed primary destroyed good backup");
    require(Json::parse(read(list)).at("latest_game_mode") == "after-recovery", "recovered mode update");

    const auto settings = root / "mod_config" / "icons.json";
    put(settings, Json{{"mod_id", option_id}, {"storage", {{hd, "false"}}}}.dump());
    require(has(mods::scan_mods(), Error::SettingsReadFailed), "invalid HD type became default");
    put(root / "mod_config" / "icons.json.bak", Json{{"mod_id", option_id}, {"storage", {{hd, false}}}}.dump());
    require(has(mods::scan_mods(), Error::SettingsRecovered) && !allows_hd(), "HD backup not used");

    // A failure after a successful scan must preserve the actual list and settings.
    fs::rename(root / "mod_config", root / "known-config");
    put(root / "mod_config", "not a directory");
    require(has(mods::scan_mods(), Error::FileError), "missing mod directory silently accepted");
    require(!allows_hd() && mods::get_mod_order_index(plain) == 1, "partial scan replaced good list");
    const auto before = read(list);
    mods::set_latest_game_mode_id("play");
    require(mods::finish_mod_writes(reason) && read(list) == before, "mode change wrote partial scan");
}

void write_failures(const fs::path& root) {
    pair(root);
    auto list = root / "mods.json";
    const auto initial = order().dump();
    put(list, initial);
    scan();
    fs::create_directory(root / "mods.json.temp");
    mods::enable_mod(plain, true);
    std::string error;
    require(!mods::flush_mod_writes(error) && error.find("mods.json") != std::string::npos, "failed open reported success");
    require(has(mods::scan_mods(), Error::SettingsWriteFailed), "destructive rescan after failed write");
    require(!mods::close_mods() && mods::is_mod_enabled(plain), "unsaved choices lost on close");
    require(read(list) == initial, "initial settings lost");
    fs::rename(root / "mods.json.temp", root / "blocked-temporary");
    fs::create_directory(root / "mods.json.bak");
    require(!mods::flush_mod_writes(error) && read(list) == initial, "failed backup finalization");
    fs::rename(root / "mods.json.bak", root / "blocked-backup");
    put(root / "mods.json.bak.temp", "interrupted backup");
    require(mods::flush_mod_writes(error) && error.empty(), "failed write did not retry");
    require(read(root / "mods.json.bak") == initial, "stale staging file replaced the last good backup");
    scan();
    require(mods::is_mod_enabled(plain), "retry did not retain edits");

    fs::create_directory(root / "mod_config" / "icons.json.temp");
    mods::set_mod_config_value(option_id, hd, false);
    require(!mods::finish_mod_writes(error) && error.find("icons.json") != std::string::npos, "unsaved per-pack edit not reported");
    std::string repeated;
    require(!mods::finish_mod_writes(repeated) && repeated == error, "terminal error forgotten");
}

void selection(const fs::path& root, mods::ModContentTypeId texture) {
    const auto folder = root / "mods";
    auto request = manifest("request");
    request["dependencies"] = {"needed:1.2.0", "missing"};
    request["optional_dependencies"] = {"not_installed"};
    auto needed = manifest("needed");
    needed["enabled_by_default"] = false;
    auto future = manifest("future");
    future["minimum_recomp_version"] = "2.0.0";
    loose(folder / "request", request);
    loose(folder / "needed", needed);
    loose(folder / "future", future);
    loose(folder / "mixed", manifest("mixed"));
    put(folder / "mixed" / "mod_syms.bin", "sample marker");
    loose(folder / "patch", manifest("patch"));
    fs::remove(folder / "patch" / "rt64.json");
    put(folder / "patch" / "patch.bps", "sample marker");
    scan();
    auto mixed = mods::get_details_for_mod("mixed");
    auto patch = mods::get_details_for_mod("patch");
    require(mixed && mixed->has_code && !mixed->has_rom_patch && mixed->content_types.size() == 2,
        "mixed code and texture did not preserve the registered content identity");
    require(patch && patch->has_rom_patch && !patch->has_code && patch->content_types.size() == 1,
        "ROM patch not distinguished from code");
    const auto all = mods::get_all_mod_details("bt");
    require(std::any_of(all.begin(), all.end(), [](const auto& row) {
        return row.mod_id == "patch" && row.has_rom_patch && !row.has_code;
    }), "copied rows lost ROM patch identity");
    require(mods::is_mod_auto_enabled("needed"), "dependency not selected");
    const auto errors = mods::check_mod_selection("bt");
    require(errors.size() == 3 && has(errors, "request", LoadError::WrongDependencyVersion) &&
        has(errors, "request", LoadError::MissingDependency) &&
        has(errors, "future", LoadError::MinimumRecompVersionNotMet), "incorrect prospective check");
    mods::enable_mod("request", false);
    mods::enable_mod("future", false);
    require(mods::check_mod_selection("bt").empty(), "disabled requester still blocks Play");
    require(!packs::start_problem(texture.value).empty(), "mixed content and ROM patch must block Play");
    mods::enable_mod("mixed", false);
    mods::enable_mod("patch", false);
    require(packs::start_problem(texture.value).empty(), "disabled unsupported content still blocks Play");
    require(mods::close_mods(), "failed close before changing packs");

    auto invalid = manifest("duplicate_options");
    invalid["config_schema"]["options"] = Json::array({
        {{"id", "scale"}, {"type", "Number"}, {"name", "Scale"}},
        {{"id", "scale"}, {"type", "Bool"}, {"name", "Scaling"}, {"default", true}},
        {{"id", hd}, {"type", "Bool"}, {"name", "HD"}, {"default", true}}
    });
    loose(folder / "invalid", invalid);
    require(has(mods::scan_mods(), Error::InvalidManifestSchema) && !mods::get_details_for_mod("duplicate_options"),
        "duplicate option schema admitted");
    require(mods::close_mods(), "close after rejected schema");
    fs::rename(folder / "invalid", root / "rejected");

    auto other = manifest("same");
    other["game_id"] = "other";
    for (int pass = 0; pass < 2; ++pass) {
        pack(folder / "a.rtz", pass ? manifest("same") : other);
        pack(folder / "b.rtz", pass ? other : manifest("same"));
        pack(folder / "empty.rtz", manifest("same"), false);
        auto result = mods::scan_mods();
        require(has(result, Error::WrongGame) && has(result, Error::MissingContent) && result.size() == 2,
            "rejected pack reserved ID");
        auto found = mods::get_details_for_mod("same");
        require(found && found->content_types == std::vector{texture}, "valid same-ID pack hidden");
        require(mods::close_mods(), "failed close before swapping files");
    }
    pack(folder / "a.rtz", manifest("same"));
    pack(folder / "b.rtz", manifest("same"));
    require(has(mods::scan_mods(), Error::DuplicateMod) && !mods::get_details_for_mod("same"), "two valid IDs chose a winner");
#ifdef _WIN32
    pack(folder / "b.rtz", manifest("Same"));
    require(has(mods::scan_mods(), Error::DuplicateMod), "Windows config filename collision");
#endif
    pack(folder / "b.rtz", manifest("bad"), true, true);
    require(has(mods::scan_mods(), Error::InvalidZip) && !mods::get_details_for_mod("b") &&
        !mods::get_details_for_mod("bad") && mods::get_mod_filename("same") == folder / "a.rtz",
        "corrupt manifest became a default pack or hid a good companion");
    check_start(texture.value, true);
}

std::optional<fs::path> picked;
fs::path opened;

packs::Row row(const std::string& id) {
    const auto state = packs::view();
    for (const auto& pack : state.page->rows) {
        if (pack.id == id) return pack;
    }
    throw std::runtime_error("Expected editor row missing - " + id);
}

void editor(const fs::path& root, mods::ModContentTypeId texture) {
    using packs::Action;
    const auto directory = root / "mods";
    pair(root);
    for (const std::string id : {"code", "rom", "both", "empty"}) {
        const auto folder = directory / id;
        auto info = manifest(id);
        info["enabled_by_default"] = false;
        fs::create_directories(folder);
        put(folder / "mod.json", info.dump());
        if (id == "code" || id == "both") put(folder / "mod_syms.bin", "synthetic");
        if (id == "rom" || id == "both") put(folder / "patch.bps", "synthetic");
        if (id == "both") put(folder / "rt64.json", "{}");
    }
    auto saved = order();
    saved["mod_order"] = {option_id, "code", plain, "rom", "both", "empty"};
    put(root / "mods.json", saved.dump());
    scan();
    const auto tick = [&] {
        packs::tick(texture.value, [] { return picked; }, [](const fs::path& folder) { opened = folder; });
    };
    tick();
    auto act = [&](packs::Request request) {
        const auto before = packs::view();
        require(packs::request(before, std::move(request)) && packs::view().busy, "failed to queue edit");
        require(!packs::request(before, {Action::Rescan}), "queued over pending edit");
        tick();
        require(!packs::view().busy && !packs::request(before, {Action::Rescan}), "edited from stale page");
        return packs::view().page;
    };
    require(row("code").kind == "Code" && row("rom").kind == "ROM patch" &&
        row("both").kind == "Textures + code + ROM patch" && row("empty").kind == "No recognized content",
        "pack content labels");
    require(row(option_id).hd == true && !row(plain).hd.has_value() && !row(plain).enabled, "wrong initial rows");
    act({Action::Folder});
    require(opened == directory, "opened wrong profile folder");
    act({Action::Enable, plain, true});
    act({Action::HD, option_id, false});
    act({Action::Raise, plain});
    require(row(plain).enabled && mods::get_mod_order_index(plain) == 0 &&
        mods::get_mod_order_index("code") == 2, "compact position used instead of full order");
    act({Action::Lower, plain});
    act({Action::Rescan});
    require(row(plain).enabled && !allows_hd() && mods::get_mod_order_index(plain) == 1, "rescan lost edits");
    const auto list = read(root / "mods.json");
    act({Action::Import});
    require(read(root / "mods.json") == list, "cancel changed settings");
    picked = root / "broken.rtz";
    put(*picked, "not a ZIP");
    require(!act({Action::Import})->message.empty() && !fs::exists(directory / picked->filename()) &&
        read(*picked) == "not a ZIP", "copied or modified bad archive");
    pack(*picked, nullptr, false);
    require(!act({Action::Import})->message.empty() && !fs::exists(directory / picked->filename()),
        "import accepted a missing rt64.json");
    picked = root / "other.rtz";
    pack(*picked, manifest(option_id));
    const auto duplicate = read(*picked);
    require(!act({Action::Import})->message.empty() && !fs::exists(directory / picked->filename()) &&
        read(*picked) == duplicate, "copied duplicate ID or modified source");

    picked = root / "mode.rtz";
    auto mode = manifest("custom");
    mode["custom_gamemode"] = true;
    pack(*picked, mode);
    require(act({Action::Import})->message.find("custom game mode") != std::string::npos &&
        !fs::exists(directory / picked->filename()), "imported a custom game mode as a texture pack");
    pack(directory / "external.rtz", mode);
    require(act({Action::Rescan})->problem.find("custom game mode") != std::string::npos &&
        !row("custom").texture && row("custom").kind.find("custom game mode") != std::string::npos &&
        !packs::start_problem(texture.value).empty(), "external custom game mode missed");
    require(act({Action::Enable, "custom", false})->problem.empty() &&
        packs::start_problem(texture.value).empty(), "could not disable a custom game mode");

    // The old pack itself is no longer installed. On a case-insensitive
    // filesystem these two spellings still point at the same settings.
    picked = root / "orphan.rtz";
    pack(*picked, manifest("Legacy"));
    const auto orphan = root / "mod_config" / "Legacy.json";
    const auto backup = root / "mod_config" / "Legacy.json.bak";
    const auto old_data = Json{{"mod_id", "legacy"}, {"storage", Json::object()}}.dump();
    const auto valid_data = Json{{"mod_id", "Legacy"}, {"storage", Json::object()}}.dump();
#ifdef _WIN32
    put(root / "mod_config" / "legacy.json", old_data);
#else
    put(orphan, old_data);
#endif
    put(backup, valid_data);
    require(act({Action::Import})->imported.empty() && !fs::exists(directory / picked->filename()) &&
        read(orphan) == old_data && read(backup) == valid_data, "an aliased primary was hidden by a backup");
    put(orphan, "{");
    put(backup, old_data);
    require(act({Action::Import})->imported.empty() && !fs::exists(directory / picked->filename()) &&
        read(orphan) == "{" && read(backup) == old_data, "accepted a different pack's backup");
    put(backup, valid_data);
    require(act({Action::Import})->imported == "Legacy" && read(orphan) == "{" &&
        read(backup) == valid_data && has(mods::get_mod_scan_errors(), Error::SettingsRecovered),
        "correct backup could not restore a reinstalled pack");

    picked = root / u8"new-\u6c34.rtz";
    auto info = manifest("fresh");
    info["config_schema"]["options"] = Json::array({
        {{"id", hd}, {"type", "Enum"}, {"name", "HD"}, {"options", {"Off", "On"}}, {"default", "On"}}
    });
    pack(*picked, info);
    const auto bytes = read(*picked);
    const auto installed = directory / picked->filename();
    require(act({Action::Import})->imported == "fresh" && row("fresh").hd == true &&
        read(installed) == bytes && read(*picked) == bytes, "RTZ import or enum HD");
    act({Action::HD, "fresh", false});
    act({Action::Rescan});
    require(row("fresh").hd == false, "enum HD edit lost on rescan");
    pack(*picked, manifest("newer"));
    require(act({Action::Import})->imported.empty() && read(installed) == bytes &&
        !mods::get_details_for_mod("newer"), "replaced an existing filename");
    picked = installed;
    require(act({Action::Import})->imported.empty() && read(installed) == bytes, "self import");

    for (const std::string id : {"first", "second"}) {
        auto requester = manifest(id);
        requester["dependencies"] = {"code"};
        loose(directory / id, requester);
    }
    const auto blocked = act({Action::Rescan});
    require(row("code").required && blocked->problem.find("first") != std::string::npos &&
        blocked->problem.find("second") != std::string::npos && !packs::start_problem(texture.value).empty(),
        "missing requesters for unsupported code");
    require(!act({Action::Enable, "first", false})->problem.empty(), "second requester lost");
    require(act({Action::Enable, "second", false})->problem.empty() &&
        packs::start_problem(texture.value).empty() && !row("code").required, "could not clear refusal");

    auto missing = manifest("incomplete");
    missing["dependencies"] = {"absent"};
    loose(directory / "missing", missing);
    require(act({Action::Rescan})->problem.find("absent") != std::string::npos &&
        !packs::start_problem(texture.value).empty(), "missing dependency passed");
    require(act({Action::Enable, "incomplete", false})->problem.empty() &&
        packs::start_problem(texture.value).empty(), "retry after disabling incomplete pack");
}

void end_without_explicit_flush(const fs::path& root) {
    {
        mods::ModContext local;
        local.register_game("bt");
        local.set_mods_config_path(root / "mods.json");
        local.set_mod_config_directory(root / "mod_config");
        require(local.scan_mod_folder(root / "mods").empty(), "fresh local scan");
        local.set_latest_game_mode_id("final");
    }
    require(Json::parse(read(root / "mods.json")).at("latest_game_mode") == "final", "End skipped pending mode");
}

} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 3, "expected case and disposable parent");
        const std::string name = argv[1];
        fs::create_directories(argv[2]);
        const auto root = fs::path(argv[2]) /
            (name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())) / u8"\u6c34";
        require(fs::create_directories(root), "expected a fresh test directory");
        project_version = recomp::Version(1, 0, 0);
        recomp::register_config_path(root);
        recomp::GameEntry game{};
        game.display_name = "Pack settings test";
        game.game_id = u8"settings-test";
        game.mod_game_id = "bt";
        require(recomp::register_game(game), "register game");
        mods::initialize_mods();
        const auto texture = mods::register_mod_content_type({"rt64.json", true, nullptr, nullptr, nullptr});
        require(mods::register_mod_container_type("rtz", {texture}, false), "register RTZ");
        if (name == "round-trip") round_trip(root, texture);
        else if (name == "read-errors") read_failures(root, texture);
        else if (name == "write-errors") write_failures(root);
        else if (name == "selection") selection(root, texture);
        else if (name == "end") end_without_explicit_flush(root);
        else if (name == "editor") editor(root, texture);
        else throw std::runtime_error("unknown test case");
        std::cout << "PASS pack settings " << name << '\n';
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "FAIL pack settings " << error.what() << '\n';
        return 1;
    }
}
