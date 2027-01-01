/* HUD item side alignment and identity (BK hud_transform_tagging.c): the original HUD pass func_800FA508 draws each
 * of the 48 D_80123880 counter slots that holds an infobar through _scinfobar_entrypoint_24 at the slot's position
 * (the infobar frame through fxdialog, then the item's own sprites and kern digits). BK aligns each score element to
 * the screen side it sits on and gives it its own matrix group; here each slot is that element:
 *   side: the slot's home X in the 304-wide HUD frame, left third left, right third right, else centred, as BK
 *     fxcommon2score/fxcommon3score choose by the element's X. Only in the presentation class (the game's widescreen
 *     mode with host width, full-width view: camera_emitters.c), where AUTO would otherwise keep the item in the
 *     centred 4:3 band; elsewhere every original command stays. The pass runs after func_800A8CCC, which selects
 *     the full-frame view 4 (func_800A89BC(4)) and sets its viewport (func_800A8B24), so the class reads that view;
 *   pin: the item's ortho draws move with it (E42F0 reads tooie_hud_item_pin), its rectangles take gEXSetRectAlign
 *     with BK's offsets, and a full-width scissor (BK gEXSetScissor LEFT/RIGHT) keeps the moved item unclipped;
 *   identity: one MODELVIEW group per slot (BK gEXMatrixGroupSimpleNormal per element); a slot that shows a new
 *     infobar or counter (D_8012B2C0) skips interpolation that frame. The pass runs once per construction, after the
 *     view loop (graphics_patches.c func_800A73F4), so a slot ID occurs once per frame;
 *   digits: each kern glyph the item draws through func_800B8DEC becomes its own quad and group (BK per-letter quads,
 *     bk_text.inc tooie_bk_text_hud_glyph), ID slot page + glyph index, cut when the letter changes, as BK cuts a
 *     score print whose value changed; its bracket viewport takes the item's viewport alignment. Every other kern
 *     letter also becomes a quad, without a group, as BK's letters without an ID.
 * The same kern owner scope serves the two other BK print owners: the pause page header (func_808012CC_gcnewpause,
 * BK gcpausemenu_printTotalsHeader) and the intro character name lines (func_800B8F88, called only by
 * func_80803990_chintrochar; BK gcparade_print), whose strings draw through the translated loop func_800B8E28. A
 * page drawn in no previous construction cuts its first frame. Other kern strings have no owner, as in BK: their
 * letters are quads without an ID.
 * The pass itself is the original operation (A7 core2/1ED3900.c func_800FA508; this tree's decomp asm). */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "rt64_extended_gbi.h"
#include "camera_aspect.h"
#include "hud_identity.h"
#include "details_hooks.h"

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif
#ifndef G_SC_NON_INTERLACE
#define G_SC_NON_INTERLACE 0
#endif

#define HUD_SLOTS TOOIE_HUD_SLOTS          /* the HUD frame of the slot positions is 304 wide (fxdialog / DF944) */
#define HUD_ID_START TOOIE_BK_HUD_ID_START
#define HUD_ID_WINDOW TOOIE_HUD_ID_WINDOW
#define HUD_TEXT_ID_START TOOIE_BK_HUD_TEXT_ID_START
#define HUD_TEXT_GLYPHS TOOIE_HUD_TEXT_GLYPHS
#define HUD_TEXT_REMEMBERED TOOIE_HUD_TEXT_REMEMBERED
#define HUD_FB_WIDTH 0x80127750u          /* s16 framebuffer dimensions (bk_text.inc BKT_FB_WIDTH/HEIGHT) */
#define HUD_FB_HEIGHT 0x80127752u

typedef struct {
    s16 home_x;          /* 0x00 */
    u8 pad2[4];
    s16 x;               /* 0x06: animated position handed to the draw */
    s16 y;               /* 0x08 */
    u8 padA[0xE];
    void *infobar;       /* 0x18 */
} TooieHudSlot;
_Static_assert(sizeof(TooieHudSlot) == 0x1C && __builtin_offsetof(TooieHudSlot, x) == 0x06 &&
               __builtin_offsetof(TooieHudSlot, infobar) == 0x18, "D_80123880 slot");
