/* Optional independent right-stick controls for the original Banjo-Tooie
 * roaming first-person update. The original guest channel, camera, animation,
 * physics and outer pitch owners remain in charge and are called unchanged.
 *
 * The five bs/firstp PATCH functions reconstruct original bodies from
 * Allomgie's banjo-tooie decomp (A4 40467f7f). The sixth, func_800991B0, is
 * the whole core2 player update from Allomgie A7 7f7bedd
 * src/core2/1E72180.c:279; it calls the capture provider itself, between
 * bakey_update and bastick_update. Port additions are marked @recomp.
 *
 * BK predecessor (Banjo-Kazooie recomp camera_and_axis_inversion_patches.c at
 * dbd52154, bsDroneLook_update): guest C keeps eligibility and inversion and
 * leaves the inherited game update visible, while native imports return only
 * settings and axes. Only that division of responsibility is reused here; BK's
 * deadzone, limits, defaults and timings do not apply to Tooie.
 *
 * BK predecessor for the caller (Banjo: Recompiled ec859632
 * patches/culling_patches.c, actor_predrawMethod): a whole RECOMP_PATCH of an
 * original core caller keeps every original call, including its indirect
 * callback, in order and adds the port call beside the step it affects. */
#include "common.h"
#include "maps.h"
#include "overlays/ba/stick.h"
#include "overlays/ba/key.h"
#include "overlays/bs/state.h"
#include "overlays/ba/statetimer.h"
#include "overlays/ba/roll.h"
#include "overlays/ba/anim.h"
#include "overlays/ba/cough.h"
#include "core2/1E66990.h"
#include "core2/1EAD6C0.h"
#include "core2/1EB3750.h"
#include "first_person_aim_abi.h"
#include "details_hooks.h"
#include "types/first_person_state.h"

#define PATCH __attribute__((section(".recomp_patch"), noinline))
#define HELPER __attribute__((noinline))
#define INLINE static __attribute__((always_inline)) inline

/* Original engine queries used by capture admission. */
extern s32 func_800EA05C(void); /* current map */
extern s32 func_800A9CAC(void); /* demo/replay playback */
extern s32 func_80091E80(PlayerState*, s32); /* player permission flag */

/* Native absolute import 0x8F000038. o32 returns the high word in v0 and the
 * low word in v1; see first_person_aim_abi.h. */
extern u64 tooie_baseline_first_person_aim(void);

/* Original firstp channel/ramp owners. */
extern void func_80804488_bsfirstp(PlayerState*, s32, s32, void*);
extern void func_808045FC_bsfirstp(void*, f32);

/* Original cursor, camera, animation and physics owners. */
extern void _baeggcursor_entrypoint_10(PlayerState*, f32, f32);
extern void func_80801928_bsfirstp(PlayerState*);
extern void func_80801DC0_bsfirstp(PlayerState*);
extern void func_808023A0_bsfirstp(PlayerState*);
extern void func_80808DB0_bsfirstp(PlayerState*);
extern void func_80809D24_bsfirstp(PlayerState*);
extern void func_80800830_bsfirstp(PlayerState*);
extern void func_80808EF0_bsfirstp(PlayerState*);
extern void func_80802F20_bsfirstp(PlayerState*);

/* Original yaw and pitch owners. */
extern void func_80809A10_bsfirstp(PlayerState*);
extern void func_80809A7C_bsfirstp(PlayerState*);
extern void func_8080682C_bsfirstp(PlayerState*);
extern f32 func_808068E8_bsfirstp(PlayerState*);
extern f32 func_80809D94_bsfirstp(PlayerState*);
extern f32 func_80806AD0_bsfirstp(PlayerState*, f32, f32);
extern f32 func_80013728(f32);
extern f32 func_800F122C(f32, f32, f32);

/* Original core2 owners called by the player update func_800991B0. A7 has no
 * public header declaration for these; the call shapes are those of A7
 * src/core2/1E72180.c:279-410 and the original assembly. Every call passes the
 * player record in a0. A7's own definitions spell that pointer variously
 * (s32, int*, void*, Actor*, the 1E72180.c-local LocalPlayer); PlayerState*
 * is used here, and u8* is kept where A7 itself uses u8*. Results are declared
 * only where the original tests v0. */
