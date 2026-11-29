/* Original main graphics cursor is a named global, never slot s0. */
#include "camera_projection_internal_04.h"
#include "camera_pre_background.h"
#define PRE_HELPER __attribute__((section(".tooie_pre_background_helpers"),noinline))
PRE_HELPER void tooie_pre_background_reset(void) {
    struct TooiePrePending* pending=&tooie_pre_background.pending;
    struct TooiePreView* view;
    u32 view_index;

    /* Forget each view's identity and epoch; its other key words stay. */
    for(view_index=0;view_index<4u;view_index++){
        view=&tooie_pre_background.view[view_index];
        view->id=0;
        view->epoch=0;
    }

    /* An open paid scope keeps its mask and group; the reset latches instead. */
    if(pending->depth){
        CAM_STATE.control.latch=1;
    } else {
        pending->mask=0;
        pending->group=0;
    }
}
PRE_HELPER void tooie_pre_background_begin(u32 slot,u32 model) {
    struct TooieCameraControl* control=&CAM_STATE.control;
    struct TooieCameraProduction* saved=&CAM_STATE.saved;
    struct TooiePrePending* pending=&tooie_pre_background.pending;
    u32 group=pending->group;
    u32 cursor;

    /* nested begin: saturating count, latch, no output */
    if(pending->depth){
        if(pending->depth!=0xFFFFFFFFu){
            pending->depth++;
        }
        control->latch=1;
        return;
    }

    /* no committed PRE production: no state change */
    if(!saved->id || saved->policy!=CAM_POLICY_PRE_SIMPLE || !pending->mask || !group){
        return;
    }

    /* control state and this slot's committed admission */
    if(!control->active ||
       control->latch ||
       D_8012D508 ||
       slot>=2u ||
       !(pending->mask&(1u<<slot)) ||
       pending->epoch!=control->epoch ||
       pending->base!=control->main_base){
        control->latch=1;
        return;
    }
    /* the saved PRE production still owns this view's identity */
    if(saved->role!=TOOIE_CAMERA_PRE_WORLD ||
       !saved->valid ||
       saved->epoch!=control->epoch ||
       saved->view>=4u ||
       !saved->id ||
       tooie_pre_background.view[saved->view].id!=saved->id ||
       saved->policy!=CAM_POLICY_PRE_SIMPLE){
        control->latch=1;
        return;
    }
    /* the model is admitted before it is compared with the live slot */
    if(!cam_pre_model_valid(model) ||
       model!=D_80128780[slot]){
        control->latch=1;
        return;
    }
    /* committed projection group: range first, then its four words */
    if((group&7u) ||
       group<control->main_base ||
       group>control->main_end-16u ||
       *(volatile u32*)group!=CAM_GROUP_OPCODE ||
       *(volatile u32*)(group+4u)!=saved->id ||
       *(volatile u32*)(group+8u)!=CAM_POLICY_PRE_SIMPLE ||
       *(volatile u32*)(group+12u)){
        control->latch=1;
        return;
    }

    /* the live MAIN cursor is read only after validation */
    cursor=D_80127658;
    if((cursor&7u) ||
       cursor<control->main_begin ||
       cursor<control->main_base ||
       cursor<group+16u ||
       cursor>control->main_end-24u){
        control->latch=1;
        return;
    }

    /* pay: consume slot, open scope, emit the model group, advance */
    pending->mask&=~(1u<<slot);
    pending->graphics=(u32)&D_80127658;
    pending->begin=cursor;
    pending->depth=1;
    cam_group_words(cursor,saved->id+1u+slot,CAM_POLICY_PRE_MODEL);
    D_80127658=cursor+16u;
    control->main_begin=cursor+16u;
}
/* Nonzero requires a stop: the paid push cannot close on its own list. */
PRE_HELPER u32 tooie_pre_background_end(void) {
    struct TooieCameraControl* control=&CAM_STATE.control;
    struct TooiePrePending* pending=&tooie_pre_background.pending;
    /* volatile read stays at entry, before the depth tests */
    u32 cursor=D_80127658;

    /* no scope open */
    if(!pending->depth){
        return 0;
    }
    /* unwinding a nested begin */
    if(pending->depth>1u){
        pending->depth--;
        return 0;
    }

    /* Last paid scope. The control latch is deliberately not consulted:
     * an unrelated latch does not cancel the paid pop.
     * Release failure keeps graphics and depth (==1) set and returns 1 so the caller stops. */
    if(pending->graphics!=(u32)&D_80127658 ||
       control->epoch!=pending->epoch ||
       control->main_base!=pending->base ||
       D_8012D508 ||
       (cursor&7u) ||
       cursor<pending->begin+16u ||
       cursor<control->main_begin ||
       cursor>control->main_end-8u){
        control->latch=1;
        return 1;
    }

    /* pop words, advance, then close the scope */
    *(volatile u32*)cursor=0x6400000Du;
    *(volatile u32*)(cursor+4u)=1u;
    D_80127658=cursor+8u;
    control->main_begin=cursor+8u;
    pending->graphics=0;
    pending->depth=0;
    return 0;
}
/* E/O21: whole guest copies of the three original PRE background functions (A7 7f7bedd src/core2/1E995C0.c, compiled
 * from C and byte-identical in the decompressed ROM). The helpers above are called directly where the retired raw
 * hooks ran: begin before the per-slot func_800DE448 draw, end after it, and reset on entry to each gcsky DLL
 * notification. Nothing native calls the helpers. The bodies are .recomp_patch replacements of their .core2
 * originals, which the camera raw omits. */
