/* Adapted from pinned A7 7f7bedd core2/1ED3900.c func_800FA508 and
   overlays/sc/infobar.c scinfobar_entrypoint_24. Private views name only the
   fields this operation reads; @recomp marks policy change. */
#define F3DEX_GBI_2
#include <ultra64.h>
#include <PR/gbi.h>
#include "gfx.h"
#include "rt64_extended_gbi.h"
#include "hud_policy.h"
#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))

typedef struct InfobarView InfobarView;

/* One 0x1C-byte D_80123880 counter slot. Only the fields this operation reads
   are named; the other bytes of the original InfobarState are padding. */
typedef struct {
    /* 0x00 */ s16 home_x;
    /* 0x02 */ u8 pad2[4];
    /* 0x06 */ s16 animated_x;
    /* 0x08 */ s16 animated_y;
    /* 0x0A */ u8 padA[0xE];
    /* 0x18 */ InfobarView* infobar;
} CounterSlot;

/* The consumed fields of the infobar (scinfobar_entrypoint_0) that a slot hands
   to its draw owner. func_80800144_scinfobar moves transition between 100
   hidden, 101 fading in, 102 shown and 103 fading out; fade is its progress. */
struct InfobarView {
    /* 0x00 */ u8 transition;
    /* 0x01 */ u8 pad1;
    /* 0x02 */ u8 pending_transition;
    /* 0x03 */ u8 pad3;
    /* 0x04 */ s16 dialog_index;
    /* 0x06 */ s16 next_dialog_index;
    /* 0x08 */ u8 pad8[0xC];
    /* 0x14 */ f32 fade;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ s32 callback_index;
    /* 0x20 */ u8 pad20[0x12];
    /* 0x32 */ u8 dialog_handle;
};

#define INFOBAR_HIDDEN 100
#define INFOBAR_FADING_IN 101

/* One 12-byte D_80800D54_scinfobar row; only its numeric draw function is read.
   The table has no measured extent, so callback_index is used unchanged. */
typedef struct {
    s32 (*draw_numeric)(s32 gfx_context, InfobarView* infobar, s32 x, s32 y);
    u8 pad4[8];
} InfobarDrawRow;

extern u8 D_801357B0;    /* global counter admission */
extern CounterSlot D_80123880[48];
extern s32 D_801239B4;   /* slot 11 */
extern s32 D_80123998;   /* slot 10 */
extern s32 D_80123D6C;   /* slot 45 */
extern s16 D_8012B2C0[]; /* counter ID per slot, written by func_800D22E0 */
extern InfobarDrawRow D_80800D54_scinfobar[];
extern s32 func_800A9C98(void);
extern s32 func_800DB9B0(void);
extern void _scinfobar_entrypoint_24(s32 gfx_context, InfobarView* infobar, s32 x, s32 y);
extern void func_808006EC_scinfobar(void* gfx_context, InfobarView* infobar, s32 x, s32 y);
extern void func_80800608_scinfobar(s32 gfx_context, s32 dialog_index, s32 x, s32 y, s32 alpha,
                                    s32 dialog_handle);
_Static_assert(sizeof(void*) == 4 && sizeof(Gfx) == 8, "HUD counter pointer and command width");
_Static_assert(sizeof(CounterSlot) == 0x1C && __builtin_offsetof(CounterSlot, home_x) == 0x00 &&
               __builtin_offsetof(CounterSlot, animated_x) == 0x06 &&
               __builtin_offsetof(CounterSlot, animated_y) == 0x08 &&
               __builtin_offsetof(CounterSlot, infobar) == 0x18, "D_80123880 slot view");
_Static_assert(__builtin_offsetof(InfobarView, transition) == 0x00 &&
               __builtin_offsetof(InfobarView, pending_transition) == 0x02 &&
               __builtin_offsetof(InfobarView, dialog_index) == 0x04 &&
               __builtin_offsetof(InfobarView, next_dialog_index) == 0x06 &&
               __builtin_offsetof(InfobarView, fade) == 0x14 &&
               __builtin_offsetof(InfobarView, callback_index) == 0x1C &&
               __builtin_offsetof(InfobarView, dialog_handle) == 0x32, "infobar consumed offsets");
