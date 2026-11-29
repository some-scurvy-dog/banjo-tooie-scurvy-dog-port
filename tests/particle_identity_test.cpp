// Core emitter particle identity (patches/particle_identity.h, used by patches/particle_patches.c): the ID domain
// against the live domains, the per-sample windows, and the stamping rule under the original emitter operations as
// read from the local decomp asm: the init (func_800B9B50) rewrites the record up to 0x39 and sets flag bit 7; the
// burst (func_800BA22C) appends and inits; the update (func_800B4790) clears bit 7 on every survivor, removes a
// particle by copying the last whole record over it (rare_memcpy 0x3C) and re-processing that slot, then may append
// one particle by its tail emission; a paused update returns before any of this; each draw ors its result into
// bit 7. Bursts happen before or after the update, and a frame may draw twice. A container model only; no guest code,
// game data or pixels run here.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <set>
#include <vector>
#include "bk_pipeline.h"
#include "particle_identity.h"
#include "weather_identity.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}
constexpr size_t kRecord = TOOIE_PARTICLE_RECORD;

struct Emitter {
    std::vector<unsigned char> bytes;  // capacity slots
    std::vector<uint64_t> truth;       // ground-truth particle number, moved like the records
    size_t count = 0, capacity;
    explicit Emitter(size_t cap) : bytes(cap * kRecord, 0x5A), truth(cap, ~0ull), capacity(cap) {}
    unsigned char* at(size_t i) { return &bytes[i * kRecord]; }
    void init(size_t i, uint64_t particle) {  // the init: fields up to 0x39 and bit 7; the tail keeps old bytes
        std::memset(at(i), 0x33, TOOIE_PARTICLE_FLAGS);
        at(i)[TOOIE_PARTICLE_FLAGS] = 0x05 | TOOIE_PARTICLE_INIT_FLAG;
        truth[i] = particle;
    }
};
unsigned g_serial = 0;
void stamp(unsigned char* record) {
    tooie_particle_set_serial(record + TOOIE_PARTICLE_TAIL, g_serial);
    g_serial = tooie_particle_next(g_serial);
}
void burst(Emitter& e, uint64_t& next, int n) {  // func_800BA22C as patched: init then stamp
    for (; n > 0; --n) {
        if (e.count < e.capacity) {
            e.init(e.count, next++);
            stamp(e.at(e.count));
            ++e.count;
        }
    }
}
void update(Emitter& e, uint64_t& next, std::mt19937& rng, bool paused) {  // func_800B4790, original
    if (paused) return;
    for (size_t i = 0; i < e.count;) {
        if (rng() % 7 == 0) {  // removal: the last whole record over this one, then this slot again
            --e.count;
            std::memcpy(e.at(i), e.at(e.count), kRecord);
            e.truth[i] = e.truth[e.count];
            continue;
        }
        e.at(i)[TOOIE_PARTICLE_FLAGS] &= 0x7F;
        ++i;
    }
    if (rng() % 2 == 0 && e.count < e.capacity) {  // tail emission
        e.init(e.count, next++);
        ++e.count;
    }
}
void stamp_update_birth(Emitter& e, bool paused) {  // the patched callers after func_800B4790 (paused: D_80127F1C 0)
    if (!paused && e.count && (e.at(e.count - 1)[TOOIE_PARTICLE_FLAGS] & TOOIE_PARTICLE_INIT_FLAG)) stamp(e.at(e.count - 1));
}
void draw(Emitter& e, std::mt19937& rng) {
    for (size_t i = 0; i < e.count; ++i) {
        if (rng() % 3) e.at(i)[TOOIE_PARTICLE_FLAGS] |= TOOIE_PARTICLE_INIT_FLAG;
    }
}
}  // namespace

