/* R2 option/zoombox caller component. This file holds complete original replacements for the option draw,
 * the option lifetime, the zoombox draw and the fxdialog model/sprite callers. They add BK-style option-box
 * ownership to the original operations.
 *
 * Original operations. Only the bodies are taken; every original global, table and asset stays externally
 * owned.
 *   Allomgie/banjo-tooie 40467f7f6fd13e040a679641149eee4a2ee98dfe
 *     src/overlays/gc/newoption.c, overlay gcnewoption:
 *       gcnewoption_entrypoint_1 (343-382), gcnewoption_entrypoint_5 (411-446),
 *       gcnewoption_entrypoint_7 (453-459)
 *     src/overlays/gc/zoombox.c, overlay gczoombox:
 *       func_80800FE0_gczoombox (482-542), func_80801424_gczoombox (544-552),
 *       func_808014A8_gczoombox (554-569), gczoombox_entrypoint_2 (653-688)
 *   Allomgie/banjo-tooie 7f7beddac98802b2a9002eeb2fdaf06b0f219890
 *     src/overlays/fx/dialog.c, overlay fxdialog:
 *       fxdialog_entrypoint_3 (40-54), fxdialog_entrypoint_4 (56-69)
 * The core sprite operations func_800E30E0 and func_800E2E48 are in sprite_patches.c.
 *
 * The ownership expression is adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/projection_transform_tagging.c: func_803163A8 (zoombox model), func_803164B0 (portrait sprite)
 * and func_803162B4 (zoombox text). Keep this attribution and the upstream licence notice with this file.
 *
 * @tooie Continuity belongs only to patches/menu_state.c: slots, invocations, freshness and identities.
 * This file keeps four ephemeral authorization words (menu_scope, below) that cross original ABI frames.
 * Each word is saved in a caller local, set around one original call, and restored from that local
 * afterwards.
 * Full replacements are placed in .recomp_force_patch. The three exported helpers are in .tooie_menu_helpers. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "core2/1EAF950.h"
#include "menu_state.h"
#include "menu_patches.h"
#include "hud_identity.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif
/* New helpers use the continuity owner's helper code section (menu_state.h). They link normally. */
#define MENU_PATCH_HELPER __attribute__((section(".tooie_menu_helpers")))

/* ---- Existing guest APIs. These are ordinary declarations of the actual definitions. ---------------------- */
/* bk_pipeline.c 362-402. */
u32 tooie_bk_menu_model_begin(u32 id, u32 cut);
void tooie_bk_menu_model_end(u32 token);
/* bk_text.inc (owned by author04). Opening with base 0 keeps the no-tag scope; opening 0 closes the scope. */
u32 tooie_bk_text_scope(u32 opening, u32 base, u32 cut);
/* camera_state.c. camera_identity.h declares it only when TOOIE_BK_PIPELINE is set. */
int tooie_camera_main_admitted(void);

/* ---- Consumed views of original objects. Offsets are hexadecimal and checked below. ----------------------- */

/* gcnewoption object, size 0x260 (gcnewoption_entrypoint_2). Only fields these operations touch are named.
 * 80800000 reads count and the s16 wrap offset at +0x0A itself. */
typedef struct TooieOption {
    s16 state;              /* 0x000: draw states 2..11 */
    s16 count;              /* 0x002 */
    u8 unk004[8];           /* 0x004 */
    s16 unk00C;             /* 0x00C: _gldialog_entrypoint_0() at init */
    u8 unk00E[6];           /* 0x00E */
    f32 spacing;            /* 0x014 */
    f32 unk018;             /* 0x018 */
    u32 flags;              /* 0x01C: OPTION_FLAG bits */
    void *extra;            /* 0x020: extra (title) box */
    u8 unk024[0x10];        /* 0x024 */
    s16 wrap_font;          /* 0x034: temporary zoombox entry28 value of a wrapped box */
    u8 unk036[6];           /* 0x036 */
    void *items[5];         /* 0x03C: boxes */
    u8 unk050[0x30];        /* 0x050 */
    f32 item_y[5];          /* 0x080 */
    u8 unk094[0x1C];        /* 0x094 */
    s16 unk0B0[30];         /* 0x0B0 */
    s16 text_index[30];     /* 0x0EC: entry12 option text */
    s16 color[30][3];       /* 0x128: entry13 */
    s16 item_type[30];      /* 0x1DC: box type, given to zoombox entry36 */
    u8 unk218[30];          /* 0x218 */
    s16 unk236;             /* 0x236 */
    s16 unk238;             /* 0x238 */
    u8 unk23A[2];           /* 0x23A */
    s32 strings;            /* 0x23C: _gldbstring_entrypoint_0 handle */
    s16 strings_id;         /* 0x240 */
    u8 unk242[2];           /* 0x242 */
    s32 callback_244;       /* 0x244: entry5 a1 */
    s32 callback_248;       /* 0x248: entry5 a2 */
    s32 callback_arg;       /* 0x24C: entry5 fifth argument */
    u8 unk250;              /* 0x250 */
    u8 unk251[5];           /* 0x251 */
    s16 base_y;             /* 0x256 */
    u8 unk258[8];           /* 0x258 */
} TooieOption;

