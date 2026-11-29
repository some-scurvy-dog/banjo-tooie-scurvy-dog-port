/* Ordinary guest-C progression operation: readout, applicability, original mutation order and verification.

   The native tooie_cheats_tick (bainput_update entry) owns permission, the request queue, generations,
   lifecycle, the recursive execution mutex and readout publication. It consumes at most one request under its
   short lock, then calls this one operation once per tick while holding the execution mutex, through its
   context-restoring adapter, with the live PlayerState that bainput_update received in a0.

   Original sources (Allomgie A7):
     func_800DA298 / func_800DA3B8 / func_800DA544 / func_800DA564 / func_800DA7A8  src/core2/1EB3750.c
         flag read, flag write, flag set, packed field read, packed field write.
     func_800C6E38 (has ability), func_800C7010 (give all abilities), func_800C7074 (set one ability and its
         notification)                                                             src/core2/1EA0690.c
     func_800D035C (collected count), func_800D0894 (last record), func_800D0A80 (record -> collected flag),
         func_800D0C78 (collect one record), func_800D129C / func_800D1338 (Jinjo family size / collected)
                                                                                   src/core2/1EA9160.c
     func_800D24E8 (cached counter refresh)                                        src/core2/1EABAC0.c
     func_8008FD48 (current transformation)                                        src/core2/1E691A0.c
     func_800D4E18 / func_800D4E7C / func_800D4EB8 / func_800D4FB8 / func_800D517C (add, read, capacity, write,
         recompute health)                                                         src/core2/1EAE6C0.c
     func_80094510 (selected egg type) and _gcegg_entrypoint_5 (egg type -> item) as func_80094B14 calls them
                                                                                   src/core2/1E6B900.c
     func_800D1A04 / func_800D1A6C / func_800D1864 (item count, capacity, set count) src/core2/1EAAD80.c
     func_800D3DD0 / func_800D3E14 / func_800D3E40 / func_800D3F58 / func_800D3FD4 (HoneyKing invincibility)
                                                                                   src/core2/1EAD6C0.c
   Flag numbers are the source-identified rows documented beside each selector below.

   Contract: ordinary_features.h. A cooperative unwind raised by any original call propagates through the
   generated body unchanged: a bulk operation may be partially applied, and the native caller reports the
   consumed request as Failed, never retries it and forces a fresh readout next tick. */
#include "ordinary_features.h"

/* Not an original replacement: the sole function of its own executable helper section (never .recomp_patch, which
   N64Recomp strict patch mode reserves for same-named original replacements). heap.ld places it. */
#define TOOIE_ORDINARY_OPERATION __attribute__((section(TOOIE_ORDINARY_PROGRESSION_OPERATION_SECTION), noinline))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* Tree selection: the release tree has no Jiggy checklist owner, so its operation never reads or publishes one and
   ignores TOOIE_ORDINARY_OPERATE_JIGGY_CHECKLIST. The outer tree's copy of this file sets 1. */
#define TOOIE_ORDINARY_JIGGY_CHECKLIST 0

/* tooie::features::ProgressionAction values (src/game_features.hpp). */
#define TOOIE_PA_MOVE 0u
#define TOOIE_PA_ALL_MOVES 1u
#define TOOIE_PA_WORLD 2u
#define TOOIE_PA_ALL_WORLDS 3u
#define TOOIE_PA_ALL_NOTES 4u
#define TOOIE_PA_ALL_JIGGIES 5u
#define TOOIE_PA_ALL_HONEYCOMBS 6u
#define TOOIE_PA_MAX_HEALTH 7u
#define TOOIE_PA_REFILL_HEALTH 8u
#define TOOIE_PA_ALL_JINJOS 9u
#define TOOIE_PA_HUB_CONNECTIONS 10u
#define TOOIE_PA_ALL_SILOS 11u
#define TOOIE_PA_WORLD_WARP_PADS 12u
#define TOOIE_PA_ALL_WARP_PADS 13u
#define TOOIE_PA_BOSS_STATE 14u
#define TOOIE_PA_REFILL_SELECTED_EGGS 15u
#define TOOIE_PA_INVINCIBILITY 16u
#define TOOIE_PA_GI_FRONT_DOOR 17u
#define TOOIE_PA_TRAIN_STATION 18u
#define TOOIE_PA_ALL_TRAIN_STATIONS 19u

/* tooie::features::Boss rows with independent defeated state: Klungo1..Klungo3 are 0..2, ChilliBilli is 10. */
#define TOOIE_BOSS_KLUNGO3 2u
#define TOOIE_BOSS_CHILLI_BILLI 10u
#define TOOIE_BOSS_MINGY_JONGO 11u
#define TOOIE_BOSS_STATE_DEFEATED 0x100u

