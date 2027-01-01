#pragma once

#include <filesystem>
#include <string>

namespace baseline::state_mod {
inline constexpr char id[] = "bt_state_sample";
// Written only at startup, before the mod scan and worker threads.
inline bool requested = false;
std::string prepare(const std::filesystem::path& path);
}
