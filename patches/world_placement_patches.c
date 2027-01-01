/* Placed props and map sections. Ownership follows the placement bank and the two actual
 * map passes. Based on BanjoRecomp ec859632, prop_transform_tagging.c and map_transform_tagging.c.
 * Keep the upstream attribution and licence with the source. */
#define TOOIE_BRIDGE_GUEST 1
#include "bk_pipeline.h"
#include "details_hooks.h"
#include "vector.h"
#define TOOIE_CAMERA_GUEST 1
#include "camera_identity.h"

#define PATCH __attribute__((section(".recomp_force_patch"), noinline))
#define PLACEMENT_SLOTS 32768u

typedef struct { u32 first_word, middle_word, flags; } Placement;
typedef struct { s16 first, count; } BankRange;
typedef struct { BankRange objects, placements; } Cell;
typedef struct { Placement *placement; u32 sort_key; } DrawRow;
typedef struct { Gfx *gfx; } WorldBuffers;
_Static_assert(sizeof(Placement) == 12 && sizeof(DrawRow) == 8 && sizeof(Cell) == 8, "world record layout");

extern void *D_80132DB0, *D_80132DB4;
extern Vector *D_80132E80[];
extern u16 D_80132E9C;
extern u8 D_801285B0[];
void func_800EA390(void);
void func_800EB70C(void);
void *func_800B42FC(s32 stride, s32 capacity);
Placement *func_800B3CDC(void **bank, BankRange *range);
void func_800B3FD0(void **bank, BankRange *range, s32 index);
Placement *func_800E9E88(Cell *cell);
void func_800BE4C4(void);
void func_800E9CF4(Cell *cell);
void func_800EC7D4(void *marker, void *buffers, Placement *placement);
void _gspropprop_entrypoint_3(Placement *placement, void *buffers);
void func_800BE7F8(void *buffers, s32 translucent);
void _gcmapsects_entrypoint_18(void *map, void *buffers);
void _gcmapsects_entrypoint_19(void *map, void *buffers);
s32 func_800A89F8(void);
u32 tooie_bk_menu_model_begin(u32 id, u32 flags);
void tooie_bk_menu_model_end(u32 token);
u32 tooie_bk_placement_sprite_begin(Gfx **gfx, u32 id, u32 cut);

/* The bank uses signed halfword slot indices. A bit marks a changed slot until the next
 * submitted construction. Several views and discarded constructions see the same cut. */
typedef struct {
    u32 bits[PLACEMENT_SLOTS / 32u];
    u32 first_word, end_word;
} DirtySlots;
static DirtySlots changes[2];
static u32 writing;

static u32 new_map;
u32 tooie_world_group_room(const void *cursor, u32 bytes);
static void reset_map_pages(void);

static void mark_slots(s32 first, s32 count) {
    if (first < 0 || count <= 0 || (u32)first >= PLACEMENT_SLOTS ||
        (u32)count > PLACEMENT_SLOTS - (u32)first) return;
    u32 end = (u32)first + (u32)count;
    u32 lo = (u32)first >> 5, hi = (end - 1u) >> 5;
    DirtySlots *d = &changes[writing];
    if (!d->end_word || lo < d->first_word) d->first_word = lo;
    if (hi + 1u > d->end_word) d->end_word = hi + 1u;
    for (u32 i = lo; i <= hi; ++i) {
        u32 mask = ~0u;
        if (i == lo) mask <<= ((u32)first & 31u);
        if (i == hi) mask &= ~0u >> (31u - ((end - 1u) & 31u));
        d->bits[i] |= mask;
    }
}

PATCH void *func_800E9728(void) {
    tooie_details_world_changed();
    tooie_orbit_reset();
    new_map = 2u;
    reset_map_pages();
    func_800EA390();
    func_800EB70C();
    D_80132DB0 = func_800B42FC(20, 10);
    D_80132DB4 = func_800B42FC(sizeof(Placement), 10);
    return D_80132DB4;
}

/* The game's insertion owner appends to the cell range, clears the actor bit, and
 * refreshes marker back-pointers if the bank or cell moved. A physical defrag without
 * a change of slots preserves the IDs. */
PATCH Placement *func_800E9804(Cell *cell) {
    void *old_bank = D_80132DB4;
    s32 old_first = cell->placements.first;
    Placement *placement = func_800B3CDC(&D_80132DB4, &cell->placements);
    ((u8 *)placement)[11] &= 0xFEu;
    if (old_first == cell->placements.first) {
        mark_slots(cell->placements.first + cell->placements.count - 1, 1);
    } else {
        mark_slots(cell->placements.first, cell->placements.count);
    }
    if (old_bank != D_80132DB4) func_800BE4C4();
    else if (old_first != cell->placements.first) func_800E9CF4(cell);
    return placement;
}

