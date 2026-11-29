// Native frontend render owner. Holds the sole RT64 render-hook set, the
// published renderer owners, the menu Inspector lifetime, the render-thread
// input bridge and the VSync/aspect status read back by the settings menu.
#include "main/frontend_render.hpp"
#include "game/presentation_config.hpp"
#include "main/settings_menu.hpp"
#include "minimum_host.hpp"
#include "gui/rt64_inspector.h"
#include "hle/rt64_application.h"
#include "rhi/rt64_render_hooks.h"
#include "plume_vulkan.h"
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_vulkan.h"
#ifdef _WIN32
#include "imgui/backends/imgui_impl_dx12.h"
#endif
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <stdexcept>

namespace baseline::host::render {
namespace {
// One complete renderer set. publish_renderer stores it with release ordering
// after RT64 setup, Draw loads it with acquire ordering and Deinit withdraws it.
struct Owners {
    RT64::Application* application;
    plume::RenderDevice* device;
    plume::RenderSwapChain* swap_chain;
    RT64::RenderWorker* worker;
    RT64::UserConfiguration::GraphicsAPI api;
    SDL_Window* window; // Opaque backend handle; external mode performs no SDL-owner calls.
};
std::shared_ptr<const Owners> published;

// Render-thread state, touched only by the hooks and status getters below.
std::unique_ptr<RT64::Inspector> inspector;
bool failed = false;         // Sticky menu failure; cleared only by Deinit.
bool was_suppressed = false; // Suppression state of the previously drawn snapshot.
bool actual_vsync = true;    // Swap-chain VSync as of the last Draw; Deinit does not reset it.
int last_vsync = -2;         // Last request passed to the VSync setter; -2 before any.
Status sync_status = Status::Pending;
Status config_status = Status::Pending;

void init(plume::RenderInterface*, plume::RenderDevice*) {
    // Early RT64 Init precedes swapchain/workers; complete publication follows setup.
}

void fail_once(const char* reason) noexcept {
    if (!failed) {
        std::fprintf(stderr, "baseline menu unavailable: %s\n", reason);
    }
    failed = true;
    publish_ready(false);
}

// Translates the SDL owner's menu gamepad sample into ImGui navigation keys.
// A suppressed snapshot reports no gamepad and releases every button and axis.
void apply_gamepad(const Snapshot& snapshot) {
    auto& io = ImGui::GetIO();
    const auto& pad = snapshot.gamepad;
    const bool connected = pad.connected && !snapshot.suppressed;
    if (connected) {
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    } else {
        io.BackendFlags &= ~ImGuiBackendFlags_HasGamepad;
    }

    const uint32_t buttons = connected ? pad.buttons : 0;
    const auto button = [&](SDL_GameControllerButton key, ImGuiKey target) {
        io.AddKeyEvent(target, (buttons & (1u << key)) != 0);
    };
    button(SDL_CONTROLLER_BUTTON_START, ImGuiKey_GamepadStart);
    button(SDL_CONTROLLER_BUTTON_BACK, ImGuiKey_GamepadBack);
    button(SDL_CONTROLLER_BUTTON_X, ImGuiKey_GamepadFaceLeft);
    button(SDL_CONTROLLER_BUTTON_B, ImGuiKey_GamepadFaceRight);
    button(SDL_CONTROLLER_BUTTON_Y, ImGuiKey_GamepadFaceUp);
    button(SDL_CONTROLLER_BUTTON_A, ImGuiKey_GamepadFaceDown);
    button(SDL_CONTROLLER_BUTTON_DPAD_LEFT, ImGuiKey_GamepadDpadLeft);
    button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT, ImGuiKey_GamepadDpadRight);
    button(SDL_CONTROLLER_BUTTON_DPAD_UP, ImGuiKey_GamepadDpadUp);
    button(SDL_CONTROLLER_BUTTON_DPAD_DOWN, ImGuiKey_GamepadDpadDown);
    button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, ImGuiKey_GamepadL1);
    button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, ImGuiKey_GamepadR1);
    button(SDL_CONTROLLER_BUTTON_LEFTSTICK, ImGuiKey_GamepadL3);
    button(SDL_CONTROLLER_BUTTON_RIGHTSTICK, ImGuiKey_GamepadR3);

    // Deflection inside the dead zone is ignored; the remaining range maps to 0..1.
    const auto analog = [&](ImGuiKey key, float value) {
        constexpr float dead_zone = .18f;
        constexpr float live_range = .82f;
        const float strength = value <= dead_zone ? 0.f : std::clamp((value - dead_zone) / live_range, 0.f, 1.f);
        io.AddKeyAnalogEvent(key, strength > 0, strength);
    };
    const float x = connected ? pad.left_x : 0.f;
    const float y = connected ? pad.left_y : 0.f;
    analog(ImGuiKey_GamepadLStickLeft, -x);
    analog(ImGuiKey_GamepadLStickRight, x);
    analog(ImGuiKey_GamepadLStickUp, -y);
    analog(ImGuiKey_GamepadLStickDown, y);
}

