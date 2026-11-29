#ifndef TOOIE_MENU_STATE_H
#define TOOIE_MENU_STATE_H

#include "common.h"
#include "frame_report.h"

/* Guest owner of option-box menu continuity and occurrence state. When integrated it replaces the
 * native tooie_menu::State (menu_scope.hpp) and bk_menu Resident.last_frame. No native owner
 * remains beside it. The fields are port state, not a recovered original structure.
 *
 * BK dbd52154 projection_transform_tagging.c gives each drawn element its own transform ID. It
 * saves, sets, draws and restores that ID lexically. Tooie adds three physical owner slots, a
 * wrapping role per box, and its own admission rules. The limits below are admission limits. They
 * are not original game maxima.
 *
 * Inputs are guest u32 values, never host pointers. owner is the option address (entry5 and entry7
 * a0, option draw entry1 a0). gfx is option draw entry1 a1.
 *
 * Frames follow the native bk_menu frame(). tooie_menu_frame takes the raw BK diagnostics.frames
 * word. A raw value below the previous one, including 0xFFFFFFFF followed by 0, first restores the
 * initial state image. The result is 0 for raw 0xFFFFFFFF and raw + 1 otherwise. Call it:
 *   - before tooie_menu_initialize and tooie_menu_enter, passing the result as frame;
 *   - before tooie_menu_retire, ignoring the result;
 *   - in the A78E8 submit, which calls tooie_menu_submitted only with a nonzero result.
 * No other function observes the frame.
 *
 * Lifecycle. entry5 calls tooie_menu_initialize and entry7 calls tooie_menu_retire. Box teardown
 * 103C, which option update state 11 also reaches, does not end an option lifetime and must not
 * call tooie_menu_retire.
 *
 * Storage. One explicitly initialized private object lives in section .tooie_menu_state. Guest
 * image initialization reloads it for each memory lifetime in place of the native live.ram check.
 * There is no restore protocol. All code is in section .tooie_menu_helpers with plain C linkage
 * for calls between guest objects. The functions are not mod exports. */

#define TOOIE_MENU_SLOTS 3u
#define TOOIE_MENU_INVOCATIONS 2u
#define TOOIE_MENU_BOXES 32u
#define TOOIE_MENU_ROLES 4u
#define TOOIE_MENU_COMPONENTS 2u

#define TOOIE_MENU_FIRST_ID 0x30000000u
#define TOOIE_MENU_COMPONENT_STRIDE 256u
#define TOOIE_MENU_SLOT_STRIDE (TOOIE_MENU_INVOCATIONS * TOOIE_MENU_BOXES * TOOIE_MENU_ROLES * TOOIE_MENU_COMPONENTS * TOOIE_MENU_COMPONENT_STRIDE)
#define TOOIE_MENU_END_ID (TOOIE_MENU_FIRST_ID + TOOIE_MENU_SLOTS * TOOIE_MENU_SLOT_STRIDE)

/* Raw BK diagnostics.frames value that means there is no construction frame. */
#define TOOIE_MENU_RAW_FRAME_INVALID 0xFFFFFFFFu

_Static_assert(sizeof(u32) == 4u, "u32 must be 32 bits wide");
_Static_assert(TOOIE_MENU_END_ID > TOOIE_MENU_FIRST_ID, "menu ID arithmetic must not wrap");
_Static_assert(TOOIE_MENU_END_ID <= 0x40000000u, "menu must stay below product-label domain");

/* Drawing role of one box occurrence inside an option. */
enum {
    TOOIE_MENU_ROLE_PRIMARY = 0,
    TOOIE_MENU_ROLE_UPPER_WRAP = 1,
    TOOIE_MENU_ROLE_LOWER_WRAP = 2,
    TOOIE_MENU_ROLE_EXTRA = 3
};

/* Component drawn for one box occurrence. */
enum {
    TOOIE_MENU_COMPONENT_MODEL = 0,
    TOOIE_MENU_COMPONENT_SPRITE = 1
};

_Static_assert(TOOIE_MENU_ROLE_EXTRA + 1u == TOOIE_MENU_ROLES, "every role has a role index");
_Static_assert(TOOIE_MENU_COMPONENT_SPRITE + 1u == TOOIE_MENU_COMPONENTS, "every component has a component index");

/* History of one physical owner slot.
 * owner:   option address, 0 when the slot is free
 * frame:   last construction in which the owner was registered or drew
 * draws:   admitted invocations in that construction
 * fresh:   1 until a submitted construction carried an emitted draw of this owner
 * emitted: an admitted draw in that construction emitted root or graph groups */
typedef struct TooieMenuSlot {
    u32 owner;
    u32 frame;
    u32 draws;
    u32 fresh;
    u32 emitted;
} TooieMenuSlot;

/* The active option draw. valid is 0 when no identity may be issued. cut is the slot's fresh value
 * at enter. */
