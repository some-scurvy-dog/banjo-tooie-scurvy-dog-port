#pragma once

/* Mechanical transport of the startup-wide and live gameplay-aspect preference.
   Inactive returns zero; active returns only the bits described here.
   This import is synchronous, never yields, and never enters guest code. */
#define TOOIE_WIDESCREEN_SETTINGS_ACTIVE 0x1u
#define TOOIE_WIDESCREEN_SETTINGS_ENABLED 0x2u
#define TOOIE_WIDESCREEN_SETTINGS_ASPECT_SHIFT 2u
#define TOOIE_WIDESCREEN_SETTINGS_ASPECT_MASK 0x3u
/* Baseline host only: FIT scale relative to 16:9 occupies f32 bits5..31;
   its low five mantissa bits and the legacy aspect enum are zero. */
#define TOOIE_WIDESCREEN_SETTINGS_FIT 0x10u
#define TOOIE_WIDESCREEN_SETTINGS_FIT_SCALE_MASK 0xFFFFFFE0u

#ifndef __cplusplus
#include <ultra64.h>
/* Only the consumed offsets are named; this is not a reconstructed viewport. */
typedef struct {
    u8 unused_at_0[8];
    s16 signed_at_8;
    s16 signed_at_A;
} TooieAspectInputs;
extern u32 tooie_get_latched_widescreen_settings(void);
#endif

/* The host raster target over 16:9 (aspect codes 16:9, 21:9, 32:9, 43:18, or the live FIT scale), or 0 without host
   width. Guest owners and the native camera aspect test share it. */
static inline float tooie_host_width_over_16x9(unsigned int settings) {
    union { unsigned int bits; float value; } fit;
    if ((settings & (TOOIE_WIDESCREEN_SETTINGS_ACTIVE | TOOIE_WIDESCREEN_SETTINGS_ENABLED)) !=
        (TOOIE_WIDESCREEN_SETTINGS_ACTIVE | TOOIE_WIDESCREEN_SETTINGS_ENABLED)) {
        return 0.0f;
    }
    if (settings & TOOIE_WIDESCREEN_SETTINGS_FIT) {
        fit.bits = settings & TOOIE_WIDESCREEN_SETTINGS_FIT_SCALE_MASK;
        return fit.value;
    }
    switch ((settings >> TOOIE_WIDESCREEN_SETTINGS_ASPECT_SHIFT) & TOOIE_WIDESCREEN_SETTINGS_ASPECT_MASK) {
    case 1u: return 21.0f / 16.0f;
    case 2u: return 2.0f;
    case 3u: return 43.0f / 32.0f;
    default: return 1.0f;
    }
}
