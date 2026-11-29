/* Complete core sprite operations reached by the option-box sprite: func_800E30E0 (frame centering) and
 * func_800E2E48 (orthographic sprite draw). E2E48 carries the option-box sprite component group.
 *
 * Original operations come from Allomgie/banjo-tooie 7f7beddac98802b2a9002eeb2fdaf06b0f219890
 * src/core2/1EBB4F0.c: func_800E2E48 (483-509) and func_800E30E0 (511-529). The core draw state D_8012D470
 * and every helper stay externally owned.
 * The group expression is adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/projection_transform_tagging.c func_803164B0: the portrait group is pushed after its matrix load
 * and popped after its draw. Keep this attribution and the upstream licence notice with this file.
 *
 * @tooie 808014A8 (menu_patches.c) holds the menu sprite token around its fxdialog entry4 call and publishes
 * its gfx buffers. Only an E2E48 that draws into those buffers opens the group. Every other E2E48, such as
 * the HUD and other sprites, runs the original operation unchanged. */
#define TOOIE_BRIDGE_GUEST 1
#include "bk_pipeline.h"
#include "core2/1EAF950.h"
#include "menu_state.h"
#include "menu_patches.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

/* Gfx and Mtx cursors (A7 DrawE). E2E48 consumes words 0 and 4. */
typedef struct TooieSpriteBuffers {
    Gfx *gfx;
    Mtx *mtx;
} TooieSpriteBuffers;

/* Sprite resource header (A7 ImageE2E48). E2E48 reads the s16 fields at 4, 6, 8 and A.
 * ImageStruct names +8 and +A as unk8 and unkA. */
typedef struct TooieSpriteImage {
    u8 unk0[4];
    s16 unk4;
    s16 unk6;
    s16 unk8;
    s16 unkA;
} TooieSpriteImage;

/* Sprite frame (A7 FrameE, func_800AF5FC). A nonzero offset disables E30E0's centering. */
typedef struct TooieSpriteFrame {
    s16 offset_x;
    s16 offset_y;
    s16 unk4;
    s16 unk6;
} TooieSpriteFrame;

/* View of the external core draw-state union D_8012D470. func_800E23A4 resets it; func_800E2568 writes the
 * sizes and func_800E2554 writes the scales. */
typedef struct TooieSpriteState {
    s16 size_x;         /* 0x00: nonzero replaces 4 * image unk8 */
    s16 size_y;         /* 0x02: nonzero replaces 4 * image unkA */
    u8 unk04[0x24];     /* 0x04 */
    f32 roll;           /* 0x28 */
    f32 scale_x;        /* 0x2C: read through func_800E2DF0 */
    f32 scale_y;        /* 0x30 */
    f32 z;              /* 0x34 */
} TooieSpriteState;

_Static_assert(sizeof(void *) == 4u && sizeof(Gfx) == 8u && sizeof(Mtx) == 64u, "guest command ABI");
_Static_assert(__builtin_offsetof(TooieSpriteBuffers, mtx) == 4u, "buffers: Gfx at 0, Mtx at 4");
_Static_assert(__builtin_offsetof(TooieSpriteImage, unk4) == 4u && __builtin_offsetof(TooieSpriteImage, unk6) == 6u &&
    __builtin_offsetof(TooieSpriteImage, unk8) == 8u && __builtin_offsetof(TooieSpriteImage, unkA) == 0xAu &&
    __builtin_offsetof(ImageStruct, unk8) == 8u && __builtin_offsetof(ImageStruct, unkA) == 0xAu,
    "sprite image view");
_Static_assert(sizeof(TooieSpriteFrame) == 8u, "sprite frame view");
_Static_assert(__builtin_offsetof(TooieSpriteState, roll) == 0x28u &&
    __builtin_offsetof(TooieSpriteState, scale_x) == 0x2Cu &&
    __builtin_offsetof(TooieSpriteState, scale_y) == 0x30u &&
    __builtin_offsetof(TooieSpriteState, z) == 0x34u, "core draw state view");

extern TooieSpriteState D_8012D470;

TooieSpriteFrame *func_800AF5FC(void *image, s32 frame);
f32 func_800E2DF0(void);
void func_800E42F0(TooieSpriteBuffers *buffers, s32 arg1);
/* E1DF4 and E22F0 are K&R definitions with Gfx ** / s32 and u8 ** / u8 parameters. Their original E2E48
 * calls pass the buffers and image pointer words, and E22F0 narrows its second word itself. */
void func_800E1DF4(TooieSpriteBuffers *buffers, TooieSpriteImage *image);
void func_800E22F0(TooieSpriteBuffers *buffers, TooieSpriteImage *image);
void func_800EFA4C(f32 *out, f32 x, f32 y, f32 z);
void func_80019CD4(void);
void func_800191F8(f32 x, f32 y, f32 z);
void mlMtxRotRoll(f32 angle);
void mlMtxScale_xyz(f32 x, f32 y, f32 z);
void mlMtxApply(Mtx *mtx);
void func_800E2180(TooieSpriteBuffers *buffers, void *image, s32 frame);
void func_800E4640(TooieSpriteBuffers *buffers);

