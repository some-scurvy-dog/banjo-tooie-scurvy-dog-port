/* One original flag40 palette leaf, enclosed by the original root/camera pair. */
#define F3DEX_GBI_2
#include "silo_bridge.h"
#include "actor_palette.h"
#include "rt64_extended_gbi.h"
#define PALETTE __attribute__((noinline, section(".text.actor_palette")))
#if !defined(TOOIE_ACTOR_PALETTE) || (TOOIE_ACTOR_PALETTE != 0 && TOOIE_ACTOR_PALETTE != 1)
#error Explicit boolean TOOIE_ACTOR_PALETTE selection required
#endif
#ifndef TOOIE_HAND862
#define TOOIE_HAND862 0
#endif
#if TOOIE_HAND862 != 0 && TOOIE_HAND862 != 1
#error Explicit boolean TOOIE_HAND862 selection required
#endif
#if TOOIE_HAND862 && (!TOOIE_ACTOR_PALETTE || !TOOIE_BACKPACK621)
#error Hand862 requires the selected actor-palette 621 composition
#endif
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if TOOIE_BK_PIPELINE
#include "bk_pipeline.h"
/* P2: the resident Mtx rows camera_pools.c publishes (tooie_camera_matrix), included as player_boundary.c does. */
#define TOOIE_CAMERA_GUEST 1
#include "../camera/camera_identity.h"
#endif
#define AC SS.palette_context
#define REFUSE(reason) do { \
        SS.silo_last_reason = (reason); \
        silo_count(&SS.silo_refusals); \
        return 0; \
    } while (0)
extern u32 D_8012C820, D_8012C850[], D_8012CA18;
extern u8 D_80124740[];
extern void* D_80136E70;
void* func_80104148(s32);
void* func_80104200(s16);

#if TOOIE_BK_PIPELINE
/* L07a: this draw's BK actor owner (80101808 bk_owner_actor, kept through its own top-level DE448)
 * is current, so its type-3 list brackets bind every vertex load in the palette scope (P1/P2 static
 * facts). Any other owner state, e.g. BK scope overflow, keeps the palette's own group. */
SI u32 palette_bk_owned(void) {
    volatile struct TooieBkOwner* owner = &tooie_bk_state.owner;
    return owner->kind == TOOIE_BK_OWNER_ACTOR && owner->birth == AC.birth && owner->view == AC.view &&
        owner->phase == AC.phase && owner->id &&
        tooie_bk_state.cur_drawn_model_transform_id == owner->id;
}
#endif

/* Original immutable assets are a premise; this recognizes a finite producer,
 * not arbitrary display lists. No triangle/cache simulation or recursive calls. */
SI int palette_offset(u32 model, u32 offset, u32 bytes, u32 mask) {
    return offset <= 0x81000000u - model && silo_range(model + offset, bytes, mask);
}
SI u32 palette_leaf(u32 model, u32 poses, u32 leaves[2]) {
    u32 node = *(volatile u32*)(model + 4u);
    u32 selected = 0;
    u32 list = 0;
    u32 last_selector = 0;
    u32 ordinal, next, selector, child;
    u32 i, word, argument, op;
    u32 depth = 0;
    u32 saw_matrix = 0;
    s32 index;

    leaves[0] = leaves[1] = 0;
    for (ordinal = 0; ordinal < 2u; ++ordinal) {
        if (!palette_offset(model, node, 16u, 3u)) {
            return 0;
        }
        /* Type-12 selector node: +4 relative next, +8 child count 1, +10 selector, +12 relative child. */
        u32 node_address = model + node;
        u32 leaf_address;
        next = *(volatile u32*)(node_address + 4u);
        selector = *(volatile u16*)(node_address + 10u);
        child = *(volatile u32*)(node_address + 12u);
        if (*(volatile u32*)node_address != 12u || *(volatile u16*)(node_address + 8u) != 1u ||
            !selector || selector >= 60u || selector == last_selector ||
            D_8012C850[selector] > 1u || child < 16u || child > 0x1000000u ||
            !palette_offset(model, node + child, 12u, 3u)) {
            return 0;
        }
        last_selector = selector;
        leaves[ordinal] = node + child;
        /* The child is the type-3 leaf; its signed16 index names a display list. */
        leaf_address = model + leaves[ordinal];
        if (*(volatile u32*)leaf_address != 3u || *(volatile u32*)(leaf_address + 4u)) {
            return 0;
        }
        index = *(volatile s16*)(leaf_address + 8u);
        if (index < 0) {
            return 0;
        }
        if (D_8012C850[selector]) {
            if (selected) {
                return 0;
            }
            selected = ordinal + 1u;
            list = *(volatile u32*)(model + 12u) + 8u + (u32)index * 8u;
        }
        if (!next) {
            break;
        }
        if (next < child + 12u || next > 0x1000000u) {
            return 0;
        }
        node += next;
    }
    if (next || !selected) {
        return 0;
    }

    for (i = 0; i < 256u; ++i) {
        if (!palette_offset(model, list + i * 8u, 8u, 7u)) {
            return 0;
        }
        word = *(volatile u32*)(model + list + i * 8u);
        argument = *(volatile u32*)(model + list + i * 8u + 4u);
        op = word >> 24;
        if (op == 0xDFu) {
            /* ENDDL accepts the leaf only after a matrix load and with every matrix popped. */
            if (word == 0xDF000000u && !argument && !depth && saw_matrix) {
                return selected;
            }
            return 0;
        }
        if (op == 0xDAu) {
            if (word != 0xDA380002u || (argument >> 24) != 5u ||
                (argument & 63u) || (argument & 0xFFFFFFu) >= poses * 64u || depth >= 31u) {
                return 0;
            }
            ++depth;
            saw_matrix = 1;
        } else if (op == 0xD8u) {
            if (word != 0xD8380002u || !argument || (argument & 63u) || argument / 64u > depth) {
                return 0;
            }
            depth -= argument / 64u;
        } else if (op == 0x01u) {
            if (!saw_matrix || !depth || (argument >> 24) != 1u) {
                return 0;
            }
        } else if (op == 0xDEu) {
            if (word != 0xDE000000u || !(argument == 0x03000040u || argument == 0x07000000u)) {
                return 0;
            }
        } else if (!(op == 0x05u || op == 0x06u || op == 0xD7u || op == 0xD9u ||
            op == 0xE2u || op == 0xE3u || op == 0xE6u || op == 0xE7u || op == 0xF0u ||
            op == 0xF2u || op == 0xF3u || op == 0xF5u || op == 0xFCu || op == 0xFDu)) {
            return 0;
        }
    }
    return 0;
}

/* Original actor4A8 resources80C..813: finite type3[/type12/type3] grammar.
 * Palette state can cross ENDDL boundaries; every alternative preserves the
 * incoming stack and the final list closes it. No recursive guest parsing. */
