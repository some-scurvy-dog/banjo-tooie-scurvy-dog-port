#pragma once

/* Private declarations shared by the guest HUD owners. Each tooie_get_hud_*
   import is synchronous, never yields, reads no guest memory and returns one
   current native sample in v0. Call it at every original sample point; never
   cache a result across phases, candidates or callbacks. */
#include <ultra64.h>
#include "widescreen_settings_abi.h"

#define TOOIE_HUD_INLINE static inline __attribute__((always_inline))

#define TOOIE_HUD_COUNTER_LAYOUT_EXPANDED 1u
#define TOOIE_HUD_PROPORTIONS_ORIGINAL 0u
#define TOOIE_HUD_PROPORTIONS_STRETCH 1u

/* Guest RDRAM accepted for HUD display-list cursors and matrices. */
#define TOOIE_HUD_RDRAM_FIRST 0x80000400u
#define TOOIE_HUD_RDRAM_END 0x80800000u

extern u32 tooie_get_hud_counter_layout(void);     /* 0 Centered, 1 Expanded */
extern u32 tooie_get_hud_proportions(void);        /* 0 Original, 1 Stretch */
extern u32 tooie_get_hud_widescreen_enabled(void); /* latched profile, 0 or 1 */
extern u32 tooie_get_hud_aspect_bits(void);        /* live enum or FIT|scale bits */

/* The selected native aspect of one aspect sample, in binary64. FIT carries
   an f32 scale relative to 16:9 in bits 5..31 of the same word. */
TOOIE_HUD_INLINE f64 tooie_hud_aspect_ratio(u32 bits) {
    if (bits & TOOIE_WIDESCREEN_SETTINGS_FIT) {
        union { u32 bits; f32 value; } scale;
        scale.bits = bits & TOOIE_WIDESCREEN_SETTINGS_FIT_SCALE_MASK;
        return (f64)scale.value * (16.0 / 9.0);
    }
    switch ((bits >> TOOIE_WIDESCREEN_SETTINGS_ASPECT_SHIFT) & TOOIE_WIDESCREEN_SETTINGS_ASPECT_MASK) {
        case 1: /* Ratio21x9 */
            return 21.0 / 9.0;
        case 2: /* Ratio32x9 */
            return 32.0 / 9.0;
        case 3: /* Ratio43x18 */
            return 43.0 / 18.0;
        default: /* Ratio16x9 */
            return 16.0 / 9.0;
    }
}
