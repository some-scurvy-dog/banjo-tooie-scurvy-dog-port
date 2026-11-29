/* Core print-buffer text (A7 src/core2/1E8F430.c): the original enqueue func_800B798C, traversal func_800B7448,
 * glyph func_800B62CC and free func_800B5E04, calling the guest letter-quad owner (bk_text.inc) at their
 * source operations. func_800B5E3C (defrag) stays original: it keeps the vector's contents and indices.
 * Ownership expression adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/text_transform_tagging.c (_printbuffer_push_new, _printbuffer_draw_letter, printbuffer_draw); keep this
 * attribution and the upstream licence notice with this file. Enqueue, traversal, glyph and free behavior is the
 * original Tooie operation; the owner converts every normally emitted letter rectangle it decodes (BK converts all
 * letters), with the occurrence's IDs only for a record it authenticates as owned. */
#include "common.h"
#include <ultra64.h>
#include "text_patches.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

/* One print-buffer vector element. */
typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 gradientY;
    /* 0x06 */ u16 font : 4;
    /*      */ u16 fixedSpacing : 1;
    /*      */ u16 background : 1;
    /*      */ u16 jitter : 1;
    /*      */ u16 unk6_8 : 1;
    /*      */ u16 unk6_7 : 8;
    /* 0x08 */ f32 scale;
    /* 0x0C */ u8 *string;
    /* 0x10 */ u8 rgba[4];
} TextPrintEntry;

/* D_80128180, the printer state, through the last field these operations use. */
typedef struct {
    /* 0x00 */ void *entries;      /* the print-buffer vector */
    /* 0x04 */ s32 unk04;          /* func_800D3724 of the current font */
    /* 0x08 */ s32 gradientRows;
    /* 0x0C */ u8 defRgba[4];
    /* 0x10 */ u8 defUnk10;
    /* 0x11 */ u8 defFont;
    /* 0x12 */ u8 defFixedSpacing;
    /* 0x13 */ u8 defJitter;
    /* 0x14 */ s16 defGradientY;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ f32 defScale;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 jitter;
    /* 0x1F */ u8 centered;        /* the first glyph's half-advance adjustment is applied */
    /* 0x20 */ u8 font;
    /* 0x21 */ u8 fixedSpacing;
    /* 0x22 */ s16 gradientY;
    /* 0x24 */ u8 unk24;           /* D_801281A4 */
    /* 0x25 */ u8 unk25;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
} TextPrintState;

/* BK texture-block names: w/h describe the source, x/y the drawn extent. */
typedef struct {
    u8 w;
    u8 h;
    u8 x;
    u8 y;
} TextGlyph;

_Static_assert(sizeof(TextPrintEntry) == 0x14, "print entry is 20 bytes");
_Static_assert(__builtin_offsetof(TextPrintEntry, gradientY) == 0x04 &&
    __builtin_offsetof(TextPrintEntry, scale) == 0x08 &&
    __builtin_offsetof(TextPrintEntry, string) == 0x0C &&
    __builtin_offsetof(TextPrintEntry, rgba) == 0x10, "print entry layout");
_Static_assert(__builtin_offsetof(TextPrintState, unk04) == 0x04 &&
    __builtin_offsetof(TextPrintState, gradientRows) == 0x08 &&
    __builtin_offsetof(TextPrintState, defRgba) == 0x0C &&
    __builtin_offsetof(TextPrintState, defUnk10) == 0x10 &&
    __builtin_offsetof(TextPrintState, defFont) == 0x11 &&
    __builtin_offsetof(TextPrintState, defFixedSpacing) == 0x12 &&
    __builtin_offsetof(TextPrintState, defJitter) == 0x13 &&
    __builtin_offsetof(TextPrintState, defGradientY) == 0x14 &&
    __builtin_offsetof(TextPrintState, defScale) == 0x18 &&
    __builtin_offsetof(TextPrintState, unk1C) == 0x1C &&
    __builtin_offsetof(TextPrintState, unk1D) == 0x1D &&
    __builtin_offsetof(TextPrintState, jitter) == 0x1E &&
    __builtin_offsetof(TextPrintState, centered) == 0x1F &&
    __builtin_offsetof(TextPrintState, font) == 0x20 &&
    __builtin_offsetof(TextPrintState, fixedSpacing) == 0x21 &&
    __builtin_offsetof(TextPrintState, gradientY) == 0x22 &&
    __builtin_offsetof(TextPrintState, unk24) == 0x24 &&
    __builtin_offsetof(TextPrintState, unk28) == 0x28 &&
    __builtin_offsetof(TextPrintState, unk2A) == 0x2A, "D_80128180 layout");
