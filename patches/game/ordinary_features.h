/* Ordinary guest-owner contracts shared by patch-image C and native C++.

   Only plain integer and string-literal macros live here: no types, storage, functions or A7 headers, so the header compiles
   unchanged under the MIPS guest profile (-nostdinc) and in native translation units.

   This file is shared by two packages. Each package owns only its own marked block. */
#ifndef TOOIE_ORDINARY_FEATURES_H
#define TOOIE_ORDINARY_FEATURES_H

/* ---- BEGIN cheats/progression block (worker B; ordinary_cheats.c, ordinary_progression.c,
        src/game_features.cpp cheats/progression region) ---- */

/* Outcome word returned in v0 by tooie_ordinary_cheats_operate and tooie_ordinary_progression_operate.
   Bits 0..7 carry exactly one outcome; the remaining defined bits are independent report flags. */
#define TOOIE_ORDINARY_OUTCOME_MASK 0x000000FFu
#define TOOIE_ORDINARY_OUTCOME_IDLE 0u      /* no request was carried; nothing was applied or refused */
#define TOOIE_ORDINARY_OUTCOME_APPLIED 1u   /* original mutation made and its postcondition re-read true */
#define TOOIE_ORDINARY_OUTCOME_UNCHANGED 2u /* already in the requested state; no mutation */
#define TOOIE_ORDINARY_OUTCOME_REJECTED 3u  /* guest applicability refused before any mutation */
#define TOOIE_ORDINARY_OUTCOME_FAILED 4u    /* mutation attempted (maybe partially); postcondition not met */
/* The operation re-read and published a complete readout through its publication import this call. */
#define TOOIE_ORDINARY_FLAG_SCANNED 0x00000100u
/* Cheat only: the original `available` flag was clear (counts a locked-request refusal). */
#define TOOIE_ORDINARY_FLAG_LOCKED 0x00000200u
/* The operation touched the original HoneyKing active bit shared by both readouts; the other readout must be
   re-read this tick. Cheats op: refresh progression. Progression op: refresh cheats. */
#define TOOIE_ORDINARY_FLAG_REFRESH_PROGRESSION 0x00000400u
#define TOOIE_ORDINARY_FLAG_REFRESH_CHEATS 0x00000800u
/* Progression op only, outer tree only: the Jiggy checklist readout was read and published this call. */
#define TOOIE_ORDINARY_FLAG_JIGGY_SCANNED 0x00001000u

/* Each operation is the sole function of its own executable helper section, never .recomp_patch: N64Recomp's
   strict patch mode admits only same-named original replacements there. */
#define TOOIE_ORDINARY_CHEATS_OPERATION_SECTION ".tooie_ordinary_cheats_operations"
#define TOOIE_ORDINARY_PROGRESSION_OPERATION_SECTION ".tooie_ordinary_progression_operations"

/* Request word (a0) of both operations. Zero carries no request. */
#define TOOIE_ORDINARY_REQUEST_PRESENT 0x80000000u
/* Cheats request: original cheat index 1..12 in bits 0..7, then the two request bits. */
#define TOOIE_ORDINARY_CHEAT_INDEX_MASK 0x000000FFu
#define TOOIE_ORDINARY_CHEAT_ENABLE 0x00000100u
#define TOOIE_ORDINARY_CHEAT_UNLOCK 0x00000200u
/* Progression request: tooie::features::ProgressionAction value in bits 0..7. */
#define TOOIE_ORDINARY_PROGRESSION_ACTION_MASK 0x000000FFu
/* Operation flags word (cheats a1, progression a3). */
#define TOOIE_ORDINARY_OPERATE_REFRESH 0x00000001u
/* Progression flags only, outer tree only (the release tree has no Jiggy checklist): read the checklist this tick. */
#define TOOIE_ORDINARY_OPERATE_JIGGY_CHECKLIST 0x00000002u

/* tooie_cheats_publish_status(a0 = cheat 1..12, a1 = bits). */
#define TOOIE_CHEAT_STATUS_TYPEABLE 0x1u
#define TOOIE_CHEAT_STATUS_AVAILABLE 0x2u
#define TOOIE_CHEAT_STATUS_ACTIVE 0x4u
#define TOOIE_CHEAT_COUNT 12u
#define TOOIE_CHEAT_HONEY_KING 9u

