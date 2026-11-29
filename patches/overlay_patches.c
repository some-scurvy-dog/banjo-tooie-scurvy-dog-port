/*
 * Guest owners of the understood overlay lifetime operations.
 *
 * defragment_overlays and the ovl_unload policy follow the complete bodies in
 * Allomgie A7 7f7beddac98802b2a9002eeb2fdaf06b0f219890 src/core2/overlays.c.
 * ovl_unload keeps its original identity through a file-scope o32 entry veneer
 * that forwards to the private tooie_overlay_unload_policy. The original ovl_load
 * (B9: no guest replacement; the original body runs again), the original age,
 * bulk and forced callers (G5+CTX: their original bodies run again and reach the
 * veneer), ovl_shift, defrag, is_prev_free, func_80081AA4, func_80081724, the
 * alternate wrapper func_80081E30, ovl_reset_syscalls and the rest of the hasm
 * loader block stay original. Guest code makes every age, flag, protection,
 * reset-bit, eviction, move, cursor, list and free decision. Native code
 * keeps the provider mappings in step: the prefree import unpublishes before
 * the free, the move import remaps a moved image, and the native stub
 * dispatcher maps each fresh load at its first entry.
 */

#include "types.h"
#include "overlays.h"
#include "memory.h"
#include "overlay_patches.h"

/* Original data, imported by reference. This file defines none of it. */
extern s32 D_80117C60;               /* loaded overlay count */
extern struct Overlay* D_80126738[]; /* loaded overlay list */
extern s32 D_80126CBC;               /* defragment_overlays busy flag */

/*
 * Original defragment_overlays cursor: the A7 function-local static
 * defrag_index at 0x80117C68 (signed32, initial 0). D_80117C68 is the
 * root-qualified integration alias, not a recovered original name.
 */
extern s32 D_80117C68;

void ovl_shift(struct Overlay* overlay, s32 delta);
s32 is_prev_free(void* mem);

/* Original hasm 0x80082428. Only the call is consumed; any result is unused. */
void ovl_reset_syscalls(struct Overlay* overlay, s32 reset_bit);

/* Guest o32 layout consumed by these operations. */
_Static_assert(sizeof(void*) == 4, "guest o32 pointers");
_Static_assert(sizeof(struct OverlayHeader) == 0x10, "OverlayHeader size");
_Static_assert(offsetof(struct OverlayHeader, bss_size) == 0x6, "OverlayHeader.bss_size offset");
_Static_assert(offsetof(struct OverlayHeader, flags) == 0xF, "OverlayHeader.flags offset");
_Static_assert(offsetof(struct Overlay, fields) == 0x10, "Overlay.fields offset");
_Static_assert(sizeof(struct OverlayFields) == 0x28, "OverlayFields size");
_Static_assert(offsetof(struct Overlay, fields.overlay_index) == 0x2C, "overlay_index offset");
_Static_assert(offsetof(struct Overlay, fields.syscall_index) == 0x2E, "syscall_index offset");
_Static_assert(offsetof(struct Overlay, fields.load_index) == 0x30, "load_index offset");
_Static_assert(offsetof(struct Overlay, fields.unk32) == 0x32, "unk32 offset");
_Static_assert(offsetof(struct Overlay, fields.text_start) == 0x34, "text_start offset");
_Static_assert(offsetof(struct Overlay, data) == 0x38, "payload offset");

/*
 * Complete A7 ovl_unload policy, entered only through the ovl_unload veneer
 * below. original_home addresses the caller's incoming argument-home words:
 * word 1 receives the mode on every admitted path and word 0 the header only on
 * success. These are the stores the original body made and the alternate
 * wrapper func_80081E30 reads back as its saved F0.
 */
