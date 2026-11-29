#ifndef TOOIE_TRANSITION_STATE_H
#define TOOIE_TRANSITION_STATE_H

#include "ultra64.h"

/* Guest continuity owner for transition mask views. When integrated, it replaces the native
 * tooie_transition::State and Resident.last_frame. The view (object +0, 0..4) is the identity
 * because C9484 defrag rewrites registry pointers and C9214 compacts the list, so neither a
 * pointer nor an index survives. */

#define TOOIE_TRANSITION_VIEWS 5u
#define TOOIE_TRANSITION_SLOTS 5u
#define TOOIE_TRANSITION_FIRST_ID 0x30060000u
#define TOOIE_TRANSITION_STRIDE 256u
#define TOOIE_TRANSITION_END_ID (TOOIE_TRANSITION_FIRST_ID + TOOIE_TRANSITION_VIEWS * TOOIE_TRANSITION_STRIDE)

/* End of the existing BK UI owner window (bk_pipeline.c). The transition IDs must stay inside it. */
#define TOOIE_TRANSITION_OWNER_WINDOW_END 0x30060500u

/* Raw BK diagnostics.frame value that means there is no construction frame. */
#define TOOIE_TRANSITION_RAW_FRAME_INVALID 0xFFFFFFFFu

/* Generations and frames wrap modulo 2^32, the same as the native uint32_t fields. */
_Static_assert(sizeof(u32) == 4u, "u32 must be 32 bits wide");
_Static_assert(TOOIE_TRANSITION_END_ID <= TOOIE_TRANSITION_OWNER_WINDOW_END, "transition IDs must stay inside the BK UI owner window");

typedef struct TooieTransitionView {
    u32 generation;
    u32 fresh;
    u32 drawn_frame;
    u32 emitted_frame;
    u32 emitted_generation;
} TooieTransitionView;

typedef struct TooieTransitionState {
    u32 last_frame;
    TooieTransitionView view[TOOIE_TRANSITION_VIEWS];
} TooieTransitionState;

/* id 0 means refused, so the original draw runs. */
typedef struct TooieTransitionDecision {
    u32 id;
    u32 cut;
} TooieTransitionDecision;

/* Observe the raw BK diagnostics.frame at each point where the native hook called frame().
 * If the raw frame decreases, continuity restarts from its initial state. The return value is
 * the normalized construction frame. A raw value of 0xFFFFFFFF normalizes to 0. */
u32 tooie_transition_frame(u32 raw_frame);

/* Advances the generation of one view and marks it fresh. An out-of-range view is ignored. */
void tooie_transition_invalidate(u32 view);

/* Applies tooie_transition_invalidate to every view. */
void tooie_transition_invalidate_all(void);

/* 808000D8 entry. The view is that of a0. It must be out of range when a0 is not a live, plain-RDRAM object. */
void tooie_transition_config(u32 view);

/* C9214 entry. The first listing of object that has a valid view has that view invalidated.
 * Listings of object with an invalid view are skipped. An unlisted object is a no-op. */
void tooie_transition_free(u32 count, const u32 listed[TOOIE_TRANSITION_SLOTS],
                           const u32 listed_views[TOOIE_TRANSITION_SLOTS], u32 object);

/* C929C entry. Every view is invalidated. */
void tooie_transition_reset(void);

/* Returns 1 when object is the only listed object of view. Duplicate listings of object keep
 * the result from the last listing. */
int tooie_transition_registered(u32 count, const u32 listed[TOOIE_TRANSITION_SLOTS],
                                const u32 listed_views[TOOIE_TRANSITION_SLOTS], u32 object, u32 view);

/* Plain field reads for the projection path. Precondition: tooie_transition_registered has
 * already accepted view, which gives view < TOOIE_TRANSITION_VIEWS. */
u32 tooie_transition_drawn_frame(u32 view);
u32 tooie_transition_fresh(u32 view);

/* One owned mask draw of view in the normalized construction frame. */
TooieTransitionDecision tooie_transition_draw(u32 view, u32 frame);

/* The owned scope closed after root or graph groups were emitted. */
void tooie_transition_emitted(u32 view, u32 frame);

/* A78E8: the construction for frame was submitted. */
void tooie_transition_submitted(u32 frame);

/* A78E8 submit hook entry (transition_patches.c): tooie_transition_submitted for the frame
 * observed from the current raw BK diagnostics.frame. */
void tooie_transition_submit_current(void);

#endif
