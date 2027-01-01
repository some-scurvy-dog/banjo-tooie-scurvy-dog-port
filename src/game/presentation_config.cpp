// Native presentation boundary: maps host preferences to targeted RT64
// UserConfiguration updates and owns the startup settings word and the guest
// publication acknowledgement. Widescreen and cutscene decisions stay in guest C.
#include "game/presentation_config.hpp"
#include "minimum_host.hpp"
#include "../../include/minimum_presentation_abi.h"
#include "widescreen.hpp"
#if BASELINE_PLAYER
#include "issue_evidence.hpp"
#endif
#include "hle/rt64_application.h"
#include "hle/rt64_shared_queue_resources.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <stdexcept>

namespace baseline::host::render {
namespace {
// Startup settings word: zero until latch_startup, then fixed for the process.
std::atomic<uint32_t> settings{0};
// Guest acknowledgement written by publish_guest.
std::atomic<uint32_t> publication{0};

RT64::UserConfiguration::Filtering output_filtering(int option) {
    using Filtering = RT64::UserConfiguration::Filtering;
    switch (option) {
    case 1:
        return Filtering::Nearest;
    case 2:
        return Filtering::Linear;
    default:
        return Filtering::AntiAliasedPixelScaling;
    }
}

// Copies a valid output rate into RT64's two refresh-rate fields. Returns false,
// leaving `user` untouched, for a manual target outside 20..360 or an unknown option.
bool rt64_rate(RT64::UserConfiguration& user, const ultramodern::renderer::GraphicsConfig& config) {
    if (config.rr_manual_value < 20 || config.rr_manual_value > 360) {
        return false;
    }
    using Rate = RT64::UserConfiguration::RefreshRate;
    Rate rate;
    switch (config.rr_option) {
    case ultramodern::renderer::RefreshRate::Original:
        rate = Rate::Original;
        break;
    case ultramodern::renderer::RefreshRate::Display:
        rate = Rate::Display;
        break;
    case ultramodern::renderer::RefreshRate::Manual:
        rate = Rate::Manual;
        break;
    default:
        return false;
    }
    user.refreshRate = rate;
    user.refreshRateTarget = config.rr_manual_value;
    return true;
}
}

void preference_rate(ultramodern::renderer::GraphicsConfig& config, int option, int manual_hz) {
    using Rate = ultramodern::renderer::RefreshRate;
    switch (option) {
    case 2:
        config.rr_option = Rate::Display;
        break;
    case 3:
        config.rr_option = Rate::Manual;
        break;
    default:
        config.rr_option = Rate::Original;
        break;
    }
    config.rr_manual_value = manual_hz;
}

bool update_rate(RT64::UserConfiguration& app_user, RT64::SharedQueueResources& shared,
    const ultramodern::renderer::GraphicsConfig& old_config, const ultramodern::renderer::GraphicsConfig& new_config) {
    if (old_config == new_config) {
        return false;
    }

    // Only the two output-rate fields may differ.
    auto other_fields = new_config;
    other_fields.rr_option = old_config.rr_option;
    other_fields.rr_manual_value = old_config.rr_manual_value;
    if (other_fields != old_config) {
        throw std::runtime_error("Graphics config changed outside output rate");
    }

    RT64::UserConfiguration validated;
    if (!rt64_rate(validated, new_config)) {
        throw std::runtime_error("Invalid output-rate configuration");
    }

    std::lock_guard lock(shared.configurationMutex);
    app_user.refreshRate = validated.refreshRate;
    shared.userConfig.refreshRate = validated.refreshRate;
    app_user.refreshRateTarget = validated.refreshRateTarget;
    shared.userConfig.refreshRateTarget = validated.refreshRateTarget;
    shared.userConfigChanged = true;
    shared.newConfigValidated = false;
    return true;
}

bool update_resolution(RT64::UserConfiguration& app_user, RT64::SharedQueueResources& shared, int scale) {
    if (scale < 1 || scale > 8) {
        throw std::runtime_error("Invalid resolution scale");
    }

    std::lock_guard lock(shared.configurationMutex);
    const bool unchanged = shared.userConfig.resolutionMultiplier == scale && app_user.resolutionMultiplier == scale;
    if (unchanged) {
        return false;
    }
    // RT64's workload owner rebuilds targets after this configuration change.
    app_user.resolutionMultiplier = scale;
    shared.userConfig.resolutionMultiplier = scale;
    shared.userConfigChanged = true;
    shared.fbConfigChanged = true;
    shared.newConfigValidated = false;
    return true;
}

bool update_filters(RT64::UserConfiguration& app_user, RT64::SharedQueueResources& shared,
    int texture_filter, int output_filter) {
    const bool texture_valid = texture_filter >= 0 && texture_filter <= 1;
    const bool output_valid = output_filter >= 0 && output_filter <= 2;
    if (!texture_valid || !output_valid) {
        throw std::runtime_error("Invalid filtering preference");
    }
    const bool three_point = texture_filter == 0;
    const auto filtering = output_filtering(output_filter);

    std::lock_guard lock(shared.configurationMutex);
    const bool texture_unchanged =
        app_user.threePointFiltering == three_point && shared.userConfig.threePointFiltering == three_point;
    const bool output_unchanged = app_user.filtering == filtering && shared.userConfig.filtering == filtering;
    if (texture_unchanged && output_unchanged) {
        return false;
    }
    // Targeted fields only: a full userConfig copy would overwrite shared aspect state.
    app_user.threePointFiltering = three_point;
    shared.userConfig.threePointFiltering = three_point;
    app_user.filtering = filtering;
    shared.userConfig.filtering = filtering;
    shared.userConfigChanged = true;
    shared.newConfigValidated = false;
    return true;
}

void latch_startup(bool pillarbox_capable) {
    if (settings.load(std::memory_order_acquire)) {
        throw std::runtime_error("Baseline supports one game per process");
    }
    const auto& prefs = latched_preferences();
    const bool fit_window = prefs.native_aspect == fit_aspect;

    // Startup word: generation 1, static pillarbox capability and the retained
    // aspect layout field (fixed presets only; Fit leaves it zero).
    uint32_t word = 1u << BASELINE_PRESENT_GENERATION_SHIFT;
    if (pillarbox_capable) {
        word |= BASELINE_PRESENT_PILLARBOX_CAPABLE;
    }
    const int layout_aspect = prefs.native_aspect < fit_aspect ? prefs.native_aspect : 0;
    word |= uint32_t(layout_aspect) << BASELINE_PRESENT_ASPECT_SHIFT;

    // G07 substitution is retired in this composition. Original game_wide
    // remains the projection gate; the guest alone applies the request.
    tooie::widescreen::configure_profile(true);
    // Fit is published live by host::tick; use the existing 16:9 startup fallback explicitly.
    const auto startup_aspect = fit_window
        ? tooie::widescreen::NativeAspect::Ratio16x9
        : tooie::widescreen::NativeAspect(prefs.native_aspect);
    tooie::widescreen::configure_native_aspect(startup_aspect);
    tooie::widescreen::latch_for_game_start();

    word |= BASELINE_PRESENT_ACTIVE;
    if (prefs.wide == 1) {
        word |= BASELINE_PRESENT_WIDE; // Retained startup compatibility layout field, not applied state.
    }
    publication.store(0, std::memory_order_release);
    settings.store(word, std::memory_order_release);
}

// Startup policy is immutable after latch_startup; the cutscene-aspect and
// wide requests below are sampled live. publication_word is a separate guest
// acknowledgement, not a frame-coherent snapshot of displayed output.
uint32_t settings_word() noexcept {
    uint32_t word = settings.load(std::memory_order_acquire);
    // Before latch the word stays zero apart from the wide request, as before.
    const bool latched = word != 0;
    if (latched && requested_cutscene_aspect() == 0) {
        word |= BASELINE_PRESENT_ORIGINAL_CUTSCENE;
    }
    const uint32_t wide_request =
        uint32_t(tooie::widescreen::live_widescreen_request() + 1) & BASELINE_PRESENT_WIDE_REQUEST_MASK;
    return word | (wide_request << BASELINE_PRESENT_WIDE_REQUEST_SHIFT);
}

uint32_t publication_word() noexcept {
    return publication.load(std::memory_order_acquire);
}

void publish_guest(uint32_t generation, uint32_t flags) noexcept {
    const uint32_t word = (generation << BASELINE_PUBLISH_GENERATION_SHIFT) | (flags & BASELINE_PUBLISH_FLAGS_MASK);
    publication.store(word, std::memory_order_release);
#if BASELINE_PLAYER
    issue_evidence::PublicationRecord record{};
    record.generation = generation;
    record.flags = flags;
    issue_evidence::record(record);
#endif
}

Status reconcile_aspect(RT64::SharedQueueResources& shared, uint32_t word, uint32_t guest) {
    using Aspect = RT64::UserConfiguration::AspectRatio;
    // A guest publication counts only for this process's startup generation.
    const uint32_t generation = word >> BASELINE_PRESENT_GENERATION_SHIFT;
    const uint32_t acknowledged_generation = guest >> BASELINE_PUBLISH_GENERATION_SHIFT;
    const bool applied = generation && generation == acknowledged_generation;
    const bool bars = applied && (guest & BASELINE_PUBLISH_PILLARBOX);
    // Both pillarbox and widescreen publication select an explicit aspect target.
    const bool manual_aspect = applied && (guest & BASELINE_PUBLISH_FLAGS_MASK);
    const Aspect wanted = manual_aspect ? Aspect::Manual : Aspect::Original;
    // Follow the guest's HUD edge positions only after it acknowledges wide
    // presentation. Pillarboxed movies keep their original side origins.
    const bool wide = applied && !bars && (guest & BASELINE_PUBLISH_WIDE);
    const Aspect origins = wide ? Aspect::Expand : Aspect::Original;
    // One atomic ratio load, shared with guest projection. The two owners may
    // apply/defer/coalesce independently; no frame-lag bound is promised.
    const double target = bars ? 4.0 / 3.0 : tooie::widescreen::latched_aspect_ratio();

    std::unique_lock lock(shared.configurationMutex, std::try_to_lock);
    if (!lock.owns_lock()) {
        return Status::Pending;
    }
    auto& config = shared.userConfig;
    const bool mode_differs = config.aspectRatio != wanted || config.extAspectRatio != origins;
    const bool target_differs = wanted == Aspect::Manual && config.aspectTarget != target;
    if (mode_differs || target_differs) {
        config.aspectRatio = wanted;
        config.extAspectRatio = origins;
        if (wanted == Aspect::Manual) {
            config.aspectTarget = target;
        }
        shared.userConfigChanged = true;
        shared.fbConfigChanged = true;
        shared.newConfigValidated = false;
    }
    return Status::Applied; // Shared configuration, not displayed pixels; consumers may delay/coalesce.
}

void configure_startup(RT64::Application& app) {
    const auto& prefs = latched_preferences();
    app.userConfig.resolutionMultiplier = prefs.resolution;
#if BASELINE_PLAYER
    app.userConfig.threePointFiltering = prefs.texture_filter == 0;
    app.userConfig.filtering = output_filtering(prefs.output_filter);
    // Player presentation stays independent of the engineering RenderMode and output rate.
    app.enhancementConfig.presentation.mode = RT64::EnhancementConfiguration::Presentation::Mode::PresentEarly;
    app.enhancementConfig.textureLOD.scale = true; // Mip choice follows rendered resolution.
    ultramodern::renderer::GraphicsConfig config{};
    preference_rate(config, prefs.output_rate, prefs.manual_hz);
    if (!rt64_rate(app.userConfig, config)) {
        throw std::runtime_error("Invalid startup output rate");
    }
#else
    switch (prefs.output_rate) {
    case 1:
        app.userConfig.refreshRate = RT64::UserConfiguration::RefreshRate::Original;
        break;
    case 2:
        app.userConfig.refreshRate = RT64::UserConfiguration::RefreshRate::Display;
        break;
    case 3:
        app.userConfig.refreshRate = RT64::UserConfiguration::RefreshRate::Manual;
        app.userConfig.refreshRateTarget = prefs.manual_hz;
        break;
    default:
        // Output rate 0 inherits the explicitly selected CLI render condition.
        break;
    }
#endif
}
}
