#pragma once
// Native presentation boundary: host preference mapping, targeted RT64
// UserConfiguration updates, the startup settings word and the guest
// publication acknowledgement. Widescreen and cutscene decisions stay in guest C.
#include "ultramodern/config.hpp"
#include <cstdint>

namespace RT64 {
struct Application;
struct SharedQueueResources;
struct UserConfiguration;
}

namespace baseline::host::render {
// Also used by the render-thread status getters in main/frontend_render.hpp.
enum class Status { Pending, Applied, Unsupported };

// Before RT64 setup: copy the latched startup preferences into the application.
void configure_startup(RT64::Application&);
// Maps a host output-rate option (2 display, 3 manual, otherwise original) and manual target.
void preference_rate(ultramodern::renderer::GraphicsConfig&, int option, int manual_hz);

// Graphics owner: targeted writes under the shared configuration lock. Each
// returns false when nothing changes and throws for an invalid request before
// writing anything.
bool update_rate(RT64::UserConfiguration&, RT64::SharedQueueResources&,
    const ultramodern::renderer::GraphicsConfig& old_config, const ultramodern::renderer::GraphicsConfig& new_config);
bool update_resolution(RT64::UserConfiguration&, RT64::SharedQueueResources&, int scale);
bool update_filters(RT64::UserConfiguration&, RT64::SharedQueueResources&, int texture_filter, int output_filter);

// Once per process, before the guest starts.
void latch_startup(bool pillarbox_capable);
// Present thread: never blocks; Pending when the configuration lock is busy.
Status reconcile_aspect(RT64::SharedQueueResources&, uint32_t settings, uint32_t publication);

// Startup settings plus live requests, read by the guest. Zero before
// latch_startup apart from the live wide request.
uint32_t settings_word() noexcept;
// Latest guest acknowledgement; not proof of displayed pixels.
uint32_t publication_word() noexcept;
void publish_guest(uint32_t generation, uint32_t flags) noexcept;
}
