// Public RT64 method wiring follows RecompFrontend's rt64_render_context.cpp.
// Reference: deps/RecompFrontend/recompui/src/renderer/rt64_render_context.cpp.
// RecompFrontend translation units stay unlinked; HOST selects authored baseline hooks.
#include "devices.hpp"
#include "game_test.hpp"
#if TOOIE_BASELINE_HOST && defined(BASELINE_PLAYER)
#include "../../include/first_person_aim_abi.h"
#include "recomp.h"
#endif
#ifdef BASELINE_PLAYER
#include "guest_clock.hpp"
#include "frontend_input_preference.hpp"
#include "issue_evidence.hpp"
#endif
#include "input.hpp"
#ifdef BASELINE_TERMINAL_FENCE
#include "runtime_lifecycle.hpp"
#endif
#if TOOIE_BASELINE_HOST
#include "minimum_host.hpp"
#include "main/frontend_render.hpp"
#include "main/launcher_menu.hpp"
#include "game/presentation_config.hpp"
#if BASELINE_RENDERER_COMPARISON
#error Minimum host and developer comparison own different Inspectors; select one
#endif
#endif
#include <fstream>
#if defined(BASELINE_VI_CONTROLLER_CYCLE)
#include "ultramodern/dp-freeze.hpp"
#endif
#include "librecomp/game.hpp"
#ifdef BASELINE_PLAYER
#include "librecomp/mods.hpp"
#include "ultramodern/error_handling.hpp"
#include "texture_pack_notice.hpp"
#include "texture_pack_option.hpp"
#include "texture_pack_menu.hpp"
#include "player_startup.hpp"
#include <unordered_map>
#endif
#include "SDL.h"
#if defined(_WIN32)
#include "SDL_syswm.h"
// Runtime's lean Windows include omits the COM bases required by DXC headers.
#include <objbase.h>
#endif
#include "hle/rt64_application.h"
#include "hle/rt64_state.h"
#include "hle/rt64_rsp.h"
#include "hle/rt64_rdp.h"
#include "hle/rt64_interpreter.h"
#include "hle/rt64_shared_queue_resources.h"
#ifdef BASELINE_PLAYER
#include "render/rt64_texture_cache.h"
#endif
#include <algorithm>
#include <array>
#include <bit>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <string>
#include <string_view>
#include <cstdio>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <vector>

namespace baseline {
namespace {
SDL_Window* window = nullptr;
// Set before the renderer starts. The SDL owner alone records observations.
bool hidden_game_test = false;
bool hidden_requires_display2 = false;
bool hidden_window_failed = false;
uint64_t hidden_window_ticks = 0;

bool window_still_hidden() {
#if defined(_WIN32)
    const auto flags = SDL_GetWindowFlags(window);
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!(flags & SDL_WINDOW_HIDDEN) || (flags & (SDL_WINDOW_SHOWN | SDL_WINDOW_INPUT_FOCUS | SDL_WINDOW_FULLSCREEN_DESKTOP)) ||
        !SDL_GetWindowWMInfo(window, &wm) || wm.subsystem != SDL_SYSWM_WINDOWS)
        return false;
    const HWND handle = wm.info.win.window;
    if (!IsWindow(handle) || IsWindowVisible(handle)) return false;
    if (!hidden_requires_display2) return true;
    MONITORINFOEXW monitor{};
    monitor.cbSize = sizeof(monitor);
    return GetMonitorInfoW(MonitorFromWindow(handle, MONITOR_DEFAULTTONULL), reinterpret_cast<MONITORINFO*>(&monitor)) &&
        std::wstring_view(monitor.szDevice) == L"\\\\.\\DISPLAY2";
#else
    return false;
#endif
}
SDL_AudioDeviceID audio = 0;
uint32_t audio_frequency = 0;
std::mutex audio_mutex;
#ifdef TOOIE_TEST_OPENING_AUDIO
#include "../../tests/opening_audio.inc"
#endif
std::filesystem::path data_root;
RenderMode selected_render_mode = RenderMode::Original;
std::chrono::steady_clock::time_point quit_at;
bool start_requested = false;
bool quit_requested = false;
#ifdef BASELINE_TERMINAL_FENCE
bool lifecycle_stop_seen = false; // SDL owner; lifecycle is single-use per process.
void report_lifecycle_failure() noexcept {
    try {
        const auto failure = tooie::lifecycle::failure();
        if (!failure) {
            baseline::retain_terminal_error("Runtime stopped without a recorded failure.");
        } else {
            try {
                std::rethrow_exception(failure);
            } catch (const std::exception& error) {
                baseline::retain_terminal_error(error.what());
            } catch (...) {
                baseline::retain_terminal_error("Unknown runtime failure.");
            }
        }
    } catch (...) {
        baseline::retain_terminal_error("Runtime failure details could not be retrieved.");
    }
}
#endif
bool managed_storage = false;
#ifdef BASELINE_PLAYER
bool start_refused = false;
std::function<void()> prepare_direct_start;
recomp::mods::ModContentTypeId texture_content{};
struct TexturePack { size_t order; std::filesystem::path path; };
std::mutex texture_pack_mutex;
std::unordered_map<std::string, TexturePack> texture_packs;
std::atomic<bool> texture_packs_pending = false;
void enable_texture_pack(recomp::mods::ModContext& context, const recomp::mods::ModHandle& mod) {
    const auto& id = mod.manifest.mod_id;
    // RecompFrontend parity: a declared HD option decides at load whether this pack is applied.
    const bool allowed = texture_pack_option::allows(context.get_mod_config_schema(id),
        [&](const std::string& option) { return context.get_mod_config_value(id, option); });
    if (!allowed) {
        std::fprintf(stderr, "baseline texture-pack held by its HD option: %s\n", id.c_str());
    }
    // Order and path are read before the lock, even when the pack is then erased.
    const TexturePack pack{context.get_mod_order_index(id), mod.manifest.mod_root_path};
    std::lock_guard lock(texture_pack_mutex);
    if (allowed) {
        texture_packs.insert_or_assign(id, pack);
    } else {
        texture_packs.erase(id);
    }
    texture_packs_pending.store(true, std::memory_order_release);
}
void disable_texture_pack(recomp::mods::ModContext&, const recomp::mods::ModHandle& mod) {
    std::lock_guard lock(texture_pack_mutex);
    texture_packs.erase(mod.manifest.mod_id);
    texture_packs_pending.store(true, std::memory_order_release);
}
void apply_texture_packs(RT64::TextureCache& cache) {
    if (!texture_packs_pending.exchange(false, std::memory_order_acq_rel)) {
        return;
    }
    std::vector<TexturePack> packs;
    {
        std::lock_guard lock(texture_pack_mutex);
        for (const auto& entry : texture_packs) {
            packs.push_back(entry.second);
        }
    }
    // Earlier mod entries override later ones; no runtime lock is held here.
    std::sort(packs.begin(), packs.end(), [](const auto& a, const auto& b) { return a.order > b.order; });
    std::vector<RT64::ReplacementDirectory> directories;
    for (const auto& pack : packs) {
        std::fprintf(stderr, "baseline texture-pack source=%zu order=%zu name=%s\n",
            directories.size(), pack.order, texture_pack_notice::path_text(pack.path.filename()).c_str());
        directories.emplace_back(pack.path);
    }
    cache.waitForGPUUploads();
    bool loaded = true;
    if (directories.empty()) {
        cache.clearReplacementDirectories();
    } else {
        loaded = cache.loadReplacementDirectories(directories);
    }
    if (!loaded) {
        cache.clearReplacementDirectories();
        std::fputs("baseline texture-pack filesystem load failed; using original textures\n", stderr);
    }
    std::fprintf(stderr, "baseline texture-pack count=%zu filesystem_loaded=%s\n", packs.size(), loaded ? "true" : "false");
}
#endif
std::atomic<bool> quit_published = false;
std::atomic<bool> initial_vi_ready = false;
std::mutex input_mutex;
input::Player input_player;
// Same critical section/publication as Player's physical input.
uint32_t physical_aim_sample = 0, physical_aim_policy = 0;
#if !TOOIE_BASELINE_HOST
SDL_GameController* gamepad = nullptr;
bool gamepad_enabled = false;
#endif
uint64_t input_now() {
    return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
#if !TOOIE_BASELINE_HOST
void select_gamepad() {
    if (gamepad || !gamepad_enabled) {
        return;
    }
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        // Recognition precedes the open; a failed open leaves gamepad null and the scan continues.
        if (!SDL_IsGameController(i)) {
            continue;
        }
        gamepad = SDL_GameControllerOpen(i);
        if (gamepad) {
            std::fprintf(stderr, "baseline gamepad opened instance=%d\n",
                SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gamepad)));
            break;
        }
    }
}
input::State gamepad_state() {
    input::State out;
    if (!gamepad || !SDL_GameControllerGetAttached(gamepad)) {
        return out;
    }
    const auto button = [](SDL_GameControllerButton b) { return SDL_GameControllerGetButton(gamepad, b) != 0; };
    if (button(SDL_CONTROLLER_BUTTON_A)) out.buttons |= 0x8000;
    if (button(SDL_CONTROLLER_BUTTON_B)) out.buttons |= 0x4000;
    if (button(SDL_CONTROLLER_BUTTON_START)) out.buttons |= 0x1000;
    if (button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) out.buttons |= 0x0020;
    if (button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) out.buttons |= 0x0010;
    if (button(SDL_CONTROLLER_BUTTON_DPAD_UP)) out.buttons |= 0x0800;
    if (button(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) out.buttons |= 0x0400;
    if (button(SDL_CONTROLLER_BUTTON_DPAD_LEFT)) out.buttons |= 0x0200;
    if (button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) out.buttons |= 0x0100;
    if (SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16384) out.buttons |= 0x2000;
    const auto rx = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTX);
    const auto ry = SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_RIGHTY);
    if (rx < -16384) out.buttons |= 0x0002;
    if (rx > 16384) out.buttons |= 0x0001;
    if (ry < -16384) out.buttons |= 0x0008;
    if (ry > 16384) out.buttons |= 0x0004;
    out.x = input::axis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTX));
    out.y = -input::axis(SDL_GameControllerGetAxis(gamepad, SDL_CONTROLLER_AXIS_LEFTY));
    return out;
}
// Transient mapped activity aborts a script even if neutral by the end of this pump.
bool controller_activity(const SDL_Event& e) {
    if (!gamepad) {
        return false;
    }
    const auto id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gamepad));
    if (e.type == SDL_CONTROLLERBUTTONDOWN && e.cbutton.which == id) {
        const auto b = e.cbutton.button;
        const bool face_or_start = b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B ||
            b == SDL_CONTROLLER_BUTTON_START;
        const bool shoulder = b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;
        const bool dpad = b >= SDL_CONTROLLER_BUTTON_DPAD_UP && b <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT;
        return face_or_start || shoulder || dpad;
    }
    if (e.type != SDL_CONTROLLERAXISMOTION || e.caxis.which != id) {
        return false;
    }
    const auto moved_axis = e.caxis.axis;
    const auto value = e.caxis.value;
    if (moved_axis == SDL_CONTROLLER_AXIS_LEFTX || moved_axis == SDL_CONTROLLER_AXIS_LEFTY) {
        return input::axis(value) != 0;
    }
    if (moved_axis == SDL_CONTROLLER_AXIS_RIGHTX || moved_axis == SDL_CONTROLLER_AXIS_RIGHTY) {
        return value < -16384 || value > 16384;
    }
    return moved_axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT && value > 16384;
}
#endif
std::atomic<bool> keyboard_observed{false};
#if !TOOIE_BASELINE_HOST
uint32_t pressed_keys = 0;
Uint32 input_window_id = 0;
bool input_focused = false;
enum InputMask : uint32_t {
    ButtonA = 0x8000, ButtonB = 0x4000, ButtonZ = 0x2000, ButtonStart = 0x1000,
    ButtonL = 0x0020, ButtonR = 0x0010,
    CUp = 0x0008, CDown = 0x0004, CLeft = 0x0002, CRight = 0x0001,
    DUp = 0x0800, DDown = 0x0400, DLeft = 0x0200, DRight = 0x0100,
    StickUp = 1u << 16, StickDown = 1u << 17, StickLeft = 1u << 18, StickRight = 1u << 19
};
uint32_t key_mask(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_W: return StickUp;
    case SDL_SCANCODE_S: return StickDown;
    case SDL_SCANCODE_A: return StickLeft;
    case SDL_SCANCODE_D: return StickRight;
    case SDL_SCANCODE_J: return ButtonA;
    case SDL_SCANCODE_K: return ButtonB;
    case SDL_SCANCODE_SPACE: return ButtonZ;
    case SDL_SCANCODE_RETURN: return ButtonStart;
    case SDL_SCANCODE_Q: return ButtonL;
    case SDL_SCANCODE_E: return ButtonR;
    case SDL_SCANCODE_UP: return CUp;
    case SDL_SCANCODE_DOWN: return CDown;
    case SDL_SCANCODE_LEFT: return CLeft;
    case SDL_SCANCODE_RIGHT: return CRight;
    case SDL_SCANCODE_T: return DUp;
    case SDL_SCANCODE_G: return DDown;
    case SDL_SCANCODE_F: return DLeft;
    case SDL_SCANCODE_H: return DRight;
    default: return 0;
    }
}
#endif

