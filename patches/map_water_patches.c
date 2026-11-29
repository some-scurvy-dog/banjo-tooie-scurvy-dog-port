/* Tooie's vertex processor applies effects to a scratch block, then scatters each
 * finished vertex into the selected map bank. Carry the wibble writer's unrounded
 * Y alongside that one block. The original packed positions, ST and colors remain
 * available to the game and to every draw that uses the original vertex segment. */
#include "common.h"
#include "memory.h"
#include "map_water_values.h"

#define PATCH __attribute__((section(".recomp_force_patch"), noinline))
typedef struct {
    s16 xyz[3];
    u16 destination;
    s16 st[2];
    u8 rgba[4];
} MapVertex;

typedef struct {
    u8 kind, pad;
    s16 definition_index;
    void *state;
} EffectInstance;

typedef struct {
    s16 first;
    u8 count, dirty;
    s16 min_bounds[3], max_bounds[3];
    u32 other;
} VertexBlock;

typedef struct { u16 start, length; } RangeList;
typedef struct { u8 count, first; } VertexRange;
typedef void (*Update)(void *, s32, MapVertex *, s32);
typedef struct { void *other[3]; Update update; void *last; } EffectMethods;

_Static_assert(sizeof(MapVertex) == 16 && sizeof(VertexBlock) == 20 &&
    sizeof(EffectInstance) == 8 && sizeof(EffectMethods) == 20, "VP asset layout");

extern const EffectMethods D_808008C0_vpmodule[];
s32 func_800E3DC0(s16 *min_bounds, s16 *max_bounds);
f32 func_808003F0_vpwibble(void *state, MapVertex *vertex, f32 tex_offset[2]);

/* The map owner resolves the actual target bank. Other VP callers keep their
 * original integer path. The work count is a byte in the game asset. */
u32 tooie_map_water_targets(void *state, void *definition, void *header, f32 *targets[4], u32 *count);
void tooie_map_water_updated(void *header);
static struct {
    MapVertex *base;
    f32 y[255];
    u32 count, busy, recording;
} work;

/* Original VP callback. Evaluate the original wave kernel once per vertex. The
 * two supported height modes differ in where they get the wave's base height. */
PATCH void vpwibble_entrypoint_3(u8 *state, s32 block_index, MapVertex *vertices, s32 count) {
    (void)block_index;
    for (s32 i = 0; i < count; ++i) {
        MapVertex *v = &vertices[i];
        f32 tex_offset[2];
        f32 wave = func_808003F0_vpwibble(state, v, tex_offset);
        u8 mode = state[0x31];
        if (mode == 1 || mode == 2) {
            f32 y = tooie_water_wave_y(mode, *(s16 *)(state + 0x18), v->xyz[1], wave);
            v->xyz[1] = (s16)(s32)y;
            if (work.recording) {
                u32 offset = (u32)v - (u32)work.base;
                if (!(offset & 15u) && offset / 16u < work.count)
                    work.y[offset / 16u] = y;
            }
        }
        if (state[0x32]) {
            s32 gain = (s32)((f32)state[0x30] + wave * *(f32 *)(state + 0x20));
            for (u32 channel = 0; channel < 3; ++channel)
                v->rgba[channel] = (u8)(((u32)v->rgba[channel] * (u32)gain) >> 8);
        }
        if (state[0x33]) {
            f32 scale = *(f32 *)(state + 0x1C);
            v->st[0] = (s16)(s32)(tex_offset[0] * scale + (f32)v->st[0]);
            v->st[1] = (s16)(s32)(tex_offset[1] * scale + (f32)v->st[1]);
        }
    }
}

/* The five original instance kinds use 20-byte method rows. Keep the real
 * overlay dispatcher, callback order and both original aligned copy operations. */
PATCH void vpmodule_entrypoint_3(u8 *state, u8 *definition, u8 *header) {
    s32 block_count = *(s32 *)(definition + 0x14);
    if (block_count <= 0) return;
    MapVertex *output = (MapVertex *)(header + 0x18);
    EffectInstance *instances = (EffectInstance *)(state + 8);
    s32 instance_count = *(s32 *)(definition + 0x2C);
    VertexBlock *blocks = (VertexBlock *)(definition + *(s32 *)(definition + 0x1C));
    u32 vertex_count = 0;
    f32 *targets[4];
    u32 target_count = tooie_map_water_targets(state, definition, header, targets, &vertex_count);
    u32 own_work = target_count && !work.busy;
    u32 outer_recording = work.recording;
    work.recording = 0;
    if (own_work) work.busy = 1;

    for (s32 b = 0; b < block_count; ++b) {
        VertexBlock *block = &blocks[b];
        if (!block->dirty || !func_800E3DC0(block->min_bounds, block->max_bounds)) continue;
        MapVertex *original = (MapVertex *)(state + *(s32 *)state);
        MapVertex *scratch = (MapVertex *)(state + *(s32 *)(state + 4));
        aligned8_memcpy(scratch, original + block->first, block->count * 16);
        if (own_work) {
            work.base = scratch;
            work.count = block->count;
            for (u32 j = 0; j < block->count; ++j) work.y[j] = 0.0f;
        }
        for (s32 i = 0; i < instance_count; ++i) {
            EffectInstance *instance = &instances[i];
            u8 *effect = definition + ((s32 *)(definition + 0x30))[instance->definition_index];
            RangeList *directory = (RangeList *)(effect + 0x14);
            u8 *ranges = (u8 *)(directory + block_count);
            const u8 *end = ranges + directory[b].start + directory[b].length;
            for (const u8 *p = ranges + directory[b].start; p < end; p += sizeof(VertexRange)) {
                const VertexRange *range = (const VertexRange *)p;
                /* Row 1 is the original wibble dispatcher. Other selected rows
                 * edit color or ST. A foreign row cannot lend a prior float Y. */
                if (own_work && instance->kind > 4u)
                    for (u32 j = range->first; j < (u32)range->first + range->count && j < work.count; ++j)
                        work.y[j] = 0.0f;
                work.recording = own_work && instance->kind == 1u;
                D_808008C0_vpmodule[instance->kind].update(instance->state, b,
                    scratch + range->first, range->count);
                work.recording = 0;
            }
        }
        for (u32 j = 0; j < block->count; ++j) {
            u32 vertex = scratch[j].destination & 0x7FFFu;
            aligned8_memcpy(output + vertex, scratch + j, sizeof(MapVertex));
            if (vertex < vertex_count) {
                for (u32 k = 0; k < target_count; ++k)
                    targets[k][vertex] = own_work ? work.y[j] : 0.0f;
            }
        }
        block->dirty = 0;
    }
    if (own_work) work.busy = 0;
    work.recording = outer_recording;
    if (target_count) tooie_map_water_updated(header);
}
