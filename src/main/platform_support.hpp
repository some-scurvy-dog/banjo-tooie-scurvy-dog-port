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
}
