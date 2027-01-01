#ifndef TOOIE_PLAYER_DETAILS_H
#define TOOIE_PLAYER_DETAILS_H
#include "camera_sample.h"

/* One controlled player's values just after func_800A3A80. Every field is
 * one o32 word. Only the guest can interpret the player's private storage.
 * The host copies the value before returning from the synchronous import. */
#define TOOIE_PLAYER_DETAILS_VERSION 7u
/* High bit of the request token. Ordinary F3 asks for no inventory data. */
#define TOOIE_DETAILS_GAME_TEST 0x80000000u
/* The flip update can itself transition to Beak Buster. The flip bit
 * records execution, while the two other bits describe committed state. */
#define TOOIE_MOVE_FLAP_FLIP 1u
#define TOOIE_MOVE_TROT 2u
#define TOOIE_MOVE_BUSTER 4u
typedef struct TooiePlayerDetails {
    unsigned int version, bytes, visible, update;
    unsigned int world_revision, player_lifetime, map, slot;
    unsigned int state, form, grounded;
    float position[3], velocity[3];
    float facing, target, slope_progress;
    unsigned int controller_port; /* Actual bakey assignment, independent of roster slot. */
    unsigned int move_flags;
    /* Port 0 at the most recent controller update. The retained copy can
     * differ from a later host read. Demo playback is never sampled. */
    unsigned int pad_responded, pad_raw_buttons, pad_current, pad_pressed, pad_released;
    int pad_x, pad_y;
    TooieCameraSample camera;
    unsigned int egg_valid, egg_type, blue_eggs, blue_hud_draws;
} TooiePlayerDetails;

#ifdef __cplusplus
static_assert(sizeof(TooiePlayerDetails) == 200, "Details v7 is 50 guest words");
#else
_Static_assert(sizeof(TooiePlayerDetails) == 200, "Details v7 is 50 guest words");
#endif
#endif
