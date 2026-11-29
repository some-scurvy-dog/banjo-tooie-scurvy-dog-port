/* BK float position/velocity producer for both Tooie dbanim entries (B3).
 * Included by bk_pipeline.c after tooie_bk_state; every function here is always-inline.
 * Adapted from BanjoRecomp dbd52154 patches/transform_tagging.c recomp_reset_skinning_stack,
 * recomp_apply_cpu_skinning (449-588) and modelRender_draw 844-867 / 936-940. The record walk is
 * the Tooie grammar from execution-facts47 bk-float-bindings (BT_ENTRY0/1, BT_POSE, BT_POSITION);
 * BK's BKModelUnk28 stepping is not copied. The original integer producer and its normals and
 * attribute writes stay untouched; this reruns XYZ only, in single-precision float.
 *
 * Segment base (facts47/49): the actual integer vertex-0 address the draw loads, which in the BK
 * selection is the original header+24. The P04b redirect is not selected with BK, so nothing
 * rewrites segment 1 after construction; root begin still re-reads the draw's own segment-1 word
 * and publishes no floats if it names any other stream. */
#define TOOIE_BK_FLOATS 65536u                 /* BK SKINNING_POSITIONS_MAX */
#define TOOIE_BK_RECORDS 1024u
#define TOOIE_BK_RECORD_PROBE TOOIE_BK_RECORDS /* whole bounded table per owner ID */
#define TOOIE_BK_MAP_LIMIT 65536u              /* bounded terminator search per group */
struct TooieBkCapture {
    u32 key, command, deform, header, pose, entry, valid, model;
};
struct TooieBkSegment { u32 pos, vel, base, enabled; };   /* enabled: 0 none, 1 own, 2 suspended outer */
struct TooieBkRecord { u32 id, frame, model, start; };    /* BK ModelSkinningData + owner key */
struct TooieBkFloat {
    u32 identity[16];                                     /* BK identity_fixed_mtx */
    u32 frame, count, skinned, velocities, exhausted, rejected, suspended, redirected;
    struct TooieBkCapture capture;
    struct TooieBkSegment segs[TOOIE_BK_ROOT_DEPTH];
    struct TooieBkRecord records[TOOIE_BK_RECORDS];
    f32 pos[2][TOOIE_BK_FLOATS];                          /* BK sSkinningPosFloats */
    f32 vel[TOOIE_BK_FLOATS];                             /* BK sSkinningVelFloats */
};
_Static_assert(__builtin_offsetof(struct TooieBkFloat, frame) == 64 &&
    __builtin_offsetof(struct TooieBkFloat, suspended) == 88 &&
    __builtin_offsetof(struct TooieBkFloat, capture) == 96 &&
    __builtin_offsetof(struct TooieBkFloat, segs) == 128 &&
    __builtin_offsetof(struct TooieBkFloat, records) == 256 &&
    __builtin_offsetof(struct TooieBkFloat, pos) == 16640 &&
    sizeof(struct TooieBkFloat) == 803072u, "BK float producer layout1");
volatile struct TooieBkFloat tooie_bk_float __attribute__((section(".tooie_bk_float"), aligned(8))) = {
    .identity = { 0x00010000u, 0u, 0x00000001u, 0u, 0u, 0x00010000u, 0u, 0x00000001u,
                  0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u },
};
#define BKF tooie_bk_float
extern volatile u32 D_8012C964, D_8012C978;

/* BK recomp_reset_skinning_stack, at the A7888 frame begin. */
SI void bk_skin_frame_begin(void) {
    BKF.count = 0;
    BKF.frame += 1u;
    BKF.capture.valid = 0;
}

/* RT64 gEXSetVertexSegment; base must be the actual vertex-0 address the draw loads. */
SI GfxCommand* bk_segment(GfxCommand* cursor, u32 element, u32 enabled, u32 data, u32 base) {
    gEXSetVertexSegment(cursor, element, enabled, data, base);
    return cursor + 2;
}
SI GfxCommand* bk_segments_off(GfxCommand* cursor) {
    cursor = bk_segment(cursor, G_EX_VERTEX_POSITION, G_EX_DISABLED, 0, 0);
    return bk_segment(cursor, G_EX_VERTEX_VELOCITY, G_EX_DISABLED, 0, 0);
}
SI GfxCommand* bk_segments_on(GfxCommand* cursor, volatile struct TooieBkSegment* segment) {
    cursor = bk_segment(cursor, G_EX_VERTEX_POSITION, G_EX_ENABLED, segment->pos, segment->base);
    if (segment->vel) {
        return bk_segment(cursor, G_EX_VERTEX_VELOCITY, G_EX_ENABLED, segment->vel, segment->base);
    }
    /* Absent VELOCITY is disabled with data 0 and base 0, not the position base. */
    return bk_segment(cursor, G_EX_VERTEX_VELOCITY, G_EX_DISABLED, 0, 0);
}
/* Effective segment state at root depth `depth`: its own enabled segments (1), an explicit
 * suspension (2), or, with neither (0), the enclosing root's. */
