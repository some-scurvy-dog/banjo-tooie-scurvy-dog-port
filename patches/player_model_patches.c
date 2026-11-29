/* Whole player model draw and resource-tier operation: complete func_80092444, func_80093F30,
 * func_80093FD4, func_80094070, func_800941C8 and func_800942D0 from public A7
 * src/core2/1E6B900.c at 7f7beddac98802b2a9002eeb2fdaf06b0f219890. The existing guest
 * player-distance/tier decisions and the sequential attachment bracket are called lexically;
 * every original resource, camera, heap, animation, alternate-draw and backpack service is
 * called unchanged. */
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE required
#endif

#include "player_model_layout.h"
#include "demo_render.h"

#if TOOIE_BK_PIPELINE

#define PLAYER_MODEL_PROVIDER __attribute__((noinline, section(".recomp_force_patch")))

/* Existing guest policy helpers (bk_pipeline.c tail, bk_attach.inc), unchanged. */
extern u32 tooie_bk_player_lod_tier(u32 player, u32 tier);
extern u32 tooie_bk_player_lod_distance(u32 player, u32 distance);
extern void tooie_bk_attachment_begin(u32 player);
extern void tooie_bk_attachment_end(void);

/* Original tables, external storage. Zero-sized symbols give identity only, not index bounds. */
extern PlayerModelDistanceRow D_80117DD0[];
extern PlayerModelTierWordRow D_80117DD4[];
extern PlayerModelTierWordRow D_80117DD8[];
extern PlayerModelTierWordRow D_80117DDC[];
extern PlayerModelMapTierRow D_80117DF0[];

/* Original resource, heap and timer services. */
extern s32 func_8009EA2C(void);
extern s32 func_800EA05C(void);
extern s32 func_80093F7C(PlayerModelPlayerView *player, s32 arg1);
extern s32 func_800D90A4(f32 *timer);
extern void func_800E3980(f32 *camera_position);
extern f32 func_800EEAD4(f32 *position, f32 *camera_position);
extern void func_800E4BB8(s32 resource);
extern s32 func_800E488C(s32 resource);
extern void func_8001BDAC(s32 *heap_free, s32 arg1);
extern void func_800D70F8(s32 resource, s32 arg1);
extern void func_800D6CEC(s32 resource);
extern s32 func_80100E18(s16 animation_handle);
extern s32 func_800B26F0(s32 resolved_model);
extern s32 func_800A25D0(PlayerModelPlayerView *player);
extern s32 func_80100D24(s32 resolved_model, s32 resource, s32 model_ready, s32 a25d0_word, s32 arg4, s32 arg5);

/* Original draw, camera, animation and backpack services. */
extern void func_80093AB8(PlayerModelPlayerView *player, s32 arg1);
extern s32 func_800A89F8(void);
extern s32 func_800A4C68(PlayerModelPlayerView *player);
extern s32 func_800A7108(s32 service, f32 value);
extern void func_800A7130(s32 service, s32 value);
extern void func_8009216C(PlayerModelPlayerView *player, f32 *position, f32 *rotation);
extern void func_800EE7F8(f32 *dst, f32 *src);
extern void func_800EF04C(f32 *dst, f32 *src);
extern s32 func_800E3E8C(f32 *position, f32 radius);
extern s32 func_800A9CAC(void);
extern void *func_80092B04(PlayerModelPlayerView *player, s32 arg1);
extern void func_8008CA98(PlayerModelPlayerView *player);
extern void *func_800B27E0(void *model);
extern void *baanim_getAnimCtrlPtr(PlayerModelPlayerView *player);
extern void *func_8008AEDC(void *anim_ctrl);
extern void func_8008C200(s32 pose_handle, void *b27e0_result, void *aedc_result);
extern void func_800A06E8(PlayerModelPlayerView *player);
extern void func_800EFA4C(f32 *dst, f32 x, f32 y, f32 z);
extern void func_800DF4CC(f32 *transform);
extern void *func_80100A74(s16 animation_handle, s32 arg1);
extern void func_800DF818(void *animation_data);
extern void *func_800AE080(s16 pose_handle);
extern void func_800DF72C(void *pose_source);
extern void func_80092234(PlayerModelPlayerView *player);
extern void func_800DF47C(void (*callback)(PlayerModelPlayerView *), PlayerModelPlayerView *player);
extern void func_800923A8(PlayerModelPlayerView *player, s32 mode);
extern void *func_80100AC4(s16 animation_handle);
extern void func_800DF720(void *animation_list);
extern void func_800DF440(s32 arg0);
extern void *func_800DE448(f32 *position, f32 *rotation, f32 scale, f32 *extra, s32 model);
extern void _babackpack_entrypoint_3(PlayerModelPlayerView *player, f32 *position, f32 *rotation, f32 scale, f32 *extra);