// Callback failures terminate the disposable process, never report successful service.
[[noreturn]] void fail(const char* message, bool sdl = true) {
    if (sdl) {
        std::fprintf(stderr, "baseline device failure: %s (SDL: %s)\n", message, SDL_GetError());
    } else {
        std::fprintf(stderr, "baseline device failure: %s\n", message);
    }
    std::fflush(stderr);
    std::quick_exit(EXIT_FAILURE);
}

// Audio callbacks run on guest threads (osAi* shims) or the startup thread (init_audio);
// under the fence both catch an exception as one recorded lifecycle failure. The error
// unwinds (releasing audio_mutex); the SDL owner quits, the fence admits the saver's final
// drain only after guest quiescence, and the process exits 1. Otherwise it ends as before.
[[noreturn]] void audio_fail(const char* message, bool sdl = true) {
#ifdef BASELINE_TERMINAL_FENCE
    if (tooie::lifecycle::enabled()) {
        std::string text = message;
        if (sdl) {
            const char* detail = SDL_GetError();
            text += std::string(" (SDL: ") + (detail ? detail : "") + ")";
        }
        std::fprintf(stderr, "baseline device failure: %s\n", text.c_str());
        std::fflush(stderr);
        throw std::runtime_error("Audio device failure: " + text);
    }
#endif
    fail(message, sdl);
}

// Runtime owns SP/DP delivery; RT64's core callback must not duplicate it.
void check_interrupts() {}

ultramodern::renderer::SetupResult map_result(RT64::Application::SetupResult result) {
    using Out = ultramodern::renderer::SetupResult;
    using In = RT64::Application::SetupResult;
    switch (result) {
    case In::Success: return Out::Success;
    case In::DynamicLibrariesNotFound: return Out::DynamicLibrariesNotFound;
    case In::InvalidGraphicsAPI: return Out::InvalidGraphicsAPI;
    case In::GraphicsAPINotFound: return Out::GraphicsAPINotFound;
    case In::GraphicsDeviceNotFound: return Out::GraphicsDeviceNotFound;
    }
    fail("Unknown RT64 setup result");
}