SI u32 select4a8_list(u32 model, u32 node, u32 poses, u32 floor, u32* depth, u32* budget, u32* matrices) {
    u32 list, i, word, argument, op;
    s32 index;

    if (!palette_offset(model, node, 12u, 3u) || *(volatile u32*)(model + node) != 3u) {
        return 0;
    }
    index = *(volatile s16*)(model + node + 8u);
    if (index < 0) {
        return 0;
    }
    list = *(volatile u32*)(model + 12u) + 8u + (u32)index * 8u;
    if (list < *(volatile u32*)(model + 12u)) {
        return 0;
    }
    /* Each command spends one unit of the caller's budget, shared by every list of the leaf. */
    for (i = 0; i < 256u && *budget; ++i) {
        --*budget;
        if (!palette_offset(model, list, 8u, 7u)) {
            return 0;
        }
        word = *(volatile u32*)(model + list);
        argument = *(volatile u32*)(model + list + 4u);
        op = word >> 24;
        if (op == 0xDFu) {
            if (word == 0xDF000000u && !argument) {
                return 1;
            }
            return 0;
        }
        if (op == 0xDAu) {
            if (word != 0xDA380002u || (argument >> 24) != 5u || (argument & 63u) ||
                (argument & 0xFFFFFFu) >= poses * 64u || *depth >= 31u) {
                return 0;
            }
            ++*depth;
            ++*matrices;
        } else if (op == 0xD8u) {
            /* A pop may not take the depth below this list's floor. */
            if (word != 0xD8380002u || !argument || (argument & 63u) || argument / 64u > *depth - floor) {
                return 0;
            }
            *depth -= argument / 64u;
        } else if (op == 0x01u) {
            if (!*depth || (argument >> 24) != 1u) {
                return 0;
            }
        } else if (op == 0xDEu) {
            if (word != 0xDE000000u || argument != 0x03000010u) {
                return 0;
            }
        } else if (!(op == 0x05u || op == 0x06u || op == 0xD7u || op == 0xD9u ||
            op == 0xE2u || op == 0xE3u || op == 0xE6u || op == 0xE7u || op == 0xF0u ||
            op == 0xF2u || op == 0xF3u || op == 0xF5u || op == 0xFCu || op == 0xFDu)) {
            return 0;
        }
        list += 8u;
    }
    return 0;
}
SI u32 select4a8_leaf(u32 model, u32 poses, u32 leaves[2]) {
    u32 root = *(volatile u32*)(model + 4u);
    u32 selection, count, control, children_offset, tail, i;
    u32 depth = 0;
    u32 budget = 512u;
    u32 matrices = 0;
    u32 base_depth, root_next, selection_next;

    /* Root type-3 node with list index 0; its list must load at least one matrix. */
    if (!palette_offset(model, root, 12u, 3u) || *(volatile u32*)(model + root) != 3u ||
        *(volatile s16*)(model + root + 8u)) {
        return 0;
    }
    root_next = *(volatile u32*)(model + root + 4u);
    if (!select4a8_list(model, root, poses, 0u, &depth, &budget, &matrices) || !matrices) {
        return 0;
    }
    leaves[0] = root;
    leaves[1] = 0;
    /* Resources above 80E other than 812: the root list alone, closing its own stack. */
    if (D_8012CA18 != 0x812u && D_8012CA18 > 0x80Eu) {
        if (!root_next && !depth) {
            return 1;
        }
        return 0;
    }
    /* 80C..80E and 812: the root leaves matrices pushed for one type-12 selection node,
     * its 2 or 4 type-3 children and a type-3 tail that closes the stack. */
    if (root_next != 16u || !depth) {
        return 0;
    }
    selection = root + 16u;
    count = D_8012CA18 == 0x812u ? 4u : 2u;
    control = D_8012CA18 == 0x812u ? 3u : D_8012CA18 - 0x80Bu;
    children_offset = (12u + count * 4u + 7u) & ~7u;
    selection_next = children_offset + count * 16u;
    if (!palette_offset(model, selection, selection_next + 12u, 3u) ||
        *(volatile u32*)(model + selection) != 12u ||
        *(volatile u32*)(model + selection + 4u) != selection_next ||
        *(volatile s16*)(model + selection + 8u) != (s32)count ||
        *(volatile s16*)(model + selection + 10u) != (s32)control) {
        return 0;
    }
    /* Every child starts from and returns to the same depth, spending the one shared budget. */
    base_depth = depth;
    for (i = 0; i < count; ++i) {
        u32 child = selection + children_offset + i * 16u;
        if (*(volatile u32*)(model + selection + 12u + i * 4u) != children_offset + i * 16u ||
            *(volatile u32*)(model + child) != 3u || *(volatile u32*)(model + child + 4u)) {
            return 0;
        }
        depth = base_depth;
        if (!select4a8_list(model, child, poses, base_depth, &depth, &budget, &matrices) ||
            depth != base_depth) {
            return 0;
        }
    }
    tail = selection + selection_next;
    depth = base_depth;
    if (*(volatile u32*)(model + tail) != 3u || *(volatile u32*)(model + tail + 4u) ||
        !select4a8_list(model, tail, poses, 0u, &depth, &budget, &matrices) || depth) {
        return 0;
    }
    /* Existing renewal-only word, never dereferenced: retain the exact selector
     * so changed positive-index/negative-bitmap topology receives a fresh ID. */
    leaves[1] = D_8012C850[control];
    return 1;
}

/* actor4A8 callback 80801D74 owns its pose via descriptor+0x10: nonzero publishes AE080(handle)
 * to C968 through DF72C; zero leaves C968 to DE498. Returns the renewal-only key for the pose AE598
 * will consume, or 0: the joined direct pointer, or for shared scratch C840 the current C824 input
 * class 1/2. Keys never name C840's address and do not prove which producer ran. AE080 is unchecked;
 * source allocates handles 1..249 (8001B668), so other handles refuse before the call. */
SI u32 select4a8_pose_key(u32 pose) {
    return actor_pose_key(AC.descriptor, pose);
}

#if TOOIE_HAND862
/* Selected file-select hand (selector 862) only, under the original loader/nonmutation premise.
 * The produced 7076-byte header-0x40 model is type10 -> type10 -> type3 with one DD024 leaf list at
 * 264. Its 234 commands load segment-5 matrices 0..13 in order, balance 14 single pops (depth <= 5),
 * load 33 segment-1 vertex spans in [2392,7016) only under a pushed matrix, and call only the
 * state-only segment-3 prefixes 0x0 (ordinals 14, 218) and 0x20 (ordinal 205). Checked live on every
 * draw like palette_leaf; no hash, cache or layout. Triangle references are not simulated. */
#define HAND862_MODEL_BYTES 7076u
#define HAND862_GEOMETRY 7016u
#define HAND862_DL_SECTION 256u
#define HAND862_LIST 264u
#define HAND862_VERTEX 2368u
#define HAND862_VTX_BEGIN 2392u
#define HAND862_ANIMATION 2136u
#define HAND862_POSES 14u
#define HAND862_COMMANDS 234u
#define HAND862_VERTEX_LOADS 33u
_Static_assert(HAND862_COMMANDS <= 256u && HAND862_LIST == HAND862_DL_SECTION + 8u &&
    HAND862_LIST + HAND862_COMMANDS * 8u == HAND862_ANIMATION &&
    HAND862_VTX_BEGIN == HAND862_VERTEX + 0x18u &&
    HAND862_GEOMETRY + 2u * 24u + 12u == HAND862_MODEL_BYTES, "hand862 closed source extents");
