/* Ordinary guest-C session reader: the current player file, Save Progress admission, the game-state part of the
   shared-camera interpolation policy, the nest body's cached child radius and the Practice admission, each decided
   from original game state.

   Native hooks ask one question each through the context-restoring adapter in src/ordinary_session.hpp:
     tooie_cheats_tick (src/game_features.cpp, bainput_update entry)            TOOIE_SESSION_QUERY_PLAYER_FILE
     tooie_save_progress_pause_tick (src/save_progress.cpp, gcnewpause_entrypoint_2 entry)
                                                                                TOOIE_SESSION_QUERY_SAVE_PROGRESS
     model_draw_end (src/model_interpolation.cpp, func_800DE498 exit)           TOOIE_SESSION_QUERY_SHARED_CAMERA
     nest_body_draw_begin (src/model_interpolation.cpp, before func_800DE448 in func_80800898_chnests)
                                                                                TOOIE_SESSION_QUERY_NEST_CHILD_RADIUS
     Practice Travel tick (src/practice_travel.cpp, bainput_update entry)       TOOIE_SESSION_QUERY_PLAYER_FILE
     Practice form tick (src/practice_forms.cpp, bainput_update entry)          TOOIE_SESSION_QUERY_PRACTICE_GAMEPLAY
     Practice ticks and form override hooks (src/practice_travel.cpp, src/practice_forms.cpp; O15c)
                                                                                TOOIE_SESSION_QUERY_PRACTICE_* 6-10
   Native keeps only host state and host services: readout generations and the request queue, the Save Progress
   request lifetime and persistence receipt, interpolation execution, the nest one-shot marker with its f32 clamp and
   frustum radius register write, and the Practice request lifetime. It reads no game memory for these decisions.

   Original data (Allomgie A7 7f7beddac98802b2a9002eeb2fdaf06b0f219890; extern references only, no storage here):
     D_8012762C  current level byte, written by gclevel_entrypoint_2 (src/overlays/gc/level.c).
     D_8012B3F1  active save slot, returned by func_800D37F0 and written by func_800D37C0, func_800D37D4,
                 func_800D37FC and func_800D389C (src/core2/1EAD060.c).
     D_8012B3F2  game type, compared by func_800D3934, func_800D3948 and func_800D395C (src/core2/1EAD060.c).
     D_80127760  front-end mode; mode 2 routes through gsattract. No A7 C source names this byte.
     D_80136EE0  the actor-metadata vector pointer (O15b): one word, the address the retired native nest code read.
                 Its original ELF row is a Root measurement (render_wrapper_contract.py SESSION_MEASURED_REFERENCES).
     D_801275C0  (O15c) the Practice transition byte, 0x80127194 + 0x42C (set by gcgoto_entrypoint_14, overlays/gc).
     D_80132DC2  (O15c) the current map half that func_800EA05C returns (src/core2/1EC3810.c).
     D_80132DC8  (O15c) the current entrance half that func_800EA090 returns (src/core2/1EC3810.c).
     D_80135490  (O15c) the two-entry PlayerState* table func_800F5410 indexes (src/core2/1ECE0B0.c); reviewed
                 extent 8 (render_wrapper_contract.py PRACTICE_TABLE_EXTENTS).
   PauseState (Wiseguy deps/banjo-tooie/include/gc/newpause.h): PageIndex +0x0, ExitType +0x2, unkE +0xE.

   The data are read directly, never through an original getter: a direct read is not a call, so this reader has
   no lifecycle poll and cannot unwind inside model_draw_end or nest_body_draw_begin, which are noexcept. Each value is
   one the retired native code read at the same hook, so every read moment is unchanged.

   Every other address the nest query reads is a pointer found in game memory. Each is admitted first by the retired
   native rule (model_interpolation.cpp physical_address with read_word/read_half): a KSEG0 or KSEG1 address whose
   physical part lies inside the 8 MB RDRAM, aligned to the read width and wholly inside RDRAM. A recompiled guest load
   translates an address exactly as the retired native MEM_W/MEM_HU did, so an admitted read returns the same bytes.

   Preserved admission (Master3 STOP-1 ruling, recorded): a level byte is supported when it is below 0x0F, or below
   0x1C and not 0x11. This wider retired native rule is kept as the current accepted behavior. Its recorded divergence:
   the original save manager predicate func_800D3770 (src/core2/1EAD060.c) admits only 0x0F..0x1B excluding 0x11.

   Contract: ordinary_features.h session block. Integer-only C with no switch, compiled with -fno-jump-tables, so it
   adds no literal pool, jump table or guest storage; any .rodata, .data or .bss it emitted would land in heap.ld's
   .forbidden and refuse the link. The retired 64-bit nest sums are the u32 overflow builtins (no 64-bit arithmetic,
   so no libcall). */
