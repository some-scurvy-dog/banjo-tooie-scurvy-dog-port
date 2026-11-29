/* Ordinary guest-C Practice operation (O15c): the Practice warp and form-reload transition sequence and the form
   dispatch and completion reads, each in original-call order, decided from original game state.

   The native Practice ticks (src/practice_travel.cpp, src/practice_forms.cpp; bainput_update entry through
   tooie_minimap_tick) own the Tools UI requests, the queues and mutexes, the transition-owner reservation, the 20 s
   deadlines, the scene-observer and cutscene host facts, the one-shot override flags and the failure labels. They call
   this one operation through the context-restoring adapter in src/ordinary_practice.hpp. Every original call, every
   game-state store and every read the sequence decides on is here; the leaf reads the native hooks need between
   these calls are the session reader's queries 6-10 (ordinary_session.c).

   Original sources (Allomgie A7 7f7beddac98802b2a9002eeb2fdaf06b0f219890, public C):
     func_800A7990(map, exit, transition)   src/core2/1E80A70.c  the core transition request.
     func_800EA334(value)                   src/core2/1EC3810.c  the original setter of D_80132DCA; gcgoto's
                                                                 func_8080011C_gcgoto calls func_800EA334(arg2) right
                                                                 after func_800A7990 (overlays/gc/goto.c).
     D_801275C0                             the transition byte D_80127194.unk42C (0x80127194 + 0x42C). Its only
                                            original setter is gcgoto_entrypoint_14 in the gc overlay, which is not
                                            resident in an arbitrary world, so the one store is declared here.
     func_800EA05C / func_800EA090          src/core2/1EC3810.c  current map (D_80132DC2) / entrance (D_80132DC8).
     func_800F54E4                          src/core2/1ECE0B0.c  the controlled character index (D_801354DC).
     func_800F5410(index)                   src/core2/1ECE0B0.c  that character's form, from D_80135490[index].
     bs_getCurrentState(player)             src/core2/1E77A20.c  player->state->current.
     D_80135490                             the two-entry PlayerState* table (reviewed table extent 8).

   Contract: ordinary_features.h practice block. Integer-only C, no switch, -fno-jump-tables: no literal pool, jump
   table or guest storage. A cooperative unwind raised by any original call propagates through the generated body
   unchanged; the native caller labels the request and rethrows, exactly as the retired native sequence did. */
#include "ordinary_features.h"

/* Not an original replacement: the sole function of its own executable helper section; heap.ld places it. */
#define TOOIE_ORDINARY_OPERATION __attribute__((section(TOOIE_ORDINARY_PRACTICE_OPERATION_SECTION), noinline))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* Original callees (A7 signatures). */
extern void func_800A7990(int map, int exit, int transition);
extern void func_800EA334(int value);
extern unsigned int func_800EA05C(void);
extern int func_800EA090(void);
extern unsigned int func_800F54E4(void);
extern int func_800F5410(int index);
extern int bs_getCurrentState(unsigned int player);

/* Original data: extern references only. */
extern unsigned char D_801275C0;
extern unsigned int D_80135490[2];

_Static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4, "o32 word width");
_Static_assert(sizeof(short) == 2, "half width");

/* The player-table entry of a controlled index 0 or 1, or 0. R6: both entries are read first, each by the one
   fixed-form table-word read TOOIE_GUEST_TABLE_WORD (ordinary_features.h: lui/lw at %lo(D_80135490+0), then +4,
   the relocated LW at addend 0 and 4 of the reviewed two-entry extent), and only then does the index select a value.
   C cannot produce that form (R5's two volatile C loads compiled entry 1 as addiu %lo then lw 4(at), refused at B.2;
   see the macro). Entry 1 is read even for index 0 and no read is conditional: both are side-effect-free reads of
   guest RAM inside the reviewed extent, made at the same point of the sequence as before, and the returned value is
   unchanged. */
TOOIE_INLINE unsigned int tooie_practice_player(unsigned int index)
{
    unsigned int first = TOOIE_GUEST_TABLE_WORD(D_80135490, 0);
    unsigned int second = TOOIE_GUEST_TABLE_WORD(D_80135490, 4);
    if (index == 0u)
    {
        return first;
    }
    if (index == 1u)
    {
        return second;
    }
    return 0u;
}

/* The retired native guest_range rule (practice_forms.cpp), unchanged. */
TOOIE_INLINE int tooie_practice_range(unsigned int address, unsigned int bytes)
{
    unsigned int first = TOOIE_PRACTICE_RANGE_FIRST;
    unsigned int end = TOOIE_PRACTICE_RANGE_END;
    return address >= first && bytes <= end - first && address <= end - bytes && (address & 3u) == 0u;
}