// This owns only the public renderer contract and its register storage.
class StockRenderer final : public ultramodern::renderer::RendererContext {
    const RenderMode mode = selected_render_mode;
    bool display_rate_seen = false;
    uint32_t observed_display_rate = 0;
    std::array<uint8_t, 0x40> header{};
    std::array<uint8_t, 0x1000> dmem{}, imem{};
    std::array<uint32_t, 9> registers{};
    std::unique_ptr<RT64::Application> app;
#ifdef BASELINE_PLAYER
    uint32_t diagnostic_task_sequence = 0;
    void record_graphics(uint32_t kind, const OSTask* task = nullptr) {
        issue_evidence::GraphicsRecord record{};
        record.kind = kind;
        if (task) {
            record.task_sequence = diagnostic_task_sequence;
            record.data_ptr = task->t.data_ptr;
            record.data_size = task->t.data_size;
        }
        record.swap_chain_rate = get_display_framerate(); // Release renderer lock before recorder lock.
        record.resolution = int(app->userConfig.resolutionMultiplier);
        record.output_rate = int(app->userConfig.refreshRate);
        record.manual_hz = app->userConfig.refreshRateTarget;
        record.texture_filter = !app->userConfig.threePointFiltering;
        record.output_filter = int(app->userConfig.filtering);
        issue_evidence::record(record);
    }
#endif
public:
    StockRenderer(uint8_t* rdram, ultramodern::renderer::WindowHandle handle, bool developer) {
        using namespace ultramodern::renderer;
        setup_result = SetupResult::DynamicLibrariesNotFound;
        chosen_api = GraphicsApi::Auto;
        if (developer != bool(BASELINE_RENDERER_COMPARISON)) fail("Developer mode differs from selected baseline admission");
        RT64::Application::Core core{};
#if defined(_WIN32)
        // RT64 would otherwise create its own visible window for a null handle.
        if (hidden_game_test && !handle.window) fail("Missing hidden RT64 window", false);
        core.window = handle.window;
#elif defined(__linux__)
        core.window = handle;
#endif
        core.HEADER = header.data();
        core.RDRAM = rdram;
        core.DMEM = dmem.data();
        core.IMEM = imem.data();
        core.checkInterrupts = check_interrupts;
        core.MI_INTR_REG = &registers[0];
        core.DPC_START_REG = &registers[1];
        core.DPC_END_REG = &registers[2];
        core.DPC_CURRENT_REG = &registers[3];
        core.DPC_STATUS_REG = &registers[4];
        core.DPC_CLOCK_REG = &registers[5];
        core.DPC_BUFBUSY_REG = &registers[6];
        core.DPC_PIPEBUSY_REG = &registers[7];
        core.DPC_TMEM_REG = &registers[8];
        auto* vi = get_vi_regs();
        core.VI_STATUS_REG = &vi->VI_STATUS_REG;
        core.VI_ORIGIN_REG = &vi->VI_ORIGIN_REG;
        core.VI_WIDTH_REG = &vi->VI_WIDTH_REG;
        core.VI_INTR_REG = &vi->VI_INTR_REG;
        core.VI_V_CURRENT_LINE_REG = &vi->VI_V_CURRENT_LINE_REG;
        core.VI_TIMING_REG = &vi->VI_TIMING_REG;
        core.VI_V_SYNC_REG = &vi->VI_V_SYNC_REG;
        core.VI_H_SYNC_REG = &vi->VI_H_SYNC_REG;
        core.VI_LEAP_REG = &vi->VI_LEAP_REG;
        core.VI_H_START_REG = &vi->VI_H_START_REG;
        core.VI_V_START_REG = &vi->VI_V_START_REG;
        core.VI_V_BURST_REG = &vi->VI_V_BURST_REG;
        core.VI_X_SCALE_REG = &vi->VI_X_SCALE_REG;
        core.VI_Y_SCALE_REG = &vi->VI_Y_SCALE_REG;
        RT64::ApplicationConfiguration config;
        config.useConfigurationFile = false;
        config.detectDataPath = false;
        config.dataPath = data_root / (managed_storage ? "cache" : "rt64");
        app = std::make_unique<RT64::Application>(core, config);
        auto& user = app->userConfig;
        user.developerMode = bool(BASELINE_RENDERER_COMPARISON);
        user.resolution = RT64::UserConfiguration::Resolution::Manual;
        user.resolutionMultiplier = 1;
        user.downsampleMultiplier = 1;
        user.aspectRatio = RT64::UserConfiguration::AspectRatio::Original;
        user.extAspectRatio = RT64::UserConfiguration::AspectRatio::Original;
        user.antialiasing = RT64::UserConfiguration::Antialiasing::None;
        // Comparison selects Manual refresh before the render mode selects Display or Original.
        if (BASELINE_RENDERER_COMPARISON)
            user.refreshRate = RT64::UserConfiguration::RefreshRate::Manual;
        else if (mode == RenderMode::Display)
            user.refreshRate = RT64::UserConfiguration::RefreshRate::Display;
        else
            user.refreshRate = RT64::UserConfiguration::RefreshRate::Original;
        user.refreshRateTarget = 60;
        user.internalColorFormat = RT64::UserConfiguration::InternalColorFormat::Standard;
        // Explicit requests stay exact; the default request is RT64 Automatic with its own creation fallback.
        const auto requested_api = get_graphics_config().api_option;
        if (requested_api == GraphicsApi::D3D12)
            user.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::D3D12;
        else if (requested_api == GraphicsApi::Vulkan)
            user.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
        else
            user.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Automatic;
        // Request triple buffering; the backend determines the actual swap-chain image count.
        user.displayBuffering = RT64::UserConfiguration::DisplayBuffering::Triple;
        // Comparison keeps Console presentation; otherwise Display mode presents early.
        // A later host configure_startup may still overwrite these initial settings.
        if (!BASELINE_RENDERER_COMPARISON && mode == RenderMode::Display)
            app->enhancementConfig.presentation.mode = RT64::EnhancementConfiguration::Presentation::Mode::PresentEarly;
        else
            app->enhancementConfig.presentation.mode = RT64::EnhancementConfiguration::Presentation::Mode::Console;
#if TOOIE_BASELINE_HOST
        host::render::configure_startup(*app);
#endif
        uint32_t thread_id = 0;
#if defined(_WIN32)
        thread_id = handle.thread_id;
#endif
        const auto rt64_result = app->setup(thread_id);
        setup_result = map_result(rt64_result);
        if (setup_result == SetupResult::Success) {
            const bool owners_missing = !app->device || !app->swapChain || !app->interpreter || !app->state ||
                !app->workloadQueue || !app->presentQueue || !app->sharedQueueResources
#if TOOIE_BASELINE_HOST
                || !app->presentGraphicsWorker
#endif
                ;
            if (owners_missing) {
                std::fprintf(stderr, "baseline RT64 setup returned Success with missing owners; rejecting admission\n");
                setup_result = SetupResult::DynamicLibrariesNotFound;
            }
        }
        // API admission uses the setup_result updated by the owner check above.
        if (setup_result == SetupResult::Success) {
            switch (app->chosenGraphicsAPI) {
            case RT64::UserConfiguration::GraphicsAPI::D3D12:
                chosen_api = GraphicsApi::D3D12;
                break;
            case RT64::UserConfiguration::GraphicsAPI::Vulkan:
                chosen_api = GraphicsApi::Vulkan;
                break;
            default:
                fail("RT64 chose undeclared graphics API");
            }
            // RT64 may have replaced its initially logged device during setup.
            const auto& device = app->device->getDescription();
            std::string name = device.name.empty() ? "Unknown" : device.name;
            for (char& c : name) {
                if (static_cast<unsigned char>(c) < 32 || c == 127) c = ' ';
            }
            std::fprintf(stderr, "baseline renderer-device requested_api=%d chosen_api=%d vendor=0x%X driver_raw=0x%llX name=%s\n",
                int(requested_api), int(chosen_api), unsigned(device.vendor),
                static_cast<unsigned long long>(device.driverVersion), name.c_str());
            // An explicit D3D12 request (QA or engineering --api d3d12; the default never asks for
            // it) must run D3D12. RT64's Windows creation fallback and its vendor compatibility
            // override can both create Vulkan instead; that is refused, never reported as D3D12.
            if (requested_api == GraphicsApi::D3D12 && chosen_api != GraphicsApi::D3D12)
                fail("Requested D3D12 but RT64 created another graphics API; no fallback accepted", false);
            if (!hidden_game_test) app->setFullScreen(false);
#if TOOIE_BASELINE_HOST
            host::render::publish_renderer(*app,window);
#endif
#if BASELINE_RENDERER_COMPARISON
            app->processDeveloperShortcut(RT64::Application::DeveloperShortcut::Inspector);
#endif
        }
        const auto runtime_config = get_graphics_config();
        std::fprintf(stderr, "baseline renderer-settings mode=%s refresh=%d presentation=%d comparison=%d setup=%d rt64_setup=%d rr_option=%d rr_manual_value=%d vi_original_rate=unobserved\n",
            mode == RenderMode::Display ? "display" : "original", int(user.refreshRate),
            int(app->enhancementConfig.presentation.mode), int(bool(BASELINE_RENDERER_COMPARISON)),
            int(setup_result), int(rt64_result), int(runtime_config.rr_option), runtime_config.rr_manual_value);
        std::fprintf(stderr, "baseline renderer setup=%d original=%d chosen_api=%d\n",
            int(setup_result), int(rt64_result), int(chosen_api));
    }
    ~StockRenderer() override { shutdown(); }
    bool valid() override { return app && setup_result == ultramodern::renderer::SetupResult::Success; }
    bool update_config(const ultramodern::renderer::GraphicsConfig& old_config,
        const ultramodern::renderer::GraphicsConfig& new_config) override {
#if BASELINE_PLAYER
        if (!valid()) fail("Config update on invalid renderer");
        try {
            if (host::render::update_rate(app->userConfig, *app->sharedQueueResources, old_config, new_config)) {
                std::fprintf(stderr, "baseline output-rate config-applied rr_option=%d rr_manual_value=%d owner=gfx presented=unobserved\n",
                    int(new_config.rr_option), new_config.rr_manual_value);
                record_graphics(issue_evidence::GraphicsRecord::ConfigApplied);
                return true;
            }
        } catch (const std::exception& error) {
            fail(error.what());
        }
#else
        if (old_config != new_config) fail("Graphics config changed outside declared condition");
#endif
        return false;
    }
    void enable_instant_present() override {
        if (!valid()) fail("Instant present on invalid renderer");
        // This ultramodern API is outside the immutable RT64 mode selection.
        fail("Ultramodern instant-present API invoked outside declared static selection");
    }
    void send_dl(const OSTask* task) override {
        if (!valid() || !task) fail("Display list on invalid renderer");
#ifdef BASELINE_PLAYER
        apply_texture_packs(*app->textureCache);
        ++diagnostic_task_sequence;
        record_graphics(issue_evidence::GraphicsRecord::ParseBegin, task);
#endif
        app->state->rsp->reset();
        app->interpreter->loadUCodeGBI(task->t.ucode & 0x3FFFFFF, task->t.ucode_data & 0x3FFFFFF, true);
        app->processDisplayLists(app->core.RDRAM, task->t.data_ptr & 0x3FFFFFF, 0, true);
#ifdef BASELINE_PLAYER
        record_graphics(issue_evidence::GraphicsRecord::ParseEnd, task);
#endif
    }
    void send_dummy_workload(uint32_t fb) override {
        if (!valid()) fail("Dummy workload on invalid renderer");
#ifdef BASELINE_PLAYER
        record_graphics(issue_evidence::GraphicsRecord::DummyBegin);
#endif
        app->state->listProcessBegin();
        app->state->rdp->setColorImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, fb);
        app->state->rdp->setOtherMode(0x382C30, 0);
        app->state->rdp->fillRect(0, 0, 320 << 2, 240 << 2);
        app->state->fullSync();
        app->state->listProcessEnd();
#ifdef BASELINE_PLAYER
        record_graphics(issue_evidence::GraphicsRecord::DummyEnd);
#endif
    }
    void update_screen() override {
        if (!valid()) fail("Screen update on invalid renderer");
#if BASELINE_PLAYER
        record_graphics(issue_evidence::GraphicsRecord::ScreenBegin);
        const int resolution = host::requested_resolution();
        if (host::render::update_resolution(app->userConfig, *app->sharedQueueResources, resolution)) {
            std::fprintf(stderr, "baseline resolution config-applied scale=%d owner=gfx presented=unobserved\n", resolution);
        }
        const int texture_filter = host::requested_texture_filter();
        const int output_filter = host::requested_output_filter();
        if (host::render::update_filters(app->userConfig, *app->sharedQueueResources, texture_filter, output_filter)) {
            std::fprintf(stderr, "baseline filtering config-applied texture=%d output=%d owner=gfx presented=unobserved\n",
                texture_filter, output_filter);
        }
        const auto requested = host::requested_output_rate();
        auto config = ultramodern::renderer::get_graphics_config(); // Graphics owner only after startup.
        host::render::preference_rate(config, requested.option, requested.manual_hz);
        if (config != ultramodern::renderer::get_graphics_config())
            ultramodern::renderer::set_graphics_config(config);
#endif
        app->updateScreen();
#ifdef BASELINE_PLAYER
        record_graphics(issue_evidence::GraphicsRecord::ScreenEnd);
#endif
        const uint32_t rate = get_display_framerate();
        const bool first_nonzero_rate = !display_rate_seen && rate != 0;
        const bool rate_changed = display_rate_seen && rate != observed_display_rate;
        if (first_nonzero_rate || rate_changed) {
            display_rate_seen = true;
            observed_display_rate = rate;
            std::fprintf(stderr, "baseline renderer-display-rate mode=%s refresh=%d presentation=%d swap_chain_rate=%u conservative_eligible=%d vi_original_rate=unobserved\n",
                mode == RenderMode::Display ? "display" : "original", int(app->userConfig.refreshRate),
                int(app->enhancementConfig.presentation.mode), rate, int(mode == RenderMode::Display && rate > 60));
        }
    }
    void shutdown() override {
        if (app) {
            app->end();
            app.reset();
        }
    }
    uint32_t get_display_framerate() const override {
        if (!app || !app->sharedQueueResources) return 0;
        std::lock_guard guard(app->sharedQueueResources->configurationMutex);
        return app->sharedQueueResources->swapChainRate;
    }
    float get_resolution_scale() const override { return 1.0f; }
};