extern s32 func_800EA068(s32); /* A7 overlays/gc/mapDll.c:25 */
extern void func_80092AB0(PlayerState*); /* A7 core2/1E6B900.c:540 */
extern void func_80099970(u8*); /* A7 core2/1E72EA0.c:187 */
extern void func_8009CF04(PlayerState*);
extern void func_800A0DDC(PlayerState*);
/* A7 src/overlays/ba/input.h:50 declares bainput_update, but that header's
 * include guard is __BA_KEY_H__, the same guard as overlays/ba/key.h above, so
 * its declarations never reach this file. */
extern void bainput_update(PlayerState*);
extern s32 func_8009AD78(PlayerState*, s32); /* A7 core2/1E6B900.c:19 */
extern void _baduo_entrypoint_13(PlayerState*);
extern void func_8009E83C(PlayerState*);
extern s32 func_8008E454(PlayerState*); /* A7 core2/1E66990.c:527 */
extern void func_8009B590(PlayerState*);
extern void _batranslate_entrypoint_4(PlayerState*);
extern void func_8009C25C(PlayerState*);
extern void func_8009561C(PlayerState*); /* A7 core2/1E6EC70.c:135 */
extern void func_80095C94(PlayerState*);
extern void func_8009BF34(PlayerState*);
extern void func_8009D088(PlayerState*);
extern void func_80091110(u8*); /* A7 core2/1E6A730.c:115 */
extern void func_800A2060(PlayerState*);
extern void func_800987CC(PlayerState*); /* A7 core2/1E71B00.c:202 */
extern void func_80090A4C(PlayerState*);
extern void func_800951F4(PlayerState*);
extern void _badust_entrypoint_13(PlayerState*);
extern void func_8009C08C(PlayerState*);
extern void func_8008E6F0(PlayerState*);
extern void _bahold_entrypoint_3(PlayerState*);
extern void func_800A10A0(PlayerState*);
extern void func_8009BDE4(PlayerState*);
extern void func_800A3A80(PlayerState*); /* A7 core2/1E7BFA0.c:795 */
extern void func_800A4B08(PlayerState*);
extern void func_80094864(PlayerState*); /* A7 core2/1E6B900.c:1536 */
extern void _badeathmatch_entrypoint_3(PlayerState*);
extern void _baeggcursor_entrypoint_11(PlayerState*);
extern void _bainvisible_entrypoint_6(PlayerState*);
extern void _bamum_entrypoint_3(PlayerState*);
extern void _bafpctrl_entrypoint_15(PlayerState*);
extern void _basquash_entrypoint_4(PlayerState*);
extern void _bashoes_entrypoint_13(PlayerState*);
extern void func_80093448(PlayerState*); /* A7 core2/1E6B900.c:918 */
extern void func_800A2534(PlayerState*);
/* A7 core2/1E66990.c:282 defines this as returning void, but both A7 callers
 * test its result and the original assembly branches on v0 (0x800994E0). */
extern s32 func_8008DAA8(PlayerState*);
extern void func_800A18E8(PlayerState*); /* A7 core2/1E7AB30.c:266 */
extern void func_80091F30(PlayerState*);
extern void func_800989E4(PlayerState*); /* A7 core2/1E72180.c:52 */

/* Patched below, called earlier by the common update. */
void func_808099B4_bsfirstp(PlayerState* self);

struct ModernFpsPacket {
    f32 right_x;
    f32 right_y;
};

/* One captured sample, consumed by exactly one common update. */
struct ModernFpsScope {
    PlayerState* sampled;
    PlayerState* active_owner;
    BaStick* stick;
    struct ModernFpsPacket packet;
    s32 pending;
    BanjoStateId state;
};

__attribute__((section(".data"), aligned(4)))
struct ModernFpsScope tooie_modern_fps_scope = {0};

