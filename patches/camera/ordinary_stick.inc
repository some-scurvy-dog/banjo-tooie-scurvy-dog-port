/* Included by camera_lifecycle.c. BK ec859632 camera_and_axis_inversion_patches.c
 * 240-286 adds game-time yaw, 289-353 interpolates game zoom parameters,
 * 497-545 returns control to changed digital zoom. Tooie has per-owner
 * components, terrain rows and collision limits. Use its setters and never
 * write the final eye or the player's discrete C-down selection. */
#include "orbit_zoom.h"

typedef struct OrbitPlayer {
    u8 unused[0x38];
    OrbitRows* controls;
    u8 unused3c[0x148];
    s32 slot;
} OrbitPlayer;
typedef struct OrbitPad {
    u16 current, previous, pressed, released;
    f32 stick[2];
} OrbitPad;
#ifdef TOOIE_CAMERA_GUEST
_Static_assert(__builtin_offsetof(OrbitPlayer, slot) == 0x184 &&
               __builtin_offsetof(OrbitRows, values) == 8 &&
               __builtin_offsetof(OrbitRows, horizontal) == 0x2C &&
               __builtin_offsetof(OrbitRows, pitch_range) == 0x34 &&
               __builtin_offsetof(OrbitRows, restrict_third) == 0x39 &&
               __builtin_offsetof(OrbitRows, blocked) == 0x3B &&
               sizeof(OrbitPad) == 0x10, "player, zoom row and pad fields");
#endif

extern OrbitPlayer* D_80135490[8];
extern u8 D_801354B0[8], D_80079D6C[4];
extern OrbitPad D_80079AF8[4];
extern u32 func_800F54E4(void);
extern s32 func_800A9CAC(void);
extern s32 bakey_getControllerIndex(OrbitPlayer*);
extern s32 func_800F3ED0(OrbitPlayer*);
extern f32 _batimer_get(OrbitPlayer*, s32);
extern f32 func_800D8FF8(void);
extern struct CameraSampleChild* func_800A4CA8(OrbitPlayer*);
extern s32 func_800A4D40(OrbitPlayer*);
extern s32 func_8009CC68(OrbitPlayer*);
extern s32 func_800F65D0(s32);
extern s32 bainput_func_80097B4C(OrbitPlayer*);
extern s32 bainput_should_rotate_camera_left(OrbitPlayer*);
extern s32 bainput_should_rotate_camera_right(OrbitPlayer*);
extern s32 bainput_isEnabled(OrbitPlayer*, s32);
extern s32 func_80110EFC(struct CameraSampleChild*, s32);
extern s32 func_801111D0(struct CameraSampleChild*, f32);
extern void func_80112D90(struct CameraSampleChild*, f32, f32, s32, s32);
extern void func_80112E50(struct CameraSampleChild*, f32, s32);
extern f32 func_800136E4(f32);
extern f32 func_800F1DCC(f32, f32);
extern void func_80110CC0(struct CameraSampleChild*, f32, f32, f32, f32);
extern void func_80115564(struct CameraSampleChild*);
extern void func_800A3BA8(OrbitPlayer*, s32);
extern int tooie_orbit_state_allows_stick(void* player);
extern int tooie_camera_sensitivity(void);
extern void _ncbaswim_entrypoint_3(void*);
extern void _ncbaclimb_entrypoint_3(void*);
extern void _ncbafly_entrypoint_3(void*);
extern OrbitPlayer* func_800F53D0(s32);
extern s32 func_80092BC4(OrbitPlayer*);
extern f32 func_80092BD0(OrbitPlayer*);
extern f32 func_800F5F24(u32);

/* One port-0 sample scoped to A4B08, plus the last zoom command for that
 * slot. No player, camera or component pointer is stored between updates. */
static struct {
    u32 pending, zoom_owner, armed, controller_owner; /* slot + 1, zero means absent */
    f32 x, y, position, sent[3];
    s32 profile, selected, last, digital_yaw;
    u32 yaw_owner;
    f32 sent_yaw;
    s32 mode, sensitivity;
    u32 flight_owner;
    f32 flight_delta, flight_heading;
    s32 flight_started;
} orbit;

