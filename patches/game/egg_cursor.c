/* Adapted from pinned A7 7f7bedd overlays/ba/egg/cursor.c
   baeggcursor_entrypoint_1. A private view names only the consumed cursor
   component fields; @recomp marks policy change. */
#include <ultra64.h>
#include "gfx.h"
#include "overlays/ba/playerstate.h"
#include "hud_policy.h"
#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))

/* Consumed fields of the egg-cursor component whose pointer the player carries
   at +0x68, inside the public PlayerState's pad48. Names are use-based; unread
   bytes stay padding. */
typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ u8 predicate_a;
    /* 0x09 */ u8 pad9;
    /* 0x0A */ u8 predicate_b;
    /* 0x0B */ u8 padB[9];
    /* 0x14 */ s32 draw_scalar;
    /* 0x18 */ f32 draw_scale;
} EggCursorComponent;

typedef struct {
    /* 0x00 */ u8 pad0[0x68];
    /* 0x68 */ EggCursorComponent* cursor;
} EggCursorPlayerView;

_Static_assert(__builtin_offsetof(EggCursorPlayerView, cursor) == 0x68 &&
               __builtin_offsetof(EggCursorComponent, x) == 0x00 &&
               __builtin_offsetof(EggCursorComponent, y) == 0x04 &&
               __builtin_offsetof(EggCursorComponent, predicate_a) == 0x08 &&
               __builtin_offsetof(EggCursorComponent, predicate_b) == 0x0A &&
               __builtin_offsetof(EggCursorComponent, draw_scalar) == 0x14 &&
               __builtin_offsetof(EggCursorComponent, draw_scale) == 0x18, "egg cursor consumed offsets");

extern Mtx* D_8012D554;
extern s32 func_800A89F8(PlayerState* player);
extern s32 func_800A4C68(PlayerState* player);
extern s32 func_800A9C98(void);
extern void func_800E253C(f32);
extern void func_800E257C(s32);
extern void func_800E2434(s32);
extern void func_800E24CC(s32);
extern s32 func_800A7180(void);
extern s32 func_800D674C(s32);
extern void func_800E30E0(s32, s32, s32, s32*);
_Static_assert(sizeof(void*) == 4 && sizeof(Mtx) == 64, "egg reticle ABI");

/* The cursor sprite already applies its own inverse-aspect X scale. Undo
   only the additional native-width ortho X scale on the matrix published by
   func_800E42F0; its translation and the world matrix stay put. */
TOOIE_HUD_INLINE void tooie_hud_egg_reticle_restore(void) {
    u32 matrix;
    u32* words;
    f32 native_half_width;
    u32 expected_m00;
    u32 original_m00;

    if (!tooie_get_hud_widescreen_enabled()) {
        return;
    }
    if (tooie_get_hud_proportions() != TOOIE_HUD_PROPORTIONS_ORIGINAL) {
        return;
    }
    if (widescreen_enabled == 0) {
        return;
    }
    matrix = (u32)D_8012D554;
    if (matrix < TOOIE_HUD_RDRAM_FIRST || matrix > TOOIE_HUD_RDRAM_END - sizeof(Mtx) || (matrix & 7) != 0) {
        return;
    }
    native_half_width = (f32)(810.0 * tooie_hud_aspect_ratio(tooie_get_hud_aspect_bits()) / (16.0 / 9.0));
    expected_m00 = (u32)((1.0f / native_half_width) * 65536.0f);
    original_m00 = (u32)((1.0f / 608.0f) * 65536.0f);
    words = (u32*)matrix;
    /* guMtxF2L packs M00's integer half at +0 and fractional half at +0x20;
       the companion M01 is zero in both words for this symmetric ortho. */
    if (words[0] != 0) {
        return;
    }
    if (words[8] != expected_m00 << 16) {
        return;
    }
    words[8] = original_m00 << 16;
}

TOOIE_RECOMP_PATCH void baeggcursor_entrypoint_1(PlayerState* player) {
    EggCursorPlayerView* player_fields = (EggCursorPlayerView*)player;
    s32 cursor_position[2];
    s32 expected_view;
    s32 draw_buffer;

    /* func_800A89F8 and func_800A4C68 must agree. Every component field below
       is read through the player's +0x68 pointer at its original point, so a
       callee that replaces that pointer is observed. */
    expected_view = func_800A89F8(player);
    if (func_800A4C68(player) == expected_view && player_fields->cursor->predicate_a != 0 &&
        player_fields->cursor->predicate_b != 0 && !func_800A9C98()) {
        func_800E253C(player_fields->cursor->draw_scale);
        func_800E257C(player_fields->cursor->draw_scalar);
        func_800E2434(1);
        func_800E24CC(1);
        cursor_position[0] = player_fields->cursor->x * 4.0f;
        cursor_position[1] = player_fields->cursor->y * 4.0f;
        draw_buffer = func_800A7180();
        func_800E30E0(draw_buffer, func_800D674C(0x64E), 0, cursor_position);
        /* @recomp Restore this sprite's original ortho X scale after the
           actual draw returns. */
        tooie_hud_egg_reticle_restore();
    }
}