_Static_assert(sizeof(void*) == 4, "o32 pointer");
_Static_assert(sizeof(f32) == 4, "o32 float");
_Static_assert(sizeof(struct ModernFpsPacket) == 8, "o32 packet");
_Static_assert(__builtin_offsetof(PlayerState, state) == 0x120, "state owner");
_Static_assert(__builtin_offsetof(PlayerState, stick) == 0x128, "stick owner");
_Static_assert(__builtin_offsetof(PlayerState, kazfly) == 0x188, "shared behavior storage");
_Static_assert(__builtin_offsetof(BanjoState, current) == 4, "state ID");
_Static_assert(sizeof(struct ModernFpsScope) == 28, "ephemeral sample layout");

/* PlayerState+0xB8 points to a one-shot deferred call. A7 func_8009919C
 * (src/core2/1E72180.c:273) stores the callback at +0 and its argument at +4;
 * the player update runs it once and clears +0. A7's PlayerState covers
 * 0xA8..0xBF with padA8, so the pointer is read through this local view. */
typedef struct {
    s32 (*callback)(s32);
    s32 argument;
} PlayerDeferredCall;

_Static_assert(__builtin_offsetof(PlayerState, padA8) == 0xA8, "A7 padding holds +0xB8");
_Static_assert(__builtin_offsetof(PlayerState, unkC0) == 0xC0, "A7 padding holds +0xB8");
_Static_assert(__builtin_offsetof(PlayerState, pad158) == 0x158, "A7 padding at +0x158");
_Static_assert(__builtin_offsetof(PlayerState, unk15C) == 0x15C, "A7 padding at +0x158");
_Static_assert(sizeof(PlayerDeferredCall) == 8, "o32 deferred call view");

INLINE PlayerDeferredCall* player_deferred_call(PlayerState* self) {
    return *(PlayerDeferredCall**)((u8*)self + 0xB8);
}

/* PlayerState+0x158 is A7's pad158. The player update reads this word only to
 * choose between func_80094864 (zero) and the deathmatch entry (nonzero), so it
 * keeps its unknown name. */
INLINE s32 player_unk158(PlayerState* self) {
    return *(s32*)((u8*)self + 0x158);
}

/* Shared PlayerState+0x188 keeps its global name kazfly; the firstp overlay
 * stores its own private record there. */
INLINE FirstPersonStateView* first_person_state(PlayerState* self) {
    return (FirstPersonStateView*)self->kazfly;
}

/* Roaming first-person states admitted for independent aim. */
INLINE s32 is_roaming_fps_state(PlayerState* self) {
    switch ((u32)self->state->current) {
    case 0xCA:
    case 0xD1:
    case 0xD2:
    case 0xD6:
    case 0xD8:
        return 1;
    default:
        return 0;
    }
}

INLINE s32 orbit_state(PlayerState* self, s32 allow_entry) {
    if (!self->state || is_roaming_fps_state(self)) return 0;
    // Retain digital C commands during crouch and both egg firing states,
    // even on the update where Z has just been released.
    switch ((u32)self->state->current) {
        case 7: case 9: case 10: return 0;
        // Reserve the stick during Talon Trot and Wonderwing entry.
        // Don't turn or change distance during either animation.
        case 0x14: case 0x1A: return allow_entry;
        default: return 1;
    }
}

int tooie_orbit_state_allows_stick(void* player) {
    PlayerState* self = (PlayerState*)player;
    return orbit_state(self, 1) && func_80091E80(self, 0x20);
}

INLINE s32 has_supported_arrangement(FirstPersonStateView* first_person) {
    if (first_person->arrangement == 0) {
        return 1;
    }
    return first_person->arrangement == 1;
}

INLINE s32 modern_fps_active(PlayerState* self) {
    return tooie_modern_fps_scope.active_owner == self;
}

/* Neutral is valid admission. Only policy 0/unavailable restores original
 * input. Apply the configured response gain/inversion only to these aim
 * channels; the original 045FC channel bounds and game-time integrators stay
 * in charge. */
