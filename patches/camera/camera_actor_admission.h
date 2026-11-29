#ifndef TOOIE_CAMERA_ACTOR_ADMISSION_H
#define TOOIE_CAMERA_ACTOR_ADMISSION_H

#include "camera_projection_internal_04.h"
#include "../silo/actor_palette.h"

#if !defined(TOOIE_ACTOR_PALETTE) || (TOOIE_ACTOR_PALETTE != 0 && TOOIE_ACTOR_PALETTE != 1)
#error Explicit boolean TOOIE_ACTOR_PALETTE selection required
#endif

#if TOOIE_ACTOR_PALETTE || TOOIE_NPC665
#if !defined(TOOIE_PRE_BACKGROUND) || (TOOIE_PRE_BACKGROUND != 0 && TOOIE_PRE_BACKGROUND != 1)
#error Explicit boolean TOOIE_PRE_BACKGROUND selection required with actor palette
#endif
_Static_assert(TOOIE_CAMERA_ID_FIRST > 0u, "actor camera ID zero remains refusal");

extern volatile u32 D_8012D500, D_8012D558;

/* Preserve the existing actor route's enclosing WORLD-camera admission. */
CAM_INLINE u32 cam_actor_camera_id(u32 cursor) {
    struct TooieCameraControl* control = &CAM_STATE.control;
    struct TooieCameraProduction* saved;
    struct TooieCameraRecord* record;

#if TOOIE_PRE_BACKGROUND
    if (tooie_pre_background.pending.depth)
        return 0;
#endif

    if (D_8012D508 || control->latch)
        return 0;
    if ((cursor & 7u) || cursor < control->main_begin || cursor > control->main_end - 96u ||
        control->main_extra > TOOIE_CAMERA_EXTRA_BYTES - 48u)
        return 0;

    /* The record lookup precedes every test of the saved production. */
    saved = &CAM_STATE.saved;
    record = cam_find(saved->camera);

    if (control->epoch != tooie_render_bridge_state.epoch || !saved->valid ||
        saved->epoch != control->epoch)
        return 0;
    /* Still the live matrix, camera and view; view < 4 is checked before it indexes the record. */
    if (saved->matrix != D_8012D558 || saved->camera != D_8012D500 || saved->view >= 4u ||
        saved->view != (u32)D_80127674 ||
        saved->view != tooie_render_bridge_state.palette_context.view)
        return 0;
    if (saved->id < TOOIE_CAMERA_ID_FIRST || saved->id >= TOOIE_CAMERA_ID_END ||
        saved->policy != CAM_POLICY_WORLD ||
        saved->role != TOOIE_CAMERA_WORLD_INITIAL)
        return 0;
    if (!record || record->birth != saved->birth || record->revision != saved->revision ||
        record->view_id[saved->view] != saved->id || record->view_scale[saved->view] != saved->scale)
        return 0;

    return saved->id;
}
#endif


#endif