_Static_assert(sizeof(TextGlyph) == 4, "glyph texture block");

/* func_800B5C10's texture formats, named by the tile each loads. */
#define TEXT_FORMAT_RGBA32 0x800
#define TEXT_FORMAT_IA16 0x200
#define TEXT_FORMAT_IA8 0x100
#define TEXT_FORMAT_I8 0x40
#define TEXT_FORMAT_I4 0x20
#define TEXT_FORMAT_CI8 4

#define TEXT_NO_GRADIENT (-0x7FFF)     /* gradientY without the gradient texture */
#define TEXT_GRADIENT_TMEM 0x100
#define TEXT_GRADIENT_TILE 1
/* This game's texture rectangle words: G_TEXRECT 0xE4 with half words 0xE1 and 0xF1. */
#define TEXT_RDPHALF_1 0xE1
#define TEXT_RDPHALF_2 0xF1

_Static_assert(G_TEXRECT == 0xE4, "texture rectangle opcode");
_Static_assert(G_IM_SIZ_32b_LINE_BYTES == 2 && G_IM_SIZ_16b_LINE_BYTES == 2 && G_IM_SIZ_8b_LINE_BYTES == 1,
               "tile line units");

extern TextPrintState D_80128180;
extern u8 D_801281A4[];
extern s8 D_801281B0[];        /* gradient texture rows (func_800B5C7C) */
extern u8 D_8011A620[];

extern void *vector_new(s32, s32);
extern void *vector_push_back(void **vector);
extern void vector_free(void *vector);
extern s32 vector_size(void *vector);
extern void *vector_begin(void *vector);
extern void *vector_end(void *vector);
extern void vector_clear(void *vector);

extern s32 func_800B5FE4(u8 letter, f32 *x, f32 *y, f32 scale);
extern void func_800B60C0(Gfx **gfx, f32 *x, f32 *y, f32 scale);
extern TextGlyph *func_800B5C10(s32 font, s32 glyphIndex, s32 *format, s32 *image);
extern void func_800B71F4(Gfx **gfx, TextPrintEntry *entry);
extern void func_800B7174(TextPrintEntry *entry);
extern void func_800B7A98(void);
extern s32 func_800D35BC(s32 font);
extern s32 func_800D3724(s32 font);
extern f32 func_800DC178(f32, f32);
extern s32 func_800E7188(u8 *string);
extern void func_800E7694(void);
extern void func_800E76A4(Gfx **gfx, s32);
extern void func_800E7778(Gfx **gfx, s32);
extern void func_800E7828(Gfx **gfx, u8 *color);
extern void func_800E7988(Gfx **gfx, s32);
extern void func_800E79E8(Gfx **gfx);
extern void func_800E7A4C(Gfx **gfx);

/* One glyph texture load: the gDPLoadTextureTile command sequence with this printer's tile line and load extent. */
static Gfx *text_load_glyph(Gfx *cursor, s32 fmt, s32 loadSize, s32 renderSize, s32 imageWidth, u32 image,
                            s32 line, s32 loadLrs, const TextGlyph *glyph)
{
    gDPSetTextureImage(cursor++, fmt, loadSize, imageWidth, image);
    gDPSetTile(cursor++, fmt, loadSize, line, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD,
               G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);
    gDPLoadSync(cursor++);
    gDPLoadTile(cursor++, G_TX_LOADTILE, 0, 0, loadLrs, (glyph->y - 1) << 2);
    gDPPipeSync(cursor++);
    gDPSetTile(cursor++, fmt, renderSize, line, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD,
               G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);
    gDPSetTileSize(cursor++, G_TX_RENDERTILE, 0, 0, (glyph->x - 1) << 2, (glyph->y - 1) << 2);
    return cursor;
}

