/* Silo bridge guest helpers: always-inline readers and writers of the volatile render-bridge
 * state (SS) and its Silo context (SC), the finite Silo model validators and the bone-group
 * command writers. The full Silo preflight is one external noinline guest helper. */
#ifndef TOOIE_SILO_BRIDGE_H
#define TOOIE_SILO_BRIDGE_H
#define TOOIE_BRIDGE_GUEST 1
#include "render_bridge.h"
/* compile_objects(shared=True) is used only by camera-pool compositions.
 * Standalone bridge storage retains its original physical extent. This bound
 * permits paid in-draw operations; admission spans use TOOIE_BRIDGE_LOWER_LIST_BYTES. */
#ifndef TOOIE_BRIDGE_PHYSICAL_LIST_BYTES
#define TOOIE_BRIDGE_PHYSICAL_LIST_BYTES 0x8FC0u
#endif
/* The camera-pool composition's extent is camera_identity.h TOOIE_CAMERA_M_BYTES (player_boundary.c asserts it).
 * Any extent holds whole 8-byte commands and at least the standalone storage. */
#if (TOOIE_BRIDGE_PHYSICAL_LIST_BYTES % 8u) != 0u || TOOIE_BRIDGE_PHYSICAL_LIST_BYTES < 0x8FC0u
#error Invalid bridge physical command-list extent
#endif
/* Lower admission span: standalone storage keeps 0x8FC0. In the camera-pool composition it is the
 * physical extent minus the 6400-byte camera tail (camera_identity.h TOOIE_BRIDGE_LOWER_BYTES). */
#if TOOIE_BRIDGE_PHYSICAL_LIST_BYTES == 0x8FC0u
#define TOOIE_BRIDGE_LOWER_LIST_BYTES 0x8FC0u
#else
#define TOOIE_BRIDGE_LOWER_LIST_BYTES (TOOIE_BRIDGE_PHYSICAL_LIST_BYTES-6400u)
#endif
#define SI static inline __attribute__((always_inline))
#define SS tooie_render_bridge_state
#define SC SS.silo_context
#include "npc665_owner.h"
extern Unk80132ED0 D_80132ED0[200];
extern u8 D_80135450[25];
extern u32* D_80136EE0;
extern u32 D_8007BCD0[2], D_8007BCD8[2], D_8007BCE8[2], D_8007BCF0[2];
extern s16 D_8007BEDA;
extern u32 D_8012C948[], D_8012C838, D_8012CF8C, D_8012CEC4;
extern u8 D_8012CA11;
extern s32 D_8012C824;
extern u32 D_8012C840;
extern void* volatile D_8012C968;
extern u8 D_8012CE58[];
void* func_80104248(Actor*);
void* func_80100368(Actor*);
void* func_800AE080(s16);
/* func_800EB854 is declared by A7 (header contract B2). */
#include "core2/1EC4CC0.h"
s32 func_800A89F8(void);
typedef struct TooieRenderBuffers { Gfx* volatile gfx; Mtx* volatile mtx; } SiloBuffers;
/* Saturating counter: a counter already at 0xFFFFFFFF is left unchanged. */
SI void silo_count(volatile u32* counter) {
    if (*counter != 0xFFFFFFFFu) {
        *counter += 1u;
    }
}
/* address is at least 0x80000000, at most the 16MiB window end 0x81000000 minus bytes
 * (an unsigned, wrapping subtraction) and aligned by mask. */
SI int silo_range(u32 address, u32 bytes, u32 mask) {
    return address >= 0x80000000u &&
        address <= 0x81000000u - bytes &&
        !(address & mask);
}
/* Selector pair: descriptor unk14 in the high halfword, unk16 in the low halfword. */
SI u32 silo_pair(const Unk80132ED0* descriptor) {
    return ((u32)descriptor->unk14 << 16) | descriptor->unk16;
}
#if TOOIE_NPC665 && TOOIE_ACTOR_PALETTE
/* Original title53 event1F reaches 015D0; metadata prefix is two halfwords. */
SI int title53_owner(u32 actor, u32 pair, u32 actor_data) {
    return pair == 0x065E0000u &&
        (*(volatile u16*)(actor + 0x76u) >> 7) == 0x53u &&
        (*(volatile u32*)(actor + 0x74u) & 0x10000000u) &&
        silo_range(actor_data, 0x44u, 3u) &&
        *(volatile u16*)(actor_data + 2u) == 0x317u &&
        *(volatile u32*)(actor_data + 0x38u) == 0x80107C2Cu &&
        *(volatile u32*)(actor_data + 0x40u) == 0x80803D0Cu;
}
#include "core2/1ED8C80.h"  /* void* func_80100094(Actor*, u32) */
#endif
/* A new construction epoch resets the shared byte ledger, end cursor and poison, then the
 * protected PRIMARY and SECONDARY partition byte ledgers. */
