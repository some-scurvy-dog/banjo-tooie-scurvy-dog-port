/* Letter quads (patches/silo/bk_text.inc): the production owner bodies compiled for the host over a fake RDRAM
 * window. The original B7448/B62CC/B81CC emission is played by this test as words (a texture load and the texture
 * rectangle at the published cursor); the owner's admission, identity, bracket, coverage and charge are the real code.
 * Discriminators: a letter with no owner still converts (print and kern), owned letters take their page's IDs,
 * brackets balance around a non-letter draw, coverage equals the rectangle's, the derived cap admits every letter of
 * a construction whose original letters fit the original MAIN allowance, and refusals leave the rectangle. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;

#include "camera_identity.h"

/* Guest window 0x80000000..0x80400000. */
#define RAM_BASE 0x80000000u
#define RAM_BYTES 0x400000u
static unsigned char ram[RAM_BYTES];
static unsigned char* guest_at(u32 address, u32 width) {
    if (address < RAM_BASE || address - RAM_BASE > RAM_BYTES - width || (address & (width - 1u))) {
        fprintf(stderr, "bk_text_test: guest access %08X/%u outside the window\n", (unsigned)address, (unsigned)width);
        exit(2);
    }
    return ram + (address - RAM_BASE);
}
#define BKT_U32(address) (*(volatile u32*)guest_at((address), 4u))
#define BKT_U8(address) (*(volatile u8*)guest_at((address), 1u))
#define BKT_S16(address) (*(volatile s16*)guest_at((address), 2u))
#define BKT_WORDS(address) ((volatile u32*)guest_at((address), 4u))
#define IDENTITY 0x80310000u
#define BKT_IDENTITY IDENTITY
#define BKT_SECTION
#define SI static inline
#define BK_HELPER
#define TOOIE_BK_OWNER_NONE 0u
static struct {
    struct { u32 frames; } diagnostics;
    struct { u32 kind; } owner;
    u32 draw_depth, root_depth;
} bk;
#define BK bk
struct TooieCameraState tooie_camera_state;
static int admitted = 1;
int tooie_camera_main_admitted(void) { return admitted; }

#include "../patches/silo/bk_text.inc"

static int failures;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

#define VECTOR 0x80200000u
#define RECORDS 0x80200100u
#define STRING 0x80200400u
#define LIST 0x80240000u
#define LIST_BYTES 0x100000u
#define ALT 0x80380000u
#define ALT_CURSOR 0x80381000u

static u32 word(u32 address) { return BKT_U32(address); }
static u32 cursor(void) { return word(BKT_BUFFERS); }

static void setup(void) {
    memset(ram, 0, sizeof ram);
    memset((void*)&tooie_bk_text, 0, sizeof tooie_bk_text);
    tooie_bk_text.magic = TOOIE_BK_TEXT_MAGIC;
    tooie_bk_text.layout = TOOIE_BK_TEXT_LAYOUT;
    memset(&bk, 0, sizeof bk);
    memset(&tooie_camera_state, 0, sizeof tooie_camera_state);
    bk.diagnostics.frames = 10u;
    admitted = 1;
    tooie_camera_state.control.main_base = LIST;
    tooie_camera_state.control.main_end = LIST + LIST_BYTES;
    BKT_U32(BKT_BUFFERS) = LIST + 0x40u;
    BKT_S16(BKT_FB_WIDTH) = 320;
    BKT_S16(BKT_FB_HEIGHT) = 240;
    /* D_80128180's vector: stride 0x14, two records. */
    BKT_U32(BKT_VECTOR) = VECTOR;
    BKT_U32(VECTOR) = BKT_STRIDE;
    BKT_U32(VECTOR + 4u) = RECORDS;
    BKT_U32(VECTOR + 8u) = RECORDS + 2u * BKT_STRIDE;
    BKT_U32(RECORDS) = 0x001C0004u;
    BKT_U32(RECORDS + 0xCu) = STRING;
    BKT_U32(RECORDS + BKT_STRIDE) = 0x001C0014u;
    BKT_U32(RECORDS + BKT_STRIDE + 0xCu) = STRING;
    memcpy(guest_at(STRING, 4u), "AB\0\0", 4u);
}

