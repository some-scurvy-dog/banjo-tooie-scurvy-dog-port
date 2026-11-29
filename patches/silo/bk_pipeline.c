/* BK-recomp owner IDs, generic model matrix groups and the DE498 root envelope.
 * Adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b patches/transform_tagging.c
 * (set_model_matrix_group 198-240, modelRender_draw 891-934) and
 * patches/marker_transform_tagging.c (__marker_draw 40-84, player_draw 20-37).
 * Tooie differences are marked @tooie; ORDER_AND_BINDINGS.md section 3 justifies each. */
#define F3DEX_GBI_2
#include "silo_bridge.h"
#include "rt64_extended_gbi.h"
#include "bk_pipeline.h"
#define BK_HELPER __attribute__((section(".text.player_boundary"), noinline))
#define BK tooie_bk_state
_Static_assert(sizeof(void*) == 4 && sizeof(Gfx) == 8 && sizeof(GfxCommand) == 8 &&
    sizeof(SiloBuffers) == 8 && __builtin_offsetof(SiloBuffers, mtx) == 4, "BK guest command ABI");

volatile struct TooieBkState tooie_bk_state __attribute__((section(".tooie_bk_state"), aligned(4))) = {
    .magic = TOOIE_BK_MAGIC, .layout = TOOIE_BK_LAYOUT,
};

SI void bk_count(volatile u32* value) { if (*value != 0xFFFFFFFFu) *value += 1u; }
/* B3 producer state and always-inline functions. */
#include "bk_float.inc"
/* Existing WORLD camera-cut adapter (always-inline). */
#include "bk_cut.inc"
/* Stable type-12 selector numbering for PLAYER roots (always-inline; its hooks are in bk_graph.inc). */
#include "bk_select.inc"
/* Shadow producer route, discontinuity and light-identity state (bk_pipeline.h layout2); its
 * helpers follow the attachment helpers (bk_shadow_attach.inc). The guest policy helpers (LOD, cull,
 * billboard/sort advances, branch submission, transition role) follow them; the text helpers come last. */
volatile struct TooieBkShadow tooie_bk_shadow __attribute__((section(".tooie_bk_shadow"), aligned(4))) = {
    .magic = TOOIE_BK_SHADOW_MAGIC, .layout = TOOIE_BK_SHADOW_LAYOUT,
};
#define BKS tooie_bk_shadow

/* Root frame modes (TooieBkRootFrame.pushed_group). */
#define TOOIE_BK_ROOT_NO_GROUP 0u
#define TOOIE_BK_ROOT_GROUP 1u
#define TOOIE_BK_ROOT_BIT40 2u

u32 tooie_map_node_id(u32 root_id, u32 node);
void tooie_world_placements_submitted(void);
void tooie_world_draw_frame_begin(void);
u32 tooie_world_group_room(const void *cursor, u32 bytes);
static void bk_sprite_discard_staging(void);
SI u32 bk_placed_model(u32 id) { return id >= TOOIE_BK_PROP_MODEL_START && id < TOOIE_BK_PROP_MODEL_END; }
SI u32 bk_map_root_id(u32 id) {
    return id >= TOOIE_BK_MAP_START && id < TOOIE_BK_MAP_END;
}