// Maintain a real S16 stereo queue; at >=100 ms queued it keeps one frame in 2^n, as BK does. The player applies only its
// master volume in queue_samples and reports one VI fewer queued frames, as BK does;
// engineering builds queue unscaled samples and report the raw count.
void set_frequency(uint32_t frequency) {
    if (frequency < 1000 || frequency > 192000) {
        std::fprintf(stderr, "baseline audio context: requested_rate=%u\n", static_cast<unsigned>(frequency));
        audio_fail("Unsupported audio frequency", false);
    }
    std::lock_guard guard(audio_mutex);
    if (audio && audio_frequency == frequency) return;
    if (audio) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
        while (SDL_GetQueuedAudioSize(audio)) {
            if (std::chrono::steady_clock::now() >= deadline) {
                std::fprintf(stderr, "baseline audio context: old_rate=%u requested_rate=%u device=%u (SDL: %s)\n",
                    static_cast<unsigned>(audio_frequency), static_cast<unsigned>(frequency), static_cast<unsigned>(audio), SDL_GetError());
                std::fprintf(stderr, "baseline audio context: queued_bytes=%u\n", static_cast<unsigned>(SDL_GetQueuedAudioSize(audio)));
                audio_fail("Old-rate audio did not drain", false);
            }
            SDL_Delay(1);
        }
        SDL_CloseAudioDevice(audio);
        audio = 0;
    }
    SDL_AudioSpec desired{}, obtained{};
    desired.freq = int(frequency);
    desired.format = AUDIO_S16SYS;
    desired.channels = 2;
    desired.samples = 512;
    audio = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (!audio || obtained.freq != int(frequency) || obtained.channels != 2 || obtained.format != AUDIO_S16SYS) {
        std::fprintf(stderr, "baseline audio context: requested_freq=%d requested_format=%u requested_channels=%u obtained_freq=%d obtained_format=%u obtained_channels=%u device=%u\n",
            desired.freq, static_cast<unsigned>(desired.format), static_cast<unsigned>(desired.channels),
            obtained.freq, static_cast<unsigned>(obtained.format), static_cast<unsigned>(obtained.channels), static_cast<unsigned>(audio));
        audio_fail("SDL audio format admission failed");
    }
    audio_frequency = frequency;
#ifdef TOOIE_TEST_OPENING_AUDIO
    if (opening::enabled) ++opening::output.generation;