/* Original save flags (src/core2/1EB3750.c). */
extern int func_800DA298(int flag);
extern void func_800DA3B8(int flag, int set);
extern void func_800DA544(int flag);
extern int func_800DA564(int start, int length);
extern void func_800DA7A8(int start, int set, int length);
/* Abilities (src/core2/1EA0690.c). */
extern int func_800C6E38(int ability);
extern void func_800C7010(void);
extern void func_800C7074(int ability, int set);
/* Collectibles (src/core2/1EA9160.c, src/core2/1EABAC0.c). */
extern int func_800D035C(int type);
extern int func_800D0894(int type);
extern int func_800D0A80(int record, int type);
extern void func_800D0C78(int record, int type, int message);
extern int func_800D129C(int color);
extern int func_800D1338(int color);
extern int func_800D24E8(int counter, int total, int animate);
/* Health (src/core2/1E691A0.c, src/core2/1EAE6C0.c). */
extern int func_8008FD48(void);
extern void func_800D4E18(int transformation, int delta);
extern int func_800D4E7C(int slot);
extern int func_800D4EB8(int slot);
extern void func_800D4FB8(int slot, int value);
extern void func_800D517C(void);
/* Eggs and inventory (src/core2/1E6B900.c, src/core2/1EAAD80.c). */
extern int func_80094510(void *player);
extern int _gcegg_entrypoint_5(int egg_type);
extern int func_800D1A04(int item);
extern int func_800D1A6C(int item);
extern void func_800D1864(int item, int count, int refresh);
/* HoneyKing invincibility (src/core2/1EAD6C0.c). */
extern int func_800D3DD0(int cheat);
extern int func_800D3E14(int cheat);
extern int func_800D3E40(int cheat);
extern void func_800D3F58(int cheat, int enabled);
extern void func_800D3FD4(int apply);

/* Native transports (src/game_features.cpp); slots assigned in patches/game/heap.ld. Each reads no guest memory
   and calls no guest code. */
extern void tooie_progression_publish(unsigned int field, unsigned int index, unsigned int value);
extern unsigned int tooie_progression_get_boss_environment(void);
extern void tooie_progression_egg_callsite_push(void);
extern void tooie_progression_egg_callsite_pop(void);
#if TOOIE_ORDINARY_JIGGY_CHECKLIST
/* Outer only: stages one checklist word (ordinary_features.h); native publishes it after a normal return. */
extern void tooie_jiggy_checklist_publish(unsigned int index, unsigned int value);
#endif

_Static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4 && sizeof(void *) == 4, "o32 word widths");

/* One tick's re-read game state, in the guest's own frame. */
typedef struct
{
    unsigned int moves;          /* bit i: kMoves[i] learned */
    unsigned int worlds;         /* bit i: world i open */
    unsigned int bosses;         /* bit i: boss i defeated */
    unsigned int boss_edits;     /* bit i: boss i editable now */
    unsigned int trains;         /* bit i: station i unlocked */
    unsigned int notes, jiggies, honeycombs, jinjos, jinjo_families, jinjo_family_rewards;
    unsigned int current_health, health_capacity, health_upgrade_level;
    unsigned int hub_connections_open, gi_front_door_open, silos_unlocked;
    unsigned int warp_pads_active[TOOIE_PROGRESSION_WORLD_COUNT];
    unsigned int selected_egg_item, selected_egg_ammo, selected_egg_capacity;
    unsigned int invincible;
} TooieProgressionView;

/* ---- Source-identified selectors. -fno-jump-tables keeps every switch as branches, never .rodata. ---- */

/* kMoves order: AbilityIDs 0x14..0x16, then 0x19..0x32 (0x17/0x18 have no named save flag). */
TOOIE_INLINE int tooie_move_ability(unsigned int index)
{
    return (int)(index < 3u ? 0x14u + index : 0x19u + (index - 3u));
}

/* Inverse of tooie_move_ability; returns TOOIE_PROGRESSION_MOVE_COUNT when the ability is not listed. */
TOOIE_INLINE unsigned int tooie_move_index(unsigned int ability)
{
    if ((ability >= 0x14u) && (ability <= 0x16u))
    {
        return ability - 0x14u;
    }
    if ((ability >= 0x19u) && (ability <= 0x32u))
    {
        return ability - 0x19u + 3u;
    }
    return TOOIE_PROGRESSION_MOVE_COUNT;
}

/* FLAG_392_PROGRESS_OPENED_WORLD_MT through FLAG_39A: the nine contiguous Jiggywiggy world-open flags. */
TOOIE_INLINE int tooie_world_flag(unsigned int world)
{
    return (int)(0x392u + world);
}

/* Per-boss defeated flags. Eight are named completion flags in A7 gameflags.h; 0x36F/0x377/0x0E5/0x18C are UNK
   there. Mingy Jongo (11) has no independent flag: its readout is the collected Jiggy record flag 0x296. */
TOOIE_INLINE int tooie_boss_flag(unsigned int boss)
{
    switch (boss)
    {
    case 0: return 0x318;
    case 1: return 0x319;
    case 2: return 0x31A;
    case 3: return 0x36F;
    case 4: return 0x086;
    case 5: return 0x09C;
    case 6: return 0x377;
    case 7: return 0x0E5;
    case 8: return 0x18C;
    case 9: return 0x1D5;
    case 10: return 0x1D6;
    case 12: return 0x043;
    default: return 0;
    }
}

/* Verified retry-flow bits, cleared only when an encounter is reset so actor init takes its fresh-fight path. */
TOOIE_INLINE int tooie_boss_retry_flag(unsigned int boss)
{
    switch (boss)
    {
    case 0: return 0x0C1;
    case 1: return 0x1BA;
    case 2: return 0x0B7;
    case 3: return 0x088;
    case 4: return 0x179;
    case 5: return 0x17F;
    case 6: return 0x1AF;
    case 8: return 0x174;
    default: return 0;
    }
}

/* Named original boss maps whose encounter actor can be live (Targitzan's temple .. Chilli Billi). */
TOOIE_INLINE unsigned int tooie_boss_arena_map(unsigned int boss)
{
    switch (boss)
    {
    case 3: return 0x17Au;
    case 4: return 0x0D1u;
    case 5: return 0x0F9u;
    case 6: return 0x0FCu;
    case 7: return 0x112u;
    case 8: return 0x10Du;
    case 9: return 0x12Cu;
    case 10: return 0x12Bu;
    default: return 0u;
    }
}

/* Klungo's actor picks its fight from D_808038A0_chklungo: the three digger-tunnel / gatehouse maps. */
TOOIE_INLINE int tooie_klungo_arena(unsigned int map)
{
    return (map == 0x141u) || (map == 0x15Bu) || (map == 0x15Eu);
}

/* Physical traversal barriers: HFP entrance bridge, two Pine Grove door states, Pine Grove's Talon Torpedo
   boulder, CK drawbridge. */
TOOIE_INLINE int tooie_hub_connection_flag(unsigned int index)
{
    switch (index)
    {
    case 0: return 0x391;
    case 1: return 0x3E9;
    case 2: return 0x3EA;
    case 3: return 0x3F0;
    default: return 0x436;
    }
}

/* Factory main door: read at actor init, written after its opening animation. */
#define TOOIE_GI_FRONT_DOOR_FLAG 0x1AB

/* Station switch/door flags: chghostdoor, chdinotraindoorswitch, chfactoryroofbits, chlavatraindoorswitch,
   chicestationbits, chhagstraindoorswit. */
TOOIE_INLINE int tooie_train_station_flag(unsigned int station)
{
    switch (station)
    {
    case 0: return 0x096;
    case 1: return 0x164;
    case 2: return 0x163;
    case 3: return 0x1D0;
    case 4: return 0x1CF;
    default: return 0x403;
    }
}

/* chsilo marker indices 1..7 plus 0x32C; 0x334 is the separate tutorial flag and is never touched. */
TOOIE_INLINE int tooie_silo_flag(unsigned int index)
{
    return (int)(0x32Du + index);
}

/* chwarppad: five flag slots per world from 0x3AC; CCL and CK expose only two real pads. */
TOOIE_INLINE int tooie_warp_pad_flag(unsigned int world, unsigned int pad)
{
    return (int)(0x3ACu + world * 5u + pad);
}

TOOIE_INLINE unsigned int tooie_warp_pad_total(unsigned int world)
{
    return world < 7u ? 5u : 2u;
}

/* ---- Original operation helpers, all inlined into the one operation. ---- */

TOOIE_INLINE void tooie_progression_set_flag_once(int flag)
{
    if (func_800DA298(flag) == 0)
    {
        func_800DA544(flag);
    }
}

/* Completes one collectible type: every one-based record's exact collected flag (no per-item HUD/message
   events), then one cached-counter refresh for Jiggies (0xD6) and Notes (0xD0) with the final total. */
TOOIE_INLINE void tooie_progression_complete_collectible(int type)
{
    int last = func_800D0894(type);
    int record;
    for (record = 1; record <= last; record++)
    {
        tooie_progression_set_flag_once(func_800D0A80(record, type));
    }
    if ((type == 1) || (type == 6))
    {
        int total = func_800D035C(type);
        func_800D24E8(type == 6 ? 0xD0 : 0xD6, total, 0);
    }
}

