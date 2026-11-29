// HUD and print-letter identity rules (patches/hud_identity.h, used by patches/hud_patches.c and
// patches/menu_patches.c): side choice, ID layout inside the pipeline's dialog/HUD-letter/HUD-item domains
// (patches/silo/bk_pipeline.h), the letter cut rule and the dialog box block lifetime (bind at the first text draw,
// release at gczoombox_entrypoint_0). Rules only; the translated HUD pass, glyph wrapper and zoombox free and the
// RT64 alignment commands they emit do not run here, and no pixels are produced.
#include "../patches/map_water_values.h"
#include <cstdio>
#include <set>
#include "bk_pipeline.h"
#include "hud_identity.h"
#include "camera_identity.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}
}  // namespace

int main() {
    // Sides: thirds of the 304-wide HUD frame.
    check(tooie_hud_side(0) == -1 && tooie_hud_side(100) == -1 && tooie_hud_side(101) == 0 &&
              tooie_hud_side(152) == 0 && tooie_hud_side(202) == 0 && tooie_hud_side(203) == 1 &&
              tooie_hud_side(303) == 1,
          "slot side: left third left, right third right, centre none");

    // IDs: every slot's item group and every letter inside its own domain, all distinct.
    std::set<unsigned> ids;
    bool inside = true, distinct = true;
    for (unsigned slot = 0; slot < TOOIE_HUD_SLOTS; ++slot) {
        unsigned item = tooie_hud_item_id(TOOIE_BK_HUD_ID_START, slot);
        inside = inside && item >= TOOIE_BK_HUD_ID_START && item + TOOIE_HUD_ID_WINDOW <= TOOIE_BK_HUD_ID_END;
        distinct = distinct && ids.insert(item).second;
        for (unsigned k = 0; k < TOOIE_HUD_TEXT_GLYPHS; ++k) {
            unsigned letter = tooie_hud_letter_id(TOOIE_BK_HUD_TEXT_ID_START, slot, k);
            inside = inside && letter >= TOOIE_BK_HUD_TEXT_ID_START && letter < TOOIE_BK_HUD_TEXT_ID_END;
            distinct = distinct && ids.insert(letter).second;
        }
    }
    for (unsigned box = 0; box < TOOIE_DIALOG_BOXES; ++box) {
        for (unsigned g = 0; g < TOOIE_DIALOG_BLOCK; ++g) {
            unsigned glyph = TOOIE_BK_DIALOG_TEXT_ID_START + box * TOOIE_DIALOG_BLOCK + g;
            inside = inside && glyph < TOOIE_BK_DIALOG_TEXT_ID_END;
            distinct = distinct && ids.insert(glyph).second;
        }
    }
    for (unsigned box = 0; box < TOOIE_DIALOG_BOXES; ++box) {
        for (unsigned part = 0; part < TOOIE_DIALOG_PARTS; ++part) {
            unsigned window = tooie_dialog_part_id(TOOIE_BK_DIALOG_PART_ID_START, box, part);
            inside = inside && window >= TOOIE_BK_DIALOG_PART_ID_START && window + 256u <= TOOIE_BK_DIALOG_PART_ID_END &&
                     !(window % 256u);
            distinct = distinct && ids.insert(window).second;
        }
    }
    inside = inside && tooie_dialog_part_id(TOOIE_BK_DIALOG_PART_ID_START, 0, TOOIE_DIALOG_PARTS) == 0u &&
             tooie_dialog_part_id(TOOIE_BK_DIALOG_PART_ID_START, TOOIE_DIALOG_BOXES, 0) == 0u;
    inside = inside && tooie_hud_letter_id(TOOIE_BK_HUD_TEXT_ID_START, 0, TOOIE_HUD_TEXT_GLYPHS) == 0u &&
             TOOIE_BK_DIALOG_TEXT_ID_START + TOOIE_DIALOG_BOXES * TOOIE_DIALOG_BLOCK == TOOIE_BK_DIALOG_TEXT_ID_END &&
             TOOIE_BK_HUD_TEXT_ID_START + TOOIE_HUD_SLOTS * TOOIE_HUD_TEXT_GLYPHS == TOOIE_BK_HUD_TEXT_ID_END &&
             TOOIE_BK_HUD_ID_START + TOOIE_HUD_SLOTS * TOOIE_HUD_ID_WINDOW == TOOIE_BK_HUD_ID_END;
    check(inside && distinct, "HUD items, HUD letters, dialog letters and dialog frame/portrait windows fill their domains, all distinct");

    // Letter cuts: a fresh item cuts every letter; a changed letter cuts; a kept letter interpolates.
    unsigned char last[TOOIE_HUD_TEXT_REMEMBERED] = {};
    bool cuts = tooie_hud_letter_cut(last, 0, '1', 1u) == 1u && tooie_hud_letter_cut(last, 1, '9', 1u) == 1u;
    cuts = cuts && tooie_hud_letter_cut(last, 0, '1', 0u) == 0u && tooie_hud_letter_cut(last, 1, '9', 0u) == 0u;
    cuts = cuts && tooie_hud_letter_cut(last, 0, '2', 0u) == 1u && tooie_hud_letter_cut(last, 1, '0', 0u) == 1u;
    cuts = cuts && tooie_hud_letter_cut(last, 0, '2', 0u) == 0u;
    cuts = cuts && tooie_hud_letter_cut(last, TOOIE_HUD_TEXT_REMEMBERED, 'x', 0u) == 0u;  // past memory: item freshness
    check(cuts, "letters cut when fresh or changed, interpolate when kept");

    // Dialog blocks: one per live box, stable for its lifetime, first draw cut, released by its free, reused fresh.
    unsigned boxes[TOOIE_DIALOG_BOXES] = {}, bound[TOOIE_DIALOG_BOXES] = {}, cut = 0;
    const unsigned start = TOOIE_BK_DIALOG_TEXT_ID_START;
    unsigned a = tooie_dialog_text_base(boxes, bound, 0x80400000u, start, &cut);
    bool life = a == start && cut == 1u;
    life = life && tooie_dialog_text_base(boxes, bound, 0x80400000u, start, &cut) == a && cut == 0u;
    unsigned b = tooie_dialog_text_base(boxes, bound, 0x80400200u, start, &cut);
    life = life && b == start + TOOIE_DIALOG_BLOCK && cut == 1u;
    tooie_dialog_text_release(boxes, bound, 0x80400000u);
    unsigned c = tooie_dialog_text_base(boxes, bound, 0x80400000u, start, &cut);  // a new box at the same address
    life = life && c == a && cut == 1u && tooie_dialog_text_base(boxes, bound, 0x80400200u, start, &cut) == b && cut == 0u;
    for (unsigned i = 2; i < TOOIE_DIALOG_BOXES; ++i) tooie_dialog_text_base(boxes, bound, 0x80500000u + i * 0x200u, start, &cut);
    life = life && tooie_dialog_text_base(boxes, bound, 0x80600000u, start, &cut) == 0u;  // full: the text stays unowned
    check(life, "dialog blocks: one per live box, first draw cut, released by the free, full table unowned");

    // Every guest transform-ID domain of the pipeline is pairwise disjoint, including the world package's prop, map,
    // actor 2.5D sprite (200 descriptor slots x 2 variants x 28 samples) and map-node pages.
    struct Range { unsigned long long begin, end; const char* name; };
    const Range domains[] = {
        {TOOIE_BK_PARTICLE_ID_START, TOOIE_BK_PARTICLE_ID_END, "particle models"},
        {TOOIE_BK_PARTICLE_SPRITE_ID_START, TOOIE_BK_PARTICLE_SPRITE_ID_END, "particle sprites"},
        {0x10000000u, 0x20000000u, "product family"},
        {TOOIE_BK_PLAYER_ID_START, TOOIE_BK_PLAYER_SLOT_ID_END, "players and shadows"},
        {TOOIE_BK_MENU_ID_START, TOOIE_BK_MENU_ID_END + 5u * TOOIE_BK_TRANSFORM_ID_COUNT, "menu and transitions"},
        {TOOIE_BK_MENU_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET, TOOIE_BK_MENU_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET,
         "menu projections"},
        {TOOIE_BK_UI_ID_START, TOOIE_BK_UI_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET, "UI and its projections"},
        {0x30200000u, 0x30230001u, "option text and its projection"},
        {TOOIE_BK_DIALOG_TEXT_ID_START, TOOIE_BK_DIALOG_TEXT_ID_END, "dialog text"},
        {TOOIE_BK_HUD_TEXT_ID_START, TOOIE_BK_HUD_TEXT_ID_END, "HUD letters"},
        {TOOIE_BK_KERN_TEXT_ID_START, TOOIE_BK_KERN_TEXT_ID_END, "pause header and intro name pages"},
        {TOOIE_BK_DIALOG_PART_ID_START, TOOIE_BK_DIALOG_PART_ID_END, "dialog frames and portraits"},
        {TOOIE_BK_WEATHER_ID_START, TOOIE_BK_WEATHER_ID_END, "weather"},
        {TOOIE_BK_HUD_ID_START, TOOIE_BK_HUD_ID_END, "HUD items"},
        {0x40000000u, 0x40800000u, "product labels"},
        {TOOIE_BK_ACTOR_ID_START, TOOIE_BK_ACTOR_ID_END, "actors"},
        {0x90000000u, 0xD0000000u, "bridge, camera, CPU625, backpack621"},
        {TOOIE_BK_PROP_MODEL_START, TOOIE_BK_PROP_MODEL_END, "prop models"},
        {TOOIE_BK_PROP_SPRITE_START, TOOIE_BK_PROP_SPRITE_END, "prop sprites"},
        {TOOIE_BK_MAP_START, TOOIE_BK_MAP_END, "map roots"},
        {TOOIE_BK_ACTOR_SPRITE_START, TOOIE_BK_ACTOR_SPRITE_START + 200u * 2u * 28u, "actor 2.5D sprites"},
        {TOOIE_BK_MAP_NODE_START, TOOIE_BK_MAP_NODE_END, "map node pages"},
    };
    bool apart = true;
    const size_t count = sizeof domains / sizeof domains[0];
    for (size_t i = 0; i < count; ++i) {
        apart = apart && domains[i].begin < domains[i].end && domains[i].begin != 0u;
        for (size_t j = i + 1; j < count; ++j) {
            const bool overlap = domains[i].begin < domains[j].end && domains[j].begin < domains[i].end;
            if (overlap) std::printf("     overlap: %s / %s\n", domains[i].name, domains[j].name);
            apart = apart && !overlap;
        }
    }
    check(apart, "every pipeline ID domain is disjoint from every other (incl. props, map, 2.5D sprites, nodes)");

    // Map water leaves the original signed vertex and packed texture coordinates intact.
    const float fixed_y = tooie_water_wave_y(1, 70, -20, 0.75f);
    const float relative_y = tooie_water_wave_y(2, 70, -20, 0.75f);
    check(fixed_y == 70.75f && relative_y == -19.25f &&
              tooie_water_draw_y(fixed_y, 70) == fixed_y && tooie_water_draw_y(relative_y, -19) == relative_y &&
              tooie_water_draw_y(relative_y, -18) == -18.0f && tooie_water_draw_y(0.0f, 3) == 3.0f &&
              tooie_water_draw_y(-32768.75f, -32768) == -32768.75f &&
              tooie_water_draw_y(32768.0f, -32768) == -32768.0f,
          "both wave bases retain fractional Y; changed or unrepresentable packed heights use integer Y");
    check(TOOIE_MAP_FLOAT_SWITCH_BYTES == 8u * TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES &&
              TOOIE_BRIDGE_WORLD_DRAW_BYTES == TOOIE_BRIDGE_WORLD_GROUP_BYTES + TOOIE_MAP_FLOAT_SWITCH_BYTES,
          "nested and CPU-written map lists have a separate segment-switch allowance");

    // Kern letters: the open page's IDs while they last; none without a page or past it (the letter still converts).
    check(tooie_kern_letter_id(0x30500000u, 0u) == 0x30500000u && tooie_kern_letter_id(0x30500000u, 127u) == 0x3050007Fu &&
              tooie_kern_letter_id(0x30500000u, 128u) == 0u && tooie_kern_letter_id(0u, 0u) == 0u &&
              tooie_kern_letter_id(0u, 5u) == 0u,
          "kern letter IDs come only from an owner page; no ID is invented");
    // Buffers: both resident command pools carry the world-draw allowance; MAIN also carries the text allowance.
    check(TOOIE_CAMERA_R_BYTES == TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES + TOOIE_BRIDGE_WORLD_DRAW_BYTES &&
              TOOIE_BRIDGE_LOWER_BYTES >= TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES + TOOIE_BRIDGE_WORLD_DRAW_BYTES +
                                              TOOIE_BRIDGE_TEXT_BYTES + TOOIE_BRIDGE_EFFECT_BYTES &&
              TOOIE_CAMERA_M_BYTES == TOOIE_BRIDGE_LOWER_BYTES + TOOIE_CAMERA_EXTRA_BYTES &&
              TOOIE_CAMERA_M_BYTES % 16u == 0u && TOOIE_CAMERA_R_BYTES % 16u == 0u,
          "MAIN and redirected pools carry the world, text and effect allowances");
    std::printf("%s\n", failures ? "hud_identity: FAILED" : "hud_identity: ok");
    return failures ? 1 : 0;
}
