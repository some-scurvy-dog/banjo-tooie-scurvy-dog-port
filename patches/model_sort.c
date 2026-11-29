/* Sorted-branch handlers func_800DC958, func_800DCB58 and func_800DCD10 for the selected BK pipeline
 * (pinned A7 src/core2/1EB5E70.c at 7f7beddac98802b2a9002eeb2fdaf06b0f219890).
 *
 * Each handler keeps its original scalar work: endpoint transforms into the original scratch vectors,
 * the delta and reference subtraction through the original math callees, the single-precision signed
 * distance, and publication of that distance to the original scalar. A one-sided node still draws its
 * single original child.
 *
 * Selected change: a two-sided node does not call its children directly. It records only whether the
 * original order was B then A. One call to the existing guest helper tooie_bk_sort_children at the
 * common join then builds child A then child B, so transform identities stay stable. When the order is
 * reversed, the helper emits branch-list commands so the RSP still runs B then A. This adapts
 * BanjoRecomp patches/transform_tagging.c func_803385BC. */
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error TOOIE_BK_PIPELINE must be defined as 0 or 1
#endif

#if TOOIE_BK_PIPELINE
#include "model_sort.h"

#define TOOIE_SORT_OWNER __attribute__((noinline, section(".recomp_force_patch")))

/* Original callees (prototypes as in 1EB5E70.c and 1EC8070.c). */
void func_800193C4(void *result, void *point);
void func_800DC580(void *result, void *point);
void func_800DC5BC(void *result, void *point);
void *func_800ADE2C(void *animation, s32 bone_index);
void func_80019AA0(void *transform, void *bone);
void func_800EFB24(f32 *result, f32 *minuend, f32 *subtrahend);
void func_800EF3DC(f32 *vector, f32 *subtrahend);
void mlMtxPop(void);

/* Original external scratch storage. Each vector is three f32 words. Each distance is one f32 word. */
extern f32 D_8012CE98[3];   /* reference point, subtracted from every first endpoint */

extern f32 D_8012CEC8;      /* func_800DC958 distance */
extern f32 D_8012CED0[3];   /* func_800DC958 delta */
extern f32 D_8012CEE0[3];   /* func_800DC958 first endpoint */
extern f32 D_8012CEF0[3];   /* func_800DC958 second endpoint */

extern f32 D_8012CEFC;      /* func_800DCB58 distance */
extern f32 D_8012CF00[3];   /* func_800DCB58 delta */
extern f32 D_8012CF10[3];   /* func_800DCB58 first endpoint */
extern f32 D_8012CF20[3];   /* func_800DCB58 second endpoint */

extern f32 D_8012CF2C;      /* func_800DCD10 distance */
extern f32 D_8012CF30[3];   /* func_800DCD10 delta */
extern f32 D_8012CF40[3];   /* func_800DCD10 first endpoint */
extern f32 D_8012CF50[3];   /* func_800DCD10 second endpoint */

TOOIE_SORT_OWNER void func_800DC958(SiloBuffers *buffers, void *node)
{
    struct TooieGeometrySort *sort = node;
    u32 reversed = 0;

    if (sort->flags & TOOIE_GEOMETRY_SORT_BONE) {
        void *animation = D_8012C968;
        void *bone = func_800ADE2C(animation, sort->bone_index);
        func_80019AA0(D_8012CE58, bone);
    }
    func_800193C4(D_8012CEE0, sort->first_point);
    func_800193C4(D_8012CEF0, sort->second_point);
    /* Reread, not cached: the pop follows the flag as it is now. */
    if (sort->flags & TOOIE_GEOMETRY_SORT_BONE) {
        mlMtxPop();
    }
    func_800EFB24(D_8012CED0, D_8012CEF0, D_8012CEE0);
    func_800EF3DC(D_8012CEE0, D_8012CE98);

    f32 term0 = D_8012CED0[0] * D_8012CEE0[0];
    f32 term1 = D_8012CED0[1] * D_8012CEE0[1];
    f32 term2 = D_8012CED0[2] * D_8012CEE0[2];
    f32 partial_sum = term0 + term1;
    f32 dot = partial_sum + term2;
    f32 distance = -dot;

    tooie_bk_sort_onesided((u32)node);
    if (sort->flags & TOOIE_GEOMETRY_SORT_ONE_SIDED) {
        s32 child_b_offset = 0;

        if (distance >= 0.0f) {
            child_b_offset = sort->child_b_offset;
        }
        D_8012CEC8 = distance;
        if (child_b_offset != 0) {
            /* The original returned after this child. The selected join below still runs. */
            func_800DE2A4(buffers, tooie_geometry_relative(node, child_b_offset));
        } else if (distance < 0.0f) {
            s16 child_a_offset = sort->child_a_offset;
            if (child_a_offset != 0) {
                func_800DE2A4(buffers, tooie_geometry_relative(node, child_a_offset));
            }
        }
    } else {
        D_8012CEC8 = distance;
        if (distance >= 0.0f) {
            reversed = 0;
        } else {
            reversed = 1;   /* negative or NaN: the original ran child B, then child A */
        }
    }

    /* Common join on every path: stable A-then-B construction. The helper returns at once for a
     * node that is still one-sided. */
    tooie_bk_sort_children((u32)buffers, (u32)node, reversed);
}