_Static_assert(sizeof(void *) == 4u, "guest pointers are 32-bit");
_Static_assert(__builtin_offsetof(TooieOption, count) == 0x002 &&
    __builtin_offsetof(TooieOption, unk00C) == 0x00C &&
    __builtin_offsetof(TooieOption, spacing) == 0x014 &&
    __builtin_offsetof(TooieOption, unk018) == 0x018 &&
    __builtin_offsetof(TooieOption, flags) == 0x01C &&
    __builtin_offsetof(TooieOption, extra) == 0x020 &&
    __builtin_offsetof(TooieOption, wrap_font) == 0x034 &&
    __builtin_offsetof(TooieOption, items) == 0x03C &&
    __builtin_offsetof(TooieOption, item_y) == 0x080 &&
    __builtin_offsetof(TooieOption, unk0B0) == 0x0B0 &&
    __builtin_offsetof(TooieOption, text_index) == 0x0EC &&
    __builtin_offsetof(TooieOption, color) == 0x128 &&
    __builtin_offsetof(TooieOption, item_type) == 0x1DC &&
    __builtin_offsetof(TooieOption, unk218) == 0x218 &&
    __builtin_offsetof(TooieOption, unk236) == 0x236 &&
    __builtin_offsetof(TooieOption, unk238) == 0x238 &&
    __builtin_offsetof(TooieOption, strings) == 0x23C &&
    __builtin_offsetof(TooieOption, strings_id) == 0x240 &&
    __builtin_offsetof(TooieOption, callback_244) == 0x244 &&
    __builtin_offsetof(TooieOption, callback_248) == 0x248 &&
    __builtin_offsetof(TooieOption, callback_arg) == 0x24C &&
    __builtin_offsetof(TooieOption, unk250) == 0x250 &&
    __builtin_offsetof(TooieOption, base_y) == 0x256 &&
    sizeof(TooieOption) == 0x260, "gcnewoption object view");

/* Bit n of the option +0x1C word. The A4 views address these bits as MSB-first bitfields. */
#define OPTION_FLAG(bit) (1u << (bit))

/* gczoombox box, heap_alloc(0x1F8) in gczoombox_entrypoint_5. */
typedef struct TooieZoombox {
    u8 line_text[2][0x30];      /* 0x000: lines 1 and 2 */
    u8 line_buffer[2][0x30];    /* 0x060: formatted lines (80800E44 output) */
    u8 unk0C0[0x80];            /* 0x0C0 */
    u16 sprite_asset;           /* 0x140 */
    u16 fade_sprite_asset;      /* 0x142: crossfade target */
    u8 unk144[0x2D];            /* 0x144 */
    u8 state;                   /* 0x171 */
    s16 type;                   /* 0x172 */
    u8 unk174[2];               /* 0x174 */
    u8 unk176;                  /* 0x176 */
    u8 unk177[0x2D];            /* 0x177 */
    f32 line_y[2];              /* 0x1A4 */
    s16 alpha;                  /* 0x1AC */
    s16 x;                      /* 0x1AE */
    s16 y;                      /* 0x1B0 */
    s16 unk1B2;                 /* 0x1B2 */
    u8 color[3];                /* 0x1B4 */
    s8 sprite_offset[2];        /* 0x1B7 */
    s8 fade_sprite_offset[2];   /* 0x1B9 */
    u8 unk1BB;                  /* 0x1BB */
    s16 unk1BC;                 /* 0x1BC: zoombox entry28/29 value */
    u8 unk1BE[2];               /* 0x1BE */
    f32 crossfade;              /* 0x1C0 */
    u8 unk1C4[0xB];             /* 0x1C4 */
    s8 sprite_frame;            /* 0x1CF */
    u8 unk1D0[0xC];             /* 0x1D0 */
    f32 scale;                  /* 0x1DC */
    u8 unk1E0[4];               /* 0x1E0 */
    u32 flags;                  /* 0x1E4: ZOOMBOX_FLAG bits */
    f32 phase;                  /* 0x1E8 */
    f32 unk1EC;                 /* 0x1EC */
    u8 unk1F0[4];               /* 0x1F0 */
    f32 unk1F4;                 /* 0x1F4 */
} TooieZoombox;

_Static_assert(__builtin_offsetof(TooieZoombox, line_buffer) == 0x060 &&
    __builtin_offsetof(TooieZoombox, sprite_asset) == 0x140 &&
    __builtin_offsetof(TooieZoombox, fade_sprite_asset) == 0x142 &&
    __builtin_offsetof(TooieZoombox, state) == 0x171 &&
    __builtin_offsetof(TooieZoombox, type) == 0x172 &&
    __builtin_offsetof(TooieZoombox, unk176) == 0x176 &&
    __builtin_offsetof(TooieZoombox, line_y) == 0x1A4 &&
    __builtin_offsetof(TooieZoombox, alpha) == 0x1AC &&
    __builtin_offsetof(TooieZoombox, x) == 0x1AE &&
    __builtin_offsetof(TooieZoombox, y) == 0x1B0 &&
    __builtin_offsetof(TooieZoombox, color) == 0x1B4 &&
    __builtin_offsetof(TooieZoombox, sprite_offset) == 0x1B7 &&
    __builtin_offsetof(TooieZoombox, fade_sprite_offset) == 0x1B9 &&
    __builtin_offsetof(TooieZoombox, unk1BC) == 0x1BC &&
    __builtin_offsetof(TooieZoombox, crossfade) == 0x1C0 &&
    __builtin_offsetof(TooieZoombox, sprite_frame) == 0x1CF &&
    __builtin_offsetof(TooieZoombox, scale) == 0x1DC &&
    __builtin_offsetof(TooieZoombox, flags) == 0x1E4 &&
    __builtin_offsetof(TooieZoombox, phase) == 0x1E8 &&
    __builtin_offsetof(TooieZoombox, unk1EC) == 0x1EC &&
    __builtin_offsetof(TooieZoombox, unk1F4) == 0x1F4 &&
    sizeof(TooieZoombox) == 0x1F8, "gczoombox box view");

