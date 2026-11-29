#include "transition_state.h"

/* The initializer below lists exactly five views. */
_Static_assert(TOOIE_TRANSITION_VIEWS == 5u, "state initializer lists five views");

/* This is the only continuity state. An RDRAM restart reloads this initialized image. That reload
 * stands in for the native live.ram identity check, so no host RAM identity reaches guest code. */
static TooieTransitionState tooie_transition_state __attribute__((section(".tooie_transition_state"))) = {
    0u,
    {
        { 0u, 1u, 0u, 0u, 0u },
        { 0u, 1u, 0u, 0u, 0u },
        { 0u, 1u, 0u, 0u, 0u },
        { 0u, 1u, 0u, 0u, 0u },
        { 0u, 1u, 0u, 0u, 0u }
    }
};

/* Same values as the initializer. The fields are assigned one by one so that the compiler does
 * not emit a memcpy call. */
static void tooie_transition_restart(void)
{
    u32 i;

    tooie_transition_state.last_frame = 0u;
    for (i = 0u; i < TOOIE_TRANSITION_VIEWS; i++) {
        tooie_transition_state.view[i].generation = 0u;
        tooie_transition_state.view[i].fresh = 1u;
        tooie_transition_state.view[i].drawn_frame = 0u;
        tooie_transition_state.view[i].emitted_frame = 0u;
        tooie_transition_state.view[i].emitted_generation = 0u;
    }
}

u32 tooie_transition_frame(u32 raw_frame)
{
    if (raw_frame < tooie_transition_state.last_frame) {
        tooie_transition_restart();
    }
    tooie_transition_state.last_frame = raw_frame;
    if (raw_frame == TOOIE_TRANSITION_RAW_FRAME_INVALID) {
        return 0u;
    }
    return raw_frame;
}

void tooie_transition_invalidate(u32 view)
{
    if (view < TOOIE_TRANSITION_VIEWS) {
        /* u32 addition wraps modulo 2^32, the same as the native uint32_t generation. */
        tooie_transition_state.view[view].generation = tooie_transition_state.view[view].generation + 1u;
        tooie_transition_state.view[view].fresh = 1u;
    }
}

void tooie_transition_invalidate_all(void)
{
    u32 i;

    for (i = 0u; i < TOOIE_TRANSITION_VIEWS; i++) {
        tooie_transition_invalidate(i);
    }
}

void tooie_transition_config(u32 view)
{
    if (view < TOOIE_TRANSITION_VIEWS) {
        tooie_transition_invalidate(view);
    } else {
        tooie_transition_invalidate_all();
    }
}

void tooie_transition_free(u32 count, const u32 listed[TOOIE_TRANSITION_SLOTS],
                           const u32 listed_views[TOOIE_TRANSITION_SLOTS], u32 object)
{
    u32 i;

    /* Native listed() publishes no entries when the count is out of range. In that case its
     * free loop sees no valid view and does nothing. */
    if (count > TOOIE_TRANSITION_SLOTS) {
        return;
    }
    for (i = 0u; i < count; i++) {
        if (listed[i] == object && listed_views[i] < TOOIE_TRANSITION_VIEWS) {
            tooie_transition_invalidate(listed_views[i]);
            return;
        }
    }
    /* An unlisted pointer is a no-op in the original. Continuity of unrelated views is preserved. */
}

void tooie_transition_reset(void)
{
    tooie_transition_invalidate_all();
}

int tooie_transition_registered(u32 count, const u32 listed[TOOIE_TRANSITION_SLOTS],
                                const u32 listed_views[TOOIE_TRANSITION_SLOTS], u32 object, u32 view)
{
    u32 entries_in_view;
    int object_last_listed_in_view;
    u32 i;

    if (count > TOOIE_TRANSITION_SLOTS) {
        return 0;
    }
    if (view >= TOOIE_TRANSITION_VIEWS) {
        return 0;
    }
    if (object == 0u) {
        return 0;
    }
    entries_in_view = 0u;
    object_last_listed_in_view = 0;
    for (i = 0u; i < count; i++) {
        if (listed_views[i] == view) {
            entries_in_view = entries_in_view + 1u;
        }
        if (listed[i] == object) {
            /* A later listing of the same object replaces an earlier one. */
            object_last_listed_in_view = (listed_views[i] == view);
        }
    }
    if (!object_last_listed_in_view) {
        return 0;
    }
    if (entries_in_view != 1u) {
        return 0;
    }
    return 1;
}

u32 tooie_transition_drawn_frame(u32 view)
{
    return tooie_transition_state.view[view].drawn_frame;
}

u32 tooie_transition_fresh(u32 view)
{
    return tooie_transition_state.view[view].fresh;
}

TooieTransitionDecision tooie_transition_draw(u32 view, u32 frame)
{
    TooieTransitionDecision decision;

    decision.id = 0u;
    decision.cut = 0u;
    if (view >= TOOIE_TRANSITION_VIEWS) {
        return decision;
    }
    if (frame == 0u) {
        return decision;
    }
    if (tooie_transition_state.view[view].drawn_frame == frame) {
        return decision;
    }
    /* The frame is consumed here, before token admission. A refused token still counts as this
     * view's one owned draw in the construction. */
    tooie_transition_state.view[view].drawn_frame = frame;
    decision.id = TOOIE_TRANSITION_FIRST_ID + view * TOOIE_TRANSITION_STRIDE;
    decision.cut = tooie_transition_state.view[view].fresh;
    return decision;
}

void tooie_transition_emitted(u32 view, u32 frame)
{
    if (view < TOOIE_TRANSITION_VIEWS) {
        tooie_transition_state.view[view].emitted_frame = frame;
        tooie_transition_state.view[view].emitted_generation = tooie_transition_state.view[view].generation;
    }
}

void tooie_transition_submitted(u32 frame)
{
    u32 i;

    if (frame == 0u) {
        return;
    }
    for (i = 0u; i < TOOIE_TRANSITION_VIEWS; i++) {
        if (tooie_transition_state.view[i].emitted_frame != frame) {
            continue;
        }
        /* Only the generation that emitted in this construction becomes continuous. */
        if (tooie_transition_state.view[i].emitted_generation != tooie_transition_state.view[i].generation) {
            continue;
        }
        tooie_transition_state.view[i].fresh = 0u;
    }
}