TOOIE_SORT_OWNER void func_800DCB58(SiloBuffers *buffers, void *node)
{
    struct TooieGeometrySort *sort = node;
    u32 reversed = 0;

    func_800DC580(D_8012CF10, sort->first_point);
    func_800DC580(D_8012CF20, sort->second_point);
    func_800EFB24(D_8012CF00, D_8012CF20, D_8012CF10);
    func_800EF3DC(D_8012CF10, D_8012CE98);

    f32 term0 = D_8012CF00[0] * D_8012CF10[0];
    f32 term1 = D_8012CF00[1] * D_8012CF10[1];
    f32 term2 = D_8012CF00[2] * D_8012CF10[2];
    f32 partial_sum = term0 + term1;
    f32 dot = partial_sum + term2;
    f32 distance = -dot;

    tooie_bk_sort_onesided((u32)node);
    if (sort->flags & TOOIE_GEOMETRY_SORT_ONE_SIDED) {
        s32 child_b_offset = 0;

        if (distance >= 0.0f) {
            child_b_offset = sort->child_b_offset;
        }
        D_8012CEFC = distance;
        if (child_b_offset != 0) {
            /* The original returned after this child. The selected join below still runs. */
            func_800DE2A4(buffers, tooie_geometry_relative(node, child_b_offset));
        } else if (distance < 0.0f) {
            s16 child_a_offset = sort->child_a_offset;
            if (child_a_offset != 0) {
                func_800DE2A4(buffers, tooie_geometry_relative(node, child_a_offset));
            }
        }
    } else {
        D_8012CEFC = distance;
        if (distance >= 0.0f) {
            reversed = 0;
        } else {
            reversed = 1;   /* negative or NaN: the original ran child B, then child A */
        }
    }

    /* Common join on every path: stable A-then-B construction. The helper returns at once for a
     * node that is still one-sided. */
    tooie_bk_sort_children((u32)buffers, (u32)node, reversed);
}

TOOIE_SORT_OWNER void func_800DCD10(SiloBuffers *buffers, void *node)
{
    struct TooieGeometrySort *sort = node;
    u32 reversed = 0;

    func_800DC5BC(D_8012CF40, sort->first_point);
    func_800DC5BC(D_8012CF50, sort->second_point);
    func_800EFB24(D_8012CF30, D_8012CF50, D_8012CF40);
    func_800EF3DC(D_8012CF40, D_8012CE98);

    f32 term0 = D_8012CF30[0] * D_8012CF40[0];
    f32 term1 = D_8012CF30[1] * D_8012CF40[1];
    f32 term2 = D_8012CF30[2] * D_8012CF40[2];
    f32 partial_sum = term0 + term1;
    f32 dot = partial_sum + term2;
    f32 distance = -dot;

    tooie_bk_sort_onesided((u32)node);
    if (sort->flags & TOOIE_GEOMETRY_SORT_ONE_SIDED) {
        s32 child_b_offset = 0;

        if (distance >= 0.0f) {
            child_b_offset = sort->child_b_offset;
        }
        D_8012CF2C = distance;
        if (child_b_offset != 0) {
            /* The original returned after this child. The selected join below still runs. */
            func_800DE2A4(buffers, tooie_geometry_relative(node, child_b_offset));
        } else if (distance < 0.0f) {
            s16 child_a_offset = sort->child_a_offset;
            if (child_a_offset != 0) {
                func_800DE2A4(buffers, tooie_geometry_relative(node, child_a_offset));
            }
        }
    } else {
        D_8012CF2C = distance;
        if (distance >= 0.0f) {
            reversed = 0;
        } else {
            reversed = 1;   /* negative or NaN: the original ran child B, then child A */
        }
    }

    /* Common join on every path: stable A-then-B construction. The helper returns at once for a
     * node that is still one-sided. */
    tooie_bk_sort_children((u32)buffers, (u32)node, reversed);
}

#endif
