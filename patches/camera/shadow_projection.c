#define F3DEX_GBI_2
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if TOOIE_BK_PIPELINE
/* BK selection. The whole player-shadow producer (A6DAC: blob A5DB0; projected A6B24 fallback and
 * local lights; A6250 body and attachment) is owned by the generic BK shadow scope
 * (silo/bk_shadow_attach.inc): owner sample IDs, the shared float/graph path, the bit40
 * root frame and discontinuities. This file keeps only what BK has no counterpart for, the
 * projected-texture pass (execution-facts53 4). The bit40 projection policy before the projection MUL/NOPUSH is
 * owned privately by the selected model operation (patches/model_patches.c, tooie_model_bit40_projection).
 *  - the compositor correction: a full 304x228 copy when this A6250 activation's body was tagged,
 *    and the texture-LUT NONE mode scope around the strip compositor (A5F84/A6180), checked
 *    closed at the A69DC completion join.
 * No resource, transformation, topology, selector, camera-production, once-per-construction,
 * fallback-only, attachment-refusal or byte-budget admission remains. E4640, the saved-camera
 * projection restore, is untouched. Original skip exits are untouched. */
#include "camera_projection_internal_04.h"
#include "../silo/silo_bridge.h"
#include "camera_actor_admission.h"
#include "../silo/bk_pipeline.h"
#include "rt64_extended_gbi.h"
_Static_assert(G_SETOTHERMODE_H==0xE3 && G_MDSFT_TEXTLUT==14,"F3DEX2 TEXTLUT");
#define SHADOW_HELPER __attribute__((section(".tooie_shadow_helpers"),noinline))
#include "shadow_state.h"
/* Unchanged 56-byte layout; the BK selection uses only epoch, composite, mode_open, fault (a
 * diagnostic: a mode push found open) and args. */
__attribute__((section(".tooie_shadow_state"),aligned(4),used))
struct ShadowState shadow_pending={.magic=0x53484403u};
/* Called once after accepted camera construction_begin establishes this epoch. */
SHADOW_HELPER void tooie_shadow_reset(u32 owner_frame) {
    if (!owner_frame) {
        return;
    }
    if (CAM_STATE.owner_frame != owner_frame) {
        return;
    }
    if (!CAM_STATE.control.active) {
        return;
    }
    if (CAM_STATE.control.latch) {
        return;
    }
    if (shadow_pending.mode_open) {
        shadow_pending.fault = 1;
    }
    shadow_pending.epoch = CAM_STATE.control.epoch;
    shadow_pending.composite = 0;
    shadow_pending.mode_open = 0;
}
/* The shadow-owned and menu-scope bit40 predicates and the projection policy moved to the selected model
 * operation (patches/model_patches.c). These ID-range invariants still bind the menu/UI projection mirror
 * IDs it emits. */
_Static_assert(
    TOOIE_BK_MENU_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET >=
        TOOIE_BK_MENU_ID_END + 5u * TOOIE_BK_TRANSFORM_ID_COUNT &&
    TOOIE_BK_MENU_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET >= TOOIE_CAMERA_TRANSITION_ID_END &&
    TOOIE_BK_MENU_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET <= 0x40000000u,
    "menu projection IDs follow the transition model/projection IDs, below the product labels");
_Static_assert(
    TOOIE_BK_UI_ID_START >= TOOIE_BK_MENU_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET &&
    TOOIE_BK_UI_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET >= TOOIE_BK_UI_ID_END &&
    TOOIE_BK_UI_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET <= 0x40000000u,
    "UI model projection IDs follow the menu projection mirror, below the product labels");
/* DEFB0 (before the bit40 projection MUL/NOPUSH) is no longer a hook here: the selected model operation owns
 * that decision lexically (patches/model_patches.c, tooie_model_bit40_projection). */
/* A69D4, before the compositor argument transfer; frame = the invocation key: the address of this A6250
 * invocation's local activation token (opaque and nonzero, not a literal SP). A tagged body
 * can interpolate outside the current CPU-clipped rectangle, which neither tags nor floats can
 * enlarge, so its composite copies the whole 304x228 target (the accepted correction). */
SHADOW_HELPER u32* tooie_shadow_rectangle_args(u32 frame, u32 x, u32 y, u32 width, u32 height) {
    u32* a = shadow_pending.args;
    a[0] = x;
    a[1] = y;
    a[2] = width;
    a[3] = height;
    shadow_pending.composite = 0;
    if (frame && tooie_bk_shadow.body_frame == frame) {
        a[0] = 0;
        a[1] = 0;
        a[2] = 304;
        a[3] = 228;
        shadow_pending.composite = 1;
    }
    tooie_bk_shadow.body_frame = 0;
    return a;
}
SHADOW_HELPER u32 tooie_shadow_mode_begin(u32 cursor) {
    if (!shadow_pending.composite) {
        return cursor;
    }
    gEXPushOtherMode((Gfx*)cursor);
    gDPSetTextureLUT((Gfx*)(cursor + 8u), G_TT_NONE);
    shadow_pending.mode_open = 1;
    return cursor + 16u;
}
SHADOW_HELPER u32 tooie_shadow_mode_end(u32 cursor) {
    /* Never recheck capacity or policy here. */
    if (!shadow_pending.mode_open) {
        return cursor;
    }
    gEXPopOtherMode((Gfx*)cursor);
    shadow_pending.mode_open = 0;
    return cursor + 8u;
}
/* A69DC completion join. A mode push still open here would leave the RDP other-mode stack
 * unbalanced: an emitted-command invariant, not an admission. */
SHADOW_HELPER void tooie_shadow_complete(u32 cursor) {
    (void)cursor;
    /* The tagged-body key never outlives this activation, whichever way it completes. */
    tooie_bk_shadow.body_frame = 0;
    if (shadow_pending.mode_open) {
        shadow_pending.fault = 1;
#if TOOIE_BRIDGE_REQUIRED_STOP
        tooie_bridge_required_stop(3u);
#endif
        return;
    }
    shadow_pending.composite = 0;
}
#else
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif
