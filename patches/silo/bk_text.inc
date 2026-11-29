/* ---- Letter quads: print buffer and kern text (L14-VR03) -----------------------------------------------------
 * BK patches/text_transform_tagging.c _printbuffer_draw_letter 319: every letter is drawn as an orthographic quad
 * instead of the original texture rectangle ("Force orthographic projection rectangles to be used for all letters"),
 * with G_TP_PERSP for the quads and 64 texcoord units per texel; only the letter's matrix group depends on an ID
 * (cur_drawn_text_transform_id != 0: its MODELVIEW load and SimpleVerts/SkipAll group). The print-buffer ortho takes
 * the occurrence's projection ID when one is set and G_EX_ID_AUTO otherwise (camera_transform_tagging.c).
 * @tooie Here every letter of the two ordinary text owners converts, owned or not:
 *   print buffer (patches/text_patches.c, core2 1E8F430): each glyph B62CC draws in a record of the live vector;
 *   kern (hud_patches.c func_800B8DEC/func_800B8E28, core2 1E91790): each glyph func_800B81CC draws.
 * Identity is separate from conversion. An option/dialog record owned by its gczoombox occurrence (enqueue ownership
 * below, authenticated by vector index, construction, vector generation, string and x/y words) gives its letters the
 * occurrence's text ID page; a HUD item, the pause header and the intro name lines give kern letters theirs. Every
 * other letter converts with no group (BK's no-ID letter) inside a bracket whose projection group is G_EX_ID_AUTO.
 * No ID is invented: a page's letters past its 128 IDs also convert without one.
 * Coverage: each rectangle is decoded from its own emitted words (B62CC's/B81CC's clip and scale stay authoritative)
 * into a quad over exactly the rectangle's covered area (lower-right edge exclusive in one-cycle mode) with the texel
 * span the rectangle maps there (s + width * dsdx). BK's +1 pixel/+1 texel edits and its removed half-pixel Y offset
 * turn its older (w-1)-texel quad into that same coverage at scale 1; the decode gives it at every scale.
 * Brackets are lazy: one opens at the first converted letter of a record (print) or around each kern letter, and
 * closes before any other draw (the next record, an inline B60C0 icon, the traversal's end), so no non-letter draw
 * runs under the bracket's viewport, projection or geometry mode. No float arithmetic (this object has no FP constant
 * pool): the ortho reciprocal is formed exactly with integers. Defined last (BK_HELPERS order). */
#define TOOIE_BK_TEXT_MAGIC 0x424B5431u      /* 'BKT1' */
#define TOOIE_BK_TEXT_LAYOUT 1u
#define BKT_RECORDS 64u                      /* owned records per construction */
#define BKT_LINES 2u
#define BKT_GLYPHS 128u
#define BKT_VECTOR 0x80128180u               /* D_80128180: +0 stride 0x14, +4 begin, +8 end */
#define BKT_STRIDE 0x14u
#define BKT_FB_WIDTH 0x80127750u             /* s16 framebuffer dimensions (SetColorImage/scissor) */
#define BKT_FB_HEIGHT 0x80127752u
#define BKT_BUFFERS 0x80127658u              /* A7180 global graphics buffers */
/* Converted bytes per construction, print and kern letters together (camera_identity.h text allowance). */
#define BKT_TEXT_CAP TOOIE_BRIDGE_TEXT_CONVERTED_BYTES
#define BKT_PROJECTION_ID 0x30230000u        /* owned print records' projection group */
#define BKT_AUTO_ID 0xFFFFFFFFu              /* G_EX_ID_AUTO: the projection group of letters without an owner */
#define BKT_OPEN_WORDS 42u
#define BKT_GLYPH_WORDS 36u
#define BKT_CLOSE_WORDS 8u
_Static_assert(4u * (BKT_OPEN_WORDS + BKT_GLYPH_WORDS + BKT_CLOSE_WORDS) == TOOIE_BRIDGE_TEXT_GLYPH_MAX_BYTES,
               "one letter's largest conversion is the text allowance's per-letter bound");
#define BKT_SIMPLE_VERTS 0x0240AAA9u         /* SimpleVerts group flags */
#define BKT_SKIP_ALL 1u
#define BKT_PROJECTION_ADJUST 0x00200003u    /* projection group: push, projection, aspect ADJUST (print text) */
#define BKT_PROJECTION_AUTO 0x00000003u      /* the same with aspect AUTO (kern letters: a side origin skips it) */
#define BKT_NO_INDEX 0xFFFFFFFFu             /* bkt_index: not an element of the live vector */

