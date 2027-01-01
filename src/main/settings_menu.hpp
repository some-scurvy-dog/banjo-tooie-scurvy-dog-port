#pragma once
// Settings menu widget tree: draws from one immutable Snapshot and queues only
// the host's typed Requests. Render thread, between Inspector newFrame and endFrame.

namespace baseline::host {
struct Snapshot;
void draw_menu(const Snapshot&, bool before_game = false);
}