#endif
    SDL_PauseAudioDevice(audio, 0);
}
#ifdef BASELINE_PLAYER
// F6, guarded by audio_mutex: accelerated guest audio is discarded. The next
// submit/query clears after any applied edge, including a complete hold/release
// between audio calls; rate and revision are sampled under the same clock lock.
uint32_t audio_clock_revision = 0;
bool accelerated_audio_locked() {
    const auto clock = tooie::guest_clock::applied();
    if (clock.revision != audio_clock_revision) {
        audio_clock_revision = clock.revision;
        if (audio)
            SDL_ClearQueuedAudio(audio);
    }
    return clock.rate > 1U;
}
#endif
void queue_samples(int16_t* samples, size_t count) {
    if ((count & 1) || count > std::numeric_limits<Uint32>::max() / sizeof(int16_t) || (count && !samples))
        audio_fail("Invalid audio samples");
    if (!count)
        return;
    std::lock_guard guard(audio_mutex);
    if (!audio)
        audio_fail("Audio submitted before frequency admission");
#ifdef BASELINE_PLAYER
    if (accelerated_audio_locked())
        return;
#endif
#ifdef TOOIE_TEST_OPENING_AUDIO
    if (opening::enabled) opening::output.offered += count / 2;
    // Observe game production before the test-only mute. Count a chunk
    // only when SDL accepts its corresponding silent output below.
    const bool produced_audio = opening::enabled &&
        std::any_of(samples, samples + count, [](int16_t v) { return v != 0; });
#endif
    static std::vector<int16_t> corrected; // Reused only under audio_mutex; SDL_QueueAudio copies.
    corrected.resize(count);
    for (size_t i = 0; i < count; i += 2) {
        corrected[i] = samples[i + 1];
        corrected[i + 1] = samples[i];
    }
#if TOOIE_BASELINE_HOST && defined(BASELINE_PLAYER)
    // One SDL-owner atomic per chunk, after channel order and before queueing.
    // 100 leaves samples untouched; 0 still queues silence, so queued-frame
    // feedback and chunk cadence are unchanged.
    host::apply_master_volume(corrected.data(), count, host::requested_master_volume());
#endif
    // BK latency skip: n = whole 100 ms units already queued (at most 15); keep
    // every 2^n-th frame. Under 100 ms queued every frame is queued unchanged.
    const uint64_t queued_us = audio_frequency
        ? uint64_t(SDL_GetQueuedAudioSize(audio)) / (2 * sizeof(int16_t)) * 1000000 / audio_frequency : 0;
    if (const uint32_t factor = std::min<uint32_t>(uint32_t(queued_us / 100000), 15u)) {
        const size_t ratio = size_t(1) << factor, frames = (count / 2) / ratio;
        for (size_t i = 0; i < frames; ++i) {
            corrected[2 * i] = corrected[2 * ratio * i];
            corrected[2 * i + 1] = corrected[2 * ratio * i + 1];
        }
        count = frames * 2;
        if (!count)
            return; // Whole chunk skipped; nothing to queue.
    }
    const int queued = SDL_QueueAudio(audio, corrected.data(), Uint32(count * sizeof(int16_t)));
    if (queued)
        audio_fail("Audio queue failed");
#ifdef TOOIE_TEST_OPENING_AUDIO
    if (opening::enabled && queued == 0) {
        auto& totals = opening::output;
        totals.last_submit_us = opening::now_us();
        totals.kept += count / 2;
        ++totals.chunks;
        const auto worker = ultramodern::this_thread();
        if (opening::waiting_thread && worker && worker != opening::waiting_thread)
            ++totals.other_worker_chunks;
        if (produced_audio)
            ++totals.nonzero_chunks;
    }
#endif
}
size_t frames_remaining() {
    std::lock_guard guard(audio_mutex);
#ifdef BASELINE_PLAYER
    if (audio && accelerated_audio_locked())
        return 0; // Discarded; no normal query evidence.
#endif
    const size_t frames = audio ? SDL_GetQueuedAudioSize(audio) / (2 * sizeof(int16_t)) : 0;
#ifdef BASELINE_PLAYER
    const size_t reserve = audio_frequency / 60; // audio_mutex is held; subtract saturating.
    return frames > reserve ? frames - reserve : 0;
#else
    return frames;
#endif
}
void poll_input() {}
// QA --report-at-script-end: armed before the run; one completion latch, consumed by the main-thread tick.
std::atomic<bool> report_at_script_end{false}, script_end_report_sent{false}, script_end_report_pending{false};
void print_input_events(const input::Events& events) {
    for (size_t i = 0; i < events.count; ++i) {
        const auto& e = events.records[i];
        if (e.kind == input::Receipt::Start) {
            std::fprintf(stderr, "baseline input-script start=first-port0-read\n");
        } else if (e.kind == input::Receipt::StepEntry) {
            const auto& pad = e.step->state;
            char camera[64] = {};
            if (pad.rx || pad.ry)
                std::snprintf(camera, sizeof(camera), " rx=%.9g ry=%.9g", pad.rx, pad.ry);
            std::fprintf(stderr, "baseline input-script step=%zu kind=%s name=%s ms=%llu buttons=%04x x=%.9g y=%.9g%s\n",
                e.index, e.step->kind.c_str(), e.step->name.c_str(), (unsigned long long)e.step->ms,
                unsigned(pad.buttons), pad.x, pad.y, camera);
        } else if (e.kind == input::Receipt::Delivered) {
            std::fprintf(stderr, "baseline input-script delivered name=%s reads=%llu elapsed_ms=%llu\n",
                e.step->name.c_str(), (unsigned long long)e.reads, (unsigned long long)e.elapsed);
        } else {
            std::fprintf(stderr, "baseline input-script %s step=%zu reads=%llu elapsed_ms=%llu neutral_latch=1\n",
                e.reason, e.index, (unsigned long long)e.reads, (unsigned long long)e.elapsed);
            game_test::end_script(input::completed(e));
            // Callers print after unlocking the input mutex. Only an actual completion latches; an abort never does.
            if (input::completed(e) && report_at_script_end.load(std::memory_order_acquire) &&
                !script_end_report_sent.exchange(true, std::memory_order_acq_rel))
                script_end_report_pending.store(true, std::memory_order_release);
        }
    }
    if (events.count) {
        std::fflush(stderr);
    }
}
bool keyboard_input(int port, uint16_t* buttons, float* x, float* y) {
    if (port != 0) {
        return false;
    }
    *buttons = 0;
    *x = 0;
    *y = 0;
    if (quit_published.load(std::memory_order_acquire)) {
        return true;
    }
    input::Events events;
    input::State state;
    bool scripted;
    const auto now = input_now();
    {
        std::lock_guard guard(input_mutex);
        scripted = input_player.owns_port();
        const bool quit = quit_published.load(std::memory_order_acquire);
        state = input_player.read(now, quit, &events, game_test::ready());
        if (scripted && !quit) game_test::delivered(input_player.current_step(), state);
    }
    print_input_events(events);
    *buttons = state.buttons;
    *x = state.x;
    *y = state.y;
    if (!scripted && state.nonneutral() && !keyboard_observed.exchange(true, std::memory_order_relaxed)) {
        std::fprintf(stderr, "baseline keyboard-input port=0 buttons=%04x x=%.3f y=%.3f first_nonneutral=1 source=physical\n",
            unsigned(*buttons), *x, *y);
        std::fflush(stderr);
    }
    return true;
}
#ifdef BASELINE_PLAYER
void controller_rumble(int port, bool enabled) {
    std::lock_guard guard(input_mutex);
    tooie::input::set_rumble(port, enabled && !quit_published.load(std::memory_order_acquire) &&
        input_player.delivers_physical());
}
#endif
ultramodern::input::connected_device_info_t keyboard_device(int port) {
#ifdef BASELINE_PLAYER
    if (port == 0) return {ultramodern::input::Device::Controller, ultramodern::input::Pak::RumblePak};
#endif
    return {port == 0 ? ultramodern::input::Device::Controller : ultramodern::input::Device::None, ultramodern::input::Pak::None};
}
std::unique_ptr<ultramodern::renderer::RendererContext> create_renderer(uint8_t* rdram,
    ultramodern::renderer::WindowHandle handle, bool developer) {
    return std::make_unique<StockRenderer>(rdram, handle, developer);
}
}

#ifdef TOOIE_TEST_OPENING_AUDIO
extern "C" void tooie_opening_point(uint8_t* rdram, unsigned point, unsigned first, unsigned second) {
    opening::sample(rdram, point, first, second);
}
extern "C" void tooie_opening_sweep() {
    if (opening::enabled) ++opening::sweeps;
}
#endif

void load_input_script(const std::filesystem::path& path) {
    if (path.empty()) {
        return;
    }
    // The size cap precedes opening and parsing the stream.
    if (std::filesystem::file_size(path) > 16384) {
        throw std::runtime_error("Input script exceeds 16KiB");
    }
    std::ifstream file(path);
    auto plan = input::parse(file);
    game_test::validate(plan);
#ifdef TOOIE_TEST_OPENING_AUDIO
    opening::enabled = !plan.steps.empty() && plan.steps.front().name == "opening_start";
#endif
#ifdef BASELINE_PLAYER
    // Player QA paths may be Unicode, where the narrow conversion throws; log UTF-8.
    const auto shown = path.u8string();
    std::fprintf(stderr, "baseline input-script load path=%.*s steps=%zu checkpoint=terminal run_bound=explicit-seconds\n",
        int(shown.size()), reinterpret_cast<const char*>(shown.data()), plan.steps.size());
#else
    std::fprintf(stderr, "baseline input-script load path=%s steps=%zu checkpoint=terminal run_bound=explicit-seconds\n",
        path.string().c_str(), plan.steps.size());
#endif
    std::lock_guard guard(input_mutex);
    input_player = input::Player(std::move(plan));
}
void set_report_at_script_end(bool enabled) {
#if TOOIE_BASELINE_HOST && defined(BASELINE_PLAYER)
    report_at_script_end.store(enabled, std::memory_order_release);
    if (enabled) {
        std::fputs("baseline input-script report-at-end=1\n", stderr);
        std::fflush(stderr);
    }
#else
    // The request handling exists only on the selected host player route; never claim it is armed elsewhere.
    if (enabled) throw std::runtime_error("--report-at-script-end is unsupported in this build");
#endif
}

