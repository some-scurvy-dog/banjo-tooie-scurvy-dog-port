#ifndef TOOIE_CAMERA_ASPECT_H
#define TOOIE_CAMERA_ASPECT_H
/* The BK-style aspect arithmetic, shared by the guest owners (camera_emitters.c, ui_model_patches.c,
 * transition_patches.c) and the native test (tests/camera_aspect_test.cpp). RT64 AUTO scales a full-width
 * projection's X column (index 0) by source/target, the source being the 4:3 framebuffer and the target the host
 * aspect; RT64 places a narrower view at its original physical width. The game keeps its own view aspect (its
 * widescreen mode multiplies the viewport ratio by D_80041710 = 4/3). */
#include "widescreen_settings_abi.h"

/* Reticle route ortho half-width: the original E2DF0 compensates the reticle by (4/3) / view aspect, which contains
 * 1 / multiplier; narrowing the 4:3 bounds by the same multiplier cancels it. */
static inline float tooie_aspect_reticle_half_width(float multiplier) {
    return 608.0f / multiplier;
}

/* Wide-loader ortho half-width: the original truncates 608 * D to 810 bounds; without the television stretch the same
 * geometry takes 810 / D. */
static inline float tooie_aspect_wide_half_width(float multiplier) {
    return 810.0f / multiplier;
}

/* Wide-loader position spread in the anamorphic class: with 810/D bounds it places a wide model at p exactly where a
 * wide=0 element at p is (608 bounds), so the loader's screens keep one layout with their text and sprites. */
static inline float tooie_aspect_wide_band_spread(float multiplier) {
    return 810.0f / (608.0f * multiplier);
}

/* Extension beyond the game's own 16:9 presentation in the full-width presentation class: target / 16:9 (at least 1).
 * The transition masks, which cover the game's 16:9 view, widen by it (tooie_aspect_transition_scale). 1 without host
 * width. */
static inline float tooie_aspect_wide_extension(unsigned int settings) {
    float target = tooie_host_width_over_16x9(settings);
    return target > 1.0f ? target : 1.0f;
}

/* Transition mask draw scale (transition_patches.c), after BK transition_patches.c gctransition_draw. BK multiplies a
 * transition's own scalar s by its coverage, cur / original aspect (1 at the original aspect), plus 0.1 "to account
 * for overscan removal". It does this for every uid except the falling pieces (0x10 in, 0x11 out) and for a draw
 * without a config (only its loading states 1/6 reach that draw). The falling pieces widen model X only, with no margin.
 *
 * Tooie's animated masks already carry the game's own view-aspect scalar. func_80800098 makes game = s * A, with
 * A = view aspect * 3/4: 1 at the 4:3 view, 4/3 at the game's 16:9 view. In the presentation class the extension
 * E = target / 16:9 widens that (E = 1 outside the class), so the coverage is A * E (target * 3/4 in the class). The
 * margin composes once, against s rather than the already-scaled game value:
 *     scale = game * E + 0.1 * s = s * (A * E + 0.1)
 * This is BK's target / (4/3) + 0.1 at the same target, and 1.1 at the original aspect. Adding 0.1 to E instead would
 * give s * A * (E + 0.1), a margin scaled by A.
 *
 * The other draws:
 *   - Hold draws (states 2/7, BK's loading states 1/6) have no view-aspect scalar (s = game = 1), so a non-falling hold
 *     draw takes E + 0.1, uniformly.
 *   - The static falling-piece draws (a hold, mask-in 0x10, mask-out 0x11) keep game and widen X by E.
 *   - A falling-piece uid in an animated draw keeps uniform E, without the margin. */
#define TOOIE_TRANSITION_DRAW_HOLD 0u
#define TOOIE_TRANSITION_DRAW_MASK_IN 1u
#define TOOIE_TRANSITION_DRAW_MASK_OUT 2u
#define TOOIE_TRANSITION_OVERSCAN_MARGIN 0.1f
typedef struct {
    float scale;   /* the DE448 scalar */
    float x_cover; /* model-X-only widening (1: none) */
} TooieTransitionScale;

static inline TooieTransitionScale tooie_aspect_transition_scale(unsigned int draw, unsigned int uid, float own,
                                                                 float game, float extension) {
    TooieTransitionScale out;
    unsigned int falling = uid == 0x10u || uid == 0x11u;

    if ((draw == TOOIE_TRANSITION_DRAW_HOLD && falling) || (draw == TOOIE_TRANSITION_DRAW_MASK_IN && uid == 0x10u) ||
        (draw == TOOIE_TRANSITION_DRAW_MASK_OUT && uid == 0x11u)) {
        out.scale = game;
        out.x_cover = extension;
    } else {
        out.scale = falling ? game * extension : game * extension + TOOIE_TRANSITION_OVERSCAN_MARGIN * own;
        out.x_cover = 1.0f;
    }
    return out;
}

/* HUD item pin (hud_patches.c, BK hud_transform_tagging.c side alignment): a side-pinned item moves its ortho bounds
 * by half * (target / (4/3) - 1), which under AUTO puts the 4:3 content's edge on the screen's edge, as
 * gEXSetRectAlign does for its rectangles. Factor target / (4/3) = extension * 4/3 (the host targets are at least
 * 16:9). */
static inline float tooie_aspect_hud_pin_shift(float half, unsigned int settings) {
    return half * (tooie_aspect_wide_extension(settings) * (4.0f / 3.0f) - 1.0f);
}

#ifndef __cplusplus
extern f32 D_80041710; /* the game's widescreen multiplier, 4/3 */
/* camera_emitters.c: the game's effective wide mode with host width, for a participating view (D cancelled). */
u32 tooie_camera_wide_anamorphic(void);
/* camera_emitters.c: the anamorphic class in the current view's full-width viewport (extension beyond 16:9). */
u32 tooie_camera_wide_presentation(void);
/* hud_patches.c: -1 left, 1 right, 0 none: the side the HUD item being drawn is pinned to (E42F0 reads it). */
extern s32 tooie_hud_item_pin;
#endif
#endif
