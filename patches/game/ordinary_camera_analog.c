/* Whole func_800A4878 guest owner: the ordinary horizontal camera command
   update, including Tooie's retained right-stick horizontal operation.

   The original body is pinned public A7 src/core2/1E7D460.c func_800A4878:
   obtain the active component; input-state byte 5 runs command 2; then the
   eligibility predicates and input-state byte 0x3B; the special input runs
   command 2; C-left/C-right run commands 0/1; otherwise 0. Its o32 argument
   conventions, call order, branches and return values stay visible here.
   Native imports report only published settings and input values; every
   camera gameplay decision is made in this owner.

   The retained horizontal operation sits exactly where both ordinary
   instrumenters placed it: after the special input returned zero, after all
   original eligibility gates, before C-left. Any nonnegative downstream
   result, including 0, consumes the frame; only a negative result continues
   the original C-button path.

   Original services are called through the ordinary guest o32 ABI. No native
   frame sits between this owner and them, so no translation context is saved
   or restored here: callee-saved state follows the compiled owner's own o32
   prologue/epilogue, results arrive in v0, and a cooperative unwind raised by
   an original service propagates through this generated owner exactly as
   through any other generated guest function.

   Required tree role, defined explicitly by the ordinary role bundle:
     TOOIE_ORDINARY_CAMERA_EARLY_UPDATE=1  outer: after the byte 5 command 2
       update, apply the active early-update operation to the same component
       captured before that update, then return the original update result.
     TOOIE_ORDINARY_CAMERA_EARLY_UPDATE=0  release: no early-update operation
       exists; release instrumentation invokes no such hook. */
#include <ultra64.h>

#if !defined(TOOIE_ORDINARY_CAMERA_EARLY_UPDATE)
#error "TOOIE_ORDINARY_CAMERA_EARLY_UPDATE must be defined: 1 for outer, 0 for release"
#elif TOOIE_ORDINARY_CAMERA_EARLY_UPDATE != 0 && TOOIE_ORDINARY_CAMERA_EARLY_UPDATE != 1
#error "TOOIE_ORDINARY_CAMERA_EARLY_UPDATE must be 1 for outer or 0 for release"
#endif

#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* func_80110EFC and func_80114D98 commands. */
#define TOOIE_CAMERA_COMMAND_LEFT 0
#define TOOIE_CAMERA_COMMAND_RIGHT 1
#define TOOIE_CAMERA_COMMAND_SPECIAL 2
/* The original C-direction commands target -45/+45 degrees. */
#define TOOIE_CAMERA_FULL_TURN_TARGET_DEGREES 45.0f
/* Bytes of the input state addressed by the pointer at player +0x38. */
#define TOOIE_CAMERA_INPUT_SPECIAL_UPDATE 0x05
#define TOOIE_CAMERA_INPUT_BLOCKED 0x3B
/* Internal: the retained operation did not consume this frame. */
#define TOOIE_CAMERA_CONTINUE_C_BUTTONS (-1)
#define TOOIE_F32_EXPONENT_MASK 0x7F800000u
#define TOOIE_F32_MAGNITUDE_MASK 0x7FFFFFFFu

/* Only the offsets this owner consumes are named; these are not PlayerState
   or camera schemas. */
typedef struct {
    u8 unused_at_0[0x38];
    u8 *input_state_at_38;
    u8 unused_at_3C[0x148];
    s32 value_at_184;
} TooieCameraPlayer;

typedef struct {
    u8 unused_at_0[0x6C];
    s32 mode_at_6C;
} TooieCameraComponent;

/* One 16-byte row of D_801247A0; +0xC is func_80110EFC's signed mode gate. */
typedef struct {
    u8 unused_at_0[0xC];
    s16 gate_at_C;
    u8 unused_at_E[0x2];
} TooieCameraModeRule;

typedef union {
    u32 bits;
    f32 value;
} TooieCameraF32;

