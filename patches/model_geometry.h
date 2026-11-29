#ifndef TOOIE_MODEL_GEOMETRY_H
#define TOOIE_MODEL_GEOMETRY_H
/* Partial original views for the selected BK geometry-graph owners in model_geometry.c. The owners
 * are the sibling-list dispatcher func_800DE2A4, the billboards func_800DC634, func_800DC740 and
 * func_800DC84C, and the type-12 selector func_800DD56C (pinned A7 src/core2/1EB5E70.c). Each named
 * field is read by those bodies. Every view is a source-backed prefix, never a claim of an original
 * node's allocation size, and none declares storage. */
#if !defined(TOOIE_BK_PIPELINE) || TOOIE_BK_PIPELINE != 1
#error model_geometry.h belongs to the selected BK pipeline only
#endif
#include "model_layout.h"

_Static_assert(sizeof(s32) == 4 && sizeof(s16) == 2 && sizeof(f32) == 4, "graph node word widths");
_Static_assert(_Alignof(SiloBuffers) == 4 && TOOIE_MODEL_OFFSET(SiloBuffers, gfx) == 0 &&
    TOOIE_MODEL_OFFSET(SiloBuffers, mtx) == 4 && sizeof(SiloBuffers) == 8,
    "TooieRenderBuffers two-word ABI");
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieModelRenderContext, scale) == 0x00 &&
    sizeof(((struct TooieModelRenderContext *)0)->scale) == 4,
    "render context scale is the first f32");

/* ---- Every graph node: an 8-byte header ----
 * type indexes the current handler table D_8012CF8C. sibling_offset is the next sibling's byte offset
 * relative to this node; 0 ends the list. */
struct TooieGeometryNode {
    s32 type;                          /* 0x00 */
    s32 sibling_offset;                /* 0x04 */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometryNode, type) == 0x00 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryNode, sibling_offset) == 0x04 &&
    sizeof(struct TooieGeometryNode) == 0x08 && _Alignof(struct TooieGeometryNode) == 4,
    "graph node header prefix 0x08");

/* ---- Billboard node prefix (func_800DC634, func_800DC740, func_800DC84C) ---- */
struct TooieGeometryBillboard {
    struct TooieGeometryNode header;   /* 0x00 */
    s16 child_offset;                  /* 0x08: child list relative to this node; 0 draws nothing */
    s16 pitch_suppressed;              /* 0x0A: nonzero skips the camera pitch rotation */
    f32 pivot[3];                      /* 0x0C */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometryBillboard, child_offset) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryBillboard, pitch_suppressed) == 0x0A &&
    TOOIE_MODEL_OFFSET(struct TooieGeometryBillboard, pivot) == 0x0C &&
    sizeof(struct TooieGeometryBillboard) == 0x18 && _Alignof(struct TooieGeometryBillboard) == 4,
    "billboard node prefix 0x18");

/* ---- Type-12 selector node prefix (func_800DD56C) ---- */
struct TooieGeometrySelector {
    struct TooieGeometryNode header;   /* 0x00 */
    s16 child_count;                   /* 0x08: read as a signed 16-bit word */
    s16 control_index;                 /* 0x0A: signed index into the control words D_8012C850 */
    s32 child_offsets[];               /* 0x0C: child-list offsets relative to this node; no extent claimed */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometrySelector, child_count) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySelector, control_index) == 0x0A &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySelector, child_offsets) == 0x0C &&
    sizeof(struct TooieGeometrySelector) == 0x0C && _Alignof(struct TooieGeometrySelector) == 4,
    "selector node prefix 0x0C");

/* One entry of the current handler table D_8012CF8C: the two-word o32 graph handler ABI. */
typedef void (*TooieGeometryHandler)(SiloBuffers *buffers, void *node);
_Static_assert(sizeof(TooieGeometryHandler) == 4, "handler table word");

/* A node-relative address: the original integer add of a signed offset to the node. */
SI void *tooie_geometry_relative(void *node, s32 offset)
{
    return (u8 *)node + offset;
}

/* The five selected owners (model_geometry.c). */
void func_800DE2A4(SiloBuffers *buffers, void *list);
void func_800DC634(SiloBuffers *buffers, void *node);
void func_800DC740(SiloBuffers *buffers, void *node);
void func_800DC84C(SiloBuffers *buffers, void *node);
void func_800DD56C(SiloBuffers *buffers, void *node);

#endif
