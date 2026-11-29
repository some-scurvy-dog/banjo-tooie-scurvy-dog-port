#ifndef __TOOIE_OVERLAY_PATCHES_H__
#define __TOOIE_OVERLAY_PATCHES_H__

#include "types.h"
#include "overlays.h"

/*
 * Whole replacements of original symbols (ordinary original identities). The
 * ovl_unload entry veneer in overlay_patches.c is emitted into the same section.
 */
#define TOOIE_OVERLAY_FORCE_PATCH __attribute__((section(".recomp_force_patch")))

/* Outlined guest helpers owned by overlay_patches.c. */
#define TOOIE_OVERLAY_HELPER __attribute__((noinline))

/*
 * Native mapping imports (src/game/adapters.cpp). move_complete remaps a moved
 * live image at its new text address; unload_prefree removes an image's
 * mappings while its header is still allocated. Neither makes a guest decision.
 * The native stub dispatcher maps each fresh load at its first entry.
 */
#define tooie_overlay_move_complete tooie_overlay_move_complete_recomp
#define tooie_overlay_unload_prefree tooie_overlay_unload_prefree_recomp

void tooie_overlay_move_complete(u32 old_header, u32 old_text, u32 new_header);
void tooie_overlay_unload_prefree(u32 header);

/* Guest replacements of A7 src/core2/overlays.c operations (G5+CTX: the age, bulk and forced callers run as originals). */
s32 ovl_unload(struct Overlay* header, s32 mode); /* o32 entry veneer in overlay_patches.c */
void defragment_overlays(void);

#endif