// Uploads the default font through the selected graphics backend. On failure
// records the reason through fail_once and returns false.
bool create_font_texture(const Owners& owners, ImGuiIO& io) {
    if (owners.api == RT64::UserConfiguration::GraphicsAPI::Vulkan) {
        const auto* swap = static_cast<const plume::VulkanSwapChain*>(owners.swap_chain);
        if (!swap->commandQueue || !swap->commandQueue->queue || !swap->commandQueue->queue->mutex) {
            fail_once("font queue unavailable");
            return false;
        }

        // Lock the shared physical VkQueue, not only the logical worker queue.
        std::lock_guard lock(*swap->commandQueue->queue->mutex);
        if (!ImGui_ImplVulkan_CreateFontsTexture() || !io.Fonts->TexID) {
            fail_once("font texture unavailable");
            return false;
        }
        return true;
    }

#ifdef _WIN32
    // Keep the selected D3D12 backend's own device/font creation path.
    ImGui_ImplDX12_NewFrame();
    if (!io.Fonts->TexID) {
        fail_once("font texture unavailable");
        return false;
    }
    return true;
#else
    fail_once("graphics API unavailable");
    return false;
#endif
}

// Creates the menu Inspector on the first Draw with a drawable window. A failure
// is sticky until Deinit, so later Draws return false without retrying.
bool initialize_once(const Owners& owners) {
    if (failed) {
        return false;
    }
    if (inspector) {
        return true;
    }

    try {
        // The fifth argument selects the minimum-host recipe's external mouse/display mode.
        inspector = std::make_unique<RT64::Inspector>(owners.device, owners.swap_chain, owners.api, owners.window, true);

        auto& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad |
            ImGuiConfigFlags_NoMouseCursorChange;

        if (!io.Fonts->AddFontDefault()) {
            fail_once("font creation failed");
            return false;
        }
        // Existing backend Vulkan error reporting remains authoritative; TexID is
        // not a proof of arbitrary allocation/device-loss recovery or GPU completion.
        if (!create_font_texture(owners, io)) {
            return false;
        }

        std::fputs("baseline menu initialized on public Draw; font available\n", stderr);
        return true;
    } catch (const std::exception& error) {
        fail_once(error.what());
        return false;
    }
}

// Applies a saved VSync request to the swap chain once per change and records
// whether it took effect. No saved request leaves the backend state untouched.
void reconcile_vsync(plume::RenderSwapChain& swap_chain) {
    const int requested = requested_vsync();
    if (requested < 0) {
        sync_status = Status::Applied; // Inherited backend state, no setter call.
    } else {
        const bool wanted = requested != 0;
        if (requested != last_vsync) {
            swap_chain.setVsyncEnabled(wanted);
            last_vsync = requested;
        }

        if (swap_chain.needsResize()) {
            sync_status = Status::Pending;
        } else if (swap_chain.isVsyncEnabled() == wanted) {
            sync_status = Status::Applied;
        } else {
            sync_status = Status::Unsupported;
        }
    }
    actual_vsync = swap_chain.isVsyncEnabled();
}

bool is_keyboard_event(const SDL_Event& event) {
    return event.type == SDL_KEYDOWN || event.type == SDL_KEYUP || event.type == SDL_TEXTINPUT;
}

