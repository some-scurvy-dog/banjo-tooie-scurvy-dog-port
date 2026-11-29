/* gctransitionDll draw (entry 0, 80800324) with BK-style mask model ownership, the original
 * config (808000D8), registry free (func_800C9214) and registry reset (func_800C929C) with their
 * continuity notifications, and the A78E8 submit entry.
 * Ownership expression adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/transition_patches.c gctransition_draw; keep this attribution and the upstream licence
 * notice with this file. Draw, config, free and reset behavior is the original Tooie operation. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "transition_state.h"
#include "transition_layout.h"
#include "memory.h"
#include "core2/anctrl.h"
#include "core2/1EAF950.h"
#include "core2/1EB5E70.h"
#include "camera_aspect.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

#define TRANSITION_NO_VIEW 0xFFFFFFFFu
#define TRANSITION_OWN_DRAW 2u /* menu owner cut bit 1: the next DE448 is this owner's own draw */
#define TRANSITION_RDRAM_START 0x80000000u
#define TRANSITION_RDRAM_END 0x80800000u

_Static_assert(GC_TRANSITION_REGISTRY_SLOTS == TOOIE_TRANSITION_SLOTS, "registry slots");
_Static_assert(TOOIE_TRANSITION_VIEWS == TOOIE_CAMERA_TRANSITION_VIEWS, "transition views");

/* func_800DE448, func_800DF41C, func_800D674C, func_8008B4D4, the anctrl setters, heap_free and
 * aligned4_memcpy come from the selected headers above. */
extern void func_800E41CC(void);
extern void func_800EFA4C(f32 *, f32, f32, f32);
extern void func_800EFD24(f32 *);
extern void func_800E3C8C(f32, f32);
extern void func_800E3BAC(f32 *);
extern void func_800E3C30(f32 *);
extern void func_800E3CE8(void);
extern void func_800E44FC(GcTransitionBuffers *);
extern void func_8008B304(AnimCtrl *);
extern void func_8008ADBC(AnimCtrl *);
extern void func_800DF830(s32);
extern void func_800DE318(void);
extern void func_800DF500(f32 x, f32 y, f32 z); /* the next DE498 draw's model-axis scale (mode 2; DE318 clears it) */
extern void func_800B99CC(s32 gdl_address, s32 alpha, s32 color_address);
extern f32 func_800F1480(f32);
extern void func_800E4208(void);
extern void func_80090684(s32);
extern void func_800EA334(s32);
extern void func_800FC6B0(u32);
extern void func_800FCA90(u32);
extern s32 func_800FCB54(s32, s32, s32, f32);
extern void func_800FC8EC(s32 track);
extern u32 _gcaudiolist_entrypoint_0(u32);
extern void func_80800098_gctransitionDll(GcTransition *self, f32 *scale);
extern u8 D_808010CC_gctransitionDll[];
extern u8 D_808010D8_gctransitionDll[];
extern f32 D_808010E4_gctransitionDll;
extern f32 D_808010E8_gctransitionDll;
extern GcTransitionRegistry D_8012AB40;

u32 tooie_bk_menu_model_begin(u32 id, u32 cut);
void tooie_bk_menu_model_end(u32 token);
u32 tooie_bk_transition_role_begin(u32 view, u32 fresh);
void tooie_bk_transition_role_end(u32 previous);

static u32 transition_frame(void)
{
    return tooie_transition_frame(tooie_bk_state.diagnostics.frames);
}

/* Called from the existing A78E8 submit hook in place of the native transition submission policy. */
void tooie_transition_submit_current(void)
{
    tooie_transition_submitted(transition_frame());
}

/* bk_menu_thunks.hpp view_of: the +0 view of a whole object in plain RDRAM, else out of range. */
static u32 transition_view_of(u32 object)
{
    if ((object & 3u) != 0u || object < TRANSITION_RDRAM_START ||
        object > TRANSITION_RDRAM_END - sizeof(GcTransition)) {
        return TRANSITION_NO_VIEW;
    }
    return (u32)((const volatile GcTransition *)object)->view;
}

