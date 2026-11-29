/* Selected BK owners of the original Tooie geometry-graph traversal (pinned A7
 * src/core2/1EB5E70.c). The owners are the sibling-list dispatcher func_800DE2A4, the billboard
 * handlers func_800DC634, func_800DC740 and func_800DC84C, and the type-12 selector func_800DD56C.
 * Each body keeps the original reads, calls, matrix-stack order and command words. The existing BK
 * guest helpers (bk_graph.inc, bk_pipeline.c) keep their ordinal, group and selector algorithms. This
 * file only calls them at the events where the former native before-PC hooks ran. Every lifetime key
 * is the address of a real local of the invocation, never a stack-pointer value or a frame offset. */
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if TOOIE_BK_PIPELINE
#ifndef F3DEX_GBI_2
#define F3DEX_GBI_2
#endif
#include "model_geometry.h"

#define TOOIE_GEOMETRY_FORCE __attribute__((section(".recomp_force_patch"), noinline))

/* ---- Original callees and data: external original definitions, nothing is allocated here ---- */
void func_800193C4(f32 *destination, f32 *source);   /* func_800DC634's pivot transform; meaning not claimed */
void func_800DC580(f32 *destination, f32 *source);   /* source times the context scale */
void func_800DC5BC(f32 *destination, f32 *source);   /* source times the context scale, plus the context position */
void mlMtx_push_translation(f32 x, f32 y, f32 z);
void mlMtxRotYaw(f32 yaw);
void mlMtxRotPitch(f32 pitch);
void mlMtxScale(f32 scale);
void mlMtxTranslate(f32 x, f32 y, f32 z);
void mlMtxApply(Mtx *destination);
void mlMtxPop(void);
extern f32 D_8012CEA8;      /* camera pitch read by the billboards */
extern f32 D_8012CEAC;      /* camera yaw read by the billboards (D_8012CEA8 + 4) */
extern s32 D_8012C850[];    /* selector control words (the A7 source defines 60) */

/* ---- Existing guest BK helpers, called directly: no native import and no mod export ---- */
void tooie_bk_billboard_entry(void);
void tooie_bk_handler_begin(u32 buffers, u32 node, u32 key);
void tooie_bk_handler_end(u32 buffers, u32 key);
void tooie_bk_selector_begin(u32 node, u32 key);
void tooie_bk_selector_child(u32 node, u32 child, u32 key);
void tooie_bk_selector_end(u32 node, u32 key);

_Static_assert(G_MTX == 0xDA && G_POPMTX == 0xD8 && G_MTX_MODELVIEW == 0 && G_MTX_LOAD == 2 &&
    G_MTX_PUSH == 1, "F3DEX2 matrix and pop encodings");

/* gSPMatrix(MODELVIEW | LOAD | PUSH) of the current output Mtx emits words DA380002 and the Mtx's
 * own virtual address. The macro stores its argument untranslated, as the original does. As in the
 * original, the display cursor is published before the words, and the Mtx cursor advances after. */
SI void tooie_geometry_load_push(SiloBuffers *buffers)
{
    Gfx *command = buffers->gfx;
    Mtx *matrix;

    buffers->gfx = command + 1;
    matrix = buffers->mtx;
    gSPMatrix(command, matrix, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH);
    buffers->mtx = matrix + 1;
}

/* gSPPopMatrix(MODELVIEW) emits words D8380002 and 0x40. The cursor is published before the words. */
SI void tooie_geometry_pop_modelview(SiloBuffers *buffers)
{
    Gfx *command = buffers->gfx;

    buffers->gfx = command + 1;
    gSPPopMatrix(command, G_MTX_MODELVIEW);
}

/* ---- Sibling-list dispatcher ----
 * The first node runs unconditionally. Each nonzero relative sibling offset then leads to the next
 * node. The table pointer, the node type and the offset are read again for every node, after the
 * previous handler returns, because an executed handler may switch the table (func_800DF4B0) or
 * rewrite the graph. The table stays the original external data: no copy, bound or filter is added. */
TOOIE_GEOMETRY_FORCE void func_800DE2A4(SiloBuffers *buffers, void *list)
{
    struct TooieGeometryNode *node = list;

    for (;;) {
        TooieGeometryHandler *handlers = (TooieGeometryHandler *)D_8012CF8C;

        handlers[node->type](buffers, node);
        if (node->sibling_offset == 0) {
            return;
        }
        node = tooie_geometry_relative(node, node->sibling_offset);
    }
}

/* ---- Billboards ----
 * Every invocation advances the traversal ordinal at entry (BK func_803384A8), even with no child.
 * A nonzero child offset builds the billboard matrix. The steps are: transform the pivot, push its
 * translation, then apply the camera yaw, the camera pitch (unless suppressed), the context scale and
 * the negative pivot. The result goes into the next output Mtx, which is then LOAD/PUSHed. The handler
 * group opens after that LOAD/PUSH and Mtx advance, where the former native seam ran. BK opens its
 * group before gSPMatrix; that placement is reference only. After the child list, the CPU stack pops,
 * then the RSP stack. The end helper runs at the join of both paths. It closes only a span opened
 * under this invocation's key, so a zero-child billboard never closes an enclosing handler. The three
 * variants differ only in the pivot transform. */