/* Guest memory access. A host test supplies its own definitions to run these bodies against a fake RDRAM window. */
#ifndef BKT_U32
#define BKT_U32(address) (*(volatile u32*)(address))
#define BKT_U8(address) (*(volatile u8*)(address))
#define BKT_S16(address) (*(volatile s16*)(address))
#define BKT_WORDS(address) ((volatile u32*)(address))
#endif
#ifndef BKT_IDENTITY
#define BKT_IDENTITY ((u32)&BKF.identity[0])
#endif
#ifndef BKT_SECTION
#define BKT_SECTION __attribute__((section(".tooie_bk_text"), aligned(4)))
#endif

/* One owned record: vector index, construction frame and vector generation of its push, the string and x/y words
 * that authenticate it, and its line's text ID page and occurrence cut. */
struct TooieBkTextOwner {
    u32 index;
    u32 frame;
    u32 generation;
    u32 string;
    u32 xy;
    u32 base;
    u32 cut;
};
struct TooieBkText {
    u32 magic, layout;
    struct TooieBkTextOwner owners[BKT_RECORDS];
    u32 count, frame, generation, pending_base, pending_cut, pending_lines;   /* enqueue ownership, open scope */
    u32 draw_base, draw_cut, draw_glyph, draw_open, draw_record, draw_projection;   /* one B7448 record */
    u32 buffers, spent, spent_frame, width, height, left;
};
_Static_assert(sizeof(struct TooieBkText) == 1872u, "BK text owner layout1");
/* draw_record/draw_projection take layout1's former reserved words; `left` holds no state and stays zero. */
_Static_assert(__builtin_offsetof(struct TooieBkText, draw_record) == 1840u &&
    __builtin_offsetof(struct TooieBkText, buffers) == 1848u, "BK text owner draw words");
volatile struct TooieBkText tooie_bk_text BKT_SECTION = {
    .magic = TOOIE_BK_TEXT_MAGIC, .layout = TOOIE_BK_TEXT_LAYOUT,
};
#define BKT tooie_bk_text

SI void bkt_construction(u32 frame) {
    if (frame != BKT.frame) {
        BKT.frame = frame;
        BKT.count = 0;
    }
}
/* The per-construction charge restarts with each construction. */
SI void bkt_charge_frame(void) {
    u32 frame = BK.diagnostics.frames;
    if (frame != BKT.spent_frame) {
        BKT.spent_frame = frame;
        BKT.spent = 0;
    }
}
SI void bkt_copy(u32 to, u32 from) {
    volatile struct TooieBkTextOwner* destination = &BKT.owners[to];
    volatile struct TooieBkTextOwner* source = &BKT.owners[from];
    destination->index = source->index;
    destination->frame = source->frame;
    destination->generation = source->generation;
    destination->string = source->string;
    destination->xy = source->xy;
    destination->base = source->base;
    destination->cut = source->cut;
}
/* The vector index of `record`, or BKT_NO_INDEX when it is not an element of the live vector. */
SI u32 bkt_index(u32 record) {
    u32 vector = BKT_U32(BKT_VECTOR);
    u32 stride;
    u32 begin;
    u32 end;
    if (vector < 0x80000000u || vector > 0x80FFFFF0u || (vector & 3u)) {
        return BKT_NO_INDEX;
    }
    stride = BKT_U32(vector);
    begin = BKT_U32(vector + 4u);
    end = BKT_U32(vector + 8u);
    if (stride != BKT_STRIDE || begin < 0x80000000u || end < begin || end > 0x81000000u) {
        return BKT_NO_INDEX;
    }
    if (record < begin || record >= end || (record - begin) % BKT_STRIDE) {
        return BKT_NO_INDEX;
    }
    return (record - begin) / BKT_STRIDE;
}
/* Room for `need` bytes at `cursor`: 8-byte aligned inside the camera MAIN list with the camera adapters' allowance
 * and the full original MAIN allowance kept behind it; and `charge` more bytes within this construction's cap. */