/* tooie_progression_publish(a0 = field, a1 = index, a2 = value). Indexed fields name their index range. */
#define TOOIE_PROGRESSION_FIELD_MOVE 0u                  /* index 0..28 (kMoves order), value 0/1 */
#define TOOIE_PROGRESSION_FIELD_WORLD 1u                 /* index 0..8, value 0/1 */
#define TOOIE_PROGRESSION_FIELD_BOSS 2u                  /* index 0..12, value 0/1 */
#define TOOIE_PROGRESSION_FIELD_BOSS_EDIT_AVAILABLE 3u   /* index 0..12, value 0/1 */
#define TOOIE_PROGRESSION_FIELD_NOTES 4u
#define TOOIE_PROGRESSION_FIELD_JIGGIES 5u
#define TOOIE_PROGRESSION_FIELD_HONEYCOMBS 6u
#define TOOIE_PROGRESSION_FIELD_JINJOS 7u
#define TOOIE_PROGRESSION_FIELD_JINJO_FAMILIES 8u
#define TOOIE_PROGRESSION_FIELD_JINJO_FAMILY_REWARDS 9u
#define TOOIE_PROGRESSION_FIELD_CURRENT_HEALTH 10u
#define TOOIE_PROGRESSION_FIELD_HEALTH_CAPACITY 11u
#define TOOIE_PROGRESSION_FIELD_HEALTH_UPGRADE_LEVEL 12u
#define TOOIE_PROGRESSION_FIELD_MAX_HEALTH_CAPACITY 13u
#define TOOIE_PROGRESSION_FIELD_HUB_CONNECTIONS_OPEN 14u
#define TOOIE_PROGRESSION_FIELD_HUB_CONNECTION_TOTAL 15u
#define TOOIE_PROGRESSION_FIELD_GI_FRONT_DOOR_OPEN 16u
#define TOOIE_PROGRESSION_FIELD_TRAIN_STATION 17u        /* index 0..5, value 0/1 */
#define TOOIE_PROGRESSION_FIELD_SILOS_UNLOCKED 18u
#define TOOIE_PROGRESSION_FIELD_SILO_TOTAL 19u
#define TOOIE_PROGRESSION_FIELD_WARP_PADS_ACTIVE 20u     /* index 0..8 */
#define TOOIE_PROGRESSION_FIELD_WARP_PAD_TOTAL 21u       /* index 0..8 */
#define TOOIE_PROGRESSION_FIELD_SELECTED_EGG_ITEM 22u
#define TOOIE_PROGRESSION_FIELD_SELECTED_EGG_AMMO 23u
#define TOOIE_PROGRESSION_FIELD_SELECTED_EGG_CAPACITY 24u
#define TOOIE_PROGRESSION_FIELD_INVINCIBLE 25u
#define TOOIE_PROGRESSION_FIELD_COUNT 26u

/* Guest completion totals. Native static_asserts these equal tooie::features::ProgressionReadout defaults. */
#define TOOIE_PROGRESSION_MOVE_COUNT 29u
#define TOOIE_PROGRESSION_WORLD_COUNT 9u
#define TOOIE_PROGRESSION_BOSS_COUNT 13u
#define TOOIE_PROGRESSION_TRAIN_STATION_COUNT 6u
#define TOOIE_PROGRESSION_NOTE_TOTAL 900u
#define TOOIE_PROGRESSION_JIGGY_TOTAL 90u
#define TOOIE_PROGRESSION_HONEYCOMB_TOTAL 25u
#define TOOIE_PROGRESSION_JINJO_TOTAL 45u
#define TOOIE_PROGRESSION_JINJO_FAMILY_TOTAL 9u
#define TOOIE_PROGRESSION_JINJO_FAMILY_REWARD_TOTAL 9u
#define TOOIE_PROGRESSION_HEALTH_UPGRADE_TOTAL 5u
#define TOOIE_PROGRESSION_MAX_HEALTH_CAPACITY 10u
#define TOOIE_PROGRESSION_HUB_CONNECTION_TOTAL 5u
#define TOOIE_PROGRESSION_SILO_TOTAL 7u

/* tooie_progression_get_boss_environment() v0: native-observed facts only (host cutscene mirror and the scene
   observer snapshot). Arena policy is guest-owned. */
#define TOOIE_BOSS_ENV_CUTSCENE 0x1u
#define TOOIE_BOSS_ENV_ACTIVATION 0x2u
#define TOOIE_BOSS_ENV_MAP_AVAILABLE 0x4u
#define TOOIE_BOSS_ENV_MAP_SHIFT 16u