#include "ordinary_features.h"

/* Not an original replacement: the sole function of its own executable helper section (never .recomp_patch, which
   N64Recomp strict patch mode reserves for same-named original replacements). heap.ld places it. */
#define TOOIE_ORDINARY_OPERATION __attribute__((section(TOOIE_ORDINARY_SESSION_OPERATION_SECTION), noinline))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* Original data: extern references only. */
extern unsigned char D_8012762C;
extern signed char D_8012B3F1;
extern unsigned char D_8012B3F2;
extern unsigned char D_80127760;
extern unsigned int D_80136EE0;
extern unsigned char D_801275C0;
extern unsigned short D_80132DC2;
extern unsigned short D_80132DC8;
extern unsigned int D_80135490[2];

_Static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4, "o32 word width");
_Static_assert(sizeof(void*) == 4, "o32 pointer width");
_Static_assert(sizeof(signed char) == 1 && sizeof(unsigned char) == 1, "byte width");
_Static_assert(sizeof(unsigned short) == 2, "half width");

/* The retired native level rule, unchanged. */
TOOIE_INLINE int tooie_session_supported_level(unsigned int level)
{
    int below_0x0f = level < 0x0Fu;
    int listed_level = (level < 0x1Cu) && (level != 0x11u);
    return below_0x0f || listed_level;
}

/* The current player file's save slot, or -1 when the level has no player file. */
TOOIE_INLINE int tooie_session_player_file(void)
{
    unsigned int level = D_8012762C;
    int slot = D_8012B3F1;
    if (!tooie_session_supported_level(level))
    {
        return -1;
    }
    return slot;
}

/* Save Progress admission: the original main options page first, then a current player file. */
TOOIE_INLINE unsigned int tooie_session_save_progress(unsigned int pause_state)
{
    const unsigned char* pause = (const unsigned char*)pause_state;
    int main_page = pause[TOOIE_SESSION_PAUSE_PAGE_INDEX] == TOOIE_SESSION_PAUSE_MAIN_PAGE;
    int not_exiting = pause[TOOIE_SESSION_PAUSE_EXIT_TYPE] == 0u;
    int not_confirming = pause[TOOIE_SESSION_PAUSE_CONFIRMATION] == 0u;
    int player_file;
    if (!(main_page && not_exiting && not_confirming))
    {
        return TOOIE_SESSION_SAVE_NOT_MAIN_PAGE;
    }
    player_file = tooie_session_player_file();
    if (player_file == -1)
    {
        return TOOIE_SESSION_SAVE_UNAVAILABLE;
    }
    return TOOIE_SESSION_SAVE_ADMITTED;
}

/* The game-state part of the shared-camera policy: a supported level, a player file or a recorded attract demo, and
   not game type 3. Front-end mode 2 routes through gsattract; a valid glrecord sample distinguishes an in-world
   recorded demo from its title/intro sequence (the sample is reset at each input record boundary and on EOF). That
   replay-record fact is native-observed (replay_timing) and arrives as the argument. */
TOOIE_INLINE unsigned int tooie_session_shared_camera(unsigned int replay_record_available)
{
    unsigned int level = D_8012762C;
    int slot = D_8012B3F1;
    unsigned int game_type = D_8012B3F2;
    unsigned int frontend_mode = D_80127760;
    int gameplay_level = tooie_session_supported_level(level);
    int recorded_demo = (frontend_mode == 2u) && (replay_record_available != 0u);
    int player_or_demo = (slot >= 0) || recorded_demo;
    int ordinary_game_type = game_type != 3u;
    if (gameplay_level && player_or_demo && ordinary_game_type)
    {
        return 1u;
    }
    return 0u;
}

