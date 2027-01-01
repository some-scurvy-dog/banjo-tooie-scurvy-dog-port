/* Loaded only by player_details.c and its service-double test. D_8011AF50
 * pairs item 0x40 with counter 0xD1. Count returned slot draws separately
 * from inventory reads. A counter may already be visible before firing. */
static volatile u32 blue_draws;

void tooie_details_hud_draw(int counter) {
    if (counter == 0xD1 && (tooie_details_requested() & TOOIE_DETAILS_GAME_TEST)) {
        blue_draws = blue_draws + 1u;
    }
}

static void tooie_details_eggs(PlayerState* self, TooiePlayerDetails* sample) {
    sample->egg_valid = 0;
    sample->egg_type = 0;
    sample->blue_eggs = 0;
    sample->blue_hud_draws = 0;
    if (!(sample->visible & TOOIE_DETAILS_GAME_TEST)) return;
    sample->blue_hud_draws = blue_draws;

    /* Only the ordinary five choices in D_80117E30[0]. The overlay's
     * gcegg_entrypoint_5 maps ordinary type 1 to inventory 0x40. Do not
     * load that overlay or call 80094B14 (which can display an empty HUD)
     * to observe an action. 800D1510/1604 own the count buffer. */
    const u8* selector = egg_selector(self);
    if (!in_ram(selector, 2) || selector[0] != 0 || selector[1] >= 5 ||
        !in_ram(D_8012B250, sizeof(*D_8012B250))) return;
    s32 selected = func_80094510(self);
    if (selected < 1 || selected > 5) return;
    s32 count = func_800D1A04(0x40);
    if (count < 0) return;
    sample->egg_type = (u32)selected;
    sample->blue_eggs = (u32)count;
    sample->egg_valid = 1;
}
