/* Selected BK owner of the original Tooie model operation func_800DE498 (pinned A7
 * src/core2/1EB5E70.c). Every original phase is lexical here, in the original order and with the
 * original reads, narrowing, f32 evaluation order and early resets. The BK guest helpers it calls
 * keep their existing algorithms (float segments and capture in bk_graph.inc, the root envelope in
 * bk_pipeline.c, shared camera emission in camera_projection_internal_04.h, actor palette
 * admission); this file only places those calls at the original semantic events. The gfx cursor
 * is a real Gfx* local and its address is the per-invocation lifetime key those helpers receive,
 * never a frame offset. The bit40 projection decision of the BK selection is owned privately here
 * (formerly tooie_shadow_de498 in camera/shadow_projection.c). */
#define F3DEX_GBI_2
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if !defined(TOOIE_ACTOR_PALETTE) || (TOOIE_ACTOR_PALETTE != 0 && TOOIE_ACTOR_PALETTE != 1)
#error Explicit boolean TOOIE_ACTOR_PALETTE selection required
#endif
#if !defined(TOOIE_PRE_BACKGROUND) || (TOOIE_PRE_BACKGROUND != 0 && TOOIE_PRE_BACKGROUND != 1)
#error Explicit boolean TOOIE_PRE_BACKGROUND selection required
#endif
#if TOOIE_BK_PIPELINE
#include "camera/camera_projection_internal_04.h"
#include "silo/silo_bridge.h"
#include "camera/camera_actor_admission.h"
#include "silo/bk_pipeline.h"
#include "model_layout.h"
#include "demo_render.h"

#define TOOIE_MODEL_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
/* MODEL-text: the four private statics are ordinary .text (located by symbol only); static and noinline are kept. */
#define TOOIE_MODEL_HELPER static __attribute__((noinline))

/* Encodings the GBI macros below must reproduce (F3DEX2). */
_Static_assert(G_MTX == 0xDA && G_POPMTX == 0xD8 && G_MOVEWORD == 0xDB && G_MW_SEGMENT == 0x06 &&
    G_MOVEMEM == 0xDC && G_MV_LIGHT == 0x0A && G_MVO_LOOKATX == 0 && G_MVO_LOOKATY == 24 &&
    G_DL == 0xDE && G_DL_PUSH == 0 && G_GEOMETRYMODE == 0xD9 && G_ZBUFFER == 0x00000001 &&
    G_RDPPIPESYNC == 0xE7 && G_SETOTHERMODE_H == 0xE3 && G_MDSFT_PIPELINE == 23 &&
    G_MDSFT_CYCLETYPE == 20 && G_PM_1PRIMITIVE == 0x00800000 && G_CYC_2CYCLE == 0x00100000 &&
    G_SETBLENDCOLOR == 0xF9 && G_SETPRIMCOLOR == 0xFA && G_SETENVCOLOR == 0xFB,
    "F3DEX2 command encodings emitted by func_800DE498");
_Static_assert(((G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH) ^ G_MTX_PUSH) == 0x05 &&
    ((G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH) ^ G_MTX_PUSH) == 0x02,
    "gSPMatrix parameter bytes of 0xDA380005 and 0xDA380002");

/* Tooie limits; BK uses 17000, a 500-unit fade over 255 and four animated slots instead. */
#define TOOIE_MODEL_COMPONENT_LIMIT 30000.0f
#define TOOIE_MODEL_RESET_DRAW_DISTANCE 30000.0f   /* func_800DE318 value of D_8012C82C */
#define TOOIE_MODEL_LOD_DISTANCE 4000.0f
#define TOOIE_MODEL_LOD_NORM_SCALE 50.0f
#define TOOIE_MODEL_FADE_DISTANCE 700.0f
#define TOOIE_MODEL_FADE_SCALE 256.0f
#define TOOIE_MODEL_FADE_DIVISOR 256
#define TOOIE_MODEL_ANIMATED_SLOTS 7
#define TOOIE_MODEL_ANIMATED_FIRST_SEGMENT 15
#define TOOIE_MODEL_COLOR_MODE_SHARED_ALPHA 3   /* func_800DF6BC: primitive alpha is not merged */
#define TOOIE_MODEL_APPEARANCE_ENABLED 1u       /* func_800DF660 */
/* Tooie converts its own fixed KSEG0 lists and the projection matrix by a wrapping add. */
#define TOOIE_MODEL_KSEG0_TO_PHYSICAL 0x80000000u
/* Same first-reason word the shared emitter records for an unadmitted Enable. */
#define TOOIE_MODEL_PROJECTION_REFUSAL 0x102u
/* Accepted projected-shadow word: the former DECOMPOSE WORLD word with its decompose bit cleared. */
#define TOOIE_MODEL_SHADOW_POLICY 0x0201154Au
_Static_assert(TOOIE_MODEL_SHADOW_POLICY == (0x0201154Eu ^ 0x4u), "accepted shadow word");

