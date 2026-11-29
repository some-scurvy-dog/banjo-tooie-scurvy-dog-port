/* Float Y comes from Tooie's real VP scatter. The base-map draw emits its segment
 * command before that scatter updates the very same integer bank. Keep a float
 * slice in the normal BK frame arena and finish it after the integer writes.
 * Only the two actual base passes, two guest vertex banks and four views enter
 * here. Ordinary section models and dbanim keep their own segment handling. */
#include "../map_water_values.h"
#define WATER_VERTEX_LIMIT (TOOIE_BK_FLOATS / 3u)
extern u8 D_801285B0[];
u32 tooie_world_group_room(const void *cursor, u32 bytes);

typedef struct {
    u32 frame, model, count, start;
} WaterHistory;
typedef struct {
    WaterHistory current, previous;
} WaterView;
typedef struct {
    u32 frame, count, start, has_velocity, previous_start;
} WaterDraw;
typedef struct {
    u32 header, model, runtime, definition, count;
    /* Zero represents the integer result. A nonzero wave is used only while its
     * packed integer still matches, including after a later integer write. */
    f32 y[WATER_VERTEX_LIMIT];
    WaterDraw draws[TOOIE_BK_VIEW_COUNT];
} WaterBank;

static WaterBank water_banks[2][2];
static WaterView water_views[2][TOOIE_BK_VIEW_COUNT];

void tooie_map_water_reset(void) {
    for (u32 pass = 0; pass < 2; ++pass) {
        for (u32 bank = 0; bank < 2; ++bank)
            water_banks[pass][bank].header = 0;
        for (u32 view = 0; view < TOOIE_BK_VIEW_COUNT; ++view) {
            water_views[pass][view].current.model = 0;
            water_views[pass][view].previous.model = 0;
        }
    }
}

static WaterBank *water_bank_for(u32 pass, u32 runtime, u32 definition, u32 header) {
    const u8 *owner = D_801285B0 + pass * 0x2Cu;
    u32 model = *(const u32 *)(owner + 0x0C);
    u32 index = owner[0x29];
    if (!runtime || !definition || !model || index > 1u || !silo_range(header, 24u, 3u) ||
        *(const u32 *)(owner + 0x1C) != runtime || *(const u32 *)(owner + 0x18) != definition ||
        ((const u32 *)(owner + 0x10))[index] != header) return 0;
    u32 count = *(const u16 *)(header + 0x16u) >> 1;
    if (!count || count > WATER_VERTEX_LIMIT || !silo_range(header + 24u, count * 16u, 1u)) return 0;
    WaterBank *bank = &water_banks[pass][index];
    if (bank->header != header || bank->runtime != runtime || bank->definition != definition ||
        bank->model != model || bank->count != count) {
        /* Some passes can name the same vertex allocation. An already-live
         * alias has the same physical contents, including unmodified vertices. */
        const f32 *shared = 0;
        for (u32 p = 0; p < 2u; ++p) for (u32 b = 0; b < 2u; ++b) {
            const WaterBank *other = &water_banks[p][b];
            const u8 *pass_owner = D_801285B0 + 0x2Cu * p;
            if (other != bank && other->header == header && other->model == model && other->count == count &&
                ((const u32 *)(pass_owner + 0x10))[b] == header && *(const u32 *)(pass_owner + 0x0C) == model &&
                *(const u32 *)(pass_owner + 0x1C) == other->runtime &&
                *(const u32 *)(pass_owner + 0x18) == other->definition) shared = other->y;
        }
        bank->header = header;
        bank->runtime = runtime;
        bank->definition = definition;
        bank->model = model;
        bank->count = count;
        for (u32 i = 0; i < count; ++i) bank->y[i] = shared ? shared[i] : 0.0f;
        for (u32 i = 0; i < TOOIE_BK_VIEW_COUNT; ++i) bank->draws[i].count = 0;
    }
    return bank;
}

static u32 water_has_height(const WaterBank *bank) {
    if (!silo_range(bank->definition, 0x30u, 3u)) return 0;
    s32 instances = *(const s32 *)(bank->definition + 0x2Cu);
    if (instances <= 0 || (u32)instances > (0x01000000u - 8u) / 8u ||
        !silo_range(bank->runtime, 8u + (u32)instances * 8u, 3u)) return 0;
    for (s32 i = 0; i < instances; ++i) {
        const u8 *entry = (const u8 *)(bank->runtime + 8u + (u32)i * 8u);
        if (entry[0] != 1u) continue;
        u32 state = *(const u32 *)(entry + 4);
        if (!silo_range(state, 0x32u, 0)) continue;
        u8 mode = *(const u8 *)(state + 0x31u);
        if (mode == 1u || mode == 2u) return 1;
    }
    return 0;
}

/* The owner that will actually fill the staged vertices asks for the cache with
 * the same three arguments the game passed to its vertex processor. */
