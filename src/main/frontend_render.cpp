// Native frontend render owner. Holds the sole RT64 render-hook set, the
// published renderer owners, the menu Inspector lifetime, the render-thread
// input bridge and the VSync/aspect status read back by the settings menu.
#include "main/frontend_render.hpp"
#include "game/presentation_config.hpp"
#include "main/settings_menu.hpp"
#include "main/launcher_menu.hpp"
#include "main/details_overlay.hpp"
#include "main/ui_font.hpp"
#include "minimum_host.hpp"
#if BASELINE_PLAYER
#include "issue_evidence.hpp"
#endif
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
#include <cfloat>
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
MenuNavigation navigation;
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

        ImFontConfig font;
        font.SizePixels = 18.f;
        font.FontDataOwnedByAtlas = false;
        io.FontDefault = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(tooie::ui::font_data),
                int(tooie::ui::font_size), font.SizePixels, &font);
        if (!io.FontDefault) {
            fail_once("font creation failed");
            return false;
        }
        // The settings screen scales up to large windows. Rasterize its larger
        // text once rather than magnifying the small default font texture.
        font.SizePixels = 48.f;
        if (!io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(tooie::ui::font_data),
                int(tooie::ui::font_size), font.SizePixels, &font)) {
            fail_once("settings font creation failed");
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
#if BASELINE_PLAYER
    issue_evidence::observe_vsync(actual_vsync, sync_status == Status::Pending);
#endif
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

    for (auto& event : input.events) {
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            // A connected pad keeps ImGui navigation active in the background.
            // Release desktop input explicitly without re-pressing a held pad
            // button on the next snapshot.
            io.ClearEventsQueue();
            for (int key = ImGuiKey_Tab; key < ImGuiKey_GamepadStart; ++key)
                io.AddKeyEvent(ImGuiKey(key), false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
            io.AddKeyEvent(ImGuiMod_Shift, false);
            io.AddKeyEvent(ImGuiMod_Alt, false);
            io.AddKeyEvent(ImGuiMod_Super, false);
            io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
            for (int button = 0; button < ImGuiMouseButton_COUNT; ++button)
                io.AddMouseButtonEvent(button, false);
        }
        if (snapshot.suppressed && is_keyboard_event(event)) {
            continue;
        }
        inspector->handleSdlEvent(&event);
    }
    // Apply menu navigation after the backend's window focus events.
    navigation.apply(snapshot, input.pad_presses);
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
    details::note_render();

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
    // Let settings observe its closed frames too, so reopening from the
    // launcher resets initial navigation focus through its normal lifecycle.
    draw_menu(snapshot, launcher::active());
    if (launcher::active() && !snapshot.menu) {
        launcher::draw(snapshot);
    } else if (!launcher::active() && !snapshot.menu && snapshot.details) {
        details::draw(snapshot.player_details);
    }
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
    navigation = {};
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
