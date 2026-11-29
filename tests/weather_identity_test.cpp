// Weather particle identity (patches/weather_identity.h, used by patches/weather_patches.c): the ID domain against
// the live ID domains (patches/silo/bk_pipeline.h and the domains it lists), the per-sample windows, and the identity
// rule under the original container operations of the effects' vectors (deps decomp src/core2/vector.c): the spawn's
// vector_push_back reusing whatever bytes the slot holds, vector_erase's ordered copy, vector_clear and the
// heap_realloc growth copy. The same header supplies creation capacities and the extra-spawn cadence.
// Arithmetic and a container model only; no guest code, game data or pixels run here.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <set>
#include <vector>
#include "bk_pipeline.h"
#include "weather_identity.h"
#include "camera_identity.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}

// One effect's vector: whole records of `size` bytes with the serial in the 3-byte tail at `tail`, plus a parallel
// ground-truth particle number (never stored in the record) moved by the same operations.
struct Effect {
    size_t size, tail;
    std::vector<unsigned char> bytes;   // capacity region; [0, count*size) live
    std::vector<uint64_t> truth;        // parallel to the capacity region
    size_t count = 0;
    unsigned serial = 0;
    void grow() {  // heap_realloc: copies the whole block, the new tail holds arbitrary bytes
        size_t slots = bytes.size() / size + 5;
        std::vector<unsigned char> b(slots * size, 0xA5);
        std::memcpy(b.data(), bytes.data(), bytes.size());
        bytes.swap(b);
        truth.resize(slots, ~0ull);
    }
    void spawn(uint64_t particle) {  // vector_push_back, then the spawn writes its fields and stamps the serial
        if ((count + 1) * size > bytes.size()) grow();
        unsigned char* r = &bytes[count * size];
        std::memset(r, 0x11, tail);  // the spawn's own fields; the tail keeps the slot's previous bytes until stamped
        tooie_weather_set_serial(r + tail, serial);
        serial = tooie_weather_next(serial);
        truth[count++] = particle;
    }
    void erase(size_t index) {  // vector_erase: copy the following records down; the old last slot keeps its bytes
        std::memmove(&bytes[index * size], &bytes[(index + 1) * size], (count - index - 1) * size);
        for (size_t i = index; i + 1 < count; ++i) truth[i] = truth[i + 1];
        --count;
    }
    void clear() { count = 0; }  // vector_clear: the records' bytes stay behind
    unsigned id(size_t i, unsigned start, unsigned view, unsigned phase) const {
        return tooie_weather_id(start, tooie_weather_serial(&bytes[i * size + tail]), view, phase);
    }
};

// Runs a random spawn/erase/clear history and checks, every frame, that each live particle keeps its ID, that IDs
// are unique, and that a newborn does not carry a previous-frame ID. The modelled lifetimes stay below the serial wrap,
// so this checks the stamping and movement rule, not uniqueness past the finite wrap. Returns stable && fresh.
bool run(Effect& e, unsigned start, unsigned seed, size_t capacity, bool slot_identity, const char* name) {
    std::mt19937 rng(seed);
    std::map<uint64_t, unsigned> last;  // particle -> its ID in the previous frame
    uint64_t next_particle = 0;
    bool stable = true, unique = true, fresh = true;
    for (int frame = 0; frame < 20000; ++frame) {
        if (rng() % 997 == 0) e.clear();
        for (size_t i = 0; i < e.count;) {  // the update erases ended particles in place
            if (rng() % 9 == 0) e.erase(i); else ++i;
        }
        if (e.count < capacity) e.spawn(next_particle++);  // one spawn per update, as the original
        std::map<uint64_t, unsigned> now;
        std::set<unsigned> ids, previous;
        for (const auto& [p, id] : last) previous.insert(id);
        for (size_t i = 0; i < e.count; ++i) {
            unsigned id = slot_identity ? tooie_weather_id(start, unsigned(i), 0, 0) : e.id(i, start, 0, 0);
            uint64_t p = e.truth[i];
            unique = unique && ids.insert(id).second;
            auto it = last.find(p);
            if (it != last.end()) stable = stable && it->second == id;
            else fresh = fresh && !previous.count(id);
            now[p] = id;
        }
        last.swap(now);
    }
    char what[160];
    std::snprintf(what, sizeof what, "%s: live particles keep their ID through erase, clear and growth", name);
    if (!slot_identity) check(stable, what);
    std::snprintf(what, sizeof what, "%s: IDs unique each frame; newborns take fresh IDs (lifetimes below the wrap)", name);
    if (!slot_identity) check(unique && fresh, what);
    return stable && fresh;
}
}  // namespace

