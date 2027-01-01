#ifndef TOOIE_DETAILS_GUEST_H
#define TOOIE_DETAILS_GUEST_H
/* Called from existing guest owners. No player address crosses into the host. */
void tooie_details_update(void* player, unsigned int allowed);
void tooie_details_retire(void* player);
void tooie_details_move(void* previous, void* next, unsigned int slot);
void tooie_details_world_changed(void);
void tooie_details_hud_draw(int counter);
/* Scope the ordinary camera to this player's original camera update. */
void tooie_orbit_begin(void* player);
void tooie_orbit_end(void* player);
void tooie_orbit_cancel(void* player);
void tooie_orbit_retire(void* player);
void tooie_orbit_reset(void);
#endif