/* MAX((s16)corner, 0): the corner is truncated to s16 before its clamp. */
static u32 text_rect_corner(s32 corner)
{
    s16 truncated = (s16)corner;

    if (truncated > 0) {
        return (u32)truncated;
    }
    return 0;
}

/* The s/t clip of a negative corner: ((s16)corner * (s16)step) >> 7, kept on the side of zero that the step's
 * sign allows. */
static s32 text_clip_delta(s32 corner, s32 step)
{
    s32 delta = ((s16)corner * (s16)step) >> 7;

    if ((s16)step < 0) {
        return delta > 0 ? delta : 0;
    }
    return delta < 0 ? delta : 0;
}

/* gSPScisTextureRectangle at tile 0 with s = t = 0 and dsdx = dtdy = step, packed with this game's half words.
 * The x clip test reads the s16-truncated corner; the y clip test reads the s32 corner. */
static void text_scissored_rectangle(Gfx *rectangle, s32 xl, s32 yl, s32 xh, s32 yh, s32 step)
{
    s32 clipS = 0;
    s32 clipT = 0;

    rectangle[0].words.w0 = _SHIFTL(G_TEXRECT, 24, 8) | _SHIFTL(text_rect_corner(xh), 12, 12) |
                            _SHIFTL(text_rect_corner(yh), 0, 12);
    rectangle[0].words.w1 = _SHIFTL(0, 24, 3) | _SHIFTL(text_rect_corner(xl), 12, 12) |
                            _SHIFTL(text_rect_corner(yl), 0, 12);
    if ((s16)xl < 0) {
        clipS = text_clip_delta(xl, step);
    }
    if (yl < 0) {
        clipT = text_clip_delta(yl, step);
    }
    rectangle[1].words.w0 = _SHIFTL(TEXT_RDPHALF_1, 24, 8);
    rectangle[1].words.w1 = _SHIFTL(0 - clipS, 16, 16) | _SHIFTL(0 - clipT, 0, 16);
    rectangle[2].words.w0 = _SHIFTL(TEXT_RDPHALF_2, 24, 8);
    rectangle[2].words.w1 = _SHIFTL(step, 16, 16) | _SHIFTL(step, 0, 16);
}

/* Original vector free. The owner forgets this vector's records first. */
RECOMP_FORCE_PATCH void func_800B5E04(void)
{
    tooie_bk_text_freed();
    if (D_80128180.entries != NULL) {
        vector_free(D_80128180.entries);
        D_80128180.entries = NULL;
    }
}

