/* E/R6 guest frame operation: complete func_800A7840 and its per-view construction func_800A73F4.
 * Original bodies: public banjo-tooie decomp src/core2/1E80A70.c
 * @ 7f7beddac98802b2a9002eeb2fdaf06b0f219890 (originals qualified by FRAME_BODY_QUALIFICATION_01.json).
 * The PARSED arm before submission and the wait before post-submit mutation are adapted from
 * BanjoRecomp patches/graphics_patches.c game_draw @ dbd52154bc1e00e56867b1fac94a8f907052f41b.
 * BanjoRecomp licence: maintained LICENSE is byte-identical to pinned BK COPYING (SHA-256
 * 3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986); THIRD_PARTY_NOTICES.md credits BK. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1

#if !defined(TOOIE_BK_PIPELINE) || TOOIE_BK_PIPELINE != 1
#error graphics_patches.c is admitted only in the BK composition (TOOIE_BK_PIPELINE must be 1)
#endif
#if !defined(TOOIE_BASELINE_HOST) || (TOOIE_BASELINE_HOST != 0 && TOOIE_BASELINE_HOST != 1)
#error Explicit boolean TOOIE_BASELINE_HOST selection required
#endif
#if !defined(TOOIE_PLAYER_BOUNDARY) || (TOOIE_PLAYER_BOUNDARY != 0 && TOOIE_PLAYER_BOUNDARY != 1)
#error Explicit boolean TOOIE_PLAYER_BOUNDARY selection required
#endif

#include "common.h"
#include "camera/camera_identity.h"
#include "silo/render_bridge.h"
#include "silo/bk_pipeline.h"
#include "transition_state.h"
#include "menu_patches.h"
#include "graphics_services.h"
#include "menu_state.h"
#include "camera/shadow_state.h"
#include "rt64_extended_gbi.h"

#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#define GRAPHICS_HELPER __attribute__((noinline))

/* tooie_bridge_required_stop sites reserved for this operation (FRAME_OBSERVER_CONTRACT_01). */
#define GRAPHICS_STOP_PREVIOUS_ARM 4u
#define GRAPHICS_STOP_GFX_OVERFLOW 5u
#define GRAPHICS_STOP_BRIDGE_IDENTITY 6u
#define GRAPHICS_STOP_MTX_OVERFLOW 8u
#define GRAPHICS_STOP_VTX_OVERFLOW 9u

/* Private camera/bridge/BK state is accessed through its C fields. Only the actual shared
 * runtime queue and original-game cursor layouts below are fixed contracts. */
_Static_assert(sizeof(OSMesgQueue) == sizeof(((struct TooieBkState*)0)->parsed_queue) &&
    sizeof(OSMesg) == sizeof(TooieBkWord), "existing parsed queue/message storage");
_Static_assert(sizeof(u32) == 4 && _Alignof(u32) == 4, "construction owner word");

/* Original D_80127658: the existing three-word Gfx/Mtx/Vtx cursor storage every pass consumes. */
typedef struct {
    Gfx* gfx;
    Mtx* mtx;
    Vtx* vtx;
} GraphicsCursors;
_Static_assert(sizeof(GraphicsCursors) == 12 &&
    __builtin_offsetof(GraphicsCursors, gfx) == 0 &&
    __builtin_offsetof(GraphicsCursors, mtx) == 4 &&
    __builtin_offsetof(GraphicsCursors, vtx) == 8, "original cursor words at 0/4/8");

extern GraphicsCursors D_80127658;
extern s16 D_80127632;
extern s16 D_80127634;
extern u32 D_80127650;
extern s16 D_8007BEDA;
extern u32 D_8007BCD0[2], D_8007BCD8[2], D_8007BCE0[2];
extern u32 D_8007BCE8;

/* Original callees, typed for this caller. Pointer arguments are the same o32 word the public
 * source passes as &D_80127658; ignored returns are declared void here. */
