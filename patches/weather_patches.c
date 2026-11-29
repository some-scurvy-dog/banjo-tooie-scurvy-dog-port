/* Weather particles with BK-style per-particle identity: the fxrain and fxleaves spawns (func_80800000 of each, the
 * effect's only vector_push_back) and draws (entry 1 of each, one DE448 per particle). Tooie's weather is the same
 * vector-of-particles design as BK's (fxrain = BK's rain, fxleaves = BK's weather particle); the update entries
 * (erase, clear, motion), effect factories and instance ownership stay with the game.
 * Ownership expression adapted from BanjoRecomp ec859632cfa584e2272d32e46051543429a2baf4 patches/weather_patches.c
 * (func_802F7EB0/func_802F8110 rain, func_802F87B0/func_802F8A90 weather particle); keep this attribution and the
 * upstream licence notice with this file. Ordinary play adds BK's extra full-turn rotation, an occasional second
 * particle and larger effect vectors. Demo playback keeps Tooie's creation counts and original random-call order.
 * Each particle keeps Tooie's spawn origin, distance, height, plane lift, assets and motion.
 *
 * Identity (weather_identity.h): each spawn stamps the effect's next serial into the particle's tail padding; each
 * draw opens the guest model scope (bk_pipeline.c tooie_bk_menu_model_begin) with that particle's ID for the current
 * view and phase, so the DE448 is the scope's own draw and never takes an enclosing actor's ownership or attachment
 * ordinal. The root group follows the view's camera cut as every root does (bk_pipeline.c tooie_bk_root_begin). A
 * zero token (refused scope or no sample ID) gives no weather identity: the ordinary DE448 ownership applies. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "vector.h"
#include "core2/1EAF950.h"
#include "core2/1EB5980.h"
#include "core2/1EB5E70.h"
#include "core2/1EBCFC0.h"
#include "core2/1EC8070.h"
#include "core2/1EC4CC0.h"
#include "weather_identity.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

#define WEATHER_OWN_DRAW 2u    /* guest scope cut bit 1: the next DE448 is the scope's own draw; bit 0 clear */
#define WEATHER_RAIN_MODEL 0x9EC

extern s32 func_800A9CAC(void); /* Tooie demo playback */
extern void func_800E3958(f32 *out);
extern void func_800E3A58(f32 *out);
extern s32 func_800E3F8C(f32 x, f32 y, f32 z);
extern void func_8008FE68(f32 *out);
extern void func_800DF830(s32 mode);
extern s32 func_800DF350(void);
s32 func_800A89F8(void);    /* the current view (D_80127674) */
u32 tooie_bk_menu_model_begin(u32 id, u32 cut);
void tooie_bk_menu_model_end(u32 token);

/* fxrain instance prefix (vector at 0x20, cap at 0x24) and its 0x1C-byte drop. */
typedef struct {
    u8 unk0[0x10];
    f32 drift[3];           /* 0x10: below 5 units (squared 25) the spawn ring is a full turn */
    u8 unk1C[4];
    Vector *drops;          /* 0x20 */
    s32 capacity;           /* 0x24 */
} TooieRain;
typedef struct {
    f32 position[3];        /* 0x00 */
    f32 velocity[3];        /* 0x0C */
    u8 visible;             /* 0x18: DF350 after the draw */
    u8 serial[3];           /* 0x19: original padding (BK pad19) */
} TooieRainDrop;

/* fxleaves instance prefix and its 0x38-byte leaf. */
typedef struct {
    u8 unk0[0xC];
    f32 drift[3];           /* 0x0C */
    u8 unk18[4];
    Vector *leaves;         /* 0x1C */
    s16 capacity;           /* 0x20 */
    s32 models[4];          /* 0x24: D674C asset IDs, used in turn */
    u8 next_model;          /* 0x34 */
} TooieLeaves;
typedef struct {
    s32 model;              /* 0x00 */
    f32 position[3];        /* 0x04 */
    f32 velocity[3];        /* 0x10 */
    f32 rotation[3];        /* 0x1C */
    f32 spin[3];            /* 0x28 */
    u8 visible;             /* 0x34: DF350 after the draw */
    u8 serial[3];           /* 0x35: original padding (BK pad35) */
} TooieLeaf;

_Static_assert(sizeof(TooieRainDrop) == 0x1C && __builtin_offsetof(TooieRainDrop, serial) == 0x19, "rain drop");
_Static_assert(__builtin_offsetof(TooieRain, drift) == 0x10 && __builtin_offsetof(TooieRain, drops) == 0x20 &&
               __builtin_offsetof(TooieRain, capacity) == 0x24, "rain instance prefix");
_Static_assert(sizeof(TooieLeaf) == 0x38 && __builtin_offsetof(TooieLeaf, spin) == 0x28 &&
               __builtin_offsetof(TooieLeaf, serial) == 0x35, "leaf");