u32 tooie_map_water_targets(void *runtime, void *definition, void *header, f32 *targets[4], u32 *count) {
    *count = 0;
    for (u32 pass = 0; pass < 2u; ++pass) {
        WaterBank *owner = water_bank_for(pass, (u32)runtime, (u32)definition, (u32)header);
        if (!owner) continue;
        u32 n = 0;
        *count = owner->count;
        for (u32 p = 0; p < 2u; ++p) for (u32 b = 0; b < 2u; ++b) {
            WaterBank *bank = &water_banks[p][b];
            if (bank->header == (u32)header && bank->count == owner->count)
                targets[n++] = bank->y;
        }
        return n;
    }
    return 0;
}

static void water_fill(const WaterBank *bank, const WaterDraw *draw) {
    f32 *position = (f32 *)&BKF.pos[BKF.frame & 1u][draw->start];
    const f32 *previous = (const f32 *)&BKF.pos[(BKF.frame & 1u) ^ 1u][draw->previous_start];
    f32 *velocity = (f32 *)&BKF.vel[draw->start];
    const u8 *v = (const u8 *)(bank->header + 24u);
    for (u32 i = 0; i < draw->count; ++i, v += 16u) {
        const s16 *xyz = (const s16 *)v;
        f32 y = bank->y[i];
        position[0] = (f32)xyz[0];
        position[1] = tooie_water_draw_y(y, xyz[1]);
        position[2] = (f32)xyz[2];
        if (draw->has_velocity) {
            for (u32 axis = 0; axis < 3u; ++axis) velocity[axis] = position[axis] - previous[axis];
            velocity += 3;
            previous += 3;
        }
        position += 3;
    }
}

/* All views already emitted for this integer stream must see its eventual
 * values. Their cuts/history and velocities stay separate. */
void tooie_map_water_updated(void *header) {
    for (u32 pass = 0; pass < 2u; ++pass) {
        for (u32 bank_index = 0; bank_index < 2u; ++bank_index) {
            WaterBank *bank = &water_banks[pass][bank_index];
            if (bank->header != (u32)header || bank->count != (*(const u16 *)((u8 *)header + 0x16u) >> 1)) continue;
            for (u32 view = 0; view < TOOIE_BK_VIEW_COUNT; ++view) {
                const WaterDraw *draw = &bank->draws[view];
                if (draw->count && draw->frame == BKF.frame) water_fill(bank, draw);
            }
        }
    }
}

static u32 bk_water_segment(u32 key, u32 model, GfxCommand *cursor,
                            volatile struct TooieBkSegment *segment) {
    u32 id = BK.cur_drawn_model_transform_id;
    u32 delta = id - TOOIE_BK_MAP_START;
    /* Only the base record (section zero), never an offset node or a section instance. */
    if (delta >= 2u * TOOIE_BK_VIEW_COUNT * 256u || (delta & 255u) ||
        BKF.capture.key != key || !silo_range(BKF.capture.command, 8u, 7u)) return 0;
    u32 sample = delta / 256u, pass = sample / TOOIE_BK_VIEW_COUNT, view = sample % TOOIE_BK_VIEW_COUNT;
    const u8 *owner = D_801285B0 + pass * 0x2Cu;
    u32 bank_index = owner[0x29];
    if (bank_index > 1u || *(const u32 *)(owner + 0x0C) != model) return 0;
    u32 header = ((const u32 *)(owner + 0x10))[bank_index];
    u32 base = *(const u32 *)(BKF.capture.command + 4u);
    if (((base ^ (header + 24u)) & 0x1FFFFFFFu) != 0u) return 0;
    WaterBank *bank = water_bank_for(pass, *(const u32 *)(owner + 0x1C), *(const u32 *)(owner + 0x18), header);
    if (!bank || !water_has_height(bank)) return 0;
    WaterDraw *draw = &bank->draws[view];
    WaterView *history = &water_views[pass][view];
    u32 fresh = draw->frame != BKF.frame || !draw->count;
    u32 words = bank->count * 3u;
    if (fresh && BKF.count + words > TOOIE_BK_FLOATS) return 0;
    if (!tooie_world_group_room(cursor, 64u)) return 0;
    if (fresh) {
        if (history->current.frame != BKF.frame) history->previous = history->current;
        draw->frame = BKF.frame;
        draw->count = bank->count;
        draw->start = BKF.count;
        BKF.count += (words + 1u) & ~1u;
        draw->has_velocity = history->previous.frame == BKF.frame - 1u &&
            history->previous.model == model && history->previous.count == bank->count &&
            !BK.skip_all_interpolation && !BK.cur_drawn_model_skip_interpolation;
        draw->previous_start = draw->has_velocity ? history->previous.start : 0u;
        water_fill(bank, draw);
    }
    history->current.frame = BKF.frame;
    history->current.model = model;
    history->current.count = bank->count;
    history->current.start = draw->start;
    segment->pos = (u32)&BKF.pos[BKF.frame & 1u][draw->start];
    segment->vel = draw->has_velocity && !BK.skip_all_interpolation && !BK.cur_drawn_model_skip_interpolation ?
        (u32)&BKF.vel[draw->start] : 0u;
    segment->base = header + 24u;
    segment->enabled = 1u;
    return 1;
}