// Forwards one SDL-owner input batch to ImGui. Held keys are cleared on an
// explicit reset or when suppression begins; while suppressed, keyboard and
// text events are dropped.
void forward_input(RenderInput& input) {
    auto& io = ImGui::GetIO();
    const Snapshot& snapshot = *input.snapshot;

    const bool suppression_began = snapshot.suppressed && !was_suppressed;
    if (input.reset_input || suppression_began) {
        io.ClearInputKeys();
    }
    was_suppressed = snapshot.suppressed;

    io.AddFocusEvent(snapshot.focused);
    for (auto& event : input.events) {
        if (snapshot.suppressed && is_keyboard_event(event)) {
            continue;
        }
        inspector->handleSdlEvent(&event);
    }
    apply_gamepad(snapshot);
}

void draw(plume::RenderCommandList* list, plume::RenderFramebuffer* framebuffer) {
    const auto owners = std::atomic_load_explicit(&published, std::memory_order_acquire);
    // Draw only into the published present worker's own command list.
    if (!owners || !list || !framebuffer || list != owners->worker->commandList.get()) {
        publish_ready(false);
        return;
    }

    // Presentation status is reconciled on every valid Draw, before input,
    // window size or menu state are consulted.
    config_status = reconcile_aspect(*owners->application->sharedQueueResources, settings_word(), publication_word());
    reconcile_vsync(*owners->swap_chain);

    auto input = take_render_input();
    const bool drawable = input.snapshot && !input.snapshot->minimized &&
        input.snapshot->width > 0 && input.snapshot->height > 0;
    if (!drawable) {
        publish_ready(false);
        return;
    }

    // A failed initialization already withdrew readiness through fail_once.
    if (!initialize_once(*owners)) {
        return;
    }

    auto& io = ImGui::GetIO();
    const Snapshot& snapshot = *input.snapshot;
    io.DisplaySize = ImVec2(float(snapshot.width), float(snapshot.height));
    io.DisplayFramebufferScale =
        ImVec2(float(snapshot.pixel_width) / snapshot.width, float(snapshot.pixel_height) / snapshot.height);
    forward_input(input);

    inspector->newFrame(owners->worker);
    draw_menu(snapshot);
    inspector->endFrame();
    inspector->draw(list);

    publish_ready(true);
}

void deinit() {
    // Application::end has joined PresentQueue before this callback and still
    // owns device/worker/swapchain; destruction never races public Draw.
    publish_ready(false);
    std::atomic_store_explicit(&published, std::shared_ptr<const Owners>{}, std::memory_order_release);
    inspector.reset();
    failed = false;
    was_suppressed = false;
    last_vsync = -2;
    sync_status = Status::Pending;
    config_status = Status::Pending;
}
}

void install() {
    RT64::SetRenderHooks(init, draw, deinit);
}

void publish_renderer(RT64::Application& app, SDL_Window* window) {
    using GraphicsAPI = RT64::UserConfiguration::GraphicsAPI;
    const bool owners_present = window && app.device && app.swapChain && app.presentGraphicsWorker &&
        app.sharedQueueResources;
    const bool menu_api = app.chosenGraphicsAPI == GraphicsAPI::Vulkan || app.chosenGraphicsAPI == GraphicsAPI::D3D12;
    if (!owners_present || !menu_api) {
        throw std::runtime_error("Incomplete baseline render publication");
    }

    const auto prior = std::atomic_load_explicit(&published, std::memory_order_acquire);
    if (prior) {
        throw std::runtime_error("Repeated baseline renderer publication without Deinit");
    }

    std::shared_ptr<const Owners> owners =
        std::make_shared<Owners>(Owners{&app, app.device.get(), app.swapChain.get(),
                                        app.presentGraphicsWorker.get(), app.chosenGraphicsAPI, window});
    std::atomic_store_explicit(&published, std::move(owners), std::memory_order_release);
}

Status vsync_status() noexcept {
    return sync_status;
}

Status aspect_status() noexcept {
    return config_status;
}

bool effective_vsync() noexcept {
    return actual_vsync;
}
}