SI u32 bkt_room(u32 cursor, u32 need, u32 charge) {
    u32 base = tooie_camera_state.control.main_base;
    u32 end = tooie_camera_state.control.main_end;
    u32 kept = TOOIE_CAMERA_EXTRA_BYTES + TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES;
    if (cursor & 7u) {
        return 0;
    }
    if (cursor < base || end < base + kept || cursor > end - kept || need > end - kept - cursor) {
        return 0;
    }
    if (BKT.spent > BKT_TEXT_CAP || charge > BKT_TEXT_CAP - BKT.spent) {
        return 0;
    }
    return 1;
}
/* The framebuffer extent: 1 <= w,h <= 2048 keeps 2w and 2h inside bkt_reciprocal's 2..4096 domain. */
SI u32 bkt_extent(u32* width, u32* height) {
    s32 w = BKT_S16(BKT_FB_WIDTH);
    s32 h = BKT_S16(BKT_FB_HEIGHT);
    if (w <= 0 || h <= 0 || w > 2048 || h > 2048) {
        return 0;
    }
    *width = (u32)w;
    *height = (u32)h;
    return 1;
}
/* IEEE-754 single bits of 1/d, 2 <= d <= 4096: the correctly rounded quotient (exact operand, one round-to-nearest
 * division). Integer restoring division only. */
SI u32 bkt_reciprocal(u32 d) {
    u32 e = 0;
    u32 rem = 1u;
    u32 q = 0;
    u32 i;
    u32 twice;
    /* Find e with 2^e <= d < 2^(e+1). */
    while ((2u << e) <= d) {
        ++e;
    }
    /* Exact power of two. */
    if (d == (1u << e)) {
        return (127u - e) << 23;
    }
    /* q = floor(2^(e+24) / d), 2^23 < q < 2^24. */
    for (i = 0; i < e + 24u; ++i) {
        rem <<= 1;
        q <<= 1;
        if (rem >= d) {
            rem -= d;
            q |= 1u;
        }
    }
    /* Round to nearest, ties to even. */
    twice = rem << 1;
    if (twice > d || (twice == d && (q & 1u))) {
        ++q;
    }
    if (q == (1u << 24)) {
        return (127u - e) << 23;
    }
    return ((126u - e) << 23) | (q & 0x7FFFFFu);
}
SI u32 bkt_s16(s32 v) { return v >= -32768 && v <= 32767; }
/* The bracket open at `at`: its inline viewport and float ortho matrix, the projection group `id` with aspect
 * `projection`, and the letters' texture state. */
SI void bkt_open(u32 at, u32 width, u32 height, u32 id, u32 projection) {
    volatile u32* w = BKT_WORDS(at);
    u32 viewport = at + 8u;
    u32 matrix = viewport + 16u;
    u32 after = matrix + 64u;
    u32 scale_x = 2u * width;
    u32 scale_y = 2u * height;

    /* G_DL branch over the inline viewport and matrix. */
    w[0] = 0xDE010000u;
    w[1] = after;
    /* Inline viewport: scale, then translation. */
    w[2] = (scale_x << 16) | scale_y;
    w[3] = 0x01FF0000u;
    w[4] = (scale_x << 16) | scale_y;
    w[5] = 0x01FF0000u;
    /* Inline float matrix, diagonal 1/(2 width), 1/(2 height), 1, 1. */
    w[6] = bkt_reciprocal(scale_x);
    w[7] = 0;
    w[8] = 0;
    w[9] = 0;
    w[10] = 0;
    w[11] = bkt_reciprocal(scale_y);
    w[12] = 0;
    w[13] = 0;
    w[14] = 0;
    w[15] = 0;
    w[16] = 0x3F800000u;
    w[17] = 0;
    w[18] = 0;
    w[19] = 0;
    w[20] = 0;
    w[21] = 0x3F800000u;
    /* w[22..23] push viewport, w[24..25] G_MOVEMEM of the inline viewport, w[26..27] push projection, w[28..31] the
     * projection group, w[32..35] the inline float matrix (PROJECTION|LOAD|PUSH), w[36..37] push geometry mode,
     * w[38..39] G_GEOMETRYMODE (no Z, culling, fog, lighting or texgen; shade, smooth). */
    w[22] = 0x64000015u;
    w[23] = 0;
    w[24] = 0xDC080008u;
    w[25] = viewport;
    w[26] = 0x6400001Du;
    w[27] = 0;
    w[28] = 0x6400000Cu;
    w[29] = id;
    w[30] = projection;
    w[31] = 0;
    w[32] = 0x64000030u;
    w[33] = 7u;
    w[34] = 0;
    w[35] = matrix;
    w[36] = 0x64000029u;
    w[37] = 0;
    w[38] = 0xD9F0F9FEu;
    w[39] = 0x00200004u;
    /* gSPTexture(0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON): the scale the quads' 64 units per texel assume, as the
     * print buffer's own setup list (B7448 func_800E79E8) loads it. A rectangle never reads it; a kern letter's
     * caller does not otherwise set it. */
    w[40] = 0xD7000002u;
    w[41] = 0x80008000u;
}
/* The bracket close words at `at`. */
SI void bkt_close_at(u32 at) {
    volatile u32* w = BKT_WORDS(at);
    w[0] = 0x6400002Au;
    w[1] = 0;
    /* Group pop. */
    w[2] = 0x6400000Du;
    w[3] = 1u | (1u << 8);
    w[4] = 0x6400001Eu;
    w[5] = 0;
    w[6] = 0x64000016u;
    w[7] = 0;
}
/* Close the open print bracket at the cursor; its close was paid when it opened. The record keeps its identity and
 * letter count, so a later letter of the same record reopens it. */
