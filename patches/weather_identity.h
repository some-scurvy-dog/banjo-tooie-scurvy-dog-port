#ifndef TOOIE_WEATHER_IDENTITY_H
#define TOOIE_WEATHER_IDENTITY_H
/* Per-particle identity of Tooie's weather particles (fxrain drops, fxleaves leaves; patches/weather_patches.c), the
 * BK weather_patches.c rule: each spawn takes the next serial of its effect and stores it in the particle's own 3-byte
 * tail padding (BK pad19/pad35), which no original code reads or writes. The serial therefore moves with its particle
 * through vector_erase's ordered copy and heap_realloc's growth, and a new particle never inherits a stale one: its
 * spawn is the only vector_push_back of the effect and stamps it at once. As for actors (bk_pipeline.c bk_actor_id), each
 * draw sample (view, phase) of a particle has its own 256-ID window: effect domain + ((serial * 28) + view * 7 +
 * phase) * 256. Shared by the guest owner and the native test (tests/weather_identity_test.cpp). */
#define TOOIE_WEATHER_SERIALS 0x2000u
#define TOOIE_WEATHER_VIEWS 4u
#define TOOIE_WEATHER_PHASES 7u
#define TOOIE_WEATHER_SAMPLES (TOOIE_WEATHER_VIEWS * TOOIE_WEATHER_PHASES)
#define TOOIE_WEATHER_ID_WINDOW 256u
#define TOOIE_WEATHER_EFFECT_IDS (TOOIE_WEATHER_SERIALS * TOOIE_WEATHER_SAMPLES * TOOIE_WEATHER_ID_WINDOW)
#define TOOIE_WEATHER_RAIN_ID_START 0x34000000u
#define TOOIE_WEATHER_LEAVES_ID_START (TOOIE_WEATHER_RAIN_ID_START + TOOIE_WEATHER_EFFECT_IDS)
#define TOOIE_WEATHER_ID_END (TOOIE_WEATHER_LEAVES_ID_START + TOOIE_WEATHER_EFFECT_IDS)

/* The Tooie effect accessors originally allocate 30 rain drops and 50 leaves. BK uses the same base counts and
 * allows more particles around the player in ordinary play. Each accessor decides only when creating its vector. */
static inline int tooie_weather_rain_capacity(int in_demo) {
    return in_demo ? 30 : 300;
}
static inline int tooie_weather_leaf_capacity(int in_demo) {
    return in_demo ? 50 : 250;
}

/* Called after a successful outer spawn. The extra attempt never advances this count or triggers another attempt. */
static inline int tooie_weather_extra_due(unsigned int *ordinary_spawns, int in_demo) {
    if (in_demo) return 0;
    *ordinary_spawns += 1u;
    if (*ordinary_spawns < 2u) return 0;
    *ordinary_spawns = 0u;
    return 1;
}

/* The serial in the 3-byte tail, high byte first (the top byte stays 0). */
static inline void tooie_weather_set_serial(unsigned char* tail, unsigned int serial) {
    tail[0] = 0u;
    tail[1] = (unsigned char)((serial >> 8) & 0xFFu);
    tail[2] = (unsigned char)(serial & 0xFFu);
}
static inline unsigned int tooie_weather_serial(const unsigned char* tail) {
    return (((unsigned int)tail[1] << 8) | (unsigned int)tail[2]) & (TOOIE_WEATHER_SERIALS - 1u);
}
/* The next spawn's serial. One counter per effect, shared by all its instances, wrapping modulo TOOIE_WEATHER_SERIALS:
 * a particle still alive TOOIE_WEATHER_SERIALS spawns of its effect later shares its windows with the newest one.
 * Identity is reused after a finite count, as the actor IDs are after TOOIE_BK_ACTOR_GENERATIONS. */
static inline unsigned int tooie_weather_next(unsigned int serial) {
    return (serial + 1u) & (TOOIE_WEATHER_SERIALS - 1u);
}
/* The particle's ID for one draw sample; 0 outside the actor sample bounds: no weather identity, and the ordinary
 * DE448 ownership applies. */
static inline unsigned int tooie_weather_id(unsigned int start, unsigned int serial, unsigned int view,
                                            unsigned int phase) {
    if (view >= TOOIE_WEATHER_VIEWS || phase >= TOOIE_WEATHER_PHASES) return 0u;
    return start + (((serial & (TOOIE_WEATHER_SERIALS - 1u)) * TOOIE_WEATHER_SAMPLES) +
                    view * TOOIE_WEATHER_PHASES + phase) * TOOIE_WEATHER_ID_WINDOW;
}
#endif
