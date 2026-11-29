/* Core particle emitters with BK-style per-particle identity (BK particle_transform_tagging.c): the burst
 * func_800BA22C, the two callers of the emitter update func_800B4790 (the manager pass func_800B50F0 and
 * func_800BBD18), and the per-emitter draws func_800BBD60 (model particles) and func_800BBFDC (sprite particles),
 * which func_800BC358 selects for the scene pass (func_800E9F20 through func_800B525C/func_800B52EC) and for owners
 * that draw an emitter directly. The emitter init func_800B9B50, the update and every other emitter function stay
 * original. Identity rule: patches/particle_identity.h.
 * Ownership expression adapted from BanjoRecomp ec859632cfa584e2272d32e46051543429a2baf4
 * patches/particle_transform_tagging.c (__particleEmitter_initParticle, __particleEmitter_drawOnPass); keep this
 * attribution and the upstream licence notice with this file. Burst, update-caller and draw behaviour is the original
 * Tooie operation: the same calls, arguments and order.
 *
 * Model particles draw inside the guest model scope with their own ID (bk_pipeline.c tooie_bk_menu_model_begin), so
 * the DE448 is the scope's own draw and never takes an enclosing actor's ownership; the root follows the view's
 * camera cut. Sprite particles take one MODELVIEW group around each sprite's own matrix and draw
 * (tooie_bk_particle_group_begin) with a compact ID from their own domain, as BK separates NORMAL_PARTICLE from
 * MODEL_PARTICLE. A zero token or unopened group gives no particle identity: the
 * ordinary ownership and the original commands apply. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "core2/1EAF950.h"
#include "core2/1EB5E70.h"
#include "core2/1EC4CC0.h"
#include "particle_identity.h"

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

#define PARTICLE_OWN_DRAW 2u    /* guest scope cut bit 1: the next DE448 is the scope's own draw; bit 0 clear */

/* Emitter prefix: the fields the burst, the update callers and the two draws read. */
typedef struct TooieEmitter {
    u16 flags;              /* 0x00 */
    u16 model;              /* 0x02: D674C asset */
    u8 unk4[3];             /* 0x04 */
    u8 mode;                /* 0x07 */
    u8 finished;            /* 0x08: set by the manager pass, freed by its second loop */
    u8 unk9;                /* 0x09 */
    u8 unkA[2];             /* 0x0A */
    s16 origin[3];          /* 0x0C */
    u8 unk12[0x41];         /* 0x12 */
    u8 depth;               /* 0x53 */
    u8 unk54[8];            /* 0x54 */
    f32 size_rate;          /* 0x5C: nonzero runs func_800BBED8 on the sprite scale */
    u8 unk60[0x20];         /* 0x60 */
    u8 rgba[4];             /* 0x80 */
    u8 unk84[8];            /* 0x84 */
    u8 *begin;              /* 0x8C */
    u8 *end;                /* 0x90 */
    u8 *capacity_end;       /* 0x94 */
} TooieEmitter;

/* The 0x3C-byte particle: the fields the draws read, the init flag byte and the tail padding. */
typedef struct TooieParticle {
    s16 unk0[3];            /* 0x00 */
    s16 position[3];        /* 0x06: relative to the emitter origin */
    f32 fade;               /* 0x0C */
    f32 rotation[3];        /* 0x10 */
    f32 age;                /* 0x1C */
    u8 unk20[0xC];          /* 0x20 */
    s16 frame;              /* 0x2C: frame * 256 */
    u8 unk2E[2];            /* 0x2E */
    s16 scale;              /* 0x30: scale * 256 */
    u8 unk32[6];            /* 0x32 */
    u8 life;                /* 0x38 */
    u8 flags;               /* 0x39: bit 7 set by the init, cleared by the update, or'd with the draw result */
    u8 serial[2];           /* 0x3A: original padding */
} TooieParticle;

_Static_assert(__builtin_offsetof(TooieEmitter, origin) == 0x0C && __builtin_offsetof(TooieEmitter, depth) == 0x53 &&
               __builtin_offsetof(TooieEmitter, size_rate) == 0x5C && __builtin_offsetof(TooieEmitter, rgba) == 0x80 &&
               __builtin_offsetof(TooieEmitter, begin) == 0x8C && __builtin_offsetof(TooieEmitter, end) == 0x90 &&
               __builtin_offsetof(TooieEmitter, capacity_end) == 0x94, "emitter prefix");
