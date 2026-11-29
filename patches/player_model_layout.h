#ifndef TOOIE_PLAYER_MODEL_LAYOUT_H
#define TOOIE_PLAYER_MODEL_LAYOUT_H
/* Checked private partial views for the whole player model draw and resource-tier owners in
 * player_model_patches.c. Offsets and widths come from public A7 src/core2/1E6B900.c
 * (7f7beddac98802b2a9002eeb2fdaf06b0f219890) lines 24-26 and 98-107, the six owner bodies and
 * their writers (92864, 93230, 93370/9337C). Unknown bytes remain padding. These views alias the
 * existing player object, its model component and the original tables. They are not recovered
 * allocations or table extents, and they do not replace PlayerState, whose canonical header
 * leaves +0x50 inside padding. */
#include <PR/ultratypes.h>

/* Component +0x78: the action record serviced at the start of a normal draw. */
typedef struct PlayerModelAction {
    /* 0x00 */ f32 value;          /* written as f32 by func_80092864; floating argument of func_800A7108 */
    /* 0x04 */ u8 value_request;   /* cleared before func_800A7108 */
    /* 0x05 */ u8 pad_05[3];
    /* 0x08 */ u8 byte_value;      /* second argument word of func_800A7130 */
    /* 0x09 */ u8 byte_request;    /* cleared before func_800A7130 */
    /* 0x0A */ u8 pad_0A[2];
    /* 0x0C */ s32 service;        /* existing service object/address word; zero skips the record */
} PlayerModelAction;

/* The model component whose pointer is the player's +0x50 word. func_80092010 returns 0x118,
 * consistent with this view reaching the timer word; that is not an allocation bound. */
typedef struct PlayerModelComponent {
    /* 0x000 */ s16 pose_handle;
    /* 0x002 */ u8 pad_002[0xA];
    /* 0x00C */ s16 selector;
    /* 0x00E */ u8 pad_00E[2];
    /* 0x010 */ u8 drawn;                       /* first-draw animation work runs while zero */
    /* 0x011 */ u8 backpack_draw;               /* draw the backpack after the body */
    /* 0x012 */ u8 animation_handle;
    /* 0x013 */ u8 toggle_13;                   /* xor 1 on first draw */
    /* 0x014 */ u8 pad_014[3];
    /* 0x017 */ u8 draw_enabled;                /* written by func_80093370 */
    /* 0x018 */ u8 view_override;               /* written by func_8009337C */
    /* 0x019 */ u8 pad_019[3];
    /* 0x01C */ f32 scale;                      /* written by func_80093230 */
    /* 0x020 */ u8 pad_020[0xC];
    /* 0x02C */ f32 extra_source[3];            /* copied into the draw extra vector */
    /* 0x038 */ u8 pad_038[0xC];
    /* 0x044 */ f32 draw_offset[3];             /* added to draw position and extra vector */
    /* 0x050 */ u8 pad_050[0x24];
    /* 0x074 */ f32 radius_74;                  /* visibility radius factor, scaled by +1C */
    /* 0x078 */ PlayerModelAction action;
    /* 0x088 */ u8 pad_088[0x1A];
    /* 0x0A2 */ u8 secondary_draw_mode;         /* nonzero delegates to func_80093AB8 */
    /* 0x0A3 */ u8 pad_0A3[0x21];
    /* 0x0C4 */ u8 rotation_y_override_enabled;
    /* 0x0C5 */ u8 pad_0C5[3];
    /* 0x0C8 */ f32 rotation_y_override;
    /* 0x0CC */ u8 pad_0CC[0x40];
    /* 0x10C */ s32 installed_resource;
    /* 0x110 */ s32 pending_resource;
    /* 0x114 */ f32 timer;                      /* func_800D90A4 timer word */
} PlayerModelComponent;

/* Narrow alias of the existing player object: only the +0x50 component word. */
typedef struct PlayerModelPlayerView {
    /* 0x00 */ u8 pad_00[0x50];
    /* 0x50 */ PlayerModelComponent *component;
} PlayerModelPlayerView;

/* D_80117DD0: distance threshold row, stride 0x10. */
typedef struct PlayerModelDistanceRow {
    /* 0x00 */ f32 threshold;
    /* 0x04 */ u8 pad_04[0xC];
} PlayerModelDistanceRow;

