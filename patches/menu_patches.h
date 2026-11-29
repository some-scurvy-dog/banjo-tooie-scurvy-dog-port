#ifndef TOOIE_MENU_PATCHES_H
#define TOOIE_MENU_PATCHES_H
/* R2 option/zoombox caller component: declarations shared by patches/menu_patches.c,
 * patches/sprite_patches.c and the R3 DF944/UI component.
 * These are plain guest C functions for calls between guest objects. They link normally and are not mod
 * exports. The definitions are in menu_patches.c, section .tooie_menu_helpers. */
#include "common.h"

/* R3 DF944 query. Returns nonzero only while fxdialog_entrypoint_3 is executing its own func_800DF944 call
 * for an authenticated option-box model. That means the calling 80801424's box is the current option
 * occurrence box, and its gfx is the active option gfx. This is the native condition
 * top.kind == model_kind && live.gate.
 * The result does not depend on the active identity, the 0x9F1 resource or the menu model token. A refused
 * option model is therefore still gated, and R3 must not take its generic-UI fallback for it. */
int tooie_menu_model_gated(void);

/* Returns the gfx buffers of the open option-box sprite owner, or 0 when none is open. 808014A8 opens it
 * around its fxdialog entry4 call. Only the complete core func_800E2E48 (sprite_patches.c) reads it, to
 * decide whether to open the sprite component group. */
u32 tooie_menu_sprite_buffers(void);
/* 1 while the open sprite owner is an option occurrence (not an ordinary dialog box portrait). */
u32 tooie_menu_sprite_option(void);

/* A78E8 submission: observes the current raw BK diagnostics frame once through tooie_menu_frame and, only when that
 * construction frame is nonzero, commits menu freshness for it with tooie_menu_submitted. Until E, the existing
 * A78E8 carrier calls it with a fresh context clone after the branch submission and before the transition
 * submission. No native menu decision remains. */
void tooie_menu_submit_current(void);

#endif