SI void silo_epoch(void) {
    if (SS.epoch == SS.seen_epoch) {
        return;
    }

    SS.seen_epoch = SS.epoch;
    SS.extra_bytes = 0;
    SS.last_end = 0;
    SS.poisoned = 0;
    SS.primary_bytes = 0;
    SS.secondary_ledger.bytes = 0;
}
/* Retire one valid Silo-union record: under BK-off an NPC665 or skeletal route first notifies
 * its owner, then the valid count is decremented when nonzero and the block word cleared. */
SI void silo_retire(volatile struct TooieSiloSlot* entry) {
    if (!(entry->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID)) {
        return;
    }

#if TOOIE_NPC665 && !(defined(TOOIE_BK_PIPELINE) && TOOIE_BK_PIPELINE)
    /* @tooie L06c-1: BK builds no NPC665 admission (L06b-3), so SC.admitted is never
       TOOIE_NPC665_ADMITTED there and this hop could only read the sidecar. */
    if (entry->flags == TOOIE_NPC665_ROUTE || entry->flags == TOOIE_SKELETAL_ROUTE) {
        npc665_invalidated(((u32)entry - (u32)SS.silo) / 72u);
    }
#endif

    if (SS.silo_valid_count) {
        SS.silo_valid_count -= 1u;
    }
    entry->block_and_valid = 0;
}
/* count f32 words at address: the range check precedes the word reads, and a word with an
 * all-ones exponent (infinity or NaN) refuses. */
SI int silo_finite(u32 address, u32 count) {
    u32 i, word;

    if (!silo_range(address, count * 4u, 3u)) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        word = *(volatile u32*)(address + i * 4u);
        if ((word & 0x7F800000u) == 0x7F800000u) {
            return 0;
        }
    }
    return 1;
}
/* DE498 consumes C968 as AE080(descriptor+0x10) or shared scratch C840. This renewal-only
 * key joins the direct pointer, or C824 input class 1/2 for scratch; never C840's address
 * and no proof of producer. AE080 is unchecked; source allocates handles 1..249 (8001B668). */
SI u32 actor_pose_key(u32 descriptor, u32 pose) {
    s32 handle = *(volatile s16*)(descriptor + 0x10u);
    u32 scratch = *(volatile u32*)&D_8012C840;

    if (!handle) {
        /* Zero handle: only the shared scratch pose keys, by the current C824 input class. */
        if (pose != scratch) {
            return 0u;
        }
        if (*(volatile u32*)&D_8012C824) {
            return 2u;
        }
        return 1u;
    }
    if (handle < 0 || handle >= 250 || pose == scratch) {
        return 0;
    }
    if ((u32)func_800AE080((s16)handle) != pose) {
        return 0u;
    }
    return pose;
}
/* Root correspondence word index 0..9: render-context word 0, then three words through
 * each of context pointers 1, 2 and 3; a null pointer 3 yields zero. */
SI u32 silo_root_word(u32 index) {
    if (!index) {
        return D_8012C948[0];
    }
    if (index <= 3) {
        return *(volatile u32*)(D_8012C948[1] + (index - 1u) * 4u);
    }
    if (index <= 6) {
        return *(volatile u32*)(D_8012C948[2] + (index - 4u) * 4u);
    }
    if (!D_8012C948[3]) {
        return 0;
    }
    return *(volatile u32*)(D_8012C948[3] + (index - 7u) * 4u);
}
/* Silo role of a node address: 1 for the root bone node, 2..9 for the eight later bone
 * nodes checked by silo_graph (bone index role - 1), otherwise 0. */
