#ifndef TOOIE_FRAME_REPORT_H
#define TOOIE_FRAME_REPORT_H

/* Public, synchronous guest-to-host report value. All fields are 32-bit words;
 * addresses below are diagnostic values, never pointers for the host to follow.
 * The guest owns private layouts. This transport is independent of those layouts.
 * No consumer retains the pointer after tooie_observe_frame_boundary returns. */
#define TOOIE_FRAME_REPORT_VERSION 1u
#define TOOIE_FRAME_REPORT_BEGIN 1u
#define TOOIE_FRAME_REPORT_END 2u
#define TOOIE_FRAME_REPORT_LAYOUT 1u
#define TOOIE_FRAME_REPORT_FRAME 2u
#define TOOIE_FRAME_MENU_SLOTS 3u
#define TOOIE_FRAME_MENU_UNAVAILABLE 0u
#define TOOIE_FRAME_MENU_OBSERVED 2u

typedef struct TooieReportMenuSlot {
    unsigned int owner, frame, draws, fresh, emitted;
} TooieReportMenuSlot;
typedef struct TooieReportMenuContext {
    unsigned int valid, slot, owner, gfx, invocation, box, role, cut;
} TooieReportMenuContext;
typedef struct TooieReportMenu {
    unsigned int availability, sample_phase, selected, layout_version;
    unsigned int state_address, state_bytes, raw_frame;
    TooieReportMenuSlot slots[TOOIE_FRAME_MENU_SLOTS];
    TooieReportMenuContext active;
} TooieReportMenu;
typedef struct TooieFrameReport {
    unsigned int version, bytes, owner_key, phase;
    unsigned int epoch, map, pool_index, view, camera, projection;
    unsigned int camera_active, camera_latch, bridge_poisoned, control_slot;
    int requested_period, measured_period, live_period;
    unsigned int valid, bridge_next_block;
    unsigned int shadow_valid, shadow_source_pc, shadow_seen_epoch, shadow_id, shadow_group;
    unsigned int shadow_composite, shadow_mode_open, shadow_fault, shadow_args[4];
    TooieReportMenu menu;
    unsigned int shadow_branch_valid, shadow_branch_frame, shadow_cuts, shadow_declined;
} TooieFrameReport;

#ifdef __cplusplus
static_assert(sizeof(unsigned int) == 4 && sizeof(int) == 4 && sizeof(TooieFrameReport) == 260,
              "frame report v1 is 65 guest words");
#else
_Static_assert(sizeof(unsigned int) == 4 && sizeof(int) == 4 && sizeof(TooieFrameReport) == 260,
               "frame report v1 is 65 guest words");
#endif
#endif
