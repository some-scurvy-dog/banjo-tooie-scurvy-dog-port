/* Guest-owned recorded divisor for the original replay wait, and the two original owners that use it.
 *
 * Banjo: Recompiled (BanjoRecomp ec859632 patches/timing_patches.c) owns its demo cadence with whole RECOMP_PATCH
 * bodies: demo_readInput stores the recorded divisor and viMgr_func_8024BFA0 returns it. Tooie reads its divisor
 * inside the controller update func_8001608C and waits in func_800151BC, so both are whole guest copies here
 * (O22). They call the three helpers directly at the statements where the retired raw hooks ran, and the camera raw
 * omits both originals. Nothing native calls the helpers. */
#include "demo_timing.h"
#include "player_details.h"

typedef unsigned int u32;
typedef int s32;
typedef unsigned short u16;
typedef short s16;
typedef unsigned char u8;
typedef signed char s8;
typedef float f32;

__attribute__((section(".tooie_demo_timing_state")))
struct DemoTimingState tooie_demo_timing_state = {0, 0};

#define DEMO_HELPER __attribute__((section(".tooie_demo_timing_helpers"),noinline))

/* A new replay record clears both the pending and the active divisor. */
DEMO_HELPER void tooie_demo_begin(void) {
    tooie_demo_timing_state.pending = 0;
    tooie_demo_timing_state.active = 0;
}

/* Only pending changes here. Any nonzero availability admits the record, whose divisor
 * is clamped to 1..15; an unavailable record leaves no pending divisor. */
DEMO_HELPER void tooie_demo_record(s32 divisor, s32 available) {
    u32 pending;

    if (!available) {
        pending = 0;
    } else if (divisor < 1) {
        pending = 1;
    } else if (divisor > 15) {
        pending = 15;
    } else {
        pending = (u32)divisor;
    }
    tooie_demo_timing_state.pending = pending;
}

/* The frame's first wait query moves pending (zero included) to active and clears
 * pending; that frame's later loop queries reuse active. */
DEMO_HELPER s32 tooie_demo_wait(s32 original, s32 first) {
    u32 active;

    if (first) {
        tooie_demo_timing_state.active = tooie_demo_timing_state.pending;
        tooie_demo_timing_state.pending = 0;
    }
    active = tooie_demo_timing_state.active;
    return active != 0 ? (s32)active : original;
}

/* O22: whole guest copies of the original replay owners. The source is A7 (Allomgie 7f7bedd) src/core1/1E2C940.c:180
 * and src/core1/1E2D890.c:185, both compiled from C, and their linked text is byte-identical to the original ROM
 * (O22 QUALIFICATION.json). The bodies are .recomp_patch replacements of their .core1 originals. Every original
 * call keeps its order and arguments; the only additions are the @recomp calls. */
#define DEMO_PATCH __attribute__((section(".recomp_patch"),noinline))

/* libultra views, declared as ultralib declares them. Only the fields these bodies read are relied on. */
typedef struct OSThread OSThread;
typedef void* OSMesg;
typedef struct {
    void* mtqueue;
    void* fullqueue;
    s32 validCount;
    s32 first;
    s32 msgCount;
    OSMesg* msg;
} OSMesgQueue;
_Static_assert(__builtin_offsetof(OSMesgQueue, validCount) == 8, "ultralib OSMesgQueue.validCount");
_Static_assert(sizeof(OSMesgQueue) == 0x18, "ultralib OSMesgQueue extent");

/* OSContPad: one controller read (A7 1E2D890.c ContPad1608C). */
typedef struct {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 errnum;
} ContPad;
_Static_assert(sizeof(ContPad) == 6, "OSContPad extent");

#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK 1
#define DPC_STATUS_FREEZE 0x2
#define NULL ((void*)0)
#define CONT_NO_RESPONSE_ERROR 0x8

#define A_BUTTON 0x8000
#define B_BUTTON 0x4000
#define Z_TRIG 0x2000
#define START_BUTTON 0x1000
#define U_JPAD 0x0800
#define D_JPAD 0x0400
#define L_JPAD 0x0200
#define R_JPAD 0x0100
#define L_TRIG 0x0020
#define R_TRIG 0x0010
#define U_CBUTTONS 0x0008
#define D_CBUTTONS 0x0004
#define L_CBUTTONS 0x0002
#define R_CBUTTONS 0x0001

