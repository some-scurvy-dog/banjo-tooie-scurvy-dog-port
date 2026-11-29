#ifndef TOOIE_MODEL_SORT_H
#define TOOIE_MODEL_SORT_H
/* Partial original view for the selected BK sorted-branch owners in model_sort.c: func_800DC958,
 * func_800DCB58 and func_800DCD10 (pinned A7 src/core2/1EB5E70.c). Each named field is read by those
 * bodies. The view is a source-backed prefix. It does not claim the size of an original node's
 * allocation, and this header declares no storage. */
#if !defined(TOOIE_BK_PIPELINE) || TOOIE_BK_PIPELINE != 1
#error model_sort.h belongs to the selected BK pipeline only
#endif
#include "model_geometry.h"

_Static_assert(sizeof(s8) == 1 && sizeof(u8) == 1 && sizeof(s16) == 2 && sizeof(s32) == 4 &&
    sizeof(f32) == 4, "sort node word widths");
_Static_assert(_Alignof(SiloBuffers) == 4 && TOOIE_MODEL_OFFSET(SiloBuffers, gfx) == 0 &&
    TOOIE_MODEL_OFFSET(SiloBuffers, mtx) == 4 && sizeof(SiloBuffers) == 8,
    "TooieRenderBuffers two-word ABI");

/* ---- Sorted-branch node prefix (func_800DC958, func_800DCB58, func_800DCD10) ----
 * The handler orders its two children by a signed distance computed from the two sort endpoints.
 * Child offsets are relative to this node. An offset of 0 means the child is absent. */
struct TooieGeometrySort {
    struct TooieGeometryNode header;   /* 0x00 */
    f32 first_point[3];                /* 0x08: first sort endpoint */
    f32 second_point[3];               /* 0x14: second sort endpoint */
    s8 bone_index;                     /* 0x20: read by func_800DC958 when TOOIE_GEOMETRY_SORT_BONE is set */
    u8 flags;                          /* 0x21 */
    s16 child_a_offset;                /* 0x22: child A list */
    s32 child_b_offset;                /* 0x24: child B list */
};
_Static_assert(TOOIE_MODEL_OFFSET(struct TooieGeometrySort, header) == 0x00 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, first_point) == 0x08 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, second_point) == 0x14 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, bone_index) == 0x20 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, flags) == 0x21 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, child_a_offset) == 0x22 &&
    TOOIE_MODEL_OFFSET(struct TooieGeometrySort, child_b_offset) == 0x24,
    "sort node field offsets");
_Static_assert(sizeof(((struct TooieGeometrySort *)0)->header) == 0x08 &&
    sizeof(((struct TooieGeometrySort *)0)->first_point) == 12 &&
    sizeof(((struct TooieGeometrySort *)0)->second_point) == 12 &&
    sizeof(((struct TooieGeometrySort *)0)->bone_index) == 1 &&
    sizeof(((struct TooieGeometrySort *)0)->flags) == 1 &&
    sizeof(((struct TooieGeometrySort *)0)->child_a_offset) == 2 &&
    sizeof(((struct TooieGeometrySort *)0)->child_b_offset) == 4,
    "sort node field widths");
_Static_assert(sizeof(struct TooieGeometrySort) == 0x28 && _Alignof(struct TooieGeometrySort) == 4,
    "sort node prefix 0x28");

/* flags value 1: one-sided. The distance sign selects at most one child (tooie_bk_sort_one_sided). */
#define TOOIE_GEOMETRY_SORT_ONE_SIDED 0x01u
/* flags value 2 (func_800DC958 only): the endpoints are transformed under the node's animation bone. */
#define TOOIE_GEOMETRY_SORT_BONE 0x02u

/* Existing guest services (silo bk_pipeline.c and bk_sort.inc). */
void tooie_bk_sort_onesided(u32 node);
void tooie_bk_sort_children(u32 buffers_address, u32 node, u32 reversed);

/* The three selected owners (model_sort.c), using the two-word o32 graph handler ABI. */
void func_800DC958(SiloBuffers *buffers, void *node);
void func_800DCB58(SiloBuffers *buffers, void *node);
void func_800DCD10(SiloBuffers *buffers, void *node);

#endif
