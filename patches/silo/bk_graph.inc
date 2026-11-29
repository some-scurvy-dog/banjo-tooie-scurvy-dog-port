/* Generic graph helpers, included near the end of bk_pipeline.c (definition order is the
 * BK_HELPERS order). BK counterparts: transform_tagging.c func_80338904 (display-list node),
 * func_803384A8 (billboard), modelRender_draw root close, and the B3 producer argument capture. */

/* Display-list node, BK func_80338904. mode bit0: BK identity MUL/PUSH + later pop (type3).
 * mode clear: identity MUL/NOPUSH, so the type-24 leaf keeps its original list + LOAD/PUSH
 * reload pair adjacent with its CPU/RSP stack depth unchanged (facts47); top x I renders
 * exactly as before and gives RT64 the matrix change that binds the new group.
 * mode bit1: the list's vertices are rewritten by the CPU during traversal (F070/leaf
 * callback), after the root's float rerun, so any enclosing float segments are suspended.
 * @tooie bit0 is dropped inside a header-bit40 root (bk_list_keeps_stack).
 * Returns the flags list_end needs. */
/* @tooie The innermost recorded root is a header-bit40 draw. Its original root issues no modelview
 * matrix (bk_pipeline.c root envelope), and its type3 lists own the modelview stack across siblings:
 * a list may LOAD/PUSH a matrix that later sibling lists draw under and a later list pops (save-select
 * actors 80C/80D/80E: list0 push, selector-branch vertices, list69 pop). BK's lists are stack-neutral
 * (its bones push at graph level, func_803387F8), so its per-list PUSH/pop would here drop that matrix
 * at list0's end. These lists take identity MUL/NOPUSH and a group-only close instead, which leaves
 * every stack value and depth as the original. A nested non-bit40 root is its own innermost frame and
 * keeps BK's bracket; an overflow root records no frame and keeps it too. */
SI u32 bk_list_keeps_stack(void) {
    return BK.root_depth && BK.root_depth <= TOOIE_BK_ROOT_DEPTH &&
        BK.roots[BK.root_depth - 1u].pushed_group == TOOIE_BK_ROOT_BIT40;
}
/* tooie_bk_list_begin mode (inputs). */
#define TOOIE_BK_LIST_PUSH            1u   /* BK identity MUL/PUSH with a later pop */
#define TOOIE_BK_LIST_CPU_WRITTEN     2u   /* vertices rewritten after the root's float rerun */
/* tooie_bk_list_begin result, consumed only by tooie_bk_list_end (values unchanged). */
#define TOOIE_BK_LIST_POPS_MATRIX     1u
#define TOOIE_BK_LIST_POPS_GROUP      2u
#define TOOIE_BK_LIST_RESUMES_FLOATS  4u
/* Original GBI words. */
#define BK_GBI_MTX_MUL_PUSH     0xDA380000u   /* gSPMatrix MODELVIEW|MUL|PUSH */
#define BK_GBI_MTX_MUL_NOPUSH   0xDA380001u   /* gSPMatrix MODELVIEW|MUL|NOPUSH */
#define BK_GBI_POPMTX_MODELVIEW 0xD8380002u   /* gSPPopMatrixN(G_MTX_MODELVIEW, n) word 0 */
#define BK_GBI_POPMTX_ONE       0x40u         /* word 1: n = 1 Mtx */

/* A CPU-written list inside a root whose floats are in effect: those floats predate the writes. */
SI u32 bk_list_suspends_floats(u32 mode) {
    return (mode & TOOIE_BK_LIST_CPU_WRITTEN) && BK.root_depth && BK.root_depth <= TOOIE_BK_ROOT_DEPTH &&
        bk_segments_effective((s32)BK.root_depth - 1) != 0;
}

/* @recomp BK: create a new matrix by multiplying in the identity matrix (binds the new group). */
SI Gfx* bk_list_identity_matrix(Gfx* gfx, u32 push) {
    GfxCommand* cursor = (GfxCommand*)gfx;
    ((volatile u32*)cursor)[0] = push ? BK_GBI_MTX_MUL_PUSH : BK_GBI_MTX_MUL_NOPUSH;
    ((volatile u32*)cursor)[1] = (u32)&BKF.identity[0];
    return (Gfx*)(cursor + 1);
}