/* One original I8 glyph load (seven commands) then its one-cycle rectangle (three commands) at the buffers' cursor,
 * as B62CC and B81CC emit them. Returns the rectangle's address. */
static u32 emit_glyph(u32 buffers, u32 ulx, u32 uly, u32 lrx, u32 lry, s32 s, s32 t, s32 dsdx, s32 dtdy) {
    u32 c = word(buffers), k;
    static const u32 load[14] = {0xFD880007u, 0x80300000u, 0xF5880200u, 0x07080200u, 0xE6000000u, 0u,
        0xF4000000u, 0x0701C01Cu, 0xE7000000u, 0u, 0xF5880200u, 0x00080200u, 0xF2000000u, 0x0001C01Cu};
    for (k = 0; k < 14u; ++k) BKT_U32(c + 4u * k) = load[k];
    c += 56u;
    BKT_U32(c) = 0xE4000000u | (lrx << 12) | lry;
    BKT_U32(c + 4u) = (ulx << 12) | uly;
    BKT_U32(c + 8u) = 0xE1000000u;
    BKT_U32(c + 12u) = ((u32)(u16)s << 16) | (u16)t;
    BKT_U32(c + 16u) = 0xF1000000u;
    BKT_U32(c + 20u) = ((u32)(u16)dsdx << 16) | (u16)dtdy;
    BKT_U32(buffers) = c + 24u;
    return c;
}

static void expect_open(u32 a, u32 id, u32 projection) {
    CHECK(word(a) == 0xDE010000u && word(a + 4u) == a + 88u);
    CHECK(word(a + 8u) == 0x028001E0u && word(a + 12u) == 0x01FF0000u);           /* viewport 2w,2h */
    CHECK(word(a + 24u) == 0x3ACCCCCDu && word(a + 44u) == 0x3B088889u);         /* 1/640, 1/480 */
    CHECK(word(a + 88u) == 0x64000015u && word(a + 96u) == 0xDC080008u && word(a + 100u) == a + 8u);
    CHECK(word(a + 104u) == 0x6400001Du && word(a + 112u) == 0x6400000Cu);
    CHECK(word(a + 116u) == id && word(a + 120u) == projection);
    CHECK(word(a + 128u) == 0x64000030u && word(a + 132u) == 7u && word(a + 140u) == a + 24u);
    CHECK(word(a + 144u) == 0x64000029u && word(a + 152u) == 0xD9F0F9FEu && word(a + 156u) == 0x00200004u);
    CHECK(word(a + 160u) == 0xD7000002u && word(a + 164u) == 0x80008000u);      /* texture scale 0x8000, on */
}
static void expect_close(u32 a) {
    static const u32 close[8] = {0x6400002Au, 0u, 0x6400000Du, 0x101u, 0x6400001Eu, 0u, 0x64000016u, 0u};
    u32 k;
    for (k = 0; k < 8u; ++k) CHECK(word(a + 4u * k) == close[k]);
}
/* The quad at `a` for an 8x8 glyph at quarter-pixel (16, 24) on 320x240, 1:1, with group `id` (0: none). */
static void expect_quad(u32 a, u32 id, u32 flags, s32 x0, s32 x1, s32 y0, s32 y1, s32 s1, s32 t1) {
    u32 k;
    CHECK(word(a) == 0xDE010000u && word(a + 4u) == a + 72u);
    for (k = 0; k < 4u; ++k) {
        const s32 x = (k & 1u) ? x1 : x0, y = (k >> 1) ? y1 : y0;
        const s32 s = (k & 1u) ? s1 : 0, t = (k >> 1) ? t1 : 0;
        CHECK(word(a + 8u + 16u * k) == (((u32)(u16)x << 16) | (u16)y));
        CHECK(word(a + 16u + 16u * k) == (((u32)(u16)s << 16) | (u16)t));
        CHECK(word(a + 20u + 16u * k) == 0xFFFFFFFFu);
    }
    CHECK(word(a + 72u) == 0xDA380002u && word(a + 76u) == IDENTITY);
    if (id) {
        CHECK(word(a + 80u) == 0x6400000Cu && word(a + 84u) == id && word(a + 88u) == flags);
        CHECK(word(a + 128u) == 0x6400000Du && word(a + 132u) == 1u);
    } else {
        for (k = 0; k < 4u; ++k) CHECK(word(a + 80u + 4u * k) == 0u);              /* no group: G_NOOPs */
        CHECK(word(a + 128u) == 0u && word(a + 132u) == 0u);
    }
    CHECK(word(a + 96u) == 0xE3000C00u && word(a + 100u) == 0x00080000u);        /* G_TP_PERSP */
    CHECK(word(a + 104u) == 0x01004008u && word(a + 108u) == a + 8u);
    CHECK(word(a + 112u) == 0x07000206u && word(a + 116u) == 0x00000604u);
    CHECK(word(a + 120u) == 0xE3000C00u && word(a + 124u) == 0u);                /* G_TP_NONE */
    CHECK(word(a + 136u) == 0xD8380002u && word(a + 140u) == 64u);
}
static void expect_retired(u32 rectangle) {
    u32 k;
    for (k = 0; k < 6u; ++k) CHECK(word(rectangle + 4u * k) == 0u);
}
static void expect_rectangle_kept(u32 rectangle) {
    CHECK((word(rectangle) >> 24) == 0xE4u && word(rectangle + 8u) == 0xE1000000u && word(rectangle + 16u) == 0xF1000000u);
}