/* Whether width (2 or 4) bytes at address may be read: the retired native address rule, unchanged. */
TOOIE_INLINE int tooie_session_readable(unsigned int address, unsigned int width)
{
    unsigned int region = address & TOOIE_SESSION_REGION_MASK;
    unsigned int physical = address & TOOIE_SESSION_PHYSICAL_MASK;
    int mapped = (region == TOOIE_SESSION_KSEG0) || (region == TOOIE_SESSION_KSEG1);
    if (!mapped || physical >= TOOIE_SESSION_RDRAM_BYTES)
    {
        return 0;
    }
    if ((physical & (width - 1u)) != 0u || physical > TOOIE_SESSION_RDRAM_BYTES - width)
    {
        return 0;
    }
    return 1;
}

TOOIE_INLINE unsigned int tooie_session_word(unsigned int address)
{
    return *(const unsigned int*)address;
}

TOOIE_INLINE unsigned int tooie_session_half(unsigned int address)
{
    return *(const unsigned short*)address;
}

/* The nest body's cached child radius (O15b), or TOOIE_SESSION_NEST_NONE. actor is the original Actor whose body
   func_80800898_chnests is about to draw; native has already checked its register-only anchor (position == actor+4).
   Step for step the retired native decision: the linked model word at actor+0 (model_interpolation.cpp
   nest_body_draw_begin), then its child metadata entry in the actor-metadata vector (nest_visibility_policy.hpp
   cached_child_radius). Game code initializes that entry lazily; this reads an initialized entry only and writes
   nothing. A cached radius of 0 is no radius, as before. */
