/* Stable-order children for the three sort handlers DC958 / DCB58 / DCD10 (core2/1EB5E70.c).
 * Included at the end of bk_pipeline.c after bk_graph.inc.
 * Adapted from BanjoRecomp dbd52154 patches/transform_tagging.c func_803385BC 300-404.
 *
 * The complete handlers live in patches/model_sort.c. Each keeps the original scalar preparation,
 * ordered comparison and distance publication. Each calls tooie_bk_sort_onesided before its one-sided
 * decision and reaches this helper once, at its common lexical join. It passes reversed = 1 when a
 * two-sided node's original order was B then A (negative distance or NaN).
 *
 * Interpolation identity follows BK: a both-sided node's child A (s16 offset +0x22) and child B
 * (s32 offset +0x24) are always built A then B, with one transform-ID advance before each, even when
 * a child is absent. For B then A, three branch-list commands make the RSP still run B, then A.
 * The node's live one-sided flag is reread at entry. The caller owns the one-sided advance and the
 * selected-child work, so this helper returns without building while the current live flag is set. */
void func_800DE2A4(SiloBuffers*, u8*);

/* F3DEX2 gSPBranchList: G_DL with G_DL_NOPUSH, as BK emits. */
SI void bk_branch_list(GfxCommand* command, u32 target) {
    ((volatile u32*)command)[0] = 0xDE010000u;
    ((volatile u32*)command)[1] = target;
}

BK_HELPER void tooie_bk_sort_children(u32 buffers_address, u32 node, u32 reversed) {
    SiloBuffers* buffers = (SiloBuffers*)buffers_address;
    s32 child_a_offset;
    s32 child_b_offset;
    GfxCommand* jump_to_b;        /* first reserved command: run B first */
    GfxCommand* a_commands;
    GfxCommand* jump_past_all;    /* after A's commands: continue after everything */
    GfxCommand* b_commands;
    GfxCommand* jump_to_a;        /* after B's commands: run A next */
    GfxCommand* after_all;

    /* One-sided: already advanced and drawn on the original path. */
    if (tooie_bk_sort_one_sided(*(volatile u8*)(node + 0x21u))) {
        return;
    }
    child_a_offset = *(volatile s16*)(node + 0x22u);
    child_b_offset = *(volatile s32*)(node + 0x24u);

    if (!reversed) {
        /* A then B: build order and run order are the same. */
        BK.cur_model_transform_id_offset += 1u;
        if (child_a_offset) {
            func_800DE2A4(buffers, (u8*)(node + (u32)child_a_offset));
        }
        BK.cur_model_transform_id_offset += 1u;
        if (child_b_offset) {
            func_800DE2A4(buffers, (u8*)(node + (u32)child_b_offset));
        }
        return;
    }

    /* B then A, phase 1: reserve the jump to B, then build A. */
    jump_to_b = (GfxCommand*)buffers->gfx;
    buffers->gfx = (Gfx*)(jump_to_b + 1);
    a_commands = (GfxCommand*)buffers->gfx;
    BK.cur_model_transform_id_offset += 1u;
    if (child_a_offset) {
        func_800DE2A4(buffers, (u8*)(node + (u32)child_a_offset));
    }

    /* Phase 2: reserve the jump past everything (taken after A runs), then build B. */
    jump_past_all = (GfxCommand*)buffers->gfx;
    buffers->gfx = (Gfx*)(jump_past_all + 1);
    b_commands = (GfxCommand*)buffers->gfx;
    BK.cur_model_transform_id_offset += 1u;
    if (child_b_offset) {
        func_800DE2A4(buffers, (u8*)(node + (u32)child_b_offset));
    }

    /* Phase 3: reserve the jump back to A (taken after B runs). */
    jump_to_a = (GfxCommand*)buffers->gfx;
    buffers->gfx = (Gfx*)(jump_to_a + 1);
    after_all = (GfxCommand*)buffers->gfx;

    /* Phase 4: fill the three jumps. RSP order: jump_to_b, B, jump_to_a, A, jump_past_all. */
    bk_branch_list(jump_to_b, (u32)b_commands);
    bk_branch_list(jump_past_all, (u32)after_all);
    bk_branch_list(jump_to_a, (u32)a_commands);
}