_Static_assert(HUD_ID_START >= TOOIE_BK_WEATHER_ID_END && HUD_ID_START + HUD_SLOTS * HUD_ID_WINDOW <= 0x40000000u,
               "HUD items follow the weather domain, below the product labels");

extern u8 D_801357B0;
extern TooieHudSlot D_80123880[HUD_SLOTS];
extern TooieHudSlot D_801239B4;    /* slots 11, 10 and 45 still draw while drawing is restricted */
extern TooieHudSlot D_80123998;
extern TooieHudSlot D_80123D6C;
extern s16 D_8012B2C0[];          /* counter ID per slot */
/* D_801282C0, the kern text state: +0x8 cleared before each glyph, +0xC the enable byte func_800B8DEC tests. */
typedef struct {
    u8 unk0[6];
    u8 font;            /* 0x06 */
    u8 fixed;           /* 0x07: fixed spacing; the first glyph of a string advances by half */
    u8 unk8;            /* 0x08: cleared per glyph or string; set after the first fixed-spacing glyph */
    u8 unk9[3];
    u8 enabled;         /* 0x0C */
    u8 unkD[7];
    f32 scale;          /* 0x14 */
} TooieKernState;
extern TooieKernState D_801282C0;
extern s32 func_800B81CC(Gfx **gfx, u32 x, u32 y, u32 letter);
u32 tooie_bk_text_hud_glyph(u32 buffers, u32 id, u32 cut);
_Static_assert(__builtin_offsetof(TooieKernState, font) == 0x6 && __builtin_offsetof(TooieKernState, fixed) == 0x7 &&
               __builtin_offsetof(TooieKernState, unk8) == 0x8 && __builtin_offsetof(TooieKernState, enabled) == 0xC &&
               __builtin_offsetof(TooieKernState, scale) == 0x14, "kern state");
#define KERN_PAGES 9u                     /* page 0 the pause header, 1..8 the intro name lines */
#define KERN_INTRO_LINES 8u
_Static_assert(TOOIE_BK_KERN_TEXT_ID_START + KERN_PAGES * HUD_TEXT_GLYPHS == TOOIE_BK_KERN_TEXT_ID_END, "kern pages");
extern s32 func_800D3574(u32 font);
extern s32 func_800D35BC(u32 font);
extern s32 func_800B8CFC(u8 *string);
extern void _fxkern_entrypoint_1(void *gfx, s32 x, void *string);
extern void _fxkern_entrypoint_2(void);
extern void func_800B8CE0(s32 font);
extern void *_gldbstring_entrypoint_1(u32 table, u32 index);
_Static_assert(HUD_TEXT_ID_START + HUD_SLOTS * HUD_TEXT_GLYPHS == TOOIE_BK_HUD_TEXT_ID_END &&
               HUD_ID_START + HUD_SLOTS * HUD_ID_WINDOW == TOOIE_BK_HUD_ID_END, "HUD letter pages and item groups");
extern s32 func_800A9C98(void);
extern s32 func_800DB9B0(void);
extern void _scinfobar_entrypoint_24(void *buffers, void *infobar, s32 x, s32 y);

s32 tooie_hud_item_pin;
static void *hud_last_infobar[HUD_SLOTS];
static s16 hud_last_counter[HUD_SLOTS];
static u8 hud_last_letter[HUD_SLOTS][HUD_TEXT_REMEMBERED];
/* The open kern owner page: its first glyph ID (0: none), glyph count, remembered letters and freshness. */
static u32 kern_base;
static u32 kern_glyph;
static u8 *kern_last;
static u32 kern_fresh;
static u8 kern_page_last[KERN_PAGES][HUD_TEXT_REMEMBERED];
static u32 kern_page_frame[KERN_PAGES];
static u32 kern_intro_frame;
static u32 kern_intro_line;

/* Open a named page: fresh unless it drew in the previous construction. */
static void kern_open_page(u32 page)
{
    u32 frame = tooie_bk_state.diagnostics.frames;

    kern_base = TOOIE_BK_KERN_TEXT_ID_START + page * HUD_TEXT_GLYPHS;
    kern_glyph = 0;
    kern_last = kern_page_last[page];
    kern_fresh = kern_page_frame[page] + 1u != frame && kern_page_frame[page] != frame;
    kern_page_frame[page] = frame;
}