void tooie_orbit_reset(void) {
    orbit.controller_owner = orbit.flight_owner = 0;
    orbit.flight_started = 0;
    orbit.mode = -1;
    orbit.pending = 0;
    orbit.zoom_owner = 0;
    orbit.armed = 0;
    orbit.yaw_owner = 0;
}

void tooie_orbit_retire(void* player) {
    if ((orbit.controller_owner && D_80135490[orbit.controller_owner - 1] == player) ||
        (orbit.armed && D_80135490[orbit.armed - 1] == player) ||
        (orbit.pending && D_80135490[orbit.pending - 1] == player) ||
        (orbit.zoom_owner && D_80135490[orbit.zoom_owner - 1] == player)) {
        tooie_orbit_reset();
    }
}

static int orbit_linked(struct CameraWrapperPrefix* wrapper, struct CameraSampleChild* child) {
    return wrapper && child && (u32)child == wrapper->mode2_child &&
           child->wrapper == wrapper && child->owner == wrapper->owner;
}

static int orbit_active_mode(struct CameraWrapperPrefix* wrapper, struct CameraSampleChild* child) {
    if (!wrapper || wrapper->mode != 2 || !orbit_linked(wrapper, child) ||
        !child->enabled || child->first || child->skip || !tooie_camera_row_exists(child->mode)) {
        return 0;
    }
    const struct CameraModeRow* row = &D_801247A0[child->mode];
    // Flight builds its heading separately, without a ground pivot gate.
    if (row->update == (u32)_ncbafly_entrypoint_3) return 1;
    return row->gate && (row->update == (u32)_ncbapivot_entrypoint_3 ||
        row->update == (u32)_ncbaswim_entrypoint_3 || row->update == (u32)_ncbaclimb_entrypoint_3);
}

static int orbit_controls_enabled(OrbitPlayer* player) {
    return func_800A4D40(player) && !func_8009CC68(player) &&
           func_800F65D0(player->slot) && !player->controls->blocked;
}

/* @tooie The pad update has the current physical buttons, including Z.
 * Check the live camera here without consulting the previous pad's edges.
 * A retained, disabled child or a different player cannot own this read. */
int tooie_orbit_uses_stick(void) {
    // Digital rotation takes priority without turning the same held
    // stick into a fresh C-button press.
    if (!orbit.controller_owner) return 0;
    u32 slot = func_800F54E4();
    if (slot >= 8 || orbit.controller_owner != slot + 1 || D_801354B0[slot]) return 0;
    OrbitPlayer* player = D_80135490[slot];
    if (!player || (u32)player->slot != slot || !player->controls || player->controls->special) return 0;
    struct CameraWrapperPrefix* wrapper = func_800A4C88(player);
    if (!wrapper || !orbit_active_mode(wrapper, (struct CameraSampleChild*)wrapper->mode2_child)) return 0;
    return tooie_orbit_state_allows_stick(player) && bakey_getControllerIndex(player) == 0 &&
           orbit_controls_enabled(player);
}

/* 111D0 uses class 1 and priority 2. R uses class 2 at the same priority.
 * Never retarget a command taken over by R, collision or another owner. */
typedef struct OrbitAngles {
    u8 unused[0x0C];
    s16 kind, priority;
    f32 desired, current;
} OrbitAngles;

static int orbit_owns_yaw(struct CameraSampleChild* child) {
    OrbitAngles* angles = (OrbitAngles*)child->angular;
    return angles && angles->kind == 1 && angles->priority == 2 &&
           angles->desired == orbit.sent_yaw;
}

static int orbit_completed_yaw(struct CameraSampleChild* child) {
    OrbitAngles* angles = (OrbitAngles*)child->angular;
    return angles && angles->kind == 0 && angles->current == orbit.sent_yaw &&
           angles->desired == orbit.sent_yaw;
}

static void orbit_stop_yaw(void) {
    if (!orbit.yaw_owner) return;
    u32 slot = orbit.yaw_owner - 1;
    orbit.yaw_owner = 0;
    OrbitPlayer* player = D_80135490[slot];
    if (!player || (u32)player->slot != slot) return;
    struct CameraSampleChild* child = func_800A4CA8(player);
    if (orbit_active_mode(func_800A4C88(player), child) && orbit.mode == child->mode && orbit_owns_yaw(child)) {
        /* Zero offset from the live interpolator. No eye write or synthetic
         * digital release correction from 14D98 / 14DD8. */
        func_80112E50(child, 0.0f, 2);
    }
}