bool quit_was_requested() { return quit_published.load(std::memory_order_acquire); }
#ifdef BASELINE_PLAYER
void configure_managed_start(std::function<void()> prepare_direct_play) {
    managed_storage = true;
    prepare_direct_start = std::move(prepare_direct_play);
}

// Main thread after the runtime scan, before a Play click prepares any saves.
// The direct route and the actual handoff to the guest check the same selection.
std::string pack_start_problem() {
    return packs::start_problem(texture_content.value);
}

void register_texture_packs() {
    texture_content = recomp::mods::register_mod_content_type({
        .content_filename = "rt64.json", .allow_runtime_toggle = true,
        .on_enabled = enable_texture_pack, .on_disabled = disable_texture_pack, .on_reordered = nullptr
    });
    if (!recomp::mods::register_mod_container_type("rtz", {texture_content}, false))
        throw std::runtime_error("Texture pack registration failed");
}
#endif

ultramodern::renderer::WindowHandle open_devices(const std::filesystem::path& root,
    ultramodern::renderer::GraphicsApi api, unsigned seconds, RenderMode render_mode, int qa_rate, bool qa_trot_toggle,
    bool qa_hidden) {
    hidden_game_test = qa_hidden;
    hidden_window_failed = false;
    hidden_window_ticks = 0;
    selected_render_mode = render_mode;
    data_root = root;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
        throw std::runtime_error(SDL_GetError());

#ifdef BASELINE_PLAYER
    constexpr const char* window_title = "Banjo-Tooie: Scurvy Dog Port";
#else
    constexpr const char* window_title = "Banjo-Tooie baseline";
#endif
    const char* required_display = std::getenv("TOOIE_REQUIRED_DISPLAY_NAME");
    hidden_requires_display2 = hidden_game_test && required_display;
    int display_index = -1;
    SDL_Rect display_bounds{};
    if (required_display) {
        if (std::string_view(required_display) != "\\\\.\\DISPLAY2")
            throw std::runtime_error("Required test display must be exact Windows DISPLAY2");
#if defined(_WIN32)
        struct CanonicalMonitor {
            HMONITOR handle = nullptr;
            RECT bounds{};
            unsigned matches = 0;
            bool failed = false;
        } canonical;
        const auto visit = [](HMONITOR monitor, HDC, LPRECT, LPARAM opaque) -> BOOL {
            auto& found = *reinterpret_cast<CanonicalMonitor*>(opaque);
            MONITORINFOEXW info{};
            info.cbSize = sizeof(info);
            if (!GetMonitorInfoW(monitor, reinterpret_cast<MONITORINFO*>(&info))) {
                found.failed = true;
                return FALSE;
            }
            if (std::wstring_view(info.szDevice) == L"\\\\.\\DISPLAY2") {
                ++found.matches;
                found.handle = monitor;
                found.bounds = info.rcMonitor;
            }
            return TRUE;
        };
        if (!EnumDisplayMonitors(nullptr,nullptr,visit,reinterpret_cast<LPARAM>(&canonical)) ||
            canonical.failed || canonical.matches != 1)
            throw std::runtime_error("Canonical Windows DISPLAY2 unavailable or ambiguous");
        const int count = SDL_GetNumVideoDisplays();
        for (int i = 0; i < count; ++i) {
            SDL_Rect bounds{};
            if (SDL_GetDisplayBounds(i, &bounds) != 0)
                throw std::runtime_error("SDL display bounds unavailable");
            const bool matches_canonical =
                int64_t(bounds.x) == canonical.bounds.left && int64_t(bounds.y) == canonical.bounds.top &&
                int64_t(bounds.w) == int64_t(canonical.bounds.right) - canonical.bounds.left &&
                int64_t(bounds.h) == int64_t(canonical.bounds.bottom) - canonical.bounds.top;
            if (matches_canonical) {
                if (display_index >= 0)
                    throw std::runtime_error("Canonical DISPLAY2 SDL bounds mapping is ambiguous");
                display_index = i;
                display_bounds = bounds;
            }
        }
        if (display_index < 0 || display_bounds.w <= 0 || display_bounds.h <= 0)
            throw std::runtime_error("Canonical DISPLAY2 has no exact SDL bounds mapping");
#else
        throw std::runtime_error("Canonical DISPLAY2 guard requires Windows");
#endif
    }
    const int position = required_display ? SDL_WINDOWPOS_CENTERED_DISPLAY(display_index) : SDL_WINDOWPOS_CENTERED;
    // Match BK's 1600x900 startup for the shared launcher/game window.
    // Fit smaller desktops (including handhelds) without forcing fullscreen.
    SDL_Rect usable_bounds{};
    const int startup_display = required_display ? display_index : 0;
    // A never-shown default window needs no desktop fit or selected monitor.
    const bool have_usable_bounds = (!hidden_game_test || required_display) &&
        SDL_GetDisplayUsableBounds(startup_display, &usable_bounds) == 0;
    const SDL_Rect available = have_usable_bounds ? usable_bounds : display_bounds;
    double window_scale = 1.0;
    if (available.w > 0 && available.h > 40) {
        window_scale = std::min({1.0, double(available.w) / 1600.0,
            double(available.h - 40) / 900.0});
    }
    const int width = int(1600 * window_scale);
    const int height = int(900 * window_scale);
    uint32_t flags = (required_display || hidden_game_test) ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN;

#if TOOIE_BASELINE_HOST
    flags |= SDL_WINDOW_RESIZABLE;
#endif
#if defined(__linux__)
    flags |= SDL_WINDOW_VULKAN;
#endif

    window = SDL_CreateWindow(window_title, position, position, width, height, flags);
    if (!window)
        throw std::runtime_error(SDL_GetError());

    if (required_display) {
#if defined(_WIN32)
        const auto verify_display = [&](const char* phase) {
            const int actual = SDL_GetWindowDisplayIndex(window);
            const char* name = actual >= 0 ? SDL_GetDisplayName(actual) : nullptr;
            SDL_Rect bounds{};
            int x = 0, y = 0, w = 0, h = 0;
            SDL_GetWindowPosition(window, &x, &y);
            SDL_GetWindowSize(window, &w, &h);
            SDL_SysWMinfo wm{};
            SDL_VERSION(&wm.version);
            MONITORINFOEXW monitor{};
            monitor.cbSize = sizeof(monitor);
            const bool wm_is_windows = SDL_GetWindowWMInfo(window, &wm) == SDL_TRUE && wm.subsystem == SDL_SYSWM_WINDOWS;
            // The Win32 monitor lookup runs only for a Windows WM; szDevice is read only after it succeeds.
            bool canonical_match = false;
            if (wm_is_windows) {
                if (GetMonitorInfoW(MonitorFromWindow(wm.info.win.window, MONITOR_DEFAULTTONULL), reinterpret_cast<MONITORINFO*>(&monitor))) {
                    canonical_match = std::wstring_view(monitor.szDevice) == L"\\\\.\\DISPLAY2";
                }
            }
            // SDL bounds are read only for the canonical monitor, the expected index and a friendly name.
            bool bounds_read = false;
            if (canonical_match && actual == display_index && name) {
                bounds_read = SDL_GetDisplayBounds(display_index, &bounds) == 0;
            }
            const bool bounds_match_monitor = bounds_read && bounds.w > 0 && bounds.h > 0 &&
                int64_t(bounds.x) == monitor.rcMonitor.left && int64_t(bounds.y) == monitor.rcMonitor.top &&
                int64_t(bounds.w) == int64_t(monitor.rcMonitor.right) - monitor.rcMonitor.left &&
                int64_t(bounds.h) == int64_t(monitor.rcMonitor.bottom) - monitor.rcMonitor.top;
            const bool matched = bounds_match_monitor &&
                x >= bounds.x && y >= bounds.y && w > 0 && h > 0 &&
                int64_t(x) + w <= int64_t(bounds.x) + bounds.w && int64_t(y) + h <= int64_t(bounds.y) + bounds.h;
            std::fprintf(stderr,"baseline required-display phase=%s required=%s index=%d actual=%d name=%s x=%d y=%d width=%d height=%d bounds_x=%d bounds_y=%d bounds_width=%d bounds_height=%d matched=%u\n",
                phase,required_display,display_index,actual,canonical_match?required_display:"na",x,y,w,h,bounds.x,bounds.y,bounds.w,bounds.h,unsigned(matched));
            std::fprintf(stderr,"baseline required-display-sdl phase=%s index=%d friendly_name=%s canonical_match=%u\n",phase,actual,name?name:"na",unsigned(canonical_match));
            std::fflush(stderr);
            if (!matched) {
                throw std::runtime_error("Required DISPLAY2 window placement failed");
            }
        };
        verify_display("hidden");
        if (!hidden_game_test) {
            SDL_ShowWindow(window);
            try {
                verify_display("shown");
            } catch (...) {
                SDL_HideWindow(window);
                throw;
            }
        }
#else
        throw std::runtime_error("Canonical DISPLAY2 guard requires Windows");
#endif
    }
    if (hidden_game_test) {
        if (!window_still_hidden()) throw std::runtime_error("Hidden window creation check failed");
        std::fprintf(stderr, "baseline game-window phase=created hidden=1 display=%s\n",
            hidden_requires_display2 ? "guarded" : "default");
    }
#if TOOIE_BASELINE_HOST
    bool allow_background_controller = false;
    bool scripted_test = false;
#ifdef BASELINE_PLAYER
    {
        std::lock_guard guard(input_mutex);
        // Tape sessions keep their original focus policy even after completion.
        scripted_test = input_player.has_script();
        allow_background_controller = !scripted_test;
    }
#endif
    host::initialize(window, root, allow_background_controller, qa_rate, qa_trot_toggle, hidden_game_test, scripted_test);
#if BASELINE_PLAYER
    if (scripted_test) {
        if (host::requested_master_volume() != 0)
            throw std::runtime_error("Scripted QA requires silent output");
        std::fprintf(stderr, "baseline scripted-audio requested_master_volume=0\n");
    }
#endif
    host::render::install();
#else
    input_window_id = SDL_GetWindowID(window);
    input_focused = (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    pressed_keys = 0;
    gamepad_enabled = SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
    if (!gamepad_enabled) {
        std::fprintf(stderr, "baseline gamepad unavailable; keyboard-only SDL=%s\n", SDL_GetError());
    }
    select_gamepad();
#endif
    keyboard_observed.store(false, std::memory_order_relaxed);
#if defined(_WIN32)
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!SDL_GetWindowWMInfo(window, &wm))
        throw std::runtime_error(SDL_GetError());
    if (hidden_game_test && (wm.subsystem != SDL_SYSWM_WINDOWS || !wm.info.win.window || !window_still_hidden()))
        throw std::runtime_error("Invalid hidden window before renderer setup");
#endif
    using namespace ultramodern::renderer;
    GraphicsConfig config{};
    config.developer_mode = bool(BASELINE_RENDERER_COMPARISON);
    config.res_option = Resolution::Original;
    config.wm_option = WindowMode::Windowed;
    config.hr_option = HUDRatioMode::Original;
    config.api_option = api;
    config.ar_option = AspectRatio::Original;
    config.msaa_option = Antialiasing::None;
    config.rr_option = BASELINE_RENDERER_COMPARISON ? RefreshRate::Manual : RefreshRate::Original;
    config.hpfb_option = HighPrecisionFramebuffer::Off;
    config.rr_manual_value = 60;
    config.ds_option = 1;
#if BASELINE_PLAYER
    const auto& latched = host::latched_preferences();
    host::render::preference_rate(config, latched.output_rate, latched.manual_hz);
#endif
    set_graphics_config(config);
    quit_published.store(false, std::memory_order_relaxed);
    quit_at = seconds ? std::chrono::steady_clock::now() + std::chrono::seconds(seconds)
        : std::chrono::steady_clock::time_point::max();
#if defined(_WIN32)
    return {wm.info.win.window, GetCurrentThreadId()};
#elif defined(__linux__)
    // The selected runtime and RT64 SDL Vulkan backend share this SDL owner.
    return window;
#else
#error Selected baseline window handle requires a platform implementation
#endif
}
bool close_devices() {
#ifdef TOOIE_TEST_OPENING_AUDIO
    opening::finish();
#endif
#if TOOIE_BASELINE_HOST
    // Called only before renderer startup or after start joined app.end/Deinit.
    host::shutdown();
#else
    pressed_keys = 0;
    input_focused = false;
#endif
    input::Events events;
    const auto now = input_now();
    {
        std::lock_guard guard(input_mutex);
        input_player.publish({}, false, true, now, false, &events);
    }
    print_input_events(events);
#if !TOOIE_BASELINE_HOST
    if (gamepad) {
        SDL_GameControllerClose(gamepad);
        gamepad = nullptr;
    }
#endif
    // audio_mutex stays held through audio close, window destroy and SDL_Quit.
    std::lock_guard guard(audio_mutex);
    if (audio) {
        SDL_CloseAudioDevice(audio);
        audio = 0;
    }
    const bool window_ok = !hidden_game_test ||
        (window && window_still_hidden() && !hidden_window_failed && hidden_window_ticks != 0);
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
    if (hidden_game_test)
        std::fprintf(stderr, "baseline game-window phase=closed hidden=%d ticks=%llu\n",
            int(window_ok), static_cast<unsigned long long>(hidden_window_ticks));
    return window_ok;
}
ultramodern::renderer::callbacks_t renderer_callbacks() { return {create_renderer, nullptr}; }
ultramodern::audio_callbacks_t audio_callbacks() { return {queue_samples, frames_remaining, set_frequency}; }
ultramodern::input::callbacks_t input_callbacks() {
#ifdef BASELINE_PLAYER
    return {poll_input, keyboard_input, controller_rumble, keyboard_device};
#else
    return {poll_input, keyboard_input, nullptr, keyboard_device};
#endif
}