int main() {
    // Domain: inside the pipeline's weather domain and disjoint from every live domain.
    check(TOOIE_WEATHER_RAIN_ID_START == TOOIE_BK_WEATHER_ID_START && TOOIE_WEATHER_ID_END == TOOIE_BK_WEATHER_ID_END &&
          TOOIE_WEATHER_SAMPLES == TOOIE_BK_SAMPLE_COUNT && TOOIE_WEATHER_ID_WINDOW == TOOIE_BK_TRANSFORM_ID_COUNT,
          "weather identity matches the pipeline domain and sample layout");
    struct Range { uint64_t begin, end; const char* name; };
    const Range live[] = {
        {0x10000000u, 0x20000000u, "product family"},
        {TOOIE_BK_PLAYER_ID_START, TOOIE_BK_PLAYER_SLOT_ID_END, "player and shadow"},
        {TOOIE_BK_MENU_ID_START, TOOIE_BK_MENU_ID_END + 5u * TOOIE_BK_TRANSFORM_ID_COUNT, "menu and transitions"},
        {TOOIE_BK_MENU_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET, TOOIE_BK_MENU_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET,
         "menu projection mirror"},
        {TOOIE_BK_UI_ID_START, TOOIE_BK_UI_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET, "UI and its mirror"},
        {0x30200000u, 0x30230001u, "option-box text and its projection"},
        {0x40000000u, 0x40800000u, "product labels"},
        {TOOIE_BK_ACTOR_ID_START, TOOIE_BK_ACTOR_ID_END, "actors"},
        {0x90000000u, 0x100000000ull, "bridge, camera, CPU625, backpack621"},
    };
    bool disjoint = TOOIE_WEATHER_RAIN_ID_START < TOOIE_WEATHER_LEAVES_ID_START &&
                    TOOIE_WEATHER_LEAVES_ID_START < TOOIE_WEATHER_ID_END;
    for (const Range& r : live) {
        disjoint = disjoint && (TOOIE_WEATHER_ID_END <= r.begin || r.end <= TOOIE_WEATHER_RAIN_ID_START);
    }
    check(disjoint, "weather domain disjoint from every live ID domain");

    // Sample windows: every (serial, view, phase) has its own 256-ID window inside its effect; outside the actor
    // sample bounds the draw stays untagged.
    bool windows = true;
    std::set<unsigned> seen;
    for (unsigned start : {TOOIE_WEATHER_RAIN_ID_START, TOOIE_WEATHER_LEAVES_ID_START}) {
        for (unsigned serial : {0u, 1u, 77u, TOOIE_WEATHER_SERIALS - 1u}) {
            for (unsigned view = 0; view < TOOIE_WEATHER_VIEWS; ++view) {
                for (unsigned phase = 0; phase < TOOIE_WEATHER_PHASES; ++phase) {
                    unsigned id = tooie_weather_id(start, serial, view, phase);
                    windows = windows && id >= start && id + TOOIE_WEATHER_ID_WINDOW - 1u < start + TOOIE_WEATHER_EFFECT_IDS &&
                              !(id % TOOIE_WEATHER_ID_WINDOW) && seen.insert(id).second;
                }
            }
        }
    }
    windows = windows && tooie_weather_id(TOOIE_WEATHER_RAIN_ID_START, 5u, TOOIE_WEATHER_VIEWS, 0u) == 0u &&
              tooie_weather_id(TOOIE_WEATHER_RAIN_ID_START, 5u, 0u, TOOIE_WEATHER_PHASES) == 0u;
    check(windows, "one window per serial and draw sample; none outside the sample bounds");
    unsigned char tail[3];
    tooie_weather_set_serial(tail, TOOIE_WEATHER_SERIALS - 1u);
    check(tooie_weather_serial(tail) == TOOIE_WEATHER_SERIALS - 1u && tail[0] == 0u &&
          tooie_weather_next(TOOIE_WEATHER_SERIALS - 1u) == 0u, "tail encoding and serial wrap");

    check(tooie_weather_rain_capacity(0) == 300 && tooie_weather_rain_capacity(2) == 30 &&
          tooie_weather_leaf_capacity(0) == 250 && tooie_weather_leaf_capacity(2) == 50,
          "ordinary and demo capacities at effect creation");
    // The resident command pool and matrix arena carry an allowance for exactly the added weather draws.
    check(unsigned((tooie_weather_rain_capacity(0) - tooie_weather_rain_capacity(1)) +
                   (tooie_weather_leaf_capacity(0) - tooie_weather_leaf_capacity(1))) ==
              TOOIE_BRIDGE_WEATHER_EXTRA_DRAWS && TOOIE_BRIDGE_EFFECT_VIEWS == TOOIE_WEATHER_VIEWS &&
              TOOIE_BRIDGE_EFFECT_VIEWS == TOOIE_BK_VIEW_COUNT,
          "the MAIN/matrix effect allowance covers the added ordinary weather draws in every view");
    unsigned rain_spawns = 0, leaf_spawns = 0;
    check(!tooie_weather_extra_due(&rain_spawns, 0) && rain_spawns == 1u, "first ordinary rain spawn");
    check(!tooie_weather_extra_due(&rain_spawns, 2) && rain_spawns == 1u, "demo leaves ordinary rain count alone");
    check(!tooie_weather_extra_due(&leaf_spawns, 0) && leaf_spawns == 1u, "leaves have their own spawn count");
    check(tooie_weather_extra_due(&rain_spawns, 0) && rain_spawns == 0u, "second ordinary rain spawn earns one attempt");
    check(tooie_weather_extra_due(&leaf_spawns, 0) && leaf_spawns == 0u, "second ordinary leaf spawn earns one attempt");

    // The identity rule under the original container operations: rain drops (0x1C, tail 0x19), leaves (0x38, 0x35).
    Effect rain{0x1Cu, 0x19u}, leaves{0x38u, 0x35u};
    run(rain, TOOIE_WEATHER_RAIN_ID_START, 1u, 60u, false, "rain");
    run(leaves, TOOIE_WEATHER_LEAVES_ID_START, 2u, 120u, false, "leaves");
    // Contrast: a slot-index identity (what a pointer/slot-only rule gives) changes under the ordered erase.
    Effect slots{0x1Cu, 0x19u};
    check(!run(slots, TOOIE_WEATHER_RAIN_ID_START, 3u, 60u, true, "slot"),
          "contrast: a slot identity moves to another particle after an erase");
    std::printf("%s\n", failures ? "weather_identity: FAILED" : "weather_identity: ok");
    return failures ? 1 : 0;
}
