#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <span>

namespace tooie::save_persistence {
// The startup owner verifies both Eep16k files while the profile is locked.
// Published before start_game, then immutable during the runtime's final read.
using SaveImage = std::array<std::uint8_t, 2048>;
inline bool expected_save_set = false;
inline void (*read_initial_save)(const std::filesystem::path&, std::span<char>) = nullptr;

// Updated under the runtime's save-buffer lock. A receipt covers exactly the
// snapshot written and successfully finalized, not merely a queued write.
inline std::atomic_uint64_t written{0}, persisted{0}, failed{0};
inline void buffer_changed() noexcept { written.fetch_add(1, std::memory_order_release); }
inline std::uint64_t generation() noexcept { return written.load(std::memory_order_acquire); }
inline void acknowledge(std::uint64_t generation, bool success) noexcept {
    (success ? persisted : failed).store(generation, std::memory_order_release);
}
inline bool complete(std::uint64_t generation) noexcept {
    return generation != 0 && persisted.load(std::memory_order_acquire) >= generation;
}
inline bool unsuccessful(std::uint64_t generation) noexcept {
    return generation != 0 && failed.load(std::memory_order_acquire) >= generation;
}
}
