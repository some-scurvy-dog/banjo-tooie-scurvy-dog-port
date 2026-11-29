#ifndef TOOIE_MODEL_LAYOUT_H
#define TOOIE_MODEL_LAYOUT_H
/* Partial original views consumed by the selected func_800DE498 owner (model_patches.c).
 * Each named field is established by the pinned A7 src/core2/1EB5E70.c func_800DE498 body, its
 * reset func_800DE318 and the named setters (func_800DF38C, func_800DF410 to func_800DF848).
 * Unknown words keep offset names. Every view is a source-backed prefix, never a claim of the
 * original object's whole size, and none declares storage: each bound name remains original
 * external data. */
#include "silo/silo_bridge.h"

#define TOOIE_MODEL_OFFSET(type, field) __builtin_offsetof(type, field)

_Static_assert(sizeof(void *) == 4 && sizeof(f32) == 4 && sizeof(s16) == 2 &&
    sizeof(Gfx) == 8 && sizeof(Mtx) == 64 && sizeof(LookAt) == 32,
    "o32 guest word, display command, matrix and look-at sizes");

/* Existing two-word buffer ABI (silo_bridge.h struct TooieRenderBuffers). */
_Static_assert(sizeof(SiloBuffers) == 8 && TOOIE_MODEL_OFFSET(SiloBuffers, gfx) == 0 &&
    TOOIE_MODEL_OFFSET(SiloBuffers, mtx) == 4, "TooieRenderBuffers gfx and mtx words");

/* ---- Model header flags: header +0x0A, read as a signed 16-bit word by every test ---- */
#define TOOIE_MODEL_FLAG_SETUP_MIPMAP 0x0002   /* setup list D_80122DF0 (BK: trilinear mipmapping) */
#define TOOIE_MODEL_FLAG_ENV_MAPPING 0x0004    /* reflected look-at pair from the look-at ring */
#define TOOIE_MODEL_FLAG_10 0x0010             /* func_8010EF70 before the graph, func_8010F270 after */
#define TOOIE_MODEL_FLAG_20 0x0020             /* func_800D2C54 emits through the cursor */
#define TOOIE_MODEL_FLAG_PROJECTED 0x0040      /* projection MUL/NOPUSH root instead of MODELVIEW */
#define TOOIE_MODEL_FLAG_SETUP_80 0x0080       /* setup list D_80122EB0 */
#define TOOIE_MODEL_FLAG_SETUP_100 0x0100      /* setup list D_80122F70 */
#define TOOIE_MODEL_FLAG_SETUP_ANY (TOOIE_MODEL_FLAG_SETUP_MIPMAP | TOOIE_MODEL_FLAG_SETUP_80 | TOOIE_MODEL_FLAG_SETUP_100)
_Static_assert(TOOIE_MODEL_FLAG_SETUP_ANY == 386, "original reset-list mask 386");

