/* Like BK's marker/prop and load owners, a player address can be reused
 * after retirement. As with BK's synchronous print import, only the
 * supplied value is copied. Tracking player updates is specific to Tooie. */
#include "common.h"
#include "overlays/ba/key.h"
#include "overlays/ba/physics.h"
#include "core2/1E6B900.h"
#include "core2/1EAAD80.h"
#include "core2/1E75920.h"
#include "core2/1E76360.h"
#include "core2/1E77A20.h"
#include "core2/1E7BFA0.h"
#include "core2/1ECE0B0.h"
#include "details_hooks.h"
#include "player_details.h"

extern PlayerState* D_80135490[8];
extern u8 D_801354B0[8];
extern s32 func_800A0FCC(PlayerState*);
extern s32 func_800A9CAC(void);
extern s32 func_800EA05C(void);
extern u32 tooie_details_requested(void);
extern void tooie_details_publish(u32 visible, const TooiePlayerDetails* sample);
extern void tooie_details_pad(TooiePlayerDetails* sample);
extern s16* D_8012B250;

/* A7 PlayerState leaves these pointers in padding. Component spans follow
 * the US position/velocity owners and ScriptHawk games/bt.lua 599-645.
 * Check the actual pointers before calling any extra getter. The contact
 * row is the game's contact getter, not player_isStable. */
_Static_assert(sizeof(void*) == 4 && __builtin_offsetof(PlayerState, padA0) == 0xA0 &&
    __builtin_offsetof(PlayerState, padC4) == 0xC4 && __builtin_offsetof(PlayerState, yaw) == 0xF8 &&
    __builtin_offsetof(PlayerState, state) == 0x120 && __builtin_offsetof(PlayerState, pad150) == 0x150 &&
    __builtin_offsetof(PlayerState, unk184) == 0x184, "player component layout");

static int in_ram(const void* address, u32 bytes) {
    u32 p = (u32)address;
    return p >= 0x80000000u && p <= 0x81000000u - bytes && !(p & 3u);
}

static int components_ready(PlayerState* self) {
    if (!in_ram(self, 0x188u)) return 0;
    return in_ram(*(void**)self->padA0, 0x3Cu) &&      /* form, slope */
           in_ram(*(void**)(self->padC4 + 4), 0x1Cu) &&  /* velocity */
           in_ram(*(void**)(self->padC4 + 0x20), 12u) && /* position */
           in_ram(self->yaw, 8u) && in_ram(self->state, 8u) &&
           in_ram(*(void**)self->pad150, 3u);         /* contact */
}

static float slope_progress(PlayerState* self) {
    /* func_800A3644 writes this weighted progress, not a time in seconds. */
    return *(f32*)(*(u8**)self->padA0 + 0x38);
}

static u8* egg_selector(PlayerState* self) {
    /* 80094510 reads this component's two selector bytes. */
    return *(u8**)((u8*)self + 0x64);
}

#include "egg_sample.inc"
#include "player_details_update.inc"