/* bk_menu_thunks.hpp listed: an oversized count is returned before any entry is read. */
static u32 transition_read_registry(u32 listed[TOOIE_TRANSITION_SLOTS], u32 listed_views[TOOIE_TRANSITION_SLOTS])
{
    const volatile GcTransitionRegistry *registry = &D_8012AB40;
    u32 count = registry->count;
    u32 i;

    for (i = 0; i < TOOIE_TRANSITION_SLOTS; i++) {
        listed[i] = 0;
        listed_views[i] = TRANSITION_NO_VIEW;
    }
    if (count > TOOIE_TRANSITION_SLOTS) {
        return count;
    }
    for (i = 0; i < count; i++) {
        listed[i] = registry->object[i];
        listed_views[i] = transition_view_of(listed[i]);
    }
    return count;
}

/* The view this draw may own at one seam: a construction frame, the original global buffers, the
 * shared MAIN list, and self as the only listed object of the view captured at draw entry. */
static u32 transition_owned_view(GcTransition *self, GcTransitionBuffers *buffers, u32 frame, u32 entry_view)
{
    u32 listed[TOOIE_TRANSITION_SLOTS];
    u32 listed_views[TOOIE_TRANSITION_SLOTS];
    u32 count = transition_read_registry(listed, listed_views);

    if (frame == 0u) {
        return TRANSITION_NO_VIEW;
    }
    if ((u32)buffers != GC_TRANSITION_GLOBAL_BUFFERS) {
        return TRANSITION_NO_VIEW;
    }
    if (!tooie_camera_main_admitted()) {
        return TRANSITION_NO_VIEW;
    }
    if (!tooie_transition_registered(count, listed, listed_views, (u32)self, entry_view)) {
        return TRANSITION_NO_VIEW;
    }
    return entry_view;
}

/* Before the original E44FC: the view's projection role, for the model mask states only. */
static int transition_projection_begin(GcTransition *self, GcTransitionBuffers *buffers, u32 entry_view,
                                       u32 *previous_role)
{
    u32 frame = transition_frame();
    u32 view = transition_owned_view(self, buffers, frame, entry_view);

    if (view == TRANSITION_NO_VIEW) {
        return 0;
    }
    if (tooie_transition_drawn_frame(view) == frame) {
        return 0;
    }
    switch (self->state) {
        case GC_TRANSITION_STATE_HOLD_B45:
        case GC_TRANSITION_STATE_MASK_IN:
        case GC_TRANSITION_STATE_MASK_OUT:
        case GC_TRANSITION_STATE_HOLD_B46:
            break;
        default:
            return 0;
    }
    *previous_role = tooie_bk_transition_role_begin(view, tooie_transition_fresh(view) != 0u);
    return 1;
}

/* One original mask DE448, inside the view's menu owner scope when this frame grants one. x_cover above 1 widens
 * only this draw's model X through the game's own extra-transform setter, which the draw's DE318 reset clears. */
static void transition_draw_mask(GcTransition *self, GcTransitionBuffers *buffers, u32 entry_view,
                                 f32 *position, f32 *rotation, f32 scale, f32 x_cover, ImageStruct *image)
{
    u32 frame = transition_frame();
    u32 view = transition_owned_view(self, buffers, frame, entry_view);
    u32 token = 0;
    u32 root_groups = 0;
    u32 groups = 0;

    if (view != TRANSITION_NO_VIEW) {
        TooieTransitionDecision decision = tooie_transition_draw(view, frame);

        if (decision.id != 0u) {
            root_groups = tooie_bk_state.diagnostics.root_groups;
            groups = tooie_bk_state.diagnostics.groups;
            token = tooie_bk_menu_model_begin(decision.id, decision.cut | TRANSITION_OWN_DRAW);
        }
    }

    if (x_cover > 1.0f) {
        func_800DF500(x_cover, 1.0f, 1.0f);
    }
    /* DE448's fifth argument is the original 32-bit address carrier of the D674C image. */
    func_800DE448(position, rotation, scale, NULL, (s32)image);

    if (token != 0u) {
        tooie_bk_menu_model_end(token);
        if (tooie_bk_state.diagnostics.root_groups != root_groups || tooie_bk_state.diagnostics.groups != groups) {
            tooie_transition_emitted(view, transition_frame());
        }
    }
}