/* Environment applicability of one editable boss, from native-observed facts and the guest arena policy. */
TOOIE_INLINE int tooie_boss_edit_safe(unsigned int boss, unsigned int environment)
{
    unsigned int map = environment >> TOOIE_BOSS_ENV_MAP_SHIFT;
    int map_available = (environment & TOOIE_BOSS_ENV_MAP_AVAILABLE) != 0;
    unsigned int arena;
    if ((environment & (TOOIE_BOSS_ENV_CUTSCENE | TOOIE_BOSS_ENV_ACTIVATION)) != 0)
    {
        return 0;
    }
    if ((boss <= TOOIE_BOSS_KLUNGO3) && map_available && tooie_klungo_arena(map))
    {
        return 0;
    }
    arena = tooie_boss_arena_map(boss);
    return (arena == 0u) || !map_available || (map != arena);
}

/* func_80094B14's egg selection: the ordinary selector's types 0..5 only, resolved through gcegg's table at
   the original core2 callsite, and only the five player ammo inventories 0x40..0x44. */
TOOIE_INLINE int tooie_selected_egg_item(unsigned int player)
{
    int egg_type;
    int item;
    if (player == 0u)
    {
        return 0;
    }
    egg_type = func_80094510((void *)player);
    if ((unsigned int)egg_type > 5u)
    {
        return 0;
    }
    tooie_progression_egg_callsite_push();
    item = _gcegg_entrypoint_5(egg_type);
    tooie_progression_egg_callsite_pop();
    return ((item >= 0x40) && (item <= 0x44)) ? item : 0;
}

/* HoneyKing active state read exactly as the cheat readout does: typeable, available, then active. */
TOOIE_INLINE int tooie_progression_honey_king_active(void)
{
    (void)func_800D3DD0((int)TOOIE_CHEAT_HONEY_KING);
    (void)func_800D3E14((int)TOOIE_CHEAT_HONEY_KING);
    return func_800D3E40((int)TOOIE_CHEAT_HONEY_KING) != 0;
}