/* An unowned print record: BK converts every letter; no ID is invented. */
static void unowned_print(void) {
    u32 rect, c0;
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    CHECK(tooie_bk_text_record(RECORDS) == 1u);
    c0 = cursor();
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_retired(rect);
    expect_open(rect + 24u, BKT_AUTO_ID, BKT_PROJECTION_ADJUST);
    /* Quarter pixels around the centre: x 16 - 640, 48 - 640; y 480 - 24, 480 - 56; 8 texels at 64 units. */
    expect_quad(rect + 24u + 168u, 0u, 0u, 16 - 640, 48 - 640, 480 - 24, 480 - 56, 8 * 64, 8 * 64);
    CHECK(cursor() == rect + 24u + 168u + 144u);
    /* The second letter joins the open bracket. */
    rect = emit_glyph(BKT_BUFFERS, 48u, 24u, 80u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_quad(rect + 24u, 0u, 0u, 48 - 640, 80 - 640, 480 - 24, 480 - 56, 8 * 64, 8 * 64);
    tooie_bk_text_close(0u);
    expect_close(rect + 24u + 144u);
    CHECK(cursor() == rect + 24u + 144u + 32u);
    CHECK(tooie_bk_text.spent == 168u + 144u + 32u + 144u);
    CHECK(c0 + 2u * 80u + 168u + 2u * 144u + 32u == cursor());
    tooie_bk_text_close(1u);
    CHECK(!tooie_bk_text.draw_open && !tooie_bk_text.draw_record && !tooie_bk_text.buffers);
}

/* An owned option line: its page's IDs, SkipAll on the cut, SimpleVerts after; the bracket's projection group is the
 * owned projection ID. Past 128 letters the page has no ID: the letter still converts without one. */
static void owned_print(void) {
    u32 rect, k;
    setup();
    CHECK(tooie_bk_text_scope(1u, 0x30200000u, 1u) == 1u);
    CHECK(tooie_bk_text_pushed(RECORDS) == 1u);
    tooie_bk_text_scope(0u, 0u, 0u);
    tooie_bk_text_enter(BKT_BUFFERS);
    CHECK(tooie_bk_text_record(RECORDS) == 2u);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_open(rect + 24u, BKT_PROJECTION_ID, BKT_PROJECTION_ADJUST);
    expect_quad(rect + 24u + 168u, 0x30200000u, BKT_SKIP_ALL, 16 - 640, 48 - 640, 480 - 24, 480 - 56, 512, 512);
    for (k = 1u; k < BKT_GLYPHS + 2u; ++k) {
        rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
        CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
        if (k == 1u) expect_quad(rect + 24u, 0x30200001u, BKT_SKIP_ALL, 16 - 640, 48 - 640, 456, 424, 512, 512);
        if (k >= BKT_GLYPHS) expect_quad(rect + 24u, 0u, 0u, 16 - 640, 48 - 640, 456, 424, 512, 512);
    }
    /* The other record of the vector has no owner: its letters convert in a new bracket without IDs. */
    CHECK(tooie_bk_text_record(RECORDS + BKT_STRIDE) == 1u);
    expect_close(rect + 24u + 144u);
    rect = emit_glyph(BKT_BUFFERS, 16u, 104u, 48u, 136u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_open(rect + 24u, BKT_AUTO_ID, BKT_PROJECTION_ADJUST);
    expect_quad(rect + 24u + 168u, 0u, 0u, 16 - 640, 48 - 640, 480 - 104, 480 - 136, 512, 512);
    tooie_bk_text_close(0u);
    expect_close(cursor() - 32u);
    tooie_bk_text_close(1u);

    /* The next construction keeps the owner's SimpleVerts when its scope continues without a cut. */
    setup();
    tooie_bk_text_scope(1u, 0x30200000u, 0u);
    tooie_bk_text_pushed(RECORDS);
    tooie_bk_text_enter(BKT_BUFFERS);
    CHECK(tooie_bk_text_record(RECORDS) == 2u);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_quad(rect + 24u + 168u, 0x30200000u, BKT_SIMPLE_VERTS, 16 - 640, 48 - 640, 456, 424, 512, 512);
    tooie_bk_text_close(1u);
}

/* The inline B60C0 icon between two letters: the bracket closes before it and the next letter reopens it, so the
 * icon runs under the game's own state and the brackets stay balanced. */
static void icon_suspension(void) {
    u32 rect, icon;
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    tooie_bk_text_record(RECORDS);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    tooie_bk_text_suspend();
    icon = cursor();
    expect_close(icon - 32u);
    CHECK(!tooie_bk_text.draw_open && tooie_bk_text.draw_record);
    BKT_U32(icon) = 0xDE000000u;                          /* the icon's own draw */
    BKT_U32(icon + 4u) = 0x80301000u;
    BKT_U32(BKT_BUFFERS) = icon + 8u;
    tooie_bk_text_suspend();                               /* nothing open: no words */
    CHECK(cursor() == icon + 8u);
    rect = emit_glyph(BKT_BUFFERS, 48u, 24u, 80u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u);
    expect_open(rect + 24u, BKT_AUTO_ID, BKT_PROJECTION_ADJUST);
    tooie_bk_text_close(0u);
    expect_close(cursor() - 32u);
    CHECK(tooie_bk_text.spent == 2u * (168u + 144u + 32u));
    tooie_bk_text_close(1u);
    /* A record whose letters drew nothing (control letters only) emits no bracket. */
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    tooie_bk_text_record(RECORDS);
    rect = cursor();
    tooie_bk_text_close(0u);
    CHECK(cursor() == rect && tooie_bk_text.spent == 0u);
    tooie_bk_text_close(1u);
}

/* Coverage: the quad spans exactly the one-cycle rectangle's [ulx, lrx) x [uly, lry) and the texel span it maps there.
 * At scale 1 that is BK's quad after its +1 pixel/+1 texel edits ((w-1)+1 pixels over w texels, no half-pixel
 * offset); at other scales and for clipped corners the rectangle's own words decide. */
static void coverage(void) {
    struct TooieBkTextQuad q;
    u32 rect;
    s32 w = 8, scale_num = 2, bk_x1;
    setup();
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(bkt_decode(rect, 320u, 240u, &q) == 1u);
    bk_x1 = (16 / 4 + (w - 1) * 1) * 4 + 4;                 /* BK: x + (w-1)*scale, plus one pixel */
    CHECK(q.screen_x[1] + 640 == bk_x1 && q.tex_s[1] == (w - 1) * 64 + 64);
    /* Scale 2: dsdx 512 (0.5 texel per pixel) over 16 pixels is the same 8 texels. */
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 16u + 4u * 8u * (u32)scale_num, 24u + 64u, 0, 0, 512, 512);
    CHECK(bkt_decode(rect, 320u, 240u, &q) == 1u);
    CHECK(q.screen_x[1] - q.screen_x[0] == 64 && q.tex_s[1] - q.tex_s[0] == 8 * 64 && q.tex_t[1] == 8 * 64);
    /* Left-clipped: B62CC clamps ulx to 0 and starts s at the clipped texel (S10.5 0x60, 3 texels). */
    rect = emit_glyph(BKT_BUFFERS, 0u, 24u, 8u, 56u, 0x60, 0, 1024, 1024);
    CHECK(bkt_decode(rect, 320u, 240u, &q) == 1u);
    CHECK(q.screen_x[0] == -640 && q.screen_x[1] == 8 - 640 && q.tex_s[0] == 2 * 0x60 && q.tex_s[1] == 2 * (0x60 + 64));
    /* Fractional corners keep their quarter pixels. */
    rect = emit_glyph(BKT_BUFFERS, 17u, 25u, 47u, 55u, 0, 0, 1024, 1024);
    CHECK(bkt_decode(rect, 320u, 240u, &q) == 1u);
    CHECK(q.screen_x[0] == 17 - 640 && q.screen_y[1] == 480 - 55 && q.tex_s[1] == 2 * ((30 * 1024) >> 7));
    /* Not a one-tile non-empty rectangle: not decoded. */
    rect = emit_glyph(BKT_BUFFERS, 48u, 24u, 16u, 56u, 0, 0, 1024, 1024);
    CHECK(bkt_decode(rect, 320u, 240u, &q) == 0u);
}

/* Kern letters (B81CC through func_800B8DEC/B8E28): with a page ID or none, each in its own AUTO bracket. */
static void kern(void) {
    u32 rect, c;
    setup();
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_hud_glyph(BKT_BUFFERS, 0u, 0u) == 1u);
    expect_retired(rect);
    expect_open(rect + 24u, BKT_AUTO_ID, BKT_PROJECTION_AUTO);
    expect_quad(rect + 24u + 168u, 0u, 0u, 16 - 640, 48 - 640, 456, 424, 512, 512);
    expect_close(rect + 24u + 168u + 144u);
    CHECK(cursor() == rect + 24u + 344u && tooie_bk_text.spent == 344u);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_hud_glyph(BKT_BUFFERS, 0x30500003u, 0u) == 1u);
    expect_open(rect + 24u, BKT_PROJECTION_ID, BKT_PROJECTION_AUTO);
    expect_quad(rect + 24u + 168u, 0x30500003u, BKT_SIMPLE_VERTS, 16 - 640, 48 - 640, 456, 424, 512, 512);
    CHECK(tooie_bk_text.spent == 688u);
    /* Kern and print letters share one construction charge; a new construction restarts it. */
    bk.diagnostics.frames = 11u;
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_hud_glyph(BKT_BUFFERS, 0u, 0u) == 1u && tooie_bk_text.spent == 344u);
    /* Outside the camera MAIN list, or another buffer pair: the rectangle stays. */
    admitted = 0;
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    c = cursor();
    CHECK(tooie_bk_text_hud_glyph(BKT_BUFFERS, 0u, 0u) == 0u && cursor() == c);
    expect_rectangle_kept(rect);
    admitted = 1;
    BKT_U32(ALT) = ALT_CURSOR;
    rect = emit_glyph(ALT, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_hud_glyph(ALT, 0u, 0u) == 0u);
    expect_rectangle_kept(rect);
}

