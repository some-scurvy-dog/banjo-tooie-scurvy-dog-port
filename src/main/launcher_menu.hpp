#pragma once
#include <functional>
#include <string>

namespace baseline::host { struct Snapshot; }
namespace baseline::launcher {
struct ImportResult {
    bool available = false;
    std::string message;
};
enum class Action { Play, Import };
// Initialize before runtime threads. The import callback runs only in tick(),
// on the SDL/main owner, never from the renderer or after Play. Leave it empty
// when Easy Setup owns the ROM and the player must skip the Import row.
void initialize(bool enabled, bool rom_available, std::function<ImportResult()> import_rom,
    std::function<void()> prepare_play = {});
bool active() noexcept;
bool ready_to_play() noexcept;
// Render thread: one pending action, consumed on the main thread by tick().
void request(Action) noexcept;
void tick();
void game_started() noexcept;
// Render thread, in the existing Inspector frame. Settings use the host menu.
void draw(const host::Snapshot&);
}
