/* Whole projected-shadow producer and light lifetime owners for the selected BK pipeline
 * (pinned A7 src/core2/1E7F6A0.c and src/core2/1EA1DA0.c at 7f7beddac98802b2a9002eeb2fdaf06b0f219890).
 *
 * The original algorithms are kept unchanged for normal inputs:
 *  - A5DB0: blob height scale and ground placement.
 *  - A6250: oblique projection, model transfer, offscreen fill pass, body and optional backpack draws,
 *    and the eight-corner screen bounds.
 *  - A5EC4: CI8 strip compositor. Selected invalid-input difference: a nonzero width that rounds to 0
 *    (e.g. -1 or 65521) with a nonzero height now terminates via an explicit trap before any command,
 *    mode helper or cursor publication; the original partial words and trap code are not reproduced.
 *  - A69F0: routing and completion byte.
 *  - A6B24: at most two local lights, or the fallback.
 *  - C8A98, C90AC, C90D0, C90F4: light allocator and vector lifetime services.
 *
 * Selected change: the existing guest helpers are called lexically at the original seams instead of
 * through register/stack hooks.
 *  - Each A5DB0/A6250 invocation owns one local activation token. Its address is the opaque nonzero
 *    key for begin/end and, in A6250, for the rectangle correction. The token lives for the whole
 *    invocation, so simultaneous invocations have distinct keys. The value is not an owner identity
 *    or history key.
 *  - The attachment end follows the backpack predicate (original A66C4), so the drawn and the
 *    skipped attachment both reach it.
 *  - A6250 has one completion join (original A69DC). The shallow-angle refusal, a failed corner
 *    projection and the compositor return all reach it.
 *  - A5EC4 replaces its cursor with the mode helpers' results at A5F84 and A6180.
 *  - A6B24 records the route immediately before each A69F0 call.
 *  - C8A98 and the three lifetime services report light events.
 * Route slots, births, branch continuity, scope restoration and full-frame correction stay inside the
 * existing helpers. */
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error TOOIE_BK_PIPELINE must be defined as 0 or 1
#endif

#if TOOIE_BK_PIPELINE
#include "shadow_producer.h"

#define TOOIE_SHADOW_OWNER __attribute__((noinline, section(".recomp_force_patch")))

/* One fresh read of the receiver's +0x76 owner word per use, as at each original call site. */
static inline __attribute__((always_inline)) u32 shadow_owner_slot(ShadowReceiver *receiver)
{
    return (u32)receiver->owner >> 7;
}

TOOIE_SHADOW_OWNER void func_800A5DB0(ShadowReceiver *receiver)
{
    u32 activation;
    u32 key = (u32)&activation;
    f32 ground_point[3];
    f32 rotation[3];
    f32 draw_scale;
    f32 ground;
    f32 ground_normal[3];
    f32 height_scale;
    void *model;

    func_800EE7F8(ground_point, receiver->position);
    ground = receiver->ground_height;
    height_scale = func_800F10B4(ground_point[1] - ground, 0.0f, 300.0f, 0.43f, 0.28f);
    draw_scale = func_800F554C(shadow_owner_slot(receiver));
    draw_scale *= height_scale * receiver->scale;
    ground_point[1] = ground;
    func_800F5680(shadow_owner_slot(receiver), ground_normal);
    func_800F1988(ground_normal, &receiver->rotation_x, &receiver->rotation_y);
    rotation[0] = receiver->rotation_x;
    rotation[1] = receiver->rotation_y;
    rotation[2] = 0.0f;
    func_800EF334(ground_normal, 0.0f);
    func_800EE780(receiver->position, ground_point, ground_normal);
    func_800DF830(3);
    model = func_800D674C(0x637);

    tooie_bk_shadow_begin((u32)receiver, key, TOOIE_SHADOW_SEAM_BLOB);
    func_800DE448(receiver->position, rotation, draw_scale, NULL, model);
    tooie_bk_shadow_end(key);
}