/* Refusals keep the original rectangle and charge nothing. */
static void refusals(void) {
    u32 rect, c;
    /* Another gfx buffer pair: no conversion. */
    setup();
    BKT_U32(ALT) = ALT_CURSOR;
    tooie_bk_text_enter(ALT);
    CHECK(tooie_bk_text_record(RECORDS) == 0u);
    rect = emit_glyph(ALT, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(ALT, rect) == 0u);
    expect_rectangle_kept(rect);
    tooie_bk_text_close(1u);
    /* No usable framebuffer extent. */
    setup();
    BKT_S16(BKT_FB_WIDTH) = 0;
    tooie_bk_text_enter(BKT_BUFFERS);
    CHECK(tooie_bk_text_record(RECORDS) == 0u);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 0u);
    expect_rectangle_kept(rect);
    /* Something emitted after the rectangle: not this glyph's own last commands. */
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    tooie_bk_text_record(RECORDS);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    BKT_U32(BKT_BUFFERS) = cursor() + 8u;
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 0u);
    expect_rectangle_kept(rect);
    /* The list's tail: the original MAIN allowance and the camera allowance stay free behind the letter and its close. */
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    tooie_bk_text_record(RECORDS);
    c = LIST + LIST_BYTES - (TOOIE_CAMERA_EXTRA_BYTES + TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES) - 80u - 336u;
    BKT_U32(BKT_BUFFERS) = c;
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 0u && cursor() == rect + 24u);
    expect_rectangle_kept(rect);
    CHECK(tooie_bk_text.spent == 0u);
    BKT_U32(BKT_BUFFERS) = c - 8u;                          /* exactly open + letter + close behind it */
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_draw_glyph(BKT_BUFFERS, rect) == 1u && tooie_bk_text.spent == 344u);
    tooie_bk_text_close(1u);
}