/* ---- BK set_model_matrix_group / pop_model_matrix_group (non-map branch) ------------- */
static u32 bk_set_model_group(Gfx** gfx, u32 node, u32 skip_rotation, u32 integer_list) {
    GfxCommand* cursor;
    u32 group_id, offset;
    u32 map = bk_map_root_id(BK.cur_drawn_model_transform_id);
    if (BK.cur_drawn_model_transform_id != 0) {
        offset = BK.cur_model_transform_id_offset;
        /* @tooie BK lets the offset run on into the next owner's IDs; Tooie packs view x phase
         * samples adjacently, so an offset past its 256-ID sample opens no group. */
        if (map) {
            group_id = tooie_map_node_id(BK.cur_drawn_model_transform_id, node);
            if (!group_id) return 0;
        }
        else if (offset >= TOOIE_BK_TRANSFORM_ID_COUNT) {
            bk_count(&BK.diagnostics.offset_overflow);
            return 0;
        }
        else group_id = BK.cur_drawn_model_transform_id + offset;
        cursor = (GfxCommand*)*gfx;
        /* Type-3 list group can also add an identity MUL and its matrix pop: 40 bytes total. */
        if ((map || bk_placed_model(BK.cur_drawn_model_transform_id)) && !tooie_world_group_room(cursor, 40u)) return 0;
        if (BK.skip_all_interpolation || BK.cur_drawn_model_skip_interpolation) {
            /* BK: skip interpolation if all interpolation is skipped or the transform says so. */
            gEXMatrixGroup(cursor, group_id, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW,
                G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
                G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR,
                G_EX_EDIT_NONE, G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
        }
        else {
            /* BK: simple interpolation once bones are in use, decomposed otherwise. Non-map
             * models keep vertex and texcoord interpolation SKIP. */
            gEXMatrixGroup(cursor, group_id,
                BK.cur_model_uses_bones ? G_EX_INTERPOLATE_SIMPLE : G_EX_INTERPOLATE_DECOMPOSE,
                G_EX_PUSH, G_MTX_MODELVIEW, G_EX_COMPONENT_INTERPOLATE,
                skip_rotation ? G_EX_COMPONENT_SKIP : G_EX_COMPONENT_INTERPOLATE,
                G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
                map && (integer_list || !bk_segments_effective((s32)BK.root_depth - 1)) ?
                    G_EX_COMPONENT_INTERPOLATE : G_EX_COMPONENT_SKIP,
                G_EX_COMPONENT_INTERPOLATE, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE,
                G_EX_ASPECT_AUTO, map ? G_EX_COMPONENT_INTERPOLATE : G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
        }
        *gfx = (Gfx*)(cursor + 2);
        bk_count(&BK.diagnostics.groups);
        return 1;
    }
    else if (BK.skip_all_interpolation) {
        cursor = (GfxCommand*)*gfx;
        gEXMatrixGroupNoInterpolate(cursor, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
        *gfx = (Gfx*)(cursor + 2);
        return 1;
    }
    return 0;
}

BK_HELPER u32 tooie_bk_set_model_matrix_group(Gfx** gfx, u32 node, u32 skip_rotation) {
    return bk_set_model_group(gfx, node, skip_rotation, 0);
}

BK_HELPER void tooie_bk_pop_model_matrix_group(Gfx** gfx) {
    GfxCommand* cursor = (GfxCommand*)*gfx;
    gEXPopMatrixGroup(cursor, G_MTX_MODELVIEW);
    *gfx = (Gfx*)(cursor + 1);
}

/* ---- Frame (BK game_draw prologue) ----------------------------------------------------- */
BK_HELPER void tooie_bk_frame_begin(void) {
    u32 i;
    bk_count(&BK.diagnostics.frames);
    tooie_world_draw_frame_begin();
    bk_sprite_discard_staging();
    BK.cur_drawn_model_transform_id = 0;
    BK.cur_drawn_model_skip_interpolation = 0;
    BK.cur_model_transform_id_offset = 0;
    BK.cur_model_uses_bones = 0;
    BK.root_depth = 0;
    BK.scope_depth = 0;
    BK.draw_depth = 0;
    BK.handler_depth = 0;
    BK.select_roots = 0;
    /* No player body has decided its visible-branch continuity in this construction (bk_select.inc). */
    for (i = 0; i < TOOIE_BK_BRANCH_LATCHES; i++) {
        BK.branch_latches[i].owner = 0;
        BK.branch_latches[i].snap = 0;
    }
    /* No projected-shadow body has decided, and no shadow scope is open, in this construction either. */
    BK.shadow_body_id = 0;
    BK.shadow_body_snap = 0;
    BK.shadow_projected = 0;
    BK.owner.kind = TOOIE_BK_OWNER_NONE;
    BK.owner.own_draw_pending = 0;
    /* No player body draw has run yet this frame; no attachment scope is open. */
    BK.body_route = 0;
    BK.attachment_token = 0;
    /* Shadow producer: no projected route, tagged body or open projection carries over. Light
     * route slots and allocation serials persist across frames (bk_shadow_attach.inc). */
    BKS.route = 0;
    BKS.light = 0;
    BKS.body_frame = 0;
    BKS.projection = 0;
    BKS.projection_open = 0;
    /* BK game_draw 169 clears skip_all after each frame; each root sets its view's cut below. */
    BK.skip_all_interpolation = 0;
    /* BK game_draw: recomp_reset_skinning_stack(). */
    bk_skin_frame_begin();
}

/* ---- Root envelope (BK modelRender_draw 889-934) ---------------------------------------
 * DF0B0: after the original root LOAD/PUSH (DF080-DF0AC), before the transform-context
 * setup, appearance initializer and graph. The live Gfx cursor is the model owner's real local
 * gfx (patches/model_patches.c func_800DE498), whose address this helper receives as cursor_slot;
 * b->gfx is not published until after this envelope begins.
 * Header bit 0x40 reaches DF0B0 through its own projection/palette path, skips DF234 and
 * rejoins at DF238 (tooie_bk_root_join). It is the same shared draw: the same view cut, the same
 * float rerun of this invocation's executed deform (execution-facts53 3) and the same traversal
 * reset. Only its target differs: the original issues a projection MUL/NOPUSH of the computed
 * object/surface matrix and no modelview LOAD/PUSH, so no modelview root group is pushed; its
 * projection policy was selected just before that MUL by the model owner's private bit40
 * projection (patches/model_patches.c, which also asks the palette), its vertices get
 * their groups from the generic list node's identity operation (bk_graph.inc), and E4640 at
 * DF208 restores the saved camera projection. */
BK_HELPER void tooie_bk_root_begin(u32 buffers, u32 cursor_slot, u32 model) {
    volatile struct TooieBkRootFrame* frame;
    GfxCommand* cursor;
    u32 id, bit40;
    (void)buffers;
    bk_count(&BK.diagnostics.roots);
    bit40 = silo_range(model, 0x2Cu, 3u) && (*(volatile u16*)(model + 0xAu) & 0x40u);
    if (BK.root_depth >= TOOIE_BK_ROOT_DEPTH) {
        /* First overflow root suspends the enclosing float stream without using another
         * frame slot. Deeper overflow roots inherit disabled streams. Original draws remain. */
        if (BK.root_depth == TOOIE_BK_ROOT_DEPTH &&
            bk_segments_effective((s32)TOOIE_BK_ROOT_DEPTH - 1)) {
            cursor = (GfxCommand*)*(volatile u32*)cursor_slot;
            *(volatile u32*)cursor_slot = (u32)bk_segments_off(cursor);
        }
        bk_count(&BK.diagnostics.root_overflow);
        BK.root_depth += 1u;
        return;
    }
    frame = &BK.roots[BK.root_depth];
    BK.root_depth += 1u;
    frame->outer_offset = BK.cur_model_transform_id_offset;
    frame->outer_uses_bones = BK.cur_model_uses_bones;
    frame->outer_skip_all = BK.skip_all_interpolation;
    cursor = (GfxCommand*)*(volatile u32*)cursor_slot;
    /* @tooie BK's skip_all_interpolation is set per camera cut; Tooie's cut is per view, so each
     * root takes its own view's cut and restores the enclosing root's context when it closes.
     * The same decision drives SkipAll groups and suppresses explicit velocity below. */
    BK.skip_all_interpolation = bk_world_cut();
    id = BK.cur_drawn_model_transform_id;
    /* @tooie This PLAYER root's type-12 numbering, then its visible-branch continuity (bk_select.inc),
     * both decided before the float rerun and the first group, so every group and the float velocity
     * of this draw follow one policy. root_end restores the incoming skip_all (frame->outer_skip_all). */
    bk_select_root(BK.root_depth - 1u, id, model);
    if (bk_branch_root(BK.root_depth - 1u, id, model)) {
        BK.skip_all_interpolation = 1u;
    }
    /* BK modelRender_draw 844-867: float rerun and vertex segments for this draw. */
    cursor = bk_skin_root_begin(BK.root_depth - 1u, cursor_slot, model, cursor);
    if (!bit40 && (bk_map_root_id(id) || bk_placed_model(id)) && !tooie_world_group_room(cursor, 24u)) {
        frame->pushed_group = TOOIE_BK_ROOT_NO_GROUP;
    }
    else if (bit40) {
        /* @tooie No modelview root group: the original emits no modelview matrix here. */
        frame->pushed_group = TOOIE_BK_ROOT_BIT40;
    }
    else {
        frame->pushed_group = TOOIE_BK_ROOT_NO_GROUP;
        /* BK: Create a matrix group if a transform id is set. */
        if (BK.skip_all_interpolation || BK.cur_drawn_model_skip_interpolation) {
            gEXMatrixGroup(cursor, id, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW,
                G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
                G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR,
                G_EX_EDIT_NONE, G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
            frame->pushed_group = TOOIE_BK_ROOT_GROUP;
        }
        else if (id != 0) {
            /* BK gEXMatrixGroupDecomposedNormalTcs: decomposed; vertices SKIP; texcoords INTERPOLATE.
             * @tooie A66BC: the shadow attachment's own root carries A6250's singular flattening projector
             * (DF540 mode3) through MODELVIEW, so it takes coefficient interpolation, as SHADOW_POLICY gives
             * its bit40 body (shadow_projection.c). Every other component is unchanged. */
            u32 mode = G_EX_INTERPOLATE_DECOMPOSE;
            if (BK.owner.kind == TOOIE_BK_OWNER_SHADOW && BK.owner.attachments == 1u &&
                BK.draw_depth == 1u && BK.root_depth == 1u) {
                mode = G_EX_INTERPOLATE_SIMPLE;   /* the shadow attachment's own top-level root */
            }
            gEXMatrixGroup(cursor, id, mode, G_EX_PUSH, G_MTX_MODELVIEW,
                G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
                G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
                bk_map_root_id(id) && !bk_segments_effective((s32)BK.root_depth - 1) ?
                    G_EX_COMPONENT_INTERPOLATE : G_EX_COMPONENT_SKIP,
                G_EX_COMPONENT_INTERPOLATE, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE, G_EX_ASPECT_AUTO,
                G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_AUTO);
            frame->pushed_group = TOOIE_BK_ROOT_GROUP;
        }
    }
    if (frame->pushed_group == TOOIE_BK_ROOT_GROUP) {
        cursor += 2;
        bk_count(&BK.diagnostics.root_groups);
    }
    *(volatile u32*)cursor_slot = (u32)cursor;
    /* BK: Reset the transform ID offset and the bones flag. */
    BK.cur_model_transform_id_offset = 0;
    BK.cur_model_uses_bones = 0;
}

/* DF234 (normal) / DF238 via tooie_bk_root_join (bit40): after the original root pop, before
 * the reset list (DF258), appearance finalizer (DF2A8), F270 cleanup (DF2CC) and post callback
 * (DF2E8). The live cursor is the active b->gfx. BK pops here: graph, matrix pop, group pop,
 * post_method. */
BK_HELPER void tooie_bk_root_end(u32 buffers) {
    volatile struct TooieBkRootFrame* frame;
    SiloBuffers* b = (SiloBuffers*)buffers;
    GfxCommand* cursor;
    if (!BK.root_depth) return;
    BK.root_depth -= 1u;
    if (BK.root_depth >= TOOIE_BK_ROOT_DEPTH) {
        /* Only the outermost overflow exit returns to the saved bounded segment state. */
        if (BK.root_depth == TOOIE_BK_ROOT_DEPTH) {
            volatile struct TooieBkSegment* outer = bk_segments_effective((s32)TOOIE_BK_ROOT_DEPTH - 1);
            if (outer) b->gfx = (Gfx*)bk_segments_on((GfxCommand*)b->gfx, outer);
        }
        return;
    }
    BK.select_roots &= ~(1u << BK.root_depth);   /* this root's selector decision ends with it */
    frame = &BK.roots[BK.root_depth];
    if (frame->pushed_group == TOOIE_BK_ROOT_GROUP) {
        cursor = (GfxCommand*)b->gfx;
        gEXPopMatrixGroup(cursor, G_MTX_MODELVIEW);
        b->gfx = (Gfx*)(cursor + 1);
    }
    /* BK: Clear use of high precision vertex buffers (restoring an enclosing root's). */
    b->gfx = (Gfx*)bk_skin_root_end(BK.root_depth, (GfxCommand*)b->gfx);
    /* @tooie Nested DE498 roots restore the outer traversal and skip context (BK keeps locals). */
    BK.cur_model_transform_id_offset = frame->outer_offset;
    BK.cur_model_uses_bones = frame->outer_uses_bones;
    BK.skip_all_interpolation = frame->outer_skip_all;
}

/* ---- Owner identity -------------------------------------------------------------------
 * BK: MARKER_TRANSFORM_ID_START + spawn_index * 256, spawn_index being the runtime creation
 * counter. Tooie counterpart: the EBED4 birth serial (render_bridge.c), a global creation
 * counter stored per descriptor slot at creation. @tooie IDs reuse after 37449 generations. */
SI u32 bk_actor_id(u32 birth, u32 attachment, u32 view, u32 phase) {
    u32 generation, owner_offset, attachment_offset, sample_offset;
    if (!birth || attachment >= TOOIE_BK_ACTOR_ATTACHMENTS ||
        view >= TOOIE_BK_VIEW_COUNT || phase >= TOOIE_BK_PHASE_COUNT) return 0;
    generation = (birth - 1u) % TOOIE_BK_ACTOR_GENERATIONS;
    owner_offset = generation * TOOIE_BK_ACTOR_OWNER_STRIDE;
    attachment_offset = attachment * TOOIE_BK_OWNER_STRIDE;
    sample_offset = (view * TOOIE_BK_PHASE_COUNT + phase) * TOOIE_BK_TRANSFORM_ID_COUNT;
    return TOOIE_BK_ACTOR_ID_START + owner_offset + attachment_offset + sample_offset;
}
/* @tooie BK player_draw tags its one player with BANJO_TRANSFORM_ID_START. The drawn player's identity is
 * its roster slot (bk_player_slot); slot 0 keeps BK's single player range, slots 1..7 their own. */
SI u32 bk_player_id(u32 slot, u32 attachment, u32 view, u32 phase) {
    u32 slot_base, attachment_offset, sample_offset;
    if (slot >= TOOIE_BK_PLAYER_SLOTS || attachment >= TOOIE_BK_PLAYER_ATTACHMENTS ||
        view >= TOOIE_BK_VIEW_COUNT || phase >= TOOIE_BK_PHASE_COUNT) return 0;
    if (slot) {
        slot_base = TOOIE_BK_PLAYER_SLOT_ID_START + (slot - 1u) * TOOIE_BK_PLAYER_SLOT_STRIDE;
    }
    else {
        slot_base = TOOIE_BK_PLAYER_ID_START;
    }
    attachment_offset = attachment * TOOIE_BK_OWNER_STRIDE;
    sample_offset = (view * TOOIE_BK_PHASE_COUNT + phase) * TOOIE_BK_TRANSFORM_ID_COUNT;
    return slot_base + attachment_offset + sample_offset;
}
/* Original D_80135490[8] roster and PlayerOwner.slot (player_boundary.c: offsetof(PlayerOwner, slot) == 0x184). */
#define TOOIE_BK_PLAYER_ROSTER 0x80135490u
#define TOOIE_BK_PLAYER_SLOT_OFFSET 0x184u
/* The drawn player's identity: roster slot + 1 of a PlayerState bound in the roster at its own slot, or 0.
 * Never the controlled slot (D_801354DC), so a control swap changes no player's IDs. As with BK's one
 * constant player ID, the identity is the slot: a PlayerState later bound there takes its IDs, and the
 * B3 float record keyed by them continues only under its previous-frame/model rule (bk_float.inc). */
SI u32 bk_player_slot(u32 owner) {
    u32 slot, roster_owner;
    if (!silo_range(owner, TOOIE_BK_PLAYER_SLOT_OFFSET + 4u, 3u)) return 0;
    slot = *(volatile u32*)(owner + TOOIE_BK_PLAYER_SLOT_OFFSET);
    if (slot >= TOOIE_BK_PLAYER_SLOTS) return 0;
    /* The PlayerState must be the one bound in the roster at its own slot. */
    roster_owner = *(volatile u32*)(TOOIE_BK_PLAYER_ROSTER + slot * 4u);
    if (roster_owner != owner) return 0;
    return slot + 1u;
}

/* Scope stack: BK saves prev_transform_id in a C local around drawFunc. Tooie's begin/end
 * calls are separate, so the saved owner lives in a token-indexed slot. Token 0 = no scope. */
SI u32 bk_scope_open(u32 nested) {
    volatile struct TooieBkScope* scope;
    if (BK.scope_depth >= TOOIE_BK_SCOPE_DEPTH) {
        bk_count(&BK.diagnostics.scope_overflow);
        return 0;
    }

    /* Save the enclosing owner. tooie_bk_scope_end does not restore every saved word:
     * see its attachments and own_draw_pending handling. */
    scope = &BK.scopes[BK.scope_depth];
    scope->prev_transform_id = BK.cur_drawn_model_transform_id;
    scope->nested = nested;
    scope->prev.kind = BK.owner.kind;
    scope->prev.birth = BK.owner.birth;
    scope->prev.view = BK.owner.view;
    scope->prev.phase = BK.owner.phase;
    scope->prev.base_attachment = BK.owner.base_attachment;
    scope->prev.attachments = BK.owner.attachments;
    scope->prev.own_draw_pending = BK.owner.own_draw_pending;
    scope->prev.id = BK.owner.id;

    /* The token is the new one-based depth; tooie_bk_scope_end refuses any other. */
    BK.scope_depth += 1u;
    return BK.scope_depth;
}

/* BK: Clear (restore) the current transform ID after drawing. */
BK_HELPER void tooie_bk_scope_end(u32 token) {
    volatile struct TooieBkScope* scope;
    u32 current_attachments;
    if (!token || token != BK.scope_depth) {
        return;
    }
    scope = &BK.scopes[token - 1u];
    current_attachments = BK.owner.attachments;

    BK.cur_drawn_model_transform_id = scope->prev_transform_id;
    BK.owner.kind = scope->prev.kind;
    BK.owner.birth = scope->prev.birth;
    BK.owner.view = scope->prev.view;
    BK.owner.phase = scope->prev.phase;
    BK.owner.base_attachment = scope->prev.base_attachment;
    BK.owner.id = scope->prev.id;

    /* An attachment scope keeps its owner's ordinal count so the next attachment advances. */
    if (scope->nested) {
        BK.owner.attachments = current_attachments;
    }
    else {
        BK.owner.attachments = scope->prev.attachments;
    }

    /* Cleared, not restored. tooie_bk_menu_model_end puts its saved value back after this returns. */
    BK.owner.own_draw_pending = 0;

    BK.scope_depth = token - 1u;
}

/* Guest model scope for option occurrences, transition masks, unowned DF944 UI models, weather particles and core
 * emitter model particles.
 * The existing generic root, graph and float machinery supplies commands under the existing MAIN
 * bulk provisioning contract; there is no additional per-node menu reservation policy. Complete
 * guest callers choose a component-aligned ID from the menu/transition or UI domain and retain
 * occurrence/view eligibility. This helper validates the ID/flags and opens the guest owner scope. */
BK_HELPER u32 tooie_bk_menu_model_begin(u32 id, u32 cut) {
    /* Menu models, then the five transition mask windows that follow TOOIE_BK_MENU_ID_END. */
    const u32 menu_end = TOOIE_BK_MENU_ID_END + 5u * TOOIE_BK_TRANSFORM_ID_COUNT;
    const u32 in_menu_domain = id >= TOOIE_BK_MENU_ID_START && id < menu_end;
    const u32 in_ui_domain = id >= TOOIE_BK_UI_ID_START && id < TOOIE_BK_UI_ID_END;
    const u32 in_weather_domain = id >= TOOIE_BK_WEATHER_ID_START && id < TOOIE_BK_WEATHER_ID_END;
    const u32 in_particle_domain = id >= TOOIE_BK_PARTICLE_ID_START && id < TOOIE_BK_PARTICLE_ID_END;
    const u32 in_dialog_domain = id >= TOOIE_BK_DIALOG_PART_ID_START && id < TOOIE_BK_DIALOG_PART_ID_END;
    u32 token, previous_skip;

    const u32 placed = id >= TOOIE_BK_PROP_MODEL_START && id < TOOIE_BK_PROP_MODEL_END;
    if (!in_menu_domain && !in_ui_domain && !in_weather_domain && !in_particle_domain && !in_dialog_domain &&
        !placed && !bk_map_root_id(id)) {
        return 0;
    }
    /* A component ID starts its own 256-ID window. */
    if (id & (TOOIE_BK_TRANSFORM_ID_COUNT - 1u)) {
        return 0;
    }
    /* cut bit 0 skips interpolation; bit 1 marks the owner's next draw as its own. */
    if (cut > 3u) {
        return 0;
    }
    if (BK.cur_drawn_model_skip_interpolation > 1u) {
        return 0;
    }

    previous_skip = BK.cur_drawn_model_skip_interpolation;
    token = bk_scope_open(0);
    if (!token) {
        return 0;
    }

    BK.owner.kind = TOOIE_BK_OWNER_MENU; /* independent of actor/player/shadow ownership. */
    BK.owner.birth = 0;
    BK.owner.view = 0;
    BK.owner.phase = 0;
    BK.owner.base_attachment = 0;
    BK.owner.attachments = 0;
    /* The high cut bit marks this owner's next draw. The low bit skips interpolation. */
    BK.owner.own_draw_pending = cut >> 1;
    BK.owner.id = id;
    BK.cur_drawn_model_transform_id = id;
    BK.cur_drawn_model_skip_interpolation = cut & 1u;
    /* The scope token in the low byte, the enclosing skip flag at bit 8 (tooie_bk_menu_model_end). */
    return token | (previous_skip << 8);
}
BK_HELPER void tooie_bk_menu_model_end(u32 token) {
    u32 scope_token = token & 255u;
    u32 previous_skip = (token >> 8) & 1u;
    u32 previous_pending;
    if (!scope_token || scope_token != BK.scope_depth) {
        return;
    }

    /* scope_end clears own_draw_pending; restore the enclosing owner's value. */
    previous_pending = BK.scopes[scope_token - 1u].prev.own_draw_pending;
    tooie_bk_scope_end(scope_token);
    BK.owner.own_draw_pending = previous_pending;
    BK.cur_drawn_model_skip_interpolation = previous_skip;
}
/* Core emitter sprite particles (particle_patches.c func_800BBFDC; BK __particleEmitter_drawOnPass): one MODELVIEW
 * group around one sprite's own matrix and draw, outside any model root, with the particle's compact sprite ID and
 * the current view's camera cut (a cut gives the SkipAll group, as a root does). set_model_matrix_group emits the ID
 * itself at offset 0, so a compact ID needs no window alignment. The enclosing transform context is restored.
 * Returns 1 when a group was pushed; the caller then pops it with tooie_bk_pop_model_matrix_group. */
BK_HELPER u32 tooie_bk_particle_group_begin(Gfx** gfx, u32 id) {
    u32 saved_id, saved_offset, saved_skip_all, saved_bones, saved_skip, opened;
    if (id < TOOIE_BK_PARTICLE_SPRITE_ID_START || id >= TOOIE_BK_PARTICLE_SPRITE_ID_END) {
        return 0;
    }
    saved_id = BK.cur_drawn_model_transform_id;
    saved_offset = BK.cur_model_transform_id_offset;
    saved_skip_all = BK.skip_all_interpolation;
    saved_bones = BK.cur_model_uses_bones;
    saved_skip = BK.cur_drawn_model_skip_interpolation;
    BK.cur_drawn_model_transform_id = id;
    BK.cur_model_transform_id_offset = 0;
    BK.skip_all_interpolation = bk_world_cut();
    BK.cur_model_uses_bones = 0;
    BK.cur_drawn_model_skip_interpolation = 0;
    opened = tooie_bk_set_model_matrix_group(gfx, 0u, 0u);
    BK.cur_drawn_model_transform_id = saved_id;
    BK.cur_model_transform_id_offset = saved_offset;
    BK.skip_all_interpolation = saved_skip_all;
    BK.cur_model_uses_bones = saved_bones;
    BK.cur_drawn_model_skip_interpolation = saved_skip;
    return opened;
}
/* The validated creation generation of a live descriptor actor, or 0. Shared by the marker
 * owner below and the shadow receiver (bk_shadow_attach.inc). */
SI u32 bk_actor_birth(u32 actor) {
    u32 descriptor, offset, slot, birth, live_bits;
    if (!silo_range(actor, 4u, 3u)) return 0;
    /* The actor's first word must name one of the 200 descriptors of D_80132ED0 (0x30 bytes each). */
    descriptor = *(volatile u32*)actor;
    offset = descriptor - (u32)D_80132ED0;
    if (descriptor < (u32)D_80132ED0) return 0;
    if (offset >= 200u * 0x30u || offset % 0x30u) return 0;
    slot = offset / 0x30u;
    /* Creation generation: BK bkrecomp_get_marker_spawn_index(marker). */
    birth = SS.births[slot];
    if (!birth || birth > TOOIE_BRIDGE_MAX_BIRTH) return 0;
    /* The descriptor slot must still be live: its D_80135450 bit, most significant bit first. */
    live_bits = *(volatile u8*)&D_80135450[slot >> 3];
    if (!(live_bits & (0x80u >> (slot & 7u)))) return 0;
    return birth;
}

/* The prop sprite skips scale when its mirrored image flips as BK does. Actor 2.5D
 * sprites use BK's simple projectile policy. Neither needs to borrow the model owner. */
static void bk_world_sprite_group(Gfx **gfx, u32 id, u32 cut, u32 projectile) {
    GfxCommand *cursor = (GfxCommand *)*gfx;
    u32 camera_cut = bk_world_cut();
    if (cut || camera_cut) {
        gEXMatrixGroup(cursor, id, G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW,
            G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP,
            G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP, G_EX_ORDER_LINEAR,
            G_EX_EDIT_NONE, G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_SKIP);
    } else {
        gEXMatrixGroup(cursor, id, projectile ? G_EX_INTERPOLATE_SIMPLE : G_EX_INTERPOLATE_DECOMPOSE,
            G_EX_PUSH, G_MTX_MODELVIEW, G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
            projectile ? G_EX_COMPONENT_INTERPOLATE : G_EX_COMPONENT_SKIP, G_EX_COMPONENT_INTERPOLATE,
            G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_INTERPOLATE, G_EX_ORDER_LINEAR,
            G_EX_EDIT_NONE, G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
    }
    *gfx = (Gfx *)(cursor + 2);
}

BK_HELPER u32 tooie_bk_placement_sprite_begin(Gfx **gfx, u32 id, u32 cut) {
    if (id < TOOIE_BK_PROP_SPRITE_START || id >= TOOIE_BK_PROP_SPRITE_END) return 0;
    if (!tooie_world_group_room(*gfx, 24u)) return 0;
    bk_world_sprite_group(gfx, id, cut, 0);
    return 1;
}

/* A new descriptor occupant cuts until its first submitted positioned draw, including
 * all views of that construction. The full creation serial distinguishes slot reuse. */
static u32 sprite_birth[TOOIE_BRIDGE_SLOT_COUNT], positioned_birth[TOOIE_BRIDGE_SLOT_COUNT];
static u32 sprite_birth_staged;
BK_HELPER u32 tooie_bk_actor_sprite_begin(Gfx **gfx, Actor *actor, u32 variant, u32 *positioned) {
    u32 birth = bk_actor_birth((u32)actor);
    if (!birth || variant > 1u) return 0;
    u32 view = (u32)func_800A89F8(), phase = (u32)func_800EB854();
    if (view >= TOOIE_BK_VIEW_COUNT || phase >= TOOIE_BK_PHASE_COUNT) return 0;
    u32 slot = ((u32)actor->unk0 - (u32)D_80132ED0) / 0x30u;
    u32 index = ((slot * 2u + variant) * TOOIE_BK_VIEW_COUNT + view) * TOOIE_BK_PHASE_COUNT + phase;
    if (!tooie_world_group_room(*gfx, 24u)) return 0;
    if (sprite_birth[slot] != birth &&
        (actor->position[0] != 0.0f || actor->position[1] != 0.0f || actor->position[2] != 0.0f)) {
        *positioned = birth;
    }
    bk_world_sprite_group(gfx, TOOIE_BK_ACTOR_SPRITE_START + index, sprite_birth[slot] != birth, 1);
    return slot + 1u;
}
BK_HELPER void tooie_bk_actor_sprite_drawn(u32 token, u32 positioned) {
    if (positioned) {
        positioned_birth[token - 1u] = positioned;
        sprite_birth_staged = 1;
    }
}
static void bk_sprite_discard_staging(void) {
    if (sprite_birth_staged) {
        for (u32 i = 0; i < TOOIE_BRIDGE_SLOT_COUNT; ++i) positioned_birth[i] = 0;
        sprite_birth_staged = 0;
    }
}
BK_HELPER void tooie_bk_actor_sprites_submitted(void) {
    if (sprite_birth_staged) {
        for (u32 i = 0; i < TOOIE_BRIDGE_SLOT_COUNT; ++i) {
            if (positioned_birth[i]) sprite_birth[i] = positioned_birth[i];
            positioned_birth[i] = 0;
        }
        sprite_birth_staged = 0;
    }
}

SI u32 bk_owner_actor(u32 actor, u32 own_draw_pending) {
    u32 birth, view, phase, id, token;
    birth = bk_actor_birth(actor);
    if (!birth) return 0;
    view = (u32)func_800A89F8();
    phase = (u32)func_800EB854();
    id = bk_actor_id(birth, 0, view, phase);
    if (!id) return 0;
    token = bk_scope_open(0);
    if (!token) return 0;
    BK.owner.kind = TOOIE_BK_OWNER_ACTOR;
    BK.owner.birth = birth;
    BK.owner.view = view;
    BK.owner.phase = phase;
    BK.owner.base_attachment = 0;
    BK.owner.attachments = 0;
    BK.owner.own_draw_pending = own_draw_pending;
    BK.owner.id = id;
    BK.cur_drawn_model_transform_id = id;
    return token;
}

/* 80101808 after its original argument resolution: BK __marker_draw sets the drawn marker's
 * transform ID before drawFunc and restores it after. */
BK_HELPER u32 tooie_bk_actor_draw_begin(u32 actor, u32 model) {
    (void)model;
    return bk_owner_actor(actor, 1);
}

/* DE448 entry: owner selection for draws that do not pass through 80101808. */
BK_HELPER u32 tooie_bk_de448_begin(u32 position, u32 model) {
    u32 depth, view, phase, id, token, attachment_ordinal;
    (void)model;
    /* Enter this DE448. The draw depth saturates at 0xFFFFFFFF; an in-range depth records the root
     * depth it starts at, so tooie_bk_de448_end can close a root this draw leaves open. */
    if (BK.draw_depth != 0xFFFFFFFFu) {
        depth = ++BK.draw_depth;
    }
    else {
        depth = BK.draw_depth;
    }
    if (depth && depth <= TOOIE_BK_DRAW_DEPTH) {
        BK.draw_roots[depth - 1u] = BK.root_depth;
    }
    if (BK.owner.own_draw_pending) {
        /* The 80101808 owner's own DE448 draw. */
        BK.owner.own_draw_pending = 0;
        return 0;
    }
    if (BK.owner.kind != TOOIE_BK_OWNER_NONE && depth > 1u) {
        /* @tooie A DE448 nested inside an owner's draw gets the next ordinal under the same
         * owner and sample. BK draws attachments within one model. */
        token = bk_scope_open(1);
        if (!token) return 0;
        attachment_ordinal = ++BK.owner.attachments;
        if (BK.owner.kind == TOOIE_BK_OWNER_PLAYER) {
            id = bk_player_id(BK.owner.birth - 1u, BK.owner.base_attachment + attachment_ordinal,
                BK.owner.view, BK.owner.phase);
        }
        else if (attachment_ordinal < TOOIE_BK_ACTOR_ATTACHMENTS) {
            /* Shadow and menu owners keep birth 0, so their nested draws get ID 0 here. */
            id = bk_actor_id(BK.owner.birth, attachment_ordinal, BK.owner.view, BK.owner.phase);
        }
        else {
            id = 0;   /* an actor has nested ordinals 1..3 only */
        }
        /* A player route has nested ordinals 1..7 only; ordinal 8 starts the secondary range. */
        if (BK.owner.kind == TOOIE_BK_OWNER_PLAYER && attachment_ordinal >= TOOIE_BK_PLAYER_SECONDARY) {
            id = 0;
        }
        BK.cur_drawn_model_transform_id = id;
        return token;
    }
    if (depth != 1u) return 0;
    if (D_8012C948[24] == 0x80092234u || D_8012C948[24] == 0x80092224u) {
        /* BK player_draw: cur_drawn_model_transform_id = BANJO_TRANSFORM_ID_START.
         * @tooie The 92224 secondary route is the player's second top-level draw. DF47C staged this
         * callback together with its PlayerState (C948[24]/[25]); DE318 clears only the callback, so
         * C948[25] is read only under a matching callback and must be bound in the roster. */
        u32 base_attachment = 0u;   /* primary route 92234 */
        u32 player_slot;            /* roster slot + 1 of the staged PlayerState, or 0 */
        if (D_8012C948[24] == 0x80092224u) {
            base_attachment = TOOIE_BK_PLAYER_SECONDARY;   /* secondary route 92224 */
        }
        player_slot = bk_player_slot(D_8012C948[25]);
        BK.body_route = 0;
        if (player_slot) {
            view = (u32)func_800A89F8();
            phase = (u32)func_800EB854();
            id = bk_player_id(player_slot - 1u, base_attachment, view, phase);
            if (!id) return 0;
            token = bk_scope_open(0);
            if (!token) return 0;
            BK.owner.kind = TOOIE_BK_OWNER_PLAYER;
            BK.owner.birth = player_slot;
            BK.owner.view = view;
            BK.owner.phase = phase;
            BK.owner.base_attachment = base_attachment;
            /* Remember this body draw for its sequential backpack (tooie_bk_attachment_begin): 0x100 marks
             * a body draw, the low byte holds its base attachment and bits 16+ its roster slot + 1. */
            BK.body_route = 0x100u | base_attachment | (player_slot << 16);
            BK.owner.attachments = 0;
            BK.owner.own_draw_pending = 0;
            BK.owner.id = id;
            BK.cur_drawn_model_transform_id = id;
            return token;
        }
        /* No bound roster owner: no player identity (never a shared slot-less range); unowned rule below. */
        bk_count(&BK.diagnostics.player_untagged);
    }
    if (D_8012C948[24] == 0x801017D0u && position == D_8012C948[25] + 4u) {
        /* Direct-world actor draw: DF47C staged the actor in C948[25]; DE448 is its own draw. */
        return bk_owner_actor(D_8012C948[25], 0);
    }
    if (BK.cur_drawn_model_transform_id != 0 && BK.owner.kind == TOOIE_BK_OWNER_NONE) {
        /* An unowned top-level draw never inherits a stale ID. */
        token = bk_scope_open(0);
        if (!token) return 0;
        BK.cur_drawn_model_transform_id = 0;
        return token;
    }
    return 0;
}

/* DE448 after the original DE498 returns. */
BK_HELPER void tooie_bk_de448_end(u32 token, u32 buffers) {
    u32 depth = BK.draw_depth;
    /* @tooie A root still open here bypassed DF234/DF238: a seam defect, counted and closed
     * late. Any nonzero late_closes fails the batch; it is never an accepted path. */
    if (depth && depth <= TOOIE_BK_DRAW_DEPTH) {
        while (BK.root_depth > BK.draw_roots[depth - 1u]) {
            bk_count(&BK.diagnostics.late_closes);
            tooie_bk_root_end(buffers);
        }
    }
    /* Restore the enclosing owner, then leave this draw depth (a saturated depth stays saturated). */
    tooie_bk_scope_end(token);
    if (depth && depth != 0xFFFFFFFFu) {
        BK.draw_depth = depth - 1u;
    }
}
/* Graph helpers: type3/leaf list node, billboards, B3 argument capture, bit40 root join. */
#include "bk_graph.inc"
/* Stable-order sorted-branch traversal. */
#include "bk_sort.inc"
/* Sequential player attachment owner scope (func_80092444 92710/92718). */
#include "bk_attach.inc"
/* Shadow producer owner scope: blob A5EA8, projected body A6664 and attachment A66BC for the
 * fallback and local-light routes (A6CF0/A6D60), light lifecycle events. */
#include "bk_shadow_attach.inc"

/* ---- Guest policy helpers (L01/L02) ---------------------------------------------------
 * Game decisions that native thunks formerly made at the original PCs named below. Selected guest C
 * owners now call them directly at those events: patches/model_cull_lod.c (distance and bbox/sphere
 * visibility, each after the original call, which keeps its effects), patches/player_model_patches.c
 * (player LOD tier and distance), patches/model_sort.c (one-sided advance) and patches/model_geometry.c
 * (billboard entry). Float results stay IEEE-754 bits in a u32 (no FP constant pool in this object),
 * as the former native v0/f0 transport required. Defined after the owner helpers, so every earlier
 * helper keeps its BK_HELPERS position; only the text helpers (bk_text.inc) follow. */
/* Guest RAM range for these reads: KSEG0, 8 MiB, word-aligned (the former native lod_word). */
SI u32 bk_lod_word(u32 address, u32 bytes) {
    return !(address & 3u) && address >= 0x80000000u && address <= 0x80800000u - bytes;
}
/* BK GeoCmd8 fixed distance, after each original type8 distance function returns. */
BK_HELPER u32 tooie_bk_lod_distance(void) { return TOOIE_BK_LOD_DISTANCE_BITS; }
/* 94070 940B8: `distance` is EEAD4's linear player-camera distance; `player` the PlayerState (s0). */
BK_HELPER u32 tooie_bk_player_lod_distance(u32 player, u32 distance) {
    u32 body, resource;
    s32 selector;
    if (!bk_lod_word(player, 0x54u)) return distance;
    body = *(volatile u32*)(player + 0x50u);
    if (!bk_lod_word(body, 0x110u)) return distance;
    selector = *(volatile s16*)(body + 0x0Cu);    /* body primary selector */
    resource = *(volatile u32*)(body + 0x10Cu);   /* installed table resource */
    return tooie_bk_player_lod_distance_rule(selector, resource, distance);
}
/* 93F30 entry in the authenticated 94038 call: `player` from the caller's sp+0x18, `tier` its a0. */
BK_HELPER u32 tooie_bk_player_lod_tier(u32 player, u32 tier) {
    u32 body;
    s32 selector;
    if (tier != 1u || !bk_lod_word(player, 0x54u)) return tier;
    body = *(volatile u32*)(player + 0x50u);
    if (!bk_lod_word(body, 0x10u)) return tier;
    selector = *(volatile s16*)(body + 0x0Cu);    /* body primary selector */
    return tooie_bk_player_lod_tier_rule(selector, tier);
}
/* BK GeoCmdD and geo-wide frustum disable: every bbox- or sphere-gated child is traversed (original calls ran). */
BK_HELPER u32 tooie_bk_bbox_visible(void) { return 1u; }
/* Billboard entry, all three tables: BK func_803384A8 advances the traversal offset first. */
BK_HELPER void tooie_bk_billboard_entry(void) { BK.cur_model_transform_id_offset += 1u; }
/* Called once by each complete sorted-branch handler (patches/model_sort.c func_800DC958 / DCB58 / DCD10)
 * before its one-sided decision, in place of the former DCA48 / DCC00 / DCDB8 branch point. It makes the one
 * advance before a one-sided node's single child. */
BK_HELPER void tooie_bk_sort_onesided(u32 node) {
    if (tooie_bk_sort_one_sided(*(volatile u8*)(node + 0x21u))) BK.cur_model_transform_id_offset += 1u;
}
/* A78E8, after the PARSED arm: the submitted construction's staged visible-branch choices become the
 * committed baseline of both tables, every other entry unknown. A suppressed construction never gets here. */
BK_HELPER void tooie_bk_branch_submitted(void) {
    tooie_world_placements_submitted();
    tooie_bk_branch_commit(BK.branches, BK.diagnostics.frames);
    tooie_bk_branch_commit(BK.shadow_branches, BK.diagnostics.frames);
    bk_count(&BK.branch_commits);
}
/* Camera-owner role save/set/restore primitives that patches/transition_patches.c calls around transition
 * E44FC at 808003D8. That file authenticates the view and admission and owns each view's lifetime and continuity.
 * Sets the camera production role of that view's mask projection, decoded by camera_projection_internal_04.h
 * cam_production_id; `fresh` selects the lifetime-cut SKIP. Returns the enclosing role word, which
 * tooie_bk_transition_role_end restores. A view outside the transition views writes nothing. */
BK_HELPER u32 tooie_bk_transition_role_begin(u32 view, u32 fresh) {
    volatile TooieCameraWord* role = &tooie_camera_state.control.role;
    u32 previous = *role;
    if (view < TOOIE_CAMERA_TRANSITION_VIEWS) {
        u32 transition_role = TOOIE_CAMERA_TRANSITION_ROLE_FIRST + view;
        if (fresh) {
            transition_role |= TOOIE_CAMERA_TRANSITION_ROLE_SKIP;   /* lifetime-cut SKIP */
        }
        *role = transition_role;
    }
    return previous;
}
BK_HELPER void tooie_bk_transition_role_end(u32 previous) { *(volatile TooieCameraWord*)&tooie_camera_state.control.role = previous; }
/* Split players: slots 1..7 follow the shadow domain, so player, shadow and actor IDs stay disjoint. */
_Static_assert(TOOIE_BK_PLAYER_SLOT_ID_START == TOOIE_BK_SHADOW_ID_END, "player slots 1-7 follow the shadow domain");
/* L14-VR03 option-box text owner (BK text_transform_tagging.c); defined last, after every earlier helper. */
#include "bk_text.inc"