INLINE s32 read_modern_aim(struct ModernFpsPacket* axes) {
    const u32 known_policy_bits = TOOIE_FP_AIM_ENABLED | TOOIE_FP_AIM_INVERT_X |
        TOOIE_FP_AIM_INVERT_Y | (0xFFu << TOOIE_FP_AIM_SENSITIVITY_SHIFT);
    u64 packed;
    u32 sample;
    u32 policy;
    u32 sensitivity;
    s32 x;
    s32 y;
    f32 gain;

    packed = tooie_baseline_first_person_aim();
    sample = (u32)(packed >> 32);
    policy = (u32)packed;
    sensitivity = (policy >> TOOIE_FP_AIM_SENSITIVITY_SHIFT) & 0xFFu;
    x = (s16)(sample >> 16);
    y = (s16)sample;

    if (!(policy & TOOIE_FP_AIM_ENABLED)) return 0;
    if (policy & ~known_policy_bits) return 0;
    if (sensitivity < TOOIE_FP_AIM_SENSITIVITY_MIN) return 0;
    if (sensitivity > TOOIE_FP_AIM_SENSITIVITY_MAX) return 0;
    if (x == -32768) return 0;
    if (y == -32768) return 0;

    gain = (f32)sensitivity / 100.0f;
    axes->right_x = (f32)x / 32767.0f * gain;
    axes->right_y = (f32)y / 32767.0f * gain;

    if (policy & TOOIE_FP_AIM_INVERT_X) {
        axes->right_x = -axes->right_x;
    }
    if (policy & TOOIE_FP_AIM_INVERT_Y) {
        axes->right_y = -axes->right_y;
    }

    if (axes->right_x > 1.0f) {
        axes->right_x = 1.0f;
    }
    if (axes->right_x < -1.0f) {
        axes->right_x = -1.0f;
    }
    if (axes->right_y > 1.0f) {
        axes->right_y = 1.0f;
    }
    if (axes->right_y < -1.0f) {
        axes->right_y = -1.0f;
    }
    return 1;
}

/* Called once per player update by func_800991B0 below, between bakey_update
 * and bastick_update, so it observes unk67 before bastick_update consumes the
 * one-tick reset. It stays an exported function in its own helper section:
 * that section anchors the appended FPS state and literals, and the
 * maintained operation fixture drives this provider directly. */
HELPER void tooie_modern_fps_capture(PlayerState* self) {
    FirstPersonStateView* first_person;

    tooie_modern_fps_scope.pending = 0;
    tooie_modern_fps_scope.active_owner = 0;

    if (!self) return;
    if (!self->state) return;
    if (!self->stick) return;
    if (!is_roaming_fps_state(self)) return;
    if (bakey_getControllerIndex(self) != 0) return;
    if (func_800A9CAC()) return;
    if (func_800EA05C() == MAP_BC_MT_CODE_CHAMBER) return;
    if (func_800EA05C() == MAP_124_WW_SAUCER_OF_PERIL) return;
    if (self->stick->unk64) return;
    if (self->stick->unk65) return;
    if (self->stick->unk67) return;
    if (!func_80091E80(self, 0x40)) return;

    first_person = first_person_state(self);
    if (!first_person) return;
    if (!has_supported_arrangement(first_person)) return;
    if (!read_modern_aim(&tooie_modern_fps_scope.packet)) return;

    tooie_modern_fps_scope.sampled = self;
    tooie_modern_fps_scope.stick = self->stick;
    tooie_modern_fps_scope.state = self->state->current;
    tooie_modern_fps_scope.pending = 1;
}

/* Consume the captured sample once; activate only if it still belongs to
 * this player, stick, state and arrangement. */
INLINE void begin_modern_fps_update(PlayerState* self) {
    s32 pending = tooie_modern_fps_scope.pending;

    tooie_modern_fps_scope.pending = 0;
    tooie_modern_fps_scope.active_owner = 0;

    if (!pending) return;
    if (tooie_modern_fps_scope.sampled != self) return;
    if (tooie_modern_fps_scope.stick != self->stick) return;
    if (!is_roaming_fps_state(self)) return;
    if (tooie_modern_fps_scope.state != self->state->current) return;
    if (func_800A9CAC()) return;
    if (!has_supported_arrangement(first_person_state(self))) return;

    tooie_modern_fps_scope.active_owner = self;
}

