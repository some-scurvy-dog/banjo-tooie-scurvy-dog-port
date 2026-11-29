/* Selected BK graph LOD and box/sphere cull owners.
 * Source: pinned A7 7f7beddac98802b2a9002eeb2fdaf06b0f219890 src/core2/1EB5E70.c, functions
 * func_800DD214, func_800DD2E8, func_800DD37C, func_800DDC28, func_800DDD14, func_800DDDC4,
 * func_800DDF14 and func_800DDFA0. Every original transform, distance and predicate call still runs.
 * The existing guest helpers then supply the selected result (BK lod_patches and culling_patches
 * intent): tooie_bk_lod_distance replaces the squared distance, tooie_bk_bbox_visible the predicate. */
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE required
#endif
#if TOOIE_BK_PIPELINE
#include "model_cull_lod.h"

#define TOOIE_CULL_LOD_OWNER __attribute__((noinline, section(".recomp_force_patch")))

/* tooie_bk_lod_distance returns IEEE-754 f32 bits (0x451C4000: 2500.0f, distance 50 squared). */
union TooieLodDistanceBits {
    u32 bits;
    f32 value;
};
_Static_assert(sizeof(union TooieLodDistanceBits) == 4, "f32 bit carrier");

static inline f32 tooie_lod_distance_from_bits(u32 bits)
{
    union TooieLodDistanceBits distance;

    distance.bits = bits;
    return distance.value;
}

/* ---- Graph LOD ---- */

TOOIE_CULL_LOD_OWNER void func_800DD214(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryLod *lod = node;
    void *child;
    u32 distance_bits;
    f32 distance;
    f32 minimum;
    f32 minimum_squared;
    f32 maximum;
    f32 maximum_squared;

    if (lod->child_offset == 0) {
        return;
    }
    if (D_8012CA38.requested != 0) {
        /* Ordinal override: count this node and draw only the requested ordinal; no distance path. */
        D_8012CA38.running = (s16)(D_8012CA38.running + 1);
        if (D_8012CA38.requested == D_8012CA38.running) {
            child = tooie_geometry_relative(node, lod->child_offset);
            func_800DE2A4(buffers, child);
        }
    } else {
        func_800193C4(D_8012CF60, lod->point);
        /* The original distance call keeps its effects; the selected distance replaces its result. */
        func_800EEB40(D_8012CF60, D_8012CE98);
        distance_bits = tooie_bk_lod_distance();
        distance = tooie_lod_distance_from_bits(distance_bits);
        minimum = lod->minimum;
        minimum_squared = minimum * minimum;
        if (minimum_squared < distance) {
            maximum = lod->maximum;
            maximum_squared = maximum * maximum;
            if (distance <= maximum_squared) {
                child = tooie_geometry_relative(node, lod->child_offset);
                func_800DE2A4(buffers, child);
            }
        }
    }
}

TOOIE_CULL_LOD_OWNER void func_800DD2E8(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryLod *lod = node;
    void *child;
    u32 distance_bits;
    f32 distance;
    f32 minimum;
    f32 minimum_squared;
    f32 maximum;
    f32 maximum_squared;

    if (lod->child_offset == 0) {
        return;
    }
    func_800DC580(D_8012CF70, lod->point);
    /* The original distance call keeps its effects; the selected distance replaces its result. */
    func_800EEB40(D_8012CF70, D_8012CE98);
    distance_bits = tooie_bk_lod_distance();
    distance = tooie_lod_distance_from_bits(distance_bits);
    minimum = lod->minimum;
    minimum_squared = minimum * minimum;
    if (minimum_squared < distance) {
        maximum = lod->maximum;
        maximum_squared = maximum * maximum;
        if (distance <= maximum_squared) {
            child = tooie_geometry_relative(node, lod->child_offset);
            func_800DE2A4(buffers, child);
        }
    }
}

TOOIE_CULL_LOD_OWNER void func_800DD37C(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryLod *lod = node;
    void *child;
    u32 distance_bits;
    f32 distance;
    f32 minimum;
    f32 minimum_squared;
    f32 maximum;
    f32 maximum_squared;

    if (lod->child_offset == 0) {
        return;
    }
    func_800DC5BC(D_8012CF80, lod->point);
    /* The original distance call keeps its effects; the selected distance replaces its result. */
    func_800EEB40(D_8012CF80, D_8012CE98);
    distance_bits = tooie_bk_lod_distance();
    distance = tooie_lod_distance_from_bits(distance_bits);
    minimum = lod->minimum;
    minimum_squared = minimum * minimum;
    if (minimum_squared < distance) {
        maximum = lod->maximum;
        maximum_squared = maximum * maximum;
        if (distance <= maximum_squared) {
            child = tooie_geometry_relative(node, lod->child_offset);
            func_800DE2A4(buffers, child);
        }
    }
}

/* ---- Bounding-box cull: a zero child at entry skips all work ---- */