typedef struct TooieMenuContext {
    u32 valid;
    u32 slot;
    u32 owner;
    u32 gfx;
    u32 invocation;
    u32 box;
    u32 role;
    u32 cut;
} TooieMenuContext;

/* last_frame is the raw diagnostics.frames value seen by the previous tooie_menu_frame call. */
typedef struct TooieMenuState {
    u32 last_frame;
    TooieMenuSlot entries[TOOIE_MENU_SLOTS];
    TooieMenuContext active;
} TooieMenuState;

/* Private C state: its compiler-owned size and offsets are not a report or original-game ABI. */

/* Copy report values only; never changes the menu or retains the output pointer. */
void tooie_menu_report(TooieReportMenu *report, u32 phase, int valid);

/* Observe the raw BK diagnostics.frames word and return the construction frame (see above). */
u32 tooie_menu_frame(u32 raw_frame);

/* entry5: register owner in frame. Returns 1 when registered, 0 when refused.
 * Refused when owner or frame is 0, or when owner has no slot and no free slot is usable.
 * An owner that already has a slot becomes fresh with nothing emitted. A new owner takes the first
 * free slot whose frame differs from frame, so a slot retired in this construction is not reused
 * in it. Registration never evicts. Draw-time admission in tooie_menu_enter covers owners entry5
 * never saw: post-4.4 captures draw and free option addresses that entry5 did not register. */
int tooie_menu_initialize(u32 owner, u32 frame);

/* entry7: every slot owned by owner becomes free with nothing emitted. The slot keeps its frame,
 * draws and fresh values. Never called from box teardown 103C. */
void tooie_menu_retire(u32 owner);

/* Option draw entry1. previous must be nonnull caller storage. It receives the active context as
 * it was before this call, on every path including refusal, and the active context is then
 * cleared. The caller keeps previous for this lexical scope and passes it to tooie_menu_leave, so a
 * refused nested option never inherits the outer owner's IDs.
 *
 * Refused, leaving the active context cleared, when owner, gfx or frame is 0, when owner has no
 * slot and cannot be admitted, or when owner already drew TOOIE_MENU_INVOCATIONS times in this
 * construction.
 *
 * Unlike tooie_menu_initialize, admission may also take a slot whose owner drew in neither this
 * nor the previous construction. A recent drawer is never evicted. An admitted owner starts fresh,
 * so a moved option costs a cut. Only a move hook could carry its history, and none is bound.
 * A new construction resets the slot's draws and emitted. A gap of more than one construction
 * marks it fresh, because BK history continues only from the previous construction.
 * The invocation is counted here, before any later token admission, so a refused token still uses
 * it. On success the active context holds this slot, owner, gfx and invocation, box 0, role 0, and
 * cut equal to the slot's fresh value. */
void tooie_menu_enter(u32 owner, u32 gfx, u32 frame, TooieMenuContext *previous);

/* Option draw exit: the active context becomes *previous, as written by tooie_menu_enter for this
 * scope. */
void tooie_menu_leave(const TooieMenuContext *previous);

/* Box occurrence inside the active option. box is the option's box index (native carriers: primary
 * r19, upper and lower wrap (r16 - r17) / 4, extra 0). role is a TOOIE_MENU_ROLE_* value.
 * Returns 0 when the active context is invalid. An out-of-range box or role clears active valid
 * and returns 0. Otherwise records box and role and returns 1. */
int tooie_menu_occurrence(u32 box, u32 role);

/* Clears only the active context's valid field. Slot history and all other active fields are
 * preserved. The native box_begin did this when box was 0 or gfx differed from the active gfx;
 * callers use this for those cases instead of out-of-range occurrence values. */
void tooie_menu_invalidate_active(void);

/* Transform ID of one component of the active occurrence. 0 means refused, so the original draw
 * runs. Refused when the active context is invalid, gfx differs from its gfx, or component is not
 * a TOOIE_MENU_COMPONENT_* value. The ID is
 *   TOOIE_MENU_FIRST_ID + slot * TOOIE_MENU_SLOT_STRIDE
 *     + (((invocation * BOXES + box) * ROLES + role) * COMPONENTS + component) * COMPONENT_STRIDE. */
u32 tooie_menu_identity(u32 gfx, u32 component);

/* The owned model scope closed after root or graph groups changed. Marks the active context's slot
 * emitted. Does nothing when the active context is invalid. */
void tooie_menu_emitted(void);

/* A78E8: the construction for frame was actually submitted. This is never construction end, and it
 * is the only place freshness is committed. Clears fresh on every owned slot whose frame equals
 * frame and that emitted. An initialize or retire later in that construction keeps fresh, because
 * initialize clears emitted and retire frees the slot. Frame 0 matches no owned slot. */
void tooie_menu_submitted(u32 frame);

/* *active receives a copy of the active context. This replaces the native direct reads of
 * live.state.active: cut for the owned model draw, valid and gfx for the box gate, and slot,
 * invocation, box and role for the text occurrence base. */
void tooie_menu_active(TooieMenuContext *active);

#endif