SI u32 hand862_list(u32 model) {
    u32 i, word, argument, op, vertex_count, vertex_end, offset;
    u32 depth = 0;
    u32 matrices = 0;
    u32 pops = 0;
    u32 vertices = 0;
    u32 command = model + HAND862_LIST;

    for (i = 0; i < HAND862_COMMANDS; ++i, command += 8u) {
        word = *(volatile u32*)command;
        argument = *(volatile u32*)(command + 4u);
        op = word >> 24;
        if (i == HAND862_COMMANDS - 1u) {
            /* The final command is ENDDL, after every matrix, pop and vertex load. */
            if (word == 0xDF000000u && !argument && !depth && matrices == HAND862_POSES &&
                pops == HAND862_POSES && vertices == HAND862_VERTEX_LOADS) {
                return 1;
            }
            return 0;
        }
        if (i == 14u || i == 205u || i == 218u) {
            if (word != 0xDE000000u || argument != (i == 205u ? 0x03000020u : 0x03000000u)) {
                return 0;
            }
        } else if (op == 0xDAu) {
            if (word != 0xDA380002u || argument != 0x05000000u + matrices * 64u ||
                matrices >= HAND862_POSES || depth >= 5u) {
                return 0;
            }
            ++matrices;
            ++depth;
        } else if (op == 0xD8u) {
            if (word != 0xD8380002u || argument != 64u || !depth) {
                return 0;
            }
            --depth;
            ++pops;
        } else if (op == 0x01u) {
            /* F3DEX2 G_VTX: count n in bits 12..19, end v0+n in bits 1..7, all other operand bits zero. */
            vertex_count = (word >> 12) & 0xFFu;
            vertex_end = (word >> 1) & 0x7Fu;
            offset = argument & 0xFFFFFFu;
            if ((word & 0x00F00F01u) || (argument >> 24) != 1u || !vertex_count || vertex_count > 32u ||
                vertex_end < vertex_count || vertex_end > 32u || (offset & 15u) ||
                offset + vertex_count * 16u > HAND862_GEOMETRY - HAND862_VTX_BEGIN || !depth ||
                vertices >= HAND862_VERTEX_LOADS) {
                return 0;
            }
            ++vertices;
        } else if (!(op == 0x05u || op == 0x06u || op == 0xD7u || op == 0xD9u ||
            op == 0xE2u || op == 0xE3u || op == 0xE6u || op == 0xE7u || op == 0xF0u ||
            op == 0xF2u || op == 0xF3u || op == 0xF5u || op == 0xFCu || op == 0xFDu)) {
            return 0;
        }
    }
    return 0;
}
/* Returns 0 when admissible (REENTRY is never produced here), otherwise an existing reason. */
SI u32 hand862_check(u32 model, u32* source_out, u32* controller_out) {
    u32 info, table, mode, list, pose, pool, controller, input;
    s32 handle, stride, capacity;

    /* Every other compound-OVERRIDE operand; only the stored callback differs by design. */
    if (*(volatile u32*)(model + 0x28u) || D_8012C820 || D_8012C838 || D_8012CEC4 ||
        D_8012C948[14] || D_8012C948[26] || D_8012C948[28]) {
        return TOOIE_BRIDGE_OVERRIDE;
    }
    /* The pure hand ActorInfo getter: packed actor 4AB and resource 862; no static or slot pin. */
    info = (u32)func_80100368((Actor*)AC.actor);
    if (!silo_range(info, 8u, 3u) || *(volatile u32*)info != 0x015804ABu ||
        *(volatile u32*)(info + 4u) != 0x08620001u) {
        return TOOIE_BRIDGE_BIRTH;
    }
    if (!silo_range(model, HAND862_MODEL_BYTES, 7u) ||
        *(volatile u32*)(model + 4u) != HAND862_GEOMETRY ||
        *(volatile u32*)(model + 0xCu) != HAND862_DL_SECTION ||
        *(volatile u32*)(model + 0x10u) != HAND862_VERTEX ||
        *(volatile u32*)(model + 0x18u) != HAND862_ANIMATION ||
        *(volatile u32*)(model + 0x2Cu) ||
        *(volatile s16*)(model + HAND862_ANIMATION + 4u) != (s16)HAND862_POSES ||
        D_8012C948[6] != model + HAND862_DL_SECTION ||
        D_8012C948[7] != model + HAND862_VERTEX) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    /* Decoded node fields only: type, relative next and the type3 list index. */
    if (*(volatile u32*)(model + HAND862_GEOMETRY) != 10u ||
        *(volatile u32*)(model + HAND862_GEOMETRY + 4u) != 24u ||
        *(volatile u32*)(model + HAND862_GEOMETRY + 24u) != 10u ||
        *(volatile u32*)(model + HAND862_GEOMETRY + 28u) != 24u ||
        *(volatile u32*)(model + HAND862_GEOMETRY + 48u) != 3u ||
        *(volatile u32*)(model + HAND862_GEOMETRY + 52u) ||
        *(volatile s16*)(model + HAND862_GEOMETRY + 56u)) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    table = D_8012CF8C;
    if (!silo_range(table, 13u * 4u, 3u) || table != *(volatile u32*)0x80123198u ||
        *(volatile u32*)(table + 3u * 4u) != 0x800DD024u ||
        *(volatile u32*)(table + 10u * 4u) != 0x800DD410u) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    /* Current segment-3 binding table entry; both called prefixes are SETOTHERMODE_L then ENDDL. */
    mode = D_8012C948[56];
    if (mode > 4u) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    list = *(volatile u32*)(0x80122DC8u + mode * 8u + (D_8012C948[23] == 255u ? 0u : 4u));
    if (!silo_range(list, 0x30u, 7u) || !silo_shared(list, 0xE2u) || !silo_shared(list + 0x20u, 0xE2u)) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    /* Draw-owned C968 is converted by original AE598 after this seam. Handle zero and C840 equality
     * restrict the analyzed layout; neither proves producer provenance nor actor/storage identity. */
    if (*(volatile s16*)(AC.descriptor + 0x10u)) {
        return TOOIE_BRIDGE_ANIMATION;
    }
    pose = (u32)D_8012C968;
    if (pose != *(volatile u32*)&D_8012C840 || !silo_range(pose, 0x50u, 3u) ||
        *(volatile u32*)pose != HAND862_POSES || *(volatile u32*)(pose + 4u) < HAND862_POSES ||
        !silo_finite(pose + 0x10u, (HAND862_POSES + 1u) * 16u) || !silo_finite((u32)D_8012CE58, 16u)) {
        return TOOIE_BRIDGE_ANIMATION;
    }
    /* Current input class is an opaque renewal key, not proof which construction branch ran.
     * The original null-controller scope requires zero input; positive handles retain pool checks. */
    input = *(volatile u32*)&D_8012C824;
    handle = *(volatile s16*)(AC.actor + 0x8Cu);
    controller = 0;
    if (handle) {
        pool = (u32)D_80136E70;
        if (!silo_range(pool, 4u, 3u)) {
            return TOOIE_BRIDGE_ANIMATION;
        }
        stride = *(volatile s16*)pool;
        capacity = *(volatile s16*)(pool + 2u);
        if (stride < 0x30 || capacity <= 1 || !silo_range(pool, 4u + (u32)stride * (u32)capacity, 3u) ||
            handle <= 0 || handle >= capacity) {
            return TOOIE_BRIDGE_ANIMATION;
        }
        controller = (u32)func_80104200((s16)handle);
        if (controller != pool + 4u + (u32)handle * (u32)stride || !silo_range(controller, 0x30u, 3u)) {
            return TOOIE_BRIDGE_ANIMATION;
        }
    } else if (input) {
        return TOOIE_BRIDGE_ANIMATION;
    }
    if (!hand862_list(model)) {
        return TOOIE_BRIDGE_MODEL_DATA;
    }
    if (input) {
        *source_out = 2u;
    } else {
        *source_out = 1u;
    }
    *controller_out = controller;
    return 0;
}