void func_8001A4B8(GraphicsCursors* buffers);
s32 func_80014F58(void);
void func_80015410(void);
s32 func_8001BD50(f32 threshold);
void func_800A7FD4(void);
void func_800E82EC(void);
void func_8001A270(Gfx* start, Gfx* end);
void func_80015878(void);
void func_800E4628(void);

void func_800A8670(void);
void func_800A9378(void);
void func_800F5184(void);
void func_800A8BA8(Gfx** gfx, s32 frame_param);
s32 func_800A8BD4(GraphicsCursors* buffers, s32 first_view, s32 frame_param);
s32 func_800A89F8(void);
void func_800E9F20(s32 view, s32 frame_param);
void func_800A8CCC(GraphicsCursors* buffers, s32 frame_param);
void func_800A9AA4(GraphicsCursors* buffers);
s32 func_800EA358(void);
void func_800EB51C(s32 pass, GraphicsCursors* buffers);
void func_800C0984(GraphicsCursors* buffers);
void func_800C9358(GraphicsCursors* buffers, s32 frame_param);
void func_800C0130(GraphicsCursors* buffers);
void func_800FA508(GraphicsCursors* buffers);
void func_800B7448(GraphicsCursors* buffers);
void func_800C940C(GraphicsCursors* buffers, s32 frame_param);
void func_800E7EF4(Gfx** gfx);
void func_800F51A8(void);
void func_800D36A8(void);
void func_800FFC90(void);
void func_800A89BC(s32 view);

/* Existing guest owners (camera_hook_leaves.c, shadow_projection.c, bk_pipeline.c,
 * minimum_cutscene.c); declared with their definitions' signatures, linked normally. */
void tooie_camera_construction_begin(u32 owner_frame, u32 saved_root);
void tooie_camera_construction_end(u32 owner_frame);
void tooie_shadow_reset(u32 owner_frame);
void tooie_bk_branch_submitted(void);
#if TOOIE_BASELINE_HOST
void tooie_baseline_widescreen_frame(void);
#endif


/* @recomp Report a value through the existing synchronous native frame import.
 * Private state stays guest-owned: only this guest code reads its members.
 * No field below changes drawing, scheduling, validity or game state. */
static int report_range(u32 address, u32 bytes, u32 alignment) {
    return address >= 0x80000000u && bytes <= 0x01000000u &&
        address <= 0x81000000u - bytes && !(address & (alignment - 1u));
}