PATCH s32 func_800E9AC0(Cell *cell, Placement *placement) {
    void *old_bank = D_80132DB4;
    s32 old_first = cell->placements.first;
    s32 is_model = (placement->flags >> 1) & 1u;
    Placement *begin = func_800E9E88(cell);
    s32 index = placement - begin;
    func_800B3FD0(&D_80132DB4, &cell->placements, index);
    if (cell->placements.first == old_first) {
        /* In-place erase shifts the suffix down one slot. */
        mark_slots(old_first + index, cell->placements.count - index + 1);
    } else if (index == 0 && cell->placements.first == old_first + 1) {
        mark_slots(old_first, 1);
    } else {
        mark_slots(cell->placements.first, cell->placements.count);
    }
    if (old_bank != D_80132DB4) func_800BE4C4();
    else if (old_first + 1 != cell->placements.first) func_800E9CF4(cell);
    return is_model;
}

static void draw_placement(Placement *placement, WorldBuffers *buffers, u32 phase) {
    u32 view = (u32)func_800A89F8();
    u32 base = (u32)D_80132DB4 + 4u;
    u32 offset = (u32)placement - base;
    if (!buffers || !tooie_world_group_room(buffers->gfx, 0) ||
        view >= TOOIE_BK_VIEW_COUNT || phase >= TOOIE_BK_PHASE_COUNT ||
        !D_80132DB4 || (u32)placement < base || offset >= PLACEMENT_SLOTS * sizeof(Placement) ||
        offset % sizeof(Placement) != 0u) {
        _gspropprop_entrypoint_3(placement, buffers);
        return;
    }
    u32 slot = offset / sizeof(Placement);
    u32 sample = slot * TOOIE_BK_SAMPLE_COUNT + view * TOOIE_BK_PHASE_COUNT + phase;
    u32 cut = new_map || ((changes[0].bits[slot >> 5] | changes[1].bits[slot >> 5]) & (1u << (slot & 31u)));
    if (placement->flags & 2u) {
        u32 token = tooie_bk_menu_model_begin(TOOIE_BK_PROP_MODEL_START + sample * 256u, 2u | cut);
        _gspropprop_entrypoint_3(placement, buffers);
        if (token) tooie_bk_menu_model_end(token);
    } else {
        Gfx *before = buffers->gfx;
        u32 pushed = tooie_bk_placement_sprite_begin(&buffers->gfx, TOOIE_BK_PROP_SPRITE_START + sample, cut);
        _gspropprop_entrypoint_3(placement, buffers);
        if (pushed) {
            if (buffers->gfx == before + 2) buffers->gfx = before;
            else tooie_bk_pop_model_matrix_group(&buffers->gfx);
        }
    }
}

PATCH void func_800EB51C(s32 phase, WorldBuffers *buffers) {
    Vector *list = D_80132E80[phase];
    if (!list) return;
    DrawRow *row = vector_begin(list);
    DrawRow *end = vector_end(list);
    if (row == end) return;
    D_80132E9C = (u16)phase;
    for (; row < end; ++row) {
        Placement *p = row->placement;
        if (p->flags & 1u) func_800EC7D4((void *)p->first_word, buffers, p);
        else draw_placement(p, buffers, (u32)phase);
    }
}

/* Section zero is the base map model. The other ordinals belong to the 0x58-byte
 * section records. Their positions can move without changing their identities. */
typedef struct {
    u32 model, storage;
    u16 asset;
    u8 dirty;
} MapHistory;
static MapHistory section_history[2][256];
static u32 section_changed;
static struct MapScope {
    u32 active, pass, depth, sections, base_claimed;
} map_scope;

void tooie_map_water_reset(void);
void func_80800C54_gcmapsects(u8 *map);
void heap_free(void *allocation);

PATCH void gcmapsects_entrypoint_16(u8 *map) {
    tooie_details_world_changed();
    tooie_orbit_reset();
    new_map = 2u;
    reset_map_pages();
    if (!map[0x77] && !map[0x76]) return;
    func_80800C54_gcmapsects(map);
    heap_free(*(void **)(map + 0x68));
    *(void **)(map + 0x68) = 0;
    map[0x77] = 0;
    map[0x76] = 0;
    map[0x78] = 0;
    map[0x7B] = 1;
    map[0x7E] = 1;
    map[0x7C] = 0;
    map[0x7F] = 3;
    *(f32 *)(map + 0x70) = 0.0f;
}