/* Applicability and the original mutation of one request. Returns one TOOIE_ORDINARY_OUTCOME value. */
TOOIE_INLINE unsigned int tooie_progression_apply(unsigned int action, unsigned int value, unsigned int player)
{
    unsigned int i;
    switch (action)
    {
    case TOOIE_PA_MOVE:
        if (tooie_move_index(value) >= TOOIE_PROGRESSION_MOVE_COUNT)
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        func_800C7074((int)value, 1);
        break;
    case TOOIE_PA_ALL_MOVES:
        /* The original game's own give-all-abilities routine. */
        func_800C7010();
        break;
    case TOOIE_PA_WORLD:
        if (value >= TOOIE_PROGRESSION_WORLD_COUNT)
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        tooie_progression_set_flag_once(tooie_world_flag(value));
        break;
    case TOOIE_PA_ALL_WORLDS:
        for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
        {
            tooie_progression_set_flag_once(tooie_world_flag(i));
        }
        break;
    case TOOIE_PA_ALL_NOTES:
        tooie_progression_complete_collectible(6);
        break;
    case TOOIE_PA_ALL_JIGGIES:
        tooie_progression_complete_collectible(1);
        break;
    case TOOIE_PA_ALL_HONEYCOMBS:
    {
        /* Empty Honeycomb collection is the persistent flag plus one spendable Honey B item (0x49). Add only
           the newly completed pieces so earlier purchases stay spent; D1864 clamps and refreshes once. */
        int before = func_800D035C(2);
        int after;
        tooie_progression_complete_collectible(2);
        after = func_800D035C(2);
        if (after > before)
        {
            int current = func_800D1A04(0x49);
            func_800D1864(0x49, current + (after - before), 1);
        }
        break;
    }
    case TOOIE_PA_MAX_HEALTH:
    {
        /* Saved health values are written back unchanged after the upgrade; this is not a refill. */
        int saved[20];
        int slot;
        for (slot = 0; slot < 20; slot++)
        {
            saved[slot] = func_800D4E7C(slot);
        }
        /* Packed field write: start 0x4EA, value 5, length 3. */
        func_800DA7A8(0x4EA, 5, 3);
        func_800D517C();
        for (slot = 0; slot < 20; slot++)
        {
            func_800D4FB8(slot, saved[slot]);
        }
        break;
    }
    case TOOIE_PA_REFILL_HEALTH:
    {
        int transformation = func_8008FD48();
        int current = func_800D4E7C(transformation);
        int capacity = func_800D4EB8(transformation);
        if (current < capacity)
        {
            func_800D4E18(transformation, capacity - current);
        }
        break;
    }
    case TOOIE_PA_ALL_JINJOS:
        tooie_progression_complete_collectible(0);
        /* gcgamefix: a completed family grants its Jiggy record 0x51+color. Test the exact persistent collected
           flag (D0B68 also reports true in cutscenes/replay); D0C78 keeps the normal bookkeeping and message. */
        for (i = 0; i < TOOIE_PROGRESSION_JINJO_FAMILY_TOTAL; i++)
        {
            int record = (int)(0x51u + i);
            if (func_800DA298(func_800D0A80(record, 1)) == 0)
            {
                func_800D0C78(record, 1, 1);
            }
        }
        break;
    case TOOIE_PA_HUB_CONNECTIONS:
        for (i = 0; i < TOOIE_PROGRESSION_HUB_CONNECTION_TOTAL; i++)
        {
            tooie_progression_set_flag_once(tooie_hub_connection_flag(i));
        }
        break;
    case TOOIE_PA_GI_FRONT_DOOR:
        tooie_progression_set_flag_once(TOOIE_GI_FRONT_DOOR_FLAG);
        break;
    case TOOIE_PA_TRAIN_STATION:
        if (value < TOOIE_PROGRESSION_TRAIN_STATION_COUNT)
        {
            tooie_progression_set_flag_once(tooie_train_station_flag(value));
        }
        break;
    case TOOIE_PA_ALL_TRAIN_STATIONS:
        for (i = 0; i < TOOIE_PROGRESSION_TRAIN_STATION_COUNT; i++)
        {
            tooie_progression_set_flag_once(tooie_train_station_flag(i));
        }
        break;
    case TOOIE_PA_ALL_SILOS:
        for (i = 0; i < TOOIE_PROGRESSION_SILO_TOTAL; i++)
        {
            tooie_progression_set_flag_once(tooie_silo_flag(i));
        }
        break;
    case TOOIE_PA_WORLD_WARP_PADS:
    {
        unsigned int pad;
        if (value >= TOOIE_PROGRESSION_WORLD_COUNT)
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        for (pad = 0; pad < tooie_warp_pad_total(value); pad++)
        {
            tooie_progression_set_flag_once(tooie_warp_pad_flag(value, pad));
        }
        break;
    }
    case TOOIE_PA_ALL_WARP_PADS:
    {
        unsigned int pad;
        for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
        {
            for (pad = 0; pad < tooie_warp_pad_total(i); pad++)
            {
                tooie_progression_set_flag_once(tooie_warp_pad_flag(i, pad));
            }
        }
        break;
    }
    case TOOIE_PA_BOSS_STATE:
    {
        unsigned int boss = value & 0xFFu;
        int defeated = (value & TOOIE_BOSS_STATE_DEFEATED) != 0;
        int retry;
        /* Re-checked here on the guest thread: the player can enter an arena, a cutscene or a scene transition
           after the frontend queued the request. A live boss actor needs an area reload either way. */
        if ((boss > TOOIE_BOSS_CHILLI_BILLI) || !tooie_boss_edit_safe(boss, tooie_progression_get_boss_environment()))
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        func_800DA3B8(tooie_boss_flag(boss), defeated ? 1 : 0);
        retry = tooie_boss_retry_flag(boss);
        if (!defeated && (retry != 0))
        {
            func_800DA3B8(retry, 0);
        }
        break;
    }
    case TOOIE_PA_REFILL_SELECTED_EGGS:
    {
        int item = tooie_selected_egg_item(player);
        int capacity;
        if (item == 0)
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        capacity = func_800D1A6C(item);
        if (capacity == 0)
        {
            return TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        func_800D1864(item, capacity, 1);
        break;
    }
    case TOOIE_PA_INVINCIBILITY:
    {
        /* HoneyKing is the original damage-path invincibility mode: the cheat-menu toggle pair, then a re-read. */
        int enabled = value != 0;
        func_800D3F58((int)TOOIE_CHEAT_HONEY_KING, enabled ? 1 : 0);
        func_800D3FD4(1);
        return (tooie_progression_honey_king_active() == enabled)
            ? TOOIE_ORDINARY_OUTCOME_APPLIED : TOOIE_ORDINARY_OUTCOME_FAILED;
    }
    default:
        return TOOIE_ORDINARY_OUTCOME_REJECTED;
    }
    return TOOIE_ORDINARY_OUTCOME_APPLIED;
}

/* Full readout in the original read order, published field by field to native staging. */
TOOIE_INLINE void tooie_progression_scan(TooieProgressionView *view, unsigned int player)
{
    unsigned int i;
    unsigned int environment;
    int transformation;

    view->moves = 0;
    for (i = 0; i < TOOIE_PROGRESSION_MOVE_COUNT; i++)
    {
        if (func_800C6E38(tooie_move_ability(i)) != 0)
        {
            view->moves |= 1u << i;
        }
    }
    view->worlds = 0;
    for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
    {
        if (func_800DA298(tooie_world_flag(i)) != 0)
        {
            view->worlds |= 1u << i;
        }
    }
    view->bosses = 0;
    view->boss_edits = 0;
    environment = tooie_progression_get_boss_environment();
    for (i = 0; i < TOOIE_PROGRESSION_BOSS_COUNT; i++)
    {
        int flag = tooie_boss_flag(i);
        if ((flag != 0) && (func_800DA298(flag) != 0))
        {
            view->bosses |= 1u << i;
        }
        if ((i <= TOOIE_BOSS_CHILLI_BILLI) && tooie_boss_edit_safe(i, environment))
        {
            view->boss_edits |= 1u << i;
        }
    }
    /* Mingy Jongo's ordinary actor removal is keyed to its collected Jiggy record (0x47 -> flag 0x296). */
    if (func_800DA298(0x296) != 0)
    {
        view->bosses |= 1u << TOOIE_BOSS_MINGY_JONGO;
    }
    else
    {
        view->bosses &= ~(1u << TOOIE_BOSS_MINGY_JONGO);
    }
    view->jiggies = (unsigned int)func_800D035C(1);
    view->notes = (unsigned int)func_800D035C(6);
    view->honeycombs = (unsigned int)func_800D035C(2);
    view->jinjos = (unsigned int)func_800D035C(0);
    view->jinjo_families = 0;
    view->jinjo_family_rewards = 0;
    for (i = 0; i < TOOIE_PROGRESSION_JINJO_FAMILY_TOTAL; i++)
    {
        int collected = func_800D1338((int)i);
        int size = func_800D129C((int)i);
        if (collected == size)
        {
            view->jinjo_families++;
        }
        if (func_800DA298(func_800D0A80((int)(0x51u + i), 1)) != 0)
        {
            view->jinjo_family_rewards++;
        }
    }
    transformation = func_8008FD48();
    view->current_health = (unsigned int)func_800D4E7C(transformation);
    view->health_capacity = (unsigned int)func_800D4EB8(transformation);
    view->health_upgrade_level = (unsigned int)func_800DA564(0x4EA, 3);
    view->hub_connections_open = 0;
    for (i = 0; i < TOOIE_PROGRESSION_HUB_CONNECTION_TOTAL; i++)
    {
        view->hub_connections_open += func_800DA298(tooie_hub_connection_flag(i)) != 0;
    }
    view->gi_front_door_open = func_800DA298(TOOIE_GI_FRONT_DOOR_FLAG) != 0;
    view->trains = 0;
    for (i = 0; i < TOOIE_PROGRESSION_TRAIN_STATION_COUNT; i++)
    {
        if (func_800DA298(tooie_train_station_flag(i)) != 0)
        {
            view->trains |= 1u << i;
        }
    }
    view->silos_unlocked = 0;
    for (i = 0; i < TOOIE_PROGRESSION_SILO_TOTAL; i++)
    {
        view->silos_unlocked += func_800DA298(tooie_silo_flag(i)) != 0;
    }
    for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
    {
        unsigned int pad;
        view->warp_pads_active[i] = 0;
        for (pad = 0; pad < tooie_warp_pad_total(i); pad++)
        {
            view->warp_pads_active[i] += func_800DA298(tooie_warp_pad_flag(i, pad)) != 0;
        }
    }
    view->selected_egg_item = (unsigned int)tooie_selected_egg_item(player);
    view->selected_egg_ammo = 0;
    view->selected_egg_capacity = 0;
    if (view->selected_egg_item != 0u)
    {
        view->selected_egg_ammo = (unsigned int)func_800D1A04((int)view->selected_egg_item);
        view->selected_egg_capacity = (unsigned int)func_800D1A6C((int)view->selected_egg_item);
    }
    /* HoneyKing active is the original damage-path invincibility mode. */
    view->invincible = func_800D3E40((int)TOOIE_CHEAT_HONEY_KING) != 0;

    for (i = 0; i < TOOIE_PROGRESSION_MOVE_COUNT; i++)
    {
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_MOVE, i, (view->moves >> i) & 1u);
    }
    for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
    {
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_WORLD, i, (view->worlds >> i) & 1u);
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_WARP_PADS_ACTIVE, i, view->warp_pads_active[i]);
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_WARP_PAD_TOTAL, i, tooie_warp_pad_total(i));
    }
    for (i = 0; i < TOOIE_PROGRESSION_BOSS_COUNT; i++)
    {
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_BOSS, i, (view->bosses >> i) & 1u);
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_BOSS_EDIT_AVAILABLE, i, (view->boss_edits >> i) & 1u);
    }
    for (i = 0; i < TOOIE_PROGRESSION_TRAIN_STATION_COUNT; i++)
    {
        tooie_progression_publish(TOOIE_PROGRESSION_FIELD_TRAIN_STATION, i, (view->trains >> i) & 1u);
    }
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_NOTES, 0, view->notes);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_JIGGIES, 0, view->jiggies);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_HONEYCOMBS, 0, view->honeycombs);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_JINJOS, 0, view->jinjos);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_JINJO_FAMILIES, 0, view->jinjo_families);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_JINJO_FAMILY_REWARDS, 0, view->jinjo_family_rewards);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_CURRENT_HEALTH, 0, view->current_health);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_HEALTH_CAPACITY, 0, view->health_capacity);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_HEALTH_UPGRADE_LEVEL, 0, view->health_upgrade_level);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_MAX_HEALTH_CAPACITY, 0, TOOIE_PROGRESSION_MAX_HEALTH_CAPACITY);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_HUB_CONNECTIONS_OPEN, 0, view->hub_connections_open);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_HUB_CONNECTION_TOTAL, 0, TOOIE_PROGRESSION_HUB_CONNECTION_TOTAL);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_GI_FRONT_DOOR_OPEN, 0, view->gi_front_door_open);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_SILOS_UNLOCKED, 0, view->silos_unlocked);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_SILO_TOTAL, 0, TOOIE_PROGRESSION_SILO_TOTAL);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_SELECTED_EGG_ITEM, 0, view->selected_egg_item);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_SELECTED_EGG_AMMO, 0, view->selected_egg_ammo);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_SELECTED_EGG_CAPACITY, 0, view->selected_egg_capacity);
    tooie_progression_publish(TOOIE_PROGRESSION_FIELD_INVINCIBLE, 0, view->invincible);
}