void vi_complete() {
    // The stock VI callback runs after its initial mode and both states are seeded.
    initial_vi_ready.store(true, std::memory_order_release);
}

// Pumps SDL events, starts the guest after initial VI, and requests runtime quit.
void update_gfx(void*) {
#if TOOIE_BASELINE_HOST
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (hidden_game_test && event.type == SDL_WINDOWEVENT &&
            (event.window.event == SDL_WINDOWEVENT_SHOWN || event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) &&
            event.window.windowID == SDL_GetWindowID(window))
            hidden_window_failed = true;
        host::handle_event(event);
    }
#ifdef BASELINE_PLAYER
    {
        std::lock_guard guard(input_mutex);
        if (!input_player.delivers_physical()) {
            tooie::input::set_rumble(0, false);
        }
    }
#endif
    host::set_launcher_active(baseline::launcher::active());
    // Exactly one SDL-owner publication; no second controller registry/poller.
    const auto publication = host::tick(start_requested);
#ifdef BASELINE_PLAYER
    if (!publication.quit && launcher::active() && !launcher::ready_to_play())
        packs::tick(texture_content.value, player::pick_texture_pack, player::show_mods_folder);
#endif
    if (!publication.quit) baseline::launcher::tick();
    const bool deadline_reached = std::chrono::steady_clock::now() >= quit_at;
    if (hidden_game_test) {
        ++hidden_window_ticks;
        if (!window_still_hidden()) hidden_window_failed = true;
        if (hidden_window_failed && !quit_requested) {
            SDL_HideWindow(window);
            std::fputs("baseline device failure: hidden window check failed\n", stderr);
        }
    }
    const bool close = publication.quit || hidden_window_failed;
#ifdef BASELINE_PLAYER
    const bool start_failed = start_requested && !ultramodern::is_game_started();
#else
    constexpr bool start_failed = false, start_refused = false;
#endif
#ifdef BASELINE_TERMINAL_FENCE
    // The lifecycle stop is observed once per process; its failure is only retained here.
    if (!quit_requested && !lifecycle_stop_seen && tooie::lifecycle::stopping()) {
        lifecycle_stop_seen = true;
        report_lifecycle_failure(); // Retained by main's error owner, never shown here.
    }
    const bool lifecycle_stopping = lifecycle_stop_seen;
    // Reports never quit; their callers own fatal flow. Apart from this tick's own quit
    // causes below, only a lifecycle stop quits.
    const bool lifecycle_quit = lifecycle_stop_seen;
