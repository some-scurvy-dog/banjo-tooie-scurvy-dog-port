#ifndef TOOIE_CAMERA_REQUEST_INTERNAL_H
#define TOOIE_CAMERA_REQUEST_INTERNAL_H
#include "camera_internal_02.h"
extern volatile u32 D_801276D0[];
extern volatile u32 D_8007BF10[];
CAM_INLINE u32 cam_guest_span(u32 pointer,u32 size) {
    return pointer >= 0x80000000u && pointer <= 0x80800000u - size && !(pointer & 3u);
}
CAM_INLINE struct TooieCameraWrapper* cam_join(u32 state,u32 expected_wrapper) {
    u32 owner;
    u32 wrapper_pointer;
    u32 camera_pointer;
    s32 handle;
    struct TooieCameraWrapper* wrapper;
    struct TooieCameraRecord* camera_record;

    if (!cam_guest_span(state, 0x48u)) {
        return 0;
    }
    owner = *(volatile u32*)(state + 0x38u);
    if (owner >= 8u) {
        return 0;
    }

    /* Owner's wrapper result slot, D_801276D0 + 0x58 + owner * 4. */
    wrapper_pointer = D_801276D0[0x58u / 4u + owner];
    if (expected_wrapper && expected_wrapper != wrapper_pointer) {
        return 0;
    }
    if (!cam_guest_span(wrapper_pointer, 0x40u)) {
        return 0;
    }

    wrapper = cam_wrapper(wrapper_pointer);
    if (!wrapper || wrapper->owner != owner || wrapper->mode != 8u) {
        return 0;
    }
    if (*(volatile u32*)(wrapper_pointer + 0x1Cu) != owner) {
        return 0;
    }
    if (*(volatile s16*)(wrapper_pointer + 0x16u) != 8) {
        return 0;
    }

    handle = *(volatile s16*)(wrapper_pointer + 0x14u);
    if (handle <= 0 || handle >= 250 || wrapper->handle != (u32)handle) {
        return 0;
    }
    if (D_8007BF10[(u32)handle * 2u] != state) {
        return 0;
    }

    /* Owner's camera slot, D_801276D0 + 0x38 + owner * 4. */
    camera_pointer = *(volatile u32*)wrapper_pointer;
    if (camera_pointer != D_801276D0[0x38u / 4u + owner]) {
        return 0;
    }

    camera_record = cam_find(camera_pointer);
    if (!camera_record || camera_record->birth != wrapper->camera_birth) {
        return 0;
    }
    return wrapper;
}
CAM_INLINE void cam_request(u32 state,u32 supported) {
    struct TooieCameraWrapper* wrapper;
    u32 slot;
    u32 serial;

    /* Every valid wrapper whose state or pending state is this state loses its pending identity. */
    for (slot = 0; slot < 8; slot++) {
        struct TooieCameraWrapper* candidate = &CAM_STATE.wrapper[slot];

        if (candidate->valid &&
            (candidate->state == state || candidate->pending_state == state)) {
            cam_pending_clear(candidate);
        }
    }

    wrapper = cam_join(state, 0);
    if (!wrapper) {
        return;
    }

    wrapper->state = state;
    cam_pending_clear(wrapper);
    if (!supported) {
        return;
    }

    serial = CAM_STATE.control.next_serial;
    if (!serial || serial == 0xFFFFFFFFu) {
        return;
    }
    CAM_STATE.control.next_serial = serial + 1u;
    wrapper->pending_serial = serial;
    wrapper->pending_state = state;
    wrapper->pending_birth = wrapper->camera_birth;
    wrapper->pending_session = wrapper->session;
}
CAM_INLINE void cam_apply(u32 state,u32 wrapper_pointer,u32 serial,u32 session,u32 birth) {
    /* The join runs first, even for serial 0. */
    struct TooieCameraWrapper* wrapper = cam_join(state, wrapper_pointer);

    if (!wrapper || !serial || wrapper->session != session || wrapper->camera_birth != birth) {
        return;
    }
    if (wrapper->pending_serial != serial || wrapper->pending_state != state ||
        wrapper->pending_session != session || wrapper->pending_birth != birth) {
        return;
    }

    cam_pending_clear(wrapper);
    /* Live guest camera pointer at wrapper + 0, read after the clear. */
    cam_revision(*(volatile u32*)wrapper_pointer);
}
#endif