/* The request's observable postcondition against this tick's re-read. */
TOOIE_INLINE int tooie_progression_target_met(unsigned int action, unsigned int value,
                                              const TooieProgressionView *view)
{
    unsigned int i;
    switch (action)
    {
    case TOOIE_PA_MOVE:
    {
        unsigned int index = tooie_move_index(value);
        return (index < TOOIE_PROGRESSION_MOVE_COUNT) && (((view->moves >> index) & 1u) != 0);
    }
    case TOOIE_PA_ALL_MOVES:
        return view->moves == ((1u << TOOIE_PROGRESSION_MOVE_COUNT) - 1u);
    case TOOIE_PA_WORLD:
        return (value < TOOIE_PROGRESSION_WORLD_COUNT) && (((view->worlds >> value) & 1u) != 0);
    case TOOIE_PA_ALL_WORLDS:
        return view->worlds == ((1u << TOOIE_PROGRESSION_WORLD_COUNT) - 1u);
    case TOOIE_PA_ALL_NOTES:
        return view->notes >= TOOIE_PROGRESSION_NOTE_TOTAL;
    case TOOIE_PA_ALL_JIGGIES:
        return view->jiggies >= TOOIE_PROGRESSION_JIGGY_TOTAL;
    case TOOIE_PA_ALL_HONEYCOMBS:
        return view->honeycombs >= TOOIE_PROGRESSION_HONEYCOMB_TOTAL;
    case TOOIE_PA_MAX_HEALTH:
        return view->health_upgrade_level >= TOOIE_PROGRESSION_HEALTH_UPGRADE_TOTAL;
    case TOOIE_PA_REFILL_HEALTH:
        return (view->health_capacity != 0u) && (view->current_health >= view->health_capacity);
    case TOOIE_PA_ALL_JINJOS:
        return (view->jinjos >= TOOIE_PROGRESSION_JINJO_TOTAL) &&
               (view->jinjo_families >= TOOIE_PROGRESSION_JINJO_FAMILY_TOTAL) &&
               (view->jinjo_family_rewards >= TOOIE_PROGRESSION_JINJO_FAMILY_REWARD_TOTAL);
    case TOOIE_PA_HUB_CONNECTIONS:
        return view->hub_connections_open >= TOOIE_PROGRESSION_HUB_CONNECTION_TOTAL;
    case TOOIE_PA_GI_FRONT_DOOR:
        return view->gi_front_door_open != 0u;
    case TOOIE_PA_TRAIN_STATION:
        return (value < TOOIE_PROGRESSION_TRAIN_STATION_COUNT) && (((view->trains >> value) & 1u) != 0);
    case TOOIE_PA_ALL_TRAIN_STATIONS:
        return view->trains == ((1u << TOOIE_PROGRESSION_TRAIN_STATION_COUNT) - 1u);
    case TOOIE_PA_ALL_SILOS:
        return view->silos_unlocked >= TOOIE_PROGRESSION_SILO_TOTAL;
    case TOOIE_PA_WORLD_WARP_PADS:
        return (value < TOOIE_PROGRESSION_WORLD_COUNT) &&
               (view->warp_pads_active[value] >= tooie_warp_pad_total(value));
    case TOOIE_PA_ALL_WARP_PADS:
        for (i = 0; i < TOOIE_PROGRESSION_WORLD_COUNT; i++)
        {
            if (view->warp_pads_active[i] < tooie_warp_pad_total(i))
            {
                return 0;
            }
        }
        return 1;
    case TOOIE_PA_BOSS_STATE:
    {
        unsigned int boss = value & 0xFFu;
        return (boss < TOOIE_PROGRESSION_BOSS_COUNT) &&
               ((((view->bosses >> boss) & 1u) != 0) == ((value & TOOIE_BOSS_STATE_DEFEATED) != 0));
    }
    case TOOIE_PA_REFILL_SELECTED_EGGS:
        return (view->selected_egg_capacity != 0u) && (view->selected_egg_ammo >= view->selected_egg_capacity);
    case TOOIE_PA_INVINCIBILITY:
        return (view->invincible != 0u) == (value != 0u);
    default:
        return 0;
    }
}

