#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

namespace tooie::platform {
// Lowercase hexadecimal. false selects SHA-1; true selects SHA-256.
std::string digest(std::span<const uint8_t> bytes,bool sha256);
std::string file_sha256(const std::filesystem::path& path);
std::filesystem::path executable_path();
// Starts an ordinary launcher after releasing storage. The child still
// selects its own ordinary root, which must match the previous lock.
void relaunch(const std::filesystem::path& profile, const std::string& identity);
}