/* ---- Qualified original callees: the direct calls of the original body ---- */
void func_800DE318(void);
void func_800DE2A4(SiloBuffers *buffers, void *geometry_list);
void func_800E39A8(f32 *camera_position, f32 *camera_rotation);
void func_800EE7F8(f32 *destination, f32 *source);
void func_800EFD24(f32 *destination);
void func_800EFB24(f32 *difference, f32 *minuend, f32 *subtrahend);
f32 mlAbsF(f32 value);
f32 func_800EEF94(f32 *vector);
f32 func_800E42C0(void);
s32 func_800E3E8C(f32 *center, f32 radius);
struct TooieModelHeader *func_800D674C(s32 model_id);
s32 func_800DB9FC(s32 animated_cache, s32 slot, s32 *texture_offset);
void func_80013C80(Mtx *scratch, LookAt *lookat, f32 eye_x, f32 eye_y, f32 eye_z,
    f32 at_x, f32 at_y, f32 at_z, f32 up_x, f32 up_y, f32 up_z);
void func_800D2C54(Gfx **cursor);
u32 func_800B27E0(struct TooieModelHeader *model);
void func_800ADCD0(u32 *matrix_list, u32 animation_source);
void func_800AE160(u32 *matrix_list, u32 animation_source, s32 bone_transforms);
void _dbzone_entrypoint_1(void *zone, f32 *camera_position, f32 scale, f32 *object_position);
void _glzone_entrypoint_2(s32 zone_state);
void _dbanim_entrypoint_0(void *deform, void *vertex_header, void *animation_matrices, void *optional_section);
void _dbanim_entrypoint_1(void *deform, void *vertex_header, void *animation_matrices, void *optional_section);
void func_80019CD4(void);
void func_80019750(f32 *position, f32 *rotation, f32 scale, f32 *extra);
void mlMtxRotatePYR(f32 pitch, f32 yaw, f32 roll);
void mlMtxScale_xyz(f32 x, f32 y, f32 z);
void func_80018C50(void *matrix);
void mlMtxGet(void *destination);
void mlMtxApply(Mtx *destination);
void func_800AE598(void *animation_matrices, Mtx *volatile *matrix_cursor, SiloBuffers *buffers);
void func_8010EF70(struct TooieModelRenderContext *context, s32 argument1, s32 argument2, f32 *camera_position);
void func_8010F270(void);
void func_800E4640(u32 buffers);
extern s32 func_800A9CAC(void);

/* ---- Existing guest BK helpers (bk_graph.inc); root begin/end are declared by bk_pipeline.h ---- */
void tooie_bk_skin_segment(u32 key, u32 command);
void tooie_bk_skin_capture(u32 buffers, u32 key, u32 model);
void tooie_bk_root_join(u32 buffers, u32 cursor_slot, u32 model);