/* Bit n of the box +0x1E4 word. This is the A4 views' bitfield bN; line1, line2 and dir are named there. */
#define ZOOMBOX_FLAG(bit) (1u << (bit))
#define ZOOMBOX_LINE1 ZOOMBOX_FLAG(30)
#define ZOOMBOX_LINE2 ZOOMBOX_FLAG(29)
#define ZOOMBOX_DIRECTION ZOOMBOX_FLAG(7)

/* fxdialog placement state. fxdialog_entrypoint_0..2 write it.
 * A7 dialog.c declares the base as __OSBlockInfo B_80800290_fxdialog. It also names two overlapping
 * aliases: B_808002A0_fxdialog is +0x10 and B_808002A4_fxdialog is +0x14.
 * Each read below uses the symbol the original read uses. */
typedef struct TooieFxDialogPlacement {
    f32 x;              /* 0x00 */
    f32 y;              /* 0x04 */
    s32 x_quarter;      /* 0x08: x << 2 */
    s32 y_quarter;      /* 0x0C: y << 2 */
    f32 scale;          /* 0x10: B_808002A0_fxdialog */
    f32 inverse_scale;  /* 0x14: B_808002A4_fxdialog */
} TooieFxDialogPlacement;
_Static_assert(__builtin_offsetof(TooieFxDialogPlacement, x_quarter) == 0x08 &&
    __builtin_offsetof(TooieFxDialogPlacement, scale) == 0x10 &&
    __builtin_offsetof(TooieFxDialogPlacement, inverse_scale) == 0x14, "fxdialog placement view");

/* ---- Original references. These are declarations only, called as the original bodies call them. ---------- */

/* gcnewoption overlay. */
s32 func_80800000_gcnewoption(u8 *option, s32 position);
void func_8080103C_gcnewoption(void *option);
void gcnewoption_entrypoint_40(u8 *option, s32 param_1, s32 param_2, s32 param_3, f32 param_4, f32 param_5);
/* Imports. newoption.c calls entry2/entry38 undeclared and entry28 unprototyped, so its narrow arguments
 * arrive int-promoted. These prototypes pass the same o32 words. */
void _gczoombox_entrypoint_2(void *box, void *gfx);
s16 _gczoombox_entrypoint_29(void *box);
void _gczoombox_entrypoint_28(void *box, s32 value);
void _gczoombox_entrypoint_38(void *box, s32 y);
s32 _gldbstring_entrypoint_0(s32 strings, s32 strings_id);
void _gldbstring_entrypoint_2(s32 strings_id);
s32 _gldialog_entrypoint_0(void);

/* gczoombox overlay. 80800E44 keeps its own external D_80803E80_gczoombox reference. */
void func_80800E44_gczoombox(void *box, u8 *buffer, u8 *text);
void func_8080156C_gczoombox(void *box, s32 arg);
s32 func_800A819C(void);
s32 func_800DA298(s32 flag);
void func_800B7A98(void);
void func_800B7B8C(s32 r, s32 g, s32 b);
void func_800B7ADC(s32 value);
void func_800B7B38(s32 value);
s32 func_800A8184(void);
void func_800B7B2C(s32 value);
void func_800B798C(s32 x, s32 y, u8 *text);
f32 _glintrosyncDll_entrypoint_5(void);
f32 func_800D8FF8(void);
void _fxdialog_entrypoint_0(void);
void _fxdialog_entrypoint_1(s32 x, s32 y);
void _fxdialog_entrypoint_2(f32 scale);
void _fxdialog_entrypoint_3(void *gfx, f32 extent, s32 rotation, s32 font);
void _fxdialog_entrypoint_4(s32 gfx, s32 asset, s32 frame, f32 offset_x, f32 offset_y, s32 alpha, s32 mirrored);

/* fxdialog overlay and core. 801040D0 and DFFA0 are implicit-int calls in A7.
 * DF944 uses the A7 1EB5E70.h prototype (f32 *a4, returns ImageStruct *). R3 owns its body. */
extern TooieFxDialogPlacement B_80800290_fxdialog;
extern f32 B_808002A0_fxdialog;
extern f32 B_808002A4_fxdialog;
s32 func_801040D0(u32 gfx);
void func_800EFA4C(f32 *out, f32 x, f32 y, f32 z);
void func_800DFFA0(s32 node, s32 arg1, f32 *vector);
void func_800DF41C(s32 node);
void func_800DF410(s32 font);
ImageStruct *func_800DF944(u32 a0, f32 *coords, f32 a2, f32 a3, f32 *a4, s32 a5, ImageStruct *a6);
void func_800E2554(f32 scale_x, f32 scale_y);
void func_800E257C(s32 alpha);
/* A7 1EBB4F0.h. Replaced by sprite_patches.c. */
void func_800E30E0(s32 gfx, void *image, s32 frame, void *position);

/* ---- Port state: ephemeral lexical authorization ------------------------------------------------------- */

/* Each word is set by one complete replacement around one original call. The setter saves the previous value
 * in a local and restores it afterwards.
 *   box:            box of the current option occurrence call (entry1); 0 outside one
 *   box_gate:       80801424: its box is that box and its gfx is the active option gfx
 *   model_gated:    fxdialog_entrypoint_3: box_gate during its func_800DF944 call (R3 query)
 *   sprite_buffers: 808014A8: gfx buffers of its open sprite owner during fxdialog entry4; 0 otherwise */