static void draw_map_pass(void *buffers, u32 pass) {
    struct MapScope saved = map_scope;
    WorldBuffers *out = buffers;
    map_scope.active = out && tooie_world_group_room(out->gfx, 0);
    map_scope.sections = 0;
    map_scope.base_claimed = 0;
    map_scope.pass = pass;
    map_scope.depth = tooie_bk_state.draw_depth;
    func_800BE7F8(buffers, pass);
    if (D_801285B0[0x77]) {
        map_scope.sections = 1;
        if (pass == 0) _gcmapsects_entrypoint_18(D_801285B0, buffers);
        else _gcmapsects_entrypoint_19(D_801285B0, buffers);
    }
    map_scope = saved;
}

PATCH void func_800BE9E4(void *buffers) { draw_map_pass(buffers, 0); }
PATCH void func_800BEA24(void *buffers) { draw_map_pass(buffers, 1); }

/* BK keys map groups by graph-command offsets. Tooie can instance one asset in several
 * moving sections and views. Give each encountered 1 KiB page of a section's graph its
 * own 256 aligned command offsets for each view. Root IDs are in a separate range.
 * Each page consumes exactly one block in the assigned ID domain. Exhaustion leaves
 * the section root active without assigning a duplicate group ID. */
#define MAP_PAGES ((TOOIE_BK_MAP_NODE_END - TOOIE_BK_MAP_NODE_START) / 1024u)
typedef struct { u16 graph_page, next; } MapPage;
static MapPage pages[MAP_PAGES];
static u16 first_page[512];
static u32 page_count;
_Static_assert(MAP_PAGES <= 65535u, "map page link width");

static void reset_map_pages(void) {
    tooie_map_water_reset();
    for (u32 i = 0; i < 512u; ++i) first_page[i] = 0;
    page_count = 0;
}

u32 tooie_map_node_id(u32 root_id, u32 node) {
    u32 sample = (root_id - TOOIE_BK_MAP_START) / 256u;
    u32 section_pass = sample / TOOIE_BK_VIEW_COUNT;
    u32 view = sample % TOOIE_BK_VIEW_COUNT;
    u32 model = section_history[section_pass & 1u][section_pass >> 1].model;
    if (!model || !node) return 0;
    u32 graph = model + *(u32 *)(model + 4u);
    u32 delta = node - graph;
    if (node < graph || delta >= 0x01000000u || (delta & 3u)) return 0;
    u32 key = delta >> 10;
    u32 link = first_page[section_pass];
    while (link && pages[link-1u].graph_page != key) link = pages[link-1u].next;
    if (!link) {
        if (page_count == MAP_PAGES) return 0;
        link = ++page_count;
        pages[link-1u].graph_page = key;
        pages[link-1u].next = first_page[section_pass];
        first_page[section_pass] = link;
    }
    return TOOIE_BK_MAP_NODE_START + (link - 1u) * 1024u + view * 256u + ((delta >> 2) & 255u);
}

u32 tooie_map_model_begin(f32 *position, f32 *rotation, f32 scale, f32 *extra, u32 model) {
    if (!map_scope.active || map_scope.depth != tooie_bk_state.draw_depth ||
        !model || rotation || extra || scale != 1.0f) return 0;
    u32 pass = map_scope.pass, slot = 0, storage = 0;
    u16 asset = 0;
    if (!position) {
        if (map_scope.sections || map_scope.base_claimed ||
            *(u32 *)(D_801285B0 + pass * 0x2Cu + 0x0Cu) != model) return 0;
        map_scope.base_claimed = 1;
    } else {
        if (!map_scope.sections) return 0;
        storage = *(u32 *)(D_801285B0 + 0x68);
        u32 offset = (u32)position - storage;
        u32 count = D_801285B0[0x77];
        if (!storage || (u32)position < storage || offset >= count * 0x58u || offset % 0x58u) return 0;
        asset = *(u16 *)((u8 *)position + 0x40u + pass * 2u);
        if (!asset) return 0;
        slot = offset / 0x58u + 1u;
    }
    u32 view = (u32)func_800A89F8();
    if (view >= TOOIE_BK_VIEW_COUNT) return 0;
    MapHistory *h = &section_history[pass][slot];
    if (h->model != model || h->storage != storage || h->asset != asset) {
        h->model = model;
        h->storage = storage;
        h->asset = asset;
        h->dirty = 2;
        section_changed = 2;
    }
    u32 sample = (slot * 2u + pass) * TOOIE_BK_VIEW_COUNT + view;
    return tooie_bk_menu_model_begin(TOOIE_BK_MAP_START + sample * 256u, 2u | (new_map || h->dirty));
}

/* The normal egg's actual descriptor selects the second of these two original 2.5D sprite
 * renderers. Both use the actor's own position and graphics buffer. Other callbacks,
 * including actor models and core emitters, take their original path without a group. */
