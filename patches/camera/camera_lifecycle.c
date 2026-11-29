/* First actual lifecycle slice: original operations plus resident identity metadata. */
#include "camera_internal_02.h"
void* heap_alloc(s32);
u32 heap_free(void*);
void* defrag(void*);
u32 func_800CA440(void*);
_Static_assert(sizeof(void*)==4, "original camera o32 pointer ABI");
CAM_PATCH void* func_800CA334(void) {
    void* camera=heap_alloc(0x168);
    func_800CA440(camera);
    /* @recomp Publish camera birth after the original allocation and init. */
    cam_birth((u32)camera);
    return camera;
}
CAM_PATCH u32 func_800CA364(void* camera) {
    u32 original_result=heap_free(camera);
    /* @recomp Retire the camera identity after the original free. */
    cam_retire((u32)camera);
    return original_result;
}
CAM_PATCH void* func_800CA384(void* camera) {
    void* relocated=defrag(camera);
    /* @recomp Move the camera identity after the original defrag. */
    cam_move((u32)camera,(u32)relocated);
    return relocated;
}

u32 aligned4_memcpy(void*,void*,u32);
void func_800CA5F8(void *, f32, f32, f32);
void func_800CA688(void *, f32, f32, f32);
void func_800CA6C0(void *, f32, f32);
void func_800CA6F0(void *, f32);
f32 func_800139F8(f32);
void func_800CA218(void *, f32);
void func_800CA2A8(void *, f32);
u32 func_800CAF34(void *);
extern volatile f32 D_80125970;
u32 func_80114BD4(void);
u32 func_800DA298(s32);
u32 func_80115118(void *);
u32 func_80110424(void *, s32);
u32 _ncfixposrot_entrypoint_1(u32);
u32 _ncpod_entrypoint_1(s32);
u32 func_80110B68(u32, s32);
u32 _ncfixposrot_entrypoint_0(void);
u32 _ncpod_entrypoint_0(s32);
u32 func_801104F4(u32);
u32 func_801150F8(u32);
u32 func_80114C7C(u32);
u32 func_80110FCC(u32, void *);
u32 func_80115324(u32, void *);
u32 func_80114CD4(u32);
u32 func_8010FC38(void *);

/* File-local consumed-prefix views. Each one names only the offsets that these lifecycle bodies
   already access. Neither is a recovered complete object type. Neither sizeof is an allocation
   or copy length: cameras remain 0x168 bytes and wrappers remain 0x40 bytes. */

/* Camera projection prefix. A7 1EA3AA0.c StateCB124 names aspect/near/far/cot at 0xE8..0xF4,
   and CB124 consumes them as projection parameters. CA558 writes the angle at 0xE4 and the
   reciprocal of the half-angle helper at 0xF4. CA6C0 writes near/far. */
struct CameraProjectionPrefix {
    u8 unknown_000[0xE4]; /* not represented by this view; not claimed unused */
    f32 angle;            /* projection angle whose half feeds func_800139F8 */
    f32 aspect;
    f32 near_plane;       /* initialized only through func_800CA6C0 */
    f32 far_plane;        /* initialized only through func_800CA6C0 */
    f32 cotangent;        /* 1 / func_800139F8(half angle) */
};
_Static_assert(sizeof(f32) == 4, "camera projection field width");
_Static_assert(sizeof(struct CameraProjectionPrefix) == 0xF8 &&
               _Alignof(struct CameraProjectionPrefix) == 4, "camera projection prefix size");
_Static_assert(__builtin_offsetof(struct CameraProjectionPrefix, angle) == 0xE4 &&
               __builtin_offsetof(struct CameraProjectionPrefix, aspect) == 0xE8 &&
               __builtin_offsetof(struct CameraProjectionPrefix, near_plane) == 0xEC &&
               __builtin_offsetof(struct CameraProjectionPrefix, far_plane) == 0xF0 &&
               __builtin_offsetof(struct CameraProjectionPrefix, cotangent) == 0xF4,
               "camera projection prefix offsets");

/* Camera wrapper prefix. A7 1EE92B0.c S_110068 is only a partial 0/4/0xC/0x10 view. The complete
   F9C0/FB34/FBD4/10068 bodies establish the other consumed offsets. Addresses stay u32, as in
   the current ABI. */
