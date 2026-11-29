/* Ordinary guest-C cheat operation: readout, applicability and the original cheat mutation.

   The native tooie_cheats_tick (bainput_update entry) owns permission, the request queue, generations,
   lifecycle, the recursive execution mutex and readout publication. It consumes at most one request under its
   short lock, then calls this one operation once per tick while holding the execution mutex, through its
   context-restoring adapter. Everything that reads or mutates original cheat state is here, in original-call
   order; this file defines no storage, tables in data, helpers with symbols or native policy.

   Original sources (Allomgie A7):
     func_800D3DD0 / func_800D3E14 / func_800D3E40  src/core2/1EAD6C0.c  typeable / available / active readers,
                                                    each a func_800DA298 read of one D_8011B5B8 row flag.
     func_800D3F58(cheat, enabled), func_800D3FD4(1) src/core2/1EAD6C0.c  the original cheat-menu toggle pair, in
                                                    the order src/overlays/ch/eatomenu.c issues them.
     func_800DA298 / func_800DA544                  src/core2/1EB3750.c  flag read / flag set.
   The discovery (typeable) and availability flag numbers are the cheat table's source-identified rows; only
   the explicit unlock request writes them.

   Contract: ordinary_features.h. A cooperative unwind raised by any original call propagates through the
   generated body unchanged; the native caller reports the consumed request as Failed and never retries it. */
#include "ordinary_features.h"

/* The operation is not an original replacement, so it never lives in .recomp_patch (N64Recomp strict patch mode
   refuses a same-section function with no same-named original). It is the sole function of its own executable
   helper section, the selected guest's .tooie_*_helpers precedent; heap.ld places it. */
#define TOOIE_ORDINARY_OPERATION __attribute__((section(TOOIE_ORDINARY_CHEATS_OPERATION_SECTION), noinline))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* Original cheat state (src/core2/1EAD6C0.c). */
extern int func_800D3DD0(int cheat);
extern int func_800D3E14(int cheat);
extern int func_800D3E40(int cheat);
extern void func_800D3F58(int cheat, int enabled);
extern void func_800D3FD4(int apply);
/* Original save flags (src/core2/1EB3750.c). */
extern int func_800DA298(int flag);
extern void func_800DA544(int flag);

/* Native readout publication (src/game_features.cpp): stages one cheat's three bits; reads no guest memory and
   calls no guest code. Slot assigned in patches/game/heap.ld. */
extern void tooie_cheats_publish_status(unsigned int cheat, unsigned int bits);

_Static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4, "o32 word width");

/* Discovery flags exist only for the six typeable cheats; zero means the cheat has no typeable row. The
   -fno-jump-tables role flag keeps these selections as branches, never .rodata. */
TOOIE_INLINE int tooie_cheat_typeable_flag(unsigned int cheat)
{
    switch (cheat)
    {
    case 1: return 0x06C;
    case 2: return 0x06D;
    case 3: return 0x06E;
    case 4: return 0x06F;
    case 5: return 0x070;
    case 6: return 0x076;
    default: return 0;
    }
}

TOOIE_INLINE int tooie_cheat_available_flag(unsigned int cheat)
{
    switch (cheat)
    {
    case 1: return 0x071;
    case 2: return 0x072;
    case 3: return 0x073;
    case 4: return 0x074;
    case 5: return 0x075;
    case 6: return 0x077;
    case 7: return 0x078;
    case 8: return 0x079;
    case 9: return 0x07A;
    case 10: return 0x042;
    case 11: return 0x04B;
    case 12: return 0x446;
    default: return 0;
    }
}

/* Write one save flag only when it reads clear (the original read, then the original set). */
TOOIE_INLINE void tooie_cheat_set_flag_once(int flag)
{
    if (func_800DA298(flag) == 0)
    {
        func_800DA544(flag);
    }
}