SI volatile struct TooieBkSegment* bk_segments_effective(s32 depth) {
    for (; depth >= 0; depth--) {
        volatile struct TooieBkSegment* segment = &BKF.segs[depth];
        if (segment->enabled == 1u) return segment;
        if (segment->enabled == 2u) return 0;
    }
    return 0;
}

/* BT_POSITION 80116588-80116658: result[j] = (((x*m[0][j]) + m[3][j]) + y*m[1][j]) + z*m[2][j],
 * single precision in exactly this order; the unrounded value is published. */
SI void bk_transform(u32 point, u32 matrix, f32* out) {
    f32 x = (f32)*(volatile s16*)(point + 0u);
    f32 y = (f32)*(volatile s16*)(point + 2u);
    f32 z = (f32)*(volatile s16*)(point + 4u);
    const volatile f32* m = (const volatile f32*)matrix;
    u32 j;
    for (j = 0; j < 3u; j++) {
        f32 r = x * m[j];
        r = r + m[12u + j];
        r = r + y * m[4u + j];
        r = r + z * m[8u + j];
        out[j] = r;
    }
}

/* BT_ENTRY0 80800040-80800120 / BT_ENTRY1 808001B0-80800320 XYZ grammar. Returns 0 when the
 * supplied extents cannot cover the walk; the original integer result is then used unchanged. */
SI u32 bk_dbanim_rerun(volatile struct TooieBkCapture* capture, f32* positions, u32 vertex_count) {
    u32 deform = capture->deform, group, map, matrix, map_entries;
    s32 group_count, group_index, pose_index, point_count, normal_count, point_limit, point_index;
    s32 header0, normal_bytes;
    f32 transformed[3];
    u32 have_transformed_point;
    if (!silo_range(deform, 4u, 1u)) {
        return 0;
    }
    header0 = *(volatile s16*)(deform + 0u);
    group_count = *(volatile s16*)(deform + 2u);
    group = deform + 4u;
    for (group_index = 0; group_index < group_count; group_index++) {
        if (!silo_range(group, 6u, 1u)) {
            return 0;
        }
        pose_index = *(volatile s16*)(group + 0u);
        point_count = *(volatile s16*)(group + 2u);
        normal_count = *(volatile s16*)(group + 4u);
        /* BT_POSE ADE2C: -1 is pose+0x10; nonnegative is pose+0x50+64*index. The original has
         * no guard for other negative indices; the maintained walker refuses them. */
        if (pose_index == -1) {
            matrix = capture->pose + 0x10u;
        }
        else if (pose_index >= 0) {
            matrix = capture->pose + 0x50u + 64u * (u32)pose_index;
        }
        else {
            return 0;
        }
        if (!silo_range(matrix, 64u, 3u)) {
            return 0;
        }
        /* The position kernel is a do-while: point 0 is read even for nonpositive P. */
        point_limit = point_count > 0 ? point_count : 1;
        if (!silo_range(group + 6u, 6u * (u32)point_limit, 1u)) {
            return 0;
        }
        /* Entry0: group+6+6P+(header.s16(0)!=0 ? 4N : 0). Entry1: group+6+6P+4N always. */
        normal_bytes = 0;
        if (capture->entry || header0 != 0) {
            normal_bytes = 4 * normal_count;
        }
        map = (u32)((s32)group + 6 + 6 * point_count + normal_bytes);
        /* Scatter state: the current source point and whether its transform is already computed. */
        point_index = 0;
        have_transformed_point = 0;
        for (map_entries = 0;; map_entries++) {
            s32 map_entry;
            if (map_entries >= TOOIE_BK_MAP_LIMIT || !silo_range(map, 2u, 1u)) {
                return 0;
            }
            map_entry = *(volatile s16*)map;
            map += 2u;
            if (map_entry >= 0) {
                /* Scatter the current transformed point; repeated targets keep encounter order,
                 * so the last write wins. The source point does not advance. */
                if ((u32)map_entry >= vertex_count || point_index >= point_limit) {
                    return 0;
                }
                if (!have_transformed_point) {
                    bk_transform(group + 6u + 6u * (u32)point_index, matrix, transformed);
                    have_transformed_point = 1;
                }
                positions[(u32)map_entry * 3u + 0u] = transformed[0];
                positions[(u32)map_entry * 3u + 1u] = transformed[1];
                positions[(u32)map_entry * 3u + 2u] = transformed[2];
            }
            else if (map_entry == -1) {
                point_index += 1;
                have_transformed_point = 0;
            }
            else break;   /* < -1 terminates; the next group starts right after it */
        }
        group = map;
    }
    return 1;
}

