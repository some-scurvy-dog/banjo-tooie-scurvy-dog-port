#ifndef TOOIE_HUD_IDENTITY_H
#define TOOIE_HUD_IDENTITY_H
/* HUD item and letter identity and side rules (BK hud_transform_tagging.c, text_transform_tagging.c), shared by the
 * guest owners (hud_patches.c, menu_patches.c) and the native test (tests/hud_identity_test.cpp). Domains are the
 * bk_pipeline.h TOOIE_BK_DIALOG_TEXT/HUD_TEXT/HUD ranges. */
#define TOOIE_HUD_SLOTS 48u
#define TOOIE_HUD_FRAME_WIDTH 304
#define TOOIE_HUD_ID_WINDOW 256u
#define TOOIE_HUD_TEXT_GLYPHS 128u
#define TOOIE_HUD_TEXT_REMEMBERED 32u
#define TOOIE_DIALOG_BOXES 16u
#define TOOIE_DIALOG_BLOCK 256u

/* The side a counter slot is pinned to from its home X in the 304-wide HUD frame: -1 left third, 1 right third,
 * 0 centred (BK fxcommon2score/fxcommon3score choose by the element's X). */
static inline int tooie_hud_side(int home_x) {
    if (home_x < TOOIE_HUD_FRAME_WIDTH / 3) return -1;
    if (home_x > (2 * TOOIE_HUD_FRAME_WIDTH) / 3) return 1;
    return 0;
}
static inline unsigned int tooie_hud_item_id(unsigned int start, unsigned int slot) {
    return start + slot * TOOIE_HUD_ID_WINDOW;
}
/* The k-th letter of a slot's item this frame; 0 past the page. */
static inline unsigned int tooie_hud_letter_id(unsigned int start, unsigned int slot, unsigned int k) {
    return k < TOOIE_HUD_TEXT_GLYPHS ? start + slot * TOOIE_HUD_TEXT_GLYPHS + k : 0u;
}
/* A kern letter's ID: the open page's k-th letter, or 0 (no group; the letter still converts) without a page or past
 * its 128 IDs. No ID is invented for a letter without an owner (BK cur_drawn_text_transform_id 0). */
static inline unsigned int tooie_kern_letter_id(unsigned int base, unsigned int k) {
    return base != 0u && k < TOOIE_HUD_TEXT_GLYPHS ? base + k : 0u;
}
/* A letter skips interpolation when its item is fresh or it shows another letter than last frame (BK cuts a score
 * print whose value changed). `last` holds the slot's remembered letters and is updated. */
static inline unsigned int tooie_hud_letter_cut(unsigned char* last, unsigned int k, unsigned int letter,
                                                unsigned int fresh) {
    unsigned int cut = fresh;
    if (k < TOOIE_HUD_TEXT_REMEMBERED) {
        if (last[k] != (unsigned char)letter) cut = 1u;
        last[k] = (unsigned char)letter;
    }
    return cut;
}
/* Dialog text: the box's block for its lifetime. `boxes`/`bound` are the owner table; a free slot binds the box and
 * its first draw is a cut. Returns the block base, or 0 when every slot is taken (the text stays unowned). */
static inline unsigned int tooie_dialog_text_base(unsigned int* boxes, unsigned int* bound, unsigned int box,
                                                  unsigned int start, unsigned int* cut) {
    unsigned int slot, free_slot = TOOIE_DIALOG_BOXES;
    *cut = 0u;
    for (slot = 0u; slot < TOOIE_DIALOG_BOXES; slot++) {
        if (boxes[slot] == box) break;
        if (boxes[slot] == 0u && free_slot == TOOIE_DIALOG_BOXES) free_slot = slot;
    }
    if (slot == TOOIE_DIALOG_BOXES) {
        if (free_slot == TOOIE_DIALOG_BOXES) return 0u;
        slot = free_slot;
        boxes[slot] = box;
        bound[slot] = 1u;
    }
    if (bound[slot]) {
        *cut = 1u;
        bound[slot] = 0u;
    }
    return start + slot * TOOIE_DIALOG_BLOCK;
}
/* The live box's slot, or TOOIE_DIALOG_BOXES when it has none (its text has not bound one). */
static inline unsigned int tooie_dialog_slot(const unsigned int* boxes, unsigned int box) {
    unsigned int slot;
    for (slot = 0u; slot < TOOIE_DIALOG_BOXES; slot++) {
        if (boxes[slot] == box) return slot;
    }
    return TOOIE_DIALOG_BOXES;
}
/* A dialog box's own components on its text's lifetime (BK projection_transform_tagging.c tags the zoombox model and
 * its portrait sprite): 0 the frame model, 1 the portrait, 2 the second crossfade portrait; one 256-ID window each. */
#define TOOIE_DIALOG_PARTS 3u
static inline unsigned int tooie_dialog_part_id(unsigned int start, unsigned int slot, unsigned int part) {
    return part < TOOIE_DIALOG_PARTS && slot < TOOIE_DIALOG_BOXES ? start + (slot * TOOIE_DIALOG_PARTS + part) * 256u : 0u;
}
/* The box's free ends its block. */
static inline void tooie_dialog_text_release(unsigned int* boxes, unsigned int* bound, unsigned int box) {
    unsigned int slot;
    for (slot = 0u; slot < TOOIE_DIALOG_BOXES; slot++) {
        if (boxes[slot] == box) {
            boxes[slot] = 0u;
            bound[slot] = 0u;
        }
    }
}
#endif