typedef void (*ActorDraw)(Actor *, WorldBuffers *);
void _subaddiedraw25d_entrypoint_1(Actor *, WorldBuffers *);
void _subaddiedraw25d_entrypoint_2(Actor *, WorldBuffers *);
void *func_80100368(Actor *);
u32 tooie_bk_actor_sprite_begin(Gfx **gfx, Actor *actor, u32 variant, u32 *positioned);
void tooie_bk_actor_sprite_drawn(u32 token, u32 positioned);
void tooie_bk_actor_sprites_submitted(void);

PATCH void func_8010A79C(Actor *actor, WorldBuffers *buffers) {
    u8 *bytes = (u8 *)actor;
    if (*(s16 *)(bytes + 0x7E) >= 0 || (*(u32 *)(bytes + 0x64) & 0x20000u) ||
        !(*(u16 *)(bytes + 0x64) & 1u)) return;
    u8 *definition = func_80100368(actor);
    ActorDraw draw = *(ActorDraw *)(definition + 0x14);
    if (buffers && (draw == _subaddiedraw25d_entrypoint_1 || draw == _subaddiedraw25d_entrypoint_2)) {
        Gfx *before = buffers->gfx;
        u32 positioned = 0;
        u32 pushed = tooie_bk_actor_sprite_begin(&buffers->gfx, actor, draw == _subaddiedraw25d_entrypoint_2, &positioned);
        draw(actor, buffers);
        if (pushed) {
            if (buffers->gfx == before + 2) buffers->gfx = before;
            else {
                tooie_bk_pop_model_matrix_group(&buffers->gfx);
                tooie_bk_actor_sprite_drawn(pushed, positioned);
            }
        }
    } else {
        draw(actor, buffers);
    }
}

void tooie_world_placements_submitted(void) {
    tooie_bk_actor_sprites_submitted();
    /* A mutation can follow a draw but precede submission. Keep the cut in the
     * following construction as well, so an earlier view cannot lend its old occupant. */
    writing ^= 1u;
    DirtySlots *old = &changes[writing];
    for (u32 i = old->first_word; i < old->end_word; ++i) old->bits[i] = 0;
    old->first_word = old->end_word = 0;
    if (section_changed) {
        for (u32 pass = 0; pass < 2; ++pass)
            for (u32 slot = 0; slot < 256; ++slot)
                if (section_history[pass][slot].dirty) --section_history[pass][slot].dirty;
        --section_changed;
    }
    if (new_map) --new_map;
}

/* Reserve the added commands on the renderer's real four resident command buffers.
 * Every successful group is charged for its full push, optional identity matrix and
 * eventual pops before it is opened. Original commands and foreign buffers stay usable. */
static u32 group_bytes[4];
_Static_assert(TOOIE_BK_PROP_MODEL_END - TOOIE_BK_PROP_MODEL_START ==
    PLACEMENT_SLOTS * TOOIE_BK_SAMPLE_COUNT * 256u, "prop model ID window");
_Static_assert(TOOIE_BK_PROP_SPRITE_END - TOOIE_BK_PROP_SPRITE_START ==
    PLACEMENT_SLOTS * TOOIE_BK_SAMPLE_COUNT, "prop sprite ID window");
_Static_assert(TOOIE_BK_MAP_END - TOOIE_BK_MAP_START == 512u * TOOIE_BK_VIEW_COUNT * 256u &&
    TOOIE_BK_MAP_END <= TOOIE_BK_ACTOR_SPRITE_START &&
    TOOIE_BK_ACTOR_SPRITE_START + 200u * 2u * TOOIE_BK_SAMPLE_COUNT <= TOOIE_BK_MAP_NODE_START,
    "distinct section, actor-sprite and map-graph IDs");
void tooie_world_draw_frame_begin(void) {
    for (u32 i = 0; i < 4; ++i) group_bytes[i] = 0;
}
u32 tooie_world_group_room(const void *cursor, u32 bytes) {
    if (bytes > TOOIE_BRIDGE_WORLD_GROUP_BYTES) return 0;
    u32 address = (u32)cursor;
    for (u32 i = 0; i < 4; ++i) {
        u32 start = i < 2 ? (u32)tooie_camera_main[i] : (u32)tooie_camera_redirected[i - 2];
        u32 size = i < 2 ? TOOIE_BRIDGE_LOWER_BYTES : TOOIE_CAMERA_R_BYTES;
        if (address - start < size && bytes <= size - (address - start)) {
            if (group_bytes[i] > TOOIE_BRIDGE_WORLD_GROUP_BYTES - bytes) return 0;
            group_bytes[i] += bytes;
            return 1;
        }
    }
    return 0;
}