SI u32 silo_role(u32 node, u32 root) {
    if (node==root) return 1;
    if (node==root+0x68u) return 2;
    if (node==root+0x88u) return 3;
    if (node==root+0xA8u) return 4;
    if (node==root+0xC8u) return 5;
    if (node==root+0xE8u) return 6;
    if (node==root+0x108u) return 7;
    if (node==root+0x128u) return 8;
    if (node==root+0x148u) return 9;
    return 0;
}
/* One finite type-17 display list of count 8-byte commands at list: the last command is
 * ENDDL, the command at ordinal calls target (and with second, the command at 20 calls
 * segment 7), and every other command has an opcode from the closed set below. */
SI int silo_leaf(u32 list, u32 count, u32 ordinal, u32 target, int second) {
    u32 i, command, word0, op;

    if (!silo_range(list, count * 8u, 7u)) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        command = list + i * 8u;
        word0 = *(volatile u32*)command;
        op = word0 >> 24;
        if (i == count - 1u) {
            /* ENDDL; word1 is read only after word0 matches. */
            if (word0 != 0xDF000000u || *(volatile u32*)(command + 4u) != 0) {
                return 0;
            }
        } else if (i == ordinal || (second && i == 20u)) {
            if (word0 != 0xDE000000u ||
                *(volatile u32*)(command + 4u) != (i == ordinal ? target : 0x07000000u)) {
                return 0;
            }
        } else if (!(op == 0x01u || op == 0x05u || op == 0x06u || op == 0xD7u ||
                     op == 0xD9u || op == 0xE3u || op == 0xE6u || op == 0xE7u ||
                     op == 0xF0u || op == 0xF2u || op == 0xF3u || op == 0xF5u ||
                     op == 0xFCu || op == 0xFDu)) {
            return 0;
        }
    }
    return 1;
}
/* A shared list at list: one command with opcode op, then ENDDL with a zero word1. */
SI int silo_shared(u32 list, u32 op) {
    return (*(volatile u32*)list >> 24) == op &&
        *(volatile u32*)(list + 8) == 0xDF000000u &&
        *(volatile u32*)(list + 12) == 0;
}
/* The one finite Silo model: header words, then every graph node from graph offset 0x12B90
 * in order (+0 type, +4 relative next), then the twelve type-17 display lists and the
 * shared lists they call. The first differing field refuses with 0. Further node words:
 *   type 2 bone (DCF48): +8 u8 child offset, +9 s8 bone index;
 *   type 17 list (DD65C): +8 list index, then halfwords +10, +12 and +14;
 *   type 12 selector (DD56C): +8 child count, +10 selector, +12/+16 child offsets. */