_Static_assert(sizeof(InfobarDrawRow) == 12, "D_80800D54_scinfobar row stride");
_Static_assert(SCREEN_WIDTH == 304 && SCREEN_HEIGHT == 228, "native HUD frame");

/* Source-identified ordinary counters. Air (0xCD) and custom/minigame types
   such as 0x102 stay authored in this tree. */
#define COUNTER_HEALTH 0xCF
#define COUNTER_NOTES 0xD0
#define COUNTER_BLUE_EGGS 0xD1
#define COUNTER_CLOCKWORK_EGGS 0xD5
#define COUNTER_JIGGIES 0xD6
#define COUNTER_RED_FEATHERS 0xD7
#define COUNTER_GOLD_FEATHERS 0xD8
#define COUNTER_EMPTY_HONEYCOMBS 0xDA
#define COUNTER_FIRST_JINJO 0xE1
#define COUNTER_LAST_JINJO 0xE9

TOOIE_HUD_INLINE s32 tooie_hud_is_ordinary_counter(u16 counter_id) {
    return counter_id == COUNTER_HEALTH ||
           counter_id == COUNTER_NOTES ||
           (counter_id >= COUNTER_BLUE_EGGS && counter_id <= COUNTER_CLOCKWORK_EGGS) ||
           counter_id == COUNTER_JIGGIES ||
           (counter_id >= COUNTER_RED_FEATHERS && counter_id <= COUNTER_GOLD_FEATHERS) ||
           counter_id == COUNTER_EMPTY_HONEYCOMBS ||
           (counter_id >= COUNTER_FIRST_JINJO && counter_id <= COUNTER_LAST_JINJO);
}

/* lround() for |value| < 2^31. Truncation is exact, so is value - whole (its
   fraction bits are a subset of value's significand), and comparing that
   exact fraction with one half rounds ties away from zero without the
   value + 0.5 error just below a tie. */
TOOIE_HUD_INLINE s32 tooie_hud_round_half_away(f64 value) {
    s32 whole = (s32)value;
    f64 fraction = value - (f64)whole;

    if (fraction >= 0.5) {
        whole += 1;
    } else if (fraction <= -0.5) {
        whole -= 1;
    }
    return whole;
}

/* Expanded layout: move an ordinary counter's animated X from the centered
   16:9 frame to the selected native width. Every preference is a fresh
   sample at its original point. Inputs are signed16 X and a producer FIT
   scale clamped to [1,2], so the product is within 2^17 before the clamp. */
TOOIE_HUD_INLINE s32 tooie_hud_counter_x(u16 counter_id, s32 original_x) {
    f64 scale;
    s32 adjusted;

    if (tooie_get_hud_counter_layout() != TOOIE_HUD_COUNTER_LAYOUT_EXPANDED) {
        return original_x;
    }
    if (!tooie_hud_is_ordinary_counter(counter_id)) {
        return original_x;
    }
    if (!tooie_get_hud_widescreen_enabled()) {
        return original_x;
    }
    scale = tooie_hud_aspect_ratio(tooie_get_hud_aspect_bits()) / (16.0 / 9.0);
    if (scale <= 1.0) {
        return original_x;
    }
    adjusted = tooie_hud_round_half_away((f64)original_x * scale);
    if (adjusted < -0x8000) {
        return -0x8000;
    }
    if (adjusted > 0x7FFF) {
        return 0x7FFF;
    }
    return adjusted;
}

/* The numeric callback's first argument is its Gfx context, whose first word
   is the live display-list cursor advanced by the game's draw helpers.
   Returns that cursor when the context and `bytes` of output stay inside
   guest RDRAM with their original alignment, else NULL. */