typedef struct TooieMenuScope {
    u32 box;
    u32 box_gate;
    u32 model_gated;
    u32 sprite_buffers;
} TooieMenuScope;
_Static_assert(sizeof(TooieMenuScope) == 16u, "menu scope is four u32 words");

static TooieMenuScope menu_scope __attribute__((section(".tooie_menu_scope"), aligned(4))) = { 0u, 0u, 0u, 0u };

/* menu_text.hpp / bk_text.inc ID layout. Each occurrence gets one block of two lines x 128 glyphs. The
 * single text projection ID follows the blocks. */
#define MENU_TEXT_FIRST_ID 0x30200000u
#define MENU_TEXT_BLOCK 256u
_Static_assert(MENU_TEXT_FIRST_ID + TOOIE_MENU_SLOTS * TOOIE_MENU_INVOCATIONS * TOOIE_MENU_BOXES *
    TOOIE_MENU_ROLES * MENU_TEXT_BLOCK == 0x30230000u, "text blocks end at the bk_text.inc projection ID");

MENU_PATCH_HELPER int tooie_menu_model_gated(void)
{
    return menu_scope.model_gated != 0u;
}

MENU_PATCH_HELPER u32 tooie_menu_sprite_buffers(void)
{
    return menu_scope.sprite_buffers;
}

/* 808014A8: 1 while its open sprite owner is an ordinary dialog box's portrait, which does not own a menu slot. */
static u32 menu_sprite_dialog;
MENU_PATCH_HELPER u32 tooie_menu_sprite_option(void)
{
    return menu_scope.sprite_buffers != 0u && menu_sprite_dialog == 0u;
}

/* Observe the raw BK diagnostics frame. Only init, retire, option enter and the A78E8 submission call this. */
static u32 menu_frame(void)
{
    return tooie_menu_frame(tooie_bk_state.diagnostics.frames);
}

/* A78E8 submission of the current construction. The raw frame is observed once through the menu continuity owner;
 * frame 0 means no construction, so nothing is submitted. */
MENU_PATCH_HELPER void tooie_menu_submit_current(void)
{
    u32 frame = menu_frame();

    if (frame != 0u) {
        tooie_menu_submitted(frame);
    }
}

/* One box occurrence of the active option: native box_begin before the zoombox entry2 call and box_end after
 * it.
 * position is the physical loop index (0 for the extra box).
 * A null box, or a gfx different from the active gfx, invalidates ownership. Neither case inherits the
 * enclosing identity. tooie_menu_leave is the state owner's context restore: it copies the saved context
 * back, as the native pop did. */
static void option_box_draw(void *box, void *gfx, u32 position, u32 role)
{
    TooieMenuContext enclosing;
    u32 enclosing_box = menu_scope.box;
    u32 enclosing_gate = menu_scope.box_gate;

    tooie_menu_active(&enclosing);
    menu_scope.box = (u32)box;
    menu_scope.box_gate = 0u;
    if (box == NULL || (u32)gfx != enclosing.gfx) {
        tooie_menu_invalidate_active();
    }
    tooie_menu_occurrence(position, role);

    _gczoombox_entrypoint_2(box, gfx);

    tooie_menu_leave(&enclosing);
    menu_scope.box = enclosing_box;
    menu_scope.box_gate = enclosing_gate;
}

/* Dialog box text (BK _printbuffer_push_new: the print's owner supplies its ID). A box that is not an admitted option
 * occurrence (conversation, sign and tutorial boxes) owns one 256-ID block (two lines of 128 glyphs, bk_text.inc) for
 * its lifetime: bound at its first text draw, released by its free (gczoombox_entrypoint_0). The first frame of a
 * binding skips interpolation, so a block never interpolates from an earlier box. */
#define MENU_DIALOG_TEXT_FIRST_ID TOOIE_BK_DIALOG_TEXT_ID_START
#define MENU_DIALOG_BOXES TOOIE_DIALOG_BOXES
_Static_assert(MENU_DIALOG_TEXT_FIRST_ID + MENU_DIALOG_BOXES * MENU_TEXT_BLOCK == TOOIE_BK_DIALOG_TEXT_ID_END,
    "dialog text blocks fill the pipeline's dialog domain");
static u32 menu_dialog_box[MENU_DIALOG_BOXES];
static u32 menu_dialog_bound[MENU_DIALOG_BOXES];
/* This draw's cut of each bound box (its text binding's first frame), reused by its frame and portraits; and the
 * frame/portrait part for the fxdialog entry3/entry4 call in progress (0: none). */
static u32 menu_dialog_cut[MENU_DIALOG_BOXES];
static u32 menu_dialog_model_id;
static u32 menu_dialog_model_cut;
static u32 menu_dialog_sprite_part = 1u;
_Static_assert(TOOIE_BK_DIALOG_PART_ID_START + MENU_DIALOG_BOXES * TOOIE_DIALOG_PARTS * 256u ==
    TOOIE_BK_DIALOG_PART_ID_END, "dialog parts fill the pipeline's dialog part domain");

/* The box's part ID and this draw's cut, or 0 when the box has no dialog slot or an owner, draw or root is open. */
static u32 menu_dialog_part(const TooieZoombox *box, u32 part, u32 *cut)
{
    u32 slot = tooie_dialog_slot(menu_dialog_box, (u32)box);

    *cut = 0u;
    if (slot >= MENU_DIALOG_BOXES || !tooie_camera_main_admitted() ||
        tooie_bk_state.owner.kind != TOOIE_BK_OWNER_NONE || tooie_bk_state.draw_depth != 0u ||
        tooie_bk_state.root_depth != 0u) {
        return 0u;
    }
    *cut = menu_dialog_cut[slot];
    return tooie_dialog_part_id(TOOIE_BK_DIALOG_PART_ID_START, slot, part);
}

