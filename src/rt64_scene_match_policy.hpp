#pragma once
#include <cstdint>

namespace tooie::rt64_match {
template <typename Workload>
bool same_projection_prefix(const Workload& current, const Workload& previous,
    uint32_t pair, uint32_t projection) noexcept {
    constexpr uint32_t perspective_type = 1U;
    if (pair >= current.fbPairCount || pair >= previous.fbPairCount) return false;
    if (current.fbPairCount > current.fbPairs.size() ||
        previous.fbPairCount > previous.fbPairs.size()) return false;

    for (uint32_t f = 0; f <= pair; ++f) {
        const auto& cur = current.fbPairs[f];
        const auto& prev = previous.fbPairs[f];
        if (cur.projectionCount > cur.projections.size() ||
            prev.projectionCount > prev.projections.size()) return false;

        uint32_t comparedCount = 0;
        if (f < pair) {
            // Earlier passes must match completely.
            if (cur.projectionCount != prev.projectionCount) return false;
            comparedCount = cur.projectionCount;
        } else {
            // Only perspective passes have stable camera ordinals. The pause
            // HUD inserts orthographic counter views mid-list while keeping
            // the same type prefix, so its slot is not a persistent identity.
            if (projection >= cur.projectionCount ||
                projection >= prev.projectionCount) return false;
            if (static_cast<uint32_t>(cur.projections[projection].type) != perspective_type ||
                static_cast<uint32_t>(prev.projections[projection].type) != perspective_type) return false;
            comparedCount = projection + 1;
        }
        for (uint32_t p = 0; p < comparedCount; ++p) {
            if (cur.projections[p].type != prev.projections[p].type) return false;
        }
    }
    return true;
}

inline bool allow_scene_pass_pair(bool stable_pass, uint32_t current_pair,
    uint32_t current_projection, uint32_t previous_pair, uint32_t previous_projection) noexcept {
    // Preserve a pass when its prefix is stable on either side of a candidate.
    // Later passes may appear/disappear without reopening cross-camera matches.
    // Reserving both sides also prevents an unstable view from stealing a
    // stable view's previous history during greedy candidate selection.
    return !stable_pass || (current_pair == previous_pair &&
        current_projection == previous_projection);
}
} // namespace tooie::rt64_match
