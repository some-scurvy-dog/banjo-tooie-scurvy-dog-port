#pragma once
// Native frontend render owner: the sole RT64 render-hook set, renderer
// publication and the render-thread status read back by the settings menu.
// Status itself is declared once, by the presentation configuration owner.
#include "game/presentation_config.hpp"

struct SDL_Window;
namespace RT64 {
struct Application;
}

namespace baseline::host::render {
// Installs the Init/Draw/Deinit hooks; this is the only SetRenderHooks call.
void install();
// After successful RT64 setup: publish one complete renderer set. Throws for an
// incomplete set or for a repeat before Deinit has withdrawn the previous one.
void publish_renderer(RT64::Application&, SDL_Window*);
// Render-thread observations as of the latest Draw.
Status vsync_status() noexcept;
Status aspect_status() noexcept;
bool effective_vsync() noexcept;
}