static u32 menu_dialog_text_base(const TooieZoombox *box, u32 *cut)
{
    return tooie_dialog_text_base(menu_dialog_box, menu_dialog_bound, (u32)box, MENU_DIALOG_TEXT_FIRST_ID, cut);
}

static void menu_dialog_release(const TooieZoombox *box)
{
    tooie_dialog_text_release(menu_dialog_box, menu_dialog_bound, (u32)box);
}

/* Text ID base and cut for this box's lines.
 * The base is 0, which keeps the no-tag scope, unless the box is the current occurrence of an admitted
 * option. */
static u32 menu_text_base(const TooieZoombox *box, u32 *cut)
{
    TooieMenuContext active;
    u32 occurrence;

    *cut = 0u;
    tooie_menu_active(&active);
    if (menu_scope.box == 0u || menu_scope.box != (u32)box || active.valid == 0u) {
        return 0u;
    }
    if (active.slot >= TOOIE_MENU_SLOTS || active.invocation >= TOOIE_MENU_INVOCATIONS ||
        active.box >= TOOIE_MENU_BOXES || active.role >= TOOIE_MENU_ROLES) {
        return 0u;
    }
    occurrence = ((active.slot * TOOIE_MENU_INVOCATIONS + active.invocation) * TOOIE_MENU_BOXES + active.box) *
        TOOIE_MENU_ROLES + active.role;
    *cut = active.cut;
    return MENU_TEXT_FIRST_ID + occurrence * MENU_TEXT_BLOCK;
}

/* Sprite owner token for one 808014A8 call, or 0. The original sprite draw always runs.
 * Conditions: the authenticated current box, a valid occurrence with the same gfx, camera MAIN, and no
 * existing BK owner, draw or root. An already open sprite owner is a BK owner, so it is refused here too. */
static u32 menu_sprite_open(const TooieZoombox *box, void *gfx)
{
    TooieMenuContext active;
    u32 id;

    tooie_menu_active(&active);
    if (menu_scope.box == 0u || menu_scope.box != (u32)box) {
        return 0u;
    }
    if (active.valid == 0u || active.gfx != (u32)gfx) {
        return 0u;
    }
    if (!tooie_camera_main_admitted()) {
        return 0u;
    }
    if (tooie_bk_state.owner.kind != TOOIE_BK_OWNER_NONE || tooie_bk_state.draw_depth != 0u ||
        tooie_bk_state.root_depth != 0u) {
        return 0u;
    }
    id = tooie_menu_identity((u32)gfx, TOOIE_MENU_COMPONENT_SPRITE);
    if (id == 0u) {
        return 0u;
    }
    return tooie_bk_menu_model_begin(id, active.cut);
}

/* ---- gcnewoption ---------------------------------------------------------------------------------------- */

/* Option init. Continuity is registered before the original initialization, as the native entry hook did.
 * entry4 still reaches this function. */
RECOMP_FORCE_PATCH void gcnewoption_entrypoint_5(TooieOption *option, s32 param_1, s32 param_2, s32 strings_id,
                                                 s32 param_4)
{
    s32 i;

    tooie_menu_initialize((u32)option, menu_frame());

    option->state = 0;
    option->strings = _gldbstring_entrypoint_0(option->strings, strings_id);
    option->strings_id = strings_id;
    option->callback_244 = param_1;
    option->callback_248 = param_2;
    option->callback_arg = param_4;
    option->flags &= ~OPTION_FLAG(28);
    option->flags &= ~OPTION_FLAG(27);
    option->flags &= ~OPTION_FLAG(20);
    option->flags &= ~OPTION_FLAG(22);
    option->flags &= ~OPTION_FLAG(23);
    option->flags &= ~OPTION_FLAG(21);
    option->flags &= ~OPTION_FLAG(19);
    option->unk238 = 0;
    option->flags &= ~OPTION_FLAG(18);
    option->unk236 = 0xD;
    option->unk00C = _gldialog_entrypoint_0();
    option->flags &= ~OPTION_FLAG(17);
    gcnewoption_entrypoint_40((u8 *)option, 0x2C, 0x1C, 0x32, 1.0f, 1.0f);
    option->unk250 = 0;
    option->unk018 = 0.0f;
    for (i = 0; i < 30; i++) {
        option->unk0B0[i] = 0;
        option->text_index[i] = -1;
        option->color[i][0] = 0xFF;
        option->color[i][1] = 0xFF;
        option->color[i][2] = 0xFF;
        option->item_type[i] = 0xC;
        option->unk218[i] = 0;
    }
}

/* Option free. The option lifetime ends here, before the original cleanup, even when the conditional box
 * teardown is skipped. Box teardown 8080103C is also reached from option update state 11, so it does not
 * retire. entry6 still reaches this function. */
RECOMP_FORCE_PATCH void gcnewoption_entrypoint_7(TooieOption *option)
{
    menu_frame();
    tooie_menu_retire((u32)option);

    if (option->state != 0xD || option->extra != NULL) {
        func_8080103C_gcnewoption(option);
    }
    _gldbstring_entrypoint_2(option->strings_id);
}