_Static_assert(sizeof(TooieParticle) == TOOIE_PARTICLE_RECORD &&
               __builtin_offsetof(TooieParticle, fade) == 0x0C && __builtin_offsetof(TooieParticle, rotation) == 0x10 &&
               __builtin_offsetof(TooieParticle, age) == 0x1C && __builtin_offsetof(TooieParticle, frame) == 0x2C &&
               __builtin_offsetof(TooieParticle, scale) == 0x30 && __builtin_offsetof(TooieParticle, life) == 0x38 &&
               __builtin_offsetof(TooieParticle, flags) == TOOIE_PARTICLE_FLAGS &&
               __builtin_offsetof(TooieParticle, serial) == TOOIE_PARTICLE_TAIL, "particle record");
_Static_assert(TOOIE_PARTICLE_ID_START == TOOIE_BK_PARTICLE_ID_START && TOOIE_PARTICLE_ID_END == TOOIE_BK_PARTICLE_ID_END &&
               TOOIE_PARTICLE_SPRITE_ID_START == TOOIE_BK_PARTICLE_SPRITE_ID_START &&
               TOOIE_PARTICLE_SPRITE_ID_END == TOOIE_BK_PARTICLE_SPRITE_ID_END &&
               TOOIE_PARTICLE_SAMPLES == TOOIE_BK_SAMPLE_COUNT &&
               TOOIE_PARTICLE_ID_WINDOW == TOOIE_BK_TRANSFORM_ID_COUNT,
               "particle identity matches the pipeline domain and sample layout");

typedef struct TooieParticleBuffers {
    Gfx *gfx;
    Mtx *mtx;
} TooieParticleBuffers;

extern TooieEmitter **D_80127F10;   /* the manager's emitter list */
extern f32 D_80127F14;
extern s16 D_80127F18;              /* its count */
extern u8 D_80127F1C;               /* func_800B4790 returns at once while this is 0 */

extern void func_800B9B50(TooieEmitter *emitter, TooieParticle *particle);
extern void func_800B4790(TooieEmitter *emitter);
extern s32 func_800BABB8(TooieEmitter *emitter, f32 *a, f32 *b, f32 c, s32 *d);
extern void func_800B5450(TooieEmitter *emitter);
extern f32 func_800D8FF8(void);
extern void func_800DF5D8(u32 r, u32 g, u32 b, s32 a);
extern void func_800DF830(s32 mode);
extern void func_800BBED8(TooieEmitter *emitter, f32 age, f32 *scale);
extern void func_800E2588(u32 mode);
extern void func_800E24F8(s32 r, s32 g, s32 b);
extern void func_800E2440(s32 r, s32 g, s32 b);
extern void func_800E24B4(s32 value);
extern void func_800E24D8(s32 value);
extern void func_800E2594(TooieParticleBuffers *buffers, ImageStruct *image);
extern void func_800E2530(f32 roll);
extern s32 func_800E28A4(TooieParticleBuffers *buffers, s32 frame, s32 flag, f32 *position, f32 *rotation,
                         f32 *scale, s32 alpha);
extern s32 func_800E2720(TooieParticleBuffers *buffers, s32 frame, s32 flag, f32 *position, f32 *scale, s32 alpha);
extern void func_800E2A14(TooieParticleBuffers *buffers);
extern void func_800EFA4C(f32 *out, f32 x, f32 y, f32 z);
s32 func_800A89F8(void);    /* the current view (D_80127674) */
u32 tooie_bk_menu_model_begin(u32 id, u32 cut);
void tooie_bk_menu_model_end(u32 token);
u32 tooie_bk_particle_group_begin(Gfx **gfx, u32 id);
void tooie_bk_pop_model_matrix_group(Gfx **gfx);

static u32 particle_serial;

static void particle_stamp(TooieParticle *particle)
{
    tooie_particle_set_serial(particle->serial, particle_serial);
    particle_serial = tooie_particle_next(particle_serial);
}