/* @recomp BK transition_patches.c: in the presentation class RT64 AUTO shows the host target width at the game's
 * vertical FOV, but the mask model covers only the game's own 16:9 view (the transition camera keeps the view aspect;
 * E3C8C sets only near/far). The incremental coverage E is target / 16:9 in that class and 1 outside it (inset or
 * split views, wide off, no host width). tooie_aspect_transition_scale (camera_aspect.h) applies E and BK's overscan
 * margin:
 *   - The static falling-piece draws (uid 0x10 in and 0x11 out at the config scale, and a hold draw with either uid)
 *     keep the original scalar and widen model X only by E, with no margin (BK's X-only falling-pieces case). The
 *     transition camera has no rotation and these draws no roll, so model X is screen X.
 *   - Every other uid takes BK's margin, at every aspect and in every class, as BK applies it at its original aspect
 *     too: 0.1 of the transition's own scalar, composed once with the game's view-aspect scalar.
 *       - The animated masks (roll and zoom) keep their shape: func_80800098 multiplies their scalar s by the view
 *         aspect times 3/4 (A), and the draw takes s * A * E + 0.1 * s.
 *       - The hold draws, BK's loading draws, take E + 0.1 uniformly.
 *   - A falling-piece uid drawn animated keeps uniform E without the margin. */
static f32 transition_cover_scale(void)
{
    return tooie_camera_wide_presentation() ? tooie_aspect_wide_extension(tooie_get_latched_widescreen_settings()) : 1.0f;
}

