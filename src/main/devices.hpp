#pragma once
#include <filesystem>
#include "ultramodern/ultramodern.hpp"

// Device session for the baseline engine; host/player builds also drive the minimum host
// and texture-pack registration.
namespace baseline {
enum class RenderMode { Original, Display };
ultramodern::renderer::WindowHandle open_devices(const std::filesystem::path& root,
    ultramodern::renderer::GraphicsApi api, unsigned seconds, RenderMode render_mode);
void close_devices();
#ifdef BASELINE_PLAYER
void register_texture_packs();
#endif
void load_input_script(const std::filesystem::path& path);
// QA only (--report-at-script-end yes): request the existing issue report once when the script completes.
void set_report_at_script_end(bool enabled);
ultramodern::renderer::callbacks_t renderer_callbacks();
ultramodern::audio_callbacks_t audio_callbacks();
ultramodern::input::callbacks_t input_callbacks();
void update_gfx(void*);
void vi_complete();
bool quit_was_requested();
// Logs and records a failure that ends in a lifecycle stop (lifecycle and audio RSP reasons).
// Never a dialog here: main shows the first retained text after terminal closure.
void retain_terminal_error(const char* message) noexcept;
}