/* The retired native player_behavior_ready rule: PlayerState+0x120 holds a state pointer whose 8 bytes are in range
   (bs_getCurrentState reads state->current at +4). */
TOOIE_INLINE int tooie_practice_behavior_ready(unsigned int player)
{
    unsigned int state;
    if (!tooie_practice_range(player, TOOIE_PRACTICE_PLAYER_BYTES))
    {
        return 0;
    }
    state = *(volatile const unsigned int*)(player + TOOIE_PRACTICE_PLAYER_STATE);
    return tooie_practice_range(state, TOOIE_PRACTICE_STATE_BYTES);
}

/* Op 1: the original warp-pad transition minus the overlay entry, in gcgoto's order. */
TOOIE_INLINE unsigned int tooie_practice_transition(unsigned int map, unsigned int entrance)
{
    func_800A7990((int)map, (int)entrance, 1);
    func_800EA334(0);
    *(volatile unsigned char*)&D_801275C0 = 1u;
    return TOOIE_PRACTICE_REQUESTED;
}

/* Op 2: the form dispatch's original getters and its validity condition, evaluated in the retired short-circuit
   order; it reports which disjunct stopped it, and packs the map, entrance and index the native commit needs. */
TOOIE_INLINE unsigned int tooie_practice_form_prepare(unsigned int target, unsigned int scene_map)
{
    unsigned int map = func_800EA05C() & 0xFFFFu;
    int entrance = (short)func_800EA090();
    unsigned int index = func_800F54E4();
    unsigned int outcome;
    unsigned int index_code = index < 2u ? index : TOOIE_PRACTICE_INDEX_INVALID;
    unsigned int entrance_field = (entrance >= 0 && entrance <= 255) ? (unsigned int)entrance : 0u;
    if (map != scene_map)
    {
        outcome = TOOIE_PRACTICE_DIFFERENT_MAP;
    }
    else if (entrance < 0 || entrance > 255)
    {
        outcome = TOOIE_PRACTICE_INVALID_ENTRANCE;
    }
    else if (index >= 2u)
    {
        outcome = TOOIE_PRACTICE_MISSING_PLAYER_INDEX;
    }
    else if (tooie_practice_player(index) == 0u)
    {
        outcome = TOOIE_PRACTICE_MISSING_PLAYER_POINTER;
    }
    else if ((unsigned int)func_800F5410((int)index) == target)
    {
        outcome = TOOIE_PRACTICE_ALREADY_IN_FORM;
    }
    else
    {
        outcome = TOOIE_PRACTICE_READY;
    }
    return outcome | (index_code << TOOIE_PRACTICE_INDEX_SHIFT) | (entrance_field << TOOIE_PRACTICE_ENTRANCE_SHIFT) |
           (map << TOOIE_PRACTICE_MAP_SHIFT);
}

/* Op 3: the completion's behavior readiness of the captured player, then that index's form. */
TOOIE_INLINE unsigned int tooie_practice_observe_form(unsigned int player, unsigned int index)
{
    unsigned int form;
    if (!tooie_practice_behavior_ready(player))
    {
        return TOOIE_PRACTICE_NOT_READY;
    }
    form = (unsigned int)func_800F5410((int)index);
    return TOOIE_PRACTICE_FORM_READ | ((form & 0xFFu) << TOOIE_PRACTICE_FORM_SHIFT);
}

/* a0 = TOOIE_PRACTICE_OP_*, a1/a2 = that op's arguments. v0 = its answer, or TOOIE_PRACTICE_REFUSED. */
TOOIE_ORDINARY_OPERATION unsigned int tooie_ordinary_practice_operate(unsigned int op, unsigned int first,
                                                                       unsigned int second)
{
    if (op == TOOIE_PRACTICE_OP_TRANSITION)
    {
        return tooie_practice_transition(first, second);
    }
    if (op == TOOIE_PRACTICE_OP_FORM_PREPARE)
    {
        return tooie_practice_form_prepare(first, second);
    }
    if (op == TOOIE_PRACTICE_OP_OBSERVE_FORM)
    {
        return tooie_practice_observe_form(first, second);
    }
    if (op == TOOIE_PRACTICE_OP_OBSERVE_BEHAVIOR)
    {
        return (unsigned int)bs_getCurrentState(first);
    }
    return TOOIE_PRACTICE_REFUSED;
}