_Static_assert(sizeof(void *) == 4 && sizeof(u8) == 1 && sizeof(s16) == 2 &&
               sizeof(s32) == 4 && sizeof(u32) == 4 && sizeof(f32) == 4 &&
               sizeof(TooieCameraF32) == 4,
               "ordinary camera o32 scalar ABI");
_Static_assert(__builtin_offsetof(TooieCameraPlayer, input_state_at_38) == 0x38 &&
               __builtin_offsetof(TooieCameraPlayer, value_at_184) == 0x184 &&
               __builtin_offsetof(TooieCameraComponent, mode_at_6C) == 0x6C &&
               __builtin_offsetof(TooieCameraModeRule, gate_at_C) == 0xC &&
               sizeof(TooieCameraModeRule) == 0x10,
               "ordinary camera consumed offsets");

/* Original services, with the logical arguments and results of
   func_800A4878's own calls. */
extern TooieCameraComponent *func_800A4CA8(TooieCameraPlayer *player);
extern s32 func_80110EFC(TooieCameraComponent *component, s32 command);
extern s32 func_800A4D40(TooieCameraPlayer *player);
extern s32 func_8009CC68(TooieCameraPlayer *player);
extern s32 func_800F65D0(s32 value);
extern s32 bainput_func_80097B4C(TooieCameraPlayer *player);
extern s32 bainput_should_rotate_camera_left(TooieCameraPlayer *player);
extern s32 bainput_should_rotate_camera_right(TooieCameraPlayer *player);
/* Concrete forwarded ABI of the C-direction services (component in a0; the
   command, or the f32 target bits, in a1). Decomp prototypes that omit the
   forwarded arguments are not used. */
extern void func_80114D98(TooieCameraComponent *component, s32 command);
extern s32 func_801111D0(TooieCameraComponent *component, f32 target_degrees);
/* Camera mode rule table; public symbol row: size 0x1B0, 27 rows. */
extern TooieCameraModeRule D_801247A0[];

/* Ordinary native imports (src/camera_analog.cpp). Each returns one existing
   published value in v0. Their unique ordinary-only import slots are assigned
   and checked by the measured integration, not here. */
extern u32 tooie_camera_get_analog_enabled(void);
extern u32 tooie_camera_get_game_input_disabled(void);
extern u32 tooie_camera_get_right_x_bits(void);
extern u32 tooie_camera_get_horizontal_inverted(void);

/* func_80110EFC's mode gate, the signed halfword at D_801247A0 + mode*16 +
   0xC, formed in 32-bit address arithmetic. Only the outer early-update
   operation bounds the mode first; the main path adds no bound or pointer
   check. */
TOOIE_INLINE s16 tooie_camera_mode_gate(u32 mode) {
    const TooieCameraModeRule *rule = (const TooieCameraModeRule *)
        ((u32)D_801247A0 + mode * (u32)sizeof(TooieCameraModeRule));
    return rule->gate_at_C;
}

/* Reads right X once, admits only a finite nonzero value (infinity, NaN and
   +/-0 keep the original path), then reads inversion, chooses command 0 for
   negative and 1 otherwise, and calls the original pre-dispatch and target
   services. get_right_analog already supplied the mapped, deadzoned value:
   no clamp or deadzone is added. Returns the target result, or -1 when X is
   refused. */
TOOIE_INLINE s32 tooie_camera_apply_right_x(TooieCameraComponent *component) {
    TooieCameraF32 horizontal;

    horizontal.bits = tooie_camera_get_right_x_bits();
    if ((horizontal.bits & TOOIE_F32_EXPONENT_MASK) == TOOIE_F32_EXPONENT_MASK ||
        (horizontal.bits & TOOIE_F32_MAGNITUDE_MASK) == 0) {
        return TOOIE_CAMERA_CONTINUE_C_BUTTONS;
    }
    if (tooie_camera_get_horizontal_inverted() != 0) {
        horizontal.value = -horizontal.value;
    }
    func_80114D98(component, horizontal.value < 0.0f ? TOOIE_CAMERA_COMMAND_LEFT
                                                     : TOOIE_CAMERA_COMMAND_RIGHT);
    return func_801111D0(component, horizontal.value * TOOIE_CAMERA_FULL_TURN_TARGET_DEGREES);
}