/* After func_800B4790 returns: its own birth (the tail emission) is the last record with the init flag set. An
 * update that returned at once (D_80127F1C clear) cleared and appended nothing, so it has no birth. */
static void particle_stamp_update_birth(TooieEmitter *emitter)
{
    TooieParticle *last;

    if (D_80127F1C == 0u || emitter->end <= emitter->begin) {
        return;
    }
    last = (TooieParticle *)(emitter->end - TOOIE_PARTICLE_RECORD);
    if (last->flags & TOOIE_PARTICLE_INIT_FLAG) {
        particle_stamp(last);
    }
}

static u32 particle_id(const TooieParticle *particle)
{
    return tooie_particle_id(tooie_particle_serial(particle->serial), (u32)func_800A89F8(), (u32)func_800EB854());
}

static u32 particle_sprite_id(const TooieParticle *particle)
{
    return tooie_particle_sprite_id(tooie_particle_serial(particle->serial), (u32)func_800A89F8(),
                                    (u32)func_800EB854());
}

/* Burst (original 800BA22C): count more particles while capacity remains. */
RECOMP_FORCE_PATCH void func_800BA22C(TooieEmitter *emitter, s32 count)
{
    u8 *particle;

    for (; count > 0; count--) {
        particle = emitter->end;
        if (particle < emitter->capacity_end) {
            emitter->end = particle + TOOIE_PARTICLE_RECORD;
            func_800B9B50(emitter, (TooieParticle *)particle);
            /* @recomp This particle's identity (particle_identity.h). */
            particle_stamp((TooieParticle *)particle);
        }
    }
}

/* Configure-and-update (original 800BBD18). */
RECOMP_FORCE_PATCH void func_800BBD18(TooieEmitter *emitter, f32 *a, f32 *b, f32 c, s32 *d)
{
    if (emitter != NULL) {
        func_800BABB8(emitter, a, b, c, d);
        func_800B4790(emitter);
        /* @recomp The update's own birth (particle_identity.h). */
        particle_stamp_update_birth(emitter);
    }
}

/* Manager pass (original 800B50F0): update every emitter, mark finished ones, then free them. */
RECOMP_FORCE_PATCH void func_800B50F0(void)
{
    TooieEmitter *emitter;
    s32 count;
    s32 i;
    s32 offset;
    s32 limit;
    f32 delta;

    delta = func_800D8FF8();
    if (D_80127F14 < delta) {
        D_80127F14 = 0.0f;
    } else {
        delta = func_800D8FF8();
        D_80127F14 = D_80127F14 - delta;
    }
    if (D_80127F10 == NULL) {
        return;
    }
    count = D_80127F18;
    for (i = 0; i < count; i++) {
        emitter = D_80127F10[i];
        func_800B4790(emitter);
        /* @recomp The update's own birth (particle_identity.h). */
        particle_stamp_update_birth(emitter);
        if (emitter->unk9 != 0 && emitter->mode == 2 && emitter->begin == emitter->end) {
            emitter->finished = 1;
        } else {
            emitter->finished = 0;
        }
        count = D_80127F18;
    }
    if (count <= 0) {
        return;
    }
    offset = 0;
    limit = count * 4;
    do {
        emitter = *(TooieEmitter **)((u8 *)D_80127F10 + offset);
        if (emitter->finished != 0) {
            func_800B5450(emitter);
            limit = D_80127F18 * 4;
        } else {
            offset += 4;
        }
    } while (offset < limit);
}