static GRAPHICS_HELPER void report_frame(u32 owner_key, u32 phase) {
    TooieFrameReport report;
    volatile u32* report_words = (volatile u32*)&report;
    const struct TooieCameraControl* camera = &tooie_camera_state.control;
    int bk_valid;
    u32 pool;
    u32 base;
    u32 i;

    /* Word stores, as the camera record clears do: an aggregate zero initializer of this size becomes a memset call,
     * which the guest image does not have. */
    for (i = 0; i < sizeof(report) / sizeof(u32); ++i) {
        report_words[i] = 0;
    }
    if (phase != TOOIE_FRAME_REPORT_BEGIN && phase != TOOIE_FRAME_REPORT_END) {
        /* PreBegin remains the existing no-sample call. */
        tooie_observe_frame_boundary(owner_key, phase, 0);
        return;
    }
    report.version = TOOIE_FRAME_REPORT_VERSION;
    report.bytes = sizeof(report);
    report.owner_key = owner_key;
    report.phase = phase;
    /* These original scalar addresses are the same game ABI previously read by
     * the native report. They are not private patch-state offsets. */
    report.map = *(volatile u16*)0x80132DC2u;
    report.pool_index = (u32)(s32)D_8007BEDA;
    report.view = *(volatile u32*)0x80127674u;
    report.camera = *(volatile u32*)0x8012D500u;
    report.projection = *(volatile u32*)0x8012D558u;
    report.control_slot = *(volatile u32*)0x801354DCu;
    report.requested_period = *(volatile s32*)0x8007913Cu;
    report.measured_period = *(volatile s16*)0x80078F64u;
    report.live_period = *(volatile s32*)0x80079138u;

    bk_valid = report_range((u32)&tooie_bk_state, sizeof(tooie_bk_state), 4u) &&
        tooie_bk_state.magic == TOOIE_BK_MAGIC && tooie_bk_state.layout == TOOIE_BK_LAYOUT;
    tooie_menu_report(&report.menu, phase, bk_valid);
    if (bk_valid) {
        report.shadow_branch_valid = 1u;
        report.shadow_branch_frame = tooie_bk_state.diagnostics.frames;
        report.shadow_cuts = tooie_bk_state.shadow_cuts;
        report.shadow_declined = tooie_bk_state.shadow_declined;
    }
    if (report_range((u32)&tooie_camera_state, sizeof(tooie_camera_state), 4u) &&
        report_range((u32)&tooie_render_bridge_state, sizeof(tooie_render_bridge_state), 4u) &&
        camera->magic == TOOIE_CAMERA_MAGIC && camera->layout == TOOIE_CAMERA_LAYOUT &&
        tooie_render_bridge_state.magic == TOOIE_BRIDGE_MAGIC &&
        tooie_render_bridge_state.layout == TOOIE_BRIDGE_LAYOUT) {
        report.valid = TOOIE_FRAME_REPORT_LAYOUT;
        report.epoch = camera->epoch;
        report.camera_active = camera->active;
        report.camera_latch = camera->latch;
        report.bridge_poisoned = tooie_render_bridge_state.poisoned;
        report.bridge_next_block = tooie_render_bridge_state.next_block;
        pool = report.pool_index;
        if (pool < 2u && camera->active && camera->epoch && camera->epoch != 0xFFFFFFFFu &&
            camera->epoch == tooie_render_bridge_state.epoch &&
            report_range(tooie_camera_state.owner_frame, sizeof(u32), 4u) &&
            tooie_camera_state.owner_frame == owner_key) {
            base = (u32)&tooie_camera_main[pool][0];
            if (report_range(base, sizeof(tooie_camera_main[pool]), 16u) &&
                camera->main_base == base && camera->main_end == base + sizeof(tooie_camera_main[pool]) &&
                camera->main_begin >= base && camera->main_begin <= camera->main_end && D_8007BCD0[pool] == base)
                report.valid |= TOOIE_FRAME_REPORT_FRAME;
        }
        if (phase == TOOIE_FRAME_REPORT_END && (report.valid & TOOIE_FRAME_REPORT_FRAME) &&
            report_range((u32)&shadow_pending, sizeof(shadow_pending), 4u) &&
            shadow_pending.magic == 0x53484403u && shadow_pending.epoch == camera->epoch) {
            report.shadow_valid = 1u;
            report.shadow_id = shadow_pending.id;
            report.shadow_seen_epoch = shadow_pending.seen_epoch;
            report.shadow_group = shadow_pending.group;
            report.shadow_composite = shadow_pending.composite;
            report.shadow_mode_open = shadow_pending.mode_open;
            report.shadow_fault = shadow_pending.fault;
            for (i = 0; i < 4u; ++i) report.shadow_args[i] = shadow_pending.args[i];
            report.shadow_source_pc = shadow_pending.source_pc;
        }
    }
    tooie_observe_frame_boundary(owner_key, phase, &report);
}

/* @tooie One-time bridge magic/layout check formerly done by native render begin. */
static __attribute__((section(".tooie_graphics_state"), aligned(4), used))
u32 tooie_graphics_bridge_checked = 0;

static GRAPHICS_HELPER void count_saturating(volatile TooieBkWord* counter)
{
    if (*counter != 0xFFFFFFFFu) {
        *counter += 1u;
    }
}

/* @tooie Former native construction_end_check: only the selected ordinary camera MAIN pool is
 * checked; its cursor must stay inside [slot, slot + TOOIE_CAMERA_M_BYTES] inclusive. */