SI void bkt_close_open(void) {
    u32 cursor;
    if (!BKT.draw_open || !BKT.buffers) {
        BKT.draw_open = 0;
        return;
    }
    cursor = BKT_U32(BKT.buffers);
    bkt_close_at(cursor);
    BKT_U32(BKT.buffers) = cursor + 4u * BKT_CLOSE_WORDS;
    BKT.draw_open = 0;
}

/* gczoombox 80800FE0 entry (opening) and entry2 80801928 (closing). `base`/`cut` are the guest menu owner's
 * occurrence identity (0 when not its admitted option box). Returns 1 when the text scope opened. */
BK_HELPER u32 tooie_bk_text_scope(u32 opening, u32 base, u32 cut) {
    BKT.pending_base = 0;
    BKT.pending_cut = 0;
    BKT.pending_lines = 0;
    if (!opening) {
        return 0;
    }
    bkt_construction(BK.diagnostics.frames);
    if (!base || !tooie_camera_main_admitted() || BK.owner.kind != TOOIE_BK_OWNER_NONE ||
        BK.draw_depth || BK.root_depth) {
        return 0;
    }
    BKT.pending_base = base;
    BKT.pending_cut = cut;
    BKT.pending_lines = 0;
    return 1;
}
/* B5E04 entry: no ownership survives into the next vector, even at the same index with the same words. */
BK_HELPER void tooie_bk_text_freed(void) {
    BKT.count = 0;
    BKT.generation += 1u;
}
/* B798C, the new record with its x/y, string and defaults stored, before its final alpha byte (non-null string
 * path only). Returns 1 when a line was owned. */
BK_HELPER u32 tooie_bk_text_pushed(u32 record) {
    u32 index;
    u32 i;
    volatile struct TooieBkTextOwner* owner;
    if (!BKT.pending_base) {
        return 0;
    }
    bkt_construction(BK.diagnostics.frames);
    index = bkt_index(record);
    if (index == BKT_NO_INDEX || BKT.pending_lines >= BKT_LINES) {
        return 0;
    }
    /* An index reused within the construction replaces its stale owner. */
    for (i = 0; i < BKT.count; ++i) {
        if (BKT.owners[i].index == index) {
            BKT.count -= 1u;
            bkt_copy(i, BKT.count);
            break;
        }
    }
    if (BKT.count >= BKT_RECORDS) {
        return 0;
    }
    owner = &BKT.owners[BKT.count];
    owner->index = index;
    owner->frame = BKT.frame;
    owner->generation = BKT.generation;
    owner->string = BKT_U32(record + 0xCu);
    owner->xy = BKT_U32(record);
    owner->base = BKT.pending_base + BKT.pending_lines * BKT_GLYPHS;
    owner->cut = BKT.pending_cut;
    BKT.count += 1u;
    BKT.pending_lines += 1u;
    return 1;
}
/* B7448 entry (`buffers`: its gfx buffers argument): a new traversal; letters convert in the camera MAIN list only. */
BK_HELPER void tooie_bk_text_enter(u32 buffers) {
    bkt_charge_frame();
    BKT.draw_base = 0;
    BKT.draw_cut = 0;
    BKT.draw_glyph = 0;
    BKT.draw_open = 0;
    BKT.draw_record = 0;
    BKT.draw_projection = 0;
    BKT.left = 0;
    if (buffers == BKT_BUFFERS && tooie_camera_main_admitted()) {
        BKT.buffers = buffers;
    } else {
        BKT.buffers = 0;
    }
}
/* B7448 loop header, once per record before its font resource check: close the previous record's bracket, then take
 * this record's identity. Returns 0 when its letters stay rectangles (no MAIN traversal or no usable framebuffer
 * extent), 1 when they convert without an ID, 2 when they convert with the owning occurrence's text ID page. */