SI int silo_graph(u32 model) {
    if (!silo_range(model, 77056u, 7u)) {
        return 0;
    }

    /* Header: +4 graph, +0xA flags, +0xC display lists, +0x18 animation, +0x28 deform. */
    if (*(volatile u32*)(model + 4) != 0x12B90u ||
        *(volatile u16*)(model + 0xAu) != 0 ||
        *(volatile u32*)(model + 0xCu) != 0x10F58u ||
        *(volatile u32*)(model + 0x18u) != 0x11B58u ||
        *(volatile u32*)(model + 0x28u) != 0) {
        return 0;
    }

    /* Bone 0 (role 1, the root). */
    if (*(volatile u32*)(model + 0x12B90u) != 2u ||
        *(volatile u32*)(model + 0x12B94u) != 0u ||
        *(volatile u8*)(model + 0x12B98u) != 16u ||
        *(volatile s8*)(model + 0x12B99u) != 0) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12BA0u) != 17u ||
        *(volatile u32*)(model + 0x12BA4u) != 16u ||
        *(volatile u16*)(model + 0x12BA8u) != 0u ||
        *(volatile u16*)(model + 0x12BAAu) != 0u ||
        *(volatile u16*)(model + 0x12BACu) != 64u ||
        *(volatile u16*)(model + 0x12BAEu) != 0u) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12BB0u) != 17u ||
        *(volatile u32*)(model + 0x12BB4u) != 16u ||
        *(volatile u16*)(model + 0x12BB8u) != 51u ||
        *(volatile u16*)(model + 0x12BBAu) != 64u ||
        *(volatile u16*)(model + 0x12BBCu) != 32u ||
        *(volatile u16*)(model + 0x12BBEu) != 0u) {
        return 0;
    }

    /* Type-12 selector 3 with two children, at +24 and +40. */
    if (*(volatile u32*)(model + 0x12BC0u) != 12u ||
        *(volatile u32*)(model + 0x12BC4u) != 56u ||
        *(volatile u16*)(model + 0x12BC8u) != 2u ||
        *(volatile u16*)(model + 0x12BCAu) != 3u ||
        *(volatile u32*)(model + 0x12BCCu) != 24u ||
        *(volatile u32*)(model + 0x12BD0u) != 40u) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12BD8u) != 17u ||
        *(volatile u32*)(model + 0x12BDCu) != 0u ||
        *(volatile u16*)(model + 0x12BE0u) != 86u ||
        *(volatile u16*)(model + 0x12BE2u) != 96u ||
        *(volatile u16*)(model + 0x12BE4u) != 16u ||
        *(volatile u16*)(model + 0x12BE6u) != 0u) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12BE8u) != 17u ||
        *(volatile u32*)(model + 0x12BECu) != 0u ||
        *(volatile u16*)(model + 0x12BF0u) != 104u ||
        *(volatile u16*)(model + 0x12BF2u) != 112u ||
        *(volatile u16*)(model + 0x12BF4u) != 16u ||
        *(volatile u16*)(model + 0x12BF6u) != 0u) {
        return 0;
    }

    /* Bone 1 (role 2). */
    if (*(volatile u32*)(model + 0x12BF8u) != 2u ||
        *(volatile u32*)(model + 0x12BFCu) != 32u ||
        *(volatile u8*)(model + 0x12C00u) != 16u ||
        *(volatile s8*)(model + 0x12C01u) != 1) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12C08u) != 17u ||
        *(volatile u32*)(model + 0x12C0Cu) != 0u ||
        *(volatile u16*)(model + 0x12C10u) != 122u ||
        *(volatile u16*)(model + 0x12C12u) != 128u ||
        *(volatile u16*)(model + 0x12C14u) != 8u ||
        *(volatile u16*)(model + 0x12C16u) != 0u) {
        return 0;
    }

    /* Bone 2 (role 3). */
    if (*(volatile u32*)(model + 0x12C18u) != 2u ||
        *(volatile u32*)(model + 0x12C1Cu) != 32u ||
        *(volatile u8*)(model + 0x12C20u) != 16u ||
        *(volatile s8*)(model + 0x12C21u) != 2) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12C28u) != 17u ||
        *(volatile u32*)(model + 0x12C2Cu) != 0u ||
        *(volatile u16*)(model + 0x12C30u) != 144u ||
        *(volatile u16*)(model + 0x12C32u) != 136u ||
        *(volatile u16*)(model + 0x12C34u) != 9u ||
        *(volatile u16*)(model + 0x12C36u) != 0u) {
        return 0;
    }

    /* Bone 3 (role 4). */
    if (*(volatile u32*)(model + 0x12C38u) != 2u ||
        *(volatile u32*)(model + 0x12C3Cu) != 32u ||
        *(volatile u8*)(model + 0x12C40u) != 16u ||
        *(volatile s8*)(model + 0x12C41u) != 3) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12C48u) != 17u ||
        *(volatile u32*)(model + 0x12C4Cu) != 0u ||
        *(volatile u16*)(model + 0x12C50u) != 166u ||
        *(volatile u16*)(model + 0x12C52u) != 145u ||
        *(volatile u16*)(model + 0x12C54u) != 8u ||
        *(volatile u16*)(model + 0x12C56u) != 0u) {
        return 0;
    }

    /* Bone 4 (role 5). */
    if (*(volatile u32*)(model + 0x12C58u) != 2u ||
        *(volatile u32*)(model + 0x12C5Cu) != 32u ||
        *(volatile u8*)(model + 0x12C60u) != 16u ||
        *(volatile s8*)(model + 0x12C61u) != 4) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12C68u) != 17u ||
        *(volatile u32*)(model + 0x12C6Cu) != 0u ||
        *(volatile u16*)(model + 0x12C70u) != 188u ||
        *(volatile u16*)(model + 0x12C72u) != 153u ||
        *(volatile u16*)(model + 0x12C74u) != 8u ||
        *(volatile u16*)(model + 0x12C76u) != 0u) {
        return 0;
    }

    /* Bone 5 (role 6). */
    if (*(volatile u32*)(model + 0x12C78u) != 2u ||
        *(volatile u32*)(model + 0x12C7Cu) != 32u ||
        *(volatile u8*)(model + 0x12C80u) != 16u ||
        *(volatile s8*)(model + 0x12C81u) != 5) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12C88u) != 17u ||
        *(volatile u32*)(model + 0x12C8Cu) != 0u ||
        *(volatile u16*)(model + 0x12C90u) != 210u ||
        *(volatile u16*)(model + 0x12C92u) != 161u ||
        *(volatile u16*)(model + 0x12C94u) != 9u ||
        *(volatile u16*)(model + 0x12C96u) != 0u) {
        return 0;
    }

    /* Bone 6 (role 7). */
    if (*(volatile u32*)(model + 0x12C98u) != 2u ||
        *(volatile u32*)(model + 0x12C9Cu) != 32u ||
        *(volatile u8*)(model + 0x12CA0u) != 16u ||
        *(volatile s8*)(model + 0x12CA1u) != 6) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12CA8u) != 17u ||
        *(volatile u32*)(model + 0x12CACu) != 0u ||
        *(volatile u16*)(model + 0x12CB0u) != 232u ||
        *(volatile u16*)(model + 0x12CB2u) != 170u ||
        *(volatile u16*)(model + 0x12CB4u) != 10u ||
        *(volatile u16*)(model + 0x12CB6u) != 0u) {
        return 0;
    }

    /* Bone 7 (role 8). */
    if (*(volatile u32*)(model + 0x12CB8u) != 2u ||
        *(volatile u32*)(model + 0x12CBCu) != 32u ||
        *(volatile u8*)(model + 0x12CC0u) != 16u ||
        *(volatile s8*)(model + 0x12CC1u) != 7) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12CC8u) != 17u ||
        *(volatile u32*)(model + 0x12CCCu) != 0u ||
        *(volatile u16*)(model + 0x12CD0u) != 254u ||
        *(volatile u16*)(model + 0x12CD2u) != 180u ||
        *(volatile u16*)(model + 0x12CD4u) != 8u ||
        *(volatile u16*)(model + 0x12CD6u) != 0u) {
        return 0;
    }

    /* Bone 8 (role 9), the last sibling. */
    if (*(volatile u32*)(model + 0x12CD8u) != 2u ||
        *(volatile u32*)(model + 0x12CDCu) != 0u ||
        *(volatile u8*)(model + 0x12CE0u) != 16u ||
        *(volatile s8*)(model + 0x12CE1u) != 8) {
        return 0;
    }

    if (*(volatile u32*)(model + 0x12CE8u) != 17u ||
        *(volatile u32*)(model + 0x12CECu) != 0u ||
        *(volatile u16*)(model + 0x12CF0u) != 276u ||
        *(volatile u16*)(model + 0x12CF2u) != 188u ||
        *(volatile u16*)(model + 0x12CF4u) != 8u ||
        *(volatile u16*)(model + 0x12CF6u) != 0u) {
        return 0;
    }

    /* The twelve type-17 lists in node order (lists +0x10F58, then 8 + 8 * list index):
     * command count, called-list ordinal, its segment-3 target, second call at 20. */
    if (!silo_leaf(model + 0x10F60u, 51u, 14u, 0x3000010u, 0) ||
        !silo_leaf(model + 0x110F8u, 35u, 14u, 0x3000010u, 0) ||
        !silo_leaf(model + 0x11210u, 18u, 11u, 0x30001a0u, 0) ||
        !silo_leaf(model + 0x112A0u, 18u, 11u, 0x30001a0u, 0) ||
        !silo_leaf(model + 0x11330u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x113E0u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x11490u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x11540u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x115F0u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x116A0u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x11750u, 22u, 14u, 0x3000010u, 1) ||
        !silo_leaf(model + 0x11800u, 22u, 14u, 0x3000010u, 1)) {
        return 0;
    }

    /* Shared SETOTHERMODE_L lists at segment-3 offsets 0x10 and 0x1A0 of each original mode
     * 0..3 opaque/translucent base, then the two fixed GEOMETRYMODE lists. */
    if (!silo_shared(0x8011B9C0u, 0xE2u) ||
        !silo_shared(0x8011BB50u, 0xE2u) ||
        !silo_shared(0x8011E540u, 0xE2u) ||
        !silo_shared(0x8011E6D0u, 0xE2u) ||
        !silo_shared(0x8011C840u, 0xE2u) ||
        !silo_shared(0x8011C9D0u, 0xE2u) ||
        !silo_shared(0x8011F3C0u, 0xE2u) ||
        !silo_shared(0x8011F550u, 0xE2u) ||
        !silo_shared(0x8011D6C0u, 0xE2u) ||
        !silo_shared(0x8011D850u, 0xE2u) ||
        !silo_shared(0x80120240u, 0xE2u) ||
        !silo_shared(0x801203D0u, 0xE2u) ||
        !silo_shared(0x801210C0u, 0xE2u) ||
        !silo_shared(0x80121250u, 0xE2u) ||
        !silo_shared(0x80121F40u, 0xE2u) ||
        !silo_shared(0x801220D0u, 0xE2u) ||
        !silo_shared(0x80123418u, 0xD9u) ||
        !silo_shared(0x80123428u, 0xD9u)) {
        return 0;
    }
    return 1;
}
SI int silo_binding(u32 actor,u32 descriptor,u32 slot,u32 birth,u32 pair);
SI void silo_invalidate(u32 controller);
u32 tooie_silo_preflight(SiloBuffers* b,u8* node);
/* Bone-handler entry of the open 0x917 Silo capture. Other draws, buffers and nodes return 0
 * silently. The root node's first visit makes the one preflight call; a refusal is counted,
 * then recorded, then closes the capture (admitted 2) before returning, an order unlike the
 * actor REFUSE. An admitted capture enters each role once, at the node with bone index
 * role - 1, and publishes it in seen_roles, then active_roles. */
