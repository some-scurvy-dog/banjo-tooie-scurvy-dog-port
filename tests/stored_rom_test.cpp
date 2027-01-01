// Exercise the runtime's public ROM selection and later game-start read
// with an authored 64-byte image under a disposable build directory.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>
#include "librecomp/game.hpp"
#include "xxHash/xxh3.h"

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;
using Result = recomp::RomValidationError;

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void write(const fs::path& file, const Bytes& data) {
    std::ofstream output(file, std::ios::binary);
    output.write(reinterpret_cast<const char*>(data.data()), data.size());
    output.close();
    require(bool(output), "Unable to prepare test data");
}

static Bytes read(const fs::path& file) {
    std::ifstream input(file, std::ios::binary);
    require(bool(input), "Expected file was removed");
    return Bytes(std::istreambuf_iterator<char>{input}, {});
}

int main(int argc, char** argv) try {
    require(argc == 2, "Expected a test directory");
    const auto root = fs::path(argv[1]) / std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    require(fs::create_directories(root), "Test directory already exists");
    Bytes image{0x80, 0x37, 0x12, 0x40};
    image.resize(64, 0xa5);
    auto swapped = image;
    for (size_t i = 0; i < swapped.size(); i += 2) std::swap(swapped[i], swapped[i + 1]);

    recomp::GameEntry entry{};
    entry.display_name = "Test";
    entry.internal_name = "test";
    entry.game_id = u8"test";
    entry.rom_hash = XXH3_64bits(image.data(), image.size());
    entry.is_enabled = true;
    recomp::register_config_path(root);
    require(recomp::register_game(entry), "Test registration failed");
    const auto stored = root / entry.stored_filename();
    const auto source = root / u8"input-\u03bb.v64";
    auto stage = stored;
    stage += ".new";
    write(source, swapped);
    write(stored, swapped);
    require(recomp::select_rom(stored, entry.game_id) == Result::FailedToStore, "Replaced selected input in place");
    require(read(stored) == swapped, "Selected input changed");
    const auto alias = root / "alias";
    fs::create_hard_link(stored, alias);
    require(recomp::select_rom(alias, entry.game_id) == Result::FailedToStore, "Replaced an alias of the selected input");
    require(read(stored) == swapped && read(alias) == swapped, "Alias changed");
    fs::remove(alias);

    const Bytes partial{0x80, 0x37, 0x12, 0x40};
    write(stage, partial);
    require(recomp::select_rom(source, entry.game_id) == Result::FailedToStore, "Reused a reserved file");
    require(read(stored) == swapped && read(stage) == partial, "Failed staging overwrote an existing file");
    fs::remove(stage);
    require(recomp::select_rom(stage, entry.game_id) == Result::FailedToOpen, "Absent input was accepted");
    require(recomp::select_rom(source, entry.game_id) == Result::Good, "Byte conversion failed");
    require(read(stored) == image && read(source) == swapped && !fs::exists(stage), "Wrong stored bytes");
    require(recomp::load_stored_rom(entry.game_id), "Valid final read failed");
    require(std::ranges::equal(image, recomp::get_rom()), "Incorrect final game bytes");
    write(stage, partial);
    require(recomp::select_rom(source, entry.game_id) == Result::Good, "Unchanged ROM required a rewrite");
    require(read(stage) == partial, "Reused unrelated staging file");
    fs::remove(stage);
    recomp::check_all_stored_roms();
    require(recomp::is_rom_valid(entry.game_id), "Missing eligibility after valid discovery");

    write(stored, partial);
    recomp::check_all_stored_roms();
    require(!recomp::is_rom_valid(entry.game_id) && read(stored) == partial, "Discovery deleted or accepted a short ROM");
    require(recomp::select_rom(stored, entry.game_id) == Result::NotARom, "Truncated name field accepted");
    write(stored, image);
    recomp::check_all_stored_roms();
    require(recomp::is_rom_valid(entry.game_id), "Discovery failed after repair");
    write(stored, partial);
    require(!recomp::load_stored_rom(entry.game_id) && !recomp::is_rom_valid(entry.game_id),
        "Changed ROM at final read kept the game eligible");
    require(read(stored) == partial, "Final read deleted a changed ROM");
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