BK_HELPER u32 tooie_bk_text_record(u32 record) {
    u32 index, string, i, width, height;
    volatile struct TooieBkTextOwner* owner = 0;

    /* A new record ends the previous bracket; draw state never carries across records. */
    bkt_close_open();
    BKT.draw_base = 0;
    BKT.draw_cut = 0;
    BKT.draw_glyph = 0;
    BKT.draw_record = 0;
    BKT.draw_projection = 0;
    BKT.left = 0;
    if (!BKT.buffers || !bkt_extent(&width, &height)) {
        return 0;
    }
    BKT.width = width;
    BKT.height = height;
    BKT.draw_record = 1;
    BKT.draw_projection = BKT_AUTO_ID;

    /* Ownership: this vector element's owner, matching construction frame, generation, string and xy. */
    index = bkt_index(record);
    if (index == BKT_NO_INDEX) {
        return 1;
    }
    string = BKT_U32(record + 0xCu);
    for (i = 0; i < BKT.count; ++i) {   /* the first owner at this index decides */
        if (BKT.owners[i].index == index) {
            if (BKT.owners[i].frame == BK.diagnostics.frames && BKT.owners[i].generation == BKT.generation &&
                BKT.owners[i].string == string && BKT.owners[i].xy == BKT_U32(record)) {
                owner = &BKT.owners[i];
            }
            break;
        }
    }
    if (!owner) {
        return 1;
    }
    BKT.draw_base = owner->base;
    BKT.draw_cut = owner->cut;
    BKT.draw_projection = BKT_PROJECTION_ID;
    return 2;
}
/* One decoded glyph rectangle: the quad corners in the bracket's centered quarter-pixel space and its texcoords. */
struct TooieBkTextQuad {
    s32 screen_x[2];
    s32 screen_y[2];
    s32 tex_s[2];
    s32 tex_t[2];
};
/* G_TEXRECT, G_RDPHALF_1, G_RDPHALF_2 at `rectangle`; tile 0; non-empty. Screen corners are 10.2; s/t are S10.5;
 * dsdx/dtdy are S5.10. `width`/`height` are the framebuffer extent. 1 when decoded. The quad covers exactly
 * [ulx, lrx) x [uly, lry), the one-cycle rectangle's area, and maps s at ulx to s + (lrx - ulx) * dsdx at lrx (t
 * likewise), the rectangle's texel span; texcoords are doubled for the 0x8000 texture scale. */
SI u32 bkt_decode(u32 rectangle, u32 width, u32 height, struct TooieBkTextQuad* q) {
    volatile u32* original = BKT_WORDS(rectangle);
    u32 word0 = original[0];
    u32 word1 = original[1];
    u32 word3 = original[3];
    u32 word5 = original[5];
    u32 k;
    s32 ulx, uly, lrx, lry, s, t, dsdx, dtdy;

    if ((word0 >> 24) != 0xE4u || original[2] != 0xE1000000u || original[4] != 0xF1000000u) {
        return 0;
    }
    lrx = (s32)((word0 >> 12) & 0xFFFu);
    lry = (s32)(word0 & 0xFFFu);
    ulx = (s32)((word1 >> 12) & 0xFFFu);
    uly = (s32)(word1 & 0xFFFu);
    if (((word1 >> 24) & 7u) || lrx <= ulx || lry <= uly) {
        return 0;
    }
    s = (s16)(word3 >> 16);
    t = (s16)(word3 & 0xFFFFu);
    dsdx = (s16)(word5 >> 16);
    dtdy = (s16)(word5 & 0xFFFFu);

    /* Every term fits s32 (|span*scale| <= 4095*32768 < 2^31); >> is arithmetic. */
    q->screen_x[0] = ulx - 2 * (s32)width;
    q->screen_x[1] = lrx - 2 * (s32)width;
    q->screen_y[0] = 2 * (s32)height - uly;
    q->screen_y[1] = 2 * (s32)height - lry;
    q->tex_s[0] = 2 * s;
    q->tex_s[1] = 2 * (s + (((lrx - ulx) * dsdx) >> 7));
    q->tex_t[0] = 2 * t;
    q->tex_t[1] = 2 * (t + (((lry - uly) * dtdy) >> 7));
    for (k = 0; k < 2u; ++k) {
        if (!bkt_s16(q->screen_x[k]) || !bkt_s16(q->screen_y[k]) || !bkt_s16(q->tex_s[k]) || !bkt_s16(q->tex_t[k])) {
            return 0;
        }
    }
    return 1;
}
/* The letter's 36 words at `at`: its four vertices, identity MODELVIEW load, its group when `id` is set (SkipAll under
 * `cut`; G_NOOPs without one, BK's no-ID letter), the quad, then the original three commands at `rectangle`
 * retired as G_NOOPs. */