#if TOOIE_ORDINARY_JIGGY_CHECKLIST
/* The Jiggy checklist readout, formerly the native scan_jiggy_checklist: the 90 original type-1 collected flags in
   record order (0x250..0x2A9; never the spawned flags from 0x2AA), then the original Jiggy count func_800D035C(1),
   each read once, in that order. */
TOOIE_INLINE void tooie_progression_jiggy_checklist(void)
{
    unsigned int word;
    unsigned int entry = 0;
    for (word = 0; word < TOOIE_JIGGY_CHECKLIST_WORDS; word++)
    {
        unsigned int bits = 0;
        unsigned int bit;
        for (bit = 0; (bit < 32u) && (entry < TOOIE_JIGGY_CHECKLIST_ENTRY_COUNT); bit++, entry++)
        {
            if (func_800DA298((int)(TOOIE_JIGGY_CHECKLIST_FIRST_FLAG + entry)) != 0)
            {
                bits |= 1u << bit;
            }
        }
        tooie_jiggy_checklist_publish(word, bits);
    }
    tooie_jiggy_checklist_publish(TOOIE_JIGGY_CHECKLIST_COUNT_INDEX, (unsigned int)func_800D035C(1));
}
#endif

/* a0 = request word, a1 = request value, a2 = live PlayerState (guest address), a3 = operation flags.
   v0 = outcome word.

   A request is applied (or refused) first, then the whole readout is re-read and published, and an Applied
   request whose postcondition does not hold in that re-read becomes Failed. An invincibility request asks the
   native caller to re-read the cheat readout this tick, since both expose the same HoneyKing active bit. Without
   a request, the re-read happens only when the native caller asks for it. In the outer tree the Jiggy checklist is
   read last, after any application and re-read, whenever the caller asks (once per tick). */