/* Display-list node, BK func_80338904. Three independent responsibilities, closed in reverse by
 * tooie_bk_list_end:
 *   stack   - inside a header-bit40 root the lists own the modelview stack: no PUSH (bk_list_keeps_stack);
 *   floats  - a CPU-written list suspends the enclosing float segments;
 *   identity- matrix group + identity MUL (PUSH with a later pop, or NOPUSH so a type-24 leaf keeps its
 *             LOAD/PUSH reload pair adjacent and its stack depth unchanged; facts47).
 * Returns the TOOIE_BK_LIST_POPS/RESUMES flags list_end needs. */
BK_HELPER u32 tooie_bk_list_begin(Gfx** gfx, u32 node, u32 mode) {
    u32 flags = 0;
    if (bk_list_keeps_stack()) mode &= ~TOOIE_BK_LIST_PUSH;
    if (bk_list_suspends_floats(mode)) {
        *gfx = (Gfx*)bk_segments_off((GfxCommand*)*gfx);
        bk_count(&BKF.suspended);
        flags |= TOOIE_BK_LIST_RESUMES_FLOATS;
    }
    if (bk_set_model_group(gfx, node, 0, flags & TOOIE_BK_LIST_RESUMES_FLOATS)) {
        flags |= TOOIE_BK_LIST_POPS_GROUP;
        *gfx = bk_list_identity_matrix(*gfx, mode & TOOIE_BK_LIST_PUSH);
        if (mode & TOOIE_BK_LIST_PUSH) flags |= TOOIE_BK_LIST_POPS_MATRIX;
    }
    return flags;
}

/* After the list (type3) or after the original reload (type-24 leaf): close what begin opened,
 * innermost first - identity matrix, matrix group, then the enclosing float segments. */
BK_HELPER void tooie_bk_list_end(Gfx** gfx, u32 flags) {
    GfxCommand* cursor = (GfxCommand*)*gfx;
    volatile struct TooieBkSegment* outer;
    if (flags & TOOIE_BK_LIST_POPS_MATRIX) {
        ((volatile u32*)cursor)[0] = BK_GBI_POPMTX_MODELVIEW;
        ((volatile u32*)cursor)[1] = BK_GBI_POPMTX_ONE;
        cursor += 1;
    }
    if (flags & TOOIE_BK_LIST_POPS_GROUP) {
        gEXPopMatrixGroup(cursor, G_MTX_MODELVIEW);
        cursor += 1;
    }
    if (flags & TOOIE_BK_LIST_RESUMES_FLOATS) {
        /* Resume the enclosing root's floats as they stand now. */
        outer = bk_segments_effective((s32)BK.root_depth - 1);
        if (outer) {
            cursor = bk_segments_on(cursor, outer);
        }
    }
    *gfx = (Gfx*)cursor;
}


/* Billboards DC634/DC740/DC84C (patches/model_geometry.c), after the original LOAD/PUSH and output
 * Mtx advance, where the former native seams DC6F8/DC804/DC910 ran. BK func_803384A8 skips rotation
 * interpolation when the camera skips: skip_all_interpolation carries this root's view cut. The offset
 * advance is made at handler entry (tooie_bk_billboard_entry), as BK does at function entry.
 * handler_key is the invocation's lexical activation key (for the billboards, the address of their
 * handler_key local); the entry keeps it in the word named sp, which the former native seam filled
 * with the handler's own SP. */
