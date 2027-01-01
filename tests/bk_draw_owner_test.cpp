// Executes the actual guest owner-selection body with controlled lifetime/roster
// boundaries. No game data, renderer, or pixels are simulated by this test.
#include "../patches/silo/bk_pipeline.h"
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using u32 = uint32_t;
#define BK_HELPER
static TooieBkState state;
#define BK state
static u32 D_8012C948[26];
static constexpr u32 actor = 0x80200000, actor_id = 0x50015000;
static bool live;
static u32 actor_calls;
static u32 bk_scope_open(u32) { return ++BK.scope_depth; }
static u32 bk_owner_actor(u32 value, u32 pending) {
    ++actor_calls;
    if (value != actor || !live) return 0;
    const u32 token = bk_scope_open(0);
    BK.owner.kind = TOOIE_BK_OWNER_ACTOR;
    BK.owner.own_draw_pending = pending;
    BK.cur_drawn_model_transform_id = actor_id;
    return token;
}
static u32 bk_player_slot(u32) { return 0; }
static u32 bk_player_id(u32, u32, u32, u32) { return 0; }
static u32 bk_actor_id(u32, u32, u32, u32) { return 0x50015100; }
static u32 func_800A89F8() { return 0; }
static u32 func_800EB854() { return 3; }
static void bk_count(u32 *value) { ++*value; }
#include "../patches/silo/bk_draw_owner.inc"

static void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
static void reset(u32 callback, bool alive) {
    state = {};
    D_8012C948[24] = callback;
    D_8012C948[25] = actor;
    live = alive;
    actor_calls = 0;
}
int main() {
    try {
        // The same live actor has one identity whether its draw uses actor+4
        // or a temporary camera-relative position on the guest stack.
        for (u32 position : {actor + 4, 0x80045680u, 0x800456a0u}) {
            reset(0x801017D0, true);
            require(tooie_bk_de448_begin(position, 0x80300000) == 1,
                    "camera-relative actor draw did not open its owner scope");
            require(BK.cur_drawn_model_transform_id == actor_id && actor_calls == 1,
                    "position storage changed actor identity");
            require(BK.draw_depth == 1 && BK.owner.own_draw_pending == 0,
                    "direct draw incorrectly reserved another own draw");
        }
        reset(0x801017D0, false);
        require(!tooie_bk_de448_begin(0x80045680, 0x80300000) &&
                    !BK.cur_drawn_model_transform_id && actor_calls == 1,
                "expired actor bypassed lifetime validation");
        for (u32 callback : {0u, 0x801017D4u}) {
            reset(callback, true);
            require(!tooie_bk_de448_begin(actor + 4, 0x80300000) && !actor_calls,
                    "stale actor pointer was accepted without its callback");
        }
        reset(0x801017D0, true);
        BK.owner.kind = TOOIE_BK_OWNER_ACTOR;
        BK.owner.own_draw_pending = 1;
        BK.cur_drawn_model_transform_id = actor_id;
        require(!tooie_bk_de448_begin(actor + 4, 0x80300000) && !actor_calls &&
                    !BK.owner.own_draw_pending && BK.cur_drawn_model_transform_id == actor_id,
                "existing actor scope was replaced");
        reset(0x801017D0, true);
        BK.draw_depth = 1;
        require(!tooie_bk_de448_begin(0x80045680, 0x80300000) && !actor_calls,
                "unowned nested draw borrowed the top-level actor");
        std::puts("PASS: 8 draw-owner boundary cases");
        return 0;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
