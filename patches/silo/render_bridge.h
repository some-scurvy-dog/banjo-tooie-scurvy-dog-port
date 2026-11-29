#ifndef TOOIE_BASELINE_RENDER_BRIDGE_H
#define TOOIE_BASELINE_RENDER_BRIDGE_H
#ifdef TOOIE_BRIDGE_GUEST
#include "common.h"
typedef u32 TooieBridgeWord;
/* Native termination only; the guest owns the unsafe-close decision. */
void tooie_bridge_required_stop(u32 site);
#else
#include <stdint.h>
typedef uint32_t TooieBridgeWord;
#endif
#define TOOIE_BRIDGE_MAGIC 0x42524731u
#define TOOIE_BRIDGE_LAYOUT 5u
#define TOOIE_BRIDGE_STATE_BYTES (sizeof(struct TooieRenderBridgeState))
#define TOOIE_BRIDGE_MAX_BIRTH 0xFFFFFFFEu
#define TOOIE_BRIDGE_BLOCK_COUNT 0x80000u
#define TOOIE_BRIDGE_BLOCK_VALID 0x80000000u
#define TOOIE_BRIDGE_ID_BASE 0x90000000u
#define TOOIE_BRIDGE_SLOT_COUNT 200u
#define TOOIE_BRIDGE_REASON_COUNT 20u
#define TOOIE_BRIDGE_PALETTE_ROUTE 0x80000000u
#define TOOIE_BRIDGE_PALETTE_ADMITTED 3u
#define TOOIE_BRIDGE_CPU_ROOT_ROUTE 0x80000001u
#define TOOIE_BRIDGE_CPU_ROOT_ADMITTED 4u
#define TOOIE_BRIDGE_TITLE53_ROUTE 0x80000005u
#define TOOIE_BRIDGE_TITLE53_ADMITTED 6u
/* gEXMatrixGroup word 2 shared by several owners (e.g. silo_push):
 * SIMPLE, PUSH, MODELVIEW; position/rotation/scale/skew/perspective
 * INTERPOLATE; vertices and texcoords SKIP; tile and look-at AUTO; LINEAR, no edit,
 * aspect AUTO. The CPU-root/CPU625 groups differ only by vertex AUTO (0x02014AA9).
 * The value identifies an interpolation tuple, not a route. */
#define TOOIE_BRIDGE_PALETTE_LEAF_POLICY 0x02010AA9u
#define TOOIE_BRIDGE_PALETTE_ROOT_POLICY 0x0201154Eu
enum TooieBridgeReason {
    TOOIE_BRIDGE_REENTRY = 0,
    TOOIE_BRIDGE_EPOCH = 1,
    TOOIE_BRIDGE_POISONED = 2,
    TOOIE_BRIDGE_POOL = 3,
    TOOIE_BRIDGE_OVERRIDE = 4,
    TOOIE_BRIDGE_RANGE = 5,
    TOOIE_BRIDGE_ALIGN = 6,
    TOOIE_BRIDGE_SLOT = 7,
    TOOIE_BRIDGE_BIRTH = 8,
    TOOIE_BRIDGE_SELECTOR = 9,
    TOOIE_BRIDGE_VIEW = 10,
    TOOIE_BRIDGE_PHASE = 11,
    TOOIE_BRIDGE_ANIMATION = 12,
    TOOIE_BRIDGE_EXPRESSION = 13,
    TOOIE_BRIDGE_DEFORM = 14,
    TOOIE_BRIDGE_MODEL_DATA = 15,
    TOOIE_BRIDGE_DUPLICATE = 16,
    TOOIE_BRIDGE_CAPACITY = 17,
    TOOIE_BRIDGE_BLOCKS = 18,
    TOOIE_BRIDGE_CURSOR_DROP = 19
};
struct TooieBridgeSlot {
    TooieBridgeWord birth, selector_pair, block_and_valid, stamp;
};
struct TooieSiloSlot {
    TooieBridgeWord birth, pair, block_and_valid, stamp, seen_mask, model, controller, flags;
    TooieBridgeWord root[10];
};
struct TooieSiloContext {
    TooieBridgeWord actor, descriptor, birth, pair, view, phase, epoch, buffers;
    TooieBridgeWord rootnode, model, controller, idbase, admitted, seen_roles, active_roles, slot;
};
struct TooieActorPaletteSlot {
    TooieBridgeWord birth, pair, block_and_valid, stamp, leaf0_seen, model, controller, flags;
    TooieBridgeWord camera_id[4], effective_selector, pose, leaf1_seen;
    TooieBridgeWord leaf_offset[2], camera_cut_views;
};
struct TooieActorPaletteContext {
    TooieBridgeWord actor, descriptor, birth, pair, view, phase, epoch, buffers;
    TooieBridgeWord gfx_begin, gfx_base, pool_index, idbase, admitted, leaf_role, open_group, slot;
};
struct TooieNpc665Slot {
    TooieBridgeWord birth, pair, block_and_valid, stamp, seen_mask, model, controller, flags;
    TooieBridgeWord camera_id[4], pose_handle, controller_handle, camera_cut_views;
    /* TOOIE_SKELETAL_ROUTE only: poses | max bones<<8 | max hybrids<<16. */
    TooieBridgeWord skeletal_limits, reserved[2];
};
struct TooieNpc665Sidecar {
    union {
        struct { TooieBridgeWord actor_data, capture_count, event; } pending;
        struct { TooieBridgeWord emitted_bones, current_bone_role, emitted_hybrid_calls; } admitted;
    } phase;
    TooieBridgeWord control;
};
struct TooieSiloOccurrence {
    TooieBridgeWord epoch, slot, birth, pair, model, view_phase, idbase, template_draw, role_mask;
    TooieBridgeWord mtx[9];
};
struct TooiePlayerBoundary {
    TooieBridgeWord enabled, owner, component, model, selector_handle, slot, view_phase;
    TooieBridgeWord stamp, idbase, buffers, base, pool_index, begin, end;
    TooieBridgeWord calls, admissions, refusals, last_reason, changes, reissues;
    TooieBridgeWord pending_refusals, tripwires, effective_model_asset;
    TooieBridgeWord emitted_bones;
    TooieBridgeWord current_bone_role, emitted_leaf_calls;
};
/* PC[8] full view: retained primary identity per authenticated roster slot and view index
 * (A89F8 record index; holes are not compacted). Today's identity fields, one entry each. */
