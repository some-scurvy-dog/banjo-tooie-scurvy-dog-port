#ifndef TOOIE_DEMO_RENDER_H
#define TOOIE_DEMO_RENDER_H
#ifdef __cplusplus
extern "C" {
#endif

/* Guest draw-local state. Callers save/restore it on their C stack, so a nested
 * model/player draw cannot clear an enclosing extra demo draw's restrictions. */
extern int tooie_demo_render_only;

void tooie_demo_animation_prepare(void *animation_control);
void tooie_demo_actor_predraw(void *actor);
/* Original generic actor pre-callback identity; not a new replacement. */
int func_801015D0(void *actor);

#ifdef __cplusplus
}
#endif
#endif
