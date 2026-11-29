#ifndef TOOIE_BACKPACK621_OWNER_H
#define TOOIE_BACKPACK621_OWNER_H
#include "../silo/render_bridge.h"
#if !defined(TOOIE_BACKPACK621) || (TOOIE_BACKPACK621 != 0 && TOOIE_BACKPACK621 != 1)
#error Explicit boolean TOOIE_BACKPACK621 selection required
#endif
/* Layout-1 backpack621 owner state (612 bytes). Its initial bytes are the magic and
 * layout words followed by zeros. Only the BK-off image links this state. */
#define TOOIE_BACKPACK621_MAGIC 0x36323131u
#define TOOIE_BACKPACK621_LAYOUT 1u
#define TOOIE_BACKPACK621_STATE_BYTES 612u
/* Identity domain: 0x80000 blocks of 512 IDs. Each retained life takes 20 blocks,
 * one per view*5+phase cell (four views, five phase indices). */
#define TOOIE_BACKPACK621_ID_FIRST 0xC0000000u
#define TOOIE_BACKPACK621_ID_END 0xD0000000u
#define TOOIE_BACKPACK621_BLOCKS 0x80000u
#define TOOIE_BACKPACK621_LIFE_BLOCKS 20u
/* owner[].flags bit 0. Bits 8..11 are the per-view camera-cut flags. */
#define TOOIE_BACKPACK621_VALID 1u
/* Retained identity of one roster slot: sixteen words, zeroed in order at renewal. */
struct TooieBackpack621Owner {
    TooieBridgeWord owner;          /* roster owner actor */
    TooieBridgeWord backpack;       /* its 0x621 component (owner+20) */
    TooieBridgeWord model;
    TooieBridgeWord handle;         /* copy-manager handle byte (component+8) */
    TooieBridgeWord idbase;         /* first ID of this life's 20 blocks */
    TooieBridgeWord stamp;          /* render epoch of the last identity decision */
    TooieBridgeWord seen;           /* cells admitted in that epoch: bit view*5+phase */
    TooieBridgeWord flags;          /* VALID and camera-cut bit view+8 */
    TooieBridgeWord camera_id[4];   /* saved WORLD camera ID last observed per view */
    TooieBridgeWord copy;           /* func_80100A74 copy, also D_8012C948[7] */
    TooieBridgeWord display_list;   /* model+1400, also D_8012C948[6] */
    TooieBridgeWord animation;      /* C824 address of the latest accepted occurrence;
                                     * only a nullness change renews */
    TooieBridgeWord vector_cache;   /* C844 vector cache, also component+4 */
};
/* The open begin..end scope, cleared as thirteen words. Begin sets owner, model,
 * view, phase, epoch, depth and slot; admit sets the remaining words. */
struct TooieBackpack621Context {
    TooieBridgeWord owner;
    TooieBridgeWord model;
    TooieBridgeWord view;
    TooieBridgeWord phase;          /* raw D_80132E9C */
    TooieBridgeWord epoch;
    TooieBridgeWord buffers;        /* original GraphicsBuffers address */
    TooieBridgeWord group_id;       /* idbase + cell*512 */
    TooieBridgeWord pool_index;
    TooieBridgeWord gfx_base;       /* MAIN list base of that pool */
    TooieBridgeWord gfx_begin;      /* MAIN address of the first emitted word */
    TooieBridgeWord depth;          /* silo depth at begin; 0xFFFFFFFF after a refused
                                     * begin or an unpaid retirement */
    TooieBridgeWord paid;           /* 1 once admitted: the outer pop is owed */
    TooieBridgeWord slot;           /* roster slot */
};
/* Paid in-draw emission state. */
struct TooieBackpack621Emission {
    TooieBridgeWord bones;          /* bone groups emitted, at most 14 */
    TooieBridgeWord current_role;   /* open bone role 1..14, or 0xFFFFFFFF */
    TooieBridgeWord hybrids;        /* hybrid leaf groups emitted, at most 7 */
    TooieBridgeWord failed;         /* failed scope; paid closes are still emitted */
};
struct TooieBackpack621State {
    TooieBridgeWord magic;
    TooieBridgeWord layout;
    TooieBridgeWord next_block;     /* private: next unallocated 512-ID block */
    TooieBridgeWord epoch;          /* render epoch of the last admission */
    struct TooieBackpack621Owner owner[8];
    struct TooieBackpack621Context context;
    struct TooieBackpack621Emission emission;
    TooieBridgeWord refusals;
    TooieBridgeWord tripwires;
    TooieBridgeWord drifts;         /* view/phase changes seen at a paid end */
    TooieBridgeWord last_reason;
};
/* Layout ABI: record sizes, the identity domain, and disjointness from the model,
 * camera and CPU625 ID domains. */