int main() {
    check(TOOIE_PARTICLE_ID_START == TOOIE_BK_PARTICLE_ID_START && TOOIE_PARTICLE_ID_END == TOOIE_BK_PARTICLE_ID_END &&
          TOOIE_PARTICLE_SAMPLES == TOOIE_BK_SAMPLE_COUNT && TOOIE_PARTICLE_ID_WINDOW == TOOIE_BK_TRANSFORM_ID_COUNT,
          "particle identity matches the pipeline domain and sample layout");
    struct Range { uint64_t begin, end; };
    const Range live[] = {
        {0x10000000u, 0x20000000u}, {TOOIE_BK_PLAYER_ID_START, TOOIE_BK_PLAYER_SLOT_ID_END},
        {TOOIE_BK_MENU_ID_START, 0x30230001u}, {TOOIE_BK_DIALOG_TEXT_ID_START, TOOIE_BK_DIALOG_TEXT_ID_END},
        {TOOIE_BK_HUD_TEXT_ID_START, TOOIE_BK_HUD_TEXT_ID_END}, {TOOIE_BK_HUD_ID_START, TOOIE_BK_HUD_ID_END},
        {TOOIE_WEATHER_RAIN_ID_START, TOOIE_WEATHER_ID_END},
        {0x40000000u, 0x40800000u}, {TOOIE_BK_ACTOR_ID_START, TOOIE_BK_ACTOR_ID_END}, {0x90000000u, 0x100000000ull},
    };
    bool disjoint = TOOIE_PARTICLE_ID_START != 0u;
    for (const Range& r : live) disjoint = disjoint && (TOOIE_PARTICLE_SPRITE_ID_END <= r.begin || r.end <= TOOIE_PARTICLE_ID_START);
    check(disjoint, "model and sprite particle domains disjoint from every live ID domain (weather, dialog/HUD text, HUD items)");
    bool windows = true;
    std::set<unsigned> seen;
    for (unsigned serial : {0u, 1u, 999u, TOOIE_PARTICLE_SERIALS - 1u}) {
        for (unsigned view = 0; view < TOOIE_PARTICLE_VIEWS; ++view) {
            for (unsigned phase = 0; phase < TOOIE_PARTICLE_PHASES; ++phase) {
                unsigned id = tooie_particle_id(serial, view, phase);
                windows = windows && id >= TOOIE_PARTICLE_ID_START &&
                          id + TOOIE_PARTICLE_ID_WINDOW - 1u < TOOIE_PARTICLE_ID_END && !(id % TOOIE_PARTICLE_ID_WINDOW) &&
                          seen.insert(id).second;
            }
        }
    }
    windows = windows && tooie_particle_id(3u, TOOIE_PARTICLE_VIEWS, 0u) == 0u &&
              tooie_particle_id(3u, 0u, TOOIE_PARTICLE_PHASES) == 0u;
    unsigned char tail[2];
    tooie_particle_set_serial(tail, TOOIE_PARTICLE_SERIALS - 1u);
    windows = windows && tooie_particle_serial(tail) == TOOIE_PARTICLE_SERIALS - 1u &&
              tooie_particle_next(TOOIE_PARTICLE_SERIALS - 1u) == 0u;
    check(windows, "one window per serial and draw sample; tail encoding and wrap");
    // Sprite particles: their own compact domain after the model windows, one ID per serial and sample.
    bool sprites = TOOIE_PARTICLE_SPRITE_ID_START == TOOIE_BK_PARTICLE_SPRITE_ID_START &&
                   TOOIE_PARTICLE_SPRITE_ID_END == TOOIE_BK_PARTICLE_SPRITE_ID_END &&
                   TOOIE_PARTICLE_SPRITE_ID_START >= TOOIE_PARTICLE_ID_END && TOOIE_PARTICLE_SPRITE_ID_END <= 0x10000000u;
    std::set<unsigned> sprite_ids;
    for (unsigned serial : {0u, 1u, 999u, TOOIE_PARTICLE_SERIALS - 1u}) {
        for (unsigned view = 0; view < TOOIE_PARTICLE_VIEWS; ++view) {
            for (unsigned phase = 0; phase < TOOIE_PARTICLE_PHASES; ++phase) {
                unsigned id = tooie_particle_sprite_id(serial, view, phase);
                sprites = sprites && id >= TOOIE_PARTICLE_SPRITE_ID_START && id < TOOIE_PARTICLE_SPRITE_ID_END &&
                          sprite_ids.insert(id).second && !seen.count(id);
            }
        }
    }
    sprites = sprites && tooie_particle_sprite_id(TOOIE_PARTICLE_SERIALS - 1u, TOOIE_PARTICLE_VIEWS - 1u,
                                                  TOOIE_PARTICLE_PHASES - 1u) == TOOIE_PARTICLE_SPRITE_ID_END - 1u &&
              tooie_particle_sprite_id(3u, TOOIE_PARTICLE_VIEWS, 0u) == 0u;
    check(sprites, "sprite particles: compact IDs in their own domain, none shared with model windows");

    // The rule under the original operations: three emitters, 20000 frames, bursts before or after the update,
    // paused updates and double draws.
    std::mt19937 rng(7u);
    std::vector<Emitter> emitters{Emitter(40), Emitter(12), Emitter(90)};
    uint64_t next = 0;
    std::map<uint64_t, unsigned> last;
    bool stable = true, unique = true, fresh = true;
    for (int frame = 0; frame < 20000; ++frame) {
        const bool paused = rng() % 50 == 0, burst_first = rng() % 2;
        for (Emitter& e : emitters) {
            if (burst_first && rng() % 4 == 0) burst(e, next, 1 + int(rng() % 4));
            update(e, next, rng, paused);
            stamp_update_birth(e, paused);
            if (!burst_first && rng() % 4 == 0) burst(e, next, 1 + int(rng() % 4));
        }
        std::map<uint64_t, unsigned> now;
        std::set<unsigned> ids, previous;
        for (const auto& [p, id] : last) previous.insert(id);
        for (Emitter& e : emitters) {
            for (size_t i = 0; i < e.count; ++i) {
                const unsigned id = tooie_particle_id(tooie_particle_serial(e.at(i) + TOOIE_PARTICLE_TAIL), 0u, 0u);
                const uint64_t p = e.truth[i];
                unique = unique && ids.insert(id).second;
                auto it = last.find(p);
                if (it != last.end()) stable = stable && it->second == id;
                else fresh = fresh && !previous.count(id);
                now[p] = id;
            }
            draw(e, rng);
            if (rng() % 5 == 0) draw(e, rng);
        }
        last.swap(now);
    }
    check(stable, "live particles keep their ID through removal copies, pauses and repeated draws");
    check(unique && fresh, "IDs unique each frame; births take fresh IDs (lifetimes below the wrap)");
    std::printf("%s\n", failures ? "particle_identity: FAILED" : "particle_identity: ok");
    return failures ? 1 : 0;
}