TOOIE_SHADOW_OWNER void func_800A5EC4(Gfx **gfx, void *image, s32 x, s32 y, s32 width, s32 height, s32 alpha)
{
    Gfx *cursor = *gfx;
    s32 strip_height;
    s32 bottom;

    if (width == 0) {
        return;
    }
    width = (s32)(((u32)width + 15u) & 0xFFF0u);
    if (height == 0) {
        return;
    }
    /* A nonzero width can round to 0: fail here, before the divide and every compositor effect. */
    if (width == 0) {
        __builtin_trap();
    }
    strip_height = 4096 / width;

    /* Display-list words are the original address - 0x80000000. */
    gSPDisplayList(cursor++, (u32)D_8011A2F8 - 0x80000000u);
    gDPSetBlendColor(cursor++, 0, 0, 0, 1);
    /* A5F84 */
    cursor = (Gfx *)tooie_shadow_mode_begin((u32)cursor);
    gDPSetPrimColor(cursor++, 0, 0, 0, 0, 0, (alpha << 7) / 255);
    bottom = y + height;
    gDPSetTextureImage(cursor++, G_IM_FMT_CI, G_IM_SIZ_8b, 304, osVirtualToPhysical(image));
    gDPSetTile(cursor++, G_IM_FMT_CI, G_IM_SIZ_8b, (width + 7) >> 3, 0, G_TX_LOADTILE, 0,
               G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);
    gDPSetTile(cursor++, G_IM_FMT_CI, G_IM_SIZ_8b, (width + 7) >> 3, 0, G_TX_RENDERTILE, 0,
               G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD);

    for (; y < bottom; y += strip_height) {
        if (bottom - y < strip_height) {
            strip_height = bottom - y;
        }
        gDPLoadSync(cursor++);
        gDPLoadTile(cursor++, G_TX_LOADTILE, x << 2, y << 2,
                    (x + width - 1) << 2, (y + strip_height - 1) << 2);
        gDPSetTileSize(cursor++, G_TX_RENDERTILE, x << 2, y << 2,
                       (x + width - 1) << 2, (y + strip_height - 1) << 2);
        /* Three commands, each advancing the cursor: TEXRECT, RDPHALF_1 (s, t), RDPHALF_2 (dsdx, dtdy = 1.0). */
        gSPTextureRectangle(cursor++, x * 4, y * 4, (x + width) * 4, (y + strip_height) * 4,
                            G_TX_RENDERTILE, x << 5, y << 5, 0x400, 0x400);
    }
    /* A6180 */
    cursor = (Gfx *)tooie_shadow_mode_end((u32)cursor);
    gSPDisplayList(cursor++, (u32)D_8011A350 - 0x80000000u);
    *gfx = cursor;
}