/* Option draw. The invocation is entered and counted before the original state check, so a no-draw state
 * still uses it. The enclosing context is restored on every path.
 * Wrapped boxes draw items[remapped] under the physical index. */
RECOMP_FORCE_PATCH void gcnewoption_entrypoint_1(TooieOption *option, void *gfx)
{
    TooieMenuContext enclosing;
    u32 enclosing_box = menu_scope.box;
    u32 enclosing_gate = menu_scope.box_gate;
    s16 state;
    s32 physical;
    s32 remapped;
    f32 saved_y;
    s32 saved_font;
    void *extra;

    tooie_menu_enter((u32)option, (u32)gfx, menu_frame(), &enclosing);
    menu_scope.box = 0u;
    menu_scope.box_gate = 0u;

    state = option->state;
    if (state >= 2 && state < 0xC) {
        for (physical = 0; physical < option->count; physical++) {
            remapped = func_80800000_gcnewoption((u8 *)option, physical);
            option_box_draw(option->items[physical], gfx, (u32)physical, TOOIE_MENU_ROLE_PRIMARY);
            if (option->item_y[remapped] < option->spacing) {
                saved_y = option->item_y[remapped];
                saved_font = _gczoombox_entrypoint_29(option->items[remapped]);
                _gczoombox_entrypoint_28(option->items[remapped], option->wrap_font);
                _gczoombox_entrypoint_38(option->items[remapped],
                    (s32)(option->item_y[remapped] + option->spacing * option->count + option->base_y));
                option_box_draw(option->items[remapped], gfx, (u32)physical, TOOIE_MENU_ROLE_UPPER_WRAP);
                _gczoombox_entrypoint_38(option->items[remapped], (s32)(option->base_y + saved_y));
                _gczoombox_entrypoint_28(option->items[remapped], (s16)saved_font);
            }
            if (option->spacing * option->count < option->item_y[remapped]) {
                saved_y = option->item_y[remapped];
                saved_font = _gczoombox_entrypoint_29(option->items[remapped]);
                _gczoombox_entrypoint_28(option->items[remapped], option->wrap_font);
                _gczoombox_entrypoint_38(option->items[remapped],
                    (s32)(option->item_y[remapped] - option->spacing * option->count + option->base_y));
                option_box_draw(option->items[remapped], gfx, (u32)physical, TOOIE_MENU_ROLE_LOWER_WRAP);
                _gczoombox_entrypoint_38(option->items[remapped], (s32)(option->base_y + saved_y));
                _gczoombox_entrypoint_28(option->items[remapped], (s16)saved_font);
            }
        }
        extra = option->extra;
        if (extra != NULL) {
            option_box_draw(extra, gfx, 0u, TOOIE_MENU_ROLE_EXTRA);
        }
    }

    tooie_menu_leave(&enclosing);
    menu_scope.box = enclosing_box;
    menu_scope.box_gate = enclosing_gate;
}

/* ---- gczoombox ------------------------------------------------------------------------------------------- */

/* Box text. The existing guest text scope encloses this operation's enqueues (BK func_803162B4).
 * Unowned lines still run all original formatting and enqueue work. */
RECOMP_FORCE_PATCH void func_80800FE0_gczoombox(TooieZoombox *box)
{
    s32 color[3];
    f32 alpha_scale;
    s32 x;
    s32 line_height;
    f32 direction;
    f32 step;
    u32 text_base;
    u32 text_cut;

    text_base = menu_text_base(box, &text_cut);
    if (text_base == 0u) {
        /* @recomp A box outside an admitted option occurrence owns its dialog text block. */
        text_base = menu_dialog_text_base(box, &text_cut);
        if (text_base != 0u) {
            menu_dialog_cut[(text_base - MENU_DIALOG_TEXT_FIRST_ID) / MENU_TEXT_BLOCK] = text_cut;
        }
    }
    tooie_bk_text_scope(1u, text_base, text_cut);

    alpha_scale = box->alpha / 255.0f;
    color[0] = box->color[0] * alpha_scale;
    color[1] = box->color[1] * alpha_scale;
    color[2] = box->color[2] * alpha_scale;
    func_800B7A98();
    func_800B7B8C(color[0], color[1], color[2]);
    func_800B7ADC(box->unk1BC);
    if (box->flags & ZOOMBOX_FLAG(15)) {
        func_800B7B38(1);
    } else if (box->flags & ZOOMBOX_FLAG(19)) {
        func_800B7B38(2);
    }

    if (box->type == 0x44) {
        x = box->x + 4.0f * box->scale;
    } else if (box->flags & ZOOMBOX_FLAG(24)) {
        if (func_800A8184() == 4) {
            x = box->x - box->unk1F4 * (216.0f * box->scale);
        } else {
            x = (0x130 - box->x) + 8.0f * box->scale;
        }
    } else if (box->flags & ZOOMBOX_FLAG(15)) {
        x = box->x + (24.0f * box->scale + 8.0f);
    } else {
        x = box->x + (24.0f * box->scale + 4.0f);
    }

    if (box->flags & ZOOMBOX_LINE1) {
        if (box->flags & ZOOMBOX_FLAG(17)) {
            line_height = (box->flags & ZOOMBOX_FLAG(19)) ? 15 : 12;
            func_800B7B2C(box->y - line_height / 2);
        }
        func_80800E44_gczoombox(box, box->line_buffer[0], box->line_text[0]);
        func_800B798C(x, (s32)box->line_y[0], box->line_buffer[0]);
    }
    if (box->flags & ZOOMBOX_LINE2) {
        func_800B7B2C(-0x7FFF);
        func_80800E44_gczoombox(box, box->line_buffer[1], box->line_text[1]);
        func_800B798C(x, (s32)box->line_y[1], box->line_buffer[1]);
    }

    direction = (box->flags & ZOOMBOX_DIRECTION) ? 1.0f : -1.0f;
    if (box->flags & ZOOMBOX_FLAG(1)) {
        step = _glintrosyncDll_entrypoint_5();
    } else {
        step = func_800D8FF8();
    }
    box->phase += step * 10.0f * direction;
    if (4.0f <= box->phase) {
        box->phase = 3.999f;
        box->flags ^= ZOOMBOX_DIRECTION;
    } else if (box->phase < 0.0f) {
        box->flags ^= ZOOMBOX_DIRECTION;
        box->phase = 0.0f;
    }

    tooie_bk_text_scope(0u, 0u, 0u);
}

