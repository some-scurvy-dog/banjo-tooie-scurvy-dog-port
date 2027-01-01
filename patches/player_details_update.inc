/* Compiled in player_details.c. The host test exercises this same update
 * with a synthetic roster and getter results. */
static PlayerState* sampled_player;
static u32 sampled_slot;
static u32 sampled_map;
static u32 player_lifetime;
static u32 world_revision = 1;
static u32 player_updates;
static u32 flip_generation;
static u32 flip_slot;

/* Consume a bsbflip_update observation once at the controlled sample.
 * Keep the slot, never a second player pointer or assumed state ID. */
void tooie_details_flap_flip(PlayerState* self) {
    u32 visible = tooie_details_requested();
    if (!visible) return;
    u32 slot = func_800F54E4();
    if (slot < 8u && D_80135490[slot] == self) {
        flip_slot = slot;
        flip_generation = visible;
    }
}

static u32 next_serial(u32 value) {
    return value == 0xFFFFFFFFu ? 1u : value + 1u;
}

static void clear_details(u32 visible) {
    sampled_player = 0;
    flip_generation = 0;
    if (visible) tooie_details_publish(visible, 0);
}

void tooie_details_retire(void* player) {
    /* Retire also runs before a reused slot has its first sample. */
    if (flip_generation && (!D_80135490[flip_slot] || D_80135490[flip_slot] == player)) {
        flip_generation = 0;
    }
    if (sampled_player && sampled_player == player) {
        clear_details(tooie_details_requested());
    }
}

/* Like BK's prop move, an existing roster record can change address without
 * becoming a different player. Only the actual compaction owner calls this,
 * before publishing its new pointer. Reinitialization and free still retire. */
void tooie_details_move(void* previous, void* next, unsigned int slot) {
    if (!previous || previous == next) return;
    if (!next || slot >= 8u || D_80135490[slot] != previous) {
        tooie_details_retire(previous);
        return;
    }
    if (sampled_player == previous) {
        if (slot == sampled_slot) sampled_player = (PlayerState*)next;
        else clear_details(tooie_details_requested());
    }
}

void tooie_details_world_changed(void) {
    /* These hooks can run before an early return. This invalidates old
     * samples but cannot be used to count successful room arrivals. */
    world_revision = next_serial(world_revision);
    clear_details(tooie_details_requested());
}

void tooie_details_update(void* player, unsigned int allowed) {
    u32 visible = tooie_details_requested();
    if (!visible) {
        flip_generation = 0;
        return;
    }

    u32 slot = func_800F54E4();
    if (slot >= 8u || D_801354B0[slot] || !D_80135490[slot] || func_800A9CAC()) {
        clear_details(visible);
        return;
    }
    PlayerState* self = D_80135490[slot];
    u32 flip = flip_generation;
    if (sampled_player && (sampled_player != self || sampled_slot != slot)) {
        clear_details(visible);
    }
    /* Other players, including their denied updates, cannot become the
     * displayed player or retire the still-controlled one. */
    if (self != player) return;
    flip_generation = 0;
    if (!allowed || !components_ready(self) || (u32)self->unk184 != slot) {
        clear_details(visible);
        return;
    }
    s32 map = func_800EA05C();
    if (map <= 0 || map > 0xFFFF) {
        clear_details(visible);
        return;
    }
    if (!sampled_player || sampled_map != (u32)map) {
        sampled_player = self;
        sampled_slot = slot;
        sampled_map = (u32)map;
        player_lifetime = next_serial(player_lifetime);
    }

    TooiePlayerDetails sample;
    sample.version = TOOIE_PLAYER_DETAILS_VERSION;
    sample.bytes = sizeof(sample);
    sample.visible = visible;
    player_updates = next_serial(player_updates);
    sample.update = player_updates;
    sample.world_revision = world_revision;
    sample.player_lifetime = player_lifetime;
    sample.map = sampled_map;
    sample.slot = sampled_slot;
    sample.state = (u32)bs_getCurrentState(self);
    sample.form = (u32)func_800A3274(self);
    sample.grounded = func_800A0FCC(self) != 0;
    func_8009C128(self, sample.position);
    func_8009BB24(self, sample.velocity);
    sample.facing = yaw_get(self);
    sample.target = yaw_getIdeal(self);
    sample.slope_progress = slope_progress(self);
    sample.controller_port = (u32)bakey_getControllerIndex(self);
    sample.move_flags = flip == visible && flip_slot == slot ? TOOIE_MOVE_FLAP_FLIP : 0u;
    if (func_8009CA70(self, (s32)sample.state, 0x40)) sample.move_flags |= TOOIE_MOVE_TROT;
    if (sample.state == BS_STATE_F_BBUSTER) sample.move_flags |= TOOIE_MOVE_BUSTER;
    tooie_details_pad(&sample);
    tooie_camera_sample(self, &sample.camera);
    tooie_details_eggs(self, &sample);
    tooie_details_publish(visible, &sample);
}
