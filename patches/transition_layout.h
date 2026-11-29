#ifndef TOOIE_TRANSITION_LAYOUT_H
#define TOOIE_TRANSITION_LAYOUT_H
/* Private layout of the original gctransitionDll object (heap_alloc(0x34) in func_800C9150), its
 * embedded 0x14-byte config (aligned4_memcpy in 808000D8), the D_8012AB40 registry and the render
 * buffers pair the draw receives. Only fields with original uses are named; everything else is
 * natural-alignment padding, checked below. */
#include <ultra64.h>

struct anctrl_s;

#define GC_TRANSITION_REGISTRY_SLOTS 5u
#define GC_TRANSITION_GLOBAL_BUFFERS 0x80127658u

/* 2 and 7 force models 0xB45/0xB46 (808000D8); 3/4 fade with D_808010D8, 8/9 with D_808010CC. */
enum GcTransitionState {
    GC_TRANSITION_STATE_IDLE = 1,
    GC_TRANSITION_STATE_HOLD_B45 = 2,
    GC_TRANSITION_STATE_FADE_IN = 3,
    GC_TRANSITION_STATE_FADE_OUT = 4,
    GC_TRANSITION_STATE_MASK_IN = 5,
    GC_TRANSITION_STATE_MASK_OUT = 6,
    GC_TRANSITION_STATE_HOLD_B46 = 7,
    GC_TRANSITION_STATE_FLASH_IN = 8,
    GC_TRANSITION_STATE_FLASH_OUT = 9
};

/* Byte 0x03 is not read by these operations; it is still copied as part of the 20 bytes. */
typedef struct GcTransitionConfig {
    u8 uid;          /* 0x00 */
    u8 state;        /* 0x01: state entered with this config */
    u8 next_state;   /* 0x02: state entered when the timer expires (entrypoint_9) */
    f32 duration;    /* 0x04 */
    s32 model;       /* 0x08 */
    s32 animation;   /* 0x0C: anctrl_setIndex */
    f32 scale;       /* 0x10 */
} GcTransitionConfig;

/* Bytes 0x1E..0x1F are not used by these operations. */
typedef struct GcTransition {
    s32 view;                  /* 0x00: registry key (func_800C91C8), 0..4 */
    s32 draw_count;            /* 0x04: draws since the last config */
    GcTransitionConfig config; /* 0x08 */
    u8 state;                  /* 0x1C */
    u8 timer_source;           /* 0x1D: nonzero steps the timer by _glintrosyncDll_entrypoint_5 */
    s32 model;                 /* 0x20: argument of func_800D674C */
    f32 rotation;              /* 0x24 */
    f32 timer;                 /* 0x28 */
    struct anctrl_s *anctrl;   /* 0x2C */
    s32 substate;              /* 0x30: updates since the last config */
} GcTransition;

/* The pair func_800E44FC consumes; the draw's gdl is its first field. */
typedef struct GcTransitionBuffers {
    Gfx *gfx;
    Mtx *mtx;
} GcTransitionBuffers;

/* D_8012AB40: listed object pointers (possibly malformed), u8 count at 0x8012AB54 (D_8012AB54). */
typedef struct GcTransitionRegistry {
    u32 object[GC_TRANSITION_REGISTRY_SLOTS];
    u8 count;
} GcTransitionRegistry;

_Static_assert(__builtin_offsetof(GcTransitionConfig, state) == 0x01, "config state");
_Static_assert(__builtin_offsetof(GcTransitionConfig, next_state) == 0x02, "config next state");
_Static_assert(__builtin_offsetof(GcTransitionConfig, duration) == 0x04, "config duration");
_Static_assert(__builtin_offsetof(GcTransitionConfig, model) == 0x08, "config model");
_Static_assert(__builtin_offsetof(GcTransitionConfig, animation) == 0x0C, "config animation");
_Static_assert(__builtin_offsetof(GcTransitionConfig, scale) == 0x10, "config scale");
_Static_assert(sizeof(GcTransitionConfig) == 0x14, "embedded config is 20 bytes");
_Static_assert(__builtin_offsetof(GcTransition, draw_count) == 0x04, "draw count");
_Static_assert(__builtin_offsetof(GcTransition, config) == 0x08, "config");
_Static_assert(__builtin_offsetof(GcTransition, state) == 0x1C, "state");
_Static_assert(__builtin_offsetof(GcTransition, timer_source) == 0x1D, "timer source");
_Static_assert(__builtin_offsetof(GcTransition, model) == 0x20, "model");
_Static_assert(__builtin_offsetof(GcTransition, rotation) == 0x24, "rotation");
_Static_assert(__builtin_offsetof(GcTransition, timer) == 0x28, "timer");
_Static_assert(__builtin_offsetof(GcTransition, anctrl) == 0x2C, "anctrl");
_Static_assert(__builtin_offsetof(GcTransition, substate) == 0x30, "substate");
_Static_assert(sizeof(GcTransition) == 0x34, "object is heap_alloc(0x34)");
_Static_assert(__builtin_offsetof(GcTransitionBuffers, mtx) == 0x04, "E44FC pair");
_Static_assert(sizeof(GcTransitionBuffers) == 0x08, "E44FC pair size");
_Static_assert(__builtin_offsetof(GcTransitionRegistry, count) == 0x14, "registry count at 0x8012AB54");

#endif