/* Box free (original entry 0): the original three releases and the heap free, with the box's dialog text block
 * released before its memory can be reused. */
extern void func_800D52B0(TooieZoombox *box);
extern void func_80800000_gczoombox(TooieZoombox *box);
extern void func_808000DC_gczoombox(TooieZoombox *box);
extern void heap_free(void *mem);
RECOMP_FORCE_PATCH void gczoombox_entrypoint_0(TooieZoombox *box)
{
    if (box != NULL) {
        func_800D52B0(box);
        func_80800000_gczoombox(box);
        func_808000DC_gczoombox(box);
        /* @recomp This box's dialog text identity ends with it. */
        menu_dialog_release(box);
        heap_free(box);
    }
}

/* Box model.
 * The gate exists only for the fxdialog entry3 call: this box is the current occurrence box, and this gfx is
 * the active option gfx. */
RECOMP_FORCE_PATCH void func_80801424_gczoombox(TooieZoombox *box, void *gfx)
{
    TooieMenuContext active;
    u32 enclosing_gate = menu_scope.box_gate;

    _fxdialog_entrypoint_0();
    _fxdialog_entrypoint_1(box->x, box->y);
    _fxdialog_entrypoint_2(box->scale);

    u32 enclosing_dialog = menu_dialog_model_id;
    u32 enclosing_dialog_cut = menu_dialog_model_cut;

    tooie_menu_active(&active);
    menu_scope.box_gate = menu_scope.box != 0u && menu_scope.box == (u32)box && active.gfx == (u32)gfx;
    /* @recomp A dialog box outside an option occurrence owns its frame on its text's lifetime. */
    menu_dialog_model_id = menu_scope.box_gate ? 0u : menu_dialog_part(box, 0u, &menu_dialog_model_cut);
    _fxdialog_entrypoint_3(gfx, (216.0f * box->scale) * box->unk1EC,
                           (box->flags & ZOOMBOX_FLAG(24)) ? 2 : 0, box->unk1BC);
    menu_dialog_model_id = enclosing_dialog;
    menu_dialog_model_cut = enclosing_dialog_cut;
    menu_scope.box_gate = enclosing_gate;
}

/* One box sprite. Type 0x44 has no sprite.
 * The menu sprite owner is open only around the fxdialog entry4 call. A refused owner leaves the original
 * sprite draw unchanged. */
RECOMP_FORCE_PATCH void func_808014A8_gczoombox(TooieZoombox *box, void *gfx, s32 offset_x, s32 offset_y,
                                                s32 asset, f32 alpha_scale)
{
    f32 scale;
    s32 alpha;
    u32 token;
    u32 enclosing_buffers;

    if (box->type != 0x44) {
        scale = box->scale;
        alpha = (s32)(((f32)(box->unk1BC * box->alpha) * alpha_scale) / 255.0f);

        u32 enclosing_dialog = menu_sprite_dialog;
        u32 dialog = 0u;

        token = menu_sprite_open(box, gfx);
        if (token == 0u && !(menu_scope.box != 0u && menu_scope.box == (u32)box)) {
            /* @recomp A dialog box outside an option occurrence owns its portrait on its text's lifetime. */
            u32 cut;
            u32 id = menu_dialog_part(box, menu_dialog_sprite_part, &cut);

            token = id != 0u ? tooie_bk_menu_model_begin(id, cut) : 0u;
            dialog = token != 0u;
        }
        menu_sprite_dialog = dialog;
        enclosing_buffers = menu_scope.sprite_buffers;
        menu_scope.sprite_buffers = (token != 0u) ? (u32)gfx : 0u;
        _fxdialog_entrypoint_4((s32)gfx, asset, box->sprite_frame, (f32)offset_x * scale, (f32)offset_y * scale,
                               alpha, (box->flags & ZOOMBOX_FLAG(24)) != 0u);
        menu_scope.sprite_buffers = enclosing_buffers;
        menu_sprite_dialog = enclosing_dialog;
        if (token != 0u) {
            tooie_bk_menu_model_end(token);
        }
    }
}