/* Original glyph draw. The decoder also consumes formatting and control letters, which draw nothing. */
RECOMP_FORCE_PATCH void func_800B62CC(Gfx **gfx, u8 letter, f32 *x, f32 *y, f32 scale)
{
    TextGlyph *glyph;
    s32 glyphIndex;
    s32 format;
    s32 image;
    u32 textureImage;
    f32 drawX;
    f32 drawY;
    f32 baselineY;
    f32 advance;
    s32 step;
    Gfx *cursor;
    Gfx *rectangle;

    glyphIndex = func_800B5FE4(letter, x, y, scale);
    if (D_80128180.unk28 != 0 && D_80128180.unk2A != 0) {
        /* @recomp The inline icon draws under the game's own state: an open letter bracket closes first. */
        tooie_bk_text_suspend();
        func_800B60C0(gfx, x, y, scale);
        D_80128180.unk04 = func_800D3724(D_80128180.font);
        return;
    }
    if (glyphIndex < 0) {
        return;
    }

    func_800E7828(gfx, D_801281A4);
    cursor = *gfx;
    glyph = func_800B5C10(D_80128180.font, glyphIndex, &format, &image);
    /* Fixed spacing advances by the font table; otherwise by this glyph's drawn width. */
    if (D_80128180.fixedSpacing != 0) {
        advance = func_800D35BC(D_80128180.font);
    } else {
        advance = glyph->x;
    }
    if (D_80128180.centered == 0) {
        *x -= advance * 0.5f * scale;
        D_80128180.centered = 1;
    }
    drawX = *x;
    drawY = *y;
    if (D_80128180.jitter != 0) {
        drawX += func_800DC178(-1.0f, 1.0f) * scale;
        drawY += func_800DC178(-1.0f, 1.0f) * scale;
    }
    /* The gradient reads the jittered Y before the glyph is centered on it. */
    baselineY = drawY;
    drawX += (advance - glyph->x) * 0.5f * scale;
    drawY -= glyph->h * 0.5f * scale;

    textureImage = (u32)image + 0x80000000u;
    if (format == TEXT_FORMAT_RGBA32) {
        cursor = text_load_glyph(cursor, G_IM_FMT_RGBA, G_IM_SIZ_32b, G_IM_SIZ_32b, glyph->w, textureImage,
                                 (glyph->x * G_IM_SIZ_32b_LINE_BYTES + 7) >> 3, (glyph->x - 1) << 2, glyph);
    } else if (format == TEXT_FORMAT_IA16) {
        cursor = text_load_glyph(cursor, G_IM_FMT_IA, G_IM_SIZ_16b, G_IM_SIZ_16b, glyph->w, textureImage,
                                 (glyph->x * G_IM_SIZ_16b_LINE_BYTES + 7) >> 3, (glyph->x - 1) << 2, glyph);
    } else if (format == TEXT_FORMAT_IA8) {
        cursor = text_load_glyph(cursor, G_IM_FMT_IA, G_IM_SIZ_8b, G_IM_SIZ_8b, glyph->w, textureImage,
                                 (glyph->x * G_IM_SIZ_8b_LINE_BYTES + 7) >> 3, (glyph->x - 1) << 2, glyph);
    } else if (format == TEXT_FORMAT_I8) {
        cursor = text_load_glyph(cursor, G_IM_FMT_I, G_IM_SIZ_8b, G_IM_SIZ_8b, glyph->w, textureImage,
                                 (glyph->x * G_IM_SIZ_8b_LINE_BYTES + 7) >> 3, (glyph->x - 1) << 2, glyph);
    } else if (format == TEXT_FORMAT_I4) {
        /* Loaded as 8-bit texels of half the source and drawn width, rendered as 4-bit. */
        cursor = text_load_glyph(cursor, G_IM_FMT_I, G_IM_SIZ_8b, G_IM_SIZ_4b, glyph->w >> 1, textureImage,
                                 ((glyph->x >> 1) + 7) >> 3, (glyph->x - 1) << 1, glyph);
    } else if (format == TEXT_FORMAT_CI8) {
        cursor = text_load_glyph(cursor, G_IM_FMT_CI, G_IM_SIZ_8b, G_IM_SIZ_8b, glyph->w, textureImage,
                                 (glyph->x * G_IM_SIZ_8b_LINE_BYTES + 7) >> 3, (glyph->x - 1) << 2, glyph);
    }

    /* A clipped strip of the gradient texture at TMEM 0x100: the source start is clamped to the strip, and the
     * destination offset shifts the gradient tile. */
    if (D_80128180.gradientY != TEXT_NO_GRADIENT) {
        s32 destinationOffset;
        s32 sourceStart;

        destinationOffset = (D_80128180.gradientY - baselineY) - D_80128180.gradientRows;
        sourceStart = -destinationOffset;
        if (sourceStart < 0) {
            sourceStart = 0;
        }
        if (D_80128180.gradientRows < sourceStart) {
            sourceStart = D_80128180.gradientRows;
        }
        if (destinationOffset < 0) {
            destinationOffset = 0;
        }
        gDPSetTextureImage(cursor++, G_IM_FMT_I, G_IM_SIZ_8b, 32, OS_K0_TO_PHYSICAL(D_801281B0));
        gDPSetTile(cursor++, G_IM_FMT_I, G_IM_SIZ_8b, (glyph->x + 8) >> 3, TEXT_GRADIENT_TMEM, G_TX_LOADTILE, 0,
                   G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);
        gDPLoadSync(cursor++);
        gDPLoadTile(cursor++, G_TX_LOADTILE, 0, sourceStart << 2, glyph->x << 2, D_80128180.gradientRows << 2);
        gDPPipeSync(cursor++);
        gDPSetTile(cursor++, G_IM_FMT_I, G_IM_SIZ_8b, (glyph->x + 8) >> 3, TEXT_GRADIENT_TMEM, TEXT_GRADIENT_TILE, 0,
                   G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);
        gDPSetTileSize(cursor++, TEXT_GRADIENT_TILE, 0, (sourceStart + destinationOffset) << 2, glyph->x << 2,
                       (D_80128180.gradientRows + destinationOffset) << 2);
    }

    rectangle = cursor;
    step = (s32)(1024.0f / scale);
    text_scissored_rectangle(rectangle, (s32)(drawX * 4.0f), (s32)(drawY * 4.0f),
                             (s32)((drawX + glyph->x * scale) * 4.0f), (s32)((drawY + glyph->y * scale) * 4.0f), step);
    cursor += 3;

    *x += advance * scale;
    *gfx = cursor;
    func_800E7694();
    tooie_bk_text_draw_glyph((u32)gfx, (u32)rectangle);
}