#else
    constexpr bool lifecycle_stopping = false, lifecycle_quit = false;
#endif
    // Quit causes raised by this tick; lifecycle causes are tracked separately.
    const bool quit_cause = close || deadline_reached || start_failed || start_refused;
    const bool stopping = quit_cause || quit_requested || lifecycle_stopping;
    // Menu ownership uses the existing tape abort/latch, not a hardware witness.
    const bool activity = publication.activity || host::menu_open();
    const auto physical = stopping ? input::State{} : publication.physical;
    input::Events events;
    const auto now = input_now();
    {
        std::lock_guard guard(input_mutex);
        const bool focus_or_admitted_input = (publication.focused || publication.physical_admitted) && !stopping;
        input_player.publish(physical, activity, stopping, now, focus_or_admitted_input, &events,
                             publication.camera_admitted);
#ifdef BASELINE_PLAYER
        physical_aim_sample = stopping ? 0 : publication.aim_sample;
        physical_aim_policy = stopping ? 0 : publication.aim_policy;
#endif
    }
    print_input_events(events);
#ifdef BASELINE_PLAYER
    // QA --report-at-script-end: this tick's stop state and input publication are known; the input lock is released.
    if (script_end_report_pending.exchange(false, std::memory_order_acq_rel)) {
        if (stopping) {
            std::fputs("baseline issue-marker request=script-end dropped=stopping\n", stderr);
            std::fflush(stderr);
        } else {
            host::issue_report_now("script-end");
        }
    }
#endif
    if (!quit_requested && (quit_cause || lifecycle_quit)) {
        quit_requested = true;
        quit_published.store(true, std::memory_order_release);
        // Remaining case when no earlier cause holds: deadline_reached.
        const char* reason = "deadline";
        if (start_refused) {
            reason = "start-refused";
        } else if (start_failed) {
            reason = "mod-load";
        } else if (lifecycle_quit) {
            reason = "lifecycle-failure";
        } else if (close) {
            reason = "host/window";
        }
        std::fprintf(stderr, "baseline standard quit requested (%s)\n", reason);
        ultramodern::quit();
#if defined(BASELINE_VI_CONTROLLER_CYCLE)
        ultramodern::detail::dp_freeze::notify_stop();
#endif
    }
    if (!start_requested && !quit_requested && !start_refused && !lifecycle_stopping &&
        initial_vi_ready.load(std::memory_order_acquire) && baseline::launcher::ready_to_play()) {
#ifdef BASELINE_PLAYER
        try {
            const auto problem = pack_start_problem();
            if (!problem.empty()) throw std::runtime_error(problem);
            if (prepare_direct_start) prepare_direct_start();
        } catch (const std::exception& error) {
            start_refused = true;
            ultramodern::error_handling::message_box(error.what());
            return;
        }
#endif
        // HOST selects the compiled typed guest presentation provider too.
        // Static capability is independent of lazy menu renderer readiness.
        host::render::latch_startup(true);
        host::note_game_started();
        baseline::launcher::game_started();
        host::set_launcher_active(false);
        start_requested = true;
#ifdef BASELINE_PLAYER // Matches the port 0 Pak reported by keyboard_device.
        std::fputs("baseline start_game requested after initial VI; input=shared-mapper port0 pak=RumblePak\n", stderr);
#else
        std::fputs("baseline start_game requested after initial VI; input=shared-mapper port0 pak=None\n", stderr);
#endif
        recomp::start_game(u8"bt.n64.us.1.0", "");
    }
#else
    SDL_Event event;
    bool close = false;
    bool activity = false;
    while (SDL_PollEvent(&event)) {
        // Activity and controller detach/add handling run even after close is observed.
        if (event.type == SDL_QUIT) {
            close = true;
        }
        activity |= controller_activity(event);
        if (event.type == SDL_CONTROLLERDEVICEREMOVED && gamepad &&
            event.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gamepad))) {
            SDL_GameControllerClose(gamepad);
            gamepad = nullptr;
            std::fprintf(stderr, "baseline gamepad detached; neutralized\n");
            select_gamepad();
        }
        if (event.type == SDL_CONTROLLERDEVICEADDED) {
            select_gamepad();
        }
        if (close || quit_requested) {
            continue;
        }
        if (event.type == SDL_WINDOWEVENT && event.window.windowID == input_window_id) {
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                input_focused = false;
                pressed_keys = 0;
                std::fprintf(stderr, "baseline input focus-lost physical-neutral=1\n");
            }
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                input_focused = true;
            }
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) {
                close = true;
            }
        }
        if ((event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) && event.key.windowID == input_window_id) {
            if (event.type == SDL_KEYDOWN && event.key.repeat) {
                continue;
            }
            const uint32_t mask = key_mask(event.key.keysym.scancode);
            if (event.type == SDL_KEYDOWN && mask) {
                activity = true;
            }
            if (event.type == SDL_KEYUP) {
                pressed_keys &= ~mask;
            } else if (input_focused) {
                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
                    close = true;
                }
                pressed_keys |= mask;
            }
        }
    }
    const bool deadline_reached = std::chrono::steady_clock::now() >= quit_at;
    const bool stopping = close || quit_requested || deadline_reached;
    if (stopping) {
        pressed_keys = 0;
        input_focused = false;
    }
    activity |= pressed_keys != 0; // Opposing held keys must not qualify as raw neutral.
    auto physical = gamepad_state();
    physical.buttons |= uint16_t(pressed_keys);
    const float key_x = float(bool(pressed_keys & StickRight)) - float(bool(pressed_keys & StickLeft));
    const float key_y = float(bool(pressed_keys & StickUp)) - float(bool(pressed_keys & StickDown));
    if (key_x) {
        physical.x = key_x;
    }
    if (key_y) {
        physical.y = key_y;
    }
    input::Events events;
    const auto now = input_now();
    {
        std::lock_guard guard(input_mutex);
        input_player.publish(physical, activity, stopping, now, input_focused, &events);
    }
    print_input_events(events);
    if (!quit_requested && (close || deadline_reached)) {
        quit_requested = true;
        quit_published.store(true, std::memory_order_release);
        std::fprintf(stderr, "baseline standard quit requested (%s)\n", close ? "window" : "deadline");
        ultramodern::quit();
#if defined(BASELINE_VI_CONTROLLER_CYCLE)
        ultramodern::detail::dp_freeze::notify_stop();
#endif
    }
    if (!start_requested && !quit_requested && initial_vi_ready.load(std::memory_order_acquire)) {
        start_requested = true;
        std::fprintf(stderr, "baseline start_game requested after initial VI; input=keyboard+optional-gamepad port0 pak=None\n");
        recomp::start_game(u8"bt.n64.us.1.0", "");
    }
#endif
}
}

#if TOOIE_BASELINE_HOST && defined(BASELINE_PLAYER)
// Called while Tooie copies pad 0 for this update, before the controller
// thread can publish a different read. No game state lives in the host.
extern "C" void tooie_read_camera_stick(uint8_t* rdram, recomp_context* ctx) {
    using namespace baseline;
    ctx->r2 = 0;
    const uint32_t output = uint32_t(ctx->r4);
    if (!rdram || output < 0x80000000u || output > 0x81000000u - 8u || (output & 3u)) return;
    std::lock_guard guard(input_mutex);
    const auto camera_read = input_player.camera_read();
    if (!camera_read.reserve_stick || quit_published.load(std::memory_order_acquire)) return;
    MEM_W(0, ctx->r4) = std::bit_cast<int32_t>(camera_read.x);
    MEM_W(4, ctx->r4) = std::bit_cast<int32_t>(camera_read.y);
    // Low 16 bits carry independent controls. Flags distinguish live
    // motion from a reserved stick. The same read carries the selected gain.
    ctx->r2 = (uint32_t(camera_read.sensitivity) << 20) |
        (camera_read.available ? 0x10000u : 0x20000u) | camera_read.independent_buttons;
}

extern "C" void tooie_baseline_first_person_aim(uint8_t*, recomp_context* ctx) {
    using namespace baseline;
    uint32_t sample = 0, policy = 0;
    {
        std::lock_guard guard(input_mutex);
        if (!quit_published.load(std::memory_order_acquire) && input_player.delivers_physical() &&
            (physical_aim_policy & TOOIE_FP_AIM_ENABLED)) {
            sample = physical_aim_sample;
            policy = physical_aim_policy;
        }
    }
    ctx->r2 = (gpr)(int32_t)sample;
    ctx->r3 = (gpr)(int32_t)policy;
}
#endif