/* Box draw, in original order: text, model, mouth, sprite or both crossfade sprites, then the alpha update. */
RECOMP_FORCE_PATCH void gczoombox_entrypoint_2(TooieZoombox *box, void *gfx)
{
    s32 target;
    s32 limit;

    if (box != NULL && (box->flags & ZOOMBOX_FLAG(28)) != 0u && box->state != 0) {
        target = (box->flags & ZOOMBOX_FLAG(6)) ? 0xAA : 0x80;
        func_80800FE0_gczoombox(box);
        func_80801424_gczoombox(box, gfx);
        if (box->unk176 == 2 || (!func_800A819C() && !func_800DA298(0x650))) {
            func_8080156C_gczoombox(box, 0);
        } else {
            func_8080156C_gczoombox(box, (box->flags & ZOOMBOX_FLAG(23)) != 0u);
        }
        if ((box->flags & ZOOMBOX_FLAG(13)) == 0u) {
            func_808014A8_gczoombox(box, gfx, box->sprite_offset[0], box->sprite_offset[1], box->sprite_asset,
                                    1.0f);
        } else {
            /* Both crossfade sprites belong to this occurrence's one sprite component; a dialog box gives the
             * second its own portrait part, in the same drawing order. */
            func_808014A8_gczoombox(box, gfx, box->sprite_offset[0], box->sprite_offset[1], box->sprite_asset,
                                    1.0f - box->crossfade);
            menu_dialog_sprite_part = 2u;
            func_808014A8_gczoombox(box, gfx, box->fade_sprite_offset[0], box->fade_sprite_offset[1],
                                    box->fade_sprite_asset, box->crossfade);
            menu_dialog_sprite_part = 1u;
        }
        if ((box->flags & ZOOMBOX_FLAG(18)) == 0u && target < box->alpha) {
            box->alpha -= 0x10;
            box->alpha = (target < box->alpha) ? box->alpha : target;
        }
        if ((box->flags & ZOOMBOX_FLAG(18)) != 0u) {
            limit = (box->flags & ZOOMBOX_FLAG(5)) ? 0xAA : 0xFF;
            if (box->alpha < limit) {
                box->alpha += 0x10;
                box->alpha = (box->alpha < limit) ? box->alpha : limit;
            }
        }
        if (box->alpha == 0xFF && (box->flags & ZOOMBOX_FLAG(5)) != 0u) {
            box->alpha = 0xAA;
        }
    }
}

/* ---- fxdialog -------------------------------------------------------------------------------------------- */

/* Box model draw. The resource and arguments are resolved once. The token is taken only for a gated model
 * with an identity and a present resource. DF944 runs on every path, with the R3 query set to this call's
 * gate. The group delta marks the menu emitted, never the token alone.
 * extent is 80801424's 216 * scale * box +0x1EC. */
RECOMP_FORCE_PATCH void fxdialog_entrypoint_3(u32 gfx, f32 extent, s32 rotation, s32 font)
{
    TooieMenuContext active;
    f32 offset[2];
    f32 translation[3];
    s32 node;
    ImageStruct *resource;
    u32 gated;
    u32 enclosing_gated;
    u32 id = 0u;
    u32 token = 0u;
    u32 root_groups = 0u;
    u32 groups = 0u;

    node = func_801040D0(gfx);
    offset[1] = -24.0f;
    offset[0] = 0.0f;
    func_800EFA4C(translation, extent * 0.041666667f * B_808002A4_fxdialog - 2.0f, 0.0f, 0.0f);
    func_800DFFA0(node, 0x2A, translation);
    func_800DF41C(node);
    func_800DF410(font);
    resource = func_800D674C(0x9F1);

    gated = menu_scope.box_gate;
    if (gated != 0u) {
        id = tooie_menu_identity(gfx, TOOIE_MENU_COMPONENT_MODEL);
    }
    if (id != 0u && resource != NULL) {
        tooie_menu_active(&active);
        root_groups = tooie_bk_state.diagnostics.root_groups;
        groups = tooie_bk_state.diagnostics.groups;
        token = tooie_bk_menu_model_begin(id, active.cut);
    } else if (gated == 0u && menu_dialog_model_id != 0u && resource != NULL) {
        /* @recomp The dialog box's frame (80801424): its part ID; the UI ordinal scope stays out, as for an
         * option box's model. */
        token = tooie_bk_menu_model_begin(menu_dialog_model_id, menu_dialog_model_cut);
        gated = 1u;
    }

    enclosing_gated = menu_scope.model_gated;
    menu_scope.model_gated = gated;
    func_800DF944(gfx, &B_80800290_fxdialog.x, rotation * 90.0f, B_80800290_fxdialog.scale, offset, 0, resource);
    menu_scope.model_gated = enclosing_gated;

    if (token != 0u) {
        tooie_bk_menu_model_end(token);
        /* Only the option occurrence's own model (its menu identity, counters saved above) marks the option
         * emitted; an ordinary dialog frame does not own that menu slot. */
        if (id != 0u &&
            (tooie_bk_state.diagnostics.root_groups != root_groups || tooie_bk_state.diagnostics.groups != groups)) {
            tooie_menu_emitted();
        }
    }
}

/* Sprite placement: scale and mirror setters, alpha, signed offsets in quarter units, then the frame draw
 * (func_800E30E0). Ownership is decided by its caller 808014A8 and by the inner func_800E2E48. */
RECOMP_FORCE_PATCH void fxdialog_entrypoint_4(s32 gfx, s32 asset, s32 frame, f32 offset_x, f32 offset_y,
                                              s32 alpha, s32 mirrored)
{
    s32 position[2];
    f32 scale_x;
    f32 scale_y;

    scale_x = mirrored ? -B_808002A0_fxdialog : B_808002A0_fxdialog;
    scale_y = B_808002A0_fxdialog;
    func_800E2554(scale_x, scale_y);
    func_800E257C(alpha);
    position[0] = B_80800290_fxdialog.x_quarter + offset_x * 4.0f * scale_x;
    position[1] = B_80800290_fxdialog.y_quarter + offset_y * 4.0f * scale_y;
    func_800E30E0(gfx, func_800D674C(asset), frame, position);
}