/* ---- Original model-render state (all external original data) ---- */
extern s32 D_8012C940;            /* frustum result, func_800DF350 */
extern f32 D_8012CE98[3];         /* camera position from func_800E39A8 */
extern f32 D_8012CEA8[3];         /* camera rotation from func_800E39A8 */
extern f32 D_8012CEB8[3];         /* published model rotation */
extern s32 D_8012CA18;            /* missing-resource model ID, func_800DF7F8 */
extern f32 D_8012CA1C;            /* its local norm */
extern f32 D_8012CA20;            /* its global norm */
extern f32 D_8012C82C;            /* draw distance, func_800DF428 */
extern f32 D_8012C830;            /* LOD distance scale, func_800DF464 */
extern s32 D_8012C828;            /* frustum test enable, func_800DF440 */
extern s32 D_8012C834;            /* fade enable, func_800DF470 */
extern s32 D_8012C83C;            /* color mode, func_800DF580/DF5D8/DF6BC */
extern s32 D_8012C848;            /* glzone state, func_800DF83C */
extern s32 D_8012CA28;            /* depth mode, func_800DF830/DF848 */
extern s32 D_8012C9A4;            /* fade alpha, func_800DF410 */
extern s32 (*D_8012C9A8)(s32);    /* pre callback, func_800DF47C */
extern s32 D_8012C9AC;
extern s32 (*D_8012C9B0)(s32);    /* post callback, func_800DF490 */
extern s32 D_8012C9B4;
extern u32 D_8012C820;            /* selected setup list word, also read by func_800DCEC8 */
extern u32 D_8012CA08;            /* appearance begin arguments, func_800DF660 (byte +9 is D_8012CA11) */
extern u32 D_8012CA0C;
extern u8 D_80122DB0[];           /* setup reset display list */
extern u8 D_80122DF0[];           /* setup list for flag 0x2 */
extern u8 D_80122EB0[];           /* setup list for flag 0x80 */
extern u8 D_80122F70[];           /* setup list for flag 0x100 */

/* ---- Bit40 projection decision (BK selection) ---- */

/* The BK shadow scope's own top-level draw (not a DE448 nested inside it). */
TOOIE_MODEL_HELPER u32 tooie_model_shadow_owned(void)
{
    if (!tooie_bk_shadow.projection_open) {
        return 0;
    }
    if (tooie_bk_state.owner.kind != TOOIE_BK_OWNER_SHADOW) {
        return 0;
    }
    if (tooie_bk_state.draw_depth != 1u) {
        return 0;
    }
    return 1;
}

/* The menu owner scope's own bit40 draw: a menu model-component root or an otherwise unowned
 * func_800DF944 UI model with a UI-domain ID, entered directly (no DE448 depth) before its root.
 * Transition masks and the reserved sprite component are excluded. Returns its projection mirror
 * ID, or 0. The owner ID is read before the kind, as before. */
TOOIE_MODEL_HELPER u32 tooie_model_menu_projection_id(void)
{
    u32 owner_id = tooie_bk_state.owner.id;
    if (tooie_bk_state.owner.kind != TOOIE_BK_OWNER_MENU) {
        return 0;
    }
    if (tooie_bk_state.draw_depth) {
        return 0;
    }
    if (tooie_bk_state.root_depth) {
        return 0;
    }
    if (tooie_bk_state.cur_drawn_model_transform_id != owner_id) {
        return 0;
    }
    if (!(owner_id >= TOOIE_BK_MENU_ID_START && owner_id < TOOIE_BK_MENU_ID_END)) {
        if (!(owner_id >= TOOIE_BK_UI_ID_START && owner_id < TOOIE_BK_UI_ID_END)) {
            return 0;
        }
    }
    if (owner_id & (2u * TOOIE_BK_TRANSFORM_ID_COUNT - 1u)) {
        return 0;
    }
    return owner_id + TOOIE_BK_MENU_PROJECTION_OFFSET;
}

/* Allowance: a redirected list needs a valid fill of this epoch that contains the cursor (inclusive
 * bounds) and already paid its Enable; the MAIN list needs the cursor inside MAIN after its Enable. */
TOOIE_MODEL_HELPER u32 tooie_model_projection_allowed(u32 cursor)
{
    struct TooieCameraControl *control = &CAM_STATE.control;
    if (D_8012D508) {
        u32 fill_index;
        for (fill_index = 0; fill_index < 2u; fill_index++) {
            struct TooieCameraFill *fill = &CAM_STATE.fill[fill_index];
            if (!fill->valid) {
                continue;
            }
            if (fill->epoch != control->epoch) {
                continue;
            }
            if (cursor < fill->base) {
                continue;
            }
            if (cursor > fill->end) {
                continue;
            }
            if (fill->extra < 8u) {
                continue;
            }
            return 1;
        }
        return 0;
    }
    if (cursor < control->main_base) {
        return 0;
    }
    if (cursor > control->main_end) {
        return 0;
    }
    if (control->main_extra < 8u) {
        return 0;
    }
    return 1;
}

