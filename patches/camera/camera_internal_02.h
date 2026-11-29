#ifndef TOOIE_CAMERA_INTERNAL_02_H
#define TOOIE_CAMERA_INTERNAL_02_H
#include "camera_internal.h"
CAM_INLINE void cam_revision(u32 pointer) {
    struct TooieCameraRecord* record = cam_find(pointer);
    u32 view;

    if (!record) {
        return;
    }
    if (record->revision == 0xFFFFFFFEu) {
        record->valid = 0;
        return;
    }

    record->revision++;
    /* view_scale is deliberately retained. */
    for (view = 0; view < 4; view++) {
        record->view_id[view] = 0;
        record->seen_epoch[view] = 0;
        record->seen_role[view] = 0;
    }
}
CAM_INLINE void cam_copy_revision(u32 destination,u32 source) {
    struct TooieCameraBackup* backup = &CAM_STATE.backup;

    /* A valid depth-1 backup copy, or its restore copy, keeps the destination revision. */
    if (CAM_STATE.control.backup_depth == 1u && backup->valid &&
        ((destination == backup->destination && source == backup->source) ||
         (destination == backup->source && source == backup->destination))) {
        return;
    }
    cam_revision(destination);
}
CAM_INLINE struct TooieCameraWrapper* cam_wrapper(u32 pointer) {
    u32 slot;

    for (slot = 0; slot < 8; slot++) {
        struct TooieCameraWrapper* wrapper = &CAM_STATE.wrapper[slot];

        if (wrapper->valid && wrapper->pointer == pointer) {
            return wrapper;
        }
    }
    return 0;
}
CAM_INLINE void cam_pending_clear(struct TooieCameraWrapper* w) {
    w->pending_serial = 0;
    w->pending_state = 0;
    w->pending_birth = 0;
    w->pending_session = 0;
}
CAM_INLINE void cam_wrapper_birth(u32 pointer,u32 camera,u32 owner) {
    struct TooieCameraWrapper* existing = cam_wrapper(pointer);
    struct TooieCameraRecord* camera_record = cam_find(camera);
    struct TooieCameraWrapper* wrapper;
    volatile u8* bytes;
    u32 stamp = CAM_STATE.control.next_session;
    u32 slot;
    u32 index;

    /* A reused pointer loses its old wrapper identity even when this birth is refused. */
    if (existing) {
        existing->valid = 0;
    }

    if (!pointer || pointer < 0x80000000u || pointer > 0x807FFFC0u || (pointer & 3u) ||
        !camera_record || owner >= 8u) {
        return;
    }
    if (!stamp || stamp == 0xFFFFFFFFu) {
        return;
    }

    for (slot = 0; slot < 8; slot++) {
        if (!CAM_STATE.wrapper[slot].valid) {
            break;
        }
    }
    if (slot == 8) {
        return;
    }

    wrapper = &CAM_STATE.wrapper[slot];
    bytes = (volatile u8*)wrapper;
    for (index = 0; index < sizeof(*wrapper); index++) {
        bytes[index] = 0;
    }
    wrapper->pointer = pointer;
    wrapper->owner = owner;
    wrapper->camera_birth = camera_record->birth;
    wrapper->session = stamp;
    wrapper->mode = 0xFFFFFFFFu; /* one factory-initialization transition, then ordinary modes */
    CAM_STATE.control.next_session = stamp + 1u;
    wrapper->valid = 1;
}
CAM_INLINE void cam_wrapper_mode(u32 pointer,u32 mode) {
    struct TooieCameraWrapper* wrapper = cam_wrapper(pointer);
    u32 stamp;

    if (!wrapper) {
        return;
    }

    cam_pending_clear(wrapper);
    wrapper->state = 0;
    wrapper->handle = 0;

    /* The constructor's first transition to mode 1 keeps the birth session. */
    if (wrapper->mode == 0xFFFFFFFFu && mode == 1u) {
        wrapper->mode = 1u;
        return;
    }

    stamp = CAM_STATE.control.next_session;
    if (!stamp || stamp == 0xFFFFFFFFu) {
        wrapper->valid = 0;
        return;
    }
    wrapper->session = stamp;
    CAM_STATE.control.next_session = stamp + 1u;
    wrapper->mode = mode;
}
CAM_INLINE void cam_wrapper_handle(u32 pointer,s32 handle) {
    struct TooieCameraWrapper* wrapper = cam_wrapper(pointer);

    if (wrapper) {
        wrapper->handle = (u32)handle;
    }
}
CAM_INLINE void cam_wrapper_retire(u32 pointer) {
    struct TooieCameraWrapper* wrapper = cam_wrapper(pointer);

    if (wrapper) {
        cam_pending_clear(wrapper);
        wrapper->valid = 0;
    }
}
CAM_INLINE void cam_wrapper_move(u32 old_pointer,u32 new_pointer,u32 camera) {
    struct TooieCameraWrapper* moved = cam_wrapper(old_pointer);
    struct TooieCameraRecord* camera_record = cam_find(camera);
    struct TooieCameraWrapper* collision;

    if (!moved) {
        return;
    }
    /* A rejected destination or a different camera lifetime ends the wrapper identity. */
    if (new_pointer < 0x80000000u || new_pointer > 0x807FFFC0u || (new_pointer & 3u) ||
        !camera_record || camera_record->birth != moved->camera_birth) {
        moved->valid = 0;
        return;
    }

    collision = cam_wrapper(new_pointer);
    if (collision && collision != moved) {
        collision->valid = 0;
    }
    moved->pointer = new_pointer;
}
#endif