#if !defined(TOOIE_BRIDGE_REQUIRED_STOP) || TOOIE_BRIDGE_REQUIRED_STOP != 1
#error "PRE whole bodies stop through the selected tooie_bridge_required_stop import"
#endif

/* tooie_bridge_required_stop site of the PRE scope (1-3 existing owners, 4-6 E graphics). */
#define PRE_STOP_SCOPE_CLOSE 7u

/* Port view of original D_80128770 (A7 D_80128770_unk). A7 names every field local_N; that name follows each field.
 * Only the words these bodies read are named. 0x010 is the D_80128780 model pair the helpers read. */
struct TooiePreBackgroundLayers {
    s32 unk0[2];           /* 0x000 A7 local_0: per-slot argument of func_800DF738 */
    s32 unk8[2];           /* 0x008 A7 local_1: per-slot handle for _glid_entrypoint_6/5; 0 skips both */
    s32 model[2];          /* 0x010 A7 local_2: per-slot model; slot 0 gates the whole pass */
    s32 unk18[2];          /* 0x018 A7 local_3: per-slot argument of func_800DF7DC */
    s32 unk20[2][2];       /* 0x020 A7 local_4: per-slot pair for func_800DF818, chosen by frame_index;
                            * [slot][1] nonzero enables the swap */
    u8 pad30[0xF0];        /* 0x030 not read by these bodies */
    f32 rotation_speed[2]; /* 0x120 A7 local_5: per-slot factor of rotation[1] */
    f32 scale[2];          /* 0x128 A7 local_6: per-slot func_800DE448 scale */
    f32 far_plane;         /* 0x130 A7 local_7: far distance while the layers draw */
    f32 timer;             /* 0x134 A7 local_8: func_800BFF70 adds func_800D8FF8() to it */
    s32 frame_index[2];    /* 0x138 A7 local_9: per-slot 0/1 selector of unk20, toggled by a swap */
};
_Static_assert(__builtin_offsetof(struct TooiePreBackgroundLayers, model) == 0x10, "D_80128780 is D_80128770+0x10");
_Static_assert(__builtin_offsetof(struct TooiePreBackgroundLayers, rotation_speed) == 0x120, "A7 local_5");
_Static_assert(__builtin_offsetof(struct TooiePreBackgroundLayers, frame_index) == 0x138, "A7 local_9");
_Static_assert(sizeof(struct TooiePreBackgroundLayers) == 0x140, "A7 D_80128770_unk extent");
extern struct TooiePreBackgroundLayers D_80128770;