/* Original callees, declared as A7 declares them (1E2C940.c, 1E2D890.c and ultralib). */
extern s32 osSetThreadPri(OSThread* thread, s32 priority);
extern s32 osGetThreadPri(OSThread* thread);
extern s32 osRecvMesg(OSMesgQueue* queue, OSMesg* message, s32 flags);
extern void osYieldThread(void);
extern void osViBlack(u8 active);
extern void osViSwapBuffer(void* framebuffer);
extern void* osViGetCurrentFramebuffer(void);
extern void* osViGetNextFramebuffer(void);
extern u32 osDpGetStatus(void);
extern void func_80013500(s32 arg0);
extern void func_80013488(void);
extern void func_800134C4(void);
extern s32 func_80013474(void);
extern s32 func_80014F38(void);
extern s32 func_80015184(void);
extern s32 func_80081D28(void);
extern f32 func_80015D60(s32 value, s32 low, s32 high);
extern s32 func_800A9CAC(void);
extern void func_800A9CDC(void);
extern void func_800D8FA0(s32 divisor);
extern void func_800DC0C0(void);
/* The glrecord overlay entry, reached through its resident syscall stub (an ordinary original call; O11 owns the
 * stub's overlay dispatch). It returns 0 when the record has no frame left, else nonzero with *divisor set. */
extern s32 _glrecord_entrypoint_0(ContPad* pads, s32* divisor);

/* func_800151BC data (A7 1E2C940.c). */
extern OSMesgQueue D_80079010;     /* frame stop queue */
extern OSMesgQueue D_80079030;     /* VI retrace queue */
extern volatile s32 D_80079138;    /* VI retraces since the last wait; the VI thread counts it */
extern s32 D_80079704;             /* extra retraces the last swap waited for */
extern volatile s16 D_80078F62;    /* nonzero skips one swap */
extern s16 D_80078F60;             /* framebuffer index to show */
extern void* D_80078F80[];         /* framebuffers */
extern s32 D_80079700;             /* frames left before the screen is unblanked */
extern u16 D_80078F64;             /* retraces the last frame took */

/* Original func_800151BC (param_0 nonzero first takes the frame's stop message): wait for the frame's retrace count,
 * drain the retrace queue, swap the framebuffer, then wait until the swap is shown unless the RDP is frozen. */
DEMO_PATCH void func_800151BC(s32 param_0) {
    void* framebuffer;
    s32 first;
    s32 target;

    osSetThreadPri(NULL, 0x7F);
    func_80013500(0x23);

    func_80013488();
    if (param_0 != 0) {
        osRecvMesg(&D_80079010, NULL, OS_MESG_BLOCK);
    }

    /* Wait until the frame's retrace count has passed. @recomp The count is the recorded replay divisor when one is
     * active: this call's first query moves the pending divisor to active (the retired 0x8001520C row) and its later
     * queries reuse it (the retired 0x8001524C row). */
    first = 1;
    while (1) {
        target = tooie_demo_wait(func_80015184(), first) - D_80079704;
        if (D_80079138 >= target) {
            break;
        }
        first = 0;
        osRecvMesg(&D_80079030, NULL, OS_MESG_BLOCK);
    }

    while (D_80079030.validCount != 0) {
        osRecvMesg(&D_80079030, NULL, OS_MESG_NOBLOCK);
    }

    if (D_80078F62 == 0) {
        if (D_80079700 != 0) {
            D_80079700--;
            if (D_80079700 == 0) {
                osViBlack(0);
            }
        }
        D_80078F60 = func_80014F38();
        osViSwapBuffer(D_80078F80[D_80078F60]);
        D_80079704 = 0;
        if (!(osDpGetStatus() & DPC_STATUS_FREEZE)) {
            framebuffer = osViGetCurrentFramebuffer();
            if (osViGetNextFramebuffer() != framebuffer) {
                do {
                    osRecvMesg(&D_80079030, NULL, OS_MESG_BLOCK);
                    D_80079704++;
                    if (osDpGetStatus() & DPC_STATUS_FREEZE) {
                        break;
                    }
                    framebuffer = osViGetCurrentFramebuffer();
                } while (osViGetNextFramebuffer() != framebuffer);
            }
        }
    } else {
        D_80078F62 = 0;
    }

    D_80078F64 = D_80079138;
    D_80079138 = 0;
    func_800134C4();
    osSetThreadPri(NULL, 0x14);
    if (func_80013474() == 0 && func_80081D28() != 0) {
        do {
            osYieldThread();
        } while (func_80013474() == 0 && func_80081D28() != 0);
    }
    func_80013500(0xA);
}