SI void bkt_emit_quad(u32 at, u32 rectangle, const struct TooieBkTextQuad* q, u32 id, u32 cut) {
    volatile u32* out = BKT_WORDS(at);
    volatile u32* original = BKT_WORDS(rectangle);
    u32 k;

    /* G_DL branch over the inline vertices. */
    out[0] = 0xDE010000u;
    out[1] = at + 8u + 64u;
    /* out[2..17]: vertex k at (screen_x[k & 1], screen_y[k >> 1]). */
    for (k = 0; k < 4u; ++k) {
        u32 column = k & 1u;
        u32 row = k >> 1;
        out[2u + k * 4u] = ((u32)(u16)q->screen_x[column] << 16) | (u16)q->screen_y[row];
        out[3u + k * 4u] = 0;
        out[4u + k * 4u] = ((u32)(u16)q->tex_s[column] << 16) | (u16)q->tex_t[row];
        out[5u + k * 4u] = 0xFFFFFFFFu;
    }
    /* G_MTX identity, MODELVIEW LOAD|PUSH. */
    out[18] = 0xDA380002u;
    out[19] = BKT_IDENTITY;
    /* Group: the letter's ID, or none. */
    if (id) {
        out[20] = 0x6400000Cu;
        out[21] = id;
        out[22] = cut ? BKT_SKIP_ALL : BKT_SIMPLE_VERTS;
        out[23] = 0;
    } else {
        out[20] = 0;
        out[21] = 0;
        out[22] = 0;
        out[23] = 0;
    }
    /* G_SETOTHERMODE_H: G_TP_PERSP. */
    out[24] = 0xE3000C00u;
    out[25] = 0x00080000u;
    /* G_VTX: 4 vertices at at + 8 into v0. */
    out[26] = 0x01004008u;
    out[27] = at + 8u;
    /* Quad: triangles (0, 1, 3) and (0, 3, 2). */
    out[28] = 0x07000206u;
    out[29] = 0x00000604u;
    /* G_SETOTHERMODE_H: G_TP_NONE. */
    out[30] = 0xE3000C00u;
    out[31] = 0;
    /* Group pop, or none. */
    out[32] = id ? 0x6400000Du : 0u;
    out[33] = id ? 1u : 0u;
    /* G_POPMTX MODELVIEW, 64 bytes. */
    out[34] = 0xD8380002u;
    out[35] = 64u;
    /* Retire the original commands as G_NOOPs. */
    for (k = 0; k < 6u; ++k) {
        original[k] = 0;
    }
}
/* B62CC's normally emitted texture rectangle, after its cursor is published and its cleanup ran: converted for every
 * record of a MAIN traversal while the list and the construction's charge have room. The first converted letter of a
 * record (or the first after a suspension) opens the bracket and pays its close. `buffers` is B62CC's own gfx buffers
 * argument and `rectangle` the first of its three commands; a glyph that emitted no rectangle never calls this.
 * Returns 1 when converted; 0 leaves the original rectangle. */