/* The glyph just drawn (func_800B81CC advanced the cursor past `before`) becomes its letter quad, as BK draws every
 * letter as a quad: with the open page's letter ID, or with none (no page, or past its IDs). */
static void kern_glyph_drawn(Gfx **gfx, u32 before, u32 letter)
{
    u32 k;
    u32 id = 0u;
    u32 cut = 0u;

    if ((u32)*gfx < before + 24u) {
        return;
    }
    if (kern_base != 0u) {
        k = kern_glyph++;
        id = tooie_kern_letter_id(kern_base, k);
        if (id != 0u) {
            cut = tooie_hud_letter_cut(kern_last, k, letter, kern_fresh);
        }
    }
    tooie_bk_text_hud_glyph((u32)gfx, id, cut);
}


/* One slot's draw with its side pin and group. */
static void hud_draw_slot(void *buffers, s32 index, TooieHudSlot *slot, u32 presentation)
{
    Gfx **gfx = (Gfx **)buffers;
    s32 side = presentation ? tooie_hud_side(slot->home_x) : 0;
    s32 width = *(volatile s16 *)HUD_FB_WIDTH;
    s32 height = *(volatile s16 *)HUD_FB_HEIGHT;
    s32 offset = side > 0 ? -width * 4 : 0;
    u32 origin = side < 0 ? G_EX_ORIGIN_LEFT : G_EX_ORIGIN_RIGHT;
    u32 id = tooie_hud_item_id(HUD_ID_START, (u32)index);
    s16 counter = D_8012B2C0[index];
    u32 fresh = hud_last_infobar[index] != slot->infobar || hud_last_counter[index] != counter;

    hud_last_infobar[index] = slot->infobar;
    hud_last_counter[index] = counter;
    if (side != 0) {
        gEXPushScissor((*gfx)++);
        gEXSetScissor((*gfx)++, G_SC_NON_INTERLACE, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, 0, height);
        gEXSetRectAlign((*gfx)++, origin, origin, offset, 0, offset, 0);
        gEXSetViewportAlign((*gfx)++, origin, offset, 0);
    }
    if (fresh) {
        gEXMatrixGroup((*gfx)++, id, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_COMPONENT_SKIP,
                       G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
                       G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE, G_EX_ASPECT_AUTO,
                       G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
    } else {
        /* BK patches.h gEXMatrixGroupSimpleNormal: position, rotation, scale, skew and perspective interpolate,
         * vertices skip, tiles interpolate, texcoords skip, look-at AUTO. */
        gEXMatrixGroup((*gfx)++, id, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_COMPONENT_INTERPOLATE,
                       G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
                       G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_INTERPOLATE, G_EX_ORDER_LINEAR,
                       G_EX_EDIT_NONE, G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
    }
    tooie_hud_item_pin = side;
    kern_base = tooie_hud_letter_id(HUD_TEXT_ID_START, (u32)index, 0u);
    kern_glyph = 0;
    kern_last = hud_last_letter[index];
    kern_fresh = fresh;
    _scinfobar_entrypoint_24(buffers, slot->infobar, slot->x, slot->y);
    kern_base = 0;
    tooie_hud_item_pin = 0;
    gEXPopMatrixGroup((*gfx)++, G_MTX_MODELVIEW);
    if (side != 0) {
        gEXSetViewportAlign((*gfx)++, G_EX_ORIGIN_NONE, 0, 0);
        gEXSetRectAlign((*gfx)++, G_EX_ORIGIN_NONE, G_EX_ORIGIN_NONE, 0, 0, 0, 0);
        gEXPopScissor((*gfx)++);
    }
    /* Only count a returned infobar draw. Use the assigned ID from before
     * the call, including when the slot is reassigned during the draw. */
    tooie_details_hud_draw(counter);
}

/* Kern glyph (original 800B8DEC): while the enable byte is set, clear +0x8 and draw the glyph through
 * func_800B81CC, whose advance is returned (the original's v0; the state address when disabled). Inside a HUD item
 * the rectangle the glyph emitted becomes its letter quad. */
RECOMP_FORCE_PATCH s32 func_800B8DEC(Gfx **gfx, u32 x, u32 y, u32 letter)
{
    u32 before;
    u32 k;
    u32 cut;
    s32 advance;

    letter &= 0xFFu;
    if (D_801282C0.enabled == 0) {
        return (s32)&D_801282C0;
    }
    D_801282C0.unk8 = 0;
    before = (u32)*gfx;
    advance = func_800B81CC(gfx, x, y, letter);
    kern_glyph_drawn(gfx, before, letter);
    return advance;
}

/* Kern string (original 800B8E28): while enabled, each byte through func_800B81CC, advancing by half the first
 * glyph's advance under fixed spacing, then by each glyph's advance (or the font's fixed width when it returns 0),
 * or by the font width without fixed spacing. Returns the original's last v0. */
RECOMP_FORCE_PATCH s32 func_800B8E28(Gfx **gfx, s32 x, s32 y, u8 *string)
{
    s32 fixed_width = 0;
    s32 font_width = 0;
    s32 result;
    s32 advance;
    u32 before;
    u32 letter;

    if (D_801282C0.enabled == 0) {
        return 0;
    }
    if (D_801282C0.fixed != 0) {
        result = func_800D3574(D_801282C0.font);
        fixed_width = (s32)((f32)result * D_801282C0.scale);
    } else {
        result = func_800D35BC(D_801282C0.font);
        font_width = (s32)((f32)result * D_801282C0.scale);
    }
    D_801282C0.unk8 = 0;
    for (letter = string[0]; letter != 0u; letter = string[0]) {
        before = (u32)*gfx;
        advance = func_800B81CC(gfx, (u32)x, (u32)y, letter);
        kern_glyph_drawn(gfx, before, letter);
        string++;
        if (D_801282C0.fixed != 0 && D_801282C0.unk8 == 0) {
            x += advance / 2;
            D_801282C0.unk8 = 1;
            result = advance;
        } else if (D_801282C0.fixed == 0) {
            x += font_width;
            result = font_width;
        } else {
            result = advance != 0 ? advance : fixed_width;
            x += result;
        }
    }
    return result;
}

/* Centred kern line (original 800B8F88), called only by the intro character owner: each call this construction is
 * the next name line page. */
RECOMP_FORCE_PATCH void func_800B8F88(Gfx **gfx, s32 y, u8 *string)
{
    s32 x = (0x130 - func_800B8CFC(string)) / 2;
    u32 frame = tooie_bk_state.diagnostics.frames;
    u32 enclosing = kern_base;

    if (kern_intro_frame != frame) {
        kern_intro_frame = frame;
        kern_intro_line = 0;
    }
    if (enclosing == 0u && kern_intro_line < KERN_INTRO_LINES) {
        kern_open_page(1u + kern_intro_line);
    }
    kern_intro_line += 1u;
    func_800B8E28(gfx, x, y, string);
    if (enclosing == 0u) {
        kern_base = 0;
    }
}

/* Pause page header (original 808012CC): while shown, the header font and the page's title string at the header's
 * sliding X + 0x20. */
RECOMP_FORCE_PATCH void func_808012CC_gcnewpause(u8 *pause, void *gfx)
{
    void *string;
    u32 enclosing = kern_base;

    if (pause[0x1B] == 0u) {
        return;
    }
    _fxkern_entrypoint_2();
    func_800B8CE0(0xC28);
    string = _gldbstring_entrypoint_1(*(u32 *)(pause + 0x14), pause[0x1]);
    if (enclosing == 0u) {
        kern_open_page(0u);
    }
    _fxkern_entrypoint_1(gfx, *(s16 *)(pause + 0x18) + 0x20, string);
    if (enclosing == 0u) {
        kern_base = 0;
    }
}

/* HUD pass (original 800FA508). */
RECOMP_FORCE_PATCH void func_800FA508(void *buffers)
{
    s32 restricted;
    s32 index;
    u32 presentation;
    TooieHudSlot *slot;

    if (D_801357B0 == 0) {
        return;
    }
    restricted = func_800A9C98() != 0;
    if (!restricted) {
        restricted = func_800DB9B0() != 0;
    }
    presentation = tooie_camera_wide_presentation();
    for (index = 0; index < HUD_SLOTS; index++) {
        slot = &D_80123880[index];
        if (slot->infobar == NULL) {
            continue;
        }
        if (restricted && slot != &D_801239B4 && slot != &D_80123998 && slot != &D_80123D6C) {
            continue;
        }
        hud_draw_slot(buffers, index, slot, presentation);
    }
}
