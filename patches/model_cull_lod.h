#ifndef TOOIE_MODEL_CULL_LOD_H
#define TOOIE_MODEL_CULL_LOD_H
/* Partial original views for the selected graph LOD owners func_800DD214, func_800DD2E8 and
 * func_800DD37C and the box/sphere cull owners func_800DDC28, func_800DDD14, func_800DDDC4,
 * func_800DDF14 and func_800DDFA0 (pinned A7 src/core2/1EB5E70.c). Each named field is read by
 * those bodies. Every node view is a source-backed prefix, never a claim of an original node's
 * allocation size, and no declaration here allocates storage. */
#if !defined(TOOIE_BK_PIPELINE) || TOOIE_BK_PIPELINE != 1
#error model_cull_lod.h belongs to the selected BK pipeline only
#endif
#include "model_geometry.h"
/* Original math callees, declared by A7 itself (header contract B2): func_800EE88C, func_800EEB40, func_800EF334 and
 * func_800EF04C in include/core2/1EC8070.h, mlMtxPop in include/core1/mlmtx.h. */
#include "core2/1EC8070.h"
#include "core1/mlmtx.h"

/* ---- Graph LOD node prefix (func_800DD214, func_800DD2E8, func_800DD37C) ---- */
struct TooieGeometryLod {
    struct TooieGeometryNode header;   /* 0x00 */
    f32 maximum;                       /* 0x08: squared, inclusive upper distance bound */
    f32 minimum;                       /* 0x0C: squared, exclusive lower distance bound */
    f32 point[3];                      /* 0x10: reference point transformed before the distance */
    s32 child_offset;                  /* 0x1C: child list relative to this node; 0 draws nothing */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometryLod, header) == 0x00 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryLod, maximum) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryLod, minimum) == 0x0C &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryLod, point) == 0x10 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryLod, child_offset) == 0x1C &&
    sizeof(((struct TooieGeometryLod *)0)->maximum) == 4 &&
    sizeof(((struct TooieGeometryLod *)0)->minimum) == 4 &&
    sizeof(((struct TooieGeometryLod *)0)->point) == 12 &&
    sizeof(((struct TooieGeometryLod *)0)->child_offset) == 4 &&
    sizeof(struct TooieGeometryLod) == 0x20 && _Alignof(struct TooieGeometryLod) == 4,
    "LOD node prefix 0x20");

/* ---- Bounding-box cull node prefix (func_800DDC28, func_800DDD14) ----
 * The read fields end at 0x16; natural alignment rounds this view's sizeof to 0x18. That size is
 * only a property of the view, not a claimed original allocation. */
struct TooieGeometryCullBox {
    struct TooieGeometryNode header;   /* 0x00 */
    s16 minimum[3];                    /* 0x08 */
    s16 maximum[3];                    /* 0x0E */
    s16 child_offset;                  /* 0x14: child list relative to this node; 0 skips the node */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometryCullBox, header) == 0x00 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullBox, minimum) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullBox, maximum) == 0x0E &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullBox, child_offset) == 0x14 &&
    sizeof(((struct TooieGeometryCullBox *)0)->minimum) == 6 &&
    sizeof(((struct TooieGeometryCullBox *)0)->maximum) == 6 &&
    sizeof(((struct TooieGeometryCullBox *)0)->child_offset) == 2 &&
    sizeof(struct TooieGeometryCullBox) == 0x18 && _Alignof(struct TooieGeometryCullBox) == 4,
    "box cull node view: fields through 0x16, sizeof 0x18");

/* ---- Bounding-sphere cull node prefix (func_800DDDC4, func_800DDF14, func_800DDFA0) ---- */
struct TooieGeometryCullSphere {
    struct TooieGeometryNode header;   /* 0x00 */
    s16 center[3];                     /* 0x08 */
    s16 radius;                        /* 0x0E */
    s16 child_offset;                  /* 0x10: child list relative to this node; 0 draws nothing */
    s16 bone_index;                    /* 0x12: func_800DDDC4 only; -1 selects the scaled route */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometryCullSphere, header) == 0x00 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullSphere, center) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullSphere, radius) == 0x0E &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullSphere, child_offset) == 0x10 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryCullSphere, bone_index) == 0x12 &&
    sizeof(((struct TooieGeometryCullSphere *)0)->center) == 6 &&
    sizeof(((struct TooieGeometryCullSphere *)0)->radius) == 2 &&
    sizeof(((struct TooieGeometryCullSphere *)0)->child_offset) == 2 &&
    sizeof(((struct TooieGeometryCullSphere *)0)->bone_index) == 2 &&
    sizeof(struct TooieGeometryCullSphere) == 0x14 && _Alignof(struct TooieGeometryCullSphere) == 4,
    "sphere cull node prefix 0x14");

/* ---- LOD ordinal override at D_8012CA38: two adjacent signed 16-bit words ----
 * A nonzero requested ordinal makes func_800DD214 count LOD nodes in running and draw only the
 * matching one. Consumed prefix only; original external data. */
struct TooieLodOrdinal {
    s16 requested;                     /* +0 */
    s16 running;                       /* +2 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieLodOrdinal, requested) == 0 &&
    TOOIE_MODEL_OFFSET(struct TooieLodOrdinal, running) == 2 &&
    sizeof(struct TooieLodOrdinal) == 4, "LOD ordinal word pair");
extern struct TooieLodOrdinal D_8012CA38;

/* Original three-f32 scratch vectors written by the LOD transforms, and the original reference
 * point the distance is measured against. Consumed prefixes only; original external data. */
extern f32 D_8012CF60[3];
extern f32 D_8012CF70[3];
extern f32 D_8012CF80[3];
extern f32 D_8012CE98[3];

/* Original callees without a canonical header in the pinned inputs: ordinary local prototypes. */
void func_800193C4(f32 dst[3], f32 src[3]);          /* point through the current matrix */
void func_800DC580(f32 dst[3], f32 src[3]);          /* point times context scale */
void func_800DC5BC(f32 dst[3], f32 src[3]);          /* point times context scale plus context position */
s32 func_800E3D0C(f32 minimum[3], f32 maximum[3]);   /* box visibility predicate */
s32 func_800E3E8C(f32 center[3], f32 radius);        /* sphere visibility predicate */
void *func_800ADE2C(void *animation, s32 bone_index); /* animation-list bone lookup */
void func_80019AA0(void *scratch, void *matrix);     /* matrix push, balanced by mlMtxPop */
void func_80019224(f32 dst[3], f32 src[3]);          /* point through the current matrix */

/* Existing ordinary guest helpers (bk_pipeline.c); their results replace the original ones. */
u32 tooie_bk_lod_distance(void);
u32 tooie_bk_bbox_visible(void);

/* The eight selected owners (model_cull_lod.c), current two-word graph handler ABI. */
void func_800DD214(SiloBuffers *buffers, void *node);
void func_800DD2E8(SiloBuffers *buffers, void *node);
void func_800DD37C(SiloBuffers *buffers, void *node);
void func_800DDC28(SiloBuffers *buffers, void *node);
void func_800DDD14(SiloBuffers *buffers, void *node);
void func_800DDDC4(SiloBuffers *buffers, void *node);
void func_800DDF14(SiloBuffers *buffers, void *node);
void func_800DDFA0(SiloBuffers *buffers, void *node);

#endif
