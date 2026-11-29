/* Original ncpod operations plus request/apply metadata. No driver behavior changes. */
#include "camera_request_internal.h"
u32 _ncpoddialog_entrypoint_3(s32);
u32 _ncpoducam_entrypoint_6(s32);
u32 _ncpodfixpos_entrypoint_1(s32);
u32 _ncpoddialog_entrypoint_2(void);
u32 _ncpoducam_entrypoint_0(void);
u32 _ncpodfixpos_entrypoint_0(void);
void* ncpod_entrypoint_2(s32);
u32 _ncpoddialog_entrypoint_1(s32, void *);
u32 _ncpoducam_entrypoint_7(s32, void *);
u32 _ncpodfixpos_entrypoint_6(s32, void *);
void *func_800A940C(s32);
u32 func_8010FE14(void *, void *, void *);
u32 func_800C5148(void *, f32);
u32 func_800C51A4(void *, f32);
/* File-local checked view of the 0x4C ncpod state: A7 src/overlays/nc/pod.c:5 PodInitialState,
   allocated/initialized by entrypoint0 (pod.c:63-92), produced by entrypoints8-11 (pod.c:207-227).
   Public layout only; fields without an established meaning keep offset names. */
struct CamNcpodStateView {
    s16 dialog_handle;   /* +0x00 _ncpoddialog driver handle */
    s16 ucam_handle;     /* +0x02 _ncpoducam driver handle */
    s16 fixpos_handle;   /* +0x04 _ncpodfixpos driver handle */
    u8 unknown_06[2];
    s32 unknown_08;
    s32 unknown_0C;
    s32 unknown_10;
    s32 unknown_14;
    f32 vector_18[3];    /* entrypoint8 copy; first transform argument */
    f32 vector_24[3];    /* entrypoint8 copy; second transform argument */
    f32 parameter_30;    /* entrypoint9 store, entrypoint10 load */
    f32 parameter_34;    /* entrypoint11 store */
    s32 owner_38;        /* entrypoint0 owner; auxiliary lookup key */
    s16 unknown_3C;
    u8 unknown_3E;
    u8 unknown_3F;
    u8 apply_40;         /* entrypoint8 sets 1; gates the apply step */
    u8 mode_41;          /* stored by ncpod12, dispatched by ncpod14 */
    u8 unknown_42;
    u8 unknown_43;
    f32 unknown_44;
    f32 unknown_48;
};
_Static_assert(sizeof(s16) == 2 && sizeof(s32) == 4 && sizeof(f32) == 4, "ncpod o32 scalar ABI");
_Static_assert(sizeof(struct CamNcpodStateView) == 0x4C, "ncpod state view is the 0x4C allocation");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, dialog_handle) == 0x00 &&
               sizeof(((struct CamNcpodStateView *)0)->dialog_handle) == 2, "ncpod dialog handle");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, ucam_handle) == 0x02 &&
               sizeof(((struct CamNcpodStateView *)0)->ucam_handle) == 2, "ncpod ucam handle");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, fixpos_handle) == 0x04 &&
               sizeof(((struct CamNcpodStateView *)0)->fixpos_handle) == 2, "ncpod fixpos handle");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, vector_18) == 0x18 &&
               sizeof(((struct CamNcpodStateView *)0)->vector_18) == 12 &&
               sizeof(((struct CamNcpodStateView *)0)->vector_18[0]) == 4, "ncpod vector_18");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, vector_24) == 0x24 &&
               sizeof(((struct CamNcpodStateView *)0)->vector_24) == 12 &&
               sizeof(((struct CamNcpodStateView *)0)->vector_24[0]) == 4, "ncpod vector_24");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, parameter_30) == 0x30 &&
               sizeof(((struct CamNcpodStateView *)0)->parameter_30) == 4, "ncpod parameter_30");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, parameter_34) == 0x34 &&
               sizeof(((struct CamNcpodStateView *)0)->parameter_34) == 4, "ncpod parameter_34");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, owner_38) == 0x38 &&
               sizeof(((struct CamNcpodStateView *)0)->owner_38) == 4, "ncpod owner_38");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, apply_40) == 0x40 &&
               sizeof(((struct CamNcpodStateView *)0)->apply_40) == 1, "ncpod apply_40");