BK_HELPER void tooie_bk_handler_begin(u32 buffers, u32 node, u32 handler_key) {
    Gfx** gfx = (Gfx**)&((SiloBuffers*)buffers)->gfx;
    u32 depth = BK.handler_depth;
    u32 saved_offset;
    u32 opened;

    if (depth >= TOOIE_BK_HANDLER_DEPTH) {
        bk_count(&BK.diagnostics.root_overflow);
        return;
    }
    if (!node) {
        /* @tooie L14-VR01b: no graph node = an owner component draw (the option-box sprite; BK func_803164B0's
         * fixed portrait ID). Its group is exactly the owner's component ID: ordinal 0 for this group only, and
         * the traversal offset is left as it was. Billboards always pass their graph node. */
        saved_offset = BK.cur_model_transform_id_offset;
        BK.cur_model_transform_id_offset = 0;
        opened = tooie_bk_set_model_matrix_group(gfx, node, BK.skip_all_interpolation);
        BK.cur_model_transform_id_offset = saved_offset;
    }
    else {
        opened = tooie_bk_set_model_matrix_group(gfx, node, BK.skip_all_interpolation);
    }
    /* Push this invocation's entry: its key and whether it opened a group. */
    BK.handlers[depth].sp = handler_key;
    BK.handlers[depth].opened = opened;
    BK.handler_depth = depth + 1u;
}

/* At DC72C/DC838/DC944 after the original RSP pop: the join of both billboard paths. A zero-child
 * invocation reaches it without the begin, so only the invocation whose key opened the top entry
 * closes it; any other key on top is left alone. */
BK_HELPER void tooie_bk_handler_end(u32 buffers, u32 handler_key) {
    u32 depth = BK.handler_depth;
    if (!depth) return;
    if (BK.handlers[depth - 1u].sp != handler_key) return;
    BK.handler_depth = depth - 1u;
    if (BK.handlers[depth - 1u].opened) {
        tooie_bk_pop_model_matrix_group((Gfx**)&((SiloBuffers*)buffers)->gfx);
    }
}

/* Model owner (patches/model_patches.c func_800DE498), after the segment-1 command is emitted:
 * remember this draw's own segment command so root begin can re-read the final word. The key is
 * the address of that invocation's cursor local. */
BK_HELPER void tooie_bk_skin_segment(u32 key, u32 command) {
    BKF.capture.key = key;
    BKF.capture.valid = 0;
    BKF.capture.command = command;
}

/* Model owner, immediately before its executed dbanim entry call (the bypass paths reach neither).
 * Arguments: buffers, the invocation's cursor-local address and the model. Entry1 exactly when
 * C978 != 0, C838 == 1 and CA11 is neither 2 nor 3; otherwise entry0. */
BK_HELPER void tooie_bk_skin_capture(u32 buffers, u32 key, u32 model) {
    volatile struct TooieBkCapture* capture = &BKF.capture;
    (void)buffers;
    /* A segment command recorded under another invocation's key is not this draw's. */
    if (capture->key != key) {
        capture->command = 0;
    }
    /* Claim the capture for this invocation; it stays invalid until fully recorded. */
    capture->key = key;
    capture->model = model;
    capture->valid = 0;
    if (!silo_range(model, 0x2Cu, 3u)) return;
    /* The deform section (header +0x28), vertex header, pose and entry choice, then valid. */
    capture->deform = model + *(volatile u32*)(model + 0x28u);
    capture->header = D_8012C964;
    capture->pose = (u32)D_8012C968;
    capture->entry = D_8012C978 != 0u && D_8012C838 == 1u && D_8012CA11 != 2u && D_8012CA11 != 3u;
    capture->valid = 1;
}

/* Model owner, after its root close, the join of the normal path (after root end) and the
 * header-bit40 path (which skips root end). Only a bit40 invocation closes here: its root frame (opened at DF0B0 like every
 * root, with no modelview group) closes its own float segments (restoring any enclosing ones) and
 * the outer traversal/skip context, after E4640 has restored the saved camera projection. A normal
 * invocation already closed at DF234 and returns. */
BK_HELPER void tooie_bk_root_join(u32 buffers, u32 cursor_slot, u32 model) {
    (void)cursor_slot;
    /* Only a header-bit40 invocation closes here. */
    if (!silo_range(model, 0x2Cu, 3u)) return;
    if (!(*(volatile u16*)(model + 0xAu) & 0x40u)) return;
    if (!BK.root_depth) {
        /* No root is open: a seam defect. */
        bk_count(&BK.diagnostics.late_closes);
        return;
    }
    /* An overflow root records no frame and goes straight to tooie_bk_root_end. */
    if (BK.root_depth <= TOOIE_BK_ROOT_DEPTH && BK.roots[BK.root_depth - 1u].pushed_group != TOOIE_BK_ROOT_BIT40) {
        /* The top frame belongs to another invocation: a seam defect, never an accepted path. */
        bk_count(&BK.diagnostics.late_closes);
        return;
    }
    tooie_bk_root_end(buffers);
}

