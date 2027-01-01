// Production sample logic, synthetic original getters. No game state edits.
#include "../include/player_details.h"
#include <cstdint>
#include <cstdio>
using u8 = std::uint8_t;
using u32 = std::uint32_t;
using s32 = std::int32_t;
struct PlayerState { u8* selection; };
static std::int16_t inventory;
static std::int16_t* D_8012B250 = &inventory;
static u32 requested;
static int selector_reads, type_reads, inventory_reads, item, selected;
static u32 tooie_details_requested() { return requested; }
static bool in_ram(const void* pointer, u32 bytes) { return pointer && bytes == 2; }
static u8* egg_selector(PlayerState* self) { ++selector_reads; return self->selection; }
static s32 func_80094510(PlayerState*) { ++type_reads; return selected; }
static s32 func_800D1A04(s32 id) { ++inventory_reads; item = id; return inventory; }
#include "../patches/egg_sample.inc"
#define CHECK(test) do { if (!(test)) { std::printf("Egg sample failed at line %d: %s\n", __LINE__, #test); return 1; } } while (0)

int main() {
    u8 row[2]{};
    PlayerState player{row};
    TooiePlayerDetails value{};
    value.egg_valid = value.egg_type = value.blue_eggs = value.blue_hud_draws = 42;
    requested = value.visible = 7; // Ordinary F3.
    tooie_details_hud_draw(0xD1);
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid && !value.egg_type && !value.blue_eggs && !value.blue_hud_draws);
    CHECK(!selector_reads && !type_reads && !inventory_reads);

    requested = value.visible = TOOIE_DETAILS_GAME_TEST | 7u;
    selected = 1;
    inventory = 19;
    tooie_details_hud_draw(0xD2);
    tooie_details_eggs(&player, &value);
    CHECK(value.egg_valid && value.egg_type == 1 && value.blue_eggs == 19 && item == 0x40);
    CHECK(!value.blue_hud_draws && inventory_reads == 1 && inventory == 19);
    inventory = 18;
    tooie_details_eggs(&player, &value);
    CHECK(value.egg_valid && value.blue_eggs == 18 && !value.blue_hud_draws);
    tooie_details_hud_draw(0xD1);
    tooie_details_hud_draw(0xD7);
    tooie_details_hud_draw(0xD1);
    selected = 2;
    row[1] = 1;
    tooie_details_eggs(&player, &value);
    CHECK(value.egg_valid && value.egg_type == 2 && value.blue_eggs == 18 && value.blue_hud_draws == 2);
    inventory = 0;
    tooie_details_eggs(&player, &value);
    CHECK(value.egg_valid && !value.blue_eggs);
    int reads = type_reads;
    row[0] = 1;
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid && !value.egg_type && value.blue_hud_draws == 2);
    row[0] = 0;
    row[1] = 5;
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid);
    row[1] = 0;
    D_8012B250 = nullptr;
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid && type_reads == reads && inventory_reads == 4);
    D_8012B250 = &inventory;
    selected = 7;
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid && inventory_reads == 4);
    selected = 1;
    inventory = -1;
    tooie_details_eggs(&player, &value);
    CHECK(!value.egg_valid && !value.blue_eggs && value.blue_hud_draws == 2);
    return 0;
}