static GRAPHICS_HELPER void check_construction_end(void)
{
    s32 index = D_8007BEDA;
    u32 slot;
    u32 cursor;

    if (index < 0 || index > 1) {
        return;
    }
    if (D_8007BCE8 != 0) {
        return;
    }
    slot = (u32)&tooie_camera_main[index][0];
    if (D_8007BCD0[index] != slot) {
        return;
    }
    cursor = (u32)D_80127658.gfx;
    if (cursor < slot || cursor - slot > TOOIE_CAMERA_M_BYTES) {
        tooie_bridge_required_stop(GRAPHICS_STOP_GFX_OVERFLOW);
    }
}

/* Complete original per-view construction (world, UI, transitions, text, cache writeback, tail). */
RECOMP_FORCE_PATCH void func_800A73F4(s32 unused_value, s32 frame_param)
{
    GraphicsCursors* buffers = &D_80127658;
    Mtx* mtx_start = buffers->mtx;
    Vtx* vtx_start = buffers->vtx;
    s32 mtx_bytes;
    s32 vtx_bytes;

    func_800A8670();
    func_800A9378();
    func_800F5184();
    func_800A8BA8(&buffers->gfx, frame_param);
    while (func_800A8BD4(buffers, -1, frame_param) != 0) {
        func_800E9F20(func_800A89F8(), frame_param);
    }
    func_800A8CCC(buffers, frame_param);
    if (D_80127632 == 5) {
        func_800A9AA4(buffers);
    }
    if (func_800EA358() != 0) {
        func_800EB51C(3, buffers);
    }
    func_800C0984(buffers);
    func_800C9358(buffers, frame_param);
    func_800C0130(buffers);
    if (func_800EA358() != 0) {
        func_800EB51C(4, buffers);
    }
    func_800FA508(buffers);
    func_800B7448(buffers);
    func_800C940C(buffers, frame_param);
    /* @recomp Selected graphics_rate.c replacement: refresh hint, sync and end before the VI wait. */
    func_800E7EF4(&buffers->gfx);

    /* Original signed 32-bit byte lengths and rounding. */
    mtx_bytes = (s32)((u32)buffers->mtx - (u32)mtx_start);
    osWritebackDCache(mtx_start, (mtx_bytes >> 6) << 6);
    vtx_bytes = (s32)((u32)buffers->vtx - (u32)vtx_start);
    osWritebackDCache(vtx_start, (vtx_bytes >> 4) * 16);
    /* @recomp BK graphics_patches.c:136-142: bound this frame's Mtx and Vtx use on the published buffers.
     * End-of-construction detection only; it cannot see an earlier write past either arena. */
    if (D_8007BCE8 == 0 && D_8007BEDA >= 0 && D_8007BEDA <= 1) {
        s32 index = D_8007BEDA;
        u32 mbase = D_8007BCD8[index];
        u32 vbase = D_8007BCE0[index];

        if (mbase == (u32)&tooie_camera_matrix[index][0] &&
            (u32)mtx_start - mbase <= TOOIE_CAMERA_MAIN_MATRIX_BYTES &&
            (u32)buffers->mtx - mbase > TOOIE_CAMERA_MAIN_MATRIX_BYTES) {
            tooie_bridge_required_stop(GRAPHICS_STOP_MTX_OVERFLOW);
        }
        if (vbase != 0u && (u32)vtx_start - vbase <= 0x1AE0u && (u32)buffers->vtx - vbase > 0x1AE0u) {
            tooie_bridge_required_stop(GRAPHICS_STOP_VTX_OVERFLOW);
        }
    }

    func_800F51A8();
    func_800D36A8();
    func_800FFC90();
    /* The original argument is the vertex length multiplied by zero. */
    func_800A89BC(0);
}