TOOIE_HUD_INLINE Gfx* tooie_hud_gfx_cursor(s32 gfx_context, u32 bytes) {
    u32 context = (u32)gfx_context;
    u32 cursor;

    if (context < TOOIE_HUD_RDRAM_FIRST || context > TOOIE_HUD_RDRAM_END - 4 || (context & 3) != 0) {
        return NULL;
    }
    cursor = *(u32*)gfx_context;
    if (cursor < TOOIE_HUD_RDRAM_FIRST || cursor > TOOIE_HUD_RDRAM_END - bytes || (cursor & 7) != 0) {
        return NULL;
    }
    return (Gfx*)cursor;
}

/* RT64 ordinary rectangles keep their native pixel width but are clipped by
   the game's 304-pixel scissor before widescreen placement, and an expanded
   counter X can exceed it. Re-express the same rectangle in a side-anchored
   304-pixel frame and give only this callback a full-width scissor. Returns
   nonzero only after the six-command begin block is published; that owes
   exactly one close. */
TOOIE_HUD_INLINE s32 tooie_hud_counter_rect_begin(s32 gfx_context, InfobarView* infobar, s32 callback_x) {
    CounterSlot* owner = NULL;
    s32 slot;
    f64 ratio;
    s32 center_shift;
    s32 right_side;
    s32 offset;
    u32 origin;
    Gfx* cursor;
    Gfx* command;

    if (!tooie_get_hud_widescreen_enabled()) {
        return 0;
    }
    if (tooie_get_hud_counter_layout() != TOOIE_HUD_COUNTER_LAYOUT_EXPANDED) {
        return 0;
    }
    if (tooie_get_hud_proportions() != TOOIE_HUD_PROPORTIONS_ORIGINAL) {
        return 0;
    }
    if (tooie_hud_aspect_ratio(tooie_get_hud_aspect_bits()) <= 16.0 / 9.0) {
        return 0;
    }
    if (widescreen_enabled == 0) {
        return 0;
    }
    /* scinfobar receives slot+0x18's infobar, not its slot. The first slot
       whose infobar, ordinary ID and freshly adjusted X all match owns it. */
    if (infobar == NULL) {
        return 0;
    }
    for (slot = 0; slot < 48; slot++) {
        CounterSlot* candidate = &D_80123880[slot];
        u16 counter_id;

        if ((u32)candidate->infobar != (u32)infobar) {
            continue;
        }
        counter_id = (u16)D_8012B2C0[slot];
        if (!tooie_hud_is_ordinary_counter(counter_id)) {
            continue;
        }
        if ((u32)tooie_hud_counter_x(counter_id, candidate->animated_x) != (u32)callback_x) {
            continue;
        }
        owner = candidate;
        break;
    }
    if (owner == NULL) {
        return 0;
    }

    /* Offsets are in quarter pixels relative to the chosen 304-pixel side. */
    ratio = tooie_hud_aspect_ratio(tooie_get_hud_aspect_bits()) / (4.0 / 3.0);
    center_shift = tooie_hud_round_half_away((ratio - 1.0) * (f64)SCREEN_WIDTH * 2.0);
    right_side = owner->home_x >= SCREEN_WIDTH / 2;
    offset = right_side ? -(SCREEN_WIDTH * 4) - center_shift : center_shift;
    if (offset < -0x8000 || offset > 0x7FFF) {
        return 0;
    }
    cursor = tooie_hud_gfx_cursor(gfx_context, 6 * sizeof(Gfx));
    if (cursor == NULL) {
        return 0;
    }

    /* Two-word EX macros evaluate their pointer twice; advance explicitly. */
    origin = right_side ? G_EX_ORIGIN_RIGHT : G_EX_ORIGIN_LEFT;
    command = cursor;
    gEXEnable(command);
    command += 1;
    gEXPushScissor(command);
    command += 1;
    gEXSetScissor(command, G_SC_NON_INTERLACE, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, 0, SCREEN_HEIGHT);
    command += 2;
    gEXSetRectAlign(command, origin, origin, offset, 0, offset, 0);
    command += 2;
    *(Gfx**)gfx_context = command;
    return 1;
}