/* Reconstructs Allomgie's original bs/firstp func_80804848: digital ramps,
 * then the mode -1/0/1 channel inputs. Unknown modes write no channel. */
PATCH void func_80804848_bsfirstp(PlayerState* self, s32 mode) {
    FirstPersonStateView* first_person = first_person_state(self);
    f32 forward_input;
    f32 pitch_input;

    func_80804488_bsfirstp(self, 10, 13, first_person->horizontal_ramp);
    func_80804488_bsfirstp(self, 11, 12, first_person->vertical_ramp);

    /* @recomp Split left-stick movement from captured right-stick aim after
     * both original ramps advance; each value still passes through the
     * original 045FC channel updater. */
    if (modern_fps_active(self) && (mode == 0 || mode == 1)) {
        func_808045FC_bsfirstp(&first_person->strafe, bastick_getX(self));
        func_808045FC_bsfirstp(&first_person->forward, bastick_getY(self));
        func_808045FC_bsfirstp(&first_person->yaw, tooie_modern_fps_scope.packet.right_x);
        func_808045FC_bsfirstp(&first_person->pitch, tooie_modern_fps_scope.packet.right_y);
        return;
    }

    switch (mode) {
    case -1:
        func_808045FC_bsfirstp(&first_person->strafe, 0.0f);
        func_808045FC_bsfirstp(&first_person->forward, 0.0f);
        func_808045FC_bsfirstp(&first_person->yaw, 0.0f);
        func_808045FC_bsfirstp(&first_person->pitch, 0.0f);
        break;
    case 0:
        if (first_person->redirect_stick_y) {
            forward_input = 0.0f;
        } else {
            forward_input = bastick_getY(self);
        }
        if (first_person->redirect_stick_y) {
            pitch_input = bastick_getY(self);
        } else {
            pitch_input = first_person->vertical_ramp[0];
        }
        func_808045FC_bsfirstp(&first_person->strafe, first_person->horizontal_ramp[0]);
        func_808045FC_bsfirstp(&first_person->forward, forward_input);
        func_808045FC_bsfirstp(&first_person->yaw, bastick_getX(self));
        func_808045FC_bsfirstp(&first_person->pitch, pitch_input);
        break;
    case 1:
        if (first_person->redirect_stick_y) {
            forward_input = 0.0f;
        } else {
            forward_input = first_person->vertical_ramp[0];
        }
        func_808045FC_bsfirstp(&first_person->strafe, first_person->horizontal_ramp[0]);
        func_808045FC_bsfirstp(&first_person->forward, forward_input);
        func_808045FC_bsfirstp(&first_person->yaw, bastick_getX(self));
        func_808045FC_bsfirstp(&first_person->pitch, bastick_getY(self));
        break;
    default:
        break;
    }
}

/* Reconstructs Allomgie's original bs/firstp func_80808E78 call order.
 * @recomp The captured-input scope and the active-only cursor refresh are
 * additions. */
PATCH void func_80808E78_bsfirstp(PlayerState* self) {
    FirstPersonStateView* first_person = first_person_state(self);

    /* @recomp Consume the captured sample for this common update only. */
    begin_modern_fps_update(self);

    func_80804848_bsfirstp(self, first_person->arrangement);
    func_80801928_bsfirstp(self);
    func_80801DC0_bsfirstp(self);

    /* @recomp Center both the firstp record and the authoritative baeggcursor
     * XY used for firing, then run original 023A0 for those values. */
    if (modern_fps_active(self)) {
        first_person->cursor_x = 152.0f;
        first_person->cursor_y = 114.0f;
        first_person->cursor_yaw_offset = 0.0f;
        first_person->cursor_pitch_offset = 0.0f;
        _baeggcursor_entrypoint_10(self, 152.0f, 114.0f);
        func_808023A0_bsfirstp(self);
    }

    func_80808DB0_bsfirstp(self);
    func_80809D24_bsfirstp(self);
    func_8080682C_bsfirstp(self);
    func_808099B4_bsfirstp(self);
    func_80800830_bsfirstp(self);
    func_80808EF0_bsfirstp(self);
    func_80802F20_bsfirstp(self);

    /* @recomp End this update's captured-input scope. */
    tooie_modern_fps_scope.active_owner = 0;
}

