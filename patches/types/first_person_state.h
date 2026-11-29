#ifndef TOOIE_FIRST_PERSON_STATE_H
#define TOOIE_FIRST_PERSON_STATE_H
/* Checked private partial view of the bs/firstp overlay record stored in the
 * shared PlayerState+0x188 slot (globally named kazfly in PlayerState).
 * Field roles come from the original firstp producer func_808045FC_bsfirstp
 * and its consumers in Allomgie's banjo-tooie decomp (A4 40467f7f).
 * Unknown bytes remain padding. This is not a recovered full firstp
 * allocation and must not replace PlayerState. */
#include <ultra64.h>

/* One complete input channel produced by original func_808045FC_bsfirstp. */
typedef struct FirstPersonChannel {
    /* 0x00 */ f32 value;                /* newest input */
    /* 0x04 */ f32 transformed_response; /* original nonlinear response */
    /* 0x08 */ f32 input_span;           /* maximum - minimum */
    /* 0x0C */ s32 input_trend;          /* signed -1/0/+1 trend state */
    /* 0x10 */ f32 previous_value;
    /* 0x14 */ f32 minimum;
    /* 0x18 */ f32 maximum;
} FirstPersonChannel;

_Static_assert(sizeof(FirstPersonChannel) == 0x1C, "firstp channel size");
_Static_assert(__builtin_offsetof(FirstPersonChannel, value) == 0x00, "channel value");
_Static_assert(__builtin_offsetof(FirstPersonChannel, transformed_response) == 0x04, "channel response");
_Static_assert(__builtin_offsetof(FirstPersonChannel, input_span) == 0x08, "channel span");
_Static_assert(__builtin_offsetof(FirstPersonChannel, input_trend) == 0x0C, "channel trend");
_Static_assert(__builtin_offsetof(FirstPersonChannel, previous_value) == 0x10, "channel previous");
_Static_assert(__builtin_offsetof(FirstPersonChannel, minimum) == 0x14, "channel minimum");
_Static_assert(__builtin_offsetof(FirstPersonChannel, maximum) == 0x18, "channel maximum");

typedef struct FirstPersonStateView {
    /* 0x000 */ u8 pad000[0xC];
    /* 0x00C */ s32 arrangement;
    /* 0x010 */ s32 add_pitch_offset;
    /* 0x014 */ u8 pad014[0x94];
    /* 0x0A8 */ s32 cursor_mode;
    /* 0x0AC */ u8 pad0AC[0xC];
    /* 0x0B8 */ f32 cursor_x;
    /* 0x0BC */ f32 cursor_y;
    /* 0x0C0 */ f32 cursor_yaw_offset;
    /* 0x0C4 */ f32 cursor_pitch_offset;
    /* 0x0C8 */ u8 pad0C8[0x50];
    /* 0x118 */ s32 redirect_stick_y;
    /* Two-word state owned by original func_80804488_bsfirstp; word 0 is
     * the ramped value consumed as channel input. */
    /* 0x11C */ f32 horizontal_ramp[2];
    /* 0x124 */ f32 vertical_ramp[2];
    /* 0x12C */ FirstPersonChannel strafe;
    /* 0x148 */ FirstPersonChannel forward;
    /* 0x164 */ FirstPersonChannel yaw;
    /* 0x180 */ FirstPersonChannel pitch;
    /* 0x19C */ u8 pad19C[0x4C];
    /* 0x1E8 */ f32 pitch_upper_bound;
    /* 0x1EC */ f32 pitch_lower_bound;
    /* 0x1F0 */ f32 direct_pitch_rate;
    /* 0x1F4 */ f32 cursor_pitch_rate;
    /* 0x1F8 */ f32 direct_pitch_acceleration;
    /* 0x1FC */ f32 cursor_pitch_acceleration;
    /* 0x200 */ f32 direct_pitch_deceleration;
    /* 0x204 */ f32 cursor_pitch_deceleration;
    /* 0x208 */ f32 pitch_target;
    /* 0x20C */ f32 pitch_current;
    /* 0x210 */ u8 pad210[0x38];
    /* 0x248 */ s16 yaw_mode;
} FirstPersonStateView;