#endif
PALETTE u32 tooie_actor_palette_begin(struct TooieRenderBuffers* buffers,
    u32* local_gfx_cursor, u32 model, u32 camera_id) {
    u32 base, current, matrix_base, matrix_cursor, matrix_bytes, pose, poses, controller=0, class_slot, actor_data;
    u32 i, role, leaves[2], renew, view_phase_bit, view_bit, mode, static_list, controller_pool, select_props=0;
    s32 pose_handle, controller_handle, stride, capacity, matrix_index;
    volatile struct TooieActorPaletteSlot* palette_slot;

    /* Draws outside this actor's open capture keep the original stream and counters. */
    if (!AC.actor || AC.admitted || SS.silo_depth != 1u || AC.buffers != (u32)buffers)
        return 0;
    silo_count(&SS.silo_calls);
    silo_epoch();
    if (!SS.epoch || SS.epoch == 0xFFFFFFFFu || AC.epoch != SS.epoch)
        REFUSE(TOOIE_BRIDGE_EPOCH);
    if (SS.poisoned || SS.active)
        REFUSE(TOOIE_BRIDGE_POISONED);
    if (!actor_binding(AC.actor, AC.descriptor, AC.slot, AC.birth, AC.pair))
        REFUSE(TOOIE_BRIDGE_BIRTH);
    if (AC.view > 3u || !camera_id)
        REFUSE(TOOIE_BRIDGE_VIEW);
    if (!(AC.phase == 0u || AC.phase == 1u || AC.phase == 2u || AC.phase == 5u || AC.phase == 6u))
        REFUSE(TOOIE_BRIDGE_PHASE);
    if ((u32)buffers != 0x80127658u || D_8007BEDA < 0 || D_8007BEDA > 1 ||
        D_8007BCE8[0] || D_8007BCE8[1] || D_8007BCF0[0] || D_8007BCF0[1])
        REFUSE(TOOIE_BRIDGE_POOL);
    if (!silo_range((u32)local_gfx_cursor, 4u, 3u))
        REFUSE(TOOIE_BRIDGE_RANGE);
    base = D_8007BCD0[D_8007BEDA];
    current = *local_gfx_cursor;
    if (!silo_range(base, TOOIE_BRIDGE_LOWER_LIST_BYTES, 7u) || current < base ||
        current > base + TOOIE_BRIDGE_LOWER_LIST_BYTES || (current & 7u))
        REFUSE(TOOIE_BRIDGE_RANGE);
    if (current < SS.last_end) {
        SS.poisoned = 1;
        silo_count(&SS.poison_count);
        REFUSE(TOOIE_BRIDGE_CURSOR_DROP);
    }
#if TOOIE_HAND862
    /* Silent family discriminator; calls were already counted once above. */
    if (D_8012C948[24] == 0x801015D0u && D_8012C948[25] == AC.actor && D_8012CA18 == 0x862u &&
        silo_range(model, 0x40u, 7u) && *(volatile u16*)(model + 10u) == 0x40u) {
        /* Hand pose is the opaque input-class key 1/2; actual C968 remains untouched. */
        u32 hand_reason = hand862_check(model, &pose, &controller);
        if (hand_reason)
            REFUSE(hand_reason);
        poses = HAND862_POSES;
        role = 1u;
        leaves[0] = HAND862_LIST;
        leaves[1] = 0;
        /* Join the shared capacity and renewal section; the ordinary actor checks do not run. */
        goto hand862_admit;
    }
#endif

    if (!silo_range(model, 0x40u, 7u) || *(volatile u16*)(model + 10u) != 0x40u ||
        *(volatile u32*)(model + 0x28u) || D_8012C820 || D_8012C838 || D_8012CEC4 ||
        D_8012C948[14] || D_8012C948[26] || D_8012C948[28] ||
        D_8012C948[24] != 0x801017D0u || D_8012C948[25] != AC.actor)
        REFUSE(TOOIE_BRIDGE_OVERRIDE);
    if (!palette_offset(model, *(volatile u32*)(model + 12u), 8u, 7u) ||
        D_8012C948[6] != model + *(volatile u32*)(model + 12u) ||
        !palette_offset(model, *(volatile u32*)(model + 16u), 24u, 3u) ||
        D_8012C948[7] != model + *(volatile u32*)(model + 16u))
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    if (!silo_range(D_8012CF8C, 13u * 4u, 3u) || D_8012CF8C != *(volatile u32*)0x80123198u ||
        *(volatile u32*)(D_8012CF8C + 3u * 4u) != 0x800DD024u ||
        *(volatile u32*)(D_8012CF8C + 12u * 4u) != 0x800DD56Cu)
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    actor_data = (u32)func_80100368((Actor*)AC.actor);
    if (!silo_range(actor_data, 0x3Cu, 3u) || *(volatile u32*)(actor_data + 0x38u) != 0x80107C2Cu)
        REFUSE(TOOIE_BRIDGE_BIRTH);
    /* Actor 4A8 drawing one of resources 80C..813 takes the select-props route. */
    select_props = *(volatile u32*)actor_data == 0x015804A8u &&
        D_8012CA18 >= 0x80Cu && D_8012CA18 <= 0x813u;

    pose = (u32)D_8012C968;
    if (!silo_range(pose, 0x50u, 3u))
        REFUSE(TOOIE_BRIDGE_ANIMATION);
    poses = *(volatile u32*)pose;
    if (!poses || poses > 32u || *(volatile u32*)(pose + 4u) < poses ||
        !silo_finite(pose + 0x10u, (poses + 1u) * 16u) || !silo_finite((u32)D_8012CE58, 16u))
        REFUSE(TOOIE_BRIDGE_ANIMATION);
    if (select_props) {
        /* Actor-owned pose; no class-registry join and no controller key on this route. */
        pose = select4a8_pose_key(pose);
        if (!pose)
            REFUSE(TOOIE_BRIDGE_ANIMATION);
    } else {
        controller_pool = (u32)D_80136E70;
        if (!silo_range(controller_pool, 4u, 3u))
            REFUSE(TOOIE_BRIDGE_ANIMATION);
        stride = *(volatile s16*)controller_pool;
        capacity = *(volatile s16*)(controller_pool + 2u);
        if (stride < 0x30 || capacity <= 1 ||
            !silo_range(controller_pool, 4u + (u32)stride * (u32)capacity, 3u))
            REFUSE(TOOIE_BRIDGE_ANIMATION);
        /* One registry class whose pose handle resolves to this pose supplies the controller;
         * a second match refuses. */
        for (i = 0; i < 11u; ++i) {
            class_slot = (u32)func_80104148((s32)i);
            if (!silo_range(class_slot, 20u, 3u))
                REFUSE(TOOIE_BRIDGE_ANIMATION);
            if (!*(volatile u8*)(class_slot + 4u) || *(volatile u8*)(class_slot + 5u) != 1u ||
                (*(volatile u16*)(D_80124740 + i * 8u + 4u) & 3u))
                continue;
            pose_handle = *(volatile s16*)class_slot;
            if (pose_handle <= 0 || pose_handle >= 250 ||
                (u32)func_800AE080((s16)pose_handle) != pose)
                continue;
            controller_handle = *(volatile s16*)(class_slot + 2u);
            if (controller || controller_handle <= 0 || controller_handle >= capacity)
                REFUSE(TOOIE_BRIDGE_ANIMATION);
            controller = (u32)func_80104200((s16)controller_handle);
            if (controller != controller_pool + 4u + (u32)controller_handle * (u32)stride ||
                !silo_range(controller, 0x30u, 3u))
                REFUSE(TOOIE_BRIDGE_ANIMATION);
        }
        if (!controller)
            REFUSE(TOOIE_BRIDGE_ANIMATION);
    }

    if (select_props)
        role = select4a8_leaf(model, poses, leaves);
    else
        role = palette_leaf(model, poses, leaves);
    if (!role)
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    /* DE498 binds segment3 from this original table; E7FF8 owns segment7.
     * Both possible culling lists and the selected material list must terminate. */
    mode = D_8012C948[56];
    if (mode > 4u)
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    static_list = *(volatile u32*)(0x80122DC8u + mode * 8u + (D_8012C948[23] == 255u ? 0u : 4u));
    if (!silo_range(static_list, 0x50u, 7u) || !silo_shared(static_list + 0x40u, 0xE2u) ||
        !silo_shared(0x80123418u, 0xD9u) || !silo_shared(0x80123428u, 0xD9u) ||
        (select_props && !silo_shared(static_list + 0x10u, 0xE2u)))
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
#if TOOIE_HAND862
hand862_admit:
#endif
    /* P2: the current buffer's published Mtx base, read once with one bounded index. On the BK path, a base that is this
     * index's resident tooie_camera_matrix row (camera_pools.c publishes row i into D_8007BCD8[i]) gets that row's real
     * extent; any other base keeps the original 0x12C00 allowance. All offsets are relative to the published base. */
    matrix_index = D_8007BEDA;
    if (matrix_index < 0 || matrix_index > 1)
        REFUSE(TOOIE_BRIDGE_POOL);
    matrix_base = D_8007BCD8[matrix_index];
    matrix_cursor = (u32)buffers->mtx;
    matrix_bytes = 0x12C00u;
#if TOOIE_BK_PIPELINE
    if (matrix_base == (u32)&tooie_camera_matrix[matrix_index][0])
        matrix_bytes = sizeof tooie_camera_matrix[matrix_index];
#endif
    if (!silo_range(matrix_base, matrix_bytes, 7u) || matrix_cursor < matrix_base ||
        matrix_cursor - matrix_base > matrix_bytes || ((matrix_cursor - matrix_base) & 63u) ||
        matrix_bytes - (matrix_cursor - matrix_base) < (poses + 2u) * 64u ||
        SS.extra_bytes > 6368u || base + TOOIE_BRIDGE_LOWER_LIST_BYTES - current < 96u)
        REFUSE(TOOIE_BRIDGE_CAPACITY);

    palette_slot = &SS.palette[AC.slot];
    renew = !(palette_slot->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID) ||
        palette_slot->birth != AC.birth || palette_slot->pair != AC.pair ||
        palette_slot->flags != TOOIE_BRIDGE_PALETTE_ROUTE || palette_slot->model != model ||
        palette_slot->controller != controller || palette_slot->pose != pose ||
        palette_slot->effective_selector != D_8012CA18 ||
        palette_slot->leaf_offset[0] != leaves[0] || palette_slot->leaf_offset[1] != leaves[1];
    view_phase_bit = 1u << (AC.view * 7u + AC.phase);
    /* Once this owner was admitted in the epoch, changed topology/identity
     * refuses across every view/phase; renewal must not erase seen/cut history. */
    if (select_props && (palette_slot->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID) &&
        palette_slot->flags == TOOIE_BRIDGE_PALETTE_ROUTE && palette_slot->birth == AC.birth &&
        palette_slot->pair == AC.pair && palette_slot->stamp == SS.epoch &&
        (renew || (palette_slot->leaf0_seen & view_phase_bit)))
        REFUSE(TOOIE_BRIDGE_DUPLICATE);
    view_bit = 1u << AC.view;
    if (!renew) {
        /* Retained record: start this epoch's history, then account this view's camera. */
        if (palette_slot->stamp != SS.epoch) {
            palette_slot->stamp = SS.epoch;
            palette_slot->leaf0_seen = palette_slot->leaf1_seen = 0;
            palette_slot->camera_cut_views = 0;
        }
        if (palette_slot->camera_id[AC.view] && palette_slot->camera_id[AC.view] != camera_id)
            palette_slot->camera_cut_views |= view_bit;
        palette_slot->camera_id[AC.view] = camera_id;
        if (palette_slot->camera_cut_views & view_bit)
            REFUSE(TOOIE_BRIDGE_VIEW);
        if (role == 1u) {
            if (palette_slot->leaf0_seen & view_phase_bit)
                REFUSE(TOOIE_BRIDGE_DUPLICATE);
        } else if (palette_slot->leaf1_seen & view_phase_bit) {
            REFUSE(TOOIE_BRIDGE_DUPLICATE);
        }
    }
    if (renew) {
        /* New or changed identity: retire the slot's union record and publish a fresh block. */
        if (SS.next_block >= TOOIE_BRIDGE_BLOCK_COUNT)
            REFUSE(TOOIE_BRIDGE_BLOCKS);
        silo_retire(&SS.silo[AC.slot]);
        palette_slot->birth = AC.birth;
        palette_slot->pair = AC.pair;
        palette_slot->model = model;
        palette_slot->controller = controller;
        palette_slot->flags = TOOIE_BRIDGE_PALETTE_ROUTE;
        palette_slot->pose = pose;
        palette_slot->effective_selector = D_8012CA18;
        palette_slot->leaf_offset[0] = leaves[0];
        palette_slot->leaf_offset[1] = leaves[1];
        palette_slot->stamp = SS.epoch;
        palette_slot->leaf0_seen = palette_slot->leaf1_seen = palette_slot->camera_cut_views = 0;
        for (i = 0; i < 4u; ++i)
            palette_slot->camera_id[i] = 0;
        palette_slot->camera_id[AC.view] = camera_id;
        palette_slot->block_and_valid = SS.next_block | TOOIE_BRIDGE_BLOCK_VALID;
        ++SS.next_block;
        ++SS.silo_valid_count;
    }
    if (role == 1u)
        palette_slot->leaf0_seen |= view_phase_bit;
    else
        palette_slot->leaf1_seen |= view_phase_bit;

    AC.idbase = TOOIE_BRIDGE_ID_BASE + (palette_slot->block_and_valid & 0x7FFFFu) * 512u;
    AC.gfx_base = base;
    AC.pool_index = (u32)D_8007BEDA;
    AC.gfx_begin = current;
    AC.leaf_role = role;
    AC.admitted = TOOIE_BRIDGE_PALETTE_ADMITTED;
    AC.open_group = 1u;
#if TOOIE_BK_PIPELINE
    /* @recomp L07a: the matched BK actor owns the list brackets, including Hand862. Original
       vector-cache writes (C844 + 12*s16(node+8) + 4) stay within their original objects, under
       the same loader/nonmutation premise as the admitted model. No extra corruption guard.
       Keep the projection ID and binding tripwire; unmatched BK ownership keeps the group. */
    if (palette_bk_owned()) {
        AC.open_group = 2u;
        SS.active = 1;
        silo_count(&SS.silo_admissions);
        return AC.idbase + AC.view * 128u + AC.phase * 16u;
    }
#endif
    SS.extra_bytes += 32u;
    if (SS.extra_bytes > SS.extra_highwater)
        SS.extra_highwater = SS.extra_bytes;
    SS.active = 1;
    GfxCommand* cursor = (GfxCommand*)current;
    gEXEnable(cursor);
    gEXMatrixGroup(cursor + 1, AC.idbase + AC.view * 128u + AC.phase * 16u + role,
        G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO,
        G_EX_ORDER_LINEAR, G_EX_EDIT_NONE, G_EX_ASPECT_AUTO,
        G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
    *local_gfx_cursor = (u32)(cursor + 3);
    silo_count(&SS.silo_admissions);
    return AC.idbase + AC.view * 128u + AC.phase * 16u;
}

#if TOOIE_ACTOR_PALETTE
#if !TOOIE_BK_PIPELINE
/* L06b-7: the CPU-root route's only transport is the BK-off DEFA0 hook; the BK image builds no CPU root.
 * L06b-8: nor the feather helper: BK's func_800DD024 takes the BK list node instead (camera_hook_leaves.c). */
/* Immutable 065E's fifteen unconditional type17 lists inherit one root WORLD.
 * Original C964 input stability until parsing remains the baseline premise. */
PALETTE u32 tooie_actor_cpu_root_begin(struct TooieRenderBuffers* b,
    u32* local_gfx_cursor, u32 model, u32 camera_id) {
    u32 base, current, actor_data, renew, seen, view_bit, i;
    u32 title=0, key=0, route=TOOIE_BRIDGE_CPU_ROOT_ROUTE;
#if TOOIE_NPC665
    title=D_8012C948[24]==0x801017D0u && AC.pair==0x065E0000u;
#endif
    volatile struct TooieActorPaletteSlot* e;
    GfxCommand* cursor;

    /* Nonclass draws preserve both the original stream and existing counters. */
    if (!AC.actor || AC.admitted || SS.silo_depth != 1u || AC.buffers != (u32)b ||
        (D_8012C948[24] != 0x801015D0u && !title) || D_8012CA18 != 0x65Eu ||
        !silo_range(model, 14952u, 7u) || *(volatile u16*)(model + 10u) != 0u)
        return 0;
    silo_count(&SS.silo_calls);
    silo_epoch();
    if (!SS.epoch || SS.epoch == 0xFFFFFFFFu || AC.epoch != SS.epoch)
        REFUSE(TOOIE_BRIDGE_EPOCH);
    if (SS.poisoned || SS.active) REFUSE(TOOIE_BRIDGE_POISONED);
    if (!actor_binding(AC.actor, AC.descriptor, AC.slot, AC.birth, AC.pair))
        REFUSE(TOOIE_BRIDGE_BIRTH);
    if (AC.view > 3u || !camera_id) REFUSE(TOOIE_BRIDGE_VIEW);
    if (!(AC.phase == 0u || AC.phase == 1u || AC.phase == 2u ||
        AC.phase == 5u || AC.phase == 6u)) REFUSE(TOOIE_BRIDGE_PHASE);
    if ((u32)b != 0x80127658u || D_8007BEDA < 0 || D_8007BEDA > 1 ||
        D_8007BCE8[0] || D_8007BCE8[1] || D_8007BCF0[0] || D_8007BCF0[1])
        REFUSE(TOOIE_BRIDGE_POOL);
    if (!silo_range((u32)local_gfx_cursor, 4u, 3u)) REFUSE(TOOIE_BRIDGE_RANGE);
    base = D_8007BCD0[D_8007BEDA];
    current = *local_gfx_cursor;
    if (!silo_range(base, TOOIE_BRIDGE_LOWER_LIST_BYTES, 7u) || current < base ||
        current > base + TOOIE_BRIDGE_LOWER_LIST_BYTES || (current & 7u)) REFUSE(TOOIE_BRIDGE_RANGE);
    if (current < SS.last_end) {
        SS.poisoned = 1;
        silo_count(&SS.poison_count);
        REFUSE(TOOIE_BRIDGE_CURSOR_DROP);
    }
    /* 3024 decimal is 0xBD0. Do not use the review's hexadecimal typo. */
    if (*(volatile u32*)(model + 4u) != 14712u ||
        *(volatile u32*)(model + 12u) != 424u ||
        *(volatile u32*)(model + 0x18u) != 6936u ||
        *(volatile u32*)(model + 0x28u) != 0xBD0u ||
        *(volatile s16*)(model + 6940u) != 19 || D_8012C948[56] > 3u ||
        D_8012C820 || D_8012C838 || D_8012CEC4 || D_8012C948[14] ||
        D_8012C948[26] || D_8012C948[28] || D_8012C948[25] != AC.actor ||
        D_8012C948[6] != model + 424u) REFUSE(TOOIE_BRIDGE_OVERRIDE);
    if (!silo_range(D_8012CF8C, 18u * 4u, 3u) ||
        D_8012CF8C != *(volatile u32*)0x80123198u ||
        *(volatile u32*)(D_8012CF8C + 17u * 4u) != 0x800DD65Cu)
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    actor_data = (u32)func_80100368((Actor*)AC.actor);
    if (!silo_range(actor_data, 0x3Cu, 3u) ||
        *(volatile u32*)(actor_data + 0x38u) != 0x80107C2Cu)
        REFUSE(TOOIE_BRIDGE_BIRTH);
#if TOOIE_NPC665
    if (title) {
        u32 private_data;
        u32 pose = (u32)D_8012C968;
        u32 matrix_base = D_8007BCD8[D_8007BEDA];
        u32 matrix_cursor = (u32)b->mtx;
        u32 vertex_offset = *(volatile u32*)(model + 16u);
        s32 handle = *(volatile s16*)(AC.actor + 0x86u);

        if (!title53_owner(AC.actor, AC.pair, actor_data))
            REFUSE(TOOIE_BRIDGE_BIRTH);
        if (handle < 1 || handle >= 250)
            REFUSE(TOOIE_BRIDGE_ANIMATION);
        private_data = (u32)func_80100094((Actor*)AC.actor, 2u);
        if (!silo_range(private_data, 0x10Cu, 3u) || *(volatile s16*)(private_data + 0xC6u))
            REFUSE(TOOIE_BRIDGE_OVERRIDE);
        if ((u32)func_800A89F8() != AC.view)
            REFUSE(TOOIE_BRIDGE_VIEW);
        if ((u32)func_800EB854() != AC.phase)
            REFUSE(TOOIE_BRIDGE_PHASE);
        if (vertex_offset > 14952u - 16u || D_8012C948[7] != model + vertex_offset)
            REFUSE(TOOIE_BRIDGE_MODEL_DATA);
        if (!silo_range(pose, 0x50u + 19u * 64u, 3u) || *(volatile u32*)pose != 19u ||
            *(volatile u32*)(pose + 4u) < 19u || !silo_finite(pose + 0x50u, 19u * 16u) ||
            !silo_finite((u32)D_8012CE58, 16u))
            REFUSE(TOOIE_BRIDGE_ANIMATION);
        /* Renewal-only pose key: producer pointer or input class, never numerical pose values. */
        key = actor_pose_key(AC.descriptor, pose);
        if (!key)
            REFUSE(TOOIE_BRIDGE_ANIMATION);
        /* 184 original bytes plus32 public bytes; original root needs one64-byte matrix. */
        if (base + TOOIE_BRIDGE_LOWER_LIST_BYTES - current < 216u ||
            !silo_range(matrix_base, 0x12C00u, 7u) ||
            matrix_cursor < matrix_base || matrix_cursor > matrix_base + 0x12C00u ||
            ((matrix_cursor - matrix_base) & 63u) || matrix_base + 0x12C00u - matrix_cursor < 64u)
            REFUSE(TOOIE_BRIDGE_CAPACITY);
        route = TOOIE_BRIDGE_TITLE53_ROUTE;
    }
#endif
    if (SS.extra_bytes > 6368u || base + TOOIE_BRIDGE_LOWER_LIST_BYTES - current < 96u)
        REFUSE(TOOIE_BRIDGE_CAPACITY);
    e = &SS.palette[AC.slot];
    renew = !(e->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID) ||
        e->birth != AC.birth || e->pair != AC.pair ||
        e->flags != route || e->model != model || (title && e->pose!=key);
    /* A new class cannot erase this owner's current-epoch seen/cut history. */
#if TOOIE_NPC665
    if((title || e->flags==TOOIE_BRIDGE_TITLE53_ROUTE) &&
       (e->block_and_valid&TOOIE_BRIDGE_BLOCK_VALID) && e->birth==AC.birth &&
       e->pair==AC.pair && e->stamp==SS.epoch && renew) REFUSE(TOOIE_BRIDGE_DUPLICATE);
#endif
    seen = 1u << (AC.view * 7u + AC.phase);
    view_bit = 1u << AC.view;
    if (!renew) {
        if (e->stamp != SS.epoch) {
            e->stamp = SS.epoch;
            e->leaf0_seen = e->leaf1_seen = e->camera_cut_views = 0;
        }
        if (e->camera_id[AC.view] && e->camera_id[AC.view] != camera_id)
            e->camera_cut_views |= view_bit;
        e->camera_id[AC.view] = camera_id;
        if (e->camera_cut_views & view_bit) REFUSE(TOOIE_BRIDGE_VIEW);
        if (e->leaf0_seen & seen) REFUSE(TOOIE_BRIDGE_DUPLICATE);
    }
    if (renew) {
        if (SS.next_block >= TOOIE_BRIDGE_BLOCK_COUNT) REFUSE(TOOIE_BRIDGE_BLOCKS);
        silo_retire(&SS.silo[AC.slot]);
        e->birth = AC.birth;
        e->pair = AC.pair;
        e->model = model;
        /* @recomp This route keeps no animation-controller key. Clear the union word a
         * previous palette/NPC/Silo occupant of this slot may have left, so that
         * occupant's controller setters cannot retire this owner in silo_invalidate.
         * The skeletal route zeroes its whole record for the same reason. */
        e->controller = 0;
        e->flags = route;
        if(title) e->pose=key; /* Producer pointer/input class, never numerical pose values. */
        e->stamp = SS.epoch;
        e->leaf0_seen = e->leaf1_seen = e->camera_cut_views = 0;
        for (i = 0; i < 4u; ++i) e->camera_id[i] = 0;
        e->camera_id[AC.view] = camera_id;
        e->block_and_valid = SS.next_block | TOOIE_BRIDGE_BLOCK_VALID;
        ++SS.next_block;
        ++SS.silo_valid_count;
    }
    e->leaf0_seen |= seen;
    AC.idbase = TOOIE_BRIDGE_ID_BASE + (e->block_and_valid & 0x7FFFFu) * 512u;
    AC.gfx_base = base;
    AC.pool_index = (u32)D_8007BEDA;
    AC.gfx_begin = current;
    AC.leaf_role = 1u;
    AC.admitted = title ? TOOIE_BRIDGE_TITLE53_ADMITTED : TOOIE_BRIDGE_CPU_ROOT_ADMITTED;
    AC.open_group = 1u;
    SS.extra_bytes += 32u;
    if (SS.extra_bytes > SS.extra_highwater) SS.extra_highwater = SS.extra_bytes;
    SS.active = 1;
    cursor = (GfxCommand*)current;
    gEXEnable(cursor);
    gEXMatrixGroup(cursor + 1, AC.idbase + AC.view * 128u + AC.phase * 16u + 1u,
        G_EX_INTERPOLATE_SIMPLE, G_EX_PUSH, G_MTX_MODELVIEW,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_INTERPOLATE,
        G_EX_COMPONENT_INTERPOLATE, G_EX_COMPONENT_AUTO, G_EX_COMPONENT_AUTO,
        G_EX_ORDER_LINEAR, G_EX_EDIT_NONE, G_EX_ASPECT_AUTO,
        G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
    *local_gfx_cursor = (u32)(cursor + 3);
    silo_count(&SS.silo_admissions);
    return AC.idbase + AC.view * 128u + AC.phase * 16u;
}

#define FEATHER_ROUTE 0x80000002u
extern u8* volatile D_8012C960;

/* Selected 6EA leaves own final billboard WORLDs, not a pose palette. */
PALETTE u32 tooie_actor_feather_leaf_id(struct TooieRenderBuffers* b,
    u8* node, u32 camera_id) {
    u32 model, role, base, current, actor_data, renew, seen, view_bit, i;
    volatile struct TooieActorPaletteSlot* e;
    volatile u32* role_seen;

    if (!AC.actor || AC.admitted || SS.active || SS.silo_depth != 1u ||
        AC.buffers != (u32)b || D_8012CA18 != 0x6EAu ||
        D_8012C948[24] != 0x801017D0u) return 0;
    model = D_8012C948[6] - 12976u;
    if (!silo_range(model, 17676u, 7u) ||
        *(volatile u32*)(model + 12u) != 12976u) return 0;
    role = (u32)node == model + 17552u ? 1u :
        (u32)node == model + 17608u ? 2u :
        (u32)node == model + 17664u ? 3u : 0u;
    if (!role || *(volatile u32*)node != 3u ||
        *(volatile u32*)(node + 4u) ||
        *(volatile s16*)(node + 8u) != (s32)(63u + (role - 1u) * 18u)) return 0;

    silo_count(&SS.silo_calls);
    silo_epoch();
    if (!SS.epoch || SS.epoch == 0xFFFFFFFFu || AC.epoch != SS.epoch)
        REFUSE(TOOIE_BRIDGE_EPOCH);
    if (SS.poisoned) REFUSE(TOOIE_BRIDGE_POISONED);
    if (!actor_binding(AC.actor, AC.descriptor, AC.slot, AC.birth, AC.pair))
        REFUSE(TOOIE_BRIDGE_BIRTH);
    if (AC.view > 3u || !camera_id) REFUSE(TOOIE_BRIDGE_VIEW);
    if (!(AC.phase == 0u || AC.phase == 1u || AC.phase == 2u ||
        AC.phase == 5u || AC.phase == 6u)) REFUSE(TOOIE_BRIDGE_PHASE);
    if ((u32)b != 0x80127658u || D_8007BEDA < 0 || D_8007BEDA > 1 ||
        D_8007BCE8[0] || D_8007BCE8[1] || D_8007BCF0[0] || D_8007BCF0[1])
        REFUSE(TOOIE_BRIDGE_POOL);
    base = D_8007BCD0[D_8007BEDA];
    current = (u32)b->gfx;
    if (!silo_range(base, TOOIE_BRIDGE_LOWER_LIST_BYTES, 7u) || current < base ||
        current > base + TOOIE_BRIDGE_LOWER_LIST_BYTES || (current & 7u)) REFUSE(TOOIE_BRIDGE_RANGE);
    if (current < SS.last_end) {
        SS.poisoned = 1;
        silo_count(&SS.poison_count);
        REFUSE(TOOIE_BRIDGE_CURSOR_DROP);
    }
    if (*(volatile u32*)(model + 4u) != 17120u ||
        *(volatile u16*)(model + 10u) || *(volatile u32*)(model + 0x18u) != 15792u ||
        *(volatile u32*)(model + 0x28u) || (u32)D_8012C960 != model + 12976u ||
        D_8012C820 || D_8012C838 || D_8012CEC4 || D_8012C948[14] ||
        D_8012C948[26] || D_8012C948[28] || D_8012C948[25] != AC.actor ||
        D_8012C948[56] > 3u) REFUSE(TOOIE_BRIDGE_OVERRIDE);
    if (!silo_range(D_8012CF8C, 13u * 4u, 3u) ||
        D_8012CF8C != *(volatile u32*)0x80123198u ||
        *(volatile u32*)(D_8012CF8C + 0u * 4u) != 0x800DC634u ||
        *(volatile u32*)(D_8012CF8C + 1u * 4u) != 0x800DC958u ||
        *(volatile u32*)(D_8012CF8C + 2u * 4u) != 0x800DCF48u ||
        *(volatile u32*)(D_8012CF8C + 3u * 4u) != 0x800DD024u ||
        *(volatile u32*)(D_8012CF8C + 12u * 4u) != 0x800DD56Cu)
        REFUSE(TOOIE_BRIDGE_MODEL_DATA);
    actor_data = (u32)func_80100368((Actor*)AC.actor);
    if (!silo_range(actor_data, 0x3Cu, 3u) ||
        *(volatile u32*)(actor_data + 0x38u) != 0x80107C2Cu)
        REFUSE(TOOIE_BRIDGE_BIRTH);
    if (*(volatile u32*)(AC.actor + 0x1Cu) || *(volatile u32*)(AC.actor + 0x30u) ||
        D_8012C850[2] != 1u) REFUSE(TOOIE_BRIDGE_SELECTOR);
    for (i = 1u; i <= 8u; ++i)
        if (i != 2u && D_8012C850[i]) REFUSE(TOOIE_BRIDGE_SELECTOR);
    if (SS.extra_bytes > 6368u || base + TOOIE_BRIDGE_LOWER_LIST_BYTES - current < 40u)
        REFUSE(TOOIE_BRIDGE_CAPACITY);

    e = &SS.palette[AC.slot];
    renew = !(e->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID) ||
        e->birth != AC.birth || e->pair != AC.pair || e->model != model ||
        e->flags != FEATHER_ROUTE;
    seen = 1u << (AC.view * 7u + AC.phase);
    view_bit = 1u << AC.view;
    if (renew) {
        if (SS.next_block >= TOOIE_BRIDGE_BLOCK_COUNT) REFUSE(TOOIE_BRIDGE_BLOCKS);
        silo_retire(&SS.silo[AC.slot]);
        e->birth = AC.birth;
        e->pair = AC.pair;
        e->model = model;
        e->flags = FEATHER_ROUTE;
        e->controller = 0;
        e->stamp = SS.epoch;
        e->leaf0_seen = e->leaf1_seen = e->leaf_offset[0] = e->camera_cut_views = 0;
        for (i = 0u; i < 4u; ++i) e->camera_id[i] = 0;
        e->block_and_valid = SS.next_block | TOOIE_BRIDGE_BLOCK_VALID;
        ++SS.next_block;
        ++SS.silo_valid_count;
    } else if (e->stamp != SS.epoch) {
        e->stamp = SS.epoch;
        e->leaf0_seen = e->leaf1_seen = e->leaf_offset[0] = e->camera_cut_views = 0;
    }
    if (e->camera_id[AC.view] && e->camera_id[AC.view] != camera_id)
        e->camera_cut_views |= view_bit;
    e->camera_id[AC.view] = camera_id;
    /* @recomp N1: billboards face the camera, so a cut view no longer refuses to the
     * bottom AUTO group. The occurrence is admitted and paid as usual; func_800DD024
     * emits it under the same ID with every component skipped for this view and epoch. */
    role_seen = role == 1u ? &e->leaf0_seen :
        role == 2u ? &e->leaf1_seen : &e->leaf_offset[0];
    if (*role_seen & seen) REFUSE(TOOIE_BRIDGE_DUPLICATE);
    *role_seen |= seen;
    SS.extra_bytes += 32u;
    if (SS.extra_bytes > SS.extra_highwater) SS.extra_highwater = SS.extra_bytes;
    silo_count(&SS.silo_admissions);
    return TOOIE_BRIDGE_ID_BASE + (e->block_and_valid & 0x7FFFFu) * 512u +
        AC.view * 128u + AC.phase * 16u + role;
}
#endif
#endif

PALETTE void tooie_actor_palette_end(struct TooieRenderBuffers* buffers) {
    u32 current;
    u32 base;
    u32 pool;
    u32 pop_owed;
    u32 cursor_refused;
#if TOOIE_ACTOR_PALETTE
    u32 route;
    u32 title = 0;

#if TOOIE_NPC665
    title = AC.admitted == TOOIE_BRIDGE_TITLE53_ADMITTED;
#endif
    if ((AC.admitted != TOOIE_BRIDGE_PALETTE_ADMITTED &&
         AC.admitted != TOOIE_BRIDGE_CPU_ROOT_ADMITTED &&
         !title) ||
        !AC.open_group ||
        SS.silo_depth != 1u) {
        return;
    }
    if (title) {
        route = TOOIE_BRIDGE_TITLE53_ROUTE;
    } else if (AC.admitted == TOOIE_BRIDGE_CPU_ROOT_ADMITTED) {
        route = TOOIE_BRIDGE_CPU_ROOT_ROUTE;
    } else {
        route = TOOIE_BRIDGE_PALETTE_ROUTE;
    }
#else
    if (AC.admitted != TOOIE_BRIDGE_PALETTE_ADMITTED ||
        !AC.open_group ||
        SS.silo_depth != 1u) {
        return;
    }
#endif

    pool = AC.pool_index;

    /* current stays 0 unless buffers is both the bound and the canonical buffer */
    current = 0;
    if (AC.buffers == (u32)buffers && (u32)buffers == 0x80127658u) {
        current = (u32)buffers->gfx;
    }

    base = pool < 2u ? D_8007BCD0[pool] : 0;

    /* binding fault: poisons, but does not cancel an owed pop */
    if (!SS.active ||
        !actor_binding(AC.actor, AC.descriptor, AC.slot, AC.birth, AC.pair) ||
        !(SS.palette[AC.slot].block_and_valid & TOOIE_BRIDGE_BLOCK_VALID) ||
#if TOOIE_ACTOR_PALETTE
        SS.palette[AC.slot].flags != route) {
#else
        SS.palette[AC.slot].flags != TOOIE_BRIDGE_PALETTE_ROUTE) {
#endif
        silo_count(&SS.tripwire_count);
        SS.poisoned = 1;
    }

    /* an owner-bound scope (BK open_group 2) never pushed, so owes no pop */
#if TOOIE_BK_PIPELINE
    pop_owed = AC.open_group != 2u;
#else
    pop_owed = 1u;
#endif

    cursor_refused = 0u;
    if (pop_owed) {
        cursor_refused =
            AC.buffers != (u32)buffers ||
            pool > 1u || D_8007BEDA != (s32)pool || base != AC.gfx_base ||
            AC.epoch != SS.epoch ||
            !silo_range(base, TOOIE_BRIDGE_PHYSICAL_LIST_BYTES, 7u) ||
            AC.gfx_begin < base || AC.gfx_begin > base + TOOIE_BRIDGE_LOWER_LIST_BYTES - 96u ||
            current < AC.gfx_begin + 24u || current > base + TOOIE_BRIDGE_PHYSICAL_LIST_BYTES - 8u ||
            (current & 7u);
    }

    if (cursor_refused) {
        silo_count(&SS.tripwire_count);
        SS.poisoned = 1;
#if TOOIE_BRIDGE_REQUIRED_STOP
        tooie_bridge_required_stop(2u);
#endif
    } else if (pop_owed) {
        GfxCommand* cursor = (GfxCommand*)current;
        gEXPopMatrixGroup(cursor, G_MTX_MODELVIEW);
        buffers->gfx = (Gfx*)(cursor + 1);
        if ((u32)buffers->gfx > SS.last_end) {
            SS.last_end = (u32)buffers->gfx;
        }
    }

    AC.open_group = 0;
    AC.admitted = 2u;
    SS.active = 0;
}
