#include "menu_state.h"

#define TOOIE_MENU_HELPER __attribute__((section(".tooie_menu_helpers")))

_Static_assert(TOOIE_MENU_SLOTS == 3u, "state initializer lists three slots");

/* The only menu continuity state. Every field is initialized explicitly. Guest image
 * initialization reloads this image for each memory lifetime. */
static TooieMenuState tooie_menu_state __attribute__((section(".tooie_menu_state"))) = {
    0u,
    {
        { 0u, 0u, 0u, 0u, 0u },
        { 0u, 0u, 0u, 0u, 0u },
        { 0u, 0u, 0u, 0u, 0u }
    },
    { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }
};

static TOOIE_MENU_HELPER void tooie_menu_clear_context(TooieMenuContext *context)
{
    context->valid = 0u;
    context->slot = 0u;
    context->owner = 0u;
    context->gfx = 0u;
    context->invocation = 0u;
    context->box = 0u;
    context->role = 0u;
    context->cut = 0u;
}

static TOOIE_MENU_HELPER void tooie_menu_copy_context(TooieMenuContext *destination, const TooieMenuContext *source)
{
    destination->valid = source->valid;
    destination->slot = source->slot;
    destination->owner = source->owner;
    destination->gfx = source->gfx;
    destination->invocation = source->invocation;
    destination->box = source->box;
    destination->role = source->role;
    destination->cut = source->cut;
}

/* A taken slot starts with no draws, a fresh history and nothing emitted. */
static TOOIE_MENU_HELPER void tooie_menu_take_slot(TooieMenuSlot *entry, u32 owner, u32 frame)
{
    entry->owner = owner;
    entry->frame = frame;
    entry->draws = 0u;
    entry->fresh = 1u;
    entry->emitted = 0u;
}

/* Restores the same values as the initializer. */
static TOOIE_MENU_HELPER void tooie_menu_restart(void)
{
    u32 slot;

    tooie_menu_state.last_frame = 0u;
    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        tooie_menu_state.entries[slot].owner = 0u;
        tooie_menu_state.entries[slot].frame = 0u;
        tooie_menu_state.entries[slot].draws = 0u;
        tooie_menu_state.entries[slot].fresh = 0u;
        tooie_menu_state.entries[slot].emitted = 0u;
    }
    tooie_menu_clear_context(&tooie_menu_state.active);
}

/* Returns TOOIE_MENU_SLOTS when owner has no slot. */
static TOOIE_MENU_HELPER u32 tooie_menu_slot_of(u32 owner)
{
    u32 slot;

    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        if (tooie_menu_state.entries[slot].owner == owner) {
            return slot;
        }
    }
    return TOOIE_MENU_SLOTS;
}

/* Draw-time admission of an owner without a slot. Returns TOOIE_MENU_SLOTS when every slot is held
 * by a recent drawer. */
static TOOIE_MENU_HELPER u32 tooie_menu_admit(u32 owner, u32 frame)
{
    TooieMenuSlot *entry;
    u32 slot;

    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        entry = &tooie_menu_state.entries[slot];
        if (entry->owner == 0u && entry->frame != frame) {
            tooie_menu_take_slot(entry, owner, frame);
            return slot;
        }
    }
    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        entry = &tooie_menu_state.entries[slot];
        if (entry->owner == 0u) {
            continue;
        }
        if (frame <= entry->frame) {
            continue;
        }
        if (frame - entry->frame <= 1u) {
            continue;
        }
        tooie_menu_take_slot(entry, owner, frame);
        return slot;
    }
    return TOOIE_MENU_SLOTS;
}

TOOIE_MENU_HELPER u32 tooie_menu_frame(u32 raw_frame)
{
    if (raw_frame < tooie_menu_state.last_frame) {
        tooie_menu_restart();
    }
    tooie_menu_state.last_frame = raw_frame;
    if (raw_frame == TOOIE_MENU_RAW_FRAME_INVALID) {
        return 0u;
    }
    return raw_frame + 1u;
}

TOOIE_MENU_HELPER int tooie_menu_initialize(u32 owner, u32 frame)
{
    TooieMenuSlot *entry;
    u32 slot;

    if (owner == 0u) {
        return 0;
    }
    if (frame == 0u) {
        return 0;
    }
    slot = tooie_menu_slot_of(owner);
    if (slot < TOOIE_MENU_SLOTS) {
        entry = &tooie_menu_state.entries[slot];
        entry->fresh = 1u;
        entry->emitted = 0u;
        return 1;
    }
    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        entry = &tooie_menu_state.entries[slot];
        if (entry->owner == 0u && entry->frame != frame) {
            tooie_menu_take_slot(entry, owner, frame);
            return 1;
        }
    }
    return 0;
}

TOOIE_MENU_HELPER void tooie_menu_retire(u32 owner)
{
    TooieMenuSlot *entry;
    u32 slot;

    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        entry = &tooie_menu_state.entries[slot];
        if (entry->owner == owner) {
            entry->owner = 0u;
            entry->emitted = 0u;
        }
    }
}