static TOOIE_OVERLAY_HELPER __attribute__((used)) s32
tooie_overlay_unload_policy(struct Overlay* header, s32 mode, volatile u32* original_home) {
    s16 load_index;
    struct Overlay* swapped;
    s32 reset_bit;

    original_home[1] = (u32)mode;

    /* Protected: no header home, reset, list change, unpublish or free. */
    if (header->header.flags & 4) {
        return 0;
    }

    original_home[0] = (u32)header;

    reset_bit = (header->header.flags & 1) != 0 && header->header.bss_size != 0;
    ovl_reset_syscalls(header, reset_bit);

    /* Index, count and tail are read only after reset returns. */
    load_index = header->fields.load_index;
    D_80117C60--;

    /* Swap the last loaded overlay into the removed slot. */
    D_80126738[load_index] = D_80126738[D_80117C60];
    swapped = D_80126738[load_index];
    swapped->fields.load_index = load_index;

    /* Unpublish while the header is still allocated and the old tail slot still set. */
    tooie_overlay_unload_prefree((u32)header);

    D_80126738[D_80117C60] = NULL;
    heap_free(header);
    return 1;
}

/*
 * ovl_unload (0x800819E4) entry veneer. The alternate wrapper func_80081E30
 * saves F0 in its outgoing argument homes and reloads it after this call, so
 * the A1/A0 home stores are caller-visible ABI. The veneer passes the real
 * incoming SP, the address of those caller-owned words, as the third argument
 * and gives the C owner its own 16-byte argument homes, so no compiler spill
 * can reach the caller's words. It holds no state, makes no decision and
 * returns v0/v1 as the C owner left them.
 */
__asm__(
    ".pushsection .recomp_force_patch, \"ax\", @progbits\n"
    ".set push\n"
    ".set noreorder\n"
    ".align 2\n"
    ".globl ovl_unload\n"
    ".type ovl_unload, @function\n"
    ".ent ovl_unload\n"
    "ovl_unload:\n"
    ".frame $sp, 24, $ra\n"
    ".mask 0x80000000, -4\n"
    ".fmask 0x00000000, 0\n"
    "    move  $a2, $sp\n"         /* caller home area, captured before SP changes */
    "    addiu $sp, $sp, -24\n"    /* 0..15 C owner homes, 20 saved RA */
    "    sw    $ra, 20($sp)\n"
    "    jal   tooie_overlay_unload_policy\n"
    "    nop\n"
    "    lw    $ra, 20($sp)\n"
    "    addiu $sp, $sp, 24\n"     /* exact incoming SP */
    "    jr    $ra\n"
    "    nop\n"
    ".end ovl_unload\n"
    ".size ovl_unload, . - ovl_unload\n"
    ".set pop\n"
    ".popsection\n");

TOOIE_OVERLAY_FORCE_PATCH void defragment_overlays(void) {
    s32 iteration;

    D_80126CBC = TRUE;

    for (iteration = 0; iteration < 15; iteration++) {
        struct Overlay* overlay;
        s32 cursor;

        D_80117C68++;
        if (D_80117C68 >= D_80117C60) {
            D_80117C68 = 0;
        }
        cursor = D_80117C68;
        overlay = D_80126738[cursor];

        if (overlay == NULL || (overlay->header.flags & 4)) {
            continue;
        }

        if (overlay->fields.unk32 >= 2) {
            if (is_prev_free(overlay) != 0) {
                ovl_unload(overlay, 0);
            }
        } else if (!(overlay->header.flags & 0x10)) {
            u32 old_header_word = (u32)overlay;
            u32 old_text_word = (u32)overlay->fields.text_start;
            struct Overlay* new_header;
            u32 new_header_word;

            new_header = defrag(overlay);
            new_header_word = (u32)new_header;

            /* The old allocation may be freed or overwritten now; only its saved words are used. */
            if (new_header_word != old_header_word) {
                ovl_shift(new_header, (s32)(new_header_word - old_header_word));
                D_80126738[D_80117C68] = new_header;
            }

            tooie_overlay_move_complete(old_header_word, old_text_word, new_header_word);
        }
    }

    D_80126CBC = FALSE;
}