TOOIE_INLINE unsigned int tooie_session_nest_child_radius(unsigned int actor)
{
    unsigned int linked;
    unsigned int child_index;
    unsigned int vector;
    unsigned int stride;
    unsigned int begin;
    unsigned int end;
    unsigned int memend;
    unsigned int offset;
    unsigned int metadata;
    unsigned int limit;
    if (!tooie_session_readable(actor, 4u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    linked = tooie_session_word(actor);
    if (linked == 0u || linked > 0xFFFFFFFFu - TOOIE_SESSION_NEST_CHILD_INDEX)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (!tooie_session_readable(linked + TOOIE_SESSION_NEST_CHILD_INDEX, 2u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    child_index = tooie_session_half(linked + TOOIE_SESSION_NEST_CHILD_INDEX);
    vector = D_80136EE0;
    if (vector == 0u || vector > 0xFFFFFFFFu - TOOIE_SESSION_NEST_VECTOR_MEMEND)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (!tooie_session_readable(vector, 4u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    stride = tooie_session_word(vector);
    if (!tooie_session_readable(vector + TOOIE_SESSION_NEST_VECTOR_BEGIN, 4u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    begin = tooie_session_word(vector + TOOIE_SESSION_NEST_VECTOR_BEGIN);
    if (!tooie_session_readable(vector + TOOIE_SESSION_NEST_VECTOR_END, 4u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    end = tooie_session_word(vector + TOOIE_SESSION_NEST_VECTOR_END);
    if (!tooie_session_readable(vector + TOOIE_SESSION_NEST_VECTOR_MEMEND, 4u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    memend = tooie_session_word(vector + TOOIE_SESSION_NEST_VECTOR_MEMEND);
    if (stride < TOOIE_SESSION_NEST_METADATA_BYTES || begin > end || end > memend)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    /* The retired 64-bit sums: a u32 overflow of any step is a 64-bit sum above 0xFFFFFFFF, which the retired code
       refused too (end <= 0xFFFFFFFF), so each overflow refuses here. */
    if (__builtin_mul_overflow(child_index >> 5, stride, &offset))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (__builtin_add_overflow(begin, offset, &metadata))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (__builtin_add_overflow(metadata, stride, &limit) || limit > end)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (!tooie_session_readable(metadata, 4u) || tooie_session_word(metadata) != linked)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (!tooie_session_readable(metadata + TOOIE_SESSION_NEST_INITIALIZED, 2u) ||
        tooie_session_half(metadata + TOOIE_SESSION_NEST_INITIALIZED) == 0u)
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    if (!tooie_session_readable(metadata + TOOIE_SESSION_NEST_RADIUS, 2u))
    {
        return TOOIE_SESSION_NEST_NONE;
    }
    return tooie_session_half(metadata + TOOIE_SESSION_NEST_RADIUS);
}

/* Practice admission (O15b): bit GAMEPLAY is the player-file rule (a supported level with a save slot >= 0), the rule
   both Practice ticks dispatch under; bit MULTIPLAYER is game type 3, the separate multiplayer preload branch that a
   form reload refuses and names in its failure label. */
TOOIE_INLINE unsigned int tooie_session_practice_gameplay(void)
{
    unsigned int answer = 0u;
    if (tooie_session_player_file() >= 0)
    {
        answer |= TOOIE_SESSION_PRACTICE_GAMEPLAY;
    }
    if (D_8012B3F2 == 3u)
    {
        answer |= TOOIE_SESSION_PRACTICE_MULTIPLAYER;
    }
    return answer;
}

/* O15c Practice leaf reads: the reads the native Practice ticks and override hooks make between the guest Practice
   operation's calls (patches/game/ordinary_practice.c), each at the moment the retired native code made it. Each is one
   volatile load, so the compiler neither drops, merges, reorders nor speculates it, and a short-circuited read is
   never made. */
TOOIE_INLINE unsigned int tooie_session_practice_busy(void)
{
    return *(volatile const unsigned char*)&D_801275C0;
}

TOOIE_INLINE unsigned int tooie_session_practice_reload_map(void)
{
    return *(volatile const unsigned short*)&D_80132DC2;
}

/* The game half of the retired expected_activation_active: the map, then (only when it matched) the entrance. The
   entrance is compared as its 16-bit pattern, which is the retired s16 comparison. */
TOOIE_INLINE unsigned int tooie_session_practice_reload_target(unsigned int target)
{
    unsigned int map = *(volatile const unsigned short*)&D_80132DC2;
    if (map != (target & 0xFFFFu))
    {
        return 0u;
    }
    if (*(volatile const unsigned short*)&D_80132DC8 != (target >> TOOIE_SESSION_PRACTICE_ENTRANCE_SHIFT))
    {
        return 0u;
    }
    return 1u;
}

/* The player-table entry of a controlled index 0 or 1, or 0. R6: both entries are read first, each by the one
   fixed-form table-word read TOOIE_GUEST_TABLE_WORD (ordinary_features.h: lui/lw at %lo(D_80135490+0), then +4,
   the relocated LW at addend 0 and 4 of the reviewed two-entry extent), and only then does the index select a value,
   exactly as the Practice operation's tooie_practice_player. The earlier form (one volatile load in each of two
   sibling branches) is the one the Practice operation's round r1 tail-merged into a computed index. Entry 1 is read
   even for index 0 and no read is conditional: both are side-effect-free reads of guest RAM inside the reviewed
   extent at the moment of this query, and the returned value is unchanged. */
TOOIE_INLINE unsigned int tooie_session_practice_player(unsigned int index)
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

TOOIE_INLINE unsigned int tooie_session_practice_arrived_entrance(void)
{
    int entrance = *(volatile const short*)&D_80132DC8;
    return (unsigned int)entrance;
}

/* a0 = TOOIE_SESSION_QUERY_*, a1 = that query's argument. v0 = its answer, or TOOIE_SESSION_ANSWER_REFUSED. */
TOOIE_ORDINARY_OPERATION unsigned int tooie_ordinary_session_operate(unsigned int query, unsigned int argument)
{
    if (query == TOOIE_SESSION_QUERY_PLAYER_FILE)
    {
        int slot = tooie_session_player_file();
        return (unsigned int)slot;
    }
    if (query == TOOIE_SESSION_QUERY_SAVE_PROGRESS)
    {
        return tooie_session_save_progress(argument);
    }
    if (query == TOOIE_SESSION_QUERY_SHARED_CAMERA)
    {
        return tooie_session_shared_camera(argument);
    }
    if (query == TOOIE_SESSION_QUERY_NEST_CHILD_RADIUS)
    {
        return tooie_session_nest_child_radius(argument);
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_GAMEPLAY)
    {
        return tooie_session_practice_gameplay();
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_TRANSITION_BUSY)
    {
        return tooie_session_practice_busy();
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_RELOAD_MAP)
    {
        return tooie_session_practice_reload_map();
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_RELOAD_TARGET)
    {
        return tooie_session_practice_reload_target(argument);
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_PLAYER)
    {
        return tooie_session_practice_player(argument);
    }
    if (query == TOOIE_SESSION_QUERY_PRACTICE_ARRIVED_ENTRANCE)
    {
        return tooie_session_practice_arrived_entrance();
    }
    return TOOIE_SESSION_ANSWER_REFUSED;
}