TOOIE_MENU_HELPER void tooie_menu_enter(u32 owner, u32 gfx, u32 frame, TooieMenuContext *previous)
{
    TooieMenuContext *active = &tooie_menu_state.active;
    TooieMenuSlot *entry;
    u32 slot;
    u32 draw;

    tooie_menu_copy_context(previous, active);
    tooie_menu_clear_context(active);
    if (owner == 0u) {
        return;
    }
    if (gfx == 0u) {
        return;
    }
    if (frame == 0u) {
        return;
    }

    slot = tooie_menu_slot_of(owner);
    if (slot == TOOIE_MENU_SLOTS) {
        slot = tooie_menu_admit(owner, frame);
        if (slot == TOOIE_MENU_SLOTS) {
            return;
        }
    }

    entry = &tooie_menu_state.entries[slot];
    if (entry->frame != frame) {
        /* BK history continues only from the previous construction. */
        if (frame > entry->frame && frame - entry->frame > 1u) {
            entry->fresh = 1u;
        }
        entry->frame = frame;
        entry->draws = 0u;
        entry->emitted = 0u;
    }
    if (entry->draws >= TOOIE_MENU_INVOCATIONS) {
        return;
    }

    draw = entry->draws;
    entry->draws = draw + 1u;
    active->valid = 1u;
    active->slot = slot;
    active->owner = owner;
    active->gfx = gfx;
    active->invocation = draw;
    active->box = 0u;
    active->role = 0u;
    active->cut = entry->fresh;
}

TOOIE_MENU_HELPER void tooie_menu_leave(const TooieMenuContext *previous)
{
    tooie_menu_copy_context(&tooie_menu_state.active, previous);
}

TOOIE_MENU_HELPER int tooie_menu_occurrence(u32 box, u32 role)
{
    TooieMenuContext *active = &tooie_menu_state.active;

    if (active->valid == 0u) {
        return 0;
    }
    if (box >= TOOIE_MENU_BOXES || role >= TOOIE_MENU_ROLES) {
        active->valid = 0u;
        return 0;
    }
    active->box = box;
    active->role = role;
    return 1;
}

TOOIE_MENU_HELPER void tooie_menu_invalidate_active(void)
{
    tooie_menu_state.active.valid = 0u;
}

TOOIE_MENU_HELPER u32 tooie_menu_identity(u32 gfx, u32 component)
{
    const TooieMenuContext *active = &tooie_menu_state.active;
    u32 box_index;
    u32 occurrence_index;
    u32 component_index;

    if (active->valid == 0u) {
        return 0u;
    }
    if (active->gfx != gfx) {
        return 0u;
    }
    if (component >= TOOIE_MENU_COMPONENTS) {
        return 0u;
    }
    box_index = active->invocation * TOOIE_MENU_BOXES + active->box;
    occurrence_index = box_index * TOOIE_MENU_ROLES + active->role;
    component_index = occurrence_index * TOOIE_MENU_COMPONENTS + component;
    return TOOIE_MENU_FIRST_ID + active->slot * TOOIE_MENU_SLOT_STRIDE + component_index * TOOIE_MENU_COMPONENT_STRIDE;
}

TOOIE_MENU_HELPER void tooie_menu_emitted(void)
{
    if (tooie_menu_state.active.valid != 0u) {
        tooie_menu_state.entries[tooie_menu_state.active.slot].emitted = 1u;
    }
}

TOOIE_MENU_HELPER void tooie_menu_submitted(u32 frame)
{
    TooieMenuSlot *entry;
    u32 slot;

    for (slot = 0u; slot < TOOIE_MENU_SLOTS; slot++) {
        entry = &tooie_menu_state.entries[slot];
        if (entry->owner == 0u) {
            continue;
        }
        if (entry->frame != frame) {
            continue;
        }
        if (entry->emitted == 0u) {
            continue;
        }
        entry->fresh = 0u;
    }
}

TOOIE_MENU_HELPER void tooie_menu_active(TooieMenuContext *active)
{
    tooie_menu_copy_context(active, &tooie_menu_state.active);
}


/* Read-only copy for the frame report. The native side never follows this private
 * object's address or requires its size/field offsets. Metadata is still reported.
 * A report with a different number of menu slots is unavailable in this schema;
 * that diagnostic limit does not reject a game build or a draw. */
TOOIE_MENU_HELPER void tooie_menu_report(TooieReportMenu *report, u32 phase, int valid)
{
    u32 i;
    const TooieMenuContext *active = &tooie_menu_state.active;
    report->sample_phase = phase;
    report->selected = 1u;
    report->layout_version = 1u; /* diagnostic representation, not the private C layout */
    report->state_address = (u32)&tooie_menu_state;
    report->state_bytes = sizeof(tooie_menu_state);
    if (!valid || TOOIE_MENU_SLOTS != TOOIE_FRAME_MENU_SLOTS) return;
    report->availability = TOOIE_FRAME_MENU_OBSERVED;
    report->raw_frame = tooie_menu_state.last_frame;
    for (i = 0; i < TOOIE_FRAME_MENU_SLOTS; ++i) {
        const TooieMenuSlot *slot = &tooie_menu_state.entries[i];
        report->slots[i].owner = slot->owner;
        report->slots[i].frame = slot->frame;
        report->slots[i].draws = slot->draws;
        report->slots[i].fresh = slot->fresh;
        report->slots[i].emitted = slot->emitted;
    }
    report->active.valid = active->valid;
    report->active.slot = active->slot;
    report->active.owner = active->owner;
    report->active.gfx = active->gfx;
    report->active.invocation = active->invocation;
    report->active.box = active->box;
    report->active.role = active->role;
    report->active.cut = active->cut;
}