SI u32 silo_begin(SiloBuffers* buffers, u8* node) {
    u32 role, reason, role_bit;

    if (!SC.actor ||
        (SC.pair >> 16) != 0x917u ||
        SS.silo_depth != 1u ||
        SC.buffers != (u32)buffers) {
        return 0;
    }

    if (!SC.admitted) {
        /* Only the graph root of the model owning context word 6's display lists. */
        if (D_8012C948[6] < 0x80010F58u ||
            (u32)node != D_8012C948[6] - 0x10F58u + 0x12B90u) {
            return 0;
        }
        reason = tooie_silo_preflight(buffers, node);
        if (reason) {
            silo_count(&SS.silo_refusals);
            SS.silo_last_reason = reason;
            SC.admitted = 2;
            return 0;
        }
    }

    if (SC.admitted != 1u) {
        return 0;
    }
    role = silo_role((u32)node, SC.rootnode);
    if (!role) {
        return 0;
    }
    if (*(volatile s8*)(node + 9) != (s32)(role - 1u)) {
        return 0;
    }
    role_bit = 1u << (role - 1u);
    if (SC.seen_roles & role_bit) {
        return 0;
    }

    SC.seen_roles |= role_bit;
    SC.active_roles |= role_bit;
    return role;
}
/* @recomp Root-role Enable, then a public MODELVIEW group with role-derived ID.
 * Word2 is the named packed leaf policy; word3 is reserved zero. */