/* Model particles (original 800BBD60). */
RECOMP_FORCE_PATCH void func_800BBD60(TooieEmitter *emitter, TooieParticleBuffers *buffers)
{
    ImageStruct *model = func_800D674C(emitter->model);
    TooieParticle *particle = (TooieParticle *)emitter->begin;
    f32 position[3];
    u32 token;
    s32 drawn;

    (void)buffers;
    if (!(particle < (TooieParticle *)emitter->end)) {
        return;
    }
    do {
        position[0] = (f32)(emitter->origin[0] + particle->position[0]);
        position[1] = (f32)(emitter->origin[1] + particle->position[1]);
        position[2] = (f32)(emitter->origin[2] + particle->position[2]);
        func_800DF5D8(emitter->rgba[0], emitter->rgba[1], emitter->rgba[2],
                      (s32)((f32)emitter->rgba[3] * particle->fade));
        func_800DF830(emitter->depth);
        token = tooie_bk_menu_model_begin(particle_id(particle), PARTICLE_OWN_DRAW);
        drawn = func_800DE448(position, particle->rotation, (f32)particle->scale * (1.0f / 256.0f), NULL,
                              (s32)model) != NULL;
        if (token != 0u) {
            tooie_bk_menu_model_end(token);
        }
        particle->flags = (u8)(((((u32)particle->flags >> 7) | (u32)drawn) << 7) | (particle->flags & 0x7Fu));
        particle++;
    } while (particle < (TooieParticle *)emitter->end);
}

/* Sprite particles (original 800BBFDC). */
RECOMP_FORCE_PATCH void func_800BBFDC(TooieEmitter *emitter, TooieParticleBuffers *buffers)
{
    ImageStruct *image = func_800D674C(emitter->model);
    TooieParticle *particle;
    f32 rotation[3];
    f32 scale[3];
    f32 position[3];
    s32 rotated_flag = (emitter->flags & 0x800) ? 1 : 0;
    s32 alpha;
    s32 drawn;
    u32 opened;

    if (!(emitter->flags & 0x20) &&
        !(emitter->rgba[0] == 0xFF && emitter->rgba[1] == 0xFF && emitter->rgba[2] == 0xFF &&
          emitter->rgba[3] == 0xFF)) {
        func_800E2588(emitter->depth);
        func_800E24F8(emitter->rgba[0], emitter->rgba[1], emitter->rgba[2]);
        func_800E2440(emitter->rgba[0] < 8 ? 0 : emitter->rgba[0] - 8, emitter->rgba[1] < 8 ? 0 : emitter->rgba[1] - 8,
                      emitter->rgba[2] < 8 ? 0 : emitter->rgba[2] - 8);
        func_800E24B4(0);
    } else {
        func_800E2588(emitter->depth != 0 ? 2u : 0u);
    }
    func_800E24D8((emitter->flags & 0x200) ? 1 : 0);
    func_800E2594(buffers, image);
    if (emitter->flags & 1) {
        func_800EFA4C(rotation, 90.0f, 0.0f, 0.0f);
    }
    particle = (TooieParticle *)emitter->begin;
    if (particle < (TooieParticle *)emitter->end) {
        do {
            position[0] = (f32)(emitter->origin[0] + particle->position[0]);
            position[1] = (f32)(emitter->origin[1] + particle->position[1]);
            position[2] = (f32)(emitter->origin[2] + particle->position[2]);
            scale[0] = scale[1] = scale[2] = (f32)particle->scale * (1.0f / 256.0f);
            if (emitter->size_rate != 0.0f) {
                func_800BBED8(emitter, particle->age, scale);
            }
            if (emitter->flags & 1) {
                alpha = (s32)((f32)emitter->rgba[3] * particle->fade);
                /* @recomp This particle's group around the sprite's own matrix and draw. */
                opened = tooie_bk_particle_group_begin(&buffers->gfx, particle_sprite_id(particle));
                drawn = func_800E28A4(buffers, particle->frame >> 8, rotated_flag, position, rotation, scale, alpha);
            } else {
                func_800E2530(particle->rotation[2]);
                alpha = (s32)((f32)emitter->rgba[3] * particle->fade);
                opened = tooie_bk_particle_group_begin(&buffers->gfx, particle_sprite_id(particle));
                drawn = func_800E2720(buffers, particle->frame >> 8, rotated_flag, position, scale, alpha);
            }
            if (opened != 0u) {
                tooie_bk_pop_model_matrix_group(&buffers->gfx);
            }
            particle->flags = (u8)(((((u32)particle->flags >> 7) | (u32)drawn) << 7) | (particle->flags & 0x7Fu));
            particle++;
        } while (particle < (TooieParticle *)emitter->end);
    }
    func_800E2A14(buffers);
}