_Static_assert(__builtin_offsetof(TooieLeaves, drift) == 0x0C && __builtin_offsetof(TooieLeaves, leaves) == 0x1C &&
               __builtin_offsetof(TooieLeaves, capacity) == 0x20 && __builtin_offsetof(TooieLeaves, models) == 0x24 &&
               __builtin_offsetof(TooieLeaves, next_model) == 0x34, "leaves instance prefix");
_Static_assert(TOOIE_BRIDGE_EFFECT_VIEWS == TOOIE_BK_VIEW_COUNT && TOOIE_WEATHER_VIEWS == TOOIE_BK_VIEW_COUNT,
               "the MAIN/matrix effect allowance covers every view with weather identity");
_Static_assert(TOOIE_WEATHER_RAIN_ID_START == TOOIE_BK_WEATHER_ID_START &&
               TOOIE_WEATHER_ID_END == TOOIE_BK_WEATHER_ID_END &&
               TOOIE_WEATHER_SAMPLES == TOOIE_BK_SAMPLE_COUNT && TOOIE_WEATHER_ID_WINDOW == TOOIE_BK_TRANSFORM_ID_COUNT,
               "weather identity matches the pipeline domain and sample layout");

/* The original core2 accessors own these two slots. The overlay factories allocate the effect and its vector. */
extern TooieRain *volatile D_801282B4;
extern TooieLeaves *volatile D_801282B0;
extern TooieRain *_fxrain_entrypoint_5(s32 capacity);
extern TooieLeaves *_fxleaves_entrypoint_4(s32 capacity);

RECOMP_FORCE_PATCH TooieRain *func_800B7C54(void)
{
    if (D_801282B4 == NULL) {
        D_801282B4 = _fxrain_entrypoint_5(tooie_weather_rain_capacity(func_800A9CAC()));
    }
    return D_801282B4;
}

RECOMP_FORCE_PATCH TooieLeaves *func_800B7C10(void)
{
    if (D_801282B0 == NULL) {
        D_801282B0 = _fxleaves_entrypoint_4(tooie_weather_leaf_capacity(func_800A9CAC()));
    }
    return D_801282B0;
}

static u32 weather_rain_serial;
static u32 weather_leaf_serial;
static u32 weather_rain_spawn_count;
static u32 weather_leaf_spawn_count;

/* Both spawns: lift a candidate that the camera plane test hits by 100 units, at most ten times. */
static void weather_lift(f32 position[3])
{
    s32 i;

    for (i = 0; i < 10 && func_800E3F8C(position[0], position[1] - 10.0f, position[2]); i++) {
        position[1] += 100.0f;
    }
}

/* The particle's guest scope for this draw sample; 0: no weather identity (ordinary DE448 ownership). */
static u32 weather_begin(u32 start, const u8 *serial)
{
    u32 id = tooie_weather_id(start, tooie_weather_serial(serial), (u32)func_800A89F8(), (u32)func_800EB854());

    return id ? tooie_bk_menu_model_begin(id, WEATHER_OWN_DRAW) : 0u;
}

static void weather_end(u32 token)
{
    if (token != 0u) {
        tooie_bk_menu_model_end(token);
    }
}

/* One rain drop. The caller has checked this instance's capacity. */
static void weather_spawn_rain_drop(TooieRain *self, s32 in_demo)
{
    f32 origin[3];
    f32 look[3];
    f32 rotation[3];
    f32 offset[3];
    TooieRainDrop *drop;
    f32 distance;
    f32 height;
    f32 yaw;
    f32 speed;

    func_800E3980(origin);
    func_800E3958(look);
    func_800E3A58(rotation);
    drop = vector_push_back(&self->drops);
    distance = func_800DC178(50.0f, 2000.0f);
    height = func_800DC178(200.0f, 300.0f);
    func_800EFA4C(offset, 0.0f, height, -distance);
    if (func_800EEFD4(self->drift) < 25.0f) {
        yaw = func_800DC178(0.0f, 360.0f);
        func_800EF934(offset, offset, yaw);
    } else {
        yaw = func_800DC178(-70.0f, 70.0f);
        func_800EF934(offset, offset, yaw + rotation[1]);
    }
    if (!in_demo) {
        yaw = func_800DC178(0.0f, 360.0f);
        func_800EF934(offset, offset, yaw);
    }
    func_800EF04C(offset, origin);
    if (distance < 1000.0f) {
        weather_lift(offset);
    }
    func_800EE7F8(drop->position, offset);
    speed = func_800DC178(-1600.0f, -1500.0f);
    func_800EFA4C(drop->velocity, 0.0f, speed, 0.0f);
    /* @recomp This drop's identity (weather_identity.h). */
    tooie_weather_set_serial(drop->serial, weather_rain_serial);
    weather_rain_serial = tooie_weather_next(weather_rain_serial);
}