/* Immediately before the bit40 projection MUL/NOPUSH. Owner priority: projected shadow, then the
 * menu/UI scope, then actor palette. A skipped shadow or menu draw keeps its ID with every component
 * SKIP (IGNORE), so the next workload can map it. The actor palette may emit its paid modelview
 * group first, so the cursor is re-read before the shared emitter writes the projection group. */
TOOIE_MODEL_HELPER void tooie_model_bit40_projection(SiloBuffers *buffers, Gfx **gfx_slot, u32 effective_model)
{
    struct TooieCameraControl *control = &CAM_STATE.control;
    u32 cursor;
    u32 projection_id = 0;
    u32 shadow_owned;
    u32 menu_owned = 0;
    u32 skip_interpolation = 0;
    u32 policy;

    if (!CAM_STATE.owner_frame) {
        return;
    }
    if (!control->active) {
        return;
    }
    cursor = (u32)*gfx_slot;
    if (!tooie_model_projection_allowed(cursor)) {
        control->latch = 1;
        return;
    }

    shadow_owned = tooie_model_shadow_owned();
    if (shadow_owned) {
        projection_id = tooie_bk_shadow_project(effective_model);
        skip_interpolation = tooie_bk_state.cur_drawn_model_skip_interpolation;
    } else {
        projection_id = tooie_model_menu_projection_id();
        if (projection_id != 0u) {
            menu_owned = 1;
            skip_interpolation = tooie_bk_state.cur_drawn_model_skip_interpolation;
        }
#if TOOIE_ACTOR_PALETTE
        else {
            u32 camera_id = cam_actor_camera_id(cursor);
            if (camera_id != 0u) {
                /* The palette writes its group through the same local cursor word. */
                projection_id = tooie_actor_palette_begin(buffers, (u32 *)gfx_slot, effective_model, camera_id);
            }
        }
#endif
    }
#if TOOIE_ACTOR_PALETTE
    cursor = (u32)*gfx_slot;
#else
    (void)buffers;
#endif

    if (shadow_owned) {
        if (projection_id != 0u && !skip_interpolation) {
            policy = TOOIE_MODEL_SHADOW_POLICY;
        } else {
            policy = CAM_POLICY_IGNORE;
        }
    } else if (menu_owned) {
        if (skip_interpolation) {
            policy = CAM_POLICY_IGNORE;
        } else {
            policy = CAM_POLICY_WORLD;
        }
    } else if (projection_id != 0u) {
        policy = CAM_POLICY_WORLD;
    } else {
        policy = CAM_POLICY_IGNORE;
    }
    *gfx_slot = (Gfx *)cam_projection_policy(cursor, projection_id, policy);
}

/* ---- The operation ---- */