struct CameraWrapperPrefix {
    u32 camera_address;    /* 0x00: constructor camera; revision target */
    u32 mode2_child;       /* 0x04: created by 80110424, enabled/disabled by 80110B68 */
    u32 fixposrot_address; /* 0x08: _ncfixposrot constructor result while in mode 3 */
    u32 child_0C;          /* 0x0C: optional 80115118 child (flag 0x6B5); role not established */
    u32 clip_state;        /* 0x10: 80114BD4 object; per 80110164 its +0xC/+0x10 become near/far */
    s16 pod_handle;        /* 0x14: signed16 _ncpod handle while in mode 8 */
    s16 mode;              /* 0x16 */
    u8 flag_18;            /* role not established */
    u8 flag_19;            /* set across func_8010FC38; role not established */
    u8 unknown_1A[2];      /* not consumed by this file */
    s32 owner;             /* 0x1C */
    u8 pending_action;     /* 0x20: 40/41 request byte of FDA8/FDEC/FE34; only zeroed here */
    /* 0x21..0x23: natural trailing padding of this view only; never accessed. */
};
_Static_assert(sizeof(u8) == 1 && sizeof(s16) == 2 && sizeof(u32) == 4 && sizeof(s32) == 4,
               "camera wrapper field widths");
_Static_assert(sizeof(struct CameraWrapperPrefix) == 0x24 &&
               _Alignof(struct CameraWrapperPrefix) == 4, "camera wrapper prefix size");
_Static_assert(__builtin_offsetof(struct CameraWrapperPrefix, camera_address) == 0x00 &&
               __builtin_offsetof(struct CameraWrapperPrefix, mode2_child) == 0x04 &&
               __builtin_offsetof(struct CameraWrapperPrefix, fixposrot_address) == 0x08 &&
               __builtin_offsetof(struct CameraWrapperPrefix, child_0C) == 0x0C &&
               __builtin_offsetof(struct CameraWrapperPrefix, clip_state) == 0x10 &&
               __builtin_offsetof(struct CameraWrapperPrefix, pod_handle) == 0x14 &&
               __builtin_offsetof(struct CameraWrapperPrefix, mode) == 0x16 &&
               __builtin_offsetof(struct CameraWrapperPrefix, flag_18) == 0x18 &&
               __builtin_offsetof(struct CameraWrapperPrefix, flag_19) == 0x19 &&
               __builtin_offsetof(struct CameraWrapperPrefix, owner) == 0x1C &&
               __builtin_offsetof(struct CameraWrapperPrefix, pending_action) == 0x20,
               "camera wrapper prefix offsets");