_Static_assert(__builtin_offsetof(struct CamNcpodStateView, mode_41) == 0x41 &&
               sizeof(((struct CamNcpodStateView *)0)->mode_41) == 1, "ncpod mode_41");
CAM_PATCH u32 ncpod_entrypoint_12(void* state,s32 mode) {
    volatile struct CamNcpodStateView *pod = (volatile struct CamNcpodStateView *)state;
    u32 old = pod->mode_41;
    u32 result;

    if (old == 1u) {
        _ncpoddialog_entrypoint_3(pod->dialog_handle);
        pod->dialog_handle = 0;
    } else if (old == 2u) {
        _ncpoducam_entrypoint_6(pod->ucam_handle);
        pod->ucam_handle = 0;
    } else if (old == 3u) {
        _ncpodfixpos_entrypoint_1(pod->fixpos_handle);
        pod->fixpos_handle = 0;
    }
    result = (u32)mode & 255u;
    pod->mode_41 = (u8)mode;
    /* @recomp cam_request publishes request state after each original mode constructor
       (1-3) and cancels it for other modes. */
    if (result == 1u) {
        result = _ncpoddialog_entrypoint_2();
        pod->dialog_handle = (s16)result;
        cam_request((u32)state, 1);
    } else if (result == 2u) {
        result = _ncpoducam_entrypoint_0();
        pod->ucam_handle = (s16)result;
        cam_request((u32)state, 1);
    } else if (result == 3u) {
        result = _ncpodfixpos_entrypoint_0();
        pod->fixpos_handle = (s16)result;
        cam_request((u32)state, 1);
    } else {
        cam_request((u32)state, 0);
    }
    return result;
}
CAM_PATCH u32 ncpod_entrypoint_14(s32 handle,void* wrapper) {
    volatile struct CamNcpodStateView *pod =
        (volatile struct CamNcpodStateView *)ncpod_entrypoint_2((s16)handle);
    /* @recomp Join the wrapper sidecar and snapshot its request identity. */
    struct TooieCameraWrapper *w = cam_join((u32)pod, (u32)wrapper);
    u32 serial = 0;
    u32 session = 0;
    u32 birth = 0;
    u32 result = (u32)pod;
    u32 action = 2;
    u32 mode;

    if (w) {
        serial = w->pending_serial;
        session = w->session;
        birth = w->camera_birth;
    }

    mode = pod->mode_41;
    if (mode == 1u) {
        result = _ncpoddialog_entrypoint_1(pod->dialog_handle, wrapper);
        action = result;
    } else if (mode == 2u) {
        result = _ncpoducam_entrypoint_7(pod->ucam_handle, wrapper);
        action = result;
    } else if (mode == 3u) {
        result = _ncpodfixpos_entrypoint_6(pod->fixpos_handle, wrapper);
        action = result;
    }

    if (action != 4u && pod->apply_40) {
        void *auxiliary = func_800A940C(pod->owner_38);

        func_8010FE14(wrapper, (void *)pod->vector_18, (void *)pod->vector_24);
        /* @recomp Publish the applied request after the original transform application. */
        cam_apply((u32)pod, (u32)wrapper, serial, session, birth);
        func_800C5148(auxiliary, pod->parameter_30);
        /* Reread fov and scale after the external calls above. */
        if (pod->parameter_30 == 40.f && pod->parameter_34 != 1.f) {
            result = func_800C51A4(auxiliary, pod->parameter_34);
        } else {
            result = func_800C51A4(auxiliary, 1.f);
        }
    }
    return result;
}
