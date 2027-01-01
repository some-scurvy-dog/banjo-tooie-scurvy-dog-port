#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace baseline::packs {
struct Row {
    std::string id, title, file, kind, required_by;
    bool enabled = false, required = false, texture = false;
    std::optional<bool> hd;
    std::optional<size_t> higher, lower; // Indices in Runtime's full list for this game.
};
struct Page {
    std::vector<Row> rows;
    std::vector<std::string> notices;
    std::string problem, message, imported;
    bool editable = true;
};

enum class Action { Import, Folder, Rescan, Enable, HD, Raise, Lower };
struct Request {
    Action action;
    std::string id{};
    bool value = false;
};

// Only the renderer chooses a tab. All file operations and runtime API calls
// belong to the SDL owner. A stale frame cannot edit a newly scanned list.
inline bool open_tab = false;
struct View {
    std::shared_ptr<const Page> page;
    bool busy;
};
namespace detail {
inline std::mutex mutex;
inline std::shared_ptr<const Page> page;
inline std::optional<Request> pending;
inline bool busy = false;
}
inline View view() {
    std::lock_guard lock(detail::mutex);
    return {detail::page, detail::busy};
}
inline bool request(const View& source, Request action) {
    std::lock_guard lock(detail::mutex);
    if (!source.page || source.busy || detail::busy || source.page != detail::page) return false;
    detail::pending = std::move(action);
    detail::busy = true;
    return true;
}

using Choose = std::optional<std::filesystem::path> (*)();
using ShowFolder = void (*)(const std::filesystem::path&);
// SDL thread, after Runtime scans and before the launcher consumes Play.
void tick(size_t texture_type, Choose choose, ShowFolder show_folder);
std::string start_problem(size_t texture_type);
}