PLAYER_MODEL_PROVIDER s32 func_80093F30(s32 tier) {
    if (func_8009EA2C() != 0) {
        return D_80117DDC[tier].word;
    }
    return D_80117DD8[tier].word;
}

PLAYER_MODEL_PROVIDER void func_800941C8(PlayerModelPlayerView *player, s32 resource) {
    PlayerModelComponent *component;
    s32 previous_resource;
    u8 animation_handle;
    s32 resolved_model;
    s32 model_ready;
    s32 a25d0_word;
    s32 current_resource;
    s32 allocated_handle;

    component = player->component;
    previous_resource = component->installed_resource;
    if (previous_resource != 0) {
        func_800D70F8(previous_resource, 0);
        func_800D6CEC(player->component->installed_resource);
        component = player->component;
    }

    animation_handle = component->animation_handle;
    if (animation_handle != 0) {
        func_80100E18((s16)animation_handle);
        player->component->animation_handle = 0;
        component = player->component;
    }

    component->installed_resource = resource;
    player->component->pending_resource = 0;
    if (resource != 0) {
        player->component->timer = 0.0f;
        resolved_model = func_80093F7C(player, 0);
        func_800D70F8(player->component->installed_resource, 1);
        if (func_800B26F0(resolved_model) != 0) {
            model_ready = 1;
        } else {
            model_ready = 0;
        }
        a25d0_word = func_800A25D0(player);
        current_resource = player->component->installed_resource;
        allocated_handle = func_80100D24(resolved_model, current_resource, model_ready, a25d0_word, 0, 0);
        player->component->animation_handle = (u8)allocated_handle;
    }
}

/* External s32 spelling is inherited; the original body returns no value. */
PLAYER_MODEL_PROVIDER s32 func_80093FD4(PlayerModelPlayerView *player, u32 selector) {
    s32 map;
    s32 row;
    s32 tier;
    s32 resource;

    if (selector == 0x607) {
        map = func_800EA05C();
        row = 0;
        if (D_80117DF0[0].map != -1) {
            do {
                if (D_80117DF0[row].map == map) {
                    break;
                }
                row++;
            } while (D_80117DF0[row].map != -1);
        }
        tier = D_80117DF0[row].tier;
        /* Selected: the existing guest initial-tier decision, at the former authenticated 94038 call. */
        tier = (s32)tooie_bk_player_lod_tier((u32)player, (u32)tier);
        resource = func_80093F30(tier);
        func_800941C8(player, resource);
    } else {
        func_800941C8(player, 0);
    }
}

PLAYER_MODEL_PROVIDER s32 func_800942D0(PlayerModelPlayerView *player, s32 tier) {
    s32 heap_free;

    func_8001BDAC(&heap_free, 1);
    if (player->component->pending_resource != 0) {
        heap_free += D_80117DD4[tier].word;
    }
    return heap_free >= 0x32001;
}

PLAYER_MODEL_PROVIDER void func_80094070(PlayerModelPlayerView *player, f32 *position) {
    f32 camera_position[3];
    union {
        f32 value;
        u32 bits;
    } distance;
    s32 tier;
    s32 requested;
    s32 pending;

    if (player->component->installed_resource == 0) {
        return;
    }
    if (func_800D90A4(&player->component->timer) == 0) {
        return;
    }

    func_800E3980(camera_position);
    distance.value = func_800EEAD4(position, camera_position);
    /* Selected: the existing guest fixed-detail rule on EEAD4's exact result bits. */
    distance.bits = tooie_bk_player_lod_distance((u32)player, distance.bits);

    for (tier = 0; tier < 2; tier++) {
        if (distance.value < D_80117DD0[tier].threshold) {
            break;
        }
    }
    tier--;
    requested = func_80093F30(tier);

    if (requested != player->component->installed_resource) {
        if (func_800942D0(player, tier) != 0) {
            pending = player->component->pending_resource;
            if (pending != 0 && requested != pending) {
                func_800E4BB8(pending);
            }
            player->component->pending_resource = requested;
            if (func_800E488C(player->component->pending_resource) != 0) {
                func_800941C8(player, player->component->pending_resource);
            }
        } else if (player->component->pending_resource != 0) {
            func_800E4BB8(player->component->pending_resource);
            player->component->pending_resource = 0;
        }
    } else if (player->component->pending_resource != 0) {
        func_800E4BB8(player->component->pending_resource);
        player->component->pending_resource = 0;
    }
}