TOOIE_CULL_LOD_OWNER void func_800DDC28(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryCullBox *box = node;
    struct TooieModelRenderContext *context = tooie_model_context();
    f32 minimum[3];
    f32 maximum[3];
    u32 visible;
    void *child;

    if (box->child_offset == 0) {
        return;
    }
    minimum[0] = (f32)box->minimum[0] * context->scale;
    maximum[0] = (f32)box->maximum[0] * context->scale;
    minimum[1] = (f32)box->minimum[1] * context->scale;
    maximum[1] = (f32)box->maximum[1] * context->scale;
    minimum[2] = (f32)box->minimum[2] * context->scale;
    maximum[2] = (f32)box->maximum[2] * context->scale;
    /* The original predicate keeps its effects; the selected visibility replaces its result. */
    func_800E3D0C(minimum, maximum);
    visible = tooie_bk_bbox_visible();
    if (visible != 0) {
        child = tooie_geometry_relative(node, box->child_offset);
        func_800DE2A4(buffers, child);
    }
}

TOOIE_CULL_LOD_OWNER void func_800DDD14(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryCullBox *box = node;
    struct TooieModelRenderContext *context = tooie_model_context();
    f32 minimum[3];
    f32 maximum[3];
    u32 visible;
    void *child;

    if (box->child_offset == 0) {
        return;
    }
    func_800EE88C(minimum, box->minimum);
    func_800EE88C(maximum, box->maximum);
    func_800EF334(minimum, context->scale);
    func_800EF334(maximum, context->scale);
    func_800EF04C(minimum, context->position);
    func_800EF04C(maximum, context->position);
    /* The original predicate keeps its effects; the selected visibility replaces its result. */
    func_800E3D0C(minimum, maximum);
    visible = tooie_bk_bbox_visible();
    if (visible != 0) {
        child = tooie_geometry_relative(node, box->child_offset);
        func_800DE2A4(buffers, child);
    }
}

/* ---- Bounding-sphere cull: the predicate always runs; the child test follows visibility ---- */

TOOIE_CULL_LOD_OWNER void func_800DDDC4(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryCullSphere *sphere = node;
    struct TooieModelRenderContext *context = tooie_model_context();
    f32 center[3];
    f32 radius;
    void *animation;
    void *bone_matrix;
    u32 visible;
    s16 child_offset;
    void *child;

    if (sphere->bone_index == -1) {
        func_800EE88C(center, sphere->center);
        func_800EF334(center, context->scale);
        radius = (f32)sphere->radius * context->scale;
    } else {
        /* Transformed route: the radius is scaled first; the center goes through the current
         * matrix (with the bone matrix pushed when animated) and is not scaled. */
        func_800EE88C(center, sphere->center);
        radius = (f32)sphere->radius * context->scale;
        animation = context->animation;
        if (animation != NULL) {
            bone_matrix = func_800ADE2C(animation, sphere->bone_index);
            func_80019AA0(D_8012CE58, bone_matrix);
            func_80019224(center, center);
            mlMtxPop();
        } else {
            func_80019224(center, center);
        }
    }
    /* The original predicate keeps its effects; the selected visibility replaces its result. */
    func_800E3E8C(center, radius);
    visible = tooie_bk_bbox_visible();
    if (visible != 0) {
        child_offset = sphere->child_offset;
        if (child_offset != 0) {
            child = tooie_geometry_relative(node, child_offset);
            func_800DE2A4(buffers, child);
        }
    }
}

TOOIE_CULL_LOD_OWNER void func_800DDF14(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryCullSphere *sphere = node;
    struct TooieModelRenderContext *context = tooie_model_context();
    f32 center[3];
    f32 radius;
    u32 visible;
    s16 child_offset;
    void *child;

    func_800EE88C(center, sphere->center);
    func_800EF334(center, context->scale);
    radius = (f32)sphere->radius * context->scale;
    /* The original predicate keeps its effects; the selected visibility replaces its result. */
    func_800E3E8C(center, radius);
    visible = tooie_bk_bbox_visible();
    if (visible != 0) {
        child_offset = sphere->child_offset;
        if (child_offset != 0) {
            child = tooie_geometry_relative(node, child_offset);
            func_800DE2A4(buffers, child);
        }
    }
}

TOOIE_CULL_LOD_OWNER void func_800DDFA0(SiloBuffers *buffers, void *node)
{
    struct TooieGeometryCullSphere *sphere = node;
    struct TooieModelRenderContext *context = tooie_model_context();
    f32 center[3];
    f32 radius;
    u32 visible;
    s16 child_offset;
    void *child;

    func_800EE88C(center, sphere->center);
    func_800EF334(center, context->scale);
    func_800EF04C(center, context->position);
    radius = (f32)sphere->radius * context->scale;
    /* The original predicate keeps its effects; the selected visibility replaces its result. */
    func_800E3E8C(center, radius);
    visible = tooie_bk_bbox_visible();
    if (visible != 0) {
        child_offset = sphere->child_offset;
        if (child_offset != 0) {
            child = tooie_geometry_relative(node, child_offset);
            func_800DE2A4(buffers, child);
        }
    }
}

#endif