RECOMP_FORCE_PATCH void gctransitionDll_entrypoint_0(GcTransition *self, GcTransitionBuffers *buffers)
{
    f32 vp_position[3];
    f32 vp_rotation[3];
    f32 percentage;
    f32 model_position[3];
    f32 scale;
    u32 ownership_view;
    u32 previous_role;
    int role_paid;
    f32 cover;
    f32 own;
    TooieTransitionScale draw;

    transition_frame();
    ownership_view = transition_view_of((u32)self);
    /* Original addiu: wraps modulo 2^32; readers keep the signed field. */
    self->draw_count = (s32)((u32)self->draw_count + 1u);
    if (self->state == GC_TRANSITION_STATE_IDLE) {
        return;
    }

    func_800E41CC();
    if (self->anctrl != NULL) {
        func_800EFA4C(vp_position, 0.0f, 0.0f, 350.0f);
    } else {
        func_800EFA4C(vp_position, 0.0f, 0.0f, 300.0f);
    }
    func_800EFD24(vp_rotation);
    func_800E3C8C(D_808010E4_gctransitionDll, D_808010E8_gctransitionDll);
    func_800E3BAC(vp_position);
    func_800E3C30(vp_rotation);
    func_800E3CE8();

    role_paid = transition_projection_begin(self, buffers, ownership_view, &previous_role);
    func_800E44FC(buffers);
    if (role_paid) {
        tooie_bk_transition_role_end(previous_role);
    }

    func_800EFD24(model_position);
    if (self->anctrl != NULL) {
        gDPSetTextureFilter(buffers->gfx++, G_TF_POINT);
        gDPSetColorDither(buffers->gfx++, G_CD_DISABLE);
        func_8008B304(self->anctrl);
        func_800DF41C(func_8008B4D4(self->anctrl));
    }
    func_800DF830(0);
    cover = transition_cover_scale();

    if (self->state == GC_TRANSITION_STATE_HOLD_B45 || self->state == GC_TRANSITION_STATE_HOLD_B46) {
        draw = tooie_aspect_transition_scale(TOOIE_TRANSITION_DRAW_HOLD, self->config.uid, 1.0f, 1.0f, cover);
        transition_draw_mask(self, buffers, ownership_view, model_position, vp_rotation, draw.scale, draw.x_cover,
                             func_800D674C(self->model));
        if (self->anctrl != NULL) {
            gDPSetTextureFilter(buffers->gfx++, G_TF_BILERP);
            gDPSetColorDither(buffers->gfx++, G_CD_MAGICSQ);
        }
        func_800E4208();
        return;
    }

    percentage = self->timer / self->config.duration;
    if (self->state == GC_TRANSITION_STATE_MASK_IN) {
        switch (self->config.uid) {
            default:
                vp_rotation[2] = self->rotation - 90.0f * percentage;
                scale = self->config.scale * percentage + 0.1f;
                break;
            case 0x10:
                scale = self->config.scale;
                break;
            case 0x16:
            case 0x18:
                vp_rotation[2] = 0.0f;
                scale = self->config.scale * percentage + 0.1f;
                break;
        }
        own = scale;
        func_80800098_gctransitionDll(self, &scale);
        draw = tooie_aspect_transition_scale(TOOIE_TRANSITION_DRAW_MASK_IN, self->config.uid, own, scale, cover);
        transition_draw_mask(self, buffers, ownership_view, model_position, vp_rotation, draw.scale, draw.x_cover,
                             func_800D674C(self->model));
    } else if (self->state == GC_TRANSITION_STATE_MASK_OUT) {
        switch (self->config.uid) {
            default:
                vp_rotation[2] = self->rotation - 90.0f * percentage;
                scale = (1.0f - percentage) * self->config.scale + 0.1f;
                break;
            case 0x11:
                scale = self->config.scale;
                break;
            case 0xA:
                vp_rotation[2] = 0.0f;
                percentage = func_800F1480(percentage);
                scale = (1.0f - percentage) * self->config.scale + 0.1f;
                break;
            case 0x17:
            case 0x19:
                vp_rotation[2] = 0.0f;
                scale = (1.0f - percentage) * self->config.scale + 0.1f;
                break;
        }
        if (self->substate >= 3 || self->config.uid != 0x11) {
            own = scale;
            func_80800098_gctransitionDll(self, &scale);
            draw = tooie_aspect_transition_scale(TOOIE_TRANSITION_DRAW_MASK_OUT, self->config.uid, own, scale, cover);
            transition_draw_mask(self, buffers, ownership_view, model_position, vp_rotation, draw.scale, draw.x_cover,
                                 func_800D674C(self->model));
        } else {
            func_800DE318();
        }
    } else if (self->state == GC_TRANSITION_STATE_FADE_IN) {
        func_800B99CC((s32)&buffers->gfx, (s32)((1.0f - percentage) * 255.0f + 0.5f), (s32)D_808010D8_gctransitionDll);
    } else if (self->state == GC_TRANSITION_STATE_FADE_OUT) {
        func_800B99CC((s32)&buffers->gfx, (s32)(percentage * 255.0f + 0.5f), (s32)D_808010D8_gctransitionDll);
    } else if (self->state == GC_TRANSITION_STATE_FLASH_IN) {
        if (percentage <= 0.5f) {
            percentage = 1.0f;
        } else {
            percentage = 1.0f - (percentage - 0.5f) / 0.5f;
        }
        func_800B99CC((s32)&buffers->gfx, (s32)(percentage * 255.0f + 0.5f), (s32)D_808010CC_gctransitionDll);
    } else if (self->state == GC_TRANSITION_STATE_FLASH_OUT) {
        func_800B99CC((s32)&buffers->gfx, (s32)(percentage * 255.0f + 0.5f), (s32)D_808010CC_gctransitionDll);
    }
    if (self->anctrl != NULL) {
        gDPSetTextureFilter(buffers->gfx++, G_TF_BILERP);
    }
    func_800E4208();
}

