#ifndef TOOIE_SHADOW_STATE_H
#define TOOIE_SHADOW_STATE_H
/* Moved from shadow_projection.c (N3), field order and types unchanged, so the CPU625 shadow-attachment
 * owner reads the same 56-byte prefix (id +8, seen_epoch +16, group +20). A TU without
 * TOOIE_SHADOW_COEFFICIENTS sees only that prefix; the definition stays in shadow_projection.c. */
struct ShadowState {
    u32 magic;
    u32 epoch;
    u32 id;
    u32 model;
    u32 seen_epoch;
    u32 group;
    u32 composite;
    u32 mode_open;
    u32 fault;
    u32 args[4];
    u32 source_pc;
};
_Static_assert(sizeof(struct ShadowState) == 56 &&
    __builtin_offsetof(struct ShadowState, source_pc) == 52, "shadow state 56-byte prefix and tail extent");
_Static_assert(__builtin_offsetof(struct ShadowState, id) == 8 &&
    __builtin_offsetof(struct ShadowState, seen_epoch) == 16 &&
    __builtin_offsetof(struct ShadowState, group) == 20, "N3 reads the shadow prefix");
extern struct ShadowState shadow_pending;
#endif
