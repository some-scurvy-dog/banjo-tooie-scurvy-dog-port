/* @recomp BK culling_patches.c keeps generic pose/material setup while suppressing
 * custom callbacks and drawn flags for models outside the demo's original frustum.
 * These are the matching Tooie preparation operations. Original ordinary/visible
 * calls still use their original owners; only an added false-demo draw uses these.
 * Adapted from BanjoRecomp ec859632cfa584e2272d32e46051543429a2baf4.
 */
#include "demo_render.h"

_Static_assert(sizeof(unsigned int) == 4 && sizeof(short) == 2 && sizeof(unsigned char) == 1,
    "original actor scalar widths");
#if defined(__mips__)
_Static_assert(sizeof(void *) == 4, "original actor pointer width");
#endif

int tooie_demo_render_only __attribute__((section(".data"))) = 0;

/* Original service ABI: pointers and scalar fields are guest values in production.
 * Kept independent of Actor's incomplete public declaration. Named byte/word reads
 * below use the exact selected owner's offsets, not a second actor allocation. */
extern void func_8008BEB4(void *sample);
extern void func_8008BD94(void *sample);
extern void *func_801039E4(void *marker);
extern void func_80103D48(void *actor);
extern void func_80103D70(void *actor);
extern void *func_80104248(void *actor);
extern void *func_8008AEDC(void *animation);
extern void *func_8008C27C(void *animation);
extern void func_800DF41C(void *animation);
extern void *_suexpression_entrypoint_20(void *actor);
extern void _suexpression_entrypoint_19(void *expression, void *actor);
extern void _suexpression_entrypoint_11(void *expression, void *actor);
extern void *func_800B27E0(void *model);
extern void func_8008C200(int pose, void *animation_list, void *animation);
extern void *func_800AE080(int pose);
extern void func_800DF72C(void *pose);
extern void func_800ADD80(int pose, void *animation_list);
extern void func_800DF410(int alpha);
extern void func_800DF830(int depth);
extern void *_subaddieskeleton_entrypoint_4(void *actor);
extern void func_800DF738(void *vertices);
extern void *func_80103CDC(void *actor, void *model);
extern void func_800DF818(void *vertices);
extern void func_80106A98(void *actor, void *model);
extern void func_800DF744(int slot, int value);
extern int func_800D731C(int animated_cache);
extern void func_800DF7E8(int slot);

/* func_8008B304 -> func_8008C038: build the current animation sample, omitting
 * only the optional sample callback at +0. That callback never ran when culled. */
void tooie_demo_animation_prepare(void *animation_control)
{
    unsigned char *sample = (unsigned char *)animation_control + 0x1C;
    if (sample[0x1C] == 1) {
        func_8008BEB4(sample);
    } else {
        func_8008BD94(sample);
    }
}

/* func_80101934's two nonzero table entries: entry1 updates blink state/RNG and
 * then stages selectors; entry2 only stages closed-eye selectors. Extra demo
 * drawing uses the existing state without advancing it or consuming randoms. */
static void demo_expression_selectors(unsigned char *actor)
{
    unsigned int kind = *(unsigned int *)(actor + 0x74) & 15u;
    if (kind == 1u) {
        unsigned int expression = (*(unsigned int *)(actor + 0x78) >> 9) & 7u;
        func_800DF744(1, (int)expression + 1);
        func_800DF744(2, (int)expression + 1);
    } else if (kind == 2u) {
        func_800DF744(1, 4);
        func_800DF744(2, 4);
    }
}

/* Generic func_801015D0 render preparation, preserving its original order and
 * fresh reads. The event0x9C callback, expression advance and +0x7E drawn bit are
 * the omitted gameplay effects; alpha/depth/deformation/pose/texture work remains.
 * A custom func_801017D0 event0x1F pre-callback is suppressed by the root itself. */
void tooie_demo_actor_predraw(void *actor_pointer)
{
    unsigned char *actor = (unsigned char *)actor_pointer;
    unsigned char *marker;
    void *model = func_801039E4(*(void **)actor);
    void *animation;
    void *expression;
    void *animation_list;
    int animated_slot;
    unsigned char saved_appearance, saved_deform;

    func_80103D48(actor);
    animation = func_80104248(actor);
    if (animation != 0) {
        if ((*(unsigned int *)(actor + 0x7C) & 0x1000u) == 0) {
            tooie_demo_animation_prepare(animation);
        }
        func_800DF41C(func_8008C27C(func_8008AEDC(animation)));
    }

    marker = *(unsigned char **)actor;
    expression = _suexpression_entrypoint_20(actor);
    if (expression != 0) {
        _suexpression_entrypoint_19(expression, actor);
    }
    if (*(short *)(marker + 0x10) != 0) {
        animation = func_80104248(actor);
        animation_list = func_800B27E0(model);
        /* Original custom actor event 0x9C is deliberately not dispatched. */
        if (animation != 0) {
            if (animation_list != 0) {
                if ((*(unsigned int *)(actor + 0x7C) & 0x1000u) == 0) {
                    func_8008C200(*(short *)(marker + 0x10), animation_list,
                        func_8008AEDC(animation));
                }
                func_800DF72C(func_800AE080(*(short *)(marker + 0x10)));
            }
        } else if (animation_list != 0) {
            func_800ADD80(*(short *)(marker + 0x10), animation_list);
        }
    }
    if (expression != 0) {
        _suexpression_entrypoint_11(expression, actor);
    }
    func_800DF410(actor[0x9B]);
    func_800DF830(*(unsigned short *)(actor + 0x7A) >> 14);
    func_800DF738(_subaddieskeleton_entrypoint_4(actor));
    if ((actor[0x70] & 1u) != 0 || (*(unsigned int *)(actor + 0x70) & 0x200000u) != 0) {
        func_800DF818(func_80103CDC(actor, model));
    }
    /* The appearance setup clears precisely these enable bits if the model has
     * no appearance section. Retain its render setup, but not that persistent
     * flag change on an extra draw that the demo originally skipped. */
    saved_appearance = actor[0x7B] & 0xC0u;
    saved_deform = actor[0x77] & 0x40u;
    func_80106A98(actor, model);
    actor[0x7B] = (actor[0x7B] & 0x3Fu) | saved_appearance;
    actor[0x77] = (actor[0x77] & 0xBFu) | saved_deform;
    demo_expression_selectors(actor);
    animated_slot = func_800D731C(*(unsigned short *)(marker + 0x14));
    if (animated_slot != 0) {
        func_800DF7E8(animated_slot & 0xFF);
    }
    func_80103D70(actor);
    /* No actor[0x7E] |= 0x10: original gameplay still sees this draw as culled. */
}