/* The original core2 callsite whose gcegg entrypoint table func_80094B14 resolves (0x80094B24). The native
   egg-callsite transports push/pop exactly this value. */
#define TOOIE_PROGRESSION_EGG_CALLSITE 0x80094B24u

/* Jiggy checklist readout (outer tree only). The guest reads the 90 original type-1 collected flags 0x250..0x2A9 in
   record order (the rule jiggy_checklist.cpp's catalog static_assert pins), then func_800D035C(1). It publishes
   tooie_jiggy_checklist_publish(a0 = index, a1 = value): indices 0..2 are 32-entry bit words (entry i is bit i%32 of
   word i/32; word 2 holds entries 64..89 only), index 3 is the original count. */
#define TOOIE_JIGGY_CHECKLIST_FIRST_FLAG 0x250u
#define TOOIE_JIGGY_CHECKLIST_ENTRY_COUNT 90u
#define TOOIE_JIGGY_CHECKLIST_WORDS 3u
#define TOOIE_JIGGY_CHECKLIST_COUNT_INDEX 3u

/* ---- END cheats/progression block ---- */

/* ---- BEGIN session block (O15; ordinary_session.c, src/ordinary_session.hpp) ---- */

/* The guest session reader is the sole function of its own executable helper section (heap.ld), never .recomp_patch. */
#define TOOIE_ORDINARY_SESSION_OPERATION_SECTION ".tooie_ordinary_session_operations"

/* tooie_ordinary_session_operate: a0 = query, a1 = that query's argument, v0 = the answer. */
#define TOOIE_SESSION_QUERY_PLAYER_FILE 1u       /* a1 unused; v0 = the current player file's save slot, or -1 */
#define TOOIE_SESSION_QUERY_SAVE_PROGRESS 2u     /* a1 = original PauseState address; v0 = TOOIE_SESSION_SAVE_* */
#define TOOIE_SESSION_QUERY_SHARED_CAMERA 3u     /* a1 = native replay-record fact 0/1; v0 = 1 admitted, 0 not */
#define TOOIE_SESSION_QUERY_NEST_CHILD_RADIUS 4u /* O15b: a1 = original Actor; v0 = cached radius 1..0xFFFF, or 0 */
#define TOOIE_SESSION_QUERY_PRACTICE_GAMEPLAY 5u /* O15b: a1 unused; v0 = TOOIE_SESSION_PRACTICE_* bits */
/* O15c Practice leaf reads (the reads the Practice ticks and form override hooks make between the guest Practice
   operation's calls). */
#define TOOIE_SESSION_QUERY_PRACTICE_TRANSITION_BUSY 6u  /* a1 unused; v0 = the transition byte D_801275C0 */
#define TOOIE_SESSION_QUERY_PRACTICE_RELOAD_MAP 7u       /* a1 unused; v0 = the u16 D_80132DC2 */
#define TOOIE_SESSION_QUERY_PRACTICE_RELOAD_TARGET 8u    /* a1 = map | entrance << 16; v0 = 1 when D_80132DC2 is
                                                           the map and then D_80132DC8 the entrance, else 0 */
#define TOOIE_SESSION_QUERY_PRACTICE_PLAYER 9u           /* a1 = index; v0 = D_80135490[index] for 0 or 1, else 0 */
#define TOOIE_SESSION_QUERY_PRACTICE_ARRIVED_ENTRANCE 10u /* a1 unused; v0 = the s16 D_80132DC8, sign-extended */
#define TOOIE_SESSION_PRACTICE_ENTRANCE_SHIFT 16u          /* the entrance half of the reload-target argument */
/* An unknown query. Read as a player file it means none; read as a nest radius or a Practice answer it means
   none as well (src/ordinary_session.hpp maps it so). */
#define TOOIE_SESSION_ANSWER_REFUSED 0xFFFFFFFFu

/* TOOIE_SESSION_QUERY_SAVE_PROGRESS answers. */
#define TOOIE_SESSION_SAVE_NOT_MAIN_PAGE 0u /* not the original main options page: no request state changes */
#define TOOIE_SESSION_SAVE_UNAVAILABLE 1u   /* the main page without a current player file: the request is refused */
#define TOOIE_SESSION_SAVE_ADMITTED 2u      /* the main page with a current player file: the request may be submitted */