/* ---- Model header prefix (0x3C). Section offsets are relative to the header itself. ---- */
struct TooieModelHeader {
    s32 unknown00;
    s32 geometry_offset;     /* 0x04: graph list interpreted by func_800DE2A4 */
    s16 texture_offset;      /* 0x08: signed 16-bit relative offset */
    s16 flags;               /* 0x0A */
    s32 gfx_offset;          /* 0x0C */
    s32 vertex_offset;       /* 0x10 */
    s32 unknown14;
    s32 animation_offset;    /* 0x18: nonzero selects animation-matrix setup */
    s32 unknown1C;
    s32 zone_offset;         /* 0x20 */
    s32 unknown24;
    s32 deform_offset;       /* 0x28 */
    s32 unknown2C;
    s32 unknown30;
    s32 unknown34;
    s32 optional_offset;     /* 0x38: Tooie-only section, cached at render context +0x30 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelHeader, geometry_offset) == 0x04 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, texture_offset) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, flags) == 0x0A &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, gfx_offset) == 0x0C &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, vertex_offset) == 0x10 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, animation_offset) == 0x18 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, zone_offset) == 0x20 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, deform_offset) == 0x28 &&
    TOOIE_MODEL_OFFSET(struct TooieModelHeader, optional_offset) == 0x38 &&
    sizeof(struct TooieModelHeader) == 0x3C, "model header prefix 0x3C");

/* ---- Vertex section header: unsigned norms, vertex data from +0x18 (segment 1) ---- */
struct TooieModelVertexHeader {
    u8 unknown00[0x12];
    u16 local_norm;          /* 0x12 */
    u16 global_norm;         /* 0x14 */
    s16 unknown16;
    u8 vertex_data[];        /* 0x18 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelVertexHeader, local_norm) == 0x12 &&
    TOOIE_MODEL_OFFSET(struct TooieModelVertexHeader, global_norm) == 0x14 &&
    TOOIE_MODEL_OFFSET(struct TooieModelVertexHeader, vertex_data) == 0x18 &&
    sizeof(u16) == 2, "vertex header norms and data start");

/* ---- Texture section header: signed count, 8-byte records, texel payload after them ---- */
struct TooieModelTextureRecord {
    u32 unknown00;
    u32 unknown04;
};
struct TooieModelTextureHeader {
    u32 unknown00;
    s16 count;               /* 0x04 */
    s16 unknown06;
    struct TooieModelTextureRecord records[];   /* 0x08; &records[count] is the texel payload (segment 2) */
};
_Static_assert(sizeof(struct TooieModelTextureRecord) == 8 &&
    TOOIE_MODEL_OFFSET(struct TooieModelTextureHeader, count) == 0x04 &&
    TOOIE_MODEL_OFFSET(struct TooieModelTextureHeader, records) == 0x08, "texture header prefix");

/* ---- Render context at D_8012C948 (0x3C prefix) ----
 * func_800DE318 clears 0x14-0x38 (the byte at 0x24 alone) and func_800DE498 resolves and publishes the
 * rest. Other code names some fields by their own addresses (D_8012C94C position, D_8012C960 gfx,
 * D_8012C964 vertices, D_8012C968 animation, D_8012C978 optional section). */
struct TooieModelRenderContext {
    f32 scale;                                   /* 0x00 */
    f32 *position;                               /* 0x04: the operation's own object-position local */
    f32 *rotation;                               /* 0x08 */
    f32 *extra;                                  /* 0x0C */
    f32 *additional_rotation;                    /* 0x10: extra-transform vector in mode 1, else null */
    struct TooieModelTextureHeader *texture;     /* 0x14 */
    void *gfx;                                   /* 0x18 */
    struct TooieModelVertexHeader *vertices;     /* 0x1C */
    void *animation;                             /* 0x20: animation matrix list */
    u8 animated_cache;                           /* 0x24: animated-texture cache ID, reset as a byte */
    u8 padding25[3];
    void *zone;                                  /* 0x28 */
    u32 unknown2C;
    void *optional_section;                      /* 0x30 */
    void *deform;                                /* 0x34 */
    Mtx *matrix_cache;                           /* 0x38: bit40 generated matrix range (segment 5) */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, position) == 0x04 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, rotation) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, extra) == 0x0C &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, additional_rotation) == 0x10 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, texture) == 0x14 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, gfx) == 0x18 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, vertices) == 0x1C &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, animation) == 0x20 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, animated_cache) == 0x24 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, zone) == 0x28 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, unknown2C) == 0x2C &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, optional_section) == 0x30 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, deform) == 0x34 &&
    TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, matrix_cache) == 0x38 &&
    sizeof(struct TooieModelRenderContext) == 0x3C, "render context prefix 0x3C");

/* The one typed-view boundary for D_8012C948, which silo_bridge.h already declares as u32[]. */
static inline struct TooieModelRenderContext *tooie_model_context(void)
{
    return (struct TooieModelRenderContext *)(void *)D_8012C948;
}