/* The derived cap: 380 letters, each drawn by the original with its 80-byte load and rectangle (the most an original
 * MAIN allowance of 0x76C0 bytes holds), all convert even as 344-byte single-letter brackets; the cap then refuses. */
static void cap(void) {
    u32 rect, k, converted = 0u;
    CHECK(TOOIE_BRIDGE_TEXT_GLYPH_MAX_BYTES == 344u && TOOIE_BRIDGE_TEXT_CONVERTED_BYTES == 130720u);
    CHECK(TOOIE_BRIDGE_TEXT_BYTES == 130720u + 48u * 128u);
    setup();
    for (k = 0; k < TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES / 80u; ++k) {
        rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
        converted += tooie_bk_text_hud_glyph(BKT_BUFFERS, 0u, 0u);
        (void)rect;
    }
    CHECK(converted == 380u && tooie_bk_text.spent == BKT_TEXT_CAP);
    rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
    CHECK(tooie_bk_text_hud_glyph(BKT_BUFFERS, 0u, 0u) == 0u);
    expect_rectangle_kept(rect);
    /* Print letters, one record of many letters: 200 bytes of bracket plus 144 per letter, well inside. */
    setup();
    tooie_bk_text_enter(BKT_BUFFERS);
    tooie_bk_text_record(RECORDS);
    converted = 0u;
    for (k = 0; k < TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES / 80u; ++k) {
        rect = emit_glyph(BKT_BUFFERS, 16u, 24u, 48u, 56u, 0, 0, 1024, 1024);
        converted += tooie_bk_text_draw_glyph(BKT_BUFFERS, rect);
    }
    CHECK(converted == 380u && tooie_bk_text.spent == 200u + 380u * 144u);
    tooie_bk_text_close(1u);
}

int main(void) {
    unowned_print();
    owned_print();
    icon_suspension();
    coverage();
    kern();
    refusals();
    cap();
    printf("%s\n", failures ? "bk_text: FAILED" : "bk_text: ok");
    return failures ? 1 : 0;
}