/* Original PauseState bytes of the main options page (Wiseguy include/gc/newpause.h). */
#define TOOIE_SESSION_PAUSE_PAGE_INDEX 0x0u   /* PageIndex */
#define TOOIE_SESSION_PAUSE_EXIT_TYPE 0x2u    /* ExitType */
#define TOOIE_SESSION_PAUSE_CONFIRMATION 0xEu /* unkE, the confirmation state */
#define TOOIE_SESSION_PAUSE_MAIN_PAGE 2u      /* PageIndex of the main page (gcnewpause_entrypoint_2 case 0x1) */

/* TOOIE_SESSION_QUERY_PRACTICE_GAMEPLAY answer bits (O15b; the Practice Travel and form ticks). */
#define TOOIE_SESSION_PRACTICE_GAMEPLAY 0x1u    /* a supported level with a save slot >= 0 (the player-file rule) */
#define TOOIE_SESSION_PRACTICE_MULTIPLAYER 0x2u /* game type 3, the separate multiplayer preload branch */

/* TOOIE_SESSION_QUERY_NEST_CHILD_RADIUS (O15b): the retired native decision's address rule and layout
   (src/model_interpolation.cpp physical_address/read_word/read_half, src/nest_visibility_policy.hpp). */
#define TOOIE_SESSION_NEST_NONE 0u                 /* no usable cached child radius */
#define TOOIE_SESSION_REGION_MASK 0xE0000000u
#define TOOIE_SESSION_PHYSICAL_MASK 0x1FFFFFFFu
#define TOOIE_SESSION_KSEG0 0x80000000u
#define TOOIE_SESSION_KSEG1 0xA0000000u
#define TOOIE_SESSION_RDRAM_BYTES 0x00800000u      /* admitted physical extent */
#define TOOIE_SESSION_NEST_CHILD_INDEX 0x1Au       /* u16 in the linked model: metadata index << 5 */
#define TOOIE_SESSION_NEST_VECTOR_BEGIN 0x4u       /* vector words: stride +0x0, begin, end, memend */
#define TOOIE_SESSION_NEST_VECTOR_END 0x8u
#define TOOIE_SESSION_NEST_VECTOR_MEMEND 0xCu
#define TOOIE_SESSION_NEST_METADATA_BYTES 0x6Cu    /* smallest admitted stride */
#define TOOIE_SESSION_NEST_INITIALIZED 0x68u      /* u16, nonzero once game code filled the entry */
#define TOOIE_SESSION_NEST_RADIUS 0x6Au           /* u16 cached child radius; 0 is none */

/* ---- END session block ---- */

/* ---- BEGIN practice block (O15c; ordinary_practice.c, src/ordinary_practice.hpp) ---- */

/* The guest Practice operation is the sole function of its own executable helper section (heap.ld), never
   .recomp_patch. It is not a leaf: it calls its declared original callees, which may unwind. */
#define TOOIE_ORDINARY_PRACTICE_OPERATION_SECTION ".tooie_ordinary_practice_operations"

/* tooie_ordinary_practice_operate: a0 = op, a1/a2 = that op's arguments, v0 = the answer. */
#define TOOIE_PRACTICE_OP_TRANSITION 1u       /* a1 = map, a2 = entrance; v0 = TOOIE_PRACTICE_REQUESTED */
#define TOOIE_PRACTICE_OP_FORM_PREPARE 2u     /* a1 = target form, a2 = host scene map id; v0 = packed dispatch */
#define TOOIE_PRACTICE_OP_OBSERVE_FORM 3u     /* a1 = captured player, a2 = controlled index; v0 = NOT_READY or
                                                 FORM_READ | form << FORM_SHIFT */
#define TOOIE_PRACTICE_OP_OBSERVE_BEHAVIOR 4u /* a1 = the same captured player; v0 = bs_getCurrentState(player) */
#define TOOIE_PRACTICE_REFUSED 0xFFFFFFFFu    /* an unknown op: nothing is called or stored */

/* Op 1 answer. */
#define TOOIE_PRACTICE_REQUESTED 1u

/* Op 2 answer: the outcome in bits 0..5, the index code in bits 6..7, the entrance (0..255) in bits 8..15 and the map
   in bits 16..31. The outcome names the disjunct of the retired condition that stopped the evaluation. */