TOOIE_ORDINARY_OPERATION unsigned int tooie_ordinary_progression_operate(unsigned int request, unsigned int value,
                                                                   unsigned int player, unsigned int flags)
{
    unsigned int result = TOOIE_ORDINARY_OUTCOME_IDLE;
    int present = (request & TOOIE_ORDINARY_REQUEST_PRESENT) != 0;
    unsigned int action = request & TOOIE_ORDINARY_PROGRESSION_ACTION_MASK;
    int scan = (flags & TOOIE_ORDINARY_OPERATE_REFRESH) != 0;

    if (present)
    {
        result = tooie_progression_apply(action, value, player);
        if (action == TOOIE_PA_INVINCIBILITY)
        {
            result |= TOOIE_ORDINARY_FLAG_REFRESH_CHEATS;
        }
        scan = 1;
    }
    if (scan)
    {
        TooieProgressionView view;
        tooie_progression_scan(&view, player);
        result |= TOOIE_ORDINARY_FLAG_SCANNED;
        if (present && ((result & TOOIE_ORDINARY_OUTCOME_MASK) == TOOIE_ORDINARY_OUTCOME_APPLIED) &&
            !tooie_progression_target_met(action, value, &view))
        {
            result = (result & ~TOOIE_ORDINARY_OUTCOME_MASK) | TOOIE_ORDINARY_OUTCOME_FAILED;
        }
    }
#if TOOIE_ORDINARY_JIGGY_CHECKLIST
    if ((flags & TOOIE_ORDINARY_OPERATE_JIGGY_CHECKLIST) != 0)
    {
        tooie_progression_jiggy_checklist();
        result |= TOOIE_ORDINARY_FLAG_JIGGY_SCANNED;
    }
#endif
    return result;
}