struct TooiePlayerEntry {
    TooieBridgeWord owner, component, model, selector_handle;
    TooieBridgeWord effective_model_asset, view_phase, idbase, stamp;
};
/* PC[8] secondary (layout 5): the single in-flight route token (never history), the retained
 * identity per (roster slot, view index, route) and the protected SECONDARY ledger. */
struct TooieSecondaryRoute {
    TooieBridgeWord state, route, owner, epoch, frame, view, faults, opens;
};
struct TooieSecondaryEntry {
    TooieBridgeWord owner, component, model, selector_handle;
    TooieBridgeWord effective_model_asset, view_phase, idbase, stamp;
    TooieBridgeWord limits, reserved[3];
};
struct TooieSecondaryLedger {
    TooieBridgeWord bytes, highwater, paid, seen_main, seen_late, unauthenticated;
    TooieBridgeWord admissions, refusals, last_reason, last_route, reissues, changes;
};
struct TooieRenderBridgeState {
    TooieBridgeWord magic;
    TooieBridgeWord layout;
    TooieBridgeWord epoch;
    TooieBridgeWord seen_epoch;
    TooieBridgeWord extra_bytes;
    TooieBridgeWord last_end;
    TooieBridgeWord poisoned;
    TooieBridgeWord active;
    TooieBridgeWord birth_cursor;
    TooieBridgeWord next_block;
    TooieBridgeWord calls;
    TooieBridgeWord admissions;
    TooieBridgeWord birth_count;
    TooieBridgeWord birth_saturated;
    TooieBridgeWord extra_highwater;
    TooieBridgeWord tripwire_count;
    TooieBridgeWord poison_count;
    TooieBridgeWord last_id;
    TooieBridgeWord last_slot;
    TooieBridgeWord last_birth;
    TooieBridgeWord raw_8c;
    TooieBridgeWord raw_94;
    TooieBridgeWord raw_7b;
    TooieBridgeWord raw_78;
    TooieBridgeWord raw_70;
    TooieBridgeWord refused[TOOIE_BRIDGE_REASON_COUNT];
    TooieBridgeWord births[TOOIE_BRIDGE_SLOT_COUNT];
    struct TooieBridgeSlot slots[TOOIE_BRIDGE_SLOT_COUNT];
    union {
        struct TooieSiloSlot silo[TOOIE_BRIDGE_SLOT_COUNT];
        struct TooieActorPaletteSlot palette[TOOIE_BRIDGE_SLOT_COUNT];
        struct TooieNpc665Slot npc665[TOOIE_BRIDGE_SLOT_COUNT];
    };
    TooieBridgeWord silo_valid_count, silo_depth;
    union {
        struct TooieSiloContext silo_context;
        struct TooieActorPaletteContext palette_context;
    };
    TooieBridgeWord silo_calls, silo_admissions, silo_refusals, silo_last_reason;
    struct TooieSiloOccurrence silo_occurrence;
    struct TooiePlayerBoundary player;
    struct TooiePlayerEntry primary[8][4];
    /* Protected PRIMARY partition ledger, reset per construction epoch, and the open paid entry
     * (1+slot*4+view; 0 when no player paid scope is open). The last word is reserved. */
    TooieBridgeWord primary_bytes, primary_highwater, primary_paid, primary_reserved;
    struct TooieSecondaryRoute secondary_route;
    struct TooieSecondaryEntry secondary[8][4][2];
    struct TooieSecondaryLedger secondary_ledger;
};
extern volatile struct TooieRenderBridgeState tooie_render_bridge_state;
#ifdef __cplusplus
#define TOOIE_BRIDGE_ASSERT static_assert
#else
#define TOOIE_BRIDGE_ASSERT _Static_assert
#endif
TOOIE_BRIDGE_ASSERT(sizeof(TooieBridgeWord) == 4, "bridge guest word");
/* These are live union relationships, not fixed private offsets. actor_palette.c renews its
 * record through silo_retire(&SS.silo[slot]); draw_boundaries shares the capture context. */