/* Per-controller input state (A7 1E2D890.c PadState1608C view of D_80079AF8). */
typedef struct {
    u16 current;
    u16 previous;
    u16 pressed;
    u16 released;
    f32 stick[2];
} PadState;
_Static_assert(sizeof(PadState) == 0x10, "A7 Struct80016068 extent");

/* func_8001608C data (A7 1E2D890.c). */
extern OSThread D_80079BA8;        /* controller thread */
extern ContPad D_80079B40[4];      /* controller reads; a replay rewrites them */
extern ContPad D_80079B58;         /* pad 0 as read, copied before a replay can rewrite it */
extern u8 D_80079D6C[4];           /* 1 when the controller responded */
extern s32 D_800799C0[4][2];       /* L+R+B hold counts: [0] of the pad, [1] of the D_80079B58 copy (pad 0) */
extern s32 D_800799E0[4][14];      /* per-pad button hold counts */
extern s32 D_80079AC0[14];         /* hold counts of the D_80079B58 copy; A7 declares 13 and writes index 13 */
extern PadState D_80079AF8[4];
extern u8 D_80079D69;              /* set once the update has run */

/* Copy the companion axes at the same controller update as the retained
 * pad. They do not participate in the game's six-byte pad or its edges. */
extern int tooie_read_camera_stick(f32 axes[2]);
extern int tooie_orbit_uses_stick(void);
static f32 camera_axes[2];
static int camera_available;
static int camera_sensitivity;
int tooie_camera_sensitivity(void) { return camera_sensitivity; }

int tooie_camera_stick(f32* x, f32* y) {
    if (!camera_available) return 0;
    *x = camera_axes[0];
    *y = camera_axes[1];
    return 1;
}

/* @recomp The controller owner keeps both the pad copied before demo
 * substitution and the edges it formed. Read the completed values without
 * changing SI timing, the saved pad, or any hold counter. */
void tooie_details_pad(TooiePlayerDetails* sample) {
    sample->pad_responded = D_80079D6C[0];
    sample->pad_raw_buttons = D_80079B58.button;
    sample->pad_current = D_80079AF8[0].current;
    sample->pad_pressed = D_80079AF8[0].pressed;
    sample->pad_released = D_80079AF8[0].released;
    sample->pad_x = D_80079B58.stick_x;
    sample->pad_y = D_80079B58.stick_y;
}

/* Frames a button has been held, or 0 once it is released. */
#define HOLD(count, held) ((held) ? (count) + 1 : 0)

/* Original func_8001608C: the controller update. A replay may first rewrite the pads; then each pad's hold counts and
 * pressed/released edges are updated, plus the hold counts of the pad 0 copy. */