/* One cheat's readout in original read order: typeable, available, active. */
TOOIE_INLINE unsigned int tooie_cheat_read_status(unsigned int cheat)
{
    unsigned int bits = 0;
    if (func_800D3DD0((int)cheat) != 0)
    {
        bits |= TOOIE_CHEAT_STATUS_TYPEABLE;
    }
    if (func_800D3E14((int)cheat) != 0)
    {
        bits |= TOOIE_CHEAT_STATUS_AVAILABLE;
    }
    if (func_800D3E40((int)cheat) != 0)
    {
        bits |= TOOIE_CHEAT_STATUS_ACTIVE;
    }
    return bits;
}

/* a0 = request word, a1 = operation flags. v0 = outcome word.

   With a request: an unlock request first sets the cheat's discovery flag (if it has one) and then its
   availability flag, each only when clear. The original menu renders typeable-only entries locked and wires
   on/off only to available entries, so a cheat whose available flag reads clear is Rejected with LOCKED. An
   available cheat already in the requested state is Unchanged. Otherwise the original toggle pair runs once
   and the active bit is re-read: Applied only when it now matches. Any HoneyKing request asks for a progression
   re-read, since the Player invincibility readout aliases that active bit. A request always ends with a full
   twelve-cheat re-read. Without a request, the re-read happens only when the native caller asks for it. */
TOOIE_ORDINARY_OPERATION unsigned int tooie_ordinary_cheats_operate(unsigned int request, unsigned int flags)
{
    unsigned int result = TOOIE_ORDINARY_OUTCOME_IDLE;
    int scan = (flags & TOOIE_ORDINARY_OPERATE_REFRESH) != 0;

    if ((request & TOOIE_ORDINARY_REQUEST_PRESENT) != 0)
    {
        unsigned int cheat = request & TOOIE_ORDINARY_CHEAT_INDEX_MASK;
        int enabled = (request & TOOIE_ORDINARY_CHEAT_ENABLE) != 0;

        if ((cheat < 1) || (cheat > TOOIE_CHEAT_COUNT))
        {
            result = TOOIE_ORDINARY_OUTCOME_REJECTED;
        }
        else
        {
            unsigned int before;
            if ((request & TOOIE_ORDINARY_CHEAT_UNLOCK) != 0)
            {
                int typeable = tooie_cheat_typeable_flag(cheat);
                if (typeable != 0)
                {
                    tooie_cheat_set_flag_once(typeable);
                }
                tooie_cheat_set_flag_once(tooie_cheat_available_flag(cheat));
            }
            before = tooie_cheat_read_status(cheat);
            if ((before & TOOIE_CHEAT_STATUS_AVAILABLE) == 0)
            {
                result = TOOIE_ORDINARY_OUTCOME_REJECTED | TOOIE_ORDINARY_FLAG_LOCKED;
            }
            else if (((before & TOOIE_CHEAT_STATUS_ACTIVE) != 0) != enabled)
            {
                unsigned int after;
                func_800D3F58((int)cheat, enabled ? 1 : 0);
                func_800D3FD4(1);
                after = tooie_cheat_read_status(cheat);
                result = (((after & TOOIE_CHEAT_STATUS_ACTIVE) != 0) == enabled)
                    ? TOOIE_ORDINARY_OUTCOME_APPLIED : TOOIE_ORDINARY_OUTCOME_FAILED;
            }
            else
            {
                result = TOOIE_ORDINARY_OUTCOME_UNCHANGED;
            }
            if (cheat == TOOIE_CHEAT_HONEY_KING)
            {
                result |= TOOIE_ORDINARY_FLAG_REFRESH_PROGRESSION;
            }
        }
        scan = 1;
    }

    if (scan)
    {
        unsigned int cheat;
        for (cheat = 1; cheat <= TOOIE_CHEAT_COUNT; cheat++)
        {
            tooie_cheats_publish_status(cheat, tooie_cheat_read_status(cheat));
        }
        result |= TOOIE_ORDINARY_FLAG_SCANNED;
    }
    return result;
}