typedef char b621_owner_size[(sizeof(struct TooieBackpack621Owner)==64)?1:-1];
typedef char b621_context_size[(sizeof(struct TooieBackpack621Context)==52)?1:-1];
typedef char b621_emission_size[(sizeof(struct TooieBackpack621Emission)==16)?1:-1];
typedef char b621_state_size[(sizeof(struct TooieBackpack621State)==612)?1:-1];
typedef char b621_domain_size[(0xC0000000ULL+512ULL*TOOIE_BACKPACK621_BLOCKS==0xD0000000ULL)?1:-1];
typedef char b621_model_disjoint[(0x90000000ULL+512ULL*TOOIE_BRIDGE_BLOCK_COUNT<=TOOIE_BACKPACK621_ID_FIRST)?1:-1];
typedef char b621_camera_cpu_disjoint[(0xB0000000ULL<=TOOIE_BACKPACK621_ID_FIRST && 0xB1100000ULL<=TOOIE_BACKPACK621_ID_FIRST)?1:-1];
typedef char b621_reserved_disjoint[(TOOIE_BACKPACK621_ID_FIRST>0u && TOOIE_BACKPACK621_ID_END<0xFFFFFFFFu)?1:-1];
#if TOOIE_BACKPACK621
extern volatile struct TooieBackpack621State tooie_backpack621_state;
#ifdef TOOIE_BRIDGE_GUEST
struct TooieRenderBuffers;
typedef char b621_owner_offset[(__builtin_offsetof(struct TooieBackpack621State,owner)==16)?1:-1];
typedef char b621_context_offset[(__builtin_offsetof(struct TooieBackpack621State,context)==528)?1:-1];
typedef char b621_emission_offset[(__builtin_offsetof(struct TooieBackpack621State,emission)==580)?1:-1];
typedef char b621_diagnostics_offset[(__builtin_offsetof(struct TooieBackpack621State,refusals)==596)?1:-1];
typedef char b621_private_counter_offset[(__builtin_offsetof(struct TooieBackpack621State,next_block)==8)?1:-1];
/* The actual current paid word: BK-off bone and leaf handlers choose the backpack
 * owner first whenever it is set. */
static inline __attribute__((always_inline)) u32 backpack621_paid(void) {
    return tooie_backpack621_state.context.paid;
}
u32 tooie_backpack621_begin(u32 self,u32 model);
u32 tooie_backpack621_admit(u32 buffers,u32 cursor_slot,u32 model);
u32 tooie_backpack621_end(u32 self);
u32 tooie_backpack621_retire(u32 self,u32 requested,u32 reason);
u32 tooie_backpack621_bone_push(struct TooieRenderBuffers*,s32 index);
void tooie_backpack621_bone_pop(struct TooieRenderBuffers*,u32 token);
u32 tooie_backpack621_leaf_begin(struct TooieRenderBuffers*);
void tooie_backpack621_leaf_end(struct TooieRenderBuffers*);
#endif /* TOOIE_BRIDGE_GUEST */
#endif /* TOOIE_BACKPACK621 */
#endif /* TOOIE_BACKPACK621_OWNER_H */
