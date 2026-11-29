#ifndef TOOIE_CAMERA_INTERNAL_H
#define TOOIE_CAMERA_INTERNAL_H
#define TOOIE_CAMERA_GUEST 1
#include "camera_identity.h"
#define CAM_INLINE static __attribute__((always_inline)) inline
#define CAM_PATCH __attribute__((section(".recomp_patch"),noinline))
#define CAM_STATE tooie_camera_state
CAM_INLINE struct TooieCameraRecord* cam_find(u32 pointer) {
    u32 slot;

    for (slot = 0; slot < TOOIE_CAMERA_RECORDS; slot++) {
        struct TooieCameraRecord* record = &CAM_STATE.camera[slot];

        if (record->valid && record->pointer == pointer) {
            return record;
        }
    }
    return 0;
}
CAM_INLINE void cam_zero_record(struct TooieCameraRecord* record) {
    volatile u8* bytes = (volatile u8*)record;
    u32 index;

    for (index = 0; index < sizeof(*record); index++) {
        bytes[index] = 0;
    }
}
CAM_INLINE void cam_birth(u32 pointer) {
    struct TooieCameraRecord* existing = cam_find(pointer);
    struct TooieCameraRecord* record;
    u32 birth = CAM_STATE.control.next_birth;
    u32 slot;

    /* A reused pointer loses its old identity even when this birth is refused. */
    if (existing) {
        existing->valid = 0;
    }

    if (!pointer || pointer < 0x80000000u || pointer > 0x807FFE98u || (pointer & 3u)) {
        return;
    }
    if (!birth || birth == 0xFFFFFFFFu) {
        return;
    }

    for (slot = 0; slot < TOOIE_CAMERA_RECORDS; slot++) {
        if (!CAM_STATE.camera[slot].valid) {
            break;
        }
    }
    if (slot == TOOIE_CAMERA_RECORDS) {
        return;
    }

    record = &CAM_STATE.camera[slot];
    cam_zero_record(record);
    CAM_STATE.control.next_birth = birth + 1u;
    record->pointer = pointer;
    record->birth = birth;
    record->valid = 1;
}
CAM_INLINE void cam_retire(u32 pointer) {
    struct TooieCameraRecord* record = cam_find(pointer);

    if (record) {
        record->valid = 0;
    }
}
CAM_INLINE void cam_move(u32 old_pointer,u32 new_pointer) {
    struct TooieCameraRecord* moved = cam_find(old_pointer);
    struct TooieCameraRecord* collision;

    if (!moved) {
        return;
    }
    if (!new_pointer || new_pointer < 0x80000000u || new_pointer > 0x807FFE98u || (new_pointer & 3u)) {
        moved->valid = 0;
        return;
    }

    collision = cam_find(new_pointer);
    if (collision && collision != moved) {
        collision->valid = 0;
    }
    moved->pointer = new_pointer;
}
#endif
