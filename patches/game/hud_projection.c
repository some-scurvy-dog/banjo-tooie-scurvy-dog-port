/* Adapted from Allomgie 7f7bedd core2/1EBCFC0.c, func_800E42F0 (line 449). @recomp marks policy change. */
#define F3DEX_GBI_2
#include <ultra64.h>
#include <PR/gbi.h>
#include "gfx.h"
#include "hud_policy.h"
#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))

typedef struct {
    Gfx* gfx;
    Mtx* mtx;
} GfxMtxCursors;

extern Mtx* D_8012D554;
_Static_assert(sizeof(u32) == sizeof(f32) && sizeof(f32) == 4,
               "HUD float representation ABI");
_Static_assert(sizeof(void*) == 4 && sizeof(GfxMtxCursors) == 8 &&
               sizeof(Gfx) == 8 && sizeof(Mtx) == 64, "HUD graphics ABI");

TOOIE_RECOMP_PATCH void func_800E42F0(GfxMtxCursors* cursors, s32 use_widescreen) {
    Gfx* cur_gfx = cursors->gfx;
    Mtx* cur_mtx = cursors->mtx;
    union { u32 bits; f32 value; } half_width;
    f32 left, right;
    /* @recomp Native supplies raw samples only; the guest computes the
       native-width half extent in binary64, then f32. A zero representation
       keeps the original bounds. The original live halfword remains
       guest-owned, independently of these samples and the caller's
       use_widescreen argument. */
    half_width.bits = 0;
    if (tooie_get_hud_widescreen_enabled() &&
        tooie_get_hud_proportions() != TOOIE_HUD_PROPORTIONS_STRETCH) {
        half_width.value = (f32)(810.0 * tooie_hud_aspect_ratio(tooie_get_hud_aspect_bits()) /
                                 (16.0 / 9.0));
    }
    if (widescreen_enabled && half_width.bits != 0) {
        left = -half_width.value;
        right = half_width.value;
    } else if (use_widescreen && widescreen_enabled) {
        left = -(s32)(SCREEN_WIDTH * 2 * WIDESCREEN_ADJUSTMENT);
        right = (s32)(SCREEN_WIDTH * 2 * WIDESCREEN_ADJUSTMENT);
    } else {
        left = -SCREEN_WIDTH * 2;
        right = SCREEN_WIDTH * 2;
    }
    guOrtho(cur_mtx, left, right, -SCREEN_HEIGHT * 2, SCREEN_HEIGHT * 2,
            -50.0f, 50.0f, 1.0f);
    gSPMatrix(cur_gfx++, OS_K0_TO_PHYSICAL(cur_mtx++),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    D_8012D554 = cur_mtx - 1;
    guMtxIdent(cur_mtx);
    gSPMatrix(cur_gfx++, OS_K0_TO_PHYSICAL(cur_mtx++),
              G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    cursors->gfx = cur_gfx;
    cursors->mtx = cur_mtx;
}
