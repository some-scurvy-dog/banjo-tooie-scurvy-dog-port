/* Exact Max hook amendment: integer-only guest-owned leaves, compile-first. */
#if TOOIE_ACTOR_PALETTE
#define F3DEX_GBI_2
#endif
#include "camera_projection_internal_04.h"
#define TOOIE_BRIDGE_GUEST 1
#include "../silo/render_bridge.h"
#include "camera_actor_admission.h"
#if TOOIE_ACTOR_PALETTE
#include "rt64_extended_gbi.h"
#endif
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if TOOIE_BK_PIPELINE
u32 tooie_bk_list_begin(Gfx**, u32, u32);
void tooie_bk_list_end(Gfx**, u32);
#endif
extern volatile s16 D_8007BEDA;
extern volatile u32 D_8007BCD0[2],D_80127658,D_8012D500,D_8012D558;
__attribute__((section(".tooie_camera_helpers"),noinline)) void tooie_camera_construction_begin(u32 owner_frame,u32 saved_root){
    struct TooieCameraControl* control = &CAM_STATE.control;
    u32 epoch;
    u32 pool_index;
    u32 main_base;

    /* Advance the frame-construction epoch before the owner checks, so a refused call also
       advances it (same PC/order as the former native write). FFFFFFFF stays saturated. */
    epoch = tooie_render_bridge_state.epoch;
    if (epoch != 0xFFFFFFFFu)
        tooie_render_bridge_state.epoch = epoch + 1u;

    if (!owner_frame) {
        return;
    }
    if (CAM_STATE.owner_frame) {
        control->latch = 1;
        return;
    }
    CAM_STATE.owner_frame = owner_frame;
    /* Reread the live epoch for this construction. */
    epoch = tooie_render_bridge_state.epoch;

    control->epoch = epoch;
    control->active = 0;
    control->main_base = 0;
    control->main_begin = 0;
    control->main_end = 0;
    control->main_extra = 0;
    control->main_reserve = 0;
    control->latch = 0;
    control->role = 0;
    CAM_STATE.saved.valid = 0;
    CAM_STATE.fill[0].valid = 0;
    CAM_STATE.fill[1].valid = 0;
    CAM_STATE.token.paid = 0;
    CAM_STATE.token.slot_base = 0;
    CAM_STATE.token.expected_main = 0;
    CAM_STATE.token.epoch = 0;

    /* backup_depth is tested here, never reset. */
    if (control->backup_depth) {
        control->latch = 1;
        CAM_STATE.backup.valid = 0;
        return;
    }
    CAM_STATE.backup.valid = 0;
    if (!epoch || epoch == 0xFFFFFFFFu) {
        control->latch = 1;
        return;
    }

    pool_index = (u32)(s32)D_8007BEDA;
    if (pool_index >= 2u)
        return;
    main_base = (u32)&tooie_camera_main[pool_index][0];
    if (D_8007BCD0[pool_index] != main_base || saved_root != main_base || D_80127658 != saved_root)
        return;

    /* Publish the MAIN span; active is set last. */
    control->main_base = main_base;
    control->main_begin = main_base;
    control->main_end = main_base + TOOIE_CAMERA_M_BYTES;
    control->active = 1;
}
__attribute__((section(".tooie_camera_helpers"),noinline)) void tooie_camera_construction_end(u32 owner_frame){
    struct TooieCameraControl* control = &CAM_STATE.control;

    if (!owner_frame || !CAM_STATE.owner_frame || CAM_STATE.owner_frame != owner_frame) {
        if (CAM_STATE.owner_frame)
            control->latch = 1;
        return;
    }

    control->active = 0;
    control->role = 0;
    CAM_STATE.owner_frame = 0;
    /* A paid token stays set past this end; only an unpaid token is cleared. */
    if (!CAM_STATE.token.paid) {
        CAM_STATE.token.slot_base = 0;
        CAM_STATE.token.expected_main = 0;
        CAM_STATE.token.epoch = 0;
    }
}
#if !TOOIE_BK_PIPELINE
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif

#if TOOIE_ACTOR_PALETTE
#if !TOOIE_BK_PIPELINE
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif

/* Original type3 owns one DE. Its optional public bracket is lexical. */
struct TooieRenderBuffers {
    Gfx* volatile gfx;
    Mtx* volatile mtx;
};
extern u8* volatile D_8012C960;
extern u32 D_8012CA18;
_Static_assert(sizeof(struct TooieRenderBuffers) == 8 && sizeof(Gfx) == 8 &&
    __builtin_offsetof(struct TooieRenderBuffers, mtx) == 4, "original type3 buffer ABI");

__attribute__((section(".recomp_patch"), noinline))
void func_800DD024(struct TooieRenderBuffers* buffers, u8* node) {
#if TOOIE_BK_PIPELINE
    /* @recomp BK func_80338904: identity MUL/PUSH and group before the original list call;
       original-matrix pop and group pop after it. Supersedes the feather bracket here.
       @tooie Inside a header-bit40 root the helper keeps the original cross-list stack:
       identity MUL/NOPUSH and group pop only (bk_graph.inc bk_list_keeps_stack). */
    u32 bk_list_flags = tooie_bk_list_begin((Gfx**)&buffers->gfx, (u32)node, 1u);
#else
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif

    Gfx* cursor = buffers->gfx;
    s32 index = *(volatile s16*)(node + 8u);
    u32 list_base = (u32)D_8012C960;
    buffers->gfx = cursor + 1;
    ((volatile u32*)cursor)[0] = 0xDE000000u;
    u32 list = list_base + (u32)(index * 8) + 8u;
    ((volatile u32*)cursor)[1] = osVirtualToPhysical((void*)list);

#if TOOIE_BK_PIPELINE
    tooie_bk_list_end((Gfx**)&buffers->gfx, bk_list_flags);
#else
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif
}
#endif