static s32 orbit_rotate(OrbitPlayer* player, struct CameraSampleChild* child, f32 delta) {
    OrbitAngles* angles = (OrbitAngles*)child->angular;
    if (!angles) return 0;
    s32 result = 1;
    if (orbit.yaw_owner && (orbit_owns_yaw(child) || orbit_completed_yaw(child))) {
        // Advance both operands. The original angular update still owns
        // priority, damping, collision and the final camera placement.
        f32 next = func_800136E4(angles->desired + delta);
        func_80112D90(child, next, 45.0f, 1, 2);
        if (angles->kind == 1 && angles->priority == 2 && angles->desired == next)
            angles->current = func_800136E4(angles->current + delta);
    } else {
        orbit.yaw_owner = 0;
        if (angles->kind != 0) return 0;
        result = func_801111D0(child, delta);
        if (result && angles->kind == 1 && angles->priority == 2)
            angles->current = angles->desired;
    }
    if (result && angles->kind == 1 && angles->priority == 2) {
        orbit.yaw_owner = (u32)player->slot + 1;
        orbit.sent_yaw = angles->desired;
    }
    return result;
}

/* Restore only our own target. A digital selection, collision correction or
 * game command that already replaced it wins. No snap of the current eye. */
static void orbit_release(void) {
    if (!orbit.zoom_owner) return;
    u32 slot = orbit.zoom_owner - 1;
    orbit.zoom_owner = 0;
    OrbitPlayer* player = D_80135490[slot];
    if (!player || (u32)player->slot != slot || !player->controls) return;
    struct CameraSampleChild* child = func_800A4CA8(player);
    if (orbit_active_mode(func_800A4C88(player), child) && orbit.mode == child->mode && child->distance &&
        orbit_same_target(child->distance, orbit.sent)) {
        func_800A3BA8(player, 0);
    }
}

void tooie_orbit_cancel(void* player) {
    if (orbit.yaw_owner && D_80135490[orbit.yaw_owner - 1] == player) orbit_stop_yaw();
    if (orbit.flight_owner && D_80135490[orbit.flight_owner - 1] == player) orbit.flight_owner = 0;
    if (orbit.armed && D_80135490[orbit.armed - 1] == player) orbit.armed = 0;
    if (orbit.pending && D_80135490[orbit.pending - 1] == player) orbit.pending = 0;
    if (orbit.zoom_owner && D_80135490[orbit.zoom_owner - 1] == player) orbit_release();
}

static f32 orbit_axis(f32 value) {
    if (value > 0.2f) return (value - 0.2f) / 0.8f;
    if (value < -0.2f) return (value + 0.2f) / 0.8f;
    return 0.0f;
}

void tooie_orbit_begin(void* self) {
    OrbitPlayer* player = (OrbitPlayer*)self;
    f32 x = 0.0f, y = 0.0f;
    s32 available = tooie_camera_stick(&x, &y);
    u32 slot = func_800F54E4();
    // Record the live controlled player even before the first neutral
    // sample. Connecting with the stick held must not select digital zoom.
    if (slot < 8 && D_80135490[slot] == player && (u32)player->slot == slot && !D_801354B0[slot])
        orbit.controller_owner = slot + 1;
    if (orbit.flight_owner && orbit.flight_owner != slot + 1) orbit.flight_owner = 0;
    if (!available && !orbit.flight_owner && !orbit.armed && !orbit.zoom_owner && !orbit.yaw_owner) return;
    if (orbit.yaw_owner && orbit.yaw_owner != slot + 1) orbit_stop_yaw();
    if (slot >= 8 || !D_80135490[slot] || orbit.armed != slot + 1) orbit.armed = 0;
    if (orbit.zoom_owner && orbit.zoom_owner != slot + 1) orbit_release();
    if (slot >= 8 || D_80135490[slot] != player) return;
    orbit.pending = 0;
    /* Crouch and egg commands retain digital controls. Respect the
     * current Z chord and independent C inputs before moving the camera. */
    u16 buttons = D_80079AF8[0].current | D_80079AF8[0].pressed;
    if (!available || (u32)player->slot != slot || D_801354B0[slot] || func_800A9CAC() ||
        bakey_getControllerIndex(player) != 0 || !D_80079D6C[0] ||
        (buttons & (Z_TRIG | U_CBUTTONS | D_CBUTTONS)) ||
        !(x >= -1.0f && x <= 1.0f && y >= -1.0f && y <= 1.0f)) {
        orbit.flight_owner = orbit.armed = 0;
        orbit_stop_yaw();
        orbit_release();
        return;
    }
    orbit.pending = slot + 1;
    orbit.digital_yaw = buttons & (R_TRIG | L_CBUTTONS | R_CBUTTONS);
    orbit.x = orbit_axis(x);
    orbit.y = orbit_axis(y);
    orbit.sensitivity = tooie_camera_sensitivity();
    if (orbit.sensitivity < 1 || orbit.sensitivity > 10) orbit.sensitivity = 3;
}