_Static_assert(__builtin_offsetof(FirstPersonStateView, arrangement) == 0x0C, "arrangement");
_Static_assert(__builtin_offsetof(FirstPersonStateView, add_pitch_offset) == 0x10, "add pitch offset");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_mode) == 0xA8, "cursor mode");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_x) == 0xB8, "cursor x");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_y) == 0xBC, "cursor y");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_yaw_offset) == 0xC0, "cursor yaw offset");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_pitch_offset) == 0xC4, "cursor pitch offset");
_Static_assert(__builtin_offsetof(FirstPersonStateView, redirect_stick_y) == 0x118, "redirect stick y");
_Static_assert(__builtin_offsetof(FirstPersonStateView, horizontal_ramp) == 0x11C, "horizontal ramp");
_Static_assert(sizeof(((FirstPersonStateView*)0)->horizontal_ramp) == 8, "horizontal ramp words");
_Static_assert(__builtin_offsetof(FirstPersonStateView, vertical_ramp) == 0x124, "vertical ramp");
_Static_assert(sizeof(((FirstPersonStateView*)0)->vertical_ramp) == 8, "vertical ramp words");
_Static_assert(__builtin_offsetof(FirstPersonStateView, strafe) == 0x12C, "strafe channel");
_Static_assert(__builtin_offsetof(FirstPersonStateView, forward) == 0x148, "forward channel");
_Static_assert(__builtin_offsetof(FirstPersonStateView, yaw) == 0x164, "yaw channel");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch) == 0x180, "pitch channel");
_Static_assert(__builtin_offsetof(FirstPersonStateView, forward) - __builtin_offsetof(FirstPersonStateView, strafe) == sizeof(FirstPersonChannel), "strafe-forward stride");
_Static_assert(__builtin_offsetof(FirstPersonStateView, yaw) - __builtin_offsetof(FirstPersonStateView, forward) == sizeof(FirstPersonChannel), "forward-yaw stride");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch) - __builtin_offsetof(FirstPersonStateView, yaw) == sizeof(FirstPersonChannel), "yaw-pitch stride");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch.transformed_response) == 0x184, "pitch response");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch.input_span) == 0x188, "pitch span");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch.input_trend) == 0x18C, "pitch trend");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch_upper_bound) == 0x1E8, "pitch upper bound");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch_lower_bound) == 0x1EC, "pitch lower bound");
_Static_assert(__builtin_offsetof(FirstPersonStateView, direct_pitch_rate) == 0x1F0, "direct pitch rate");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_pitch_rate) == 0x1F4, "cursor pitch rate");
_Static_assert(__builtin_offsetof(FirstPersonStateView, direct_pitch_acceleration) == 0x1F8, "direct pitch acceleration");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_pitch_acceleration) == 0x1FC, "cursor pitch acceleration");
_Static_assert(__builtin_offsetof(FirstPersonStateView, direct_pitch_deceleration) == 0x200, "direct pitch deceleration");
_Static_assert(__builtin_offsetof(FirstPersonStateView, cursor_pitch_deceleration) == 0x204, "cursor pitch deceleration");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch_target) == 0x208, "pitch target");
_Static_assert(__builtin_offsetof(FirstPersonStateView, pitch_current) == 0x20C, "pitch current");
_Static_assert(__builtin_offsetof(FirstPersonStateView, yaw_mode) == 0x248, "yaw mode");
_Static_assert(sizeof(((FirstPersonStateView*)0)->yaw_mode) == 2, "signed16 yaw mode");
/* Extent and alignment of this view only; the trailing bytes are compiler
 * alignment padding, not the original firstp allocation size. */
_Static_assert(sizeof(FirstPersonStateView) == 0x24C, "partial view extent");
_Static_assert(_Alignof(FirstPersonStateView) == 4, "partial view alignment");

#endif /* TOOIE_FIRST_PERSON_STATE_H */