/* @tooie BK keeps one ModelSkinningData per marker (transform_tagging.c 483-511); Tooie keys this
 * fixed table by owner sample ID. Placement in the bounded table from the multiplicative bucket:
 * the exact ID; else the first stale slot (never used, or not drawn in this or the previous
 * construction); else 0, because every slot holds a record that is current or that the next
 * construction's adjacency needs: no live owner is evicted and this draw is POSITION-only. The
 * whole table is read before a stale slot is taken, so an ID is never held twice and a record
 * survives the staleness of slots ahead of it. */
SI volatile struct TooieBkRecord* bk_record(u32 id) {
    const u32 bucket = ((id >> 8) * 2654435761u) >> 22;
    volatile struct TooieBkRecord* stale = 0;
    u32 i;
    for (i = 0; i < TOOIE_BK_RECORD_PROBE; i++) {
        volatile struct TooieBkRecord* record = &BKF.records[(bucket + i) & (TOOIE_BK_RECORDS - 1u)];
        if (record->id == id) return record;
        if (stale) continue;
        /* The first stale slot: never used, or not drawn in this or the previous construction. */
        if (!record->id) {
            stale = record;
        }
        else if (record->frame != BKF.frame && record->frame != BKF.frame - 1u) {
            stale = record;
        }
    }
    return stale;
}

/* BK recomp_apply_cpu_skinning: per-owner record, positions from the current integer XYZ,
 * the float rerun scattered over them, velocity only against the exact previous frame and
 * the same model, and never across this view's camera cut (the cut that skips the groups also
 * withholds explicit velocity; the record keeps this frame's positions so history restarts).
 * Records are keyed by the owner sample ID (a creation generation, so a new creation never
 * inherits history). Nested actor attachments get no record, and an owner whose record table
 * is full of live records gets none (counted as exhausted): positions without velocity. */
SI u32 bk_apply_skinning(volatile struct TooieBkCapture* capture, u32 model, f32** pos, f32** vel) {
    volatile struct TooieBkRecord* record = 0;      /* this owner's history record, or none */
    struct TooieBkRecord previous = {0, 0, 0, 0};   /* the record's last draw before this one */
    u32 id = BK.cur_drawn_model_transform_id;
    u32 header = capture->header;
    u32 vertex_count, vertex, i, j, start;
    f32* positions;
    f32* velocities;
    const f32* previous_positions;

    /* Outputs are cleared first: pos, then vel. */
    *pos = 0;
    *vel = 0;

    /* History: every owned draw except a nested actor attachment (an actor owner drawing another ID). */
    if (id && (BK.owner.kind != TOOIE_BK_OWNER_ACTOR || id == BK.owner.id)) {
        record = bk_record(id);
        if (!record) {
            /* Every slot holds a live record: positions without velocity. */
            bk_count(&BKF.exhausted);
        }
        else {
            /* A slot taken for a new ID starts without history. */
            if (record->id != id) {
                record->id = id;
                record->frame = 0;
                record->model = 0;
                record->start = 0;
            }
            /* Keep the previous draw's frame/model/start, then publish this draw as the latest. */
            previous.frame = record->frame;
            previous.model = record->model;
            previous.start = record->start;
            record->frame = BKF.frame;
            record->model = model;
            record->start = BKF.count;
        }
    }

    /* Each refusal below invalidates the history just published (the record's frame becomes 0). */
    if (!silo_range(header, 24u, 3u)) {
        if (record) record->frame = 0;
        return 0;
    }
    vertex_count = (u32)(*(volatile u16*)(header + 0x16u)) >> 1;     /* BT_COUNT; bit 0 is not count */
    if (!vertex_count || !silo_range(header + 24u, vertex_count * 16u, 1u) ||
        BKF.count + vertex_count * 3u > TOOIE_BK_FLOATS) {
        /* The arena is reread: only an arena too full for this draw counts as exhausted. */
        if (BKF.count + vertex_count * 3u > TOOIE_BK_FLOATS) bk_count(&BKF.exhausted);
        if (record) record->frame = 0;
        return 0;
    }

    /* This draw's span of the frame's position arena and of the velocity arena. */
    start = BKF.count;
    positions = (f32*)&BKF.pos[BKF.frame & 1u][start];
    velocities = (f32*)&BKF.vel[start];
    /* Copy unmodified positions: untouched targets keep their current integer XYZ. */
    j = 0;
    for (i = 0; i < vertex_count; i++) {
        vertex = header + 24u + i * 16u;
        positions[j++] = (f32)*(volatile s16*)(vertex + 0u);
        positions[j++] = (f32)*(volatile s16*)(vertex + 2u);
        positions[j++] = (f32)*(volatile s16*)(vertex + 4u);
    }
    /* Consume the span, aligned to two floats as BK does. A refused rerun below keeps it consumed. */
    BKF.count += vertex_count * 3u;
    if (BKF.count & 1u) BKF.count += 1u;

    /* Scatter the float rerun over the copied positions. */
    if (!bk_dbanim_rerun(capture, positions, vertex_count)) {
        /* @tooie Unlike BK's exhaustion path, a refused walk also clears the history it set. */
        bk_count(&BKF.rejected);
        if (record) record->frame = 0;
        return 0;
    }

    /* Velocity only against this owner's exact previous frame and the same model, never across this
     * view's cut or a skipped draw. */
    if (record && !BK.skip_all_interpolation && !BK.cur_drawn_model_skip_interpolation &&
        previous.frame == BKF.frame - 1u && previous.model == model) {
        previous_positions = (const f32*)&BKF.pos[(BKF.frame & 1u) ^ 1u][previous.start];
        for (j = 0; j < vertex_count * 3u; j++) {
            velocities[j] = positions[j] - previous_positions[j];
        }
        *vel = velocities;
        bk_count(&BKF.velocities);
    }
    *pos = positions;
    bk_count(&BKF.skinned);
    return 1;
}