TOOIE_BRIDGE_ASSERT(sizeof(struct TooieSiloSlot) == sizeof(struct TooieActorPaletteSlot) &&
    sizeof(struct TooieSiloSlot) == sizeof(struct TooieNpc665Slot), "shared union array stride");
TOOIE_BRIDGE_ASSERT(sizeof(struct TooieSiloContext) == sizeof(struct TooieActorPaletteContext),
    "shared context capture and restoration extent");
#define TOOIE_BRIDGE_SHARED_SLOT_FIELD(field) \
    TOOIE_BRIDGE_ASSERT(__builtin_offsetof(struct TooieSiloSlot, field) == \
        __builtin_offsetof(struct TooieActorPaletteSlot, field) && \
        __builtin_offsetof(struct TooieSiloSlot, field) == __builtin_offsetof(struct TooieNpc665Slot, field), \
        "shared union slot " #field)
TOOIE_BRIDGE_SHARED_SLOT_FIELD(birth);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(pair);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(block_and_valid);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(stamp);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(model);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(controller);
TOOIE_BRIDGE_SHARED_SLOT_FIELD(flags);
#undef TOOIE_BRIDGE_SHARED_SLOT_FIELD
/* draw_boundaries captures through silo_context; palette/NPC owners read these words
 * through palette_context, and the checked end reads admitted back through silo_context. */
TOOIE_BRIDGE_ASSERT(
    __builtin_offsetof(struct TooieSiloContext, actor) == __builtin_offsetof(struct TooieActorPaletteContext, actor) &&
    __builtin_offsetof(struct TooieSiloContext, descriptor) == __builtin_offsetof(struct TooieActorPaletteContext, descriptor) &&
    __builtin_offsetof(struct TooieSiloContext, birth) == __builtin_offsetof(struct TooieActorPaletteContext, birth) &&
    __builtin_offsetof(struct TooieSiloContext, pair) == __builtin_offsetof(struct TooieActorPaletteContext, pair) &&
    __builtin_offsetof(struct TooieSiloContext, view) == __builtin_offsetof(struct TooieActorPaletteContext, view) &&
    __builtin_offsetof(struct TooieSiloContext, phase) == __builtin_offsetof(struct TooieActorPaletteContext, phase) &&
    __builtin_offsetof(struct TooieSiloContext, epoch) == __builtin_offsetof(struct TooieActorPaletteContext, epoch) &&
    __builtin_offsetof(struct TooieSiloContext, buffers) == __builtin_offsetof(struct TooieActorPaletteContext, buffers) &&
    __builtin_offsetof(struct TooieSiloContext, admitted) == __builtin_offsetof(struct TooieActorPaletteContext, admitted) &&
    __builtin_offsetof(struct TooieSiloContext, slot) == __builtin_offsetof(struct TooieActorPaletteContext, slot),
    "Silo/palette context shared capture and admission words");
#undef TOOIE_BRIDGE_ASSERT
#endif