/* Reconstructs Allomgie's original bs/firstp func_808099B4 signed yaw-mode
 * dispatch. Other selectors do nothing. */
PATCH void func_808099B4_bsfirstp(PlayerState* self) {
    switch (first_person_state(self)->yaw_mode) {
    case 1:
        func_80809A10_bsfirstp(self);
        break;
    case 2:
        /* @recomp Active mode 2 uses the original direct-input yaw updater. */
        if (modern_fps_active(self)) {
            func_80809A10_bsfirstp(self);
        } else {
            func_80809A7C_bsfirstp(self);
        }
        break;
    default:
        break;
    }
}

/* Reconstructs Allomgie's original bs/firstp func_808069FC direct/cursor
 * pitch paths and returns the original 06AD0 integrator result. */
PATCH f32 func_808069FC_bsfirstp(PlayerState* self) {
    FirstPersonStateView* first_person = first_person_state(self);
    f32 target_rate;
    f32 rate_acceleration;

    /* @recomp Active split input selects the original direct-channel path. */
    if (first_person->cursor_mode == 0 || modern_fps_active(self)) {
        target_rate = func_800F122C(-first_person->pitch.value, 0.0f, first_person->direct_pitch_rate);
        /* Signed trend: both -1 and +1 accelerate. */
        if (first_person->pitch.input_trend != 0) {
            rate_acceleration = first_person->direct_pitch_acceleration / (1.0f + first_person->pitch.input_span);
        } else {
            rate_acceleration = first_person->direct_pitch_deceleration;
        }
    } else {
        target_rate = func_800F122C(-first_person->cursor_pitch_offset, 0.0f, first_person->cursor_pitch_rate);
        if (first_person->cursor_pitch_offset != 0.0f) {
            rate_acceleration = first_person->cursor_pitch_acceleration;
        } else {
            rate_acceleration = first_person->cursor_pitch_deceleration;
        }
    }
    return func_80806AD0_bsfirstp(self, target_rate, rate_acceleration);
}

/* Reconstructs Allomgie's original bs/firstp func_80806928, the arrangement-1
 * pitch leaf. 0682C, including its unknown-mode path and outer limits, stays
 * original. */
PATCH f32 func_80806928_bsfirstp(PlayerState* self) {
    FirstPersonStateView* first_person = first_person_state(self);
    f32 response_axis;
    f32 target;

    /* @recomp Active arrangement 1 uses original 068E8; fallback is original. */
    if (modern_fps_active(self)) {
        return func_808068E8_bsfirstp(self);
    }

    response_axis = -first_person->pitch.transformed_response;
    if (response_axis < 0.0f) {
        target = first_person->pitch_upper_bound * response_axis;
    } else {
        target = -first_person->pitch_lower_bound * response_axis;
    }
    if (first_person->add_pitch_offset) {
        target += func_80809D94_bsfirstp(self);
    }
    first_person->pitch_target = target;
    return func_80013728(target - first_person->pitch_current) / 12.0f;
}

/* Reconstructs Allomgie's original core2 func_800991B0 (A7 7f7bedd
 * src/core2/1E72180.c:279), the per-frame player update. Every original call
 * runs in the original order. First-person capture and Details are additive.
 * The original guards everything after the two queries with one
 * func_80091E80(self, 0x20) test; returning early is the same control flow. */