/* Address of a header-relative model section (original integer add of the header word). */
static inline u8 *tooie_model_section(struct TooieModelHeader *model, s32 relative_offset)
{
    return (u8 *)model + relative_offset;
}

/* ---- Colors at D_8012C988: primitive RGBA then environment RGBA, one s32 per channel ---- */
struct TooieModelColors {
    s32 primitive[4];
    s32 environment[4];
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelColors, environment) == 0x10 &&
    sizeof(struct TooieModelColors) == 0x20, "color word prefix");
extern struct TooieModelColors D_8012C988;

/* ---- Extra transform at D_8012C9B8 (func_800DF4CC/DF500/DF540) ---- */
#define TOOIE_MODEL_EXTRA_ROTATE 1
#define TOOIE_MODEL_EXTRA_SCALE 2
#define TOOIE_MODEL_EXTRA_MATRIX 3
struct TooieModelExtraTransform {
    s32 mode;                /* 0x00 */
    f32 vector[3];           /* 0x04: D_8012C9BC */
    u8 mode3_matrix[];       /* 0x10: D_8012C9C8, written by func_800F293C; extent not claimed */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelExtraTransform, vector) == 0x04 &&
    TOOIE_MODEL_OFFSET(struct TooieModelExtraTransform, mode3_matrix) == 0x10, "extra transform prefix");
extern struct TooieModelExtraTransform D_8012C9B8;

/* ---- Render-mode tables at D_80122DC8: opaque/translucent pairs per depth mode ----
 * func_800DF848 writes the mode-4 pair; the original body names the translucent column D_80122DCC. */
struct TooieModelRenderModeTables {
    void *opaque;
    void *translucent;
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelRenderModeTables, translucent) == 4 &&
    sizeof(struct TooieModelRenderModeTables) == 8, "render-mode table pair");
extern struct TooieModelRenderModeTables D_80122DC8[];

/* ---- Appearance records at D_80123030: 12-byte begin/geometry/end function words ----
 * Original external data; D_80123038 is record +8. No initializer is supplied here. */
struct TooieModelRenderContext;
typedef void (*TooieModelAppearanceBegin)(struct TooieModelRenderContext *context, u32 argument0,
    u32 argument1, f32 *camera_position);
typedef void (*TooieModelGeometryCallback)(void *matrix, void *ordinal, s16 slot);
typedef void (*TooieModelAppearanceEnd)(void);
struct TooieModelAppearanceRecord {
    TooieModelAppearanceBegin begin;         /* 0x00 */
    TooieModelGeometryCallback geometry;     /* 0x04: published as D_8012CEC4 for the graph */
    TooieModelAppearanceEnd end;             /* 0x08 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelAppearanceRecord, geometry) == 4 &&
    TOOIE_MODEL_OFFSET(struct TooieModelAppearanceRecord, end) == 8 &&
    sizeof(struct TooieModelAppearanceRecord) == 12, "appearance record");
extern struct TooieModelAppearanceRecord D_80123030[];

/* ---- Look-at ring at D_8012CA40 (func_800DF38C): 32 LookAt, then cursor, end and eye ----
 * current is D_8012CE40, end D_8012CE44, eye D_8012CE48. */
#define TOOIE_MODEL_LOOKAT_COUNT 32
struct TooieModelLookAtPool {
    LookAt entries[TOOIE_MODEL_LOOKAT_COUNT];    /* 0x000 */
    LookAt *current;                             /* 0x400 */
    LookAt *end;                                 /* 0x404 */
    f32 eye[3];                                  /* 0x408 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelLookAtPool, current) == 0x400 &&
    TOOIE_MODEL_OFFSET(struct TooieModelLookAtPool, end) == 0x404 &&
    TOOIE_MODEL_OFFSET(struct TooieModelLookAtPool, eye) == 0x408, "look-at ring prefix");
extern struct TooieModelLookAtPool D_8012CA40;

#endif
