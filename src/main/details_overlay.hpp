#pragma once

#include "details_sample.hpp"

namespace baseline::host::details {
// Render thread only, inside an existing ImGui frame. Caller owns visibility;
// this passive overlay takes no input, queues no action, and reads no game memory.
void draw(const Snapshot& sample = {});
// Render owner calls once per actual UI draw callback, even while Details is
// hidden. This measures callback cadence, not scanout, GPU time or guest updates.
void note_render(Clock::time_point now = Clock::now());
}