PATCH void func_800991B0(PlayerState* self) {
    s32 map_flag_8_clear;
    s32 game_flag_6b5;
    PlayerDeferredCall* deferred;
    s32 (*callback)(s32);

    /* Original sp24 and sp20: both queries run before the permission guard
     * and are reused below. */
    map_flag_8_clear = func_800EA068(8) == 0;
    game_flag_6b5 = func_800DA298(FLAG2_6B5_UNK);
    if (!func_80091E80(self, 0x20)) {
        tooie_details_update(self, 0);
        tooie_orbit_cancel(self);
        return;
    }

    func_80092AB0(self);
    func_80099970((u8*)self);
    func_8009CF04(self);
    bastatetimerlist_update(self);
    func_800A0DDC(self);
    bakey_update(self);
    /* @recomp Sample first-person aim here, after bakey_update and before
     * bastick_update consumes the one-tick reset. This is the position of the
     * retired before-instruction hook at original PC 0x80099220. */
    tooie_modern_fps_capture(self);
    // Keep the whole update in first person even if a behavior consumes
    // its aiming sample and exits before the camera service below.
    s32 orbit_allowed_before = orbit_state(self, 0);
    bastick_update(self);
    bainput_update(self);
    if (func_8009AD78(self, 2)) {
        _baduo_entrypoint_13(self);
    }
    func_8009E83C(self);
    if (func_80091E80(self, 2) && func_8008E454(self)) {
        func_8009B590(self);
    }
    if (func_8009AD78(self, 6)) {
        _batranslate_entrypoint_4(self);
    }
    func_8009C25C(self);
    if (map_flag_8_clear) {
        func_8009561C(self);
    }
    func_80095C94(self);
    if (func_80091E80(self, 2)) {
        func_8009BF34(self);
        baroll_update(self);
        func_8009D088(self);
    }
    if (game_flag_6b5) {
        func_80091110((u8*)self);
    }
    if (func_80091E80(self, 0x10)) {
        baanim_update(self);
    }
    func_800A2060(self);
    if (map_flag_8_clear) {
        func_800987CC(self);
    }
    if (func_8009AD78(self, 4)) {
        func_80090A4C(self);
    }
    if (map_flag_8_clear) {
        func_800951F4(self);
    }
    if (func_8009AD78(self, 3)) {
        _badust_entrypoint_13(self);
    }
    func_8009C08C(self);
    func_8008E6F0(self);
    if (func_8009AD78(self, 0xE)) {
        _bahold_entrypoint_3(self);
    }
    func_800A10A0(self);
    func_8009BDE4(self);
    func_800A3A80(self);
    /* @recomp One controlled update, after contact and form processing.
     * The original deferred callback below has not run yet. */
    tooie_details_update(self, 1);
    if (!orbit_allowed_before || !orbit_state(self, 0)) {
        tooie_orbit_cancel(self);
    } else {
        tooie_orbit_begin(self);
    }
    func_800A4B08(self);
    tooie_orbit_end(self);
    if (player_unk158(self) == 0) {
        func_80094864(self);
    } else {
        _badeathmatch_entrypoint_3(self);
    }
    if (func_8009AD78(self, 9)) {
        _bacough_entrypoint_5(self);
    }
    if (func_8009AD78(self, 8)) {
        _baeggcursor_entrypoint_11(self);
    }
    if (func_8009AD78(self, 0xC)) {
        _bainvisible_entrypoint_6(self);
    }
    if (func_8009AD78(self, 5)) {
        _bamum_entrypoint_3(self);
    }
    if (func_8009AD78(self, 7)) {
        _bafpctrl_entrypoint_15(self);
    }
    if (func_8009AD78(self, 0xA)) {
        _basquash_entrypoint_4(self);
    }
    if (func_8009AD78(self, 0xD)) {
        _bashoes_entrypoint_13(self);
    }
    func_80093448(self);
    func_800A2534(self);
    if (func_800D3E40(4) && func_8008DAA8(self) && !func_8008E124(self)) {
        func_800A18E8(self);
    }
    func_80091F30(self);

    /* Run and clear the pending deferred call. Its argument comes from the
     * record read before the call; the record pointer is read again before
     * clearing, as the original does (0x80099508-0x80099524). */
    deferred = player_deferred_call(self);
    callback = deferred->callback;
    if (callback != 0) {
        callback(deferred->argument);
        player_deferred_call(self)->callback = 0;
    }
    func_800989E4(self);
}