static void orbit_update_zoom(OrbitPlayer* player, struct CameraSampleChild* child, f32 dt) {
    OrbitRows* rows = player->controls;
    if (!orbit.zoom_owner && orbit.y == 0.0f) return;
    if (!orbit_zoom_allowed(rows) || !child->distance || !bainput_isEnabled(player, 5) ||
        func_800F3ED0(player) == 4 || _batimer_get(player, 7) != 0.0f) {
        orbit_release();
        return;
    }
    /* A3DB8 can replace rows on a terrain transition. 10F44 can also
     * reselect a row after collision. Never integrate across either one. */
    if (orbit.zoom_owner && (orbit.profile != rows->profile ||
        orbit.selected != rows->selected || orbit.last != orbit_last_row(rows) ||
        !orbit_same_target(child->distance, orbit.sent))) {
        orbit_release();
        return;
    }
    if (orbit.y == 0.0f) return;
    if (!orbit.zoom_owner) {
        f32 stock[3];
        orbit_target(rows, (f32)rows->selected, stock);
        if (!orbit_same_target(child->distance, stock)) return;
        orbit.position = (f32)rows->selected;
        orbit.profile = rows->profile;
        orbit.selected = rows->selected;
        orbit.last = orbit_last_row(rows);
    }
    f32 next = orbit_advance(rows, orbit.position, orbit.y, dt, orbit.sensitivity);
    if (next == orbit.position) return;
    orbit.position = next;
    orbit_target(rows, next, orbit.sent);
    /* A3BA8's actual five arguments. 1539C derives the two distance limits
     * and 15D08 the angular limits. Original damping and probes run later. */
    func_80110CC0(child, orbit.sent[0], orbit.sent[1], orbit.sent[2], (f32)rows->pitch_range);
    /* @tooie Publish both new bounds just as A3BA8 does for a C-down
     * selection. Otherwise the old inner limit can hold the camera close
     * while the outer limit expands. The pivot still moves the eye. */
    func_80115564(child);
    orbit.zoom_owner = (u32)player->slot + 1;
}