/* One extra attempt per two successful outer spawns in ordinary play, on the same instance. */
RECOMP_FORCE_PATCH void func_80800000_fxrain(TooieRain *self)
{
    s32 in_demo;

    if (vector_size(self->drops) >= self->capacity) {
        return;
    }
    in_demo = func_800A9CAC();
    weather_spawn_rain_drop(self, in_demo);
    if (tooie_weather_extra_due(&weather_rain_spawn_count, in_demo) &&
        vector_size(self->drops) < self->capacity) {
        weather_spawn_rain_drop(self, in_demo);
    }
}

/* fxrain draw (original entry 1). */
RECOMP_FORCE_PATCH void fxrain_entrypoint_1(TooieRain *self)
{
    ImageStruct *model = func_800D674C(WEATHER_RAIN_MODEL);
    TooieRainDrop *drop = vector_begin(self->drops);
    TooieRainDrop *end = vector_end(self->drops);
    u32 token;

    for (; drop < end; drop++) {
        func_800DF830(2);
        token = weather_begin(TOOIE_WEATHER_RAIN_ID_START, drop->serial);
        func_800DE448(drop->position, NULL, 1.0f, NULL, (s32)model);
        weather_end(token);
        drop->visible = (u8)func_800DF350();
    }
}

/* One leaf. The caller has checked this instance's capacity. */
static void weather_spawn_leaf(TooieLeaves *self, s32 in_demo)
{
    f32 origin[3];
    f32 look[3];
    f32 rotation[3];
    f32 offset[3];
    TooieLeaf *leaf;
    f32 distance;
    f32 height;
    f32 yaw;
    f32 spin_x;
    f32 spin_y;
    f32 spin_z;
    u8 next;

    func_8008FE68(origin);
    func_800E3958(look);
    func_800E3A58(rotation);
    leaf = vector_push_back(&self->leaves);
    distance = func_800DC178(50.0f, 1200.0f);
    height = func_800DC178(200.0f, 500.0f);
    func_800EFA4C(offset, 0.0f, height, -distance);
    if (func_800EEFD4(self->drift) < 25.0f) {
        yaw = func_800DC178(0.0f, 360.0f);
        func_800EF934(offset, offset, yaw);
    } else {
        yaw = func_800DC178(-70.0f, 70.0f);
        func_800EF934(offset, offset, yaw + rotation[1]);
    }
    if (!in_demo) {
        yaw = func_800DC178(0.0f, 360.0f);
        func_800EF934(offset, offset, yaw);
    }
    func_800EE780(offset, origin, offset);
    if (distance < 600.0f) {
        weather_lift(offset);
    }
    func_800EE7F8(leaf->position, offset);
    func_800EFA4C(leaf->velocity, 0.0f, -100.0f, 0.0f);
    func_800EFD24(leaf->rotation);
    spin_x = func_800DC178(-300.0f, 300.0f);
    spin_y = func_800DC178(-300.0f, 300.0f);
    spin_z = func_800DC178(-300.0f, 300.0f);
    func_800EFA4C(leaf->spin, spin_x, spin_y, spin_z);
    next = (u8)(self->next_model + 1u);
    self->next_model = next;
    if (next >= 4u) {
        self->next_model = 0u;
        next = 0u;
    }
    leaf->model = self->models[next];
    /* @recomp This leaf's identity (weather_identity.h). */
    tooie_weather_set_serial(leaf->serial, weather_leaf_serial);
    weather_leaf_serial = tooie_weather_next(weather_leaf_serial);
}

RECOMP_FORCE_PATCH void func_80800000_fxleaves(TooieLeaves *self)
{
    s32 in_demo;

    if (vector_size(self->leaves) >= self->capacity) {
        return;
    }
    in_demo = func_800A9CAC();
    weather_spawn_leaf(self, in_demo);
    if (tooie_weather_extra_due(&weather_leaf_spawn_count, in_demo) &&
        vector_size(self->leaves) < self->capacity) {
        weather_spawn_leaf(self, in_demo);
    }
}

/* fxleaves draw (original entry 1). */
RECOMP_FORCE_PATCH void fxleaves_entrypoint_1(TooieLeaves *self)
{
    TooieLeaf *leaf = vector_begin(self->leaves);
    TooieLeaf *end = vector_end(self->leaves);
    ImageStruct *model;
    u32 token;

    for (; leaf < end; leaf++) {
        func_800DF830(2);
        model = func_800D674C(leaf->model);
        token = weather_begin(TOOIE_WEATHER_LEAVES_ID_START, leaf->serial);
        func_800DE448(leaf->position, leaf->rotation, 1.0f, NULL, (s32)model);
        weather_end(token);
        leaf->visible = (u8)func_800DF350();
    }
}