RECOMP_FORCE_PATCH void func_800A7840(s32 frame_param)
{
    GraphicsCursors* buffers = &D_80127658;
    OSMesgQueue* parsed_queue = (OSMesgQueue*)&tooie_bk_state.parsed_queue[0];
    OSMesg* parsed_message = (OSMesg*)&tooie_bk_state.parsed_message;
    /* @tooie This local's address is the construction owner key for the whole call. */
    u32 construction_owner __attribute__((aligned(4))) = 0;
    u32 owner_key = (u32)&construction_owner;
    Gfx* gfx_start;

    func_8001A4B8(buffers);
    if (D_80127634 != 0) {
        func_8001A4B8(buffers);
    }
    gfx_start = buffers->gfx;

    if (tooie_graphics_bridge_checked == 0) {
        /* @tooie Native render begin enabled the player boundary only in that profile. */
#if TOOIE_PLAYER_BOUNDARY
        tooie_render_bridge_state.player.enabled = 1u;
#endif
        tooie_graphics_bridge_checked = 1u;
    }

    /* @tooie Sample the previous construction before camera begin advances the epoch. */
    report_frame(owner_key, TOOIE_FRAME_PHASE_PRE_BEGIN);

    /* @tooie Camera begin advances the render epoch; no second advance here. */
    tooie_camera_construction_begin(owner_key, (u32)gfx_start);
#if TOOIE_BASELINE_HOST
    tooie_baseline_widescreen_frame();
#endif
    tooie_shadow_reset(owner_key);
    report_frame(owner_key, TOOIE_FRAME_PHASE_BEGIN);
    tooie_bk_frame_begin();

    /* @recomp BK graphics_patches.c game_draw: enable the extended GBI and set the texture wrap
     * after camera begin has recorded the original display-list start, before drawing the first view. */
    gEXEnable(buffers->gfx++);
    /* @recomp BK graphics_patches.c: turn off near clipping (depth clamp) so the camera does not clip through
     * geometry at wide aspect ratios. */
    gEXSetNearClipping(buffers->gfx++, FALSE);
    gEXSetTexcoordWrapPoint(buffers->gfx++, 256 * 4, 256 * 4);

    func_800A73F4(func_80014F58(), frame_param);

    if (D_80127634 == 0) {
        Gfx* gfx_end = buffers->gfx;

        func_80015410();
        if (D_80127650 == 0) {
            if (func_8001BD50(0.4f) != 0) {
                func_800A7FD4();
            }
        }
        func_800E82EC();

        if (tooie_bk_state.parsed_armed != 0) {
            tooie_bridge_required_stop(GRAPHICS_STOP_PREVIOUS_ARM);
        }
        /* @recomp BK game_draw: queue the PARSED event for the submitted list before submitting it. */
        osCreateMesgQueue(parsed_queue, parsed_message, 1);
        osExQueueDisplaylistEvent(parsed_queue, NULL, gfx_start, OS_EX_DISPLAYLIST_EVENT_PARSED);
        tooie_bk_state.parsed_root = (u32)gfx_start;
        tooie_bk_state.parsed_armed = 1u;
        count_saturating(&tooie_bk_state.diagnostics.parsed_arms);

        /* @tooie Only an actually submitted construction commits its emissions. */
        tooie_bk_branch_submitted();
        tooie_menu_submit_current();
        tooie_transition_submit_current();
        func_8001A270(gfx_start, gfx_end);
    }

    check_construction_end();
    if (tooie_bk_state.parsed_armed != 0) {
        /* @recomp BK game_draw: wait for the parse before post-submit mutation. */
        osRecvMesg(parsed_queue, NULL, OS_MESG_BLOCK);
        tooie_bk_state.parsed_armed = 0u;
        count_saturating(&tooie_bk_state.diagnostics.parsed_waits);
    } else {
        count_saturating(&tooie_bk_state.diagnostics.suppressed_waits);
    }

    func_80015878();
    func_800E4628();
    report_frame(owner_key, TOOIE_FRAME_PHASE_END);
    tooie_camera_construction_end(owner_key);
    D_80127634 = 0;
    D_80127650 = 0;
}
