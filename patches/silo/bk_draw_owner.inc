/* Shared guest draw-owner selection; included by bk_pipeline.c and its boundary test.
 * Adaptation attribution: see bk_pipeline.c and bk_pipeline.h. */
/* DE448 entry: owner selection for draws that do not pass through 80101808. */
BK_HELPER u32 tooie_bk_de448_begin(u32 position, u32 model) {
    u32 depth, view, phase, id, token, attachment_ordinal;
    (void)position;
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
    if (D_8012C948[24] == 0x801017D0u) {
        /* @recomp DF47C stages this actor with its draw callback. chintrochar also
         * uses this callback for camera-relative models, passing a temporary
         * position rather than actor+4. Position storage is not actor identity.
         * Keep the live descriptor/birth check in bk_owner_actor; a cleared
         * callback never lends its leftover actor pointer to another draw. */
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