#define TOOIE_PRACTICE_OUTCOME_MASK 0x3Fu
#define TOOIE_PRACTICE_READY 1u
#define TOOIE_PRACTICE_DIFFERENT_MAP 2u
#define TOOIE_PRACTICE_INVALID_ENTRANCE 3u
#define TOOIE_PRACTICE_MISSING_PLAYER_INDEX 4u
#define TOOIE_PRACTICE_MISSING_PLAYER_POINTER 5u
#define TOOIE_PRACTICE_ALREADY_IN_FORM 6u
#define TOOIE_PRACTICE_INDEX_SHIFT 6u
#define TOOIE_PRACTICE_INDEX_MASK 0x3u
#define TOOIE_PRACTICE_INDEX_INVALID 2u        /* the index code of any controlled index >= 2 */
#define TOOIE_PRACTICE_ENTRANCE_SHIFT 8u
#define TOOIE_PRACTICE_MAP_SHIFT 16u

/* Op 3 answer. */
#define TOOIE_PRACTICE_NOT_READY 0u
#define TOOIE_PRACTICE_FORM_READ 1u
#define TOOIE_PRACTICE_FORM_SHIFT 8u

/* The retired native player_behavior_ready rule (src/practice_forms.cpp guest_range): an aligned address in
   [0x80000400, 0x80800000) whose extent fits; PlayerState is 0x124 bytes, its state pointer at +0x120, and
   bs_getCurrentState reads 8 bytes of that state. */
#define TOOIE_PRACTICE_RANGE_FIRST 0x80000400u
#define TOOIE_PRACTICE_RANGE_END 0x80800000u
#define TOOIE_PRACTICE_PLAYER_BYTES 0x124u
#define TOOIE_PRACTICE_PLAYER_STATE 0x120u
#define TOOIE_PRACTICE_STATE_BYTES 8u

/* R6: the one fixed-form read of a declared original table word, TOOIE_GUEST_TABLE_WORD(symbol, byte_offset), used
   by the Practice operation (ordinary_practice.c tooie_practice_player) and the session reader's Practice query
   (ordinary_session.c tooie_session_practice_player) for D_80135490 at byte offsets 0 and 4 only. byte_offset is a
   literal constant. In a MIPS guest compile it is one volatile asm statement, "lui r, %hi(symbol+offset)" then
   "lw r, %lo(symbol+offset)(r)", with a "memory" clobber: exactly the relocated LUI HI16 (addend high half 0) and LW
   LO16 (addend = offset) pair the reader rule admits as a table access (render_wrapper_validator._check_reader_only).
   Why asm: C cannot produce this form. LLVM's MIPS backend never folds a constant offset into a global's relocation
   (MipsTargetLowering::isOffsetFoldingLegal returns false), so &D_80135490[1] is materialized with addiu %lo and read
   at 4(reg): refused at B.2 in round r2 ("not a table access", addiu at +0x9c); in round r1 two branch-local loads
   were tail-merged into a computed index. No other inline asm exists in patches/game. Rejected: a new absolute name
   for 0x80135494 (no decomp extern names it, unlike D_801275C0's gcgoto extern, so it would be an invented analogue),
   and admitting addiu-materialized bases (it would widen a reviewed safety rule the plan forbids relaxing). BK's patches
   are plain C and its recompiler accepts any addressing; this fixed form exists only because of this project's reader
   rule. This is the one exception to this header's integer-macro rule: a macro only, no type, storage or function.
   The host (harness) compile gets the plain C read, so the harness tests the logic; the B.2-B.5 gates verify the
   instructions. */
#if defined(__mips__)
#define TOOIE_GUEST_TABLE_WORD(symbol, byte_offset)                                                                    \
    __extension__({                                                                                                  \
        unsigned int tooie_guest_table_word_;                                                                        \
        __asm__ volatile("lui %0, %%hi(" #symbol "+" #byte_offset ")\n\t"                                             \
                         "lw %0, %%lo(" #symbol "+" #byte_offset ")(%0)"                                              \
                         : "=r"(tooie_guest_table_word_)                                                             \
                         :                                                                                           \
                         : "memory");                                                                                \
        tooie_guest_table_word_;                                                                                     \
    })
#else
#define TOOIE_GUEST_TABLE_WORD(symbol, byte_offset)                                                                    \
    (*(volatile const unsigned int*)((const volatile unsigned char*)&(symbol) + (byte_offset)))
#endif

/* ---- END practice block ---- */

#endif