/* Original callees, declared as A7 declares them (1E995C0.c, core2/1EB5E70.h and core2/1EBCFC0.h). */
struct TooieCameraGraphics;
extern void func_800E3CB8(f32* near_plane, f32* far_plane);  /* fills the pair func_800E3C8C restores below */
extern void func_800E3C8C(f32 near_plane, f32 far_plane);    /* sets near/far */
extern void func_800E3980(f32* position);                   /* fills the position func_800DE448 draws at */
extern u32 func_800E44FC(struct TooieCameraGraphics* graphics); /* guest owner in camera_emitters.c */
extern void func_800BFD00(void);
extern void func_800DF738(s32 arg);
extern void func_800DF7DC(s32 arg);
extern void func_800DF818(s32 arg);
extern void func_800DF4B0(s32 arg);
extern void* func_800DE448(f32* position, f32* arg1, f32 scale, f32* arg3, s32 arg4);
extern s32 func_800EA340(void);
extern void _glid_entrypoint_6(s32 handle, s32 frame);
extern void _glid_entrypoint_5(s32 handle, s32 frame);
extern void _gcskyDll_entrypoint_0(void* layers);
extern void _gcskyDll_entrypoint_1(void* layers);
/* Native termination service at 0x8F00003C (render_bridge.ld), as silo/render_bridge.h declares it. */
void tooie_bridge_required_stop(u32 site);

/* Original func_800BFD6C: draws the two background layer models with a 5.0f near plane, then restores near/far.
 * graphics is A7 param_0 (passed on to func_800E44FC); A7 param_1 is stored by the original and never read. */
CAM_PATCH void func_800BFD6C(struct TooieCameraGraphics* graphics, u32 unused_arg1) {
    struct TooiePreBackgroundLayers* layers = &D_80128770;
    f32 position[3];
    f32 rotation[3];
    f32 saved_near;
    f32 saved_far;
    s32 slot;
    s32 frame;
    s32 model;
    f32 scale;
    s32 handle;

    (void)unused_arg1;

    /* Slot 0's model gates the whole pass, the near/far change included. */
    if (!layers->model[0]) {
        return;
    }

    func_800E3CB8(&saved_near, &saved_far);
    func_800E3C8C(5.0f, layers->far_plane);
    func_800E3980(position);
    func_800E44FC(graphics);

    for (slot = 0; slot < 2; slot++) {
        if (!layers->model[slot]) {
            continue;
        }

        rotation[0] = 0.0f;
        rotation[1] = layers->rotation_speed[slot] * layers->timer;
        rotation[2] = 0.0f;

        func_800BFD00();
        func_800DF738(layers->unk0[slot]);
        func_800DF7DC(layers->unk18[slot]);
        frame = layers->unk20[slot][layers->frame_index[slot]];
        func_800DF818(frame);
        func_800DF4B0(2);

        /* The original loads the model (t3) and the scale (a2) once, before the scope opens. */
        model = layers->model[slot];
        scale = layers->scale[slot];

        /* @recomp Open the paid PRE model scope here: the retired 0x800BFE6C hook (a0 = s2 slot, a1 = t3 model). */
        tooie_pre_background_begin((u32)slot, (u32)model);

        func_800DE448(position, rotation, scale, NULL, model);

        /* @recomp Close the scope on this list here: the retired 0x800BFE78 hook. A scope that cannot close is fatal. */
        if (tooie_pre_background_end()) {
            tooie_bridge_required_stop(PRE_STOP_SCOPE_CLOSE);
        }

        if (!layers->unk20[slot][1]) {
            continue;
        }
        if (!func_800EA340()) {
            continue;
        }

        handle = layers->unk8[slot];
        if (handle) {
            frame = layers->unk20[slot][layers->frame_index[slot]];
            _glid_entrypoint_6(handle, frame);
        }

        layers->frame_index[slot] ^= 1;

        handle = layers->unk8[slot];
        if (handle) {
            frame = layers->unk20[slot][layers->frame_index[slot]];
            _glid_entrypoint_5(handle, frame);
        }
    }

    func_800E3C8C(saved_near, saved_far);
}

/* Original func_800BFF28: gcsky DLL entry 0 on the layer table. */
CAM_PATCH void func_800BFF28(void) {
    /* @recomp Forget the PRE view identities on entry: the retired 0x800BFF28 hook. */
    tooie_pre_background_reset();

    _gcskyDll_entrypoint_0(&D_80128770);
}

/* Original func_800BFF4C: gcsky DLL entry 1 on the layer table. */
CAM_PATCH void func_800BFF4C(void) {
    /* @recomp Forget the PRE view identities on entry: the retired 0x800BFF4C hook. */
    tooie_pre_background_reset();

    _gcskyDll_entrypoint_1(&D_80128770);
}