/* The draw's own segment-1 word, re-read at root begin after every DEFA0 transport, must name
 * the original header+24 stream (RT64 masks both to physical). */
SI u32 bk_segment_is_original(volatile struct TooieBkCapture* capture) {
    u32 segment_word;
    if (!silo_range(capture->command, 8u, 7u)) return 0;
    segment_word = *(volatile u32*)(capture->command + 4u);
    return ((segment_word ^ (capture->header + 24u)) & 0x1FFFFFFFu) == 0u;
}

/* Close-free suspension: a root that publishes no floats of its own inside one that does keeps
 * foreign vertices out of the enclosing arena. */
SI GfxCommand* bk_skin_suspend(u32 depth, GfxCommand* cursor) {
    volatile struct TooieBkSegment* segment = &BKF.segs[depth];
    segment->enabled = 0;
    if (bk_segments_effective((s32)depth - 1)) {
        /* An enclosing root's floats are in effect: turn them off and mark this root suspended. */
        segment->enabled = 2;
        cursor = bk_segments_off(cursor);
    }
    return cursor;
}

#include "bk_water.inc"

/* modelRender_draw 844-867 at DF0B0 (after the original deform at DEE8C-DEF00 has run):
 * consume this DE498's capture, rerun, enable POSITION and VELOCITY with the original base.
 * Returns the advanced local cursor. */
SI GfxCommand* bk_skin_root_begin(u32 depth, u32 cursor_slot, u32 model, GfxCommand* cursor) {
    volatile struct TooieBkSegment* segment = &BKF.segs[depth];
    volatile struct TooieBkCapture* capture = &BKF.capture;
    f32* positions;
    f32* velocities;
    u32 own_capture, had_dbanim;

    /* The capture is this draw's only when its key (the invocation's cursor local) and model match.
     * It is consumed either way. */
    own_capture = capture->valid && capture->key == cursor_slot && capture->model == model;
    had_dbanim = own_capture;
    capture->valid = 0;
    /* The draw's own segment-1 word must still name the original vertex stream. */
    if (own_capture && !bk_segment_is_original(capture)) {
        bk_count(&BKF.redirected);
        own_capture = 0;
    }
    if (own_capture && bk_apply_skinning(capture, model, &positions, &velocities)) {
        /* Publish this root's own float segments; velocities may be absent (0). */
        segment->pos = (u32)positions;
        segment->vel = (u32)velocities;
        segment->base = capture->header + 24u;
        segment->enabled = 1;
        return bk_segments_on(cursor, segment);
    }
    if (!had_dbanim && bk_water_segment(cursor_slot, model, cursor, segment))
        return bk_segments_on(cursor, segment);
    /* No floats of its own: suspend any enclosing root's floats. */
    return bk_skin_suspend(depth, cursor);
}

/* modelRender_draw 936-940 at DF234 (normal) or DF238 (bit40): clear this root's float use,
 * restoring the enclosing root's segments when this root sits inside one. */
SI GfxCommand* bk_skin_root_end(u32 depth, GfxCommand* cursor) {
    volatile struct TooieBkSegment* segment = &BKF.segs[depth];
    volatile struct TooieBkSegment* outer;
    /* A root with no segment state of its own (0) emits nothing. */
    if (!segment->enabled) return cursor;
    segment->enabled = 0;
    /* Restore the enclosing root's segments as they stand now, or turn the floats off. */
    outer = bk_segments_effective((s32)depth - 1);
    if (outer) {
        return bk_segments_on(cursor, outer);
    }
    return bk_segments_off(cursor);
}