CAM_PATCH u32 func_800CA314(void* destination,void* source) {
    u32 result=aligned4_memcpy(destination,source,0x168);
    /* @recomp Copy the sidecar revision after the original 0x168-byte copy. */
    cam_copy_revision((u32)destination, (u32)source);
    return result;
}
CAM_PATCH u32 func_800CA440(void* camera) {
    volatile struct CameraProjectionPrefix* c = (volatile struct CameraProjectionPrefix*)camera;
    f32 half_angle, result;
    u32 original_result;

    func_800CA5F8(camera, 0.f, 0.f, 0.f);
    func_800CA688(camera, 0.f, 0.f, 0.f);
    func_800CA6C0(camera, 1.f, 10000.f);
    func_800CA6F0(camera, 1.f);
    /* near_plane/far_plane were set by func_800CA6C0 above. */
    c->angle = 40.f;
    half_angle = 20.f;
    result = func_800139F8(half_angle);
    c->cotangent = 1.f / result;
    c->aspect = D_80125970;
    func_800CA218(camera, half_angle);
    func_800CA2A8(camera, half_angle);
    /* @recomp Advance the camera revision after the original reset operations. */
    original_result = func_800CAF34(camera);
    cam_revision((u32)camera);
    return original_result;
}
CAM_PATCH u32 func_8010F9C0(void* wrapper,s32 mode) {
    volatile struct CameraWrapperPrefix* w = (volatile struct CameraWrapperPrefix*)wrapper;
    s32 old;
    u32 result;

    /* Preserve incoming v0 when no original call runs; only original calls replace it,
       never cam_* sidecar updates. */
    __asm__ volatile("move %0,$2" : "=r"(result) : : "memory");
    old = w->mode;
    if (mode == old) {
        return result;
    }
    /* @recomp cam_wrapper_mode and the two mode-8 cam_wrapper_handle calls track the mode
       and ncpod handle in the wrapper sidecar; original calls alone set the result. */
    cam_wrapper_mode((u32)wrapper, (u32)(s32)(s16)mode);

    /* Leave the old mode. */
    if (old == 3) {
        result = _ncfixposrot_entrypoint_1(w->fixposrot_address);
        w->fixposrot_address = 0;
    } else if (old == 8) {
        result = _ncpod_entrypoint_1(w->pod_handle);
        w->pod_handle = 0;
        cam_wrapper_handle((u32)wrapper, 0);
    } else if (old == 2) {
        u32 child = w->mode2_child;
        if (child) {
            result = func_80110B68(child, 0);
        }
    }

    w->mode = (s16)mode;

    /* Enter the new mode. */
    if (mode == 3) {
        result = _ncfixposrot_entrypoint_0();
        w->fixposrot_address = result;
    } else if (mode == 2) {
        u32 child = w->mode2_child;
        if (child) {
            result = func_80110B68(child, 1);
        } else {
            result = func_80110424(wrapper, w->owner);
            w->mode2_child = result;
        }
    } else if (mode == 8) {
        result = _ncpod_entrypoint_0(w->owner);
        w->pod_handle = (s16)result;
        cam_wrapper_handle((u32)wrapper, (s16)result);
    }
    return result;
}
CAM_PATCH void* func_8010FB34(void* camera,s32 owner) {
    /* The actual wrapper allocation is 0x40 bytes; only the consumed prefix is named. */
    volatile struct CameraWrapperPrefix* w =
        (volatile struct CameraWrapperPrefix*)heap_alloc(0x40);

    w->flag_18 = 0;
    w->flag_19 = 0;
    w->pending_action = 0;
    w->camera_address = (u32)camera;
    w->clip_state = func_80114BD4();
    if (func_800DA298(0x6B5)) {
        w->child_0C = func_80115118((void*)w);
    } else {
        w->child_0C = 0;
    }
    w->owner = owner;
    w->mode2_child = func_80110424((void*)w, owner);
    w->fixposrot_address = 0;
    /* @recomp Publish wrapper birth after the original owner and child fields. */
    cam_wrapper_birth((u32)w, (u32)camera, (u32)owner);
    w->pod_handle = 0;
    w->mode = 0;
    func_8010F9C0((void*)w, 1);
    return (void*)w;
}
CAM_PATCH u32 func_8010FBD4(void* wrapper) {
    volatile struct CameraWrapperPrefix* w = (volatile struct CameraWrapperPrefix*)wrapper;
    u32 child;

    func_8010F9C0(wrapper, 1);
    child = w->mode2_child;
    if (child) {
        func_801104F4(child);
    }
    child = w->child_0C;
    if (child) {
        func_801150F8(child);
    }
    func_80114C7C(w->clip_state);
    /* @recomp Retire the wrapper identity before the original wrapper free. */
    cam_wrapper_retire((u32)wrapper);
    return heap_free(wrapper);
}
CAM_PATCH void* func_80110068(void* wrapper,void* camera) {
    volatile struct CameraWrapperPrefix* w = (volatile struct CameraWrapperPrefix*)defrag(wrapper);
    u32 child = w->mode2_child;

    w->camera_address = (u32)camera;
    if (child) {
        /* The repair argument is a second live read of mode2_child. */
        w->mode2_child = func_80110FCC(w->mode2_child, (void*)w);
    }
    child = w->child_0C;
    if (child) {
        w->child_0C = func_80115324(child, (void*)w);
    }
    child = w->clip_state;
    if (child) {
        w->clip_state = func_80114CD4(child);
    }
    /* @recomp Publish the sidecar move after the original synchronous wrapper and child repairs. */
    cam_wrapper_move((u32)wrapper, (u32)w, (u32)camera);
    return (void*)w;
}
CAM_PATCH u32 func_8010FD08(void* wrapper) {
    volatile struct CameraWrapperPrefix* w = (volatile struct CameraWrapperPrefix*)wrapper;
    u32 result;

    w->flag_19 = 1;
    result = func_8010FC38(wrapper);
    /* @recomp Advance the camera revision between the original update and wrapper flag clear. */
    cam_revision(w->camera_address);
    w->flag_19 = 0;
    return result;
}