/* D_80117DD4 heap credit, D_80117DD8/D_80117DDC form resources: one signed word per tier, stride 0x10. */
typedef struct PlayerModelTierWordRow {
    /* 0x00 */ s32 word;
    /* 0x04 */ u8 pad_04[0xC];
} PlayerModelTierWordRow;

/* D_80117DF0: map to tier pair, stride 4, terminated by map -1. */
typedef struct PlayerModelMapTierRow {
    /* 0x00 */ s16 map;
    /* 0x02 */ s16 tier;
} PlayerModelMapTierRow;

#define PLAYER_MODEL_FIELD(type, member, offset, bytes) (__builtin_offsetof(type, member) == (offset) && sizeof(((type *)0)->member) == (bytes))
#define PLAYER_MODEL_SCALAR(type, member, scalar) _Generic(((type *)0)->member, scalar: 1, default: 0)

_Static_assert(sizeof(void *) == 4 && sizeof(PlayerModelComponent *) == 4 && sizeof(f32) == 4 &&
    sizeof(s16) == 2 && sizeof(s32) == 4 && sizeof(u8) == 1, "player model scalar widths");
_Static_assert((s16)-1 < 0 && (s32)-1 < 0, "signed handle, selector, resource and table words");
_Static_assert(sizeof(PlayerModelAction) == 0x10 && _Alignof(PlayerModelAction) == 4 &&
    PLAYER_MODEL_FIELD(PlayerModelAction, value, 0x00, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelAction, value_request, 0x04, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelAction, byte_value, 0x08, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelAction, byte_request, 0x09, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelAction, service, 0x0C, 4) &&
    PLAYER_MODEL_SCALAR(PlayerModelAction, value, f32) &&
    PLAYER_MODEL_SCALAR(PlayerModelAction, service, s32), "player model action record");
_Static_assert(sizeof(PlayerModelComponent) == 0x118 && _Alignof(PlayerModelComponent) == 4 &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, pose_handle, 0x000, 2) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, selector, 0x00C, 2) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, drawn, 0x010, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, backpack_draw, 0x011, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, animation_handle, 0x012, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, toggle_13, 0x013, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, draw_enabled, 0x017, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, view_override, 0x018, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, scale, 0x01C, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, extra_source, 0x02C, 12) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, draw_offset, 0x044, 12) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, radius_74, 0x074, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, action, 0x078, 0x10), "player model component, first half");
_Static_assert(PLAYER_MODEL_FIELD(PlayerModelComponent, secondary_draw_mode, 0x0A2, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, rotation_y_override_enabled, 0x0C4, 1) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, rotation_y_override, 0x0C8, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, installed_resource, 0x10C, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, pending_resource, 0x110, 4) &&
    PLAYER_MODEL_FIELD(PlayerModelComponent, timer, 0x114, 4) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, pose_handle, s16) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, selector, s16) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, scale, f32) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, radius_74, f32) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, rotation_y_override, f32) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, installed_resource, s32) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, pending_resource, s32) &&
    PLAYER_MODEL_SCALAR(PlayerModelComponent, timer, f32), "player model component, second half");
_Static_assert(sizeof(PlayerModelPlayerView) == 0x54 && _Alignof(PlayerModelPlayerView) == 4 &&
    PLAYER_MODEL_FIELD(PlayerModelPlayerView, component, 0x50, 4), "player view prefix");
_Static_assert(sizeof(PlayerModelDistanceRow) == 0x10 &&
    PLAYER_MODEL_FIELD(PlayerModelDistanceRow, threshold, 0x00, 4) &&
    PLAYER_MODEL_SCALAR(PlayerModelDistanceRow, threshold, f32) &&
    sizeof(PlayerModelTierWordRow) == 0x10 &&
    PLAYER_MODEL_FIELD(PlayerModelTierWordRow, word, 0x00, 4) &&
    PLAYER_MODEL_SCALAR(PlayerModelTierWordRow, word, s32) &&
    sizeof(PlayerModelMapTierRow) == 4 &&
    PLAYER_MODEL_FIELD(PlayerModelMapTierRow, map, 0x00, 2) &&
    PLAYER_MODEL_FIELD(PlayerModelMapTierRow, tier, 0x02, 2) &&
    PLAYER_MODEL_SCALAR(PlayerModelMapTierRow, map, s16) &&
    PLAYER_MODEL_SCALAR(PlayerModelMapTierRow, tier, s16), "player model table row strides");

#undef PLAYER_MODEL_FIELD
#undef PLAYER_MODEL_SCALAR

#endif