/* Type-12 selector 800DD56C (bk_select.inc), called by its owner func_800DD56C (patches/model_geometry.c)
 * at the events where the former native before-PC hooks ran: entry before DD58C, before each executed
 * child traversal (DD5DC single, DD614 bitmask) and the universal join DD63C. The key is the address of
 * that activation's selector_key local (formerly the activation's own SP), kept in the handler entry's
 * sp word. Only a reserved PLAYER or owned projected-shadow root at the current root depth acts; a
 * nested root has its own decision and never touches the enclosing selector frames. */
SI u32 bk_select_active(void) {
    if (!BK.root_depth || BK.root_depth > TOOIE_BK_ROOT_DEPTH) return 0;
    return (BK.select_roots >> (BK.root_depth - 1u)) & 1u;
}
/* The top handler entry is this selector activation's frame. */
SI u32 bk_select_top(u32 selector_key) {
    if (!BK.handler_depth || BK.handler_depth > TOOIE_BK_HANDLER_DEPTH) return 0;
    return BK.handlers[BK.handler_depth - 1u].sp == selector_key;
}
/* Reserved span of children 0..last-1; the preflight already proved every child supported. */
SI u32 bk_select_prefix(u32 node, u32 last, u32* span) {
    u32 i, advances, selectors;
    *span = 0;
    for (i = 0; i < last; i++) {
        if (!bk_select_walk(bk_select_child(node, i), &advances, &selectors)) return 0;
        *span += advances;
    }
    return 1;
}
BK_HELPER void tooie_bk_selector_begin(u32 node, u32 selector_key) {
    u32 depth = BK.handler_depth;
    (void)node;
    if (!bk_select_active()) return;
    /* The preflight reserved one handler slot per selector occurrence of this root. */
    if (depth >= TOOIE_BK_HANDLER_DEPTH) {
        bk_count(&BK.select_declined);
        return;
    }
    /* Open this activation's selector frame; its opened word holds the selector's base ordinal. */
    BK.handlers[depth].sp = selector_key;
    BK.handlers[depth].opened = BK.cur_model_transform_id_offset;
    BK.handler_depth = depth + 1u;
}
BK_HELPER void tooie_bk_selector_child(u32 node, u32 child, u32 selector_key) {
    u32 child_index, child_count, span;
    if (!bk_select_active()) return;
    if (!bk_select_top(selector_key)) return;
    /* Which alternative executes: the preflight made every child pointer distinct. */
    child_count = (u32)*(volatile s16*)(node + 8u);
    for (child_index = 0; child_index < child_count; child_index++) {
        if (bk_select_child(node, child_index) == child) break;
    }
    /* The original executes only listed children. */
    if (child_index == child_count) {
        bk_count(&BK.select_declined);
        return;
    }
    /* Child i starts at the selector's base plus the reserved spans of children 0..i-1. */
    if (!bk_select_prefix(node, child_index, &span)) {
        bk_count(&BK.select_declined);
        return;
    }
    BK.cur_model_transform_id_offset = BK.handlers[BK.handler_depth - 1u].opened + span;
}
BK_HELPER void tooie_bk_selector_end(u32 node, u32 selector_key) {
    u32 base_ordinal, child_count, span;
    if (!bk_select_top(selector_key)) return;
    /* Close this activation's frame first; a skipped begin left another key on top. */
    base_ordinal = BK.handlers[BK.handler_depth - 1u].opened;
    BK.handler_depth -= 1u;
    if (!bk_select_active()) return;
    /* Every path, including control 0, value 0 and an out-of-range value, ends past every child. */
    child_count = (u32)*(volatile s16*)(node + 8u);
    if (!bk_select_prefix(node, child_count, &span)) {
        bk_count(&BK.select_declined);
        return;
    }
    BK.cur_model_transform_id_offset = base_ordinal + span;
}