DEMO_PATCH void func_8001608C(void) {
    s32 saved_priority;
    s32 available;
    s32 divisor;
    s32 i;
    s32 j;

    /* @recomp Each update starts a new replay record: clear the pending and active divisor (the retired entry row). */
    tooie_demo_begin();

    saved_priority = osGetThreadPri(&D_80079BA8);
    osSetThreadPri(&D_80079BA8, 0);

    D_80079B58.stick_x = D_80079B40[0].stick_x;
    D_80079B58.stick_y = D_80079B40[0].stick_y;
    D_80079B58.button = D_80079B40[0].button;
    camera_available = 0;
    int use_camera_pad = 0;

    if (func_800A9CAC()) {
        available = _glrecord_entrypoint_0(D_80079B40, &divisor);
        if (available == 0) {
            /* @recomp The retired 0x800160F8 row, unavailable branch: as in A7 the divisor of a failed read is never
             * read (the stub leaves it unset), so none is passed and no pending divisor is left. */
            tooie_demo_record(0, 0);
            func_800A9CDC();
        } else {
            /* @recomp The retired 0x800160F8 row: keep this record's divisor for the frame's wait, directly after
             * the read. */
            tooie_demo_record(divisor, available);
            func_800D8FA0(divisor);
        }
    } else if (!(D_80079B40[0].errnum & CONT_NO_RESPONSE_ERROR)) {
        int sample = tooie_read_camera_stick(camera_axes);
        camera_available = (sample & 0x10000) != 0;
        camera_sensitivity = (sample >> 20) & 15;
        // The alternate sample excludes only unmodified right-stick C
        // bindings. Keep the SI pad intact for replay and later updates.
        if (sample && !(D_80079B58.button & Z_TRIG) && tooie_orbit_uses_stick()) {
            D_80079B58.button = (u16)sample;
            use_camera_pad = 1;
        }
    }

    func_800DC0C0();
    for (i = 0; i < 4; i++) {
        ContPad* pad = &D_80079B40[i];
        u16 buttons = i == 0 && use_camera_pad ? D_80079B58.button : pad->button;
        s32* hold = D_800799E0[i];
        s32* combo = D_800799C0[i];
        PadState* state = &D_80079AF8[i];

        D_80079D6C[i] = (pad->errnum & CONT_NO_RESPONSE_ERROR) ? 0 : 1;

        if ((buttons & L_TRIG) && (buttons & R_TRIG)) {
            combo[0] = HOLD(combo[0], buttons & B_BUTTON);
        } else {
            for (j = 0; j < 2; j++) {
                combo[j] = 0;
            }
        }

        hold[0] = HOLD(hold[0], buttons & A_BUTTON);
        hold[1] = HOLD(hold[1], buttons & B_BUTTON);
        hold[2] = HOLD(hold[2], buttons & L_CBUTTONS);
        hold[3] = HOLD(hold[3], buttons & D_CBUTTONS);
        hold[4] = HOLD(hold[4], buttons & U_CBUTTONS);
        hold[5] = HOLD(hold[5], buttons & R_CBUTTONS);
        hold[6] = HOLD(hold[6], buttons & Z_TRIG);
        hold[7] = HOLD(hold[7], buttons & L_TRIG);
        hold[8] = HOLD(hold[8], buttons & R_TRIG);
        hold[9] = HOLD(hold[9], buttons & U_JPAD);
        hold[10] = HOLD(hold[10], buttons & D_JPAD);
        hold[11] = HOLD(hold[11], buttons & L_JPAD);
        hold[12] = HOLD(hold[12], buttons & R_JPAD);
        hold[13] = HOLD(hold[13], buttons & START_BUTTON);

        if (i == 0) {
            s32 copy = D_80079B58.button;

            D_80079AC0[0] = HOLD(D_80079AC0[0], copy & A_BUTTON);
            D_80079AC0[1] = HOLD(D_80079AC0[1], copy & B_BUTTON);
            D_80079AC0[2] = HOLD(D_80079AC0[2], copy & L_CBUTTONS);
            D_80079AC0[3] = HOLD(D_80079AC0[3], copy & D_CBUTTONS);
            D_80079AC0[4] = HOLD(D_80079AC0[4], copy & U_CBUTTONS);
            D_80079AC0[5] = HOLD(D_80079AC0[5], copy & R_CBUTTONS);
            D_80079AC0[6] = HOLD(D_80079AC0[6], copy & Z_TRIG);
            D_80079AC0[7] = HOLD(D_80079AC0[7], copy & L_TRIG);
            D_80079AC0[8] = HOLD(D_80079AC0[8], copy & R_TRIG);
            D_80079AC0[9] = HOLD(D_80079AC0[9], copy & U_JPAD);
            D_80079AC0[10] = HOLD(D_80079AC0[10], copy & D_JPAD);
            D_80079AC0[11] = HOLD(D_80079AC0[11], copy & L_JPAD);
            D_80079AC0[12] = HOLD(D_80079AC0[12], copy & R_JPAD);
            D_80079AC0[13] = HOLD(D_80079AC0[13], copy & START_BUTTON);
            if ((copy & L_TRIG) && (copy & R_TRIG)) {
                combo[1] = HOLD(combo[1], copy & B_BUTTON);
            }
        }

        state->previous = state->current;
        state->current = buttons;
        state->pressed = state->current & ~state->previous;
        state->released = state->previous & ~state->current;
        state->stick[0] = func_80015D60(pad->stick_x, 7, 0x3B);
        state->stick[1] = func_80015D60(pad->stick_y, 7, 0x3D);
    }

    D_80079D69 = 1;
    osSetThreadPri(&D_80079BA8, saved_priority);
}
