// SDL owner of pregame pack edits. Runtime owns pack discovery, dependencies,
// persistence and activation. RT64 alone can report actual texture replacement.
#include "texture_pack_menu.hpp"
#include "texture_pack_notice.hpp"
#include "texture_pack_option.hpp"
#include "state_mod.hpp"
#include "librecomp/mods.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace baseline::packs {
namespace {
namespace fs = std::filesystem;
namespace mods = recomp::mods;
using texture_pack_notice::path_text;
using Mods = std::vector<mods::ModDetails>;

bool texture_only(const mods::ModDetails& mod, size_t type) {
    return !mod.custom_gamemode && !mod.has_code && !mod.has_rom_patch && mod.content_types.size() == 1 &&
        mod.content_types.front().value == type;
}

// Follow only required edges, back to the packs whose own switches the player
// can turn off. Cycles and a shared dependency must not hide another requester.
std::string requesters(const Mods& all, const std::string& id) {
    std::vector<std::string> work{id};
    std::unordered_set<std::string> seen{id};
    std::string names;
    for (size_t i = 0; i < work.size(); ++i) {
        for (const auto& parent : all) {
            if (seen.contains(parent.mod_id)) continue;
            const bool direct = mods::is_mod_enabled(parent.mod_id);
            if (!direct && !mods::is_mod_auto_enabled(parent.mod_id)) continue;
            for (const auto& dependency : parent.dependencies) {
                if (dependency.optional || dependency.mod_id != work[i]) continue;
                seen.insert(parent.mod_id);
                work.push_back(parent.mod_id);
                if (direct) {
                    if (!names.empty()) names += ", ";
                    names += parent.display_name + " (" + parent.mod_id + ")";
                }
                break;
            }
        }
    }
    return names;
}

std::string blocking_selection(const Mods& all, size_t texture_type) {
    const auto issues = mods::check_mod_selection("bt");
    std::string id, reason;
    if (!issues.empty()) {
        id = issues.front().mod_id;
        reason = mods::error_to_string(issues.front().error) + " " + issues.front().error_param;
    }
    else {
        for (const auto& item : all) {
            if (!mods::is_mod_enabled(item.mod_id) && !mods::is_mod_auto_enabled(item.mod_id)) continue;
            if (texture_only(item, texture_type) && item.runtime_toggleable) continue;
            id = item.mod_id;
            if (item.custom_gamemode) reason = "requires a custom game mode";
            else reason = item.content_types.empty() ? "no recognized content" : "only texture packs are supported";
            break;
        }
    }
    if (id.empty()) return {};
    auto found = std::find_if(all.begin(), all.end(), [&](const auto& item) { return item.mod_id == id; });
    const auto title = found == all.end() || found->display_name == id ? id : found->display_name + " (" + id + ")";
    std::string result = title + " - " + reason + ". ";
    if (mods::is_mod_enabled(id)) result += "Disable this item in Mods. ";
    auto users = requesters(all, id);
    if (!users.empty()) result += "Required by " + users + ". Disable the requesting packs in Mods.";
    return result;
}

std::optional<bool> hd_setting(const std::string& id) {
    const auto& schema = mods::get_mod_config_schema(id);
    auto option = schema.options_by_id.find(texture_pack_option::id);
    if (option == schema.options_by_id.end() || option->second >= schema.options.size() ||
        !texture_pack_option::valid(schema.options[option->second])) return {};
    return texture_pack_option::allows(schema, [&](const std::string& key) {
        return mods::get_mod_config_value(id, key);
    });
}

bool scan_blocked(const mods::ModOpenErrorDetails& issue) {
    using Error = mods::ModOpenError;
    return issue.error == Error::SettingsReadFailed || issue.error == Error::SettingsWriteFailed ||
        issue.error == Error::DoesNotExist || issue.error == Error::NotAFileOrFolder ||
        issue.error == Error::FileError || issue.error == Error::DuplicateMod;
}

std::string scan_message(const mods::ModOpenErrorDetails& issue) {
    auto notice = path_text(issue.mod_path.filename()) + " - " + mods::error_to_string(issue.error);
    if (!issue.error_param.empty()) notice += " (" + issue.error_param + ")";
    return notice;
}

Page current_page(size_t texture_type) {
    Page page;
    for (const auto& issue : mods::get_mod_scan_errors()) {
        if (scan_blocked(issue)) page.editable = false;
        page.notices.push_back(scan_message(issue));
    }
    const auto all = mods::get_all_mod_details("bt");
    page.problem = page.editable ? blocking_selection(all, texture_type) :
        "Fix the scan error and refresh the list before playing.";
    std::optional<size_t> previous_texture;
    for (const auto& mod : all) {
        Row row;
        row.id = mod.mod_id;
        row.title = mod.display_name.empty() ? row.id : mod.display_name;
        row.file = path_text(mods::get_mod_filename(row.id).filename());
        row.enabled = mods::is_mod_enabled(row.id);
        row.required = mods::is_mod_auto_enabled(row.id);
        if (row.required) row.required_by = requesters(all, row.id);
        row.texture = texture_only(mod, texture_type);
        if (row.texture) {
            row.kind = "Texture pack";
            row.hd = hd_setting(row.id);
            row.higher = previous_texture;
            if (previous_texture) page.rows[*previous_texture].lower = page.rows.size();
            previous_texture = page.rows.size();
        }
        else {
            const bool includes_texture = std::any_of(mod.content_types.begin(), mod.content_types.end(),
                [texture_type](auto item) { return item.value == texture_type; });
            if (includes_texture) row.kind = "Textures";
            if (mod.has_code) row.kind += row.kind.empty() ? "Code" : " + code";
            if (mod.has_rom_patch) row.kind += row.kind.empty() ? "ROM patch" : " + ROM patch";
            if (row.kind.empty()) row.kind = mod.content_types.empty() ? "No recognized content" : "Unknown content";
            if (mod.custom_gamemode) row.kind += " - requires a custom game mode";
        }
        page.rows.push_back(std::move(row));
    }
    return page;
}

bool same_name(const fs::path& first, const fs::path& second) {
#ifdef _WIN32
    return CompareStringOrdinal(first.c_str(), -1, second.c_str(), -1, TRUE) == CSTR_EQUAL;
#else
    return first == second;
#endif
}

std::string import_id(const fs::path& source, recomp::config::Config& options) {
    if (source.extension() != ".rtz" || !fs::is_regular_file(source))
        throw std::runtime_error("Choose a texture pack with the .rtz extension.");
    mods::ModOpenError error;
    mods::ZipModFileHandle archive(source, error);
    if (error != mods::ModOpenError::Good) throw std::runtime_error(mods::error_to_string(error));
    if (!archive.file_exists("rt64.json")) throw std::runtime_error("The pack needs rt64.json at its top level.");
    bool present = false;
    const auto bytes = archive.read_file("mod.json", present);
    if (archive.read_error != mods::ModOpenError::Good) throw std::runtime_error("Cannot read this pack's mod.json.");
    if (!present) return path_text(source.stem());

    mods::ModManifest manifest{};
    std::string detail;
    error = mods::parse_manifest(manifest, bytes, detail, &options);
    if (error != mods::ModOpenError::Good) throw std::runtime_error(mods::error_to_string(error) + " " + detail);
    if (manifest.mod_game_ids != std::vector<std::string>{"bt"})
        throw std::runtime_error("This pack is for a different game.");
    if (manifest.custom_gamemode)
        throw std::runtime_error("This pack requires a custom game mode.");
    return manifest.mod_id;
}

void import_pack(const fs::path& source, Page& result, size_t type) {
    recomp::config::Config options;
    const auto id = import_id(source, options);
    if (id.empty() || id.find_first_of("/\\:") != std::string::npos || id.find('\0') != std::string::npos)
        throw std::runtime_error("Invalid pack ID.");
    const auto directory = mods::get_mods_directory();
    const auto target = directory / source.filename();
    if (!fs::is_directory(fs::symlink_status(directory))) throw std::runtime_error("Check the mods folder.");
    if (fs::exists(fs::symlink_status(target)))
        throw std::runtime_error("That filename is already in Mods. No files changed.");

    // Include packs just added outside the launcher in the collision check.
    mods::scan_mods();
    result = current_page(type);
    if (!result.editable) throw std::runtime_error("Resolve the scan error before importing.");
    for (const auto& row : result.rows) {
        if (same_name(fs::u8path(id + ".json"), fs::u8path(row.id + ".json")))
            throw std::runtime_error("Already installed as " + row.file + ". No files changed.");
        const auto installed = mods::get_mod_filename(row.id);
        if (!installed.empty() && fs::equivalent(installed, source))
            throw std::runtime_error("That file is already installed.");
    }
    // Removed packs can still own settings. Use the scanner's schema-aware
    // reader, including backup recovery. A good backup must never hide a
    // different pack's ID in the primary (for example Icons vs icons).
    options.set_id(id);
    bool other_owner = false;
    const bool readable = options.load_config([&](const nlohmann::json& saved) {
        const auto owner = saved.find("mod_id");
        if (owner == saved.end() || !owner->is_string()) return false;
        if (*owner != id) other_owner = true;
        return *owner == id;
    });
    if (other_owner || !readable)
        throw std::runtime_error("Check the existing settings for " + id + " before importing. No files changed.");
    if (!fs::copy_file(source, target, fs::copy_options::none))
        throw std::runtime_error("The pack could not be copied.");
    mods::scan_mods();
    result = current_page(type);
    if (!result.editable || mods::get_mod_filename(id) != target)
        throw std::runtime_error("Copied the file, but it could not be added. Check the scan results.");
    result.imported = id;
    result.message = "Imported " + path_text(target.filename()) + ".";
}

void edit(const Request& action, const Page& old) {
    auto row = std::find_if(old.rows.begin(), old.rows.end(), [&](const Row& item) { return item.id == action.id; });
    if (row == old.rows.end()) throw std::runtime_error("Select the pack again.");
    switch (action.action) {
    case Action::Enable:
        if (!row->texture && action.value) throw std::runtime_error("Only texture packs can be enabled.");
        mods::enable_mod(row->id, action.value);
        if (mods::is_mod_enabled(row->id) != action.value) throw std::runtime_error("The pack could not be changed.");
        break;
    case Action::HD: {
        if (!row->hd || !row->texture) throw std::runtime_error("No HD option for this pack.");
        const auto& schema = mods::get_mod_config_schema(row->id);
        const auto& option = schema.options.at(schema.options_by_id.at(texture_pack_option::id));
        if (option.type == recomp::config::ConfigOptionType::Bool)
            mods::set_mod_config_value(row->id, option.id, action.value);
        else
            mods::set_mod_config_value(row->id, option.id, uint32_t(action.value));
        break;
    }
    case Action::Raise:
    case Action::Lower: {
        auto destination = action.action == Action::Raise ? row->higher : row->lower;
        if (destination) mods::set_mod_index("bt", row->id, *destination);
        break;
    }
    default: break;
    }
}

} // namespace