/* Main retained operation, after the special input returned zero. A negative
   result continues the original C-button path. */
TOOIE_INLINE s32 tooie_camera_horizontal_command(TooieCameraComponent *component) {
    if (tooie_camera_get_analog_enabled() == 0 ||
        tooie_camera_get_game_input_disabled() != 0) {
        return TOOIE_CAMERA_CONTINUE_C_BUTTONS;
    }
    if (component == 0) {
        return TOOIE_CAMERA_CONTINUE_C_BUTTONS;
    }
    if (tooie_camera_mode_gate((u32)component->mode_at_6C) == 0) {
        return TOOIE_CAMERA_CONTINUE_C_BUTTONS;
    }
    return tooie_camera_apply_right_x(component);
}

#if TOOIE_ORDINARY_CAMERA_EARLY_UPDATE
/* Outer-only early-update admission, unchanged: aligned component in
   [0x80000000, 0x80800000 - 0x98) and mode below the 27 public table rows. */
#define TOOIE_CAMERA_COMPONENT_BEGIN 0x80000000u
#define TOOIE_CAMERA_COMPONENT_LIMIT (0x80800000u - 0x98u)
#define TOOIE_CAMERA_MODE_COUNT (0x1B0u / 0x10u)
_Static_assert(TOOIE_CAMERA_MODE_COUNT == 27u, "D_801247A0 public row count");

/* Runs after the original byte 5 command 2 update on the component captured
   before it. The target result is ignored; the caller returns the original
   update result. */
TOOIE_INLINE void tooie_camera_early_update(TooieCameraComponent *component) {
    const u32 address = (u32)component;
    u32 mode;

    if (tooie_camera_get_analog_enabled() == 0 ||
        tooie_camera_get_game_input_disabled() != 0) {
        return;
    }
    if (address < TOOIE_CAMERA_COMPONENT_BEGIN || address >= TOOIE_CAMERA_COMPONENT_LIMIT ||
        (address & 3u) != 0) {
        return;
    }
    mode = (u32)component->mode_at_6C;
    if (mode >= TOOIE_CAMERA_MODE_COUNT) {
        return;
    }
    if (tooie_camera_mode_gate(mode) == 0) {
        return;
    }
    (void)tooie_camera_apply_right_x(component);
}
#endif

TOOIE_RECOMP_PATCH s32 func_800A4878(TooieCameraPlayer *player) {
    TooieCameraComponent *component;
    s32 result;

    component = func_800A4CA8(player);
    /* The input-state pointer at +0x38 is reloaded after each external call. */
    if (player->input_state_at_38[TOOIE_CAMERA_INPUT_SPECIAL_UPDATE]) {
#if TOOIE_ORDINARY_CAMERA_EARLY_UPDATE
        result = func_80110EFC(component, TOOIE_CAMERA_COMMAND_SPECIAL);
        tooie_camera_early_update(component);
        return result;
#else
        return func_80110EFC(component, TOOIE_CAMERA_COMMAND_SPECIAL);
#endif
    }
    if (!func_800A4D40(player) || func_8009CC68(player) ||
        !func_800F65D0(player->value_at_184) ||
        player->input_state_at_38[TOOIE_CAMERA_INPUT_BLOCKED]) {
        return 0;
    }
    if (bainput_func_80097B4C(player)) {
        return func_80110EFC(component, TOOIE_CAMERA_COMMAND_SPECIAL);
    }
    result = tooie_camera_horizontal_command(component);
    if (result >= 0) {
        return result;
    }
    if (bainput_should_rotate_camera_left(player)) {
        return func_80110EFC(component, TOOIE_CAMERA_COMMAND_LEFT);
    }
    if (bainput_should_rotate_camera_right(player)) {
        return func_80110EFC(component, TOOIE_CAMERA_COMMAND_RIGHT);
    }
    return 0;
}