/* Original traversal of the print-buffer vector. */
RECOMP_FORCE_PATCH void func_800B7448(Gfx **gfx)
{
    s32 i;
    f32 x;
    f32 y;
    f32 width;
    s32 fontWidth;
    TextPrintEntry *end;
    TextPrintEntry *begin;
    TextPrintEntry *entry;

    tooie_bk_text_enter((u32)gfx);
    if (D_80128180.entries != NULL && vector_size(D_80128180.entries) > 0) {
        func_800E79E8(gfx);
        func_800E7988(gfx, 0);
        begin = vector_begin(D_80128180.entries);
        end = vector_end(D_80128180.entries);
        for (entry = begin; entry < end; entry++) {
            tooie_bk_text_record((u32)entry);
            D_80128180.unk04 = func_800D3724(entry->font);
            if (D_80128180.unk04 == 0) {
                continue;
            }
            x = (f32)entry->x;
            y = (f32)entry->y;
            if (entry->background) {
                fontWidth = func_800D35BC(entry->font);
                width = (f32)((func_800E7188(entry->string) - 1) * fontWidth);
                func_800E7828(gfx, D_8011A620);
                func_800E7778(gfx, 0);
                func_800E76A4(gfx, 2);
                gDPScisFillRectangle((*gfx)++, x - fontWidth / 2 - 1.0f, y - fontWidth / 2 - 1.0f,
                                     x + width + fontWidth / 2, fontWidth / 2 + y + 1.0f);
                func_800E7694();
            }
            func_800B71F4(gfx, entry);
            func_800B7174(entry);
            /* Letters continue past the terminator while unk1D or unk1C is set; a glyph that leaves a zero
             * func_800D3724 result ends this record. */
            for (i = 0; entry->string[i] != 0 || D_80128180.unk1D != 0 || D_80128180.unk1C != 0; i++) {
                func_800B62CC(gfx, entry->string[i], &x, &y, entry->scale);
                if (D_80128180.unk04 == 0) {
                    break;
                }
            }
        }
        tooie_bk_text_close(0);
        func_800E7A4C(gfx);
        vector_clear(D_80128180.entries);
    }
    tooie_bk_text_close(1);
    func_800B7A98();
}

/* Original enqueue: a record with this position and string and the current defaults. */
RECOMP_FORCE_PATCH void func_800B798C(s32 x, s32 y, u8 *string)
{
    TextPrintEntry *entry;

    if (string != NULL) {
        if (D_80128180.entries == NULL) {
            D_80128180.entries = vector_new(sizeof(TextPrintEntry), 8);
        }
        entry = vector_push_back(&D_80128180.entries);
        entry->x = (s16)x;
        entry->y = (s16)y;
        entry->string = string;
        entry->font = D_80128180.defFont;
        entry->fixedSpacing = D_80128180.defFixedSpacing;
        entry->background = D_80128180.defUnk10;
        entry->jitter = D_80128180.defJitter;
        entry->gradientY = D_80128180.defGradientY;
        entry->scale = D_80128180.defScale;
        entry->rgba[0] = D_80128180.defRgba[0];
        entry->rgba[1] = D_80128180.defRgba[1];
        entry->rgba[2] = D_80128180.defRgba[2];
        tooie_bk_text_pushed((u32)entry);
        entry->rgba[3] = D_80128180.defRgba[3];
    }
}