SI void silo_push(SiloBuffers* buffers, u32 role, u32 applied) {
    volatile u32* cursor = (volatile u32*)buffers->gfx;

    if (role == 1u) {
        cursor[0] = 0xE0525464u;
        cursor[1] = 0x10000064u;
        cursor += 2;
    }

    cursor[0] = 0x6400000Cu;
    cursor[1] = SC.idbase + SC.view * 128u + SC.phase * 16u + role;
    cursor[2] = TOOIE_BRIDGE_PALETTE_LEAF_POLICY;
    cursor[3] = 0;
    buffers->gfx = (Gfx*)(cursor + 4);

    SS.silo_occurrence.mtx[role - 1u] = applied;
    SS.silo_occurrence.role_mask |= 1u << (role - 1u);
}
/* @recomp Public MODELVIEW group pop: word1 has count1 and projection-selector0. */
SI void silo_pop(SiloBuffers* buffers, u32 role) {
    volatile u32* cursor = (volatile u32*)buffers->gfx;

    cursor[0] = 0x6400000Du;
    cursor[1] = 1u;
    buffers->gfx = (Gfx*)(cursor + 2);

    SC.active_roles &= ~(1u << (role - 1u));

    if ((u32)buffers->gfx > SS.last_end) {
        SS.last_end = (u32)buffers->gfx;
    }

    if (role != 1u) {
        return;
    }

    /* Root pop: the occurrence is complete (bit 31) only when all nine roles were entered and
     * closed in this epoch; the capture's admission then ends. */
    if (SC.seen_roles == 0x1FFu
        && !SC.active_roles
        && SC.epoch == SS.epoch
        && SS.silo_occurrence.role_mask == 0x1FFu) {
        SS.silo_occurrence.role_mask |= 0x80000000u;
    }
    SC.admitted = 2;
}
/* The captured actor still owns its live descriptor slot and sits at its index in the actor
 * heap table. Each refusal precedes the dereference it protects. */