/* Original registry free. The notification sees a bounded snapshot before the heap free and the
 * compaction; the original loop itself is unchanged and unguarded. */
RECOMP_FORCE_PATCH void func_800C9214(void *object)
{
    u32 listed[TOOIE_TRANSITION_SLOTS];
    u32 listed_views[TOOIE_TRANSITION_SLOTS];
    u32 count;
    s32 i;

    transition_frame();
    count = transition_read_registry(listed, listed_views);
    tooie_transition_free(count, listed, listed_views, (u32)object);

    for (i = 0; i < D_8012AB40.count; i++) {
        if ((u32)object == D_8012AB40.object[i]) {
            heap_free((void *)D_8012AB40.object[i]);
            D_8012AB40.count--;
            D_8012AB40.object[i] = D_8012AB40.object[D_8012AB40.count];
            break;
        }
    }
}

/* Original registry reset: only the byte count is cleared. */
RECOMP_FORCE_PATCH void func_800C929C(void)
{
    transition_frame();
    tooie_transition_reset();
    D_8012AB40.count = 0;
}

/* Original config. Every self and config field is read where the original reads it. */
RECOMP_FORCE_PATCH void func_808000D8_gctransitionDll(GcTransition *self, s32 state, GcTransitionConfig *config)
{
    AnimCtrl *created;
    s32 model;

    transition_frame();
    tooie_transition_config(transition_view_of((u32)self));

    if (self->anctrl != NULL) {
        func_8008ADBC(self->anctrl);
        self->anctrl = NULL;
    }
    self->draw_count = 0;
    self->timer = 0.0f;
    if (config != NULL) {
        aligned4_memcpy(&self->config, config, sizeof(GcTransitionConfig));
    } else {
        self->config.uid = 0;
    }

    if (state == GC_TRANSITION_STATE_HOLD_B45) {
        self->model = 0xB45;
    } else if (state == GC_TRANSITION_STATE_HOLD_B46) {
        self->model = 0xB46;
    } else if (config != NULL) {
        model = config->model;
        if (model != 0) {
            self->model = model;
        }
    }

    if (config != NULL && config->animation != 0) {
        created = func_8008AD80(0);
        self->anctrl = created;
        anctrl_reset(created);
        anctrl_setIndex(self->anctrl, (AssetId)config->animation);
        anctrl_setDuration(self->anctrl, config->duration);
        anctrl_setPlaybackType(self->anctrl, 1);
        if (state == GC_TRANSITION_STATE_MASK_OUT) {
            func_8008B188(self->anctrl, 0);
            func_80090684(1);
            func_800EA334(0);
        } else {
            osViBlack(1);
            func_8008B10C(self->anctrl, 0.25f);
        }
        anctrl_start(self->anctrl);
    }

    if (state == GC_TRANSITION_STATE_MASK_IN) {
        func_800FC6B0(0x1D);
        func_800FCB54(0x1D, 0, 1000, 0.4f);
        func_800FCA90(0x1D);
        func_800FC8EC(0x1D);
    } else if (state == GC_TRANSITION_STATE_MASK_OUT) {
        if (self->config.uid == 0xA) {
            _gcaudiolist_entrypoint_0(1);
        } else {
            func_800FC6B0(0x1E);
            func_800FCB54(0x1E, 0, 1000, 0.2f);
            func_800FCA90(0x1E);
            func_800FC8EC(0x1E);
        }
    } else if (state == GC_TRANSITION_STATE_IDLE && self->state != 0) {
        func_800C9214(self);
        return;
    }

    self->substate = 0;
    self->state = (u8)state;
}