TOOIE_MODEL_FORCE_PATCH void *func_800DE498(SiloBuffers *buffers, f32 *position, f32 *rotation,
    f32 scale, f32 *extra, struct TooieModelHeader *model)
{
    struct TooieModelRenderContext *context = tooie_model_context();
    struct TooieModelColors *colors = &D_8012C988;
    struct TooieModelExtraTransform *extra_transform = &D_8012C9B8;
    struct TooieModelLookAtPool *lookat_pool = &D_8012CA40;
    f32 object_position[3];
    f32 camera_focus[3];
    f32 camera_focus_distance;
    f32 draw_distance_multiplier;
    f32 local_norm;
    f32 global_norm;
    s32 frustum_visible;
    s32 enclosing_demo_render_only = tooie_demo_render_only;
    s32 demo_render_only;
    s32 section_offset;
    s32 primitive_alpha;
    s16 geometry_flags;
    struct TooieModelTextureHeader *texture;
    Gfx *gfx;
    Gfx *segment1_command;

    /* Camera-relative component reject. */
    D_8012C940 = 0;
    func_800E39A8(D_8012CE98, D_8012CEA8);
    if (position != 0) {
        func_800EE7F8(object_position, position);
    } else {
        func_800EFD24(object_position);
    }
    func_800EFB24(camera_focus, object_position, D_8012CE98);
    if (TOOIE_MODEL_COMPONENT_LIMIT < mlAbsF(camera_focus[0]) ||
        TOOIE_MODEL_COMPONENT_LIMIT < mlAbsF(camera_focus[1]) ||
        TOOIE_MODEL_COMPONENT_LIMIT < mlAbsF(camera_focus[2])) {
        func_800DE318();
        return 0;
    }

    /* Norms: a cached vertex header wins over the model's own; with no model, the resource norms. */
    if (model != 0) {
        struct TooieModelVertexHeader *norm_header = context->vertices;
        if (norm_header == 0) {
            norm_header = (struct TooieModelVertexHeader *)tooie_model_section(model, model->vertex_offset);
        }
        global_norm = norm_header->global_norm;
        local_norm = norm_header->local_norm;
    } else {
        global_norm = D_8012CA20;
        local_norm = D_8012CA1C;
    }

    /* Distance reject: the LOD bound applies only while the reset draw distance is unchanged. */
    camera_focus_distance = func_800EEF94(camera_focus);
    if (camera_focus_distance >= TOOIE_MODEL_LOD_DISTANCE && D_8012C82C == TOOIE_MODEL_RESET_DRAW_DISTANCE) {
        f32 lod_draw_distance = local_norm * scale * D_8012C830 * TOOIE_MODEL_LOD_NORM_SCALE;
        if (lod_draw_distance < D_8012C82C) {
            D_8012C82C = lod_draw_distance;
        }
    }
    draw_distance_multiplier = func_800E42C0();
    D_8012C82C = D_8012C82C * draw_distance_multiplier;
    if (D_8012C82C <= camera_focus_distance) {
        func_800DE318();
        return 0;
    }

    /* @recomp BK draws beyond the original frustum in demos too. Keep the original
     * visibility for gameplay callbacks/result publication, separately from drawing. A player
     * or enclosing extra demo draw can already have failed its own original cull. */
    if (D_8012C828) {
        frustum_visible = func_800E3E8C(object_position, global_norm * scale);
    } else {
        frustum_visible = 1;
    }
    demo_render_only = enclosing_demo_render_only;
    if (frustum_visible == 0) {
        if (func_800A9CAC() != 0) {
            demo_render_only = 1;
        } else if (!demo_render_only) {
            frustum_visible = 1;
        }
    }
    if (demo_render_only) {
        frustum_visible = 0;
    }
    tooie_demo_render_only = demo_render_only;
    /* BK publishes a true render-time result even when the saved demo result is
     * false. The separate scope suppresses gameplay callbacks; the tail restores
     * the saved result for the caller. Keep any original nonzero value intact. */
    D_8012C940 = frustum_visible != 0 ? frustum_visible : 1;

    /* Generic actor pose/material preparation remains necessary for the extra draw.
     * Its custom events and draw flags are separated inside the maintained helper.
     * Other staged pre-callbacks are custom draw callbacks (including the player flags)
     * which the original false-demo path did not run. */
    if (D_8012C9A8 != 0) {
        if (!demo_render_only) {
            D_8012C9A8(D_8012C9AC);
        } else if ((u32)D_8012C9A8 == (u32)func_801015D0) {
            tooie_demo_actor_predraw((void *)D_8012C9AC);
        }
    }

    /* Late missing-resource resolution. */
    if (model == 0) {
        model = func_800D674C(D_8012CA18);
        if (model == 0) {
            func_800DE318();
            tooie_demo_render_only = enclosing_demo_render_only;
            D_8012C940 = frustum_visible;
            return 0;
        }
    }

    /* Cache resolution. The zone pointer is rewritten every draw; Tooie also caches its optional
     * +0x38 section at context +0x30. */
    if (context->gfx == 0) {
        context->gfx = tooie_model_section(model, model->gfx_offset);
    }
    if (context->texture == 0) {
        context->texture = (struct TooieModelTextureHeader *)tooie_model_section(model, model->texture_offset);
    }
    if (context->vertices == 0) {
        context->vertices = (struct TooieModelVertexHeader *)tooie_model_section(model, model->vertex_offset);
    }
    section_offset = model->zone_offset;
    if (section_offset == 0) {
        context->zone = 0;
    } else {
        context->zone = tooie_model_section(model, section_offset);
    }
    if (context->optional_section == 0) {
        section_offset = model->optional_offset;
        if (section_offset == 0) {
            context->optional_section = 0;
        } else {
            context->optional_section = tooie_model_section(model, section_offset);
        }
    }

    /* Tooie fade over the last 700 units: f32 factor times 256 truncated to s32, then a signed
     * multiply and a signed divide by 256 of the fade alpha. */
    if (D_8012C834) {
        f32 fade_start = D_8012C82C - TOOIE_MODEL_FADE_DISTANCE;
        if (fade_start < camera_focus_distance) {
            s32 fade_factor = (s32)((1.0f - ((camera_focus_distance - fade_start) / TOOIE_MODEL_FADE_DISTANCE)) * TOOIE_MODEL_FADE_SCALE);
            D_8012C9A4 = (D_8012C9A4 * fade_factor) / TOOIE_MODEL_FADE_DIVISOR;
        }
    }

    /* Segment 1 (vertices) and segment 2 (texel payload after the texture records). */
    gfx = buffers->gfx;
    segment1_command = gfx;
    gSPSegment(gfx++, 0x01, osVirtualToPhysical(context->vertices->vertex_data));
    /* The float stream re-reads this command at root begin; the key is this invocation's cursor. */
    tooie_bk_skin_segment((u32)&gfx, (u32)segment1_command);
    texture = context->texture;
    gSPSegment(gfx++, 0x02, osVirtualToPhysical(&texture->records[texture->count]));

    /* Tooie animated textures: seven slots, segments 15 down to 9. */
    if (context->animated_cache != 0) {
        s32 slot;
        for (slot = 0; slot < TOOIE_MODEL_ANIMATED_SLOTS; slot++) {
            s32 texture_offset;
            if (func_800DB9FC(context->animated_cache, slot, &texture_offset)) {
                struct TooieModelTextureHeader *animated_texture = context->texture;
                u8 *texel_payload = (u8 *)&animated_texture->records[animated_texture->count];
                gSPSegment(gfx++, TOOIE_MODEL_ANIMATED_FIRST_SEGMENT - slot, osVirtualToPhysical(texel_payload + texture_offset));
            }
        }
    }

    /* Primitive alpha merges into environment alpha (then emits as 0) except in color mode 3. */
    primitive_alpha = colors->primitive[3];
    if (primitive_alpha != 0 && D_8012C83C != TOOIE_MODEL_COLOR_MODE_SHARED_ALPHA) {
        colors->primitive[3] = 0;
        colors->environment[3] = colors->environment[3] + ((255 - colors->environment[3]) * primitive_alpha) / 255;
    }
    gDPPipeSync(gfx++);
    gDPPipelineMode(gfx++, G_PM_1PRIMITIVE);
    gDPSetCycleType(gfx++, G_CYC_2CYCLE);
    gDPSetBlendColor(gfx++, 0, 0, 0, 0x80);
    gDPSetPrimColor(gfx++, 0, 0, colors->primitive[0], colors->primitive[1], colors->primitive[2], colors->primitive[3]);
    gDPSetEnvColor(gfx++, colors->environment[0], colors->environment[1], colors->environment[2], colors->environment[3]);

    /* Depth, then segment 3 from the depth mode's opaque or translucent render-mode table. */
    if (D_8012CA28) {
        gSPSetGeometryMode(gfx++, G_ZBUFFER);
    } else {
        gSPClearGeometryMode(gfx++, G_ZBUFFER);
    }
    if (colors->environment[3] == 255) {
        gSPSegment(gfx++, 0x03, osVirtualToPhysical(D_80122DC8[D_8012CA28].opaque));
    } else {
        gSPSegment(gfx++, 0x03, osVirtualToPhysical(D_80122DC8[D_8012CA28].translucent));
    }

    /* Setup list selection by header flags, then its call by physical word. */
    geometry_flags = model->flags;
    if (geometry_flags & TOOIE_MODEL_FLAG_SETUP_MIPMAP) {
        D_8012C820 = (u32)D_80122DF0;
    } else if (geometry_flags & TOOIE_MODEL_FLAG_SETUP_80) {
        D_8012C820 = (u32)D_80122EB0;
    } else if (geometry_flags & TOOIE_MODEL_FLAG_SETUP_100) {
        D_8012C820 = (u32)D_80122F70;
    } else {
        D_8012C820 = 0;
    }
    if (D_8012C820 != 0) {
        gSPDisplayList(gfx++, D_8012C820 + TOOIE_MODEL_KSEG0_TO_PHYSICAL);
    }

    /* Environment mapping: reflected look-at into the ring entry; gSPLookAt emits the X and Y
     * commands with the entry's virtual address. */
    if (model->flags & TOOIE_MODEL_FLAG_ENV_MAPPING) {
        if (camera_focus[2] == 0.0f) {
            camera_focus[2] = -0.1f;
        }
        func_80013C80(buffers->mtx, lookat_pool->current, lookat_pool->eye[0], lookat_pool->eye[1], lookat_pool->eye[2],
            camera_focus[0], camera_focus[1], camera_focus[2], 0.0f, 1.0f, 0.0f);
        gSPLookAt(gfx++, lookat_pool->current);
        osWritebackDCache(lookat_pool->current, sizeof(LookAt));
        lookat_pool->current = lookat_pool->current + 1;
        if (lookat_pool->end == lookat_pool->current) {
            lookat_pool->current = lookat_pool->entries;
        }
    }

    /* Tooie flag 0x20 helper writes through the cursor itself. */
    if (model->flags & TOOIE_MODEL_FLAG_20) {
        func_800D2C54(&gfx);
    }

    /* Animation matrices: drop a stale list, or build one boneless or with D_8012C824 bones. */
    {
        void *cached_animation = context->animation;
        if (cached_animation != 0 && model->animation_offset == 0) {
            context->animation = 0;
        } else if (cached_animation == 0 && model->animation_offset != 0) {
            if (D_8012C824 == 0) {
                u32 animation_source = func_800B27E0(model);
                func_800ADCD0(&D_8012C840, animation_source);
            } else {
                u32 animation_source = func_800B27E0(model);
                func_800AE160(&D_8012C840, animation_source, D_8012C824);
            }
            context->animation = (void *)D_8012C840;
        }
    }

    /* Zones. */
    if (context->zone != 0) {
        _dbzone_entrypoint_1(context->zone, D_8012CE98, scale, object_position);
        if (D_8012C848) {
            _glzone_entrypoint_2(D_8012C848);
        }
    }

    /* Deform: Tooie chooses dbanim entry 1 or 0. Only an executed call is captured. */
    section_offset = model->deform_offset;
    if (section_offset != 0) {
        void *animation_matrices = context->animation;
        if (animation_matrices != 0) {
            context->deform = tooie_model_section(model, section_offset);
            if (context->optional_section != 0 && D_8012C838 == TOOIE_MODEL_APPEARANCE_ENABLED &&
                D_8012CA11 != 2 && D_8012CA11 != 3) {
                tooie_bk_skin_capture((u32)buffers, (u32)&gfx, (u32)model);
                _dbanim_entrypoint_1(context->deform, context->vertices, animation_matrices, context->optional_section);
            } else {
                tooie_bk_skin_capture((u32)buffers, (u32)&gfx, (u32)model);
                _dbanim_entrypoint_0(context->deform, context->vertices, animation_matrices, context->optional_section);
            }
        }
    }

    /* Model transform with the Tooie extra rotation, scale or matrix mode. */
    func_80019CD4();
    func_80019750(object_position, rotation, scale, extra);
    switch (extra_transform->mode) {
    case TOOIE_MODEL_EXTRA_ROTATE:
        mlMtxRotatePYR(extra_transform->vector[0], extra_transform->vector[1], extra_transform->vector[2]);
        break;
    case TOOIE_MODEL_EXTRA_SCALE:
        mlMtxScale_xyz(extra_transform->vector[0], extra_transform->vector[1], extra_transform->vector[2]);
        break;
    case TOOIE_MODEL_EXTRA_MATRIX:
        func_80018C50(extra_transform->mode3_matrix);
        break;
    default:
        break;
    }
    mlMtxGet(D_8012CE58);
    mlMtxApply(buffers->mtx);

    if (model->flags & TOOIE_MODEL_FLAG_PROJECTED) {
        /* Bit40 multiplies the projection by the object/surface matrix (physical word) and binds
         * its generated matrix range and setup list as segments 5 and 6. No modelview push. */
        Mtx *projection_matrix;
        tooie_model_bit40_projection(buffers, &gfx, (u32)model);
        projection_matrix = buffers->mtx;
        gSPMatrix(gfx++, (u32)projection_matrix + TOOIE_MODEL_KSEG0_TO_PHYSICAL, G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
        buffers->mtx = projection_matrix + 1;
        if (context->matrix_cache == 0) {
            Mtx *matrix_cursor_before_cache = buffers->mtx;
            func_800AE598(context->animation, &buffers->mtx, buffers);
            /* The cached range starts one matrix past the cursor func_800AE598 received. */
            context->matrix_cache = matrix_cursor_before_cache + 1;
        }
        gSPSegment(gfx++, 0x05, osVirtualToPhysical(context->matrix_cache));
        if (D_8012C820 != 0) {
            gSPSegment(gfx++, 0x06, osVirtualToPhysical((void *)D_8012C820));
        }
    } else {
        /* Ordinary root: MODELVIEW LOAD/PUSH with the virtual matrix word. */
        Mtx *root_matrix = buffers->mtx;
        gSPMatrix(gfx++, root_matrix, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH);
        buffers->mtx = root_matrix + 1;
    }

    /* BK root envelope after the whole matrix branch, keyed by this invocation's cursor. */
    tooie_bk_root_begin((u32)buffers, (u32)&gfx, (u32)model);

    /* Publish per-draw state for the graph and callbacks. */
    context->position = object_position;
    context->rotation = rotation;
    context->scale = scale;
    context->extra = extra;
    if (extra_transform->mode == TOOIE_MODEL_EXTRA_ROTATE) {
        context->additional_rotation = extra_transform->vector;
    } else {
        context->additional_rotation = 0;
    }
    if (rotation != 0) {
        func_800EE7F8(D_8012CEB8, rotation);
    } else {
        func_800EFD24(D_8012CEB8);
    }
    buffers->gfx = gfx;
    if (model->flags & TOOIE_MODEL_FLAG_10) {
        func_8010EF70(context, 0, 0, D_8012CE98);
    }

    /* Appearance: the begin callback may change the selector, so the record is re-read before the
     * geometry callback is published. */
    if (D_8012C838 == TOOIE_MODEL_APPEARANCE_ENABLED) {
        TooieModelAppearanceBegin begin_callback = D_80123030[D_8012CA11].begin;
        if (begin_callback != 0) {
            begin_callback(context, D_8012CA08, D_8012CA0C, D_8012CE98);
        }
        D_8012CEC4 = (u32)D_80123030[D_8012CA11].geometry;
    }

    func_800DE2A4(buffers, tooie_model_section(model, model->geometry_offset));

    /* Root close: flags are re-read after the graph. From here buffers->gfx is the live cursor; the
     * local's address remains only the invocation key. */
    if (model->flags & TOOIE_MODEL_FLAG_PROJECTED) {
        func_800E4640((u32)buffers);
    } else {
        Gfx *pop_command = buffers->gfx;
        buffers->gfx = pop_command + 1;
        gSPPopMatrix(pop_command, G_MTX_MODELVIEW);
        tooie_bk_root_end((u32)buffers);
    }
    tooie_bk_root_join((u32)buffers, (u32)&gfx, (u32)model);

    if (model->flags & TOOIE_MODEL_FLAG_SETUP_ANY) {
        Gfx *reset_command = buffers->gfx;
        buffers->gfx = reset_command + 1;
        gSPDisplayList(reset_command, (u32)D_80122DB0 - TOOIE_MODEL_KSEG0_TO_PHYSICAL);
    }

    /* Appearance finalizer from the current selector's record. */
    if (D_8012C838 == TOOIE_MODEL_APPEARANCE_ENABLED) {
        TooieModelAppearanceEnd end_callback = D_80123030[D_8012CA11].end;
        if (end_callback != 0) {
            end_callback();
        }
        D_8012CEC4 = 0;
    }
    if (model->flags & TOOIE_MODEL_FLAG_10) {
        func_8010F270();
    }

    /* Post callback. The original's trailing look-at cursor comparison has an empty body and no
     * effect, so it is not reproduced. */
    if (!demo_render_only && D_8012C9B0 != 0) {
        D_8012C9B0(D_8012C9B4);
    }
    func_800DE318();
    /* BK's completion publishes this draw's saved visibility, even after a nested
     * draw or callback changed the shared result. Demo mode is captured at the cull;
     * a later mode change cannot retroactively turn this extra draw into gameplay. */
    D_8012C940 = frustum_visible;
    tooie_demo_render_only = enclosing_demo_render_only;
    return model;
}

#endif /* TOOIE_BK_PIPELINE */