SI int actor_binding(u32 actor, u32 descriptor, u32 slot, u32 birth, u32 pair) {
    volatile u32* heap;
    u32 stride, begin, end, mem_end, index;

    /* Descriptor slot: in the table, the same nonzero birth, and still marked live. */
    if (slot >= 200u ||
        descriptor != (u32)&D_80132ED0[slot] ||
        !birth ||
        birth > TOOIE_BRIDGE_MAX_BIRTH ||
        SS.births[slot] != birth ||
        !(*(volatile u8*)&D_80135450[slot >> 3] & (0x80u >> (slot & 7u)))) {
        return 0;
    }

    /* Actor: aligned below the 8MiB end, naming this descriptor and selector pair. */
    if (actor < 0x80000000u ||
        actor > 0x807FFF64u ||
        (actor & 3u) ||
        *(volatile u32*)actor != descriptor ||
        silo_pair((Unk80132ED0*)descriptor) != pair) {
        return 0;
    }

    /* Heap table: check the pointer, then read stride, begin, end and mem_end in order. */
    heap = (volatile u32*)D_80136EE0;
    if ((u32)heap < 0x80000000u ||
        (u32)heap > 0x807FFFF0u ||
        ((u32)heap & 3u)) {
        return 0;
    }
    stride = heap[0];
    begin = heap[1];
    end = heap[2];
    mem_end = heap[3];
    if (stride < 0x9Cu ||
        stride > 0xFFFFu ||
        begin < 0x80000000u ||
        begin >= 0x80800000u ||
        end < begin ||
        end >= 0x80800000u ||
        mem_end < end ||
        mem_end >= 0x80800000u) {
        return 0;
    }

    /* Descriptor +0x1A >> 5 is the actor's heap index: its stride extent must fit in
     * [begin, end) and start exactly at actor. */
    index = *(volatile u16*)(descriptor + 0x1Au) >> 5;
    if ((index + 1u) * stride > end - begin ||
        begin + index * stride != actor) {
        return 0;
    }
    return 1;
}
/* Silo binding: selector 0x917 in the pair's high halfword, then the actor binding. */
SI int silo_binding(u32 actor, u32 descriptor, u32 slot, u32 birth, u32 pair) {
    return (pair >> 16) == 0x917u &&
        actor_binding(actor, descriptor, slot, birth, pair);
}
/* A controller setter retires each valid Silo-union record whose descriptor slot is no longer
 * live, whose birth changed, or which names this controller. */
SI void silo_invalidate(u32 controller) {
    u32 slot;
    volatile struct TooieSiloSlot* entry;

    if (!SS.silo_valid_count) {
        return;
    }

    for (slot = 0; slot < 200u; ++slot) {
        entry = &SS.silo[slot];

        if (!(entry->block_and_valid & TOOIE_BRIDGE_BLOCK_VALID)) {
            continue;
        }

        if (!(*(volatile u8*)&D_80135450[slot >> 3] & (0x80u >> (slot & 7u)))
            || !entry->birth
            || entry->birth != SS.births[slot]
            || entry->controller == controller) {
            silo_retire(entry);
        }
    }
}
u32 tooie_player_begin(SiloBuffers* buffers, u32 model);
void tooie_player_end(SiloBuffers* buffers);
u32 tooie_player_bone_push(SiloBuffers* buffers, s32 index);
void tooie_player_bone_pop(SiloBuffers* buffers, u32 token);
u32 tooie_player_leaf_begin(SiloBuffers* buffers);
void tooie_player_leaf_end(SiloBuffers* buffers);
#endif
