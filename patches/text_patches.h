#ifndef TOOIE_TEXT_PATCHES_H
#define TOOIE_TEXT_PATCHES_H
/* Guest letter-quad owner (patches/silo/bk_text.inc). The patched core print-buffer
 * operations (text_patches.c) and the zoombox text scope call it directly with ordinary o32 word arguments. */
#include "common.h"

/* Zoombox text scope: opening with the menu occurrence's text ID base and cut, or closing. 1 when opened. */
u32 tooie_bk_text_scope(u32 opening, u32 base, u32 cut);
/* func_800B5E04 entry, before the vector is freed. */
void tooie_bk_text_freed(void);
/* func_800B798C: the new record, its x/y, string and defaults stored, before its final alpha byte. */
u32 tooie_bk_text_pushed(u32 record);
/* func_800B7448 entry with its gfx buffers argument. */
void tooie_bk_text_enter(u32 buffers);
/* func_800B7448 loop header, once per record before its font resource check: 0 letters stay rectangles, 1 convert
 * without an ID, 2 convert with the owning occurrence's IDs. */
u32 tooie_bk_text_record(u32 record);
/* func_800B62CC after its cursor is published and its cleanup ran, with its gfx buffers argument and the first of
 * its three texture rectangle commands. Only a glyph that emitted a rectangle calls it. */
u32 tooie_bk_text_draw_glyph(u32 buffers, u32 rectangle);
/* func_800B62CC before its inline icon draw (func_800B60C0): the open letter bracket closes. */
void tooie_bk_text_suspend(void);
/* func_800B7448: 0 before the cleanup of a consumed non-empty vector, 1 at its common exit. */
void tooie_bk_text_close(u32 leave);

#endif