static s32 orbit_input(OrbitPlayer* player, struct CameraSampleChild* child) {
    if (!orbit.pending || (u32)player->slot != orbit.pending - 1 ||
        D_80135490[orbit.pending - 1] != player || !orbit_active_mode(func_800A4C88(player), child)) {
        return 0;
    }
    if (orbit.mode != child->mode) {
        // Never restore a previous mode's ground distance into a retained
        // climb, flight or swimming child, even if the row bytes match.
        orbit.yaw_owner = orbit.zoom_owner = orbit.flight_owner = 0;
        orbit.mode = child->mode;
    }
    f32 dt = func_800D8FF8();
    if (!(dt > 0.0f && dt <= 1.0f)) return 0;
    if (orbit.digital_yaw) {
        orbit_stop_yaw();
        orbit.flight_owner = orbit.armed = orbit.pending = 0;
        return 0;
    }
    orbit.armed = orbit.pending;
    orbit.pending = 0;
    const u32 update = D_801247A0[child->mode].update;
    const f32 delta = orbit.x * 40.0f * (f32)orbit.sensitivity * dt;
    const int turning = orbit.x != 0.0f && bainput_isEnabled(player, orbit.x < 0.0f ? 0 : 1);
    if (update == (u32)_ncbafly_entrypoint_3) {
        // Flight supplies heading directly to the spherical placement
        // calculation. Preserve the flight target, pitch and distance.
        if (!turning) {
            if (orbit.x != 0.0f) orbit.flight_owner = 0;
            return orbit.flight_owner != 0;
        }
        if (!orbit.flight_owner) {
            orbit.flight_started = 0;
            orbit.flight_delta = 0;
        }
        orbit.flight_owner = orbit.armed;
        orbit.flight_delta = func_800136E4(orbit.flight_delta + delta);
        return 1;
    }
    if (update == (u32)_ncbapivot_entrypoint_3)
        orbit_update_zoom(player, child, dt);
    if (!turning) {
        if (update == (u32)_ncbaswim_entrypoint_3 && orbit.x == 0 && orbit.yaw_owner &&
            (orbit_owns_yaw(child) || orbit_completed_yaw(child))) {
            func_80112D90(child, orbit.sent_yaw, 45.0f, 1, 2);
            return 1;
        }
        orbit_stop_yaw();
        return 0;
    }
    return orbit_rotate(player, child, delta);
}

/* Keep the ordinary heading calculation for digital recenter, climbing,
 * other players and every non-flight call. The flight solver adds its
 * half-turn and performs the original collision tests after this query. */
CAM_PATCH f32 func_801112B0(struct CameraSampleChild* child) {
    OrbitPlayer* player = func_800F53D0(child->owner);
    f32 heading = func_80092BC4(player) ? func_80092BD0(player) - 180.0f :
        func_800F5F24(child->owner);
    if (!orbit.flight_owner || !player || (u32)child->owner != orbit.flight_owner - 1 ||
        D_80135490[orbit.flight_owner - 1] != player || child->mode != orbit.mode ||
        !orbit_active_mode(func_800A4C88(player), child) ||
        D_801247A0[child->mode].update != (u32)_ncbafly_entrypoint_3) return heading;
    if (!orbit.flight_started) {
        orbit.flight_heading = heading;
        orbit.flight_started = 1;
    }
    return func_800136E4(orbit.flight_heading + orbit.flight_delta);
}

void tooie_orbit_end(void* self) {
    OrbitPlayer* player = (OrbitPlayer*)self;
    if (!orbit.pending || D_80135490[orbit.pending - 1] != player) return;
    // The special player branch can skip the normal digital camera call.
    // Consume once after mode selection, preserving special target setup.
    struct CameraSampleChild* child = func_800A4CA8(player);
    if (orbit_active_mode(func_800A4C88(player), child) &&
        D_801247A0[child->mode].update != (u32)_ncbapivot_entrypoint_3 &&
        player->controls && !player->controls->special && orbit_controls_enabled(player) &&
        !bainput_func_80097B4C(player) && !orbit.digital_yaw)
        orbit_input(player, child);
    if (orbit.pending) tooie_orbit_cancel(self);
}

static s32 orbit_digital(OrbitPlayer* player, struct CameraSampleChild* child, s32 command) {
    if (orbit.pending && orbit.pending - 1 == (u32)player->slot &&
        D_80135490[orbit.pending - 1] == player) {
        orbit_stop_yaw();
        orbit.flight_owner = orbit.armed = orbit.pending = 0;
    }
    return func_80110EFC(child, command);
}

/* A7 1E7D460, original A4878. Both command-2 branches and both digital
 * directions keep their original priority and return value. */
CAM_PATCH s32 func_800A4878(OrbitPlayer* player) {
    struct CameraSampleChild* child = func_800A4CA8(player);
    if (player->controls->special) return func_80110EFC(child, 2);
    if (!orbit_controls_enabled(player)) return 0;
    if (bainput_func_80097B4C(player)) return orbit_digital(player, child, 2);
    if (bainput_should_rotate_camera_left(player)) return orbit_digital(player, child, 0);
    if (bainput_should_rotate_camera_right(player)) return orbit_digital(player, child, 1);
    return orbit_input(player, child);
}