std::string start_problem(size_t texture_type) {
    for (const auto& issue : mods::get_mod_scan_errors()) {
        if (scan_blocked(issue)) return scan_message(issue) + ". Open Mods and refresh the list before playing.";
    }
    const auto all = mods::get_all_mod_details("bt");
    if (state_mod::requested) {
        const auto issues = mods::check_mod_selection("bt");
        if (!issues.empty()) return issues.front().mod_id + " - " + mods::error_to_string(issues.front().error);
        bool found = false;
        for (const auto& item : all) {
            if (!mods::is_mod_enabled(item.mod_id) && !mods::is_mod_auto_enabled(item.mod_id)) continue;
            if (item.mod_id != state_mod::id || !mods::get_mod_filename(item.mod_id).empty() ||
                !item.has_code || item.has_rom_patch || item.custom_gamemode || !item.dependencies.empty() ||
                item.content_types.size() != 1)
                return "The state test requires the selected sample alone. Check " + item.mod_id + ".";
            found = true;
        }
        if (!found) return "The selected state sample was not found or is disabled.";
        return {};
    }
    return blocking_selection(all, texture_type);
}

void tick(size_t texture_type, Choose choose, ShowFolder show_folder) {
    std::optional<Request> work;
    std::shared_ptr<const Page> old;
    {
        std::lock_guard lock(detail::mutex);
        if (detail::page && !detail::pending) return;
        work.swap(detail::pending);
        old = detail::page;
    }

    Page page;
    try {
        if (!work) page = current_page(texture_type);
        else if (work->action == Action::Folder) {
            show_folder(mods::get_mods_directory());
            page = current_page(texture_type);
        }
        else if (work->action == Action::Rescan) {
            mods::scan_mods();
            page = current_page(texture_type);
            if (page.editable) page.message = "Refreshed the pack list.";
        }
        else if (!old->editable) throw std::runtime_error("Fix the problem and refresh the list first.");
        else if (work->action == Action::Import) {
            auto source = choose();
            if (source) import_pack(*source, page, texture_type);
            else {
                page = current_page(texture_type);
                page.message = "Import cancelled.";
            }
        }
        else {
            edit(*work, *old);
            std::string error;
            if (!mods::flush_mod_writes(error)) throw std::runtime_error(error + ". Refresh the list to retry.");
            page = current_page(texture_type);
        }
    }
    catch (const std::exception& failure) {
        page = current_page(texture_type);
        page.message = failure.what();
    }
    std::lock_guard lock(detail::mutex);
    detail::page = std::make_shared<const Page>(std::move(page));
    detail::busy = false;
}
}