/* Close a paid begin after the callback returns, at the live cursor. */
TOOIE_HUD_INLINE void tooie_hud_counter_rect_end(s32 gfx_context) {
    Gfx* cursor = tooie_hud_gfx_cursor(gfx_context, 4 * sizeof(Gfx));
    Gfx* command;

    if (cursor == NULL) {
        return;
    }
    command = cursor;
    gEXSetRectAlign(command, G_EX_ORIGIN_NONE, G_EX_ORIGIN_NONE, 0, 0, 0, 0);
    command += 2;
    gEXPopScissor(command);
    command += 1;
    gEXDisable(command);
    command += 1;
    *(Gfx**)gfx_context = command;
}

TOOIE_RECOMP_PATCH void func_800FA508(s32 gfx_context) {
    s32 drawing_restricted;
    s32 index;

    if (D_801357B0) {
        drawing_restricted = func_800A9C98() || func_800DB9B0();
        for (index = 0; index < 48; index++) {
            CounterSlot* slot = &D_80123880[index];

            if (slot->infobar != NULL) {
                /* Slots 11, 10 and 45 still draw while drawing is restricted. */
                s32 slot_exempt = slot == (CounterSlot*)&D_801239B4 ||
                                  slot == (CounterSlot*)&D_80123998 ||
                                  slot == (CounterSlot*)&D_80123D6C;
                if (!drawing_restricted || slot_exempt) {
                    s32 x = slot->animated_x;
                    /* @recomp Scripted Original 4:3 scenes clear the live
                       widescreen halfword while the profile stays latched;
                       their counters keep the authored X. */
                    if (widescreen_enabled != 0) {
                        x = tooie_hud_counter_x((u16)D_8012B2C0[index], x);
                    }
                    _scinfobar_entrypoint_24(gfx_context, slot->infobar, x, slot->animated_y);
                }
            }
        }
    }
}

TOOIE_RECOMP_PATCH void scinfobar_entrypoint_24(s32 gfx_context, InfobarView* infobar, s32 x, s32 y) {
    s32 (*draw_numeric)(s32, InfobarView*, s32, s32);
    s32 fade_alpha;
    s32 rect_paid;

    func_808006EC_scinfobar((void*)gfx_context, infobar, x, y);
    if (infobar->transition != INFOBAR_HIDDEN) {
        draw_numeric = D_80800D54_scinfobar[infobar->callback_index].draw_numeric;
        if (draw_numeric) {
            /* @recomp Scope the expanded-counter rectangle alignment to this
               callback. A paid begin closes once; settings and slots are not
               rechecked. */
            rect_paid = tooie_hud_counter_rect_begin(gfx_context, infobar, x);
            draw_numeric(gfx_context, infobar, x, y);
            if (rect_paid) {
                rect_paid = 0;
                tooie_hud_counter_rect_end(gfx_context);
            }
        }
    }
    /* A pending transition that is now current crossfades the current and next
       dialog indices; otherwise the current dialog draws opaque. */
    if (infobar->pending_transition && infobar->transition == infobar->pending_transition) {
        fade_alpha = infobar->fade * 255.0f;
        if (infobar->pending_transition == INFOBAR_FADING_IN) {
            fade_alpha = 255 - fade_alpha;
        }
        func_80800608_scinfobar(gfx_context, infobar->dialog_index, x, y, fade_alpha, infobar->dialog_handle);
        func_80800608_scinfobar(gfx_context, infobar->next_dialog_index, x, y, 255 - fade_alpha, 0);
        return;
    }
    func_80800608_scinfobar(gfx_context, infobar->dialog_index, x, y, 255, infobar->dialog_handle);
}