TOOIE_GEOMETRY_FORCE void func_800DC634(SiloBuffers *buffers, void *node_address)
{
    struct TooieGeometryBillboard *node = node_address;
    f32 transformed_pivot[3];
    u32 handler_key;   /* only its address is used: this invocation's handler-span key */

    tooie_bk_billboard_entry();
    if (node->child_offset != 0) {
        func_800193C4(transformed_pivot, node->pivot);
        mlMtx_push_translation(transformed_pivot[0], transformed_pivot[1], transformed_pivot[2]);
        mlMtxRotYaw(D_8012CEAC);
        if (node->pitch_suppressed == 0) {
            mlMtxRotPitch(D_8012CEA8);
        }
        mlMtxScale(tooie_model_context()->scale);
        mlMtxTranslate(-node->pivot[0], -node->pivot[1], -node->pivot[2]);
        mlMtxApply(buffers->mtx);
        tooie_geometry_load_push(buffers);
        tooie_bk_handler_begin((u32)buffers, (u32)node, (u32)&handler_key);
        func_800DE2A4(buffers, tooie_geometry_relative(node, node->child_offset));
        mlMtxPop();
        tooie_geometry_pop_modelview(buffers);
    }
    tooie_bk_handler_end((u32)buffers, (u32)&handler_key);
}

/* Billboard whose pivot is scaled by the context scale (func_800DC580). */
TOOIE_GEOMETRY_FORCE void func_800DC740(SiloBuffers *buffers, void *node_address)
{
    struct TooieGeometryBillboard *node = node_address;
    f32 scaled_pivot[3];
    u32 handler_key;   /* only its address is used: this invocation's handler-span key */

    tooie_bk_billboard_entry();
    if (node->child_offset != 0) {
        func_800DC580(scaled_pivot, node->pivot);
        mlMtx_push_translation(scaled_pivot[0], scaled_pivot[1], scaled_pivot[2]);
        mlMtxRotYaw(D_8012CEAC);
        if (node->pitch_suppressed == 0) {
            mlMtxRotPitch(D_8012CEA8);
        }
        mlMtxScale(tooie_model_context()->scale);
        mlMtxTranslate(-node->pivot[0], -node->pivot[1], -node->pivot[2]);
        mlMtxApply(buffers->mtx);
        tooie_geometry_load_push(buffers);
        tooie_bk_handler_begin((u32)buffers, (u32)node, (u32)&handler_key);
        func_800DE2A4(buffers, tooie_geometry_relative(node, node->child_offset));
        mlMtxPop();
        tooie_geometry_pop_modelview(buffers);
    }
    tooie_bk_handler_end((u32)buffers, (u32)&handler_key);
}

/* Billboard whose pivot is scaled and placed at the context position (func_800DC5BC). */
TOOIE_GEOMETRY_FORCE void func_800DC84C(SiloBuffers *buffers, void *node_address)
{
    struct TooieGeometryBillboard *node = node_address;
    f32 placed_pivot[3];
    u32 handler_key;   /* only its address is used: this invocation's handler-span key */

    tooie_bk_billboard_entry();
    if (node->child_offset != 0) {
        func_800DC5BC(placed_pivot, node->pivot);
        mlMtx_push_translation(placed_pivot[0], placed_pivot[1], placed_pivot[2]);
        mlMtxRotYaw(D_8012CEAC);
        if (node->pitch_suppressed == 0) {
            mlMtxRotPitch(D_8012CEA8);
        }
        mlMtxScale(tooie_model_context()->scale);
        mlMtxTranslate(-node->pivot[0], -node->pivot[1], -node->pivot[2]);
        mlMtxApply(buffers->mtx);
        tooie_geometry_load_push(buffers);
        tooie_bk_handler_begin((u32)buffers, (u32)node, (u32)&handler_key);
        func_800DE2A4(buffers, tooie_geometry_relative(node, node->child_offset));
        mlMtxPop();
        tooie_geometry_pop_modelview(buffers);
    }
    tooie_bk_handler_end((u32)buffers, (u32)&handler_key);
}

/* ---- Type-12 selector ----
 * The control word D_8012C850[control_index] chooses the children. Index 0, value 0, a positive value
 * above the count, or no children draw nothing. A positive value v draws child v-1. A negative value is
 * a bit mask over the children in physical order. Each executed child is reported to the selector
 * helper immediately before its traversal, using the same pointer that is traversed. The count and
 * each child offset are read live, because a child may rewrite the node. The begin, child and end
 * helpers keep the ordinal reservation, root fallback and branch history. The end helper runs once,
 * at the join of every path. No bound or validation is added to the original control read. */
TOOIE_GEOMETRY_FORCE void func_800DD56C(SiloBuffers *buffers, void *node_address)
{
    struct TooieGeometrySelector *node = node_address;
    u32 selector_key;   /* only its address is used: this activation's selector key */
    s32 control;
    void *child;

    tooie_bk_selector_begin((u32)node, (u32)&selector_key);
    /* The original loads the control word before testing its index, so index 0 reads D_8012C850[0]. */
    control = ((const volatile s32 *)D_8012C850)[node->control_index];
    if (node->control_index != 0 && control != 0) {
        if (control > 0) {
            if (control <= node->child_count) {
                child = tooie_geometry_relative(node, node->child_offsets[control - 1]);
                tooie_bk_selector_child((u32)node, (u32)child, (u32)&selector_key);
                func_800DE2A4(buffers, child);
            }
        } else {
            /* Negation wraps like the original word negation, so INT_MIN stays INT_MIN. The shift is
             * arithmetic, so that value keeps bit 31 set and selects every child from the 32nd on. */
            s32 mask = (s32)(0u - (u32)control);
            s32 *child_offset = node->child_offsets;
            s32 position;

            for (position = 0; position < node->child_count; position++) {
                if ((mask & 1) != 0) {
                    child = tooie_geometry_relative(node, *child_offset);
                    tooie_bk_selector_child((u32)node, (u32)child, (u32)&selector_key);
                    func_800DE2A4(buffers, child);
                }
                mask >>= 1;
                child_offset++;
            }
        }
    }
    tooie_bk_selector_end((u32)node, (u32)&selector_key);
}

#endif