/* The original writes these words directly: G_MTX 0xDA380002 (MODELVIEW|LOAD|PUSH) with the matrix address,
 * then G_POPMTX 0xD8380002 with 64. Writing them here keeps the words independent of the patch GBI
 * selection. */
static void sprite_command(TooieSpriteBuffers *buffers, u32 word0, u32 word1)
{
    u32 *command = (u32 *)buffers->gfx;

    buffers->gfx++;
    command[0] = word0;
    command[1] = word1;
}

/* Orthographic sprite draw. The option-box group opens after this invocation's own MODELVIEW load. It closes
 * after the original pop and the E22F0 cleanup, before the E4640 projection restore.
 * The group uses the node-zero effect of bk_graph.inc 99-124: its ID is exactly the sprite component ID, and
 * the traversal offset is restored. A refused group leaves every original command and cursor write unchanged
 * and performs no pop. Only an actual group delta marks the menu emitted. */
RECOMP_FORCE_PATCH void func_800E2E48(TooieSpriteBuffers *buffers, TooieSpriteImage *image, s32 frame,
                                      const s32 *position)
{
    TooieSpriteState *state = &D_8012D470;
    f32 translation[3];
    f32 scaled_width;
    f32 scaled_height;
    f32 scale_x;
    s32 width;
    s32 height;
    u32 owned = 0u;
    u32 opened = 0u;
    u32 groups = 0u;
    u32 offset;

    func_800E42F0(buffers, 0);
    func_800E1DF4(buffers, image);
    width = state->size_x ? state->size_x : image->unk8 * 4;
    height = state->size_y ? state->size_y : image->unkA * 4;
    scale_x = func_800E2DF0();
    scaled_width = scale_x * width / image->unk8;
    scaled_height = state->scale_y * height / image->unkA;
    func_800EFA4C(translation, position[0] - 0x260, 0x1C8 - position[1], state->z);
    func_80019CD4();
    func_800191F8(translation[0], translation[1], translation[2]);
    if (state->roll != 0.0f) {
        mlMtxRotRoll(state->roll);
    }
    if (width != image->unk4 || height != image->unk6 || scale_x != 1.0f || state->scale_y != 1.0f) {
        mlMtxScale_xyz(scaled_width * image->unk8 / image->unk4, scaled_height * image->unkA / image->unk6, 1.0f);
    }
    mlMtxApply(buffers->mtx);
    sprite_command(buffers, 0xDA380002u, (u32)buffers->mtx);
    buffers->mtx++;

    if (tooie_menu_sprite_buffers() != 0u && tooie_menu_sprite_buffers() == (u32)buffers) {
        owned = 1u;
        groups = tooie_bk_state.diagnostics.groups;
        offset = tooie_bk_state.cur_model_transform_id_offset;
        tooie_bk_state.cur_model_transform_id_offset = 0u;
        opened = tooie_bk_set_model_matrix_group(&buffers->gfx, 0u, tooie_bk_state.skip_all_interpolation);
        tooie_bk_state.cur_model_transform_id_offset = offset;
    }

    func_800E2180(buffers, image, frame);
    sprite_command(buffers, 0xD8380002u, 0x40u);
    func_800E22F0(buffers, image);

    if (opened != 0u) {
        tooie_bk_pop_model_matrix_group(&buffers->gfx);
    }
    /* Only an option occurrence's sprite marks the option emitted; a dialog portrait owns no menu slot. */
    if (owned != 0u && tooie_menu_sprite_option() && tooie_bk_state.diagnostics.groups != groups) {
        tooie_menu_emitted();
    }

    func_800E4640(buffers);
}

/* Frame draw: a frame without its own offset is centered on the requested position using the effective size
 * and scale. The function then calls the inner E2E48 directly. Its public pointer parameters are those of
 * A7 1EBB4F0.h. */
RECOMP_FORCE_PATCH void func_800E30E0(s32 gfx, void *image, s32 frame, void *position)
{
    TooieSpriteState *state = &D_8012D470;
    const s32 *requested = (const s32 *)position;
    TooieSpriteFrame *sprite_frame;
    s32 corner[2];
    f32 scale_x;
    s32 width;
    s32 height;

    sprite_frame = func_800AF5FC(image, frame);
    if (!sprite_frame->offset_x && !sprite_frame->offset_y) {
        scale_x = func_800E2DF0();
        width = state->size_x ? state->size_x : ((ImageStruct *)image)->unk8 * 4;
        height = state->size_y ? state->size_y : ((ImageStruct *)image)->unkA * 4;
        corner[0] = requested[0] - scale_x * width / 2;
        corner[1] = requested[1] - state->scale_y * height / 2;
    } else {
        corner[0] = requested[0];
        corner[1] = requested[1];
    }
    func_800E2E48((TooieSpriteBuffers *)gfx, (TooieSpriteImage *)image, frame, corner);
}