TOOIE_SHADOW_OWNER void func_800A6250(ShadowReceiver *receiver, f32 *origin, f32 *surface_normal,
                                       f32 *light_direction, s32 alpha)
{
    u32 activation;
    u32 key = (u32)&activation;
    f32 projection[4][4];
    f32 orientation[4][4];
    union { f32 matrix[4][4]; u64 alignment; } limit_rotation;
    s32 player;
    s32 preload_request;
    s32 preloaded;
    void *requested_model;
    void *current_model;
    f32 dot;
    f32 inverse_dot;
    f32 limit_angle;
    f32 limit_axis[3];
    void **transfer;
    void *current_data;
    void *requested_data;
    f32 body_scale;
    f32 backpack_scale;
    void *backpack_model;
    Gfx **fill_gfx;
    Gfx **composite_gfx;
    f32 corners[8][3];
    f32 screen[8][2];
    f32 model_radius;
    f32 radius;
    f32 value;
    f32 min[2];
    f32 max[2];
    s32 pixel_min[2];
    s32 pixel_max[2];
    s32 x_side, y_side, z_side, corner, i;
    s32 visible;
    void *framebuffer;
    s32 rect_x, rect_y, rect_width, rect_height;
    u32 *rectangle;

    player = func_800F53D0(shadow_owner_slot(receiver));
    preload_request = func_800F5410(shadow_owner_slot(receiver));
    requested_model = func_800D674C(_bapreload_entrypoint_1(preload_request, &preloaded));
    current_model = func_80092B04(player, 0);
    func_800F274C(projection);
    dot = func_800EEAA4(light_direction, surface_normal);
    /* Reject the degenerate/back-facing direction and limit shallow angles. */
    if (dot < 0.01f) {
        goto complete;
    }
    if (dot < 0.4f) {
        limit_angle = func_80013A7C(0.4f);
        func_800EE97C(limit_axis, surface_normal, light_direction);
        func_800F254C(limit_rotation.matrix, limit_axis, limit_angle);
        func_800F23D0(limit_rotation.matrix, light_direction, surface_normal);
        dot = func_800EEAA4(light_direction, surface_normal);
    }
    /* Oblique projection: subtract the scaled outer product from identity.
     * Preserve the operand order used by the engine's matrix convention. */
    inverse_dot = 1.0f / dot;
    projection[0][0] = 1.0f - surface_normal[0] * light_direction[0] * inverse_dot;
    projection[0][1] = -surface_normal[0] * light_direction[1] * inverse_dot;
    projection[0][2] = -surface_normal[0] * light_direction[2] * inverse_dot;
    projection[1][0] = -surface_normal[1] * light_direction[0] * inverse_dot;
    projection[1][1] = 1.0f - surface_normal[1] * light_direction[1] * inverse_dot;
    projection[1][2] = -surface_normal[1] * light_direction[2] * inverse_dot;
    projection[2][0] = -surface_normal[2] * light_direction[0] * inverse_dot;
    projection[2][1] = -surface_normal[2] * light_direction[1] * inverse_dot;
    projection[2][2] = 1.0f - surface_normal[2] * light_direction[2] * inverse_dot;
    func_80019CD4();
    mlMtxRotYaw(func_80092BE8(player));
    mlMtxRotPitch(func_8009BFCC(player));
    mlMtxRotRoll(baroll_get(player));
    mlMtxGet(orientation);
    func_800F27D4(orientation, projection, projection);

    /* Select or transfer render data when the requested model is not current. */
    if (requested_model != current_model) {
        if (preloaded) {
            func_800DF41C(func_8008CA74(player));
        } else {
            transfer = func_800DF330();
            current_data = func_800B27E0(current_model);
            requested_data = func_800B27E0(requested_model);
            if (*transfer) {
                func_800AE708(func_80092E80(player), current_data, transfer, requested_data);
                func_800DF72C(*transfer);
            }
        }
    } else {
        func_800DF72C(func_80092E80(player));
    }
    func_800A06E8(player);
    func_800DF540(projection);
    func_800A61D4();

    /* Synchronize, select the offscreen image, and configure its fill pass: seven commands, each
     * rereading and advancing the original cursor word. The color image word is the original
     * framebuffer address + 0x80000000. */
    fill_gfx = func_800A7180();
    gDPPipeSync((*fill_gfx)++);
    gDPSetColorImage((*fill_gfx)++, G_IM_FMT_CI, G_IM_SIZ_8b, 304, (u32)func_8001575C() + 0x80000000u);
    gDPPipelineMode((*fill_gfx)++, G_PM_NPRIMITIVE);
    gDPSetCycleType((*fill_gfx)++, G_CYC_FILL);
    gDPSetFillColor((*fill_gfx)++, 0xFFFEFFFE);
    gDPSetRenderMode((*fill_gfx)++, G_RM_NOOP, G_RM_NOOP2);
    gDPFillRectangle((*fill_gfx)++, 0, 0, 303, 227);

    body_scale = func_80092BDC(player);
    tooie_bk_shadow_begin((u32)receiver, key, TOOIE_SHADOW_SEAM_BODY);
    func_800DE448(origin, NULL, body_scale, NULL, requested_model);
    tooie_bk_shadow_end(key);

    /* Render the optional backpack through the same projection. */
    if (func_80092738(player)) {
        _babackpack_entrypoint_2(player);
        func_800DF540(projection);
        func_800A61D4();
        backpack_scale = _babackpack_get_scale(player);
        backpack_model = _babackpack_entrypoint_1(player);
        tooie_bk_shadow_begin((u32)receiver, key, TOOIE_SHADOW_SEAM_ATTACHMENT);
        func_800DE448(origin, NULL, backpack_scale, NULL, backpack_model);
    }
    /* A66C4 */
    tooie_bk_shadow_end(key);

    composite_gfx = func_800A7180();
    gDPPipeSync((*composite_gfx)++);
    func_800E7CF4(composite_gfx);

    /* Build eight model-bound corners: x/z span +/-radius, y spans 0..radius. */
    model_radius = func_800B2354(func_800B2840(requested_model));
    radius = model_radius * func_80092BDC(player);
    for (x_side = 0; x_side < 2; x_side++) {
        for (y_side = 0; y_side < 2; y_side++) {
            for (z_side = 0; z_side < 2; z_side++) {
                corner = x_side * 4 + y_side * 2 + z_side;
                corners[corner][0] = (x_side ? -1.0f : 1.0f) * radius;
                corners[corner][1] = (y_side ? 0.0f : 1.0f) * radius;
                corners[corner][2] = (z_side ? -1.0f : 1.0f) * radius;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        func_800F23D0(projection, corners[i], corners[i]);
        func_800EF04C(corners[i], origin);
    }
    for (i = 0; i < 8; i++) {
        /* Abort if any corner cannot supply a valid projected screen point. */
        func_800E4190(corners[i], screen[i], &visible);
        if (!visible) {
            goto complete;
        }
    }

    /* Bound the projected corners, clip to 304x228, then truncate to pixels. */
    max[0] = screen[0][0];
    min[0] = max[0];
    max[1] = screen[0][1];
    min[1] = max[1];
    for (i = 1; i < 8; i++) {
        value = screen[i][0];
        if (value < min[0]) {
            min[0] = value;
        } else if (max[0] < value) {
            max[0] = value;
        }
        value = screen[i][1];
        if (value < min[1]) {
            min[1] = value;
        } else if (max[1] < value) {
            max[1] = value;
        }
    }
    if (min[0] < 0.0f) {
        min[0] = 0.0f;
    }
    if (min[0] > 304.0f) {
        min[0] = 304.0f;
    }
    if (max[0] < 0.0f) {
        max[0] = 0.0f;
    }
    if (max[0] > 304.0f) {
        max[0] = 304.0f;
    }
    if (min[1] < 0.0f) {
        min[1] = 0.0f;
    }
    if (min[1] > 228.0f) {
        min[1] = 228.0f;
    }
    if (max[1] < 0.0f) {
        max[1] = 0.0f;
    }
    if (max[1] > 228.0f) {
        max[1] = 228.0f;
    }
    pixel_min[0] = min[0];
    pixel_min[1] = min[1];
    pixel_max[0] = max[0];
    pixel_max[1] = max[1];

    /* Submit the resulting rectangle; the last two dimensions are extents. Only the original cursor
     * slot takes the existing full-frame correction, keyed by this activation. */
    framebuffer = func_8001575C();
    rect_x = pixel_min[0];
    rect_y = pixel_min[1];
    rect_width = pixel_max[0] - pixel_min[0];
    rect_height = pixel_max[1] - pixel_min[1];
    if (composite_gfx == &D_80127658) {
        rectangle = tooie_shadow_rectangle_args(key, (u32)rect_x, (u32)rect_y, (u32)rect_width, (u32)rect_height);
        rect_x = (s32)rectangle[0];
        rect_y = (s32)rectangle[1];
        rect_width = (s32)rectangle[2];
        rect_height = (s32)rectangle[3];
    }
    func_800A5EC4(composite_gfx, framebuffer, rect_x, rect_y, rect_width, rect_height, alpha);

complete:
    /* A69DC: every exit of this activation. The helper receives the current original cursor word. */
    tooie_shadow_complete((u32)D_80127658);
}

TOOIE_SHADOW_OWNER s32 func_800A69F0(ShadowReceiver *receiver, f32 *origin, f32 *direction, s32 alpha)
{
    f32 surface_normal[3];
    f32 ground;
    f32 ray_start[3];

    func_800EE7F8(origin, receiver->position);
    ground = receiver->ground_height;
    if (mlAbsF(origin[1] - ground) < 0.1f || 0.99f < direction[1]) {
        func_800F5680(shadow_owner_slot(receiver), surface_normal);
        origin[1] = ground;
        func_800A6250(receiver, origin, surface_normal, direction, alpha);
    } else {
        func_800EE7F8(ray_start, origin);
        func_800EF174(origin, direction, 0xC4FA0000u);
        if (func_800C6A7C(ray_start, origin, surface_normal, 0x20020) == 0) {
            /* Collision miss: nothing projected, the completion byte stays untouched. */
            return 1;
        }
        func_800A6250(receiver, origin, surface_normal, direction, alpha);
    }
    receiver->shadow_flags |= TOOIE_SHADOW_RECEIVER_COMPLETED;
    return 1;
}

TOOIE_SHADOW_OWNER void func_800A6B24(ShadowReceiver *receiver)
{
    s32 light;
    s32 accepted;
    f32 center[3];
    f32 shadow_radius;
    f32 distance;
    f32 negative_inverse;
    f32 fade;
    f32 direction[3];
    f32 light_position[3];
    f32 light_falloff[3];
    s32 alpha;
    f32 fallback_origin[3];
    f32 fallback_direction[3];

    if (receiver->position[1] - receiver->ground_height > 2000.0f) {
        return;
    }
    shadow_radius = func_800F5BC4(shadow_owner_slot(receiver), center);
    func_800EF04C(center, receiver->position);
    accepted = 0;
    /* Light handles are one-based record indices, never host pointers. */
    for (light = func_800C8760(0, 1); light && accepted < 2; light = func_800C878C(light, 0, 1)) {
        alpha = 255;
        if (func_800C89A8(light) & 8) {
            continue;
        }
        func_800C8800(light, light_position);
        func_800C8898(light, light_falloff);
        func_800EFB24(direction, light_position, center);
        distance = sqrtf(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
        if (distance == 0.0f || distance >= light_falloff[1] + shadow_radius) {
            continue;
        }
        negative_inverse = -1.0f / distance;
        direction[0] *= negative_inverse;
        direction[2] *= negative_inverse;
        direction[1] *= -negative_inverse;
        direction[0] = -direction[0];
        direction[2] = -direction[2];
        distance -= shadow_radius;
        if (distance > light_falloff[0]) {
            fade = 1.0f - (distance - light_falloff[0]) * light_falloff[2];
            alpha = 255.0f * fade;
        }
        tooie_bk_shadow_route(1u, (u32)light);
        func_800A69F0(receiver, light_position, direction, alpha);
        accepted++;
    }
    if (!accepted) {
        func_800EFD24(fallback_origin);
        func_800EFA4C(fallback_direction, 0.0f, 1.0f, 0.0f);
        tooie_bk_shadow_route(0u, 0u);
        func_800A69F0(receiver, fallback_origin, fallback_direction, 255);
    }
}

TOOIE_SHADOW_OWNER s32 func_800C8A98(void)
{
    ShadowLightRecord *begin;
    ShadowLightRecord *end;
    ShadowLightRecord *light;
    s32 handle;

    begin = vector_begin(D_8012AB00);
    end = vector_end(D_8012AB00);
    for (light = begin; light < end; light++) {
        if (!light->flags) {
            break;
        }
    }
    if (light == end) {
        light = vector_push_back(&D_8012AB00);
    }
    handle = vector_index_of(D_8012AB00, light) + 1;
    light->flags = 0xB;
    light->state = 1;
    light->state_changed = 1;
    light->byte_14 = 0;
    light->state_cleared = 0;
    light->byte_19 = 0;
    func_800C8CB8(handle, D_8011A9CC);
    func_800C8D4C(handle, D_8011A9D8);
    func_800C8E84(handle, D_8011A9E0);
    /* Original C8B78 return seam (reuse and append): the returned handle begins a light lifetime. */
    if (handle > 0) {
        tooie_bk_shadow_light_event((u32)handle);
    }
    return handle;
}

/* Vector init, free and the loader's free+init each end every light lifetime before the original
 * service runs. Defragmentation (func_800C9074) preserves handles and is not an event. */
TOOIE_SHADOW_OWNER void func_800C90AC(void)
{
    tooie_bk_shadow_light_event(0u);
    _gclightsDll_entrypoint_0(&D_8012AB00);
}

TOOIE_SHADOW_OWNER void func_800C90D0(void)
{
    tooie_bk_shadow_light_event(0u);
    _gclightsDll_entrypoint_1(&D_8012AB00);
}

TOOIE_SHADOW_OWNER s32 func_800C90F4(s32 argument)
{
    tooie_bk_shadow_light_event(0u);
    return _gclightsDll_entrypoint_2(&D_8012AB00, argument);
}

#endif