PLAYER_MODEL_PROVIDER void func_80092444(PlayerModelPlayerView *player, s32 arg1) {
    f32 position[3];
    f32 rotation[3];
    f32 extra[3];
    f32 rotation_y_transform[3];
    f32 draw_scale;
    f32 visibility_radius;
    s32 view;
    s32 player_view;
    s32 visible;
    s32 demo_render_only;
    s32 enclosing_demo_render_only;
    PlayerModelAction *action;
    void *model;
    void *b27e0_result;
    void *anim_ctrl;
    void *aedc_result;
    s16 pose_handle;
    u8 animation_handle;
    void *animation_data;
    void *pose_source;
    void *animation_list;

    if (player->component->secondary_draw_mode != 0) {
        func_80093AB8(player, arg1);
        return;
    }

    view = func_800A89F8();
    player_view = func_800A4C68(player);
    if (view == player_view && player->component->view_override == 0) {
        return;
    }
    if (player->component->draw_enabled == 0) {
        return;
    }

    action = &player->component->action;
    if (action->service != 0) {
        if (action->value_request != 0) {
            action->value_request = 0;
            func_800A7108(action->service, action->value);
        } else if (action->byte_request != 0) {
            action->byte_request = 0;
            func_800A7130(action->service, action->byte_value);
        }
    }

    draw_scale = player->component->scale;
    func_8009216C(player, position, rotation);
    func_80094070(player, position);
    func_800EE7F8(extra, player->component->extra_source);
    func_800EF04C(position, player->component->draw_offset);
    func_800EF04C(extra, player->component->draw_offset);

    visibility_radius = player->component->scale * player->component->radius_74;
    visible = func_800E3E8C(position, visibility_radius);
    demo_render_only = tooie_demo_render_only;
    if (visible == 0 && func_800A9CAC() != 0) {
        demo_render_only = 1;
    }
    if (player->component->selector == 0) {
        return;
    }

    /* @recomp Extra demo draws still build the pose and render state, like BK's
     * predraw setup, but do not run the animation callback or publish first-draw flags. */
    enclosing_demo_render_only = tooie_demo_render_only;
    tooie_demo_render_only = demo_render_only;
    model = func_80092B04(player, 1);
    if (player->component->drawn == 0) {
        if (demo_render_only) {
            tooie_demo_animation_prepare(baanim_getAnimCtrlPtr(player));
        } else {
            func_8008CA98(player);
        }
        b27e0_result = func_800B27E0(model);
        anim_ctrl = baanim_getAnimCtrlPtr(player);
        aedc_result = func_8008AEDC(anim_ctrl);
        pose_handle = player->component->pose_handle;
        func_8008C200(pose_handle, b27e0_result, aedc_result);
        if (!demo_render_only) {
            player->component->toggle_13 ^= 1;
        }
    }
    if (!demo_render_only) {
        player->component->drawn = 1;
    }
    func_800A06E8(player);

    if (player->component->rotation_y_override_enabled != 0) {
        func_800EFA4C(rotation_y_transform, 0.0f, rotation[1], 0.0f);
        rotation[1] = player->component->rotation_y_override;
        func_800DF4CC(rotation_y_transform);
    }

    animation_handle = player->component->animation_handle;
    if (animation_handle != 0) {
        animation_data = func_80100A74((s16)animation_handle, 0);
        func_800DF818(animation_data);
    }
    pose_source = func_800AE080(player->component->pose_handle);
    func_800DF72C(pose_source);
    func_800DF47C(func_80092234, player);
    func_800923A8(player, 1);
    animation_handle = player->component->animation_handle;
    animation_list = func_80100AC4((s16)animation_handle);
    func_800DF720(animation_list);
    func_800DF440(0);
    func_800DE448(position, rotation, draw_scale, extra, (s32)model);

    if (player->component->backpack_draw != 0) {
        func_800923A8(player, 0);
        /* Selected: sequential attachment bracket; begin consumes the body route, end clears its own token. */
        tooie_bk_attachment_begin((u32)player);
        _babackpack_entrypoint_3(player, position, rotation, draw_scale, extra);
        tooie_bk_attachment_end();
    }
    tooie_demo_render_only = enclosing_demo_render_only;
}

#endif
