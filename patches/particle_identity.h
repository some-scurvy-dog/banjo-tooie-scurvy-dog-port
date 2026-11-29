#ifndef TOOIE_PARTICLE_IDENTITY_H
#define TOOIE_PARTICLE_IDENTITY_H
/* Per-particle identity of Tooie's core particle emitters (patches/particle_patches.c), the BK
 * particle_transform_tagging.c rule (__particleEmitter_initParticle numbers each particle; the draw tags it):
 *   storage: the particle's 2-byte tail padding (0x3A of the 0x3C-byte record), which no original code reads or
 *     writes; the update's removal copies whole records (rare_memcpy of 0x3C), so a serial moves with its particle;
 *   birth: every particle comes from the emitter init func_800B9B50, called only by the burst func_800BA22C and by
 *     the update func_800B4790's tail emission. The burst stamps after each init. The update clears flag bit 7 (0x39,
 *     set by the init) on every survivor before its tail emission appends at most one particle, so when the update
 *     returns its own birth is the last record if and only if that record has bit 7 set; its two callers stamp it,
 *     except after an update that returned at once (D_80127F1C clear), which clears and appends nothing;
 *   draw: each draw sample (view, phase) of a particle has its own 256-ID window, as for actors.
 * One serial counter for all emitters, wrapping modulo TOOIE_PARTICLE_SERIALS births: a particle still alive that many
 * births later shares its windows with the newest one (finite reuse, as the actor IDs). Shared by the guest owner
 * and the native test (tests/particle_identity_test.cpp). */
#define TOOIE_PARTICLE_SERIALS 0x8000u
#define TOOIE_PARTICLE_VIEWS 4u
#define TOOIE_PARTICLE_PHASES 7u
#define TOOIE_PARTICLE_SAMPLES (TOOIE_PARTICLE_VIEWS * TOOIE_PARTICLE_PHASES)
#define TOOIE_PARTICLE_ID_WINDOW 256u
#define TOOIE_PARTICLE_ID_START 0x01000000u
#define TOOIE_PARTICLE_ID_END \
    (TOOIE_PARTICLE_ID_START + TOOIE_PARTICLE_SERIALS * TOOIE_PARTICLE_SAMPLES * TOOIE_PARTICLE_ID_WINDOW)
#define TOOIE_PARTICLE_RECORD 0x3Cu
#define TOOIE_PARTICLE_FLAGS 0x39u
#define TOOIE_PARTICLE_INIT_FLAG 0x80u
#define TOOIE_PARTICLE_TAIL 0x3Au

/* The serial in the 2-byte tail, high byte first. */
static inline void tooie_particle_set_serial(unsigned char* tail, unsigned int serial) {
    tail[0] = (unsigned char)((serial >> 8) & 0x7Fu);
    tail[1] = (unsigned char)(serial & 0xFFu);
}
static inline unsigned int tooie_particle_serial(const unsigned char* tail) {
    return (((unsigned int)tail[0] << 8) | (unsigned int)tail[1]) & (TOOIE_PARTICLE_SERIALS - 1u);
}
static inline unsigned int tooie_particle_next(unsigned int serial) {
    return (serial + 1u) & (TOOIE_PARTICLE_SERIALS - 1u);
}
/* Sprite particles (BK NORMAL_PARTICLE, separate from the MODEL_PARTICLE windows): one group ID per serial and draw
 * sample, packed after the model windows and below the product family base. */
#define TOOIE_PARTICLE_SPRITE_ID_START TOOIE_PARTICLE_ID_END
#define TOOIE_PARTICLE_SPRITE_ID_END (TOOIE_PARTICLE_SPRITE_ID_START + TOOIE_PARTICLE_SERIALS * TOOIE_PARTICLE_SAMPLES)
static inline unsigned int tooie_particle_sprite_id(unsigned int serial, unsigned int view, unsigned int phase) {
    if (view >= TOOIE_PARTICLE_VIEWS || phase >= TOOIE_PARTICLE_PHASES) return 0u;
    return TOOIE_PARTICLE_SPRITE_ID_START + (serial & (TOOIE_PARTICLE_SERIALS - 1u)) * TOOIE_PARTICLE_SAMPLES +
           view * TOOIE_PARTICLE_PHASES + phase;
}
/* A model particle's window for one draw sample; 0 outside the actor sample bounds: no particle identity. */
static inline unsigned int tooie_particle_id(unsigned int serial, unsigned int view, unsigned int phase) {
    if (view >= TOOIE_PARTICLE_VIEWS || phase >= TOOIE_PARTICLE_PHASES) return 0u;
    return TOOIE_PARTICLE_ID_START + (((serial & (TOOIE_PARTICLE_SERIALS - 1u)) * TOOIE_PARTICLE_SAMPLES) +
                                      view * TOOIE_PARTICLE_PHASES + phase) * TOOIE_PARTICLE_ID_WINDOW;
}
#endif
