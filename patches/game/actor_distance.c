/* Whole func_80101970 guest owner: the common actor model fade/cull distance.
   Original o32 scalar and pointer conventions, call order and branches. The
   native side only reports the session-latched preference representation. */
#include <ultra64.h>

#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))

/* tooie::draw_distance::ActorDistance::Extended2x (src/draw_distance.hpp). */
#define TOOIE_ACTOR_DISTANCE_EXTENDED_2X 1u
/* A7 unk70_11 and unk94_1: big-endian bit fields of the +0x70/+0x94 words. */
#define TOOIE_ACTOR_FLAGS70_DISTANCE_BIT 20
#define TOOIE_ACTOR_FLAGS94_DF440_BIT 30
#define TOOIE_ACTOR_INFO_NO_FALLBACK 1
#define TOOIE_ACTOR_FALLBACK_QUERY 0x200
#define TOOIE_F32_EXPONENT_MASK 0x7F800000u

/* Only the offsets this owner consumes are named; these are not Actor schemas. */
typedef struct {
    u8 unused_at_0[0x10];
    s32 flags_at_10;
} TooieActorDistanceInfo;

typedef struct {
    u8 unused_at_0[0x1A];
    u16 distance_at_1A;
} TooieActorModelDistance;

typedef struct {
    TooieActorDistanceInfo* info;
    u8 unused_at_4[0x6C];
    u32 flags_at_70;
    u8 unused_at_74[0x20];
    u32 flags_at_94;
} TooieActorDistanceActor;

_Static_assert(sizeof(void*) == 4 && sizeof(u16) == 2 && sizeof(s32) == 4 &&
               sizeof(u32) == 4 && sizeof(f32) == 4,
               "actor distance o32 scalar ABI");
_Static_assert(__builtin_offsetof(TooieActorDistanceInfo, flags_at_10) == 0x10 &&
               __builtin_offsetof(TooieActorModelDistance, distance_at_1A) == 0x1A &&
               __builtin_offsetof(TooieActorDistanceActor, info) == 0x00 &&
               __builtin_offsetof(TooieActorDistanceActor, flags_at_70) == 0x70 &&
               __builtin_offsetof(TooieActorDistanceActor, flags_at_94) == 0x94,
               "actor distance consumed offsets");

extern void func_800DF470(s32 enabled);
extern TooieActorModelDistance* func_80100368(TooieActorDistanceActor* actor);
extern void func_800DF428(f32 distance);
extern s32 func_800EA068(s32 query);
extern s32 func_800D2F20(void);
extern void func_800DF440(s32 value);
/* Ordinary native import 0x8F000064: the latched ActorDistance value in v0. */
extern u32 tooie_get_latched_actor_distance(void);

/* Called once at each executed func_800DF428 operation. Original mode, a
   nonfinite distance or a nonpositive distance keeps the original f32. */
static inline __attribute__((always_inline)) f32 tooie_actor_distance_for_preference(f32 distance) {
    union {
        f32 value;
        u32 bits;
    } representation;

    if (tooie_get_latched_actor_distance() != TOOIE_ACTOR_DISTANCE_EXTENDED_2X) {
        return distance;
    }
    representation.value = distance;
    if ((representation.bits & TOOIE_F32_EXPONENT_MASK) == TOOIE_F32_EXPONENT_MASK) {
        return distance;
    }
    if (distance <= 0.0f) {
        return distance;
    }
    return distance * 2.0f;
}

TOOIE_RECOMP_PATCH void func_80101970(TooieActorDistanceActor* actor) {
    TooieActorModelDistance* model;
    f32 distance;

    func_800DF470((actor->flags_at_70 >> TOOIE_ACTOR_FLAGS70_DISTANCE_BIT) & 1);
    model = func_80100368(actor);
    distance = (f32)model->distance_at_1A;
    if (distance != 0.0f) {
        distance = tooie_actor_distance_for_preference(distance);
        func_800DF428(distance);
    } else if (!(actor->info->flags_at_10 & TOOIE_ACTOR_INFO_NO_FALLBACK)) {
        /* The actor descriptor at +0 is reloaded after func_80100368. */
        if (func_800EA068(TOOIE_ACTOR_FALLBACK_QUERY) != 0) {
            distance = 29999.0f;
        } else {
            distance = (f32)func_800D2F20();
        }
        distance = tooie_actor_distance_for_preference(distance);
        func_800DF428(distance);
    }
    /* +0x94 is reloaded after every earlier external call. */
    if ((actor->flags_at_94 >> TOOIE_ACTOR_FLAGS94_DF440_BIT) & 1) {
        func_800DF440(0);
    }
}