BK_HELPER u32 tooie_bk_text_draw_glyph(u32 buffers, u32 rectangle) {
    u32 cursor, at, need, charge, id;
    struct TooieBkTextQuad q;

    if (!BKT.draw_record || !BKT.buffers || buffers != BKT.buffers) {
        return 0;
    }
    /* Nothing was emitted after the three commands. */
    cursor = BKT_U32(BKT.buffers);
    if (cursor != rectangle + 24u || !bkt_decode(rectangle, BKT.width, BKT.height, &q)) {
        return 0;
    }
    /* The list keeps room for the close after this letter; the charge counts the open and close once. */
    need = 4u * (BKT_GLYPH_WORDS + BKT_CLOSE_WORDS) + (BKT.draw_open ? 0u : 4u * BKT_OPEN_WORDS);
    charge = 4u * BKT_GLYPH_WORDS + (BKT.draw_open ? 0u : 4u * (BKT_OPEN_WORDS + BKT_CLOSE_WORDS));
    if (!bkt_room(cursor, need, charge)) {
        return 0;
    }
    at = cursor;
    if (!BKT.draw_open) {
        bkt_open(at, BKT.width, BKT.height, BKT.draw_projection, BKT_PROJECTION_ADJUST);
        at += 4u * BKT_OPEN_WORDS;
        BKT.draw_open = 1;
    }
    id = BKT.draw_base && BKT.draw_glyph < BKT_GLYPHS ? BKT.draw_base + BKT.draw_glyph : 0u;
    /* The original commands are retired only after all 36 words are written. */
    bkt_emit_quad(at, rectangle, &q, id, BKT.draw_cut);
    BKT_U32(BKT.buffers) = at + 4u * BKT_GLYPH_WORDS;
    BKT.spent += charge;
    BKT.draw_glyph += 1u;
    return 1;
}
/* B62CC before a non-letter draw inside a record (its inline B60C0 icon): the open bracket closes first, so the icon
 * draws under the game's own viewport, projection and geometry mode; the record's next letter reopens it. */
BK_HELPER void tooie_bk_text_suspend(void) {
    bkt_close_open();
}
/* A kern letter (hud_patches.c func_800B8DEC/func_800B8E28; BK _printbuffer_draw_letter per-letter quads): the
 * texture rectangle that func_800B81CC just emitted as the last three commands of the camera MAIN list, converted
 * inside its own bracket (open, quad, close: the bracket pushes and pops its viewport, projection and geometry mode,
 * so it is self-contained between the caller's other draws; its viewport takes the current viewport alignment).
 * `id` is the owning page's letter ID, 0 for a letter without an owner. func_800B81CC's rectangle is the one-cycle
 * form the decoder reads: its texture step is 1024/scale (1.0 in S5.10; copy mode would need 4.0) with exclusive
 * lower-right edges. Returns 1 when converted; 0 leaves the original rectangle. */
BK_HELPER u32 tooie_bk_text_hud_glyph(u32 buffers, u32 id, u32 cut) {
    u32 cursor, rectangle, bytes, width, height;
    struct TooieBkTextQuad q;

    if (buffers != BKT_BUFFERS || !tooie_camera_main_admitted() || !bkt_extent(&width, &height)) {
        return 0;
    }
    bkt_charge_frame();
    cursor = BKT_U32(buffers);
    rectangle = cursor - 24u;
    bytes = 4u * (BKT_OPEN_WORDS + BKT_GLYPH_WORDS + BKT_CLOSE_WORDS);
    if (!bkt_room(cursor, bytes, bytes) || !bkt_decode(rectangle, width, height, &q)) {
        return 0;
    }
    /* AUTO, as BK: a side-aligned item's viewport origin skips the correction (RT64 places it unstretched at the
     * side), a centred full-width viewport still adjusts. */
    bkt_open(cursor, width, height, id ? BKT_PROJECTION_ID : BKT_AUTO_ID, BKT_PROJECTION_AUTO);
    bkt_emit_quad(cursor + 4u * BKT_OPEN_WORDS, rectangle, &q, id, cut);
    bkt_close_at(cursor + 4u * (BKT_OPEN_WORDS + BKT_GLYPH_WORDS));
    BKT_U32(buffers) = cursor + bytes;
    BKT.spent += bytes;
    return 1;
}
/* B7448 before its cleanup of a consumed non-empty vector (leave 0: close the last bracket) and at its common exit
 * (leave 1: indices restart; no bracket survives). */
BK_HELPER void tooie_bk_text_close(u32 leave) {
    bkt_close_open();
    if (!leave) {
        return;
    }
    BKT.count = 0;
    BKT.draw_base = 0;
    BKT.draw_cut = 0;
    BKT.draw_glyph = 0;
    BKT.draw_open = 0;
    BKT.draw_record = 0;
    BKT.draw_projection = 0;
    BKT.buffers = 0;
    BKT.left = 0;
}
