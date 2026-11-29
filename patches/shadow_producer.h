#ifndef TOOIE_SHADOW_PRODUCER_H
#define TOOIE_SHADOW_PRODUCER_H
/* Checked private views and caller-view declarations for shadow_producer.c, the whole projected-shadow
 * producer and light lifetime owners. Bodies follow pinned A7 src/core2/1E7F6A0.c and src/core2/1EA1DA0.c
 * (7f7beddac98802b2a9002eeb2fdaf06b0f219890); original call words follow root's
 * SHADOW_ORIGINAL_CALL_ABI_01. Offsets and widths come from those bodies and their public partial structs
 * (ActorA6B24, Struct800A69F0, S800A6FF0) and the 0x1C light-record stride. These views alias existing
 * original objects and data. They are not recovered allocations, and this header defines no storage.
 * Unknown bytes remain padding.
 *
 * Header contract (guest_build_inputs.py, B2): callees whose A7 prototype is the one this producer calls are
 * declared by the A7 header itself (the includes below). The callees A7 declares with other types are the named,
 * checked A7 supplement view of this header (see "A7 supplement view" below, listed in
 * guest_build_inputs.SUPPLEMENT_VIEWS). This header declares no other A7 function. */
#ifndef F3DEX_GBI_2
#define F3DEX_GBI_2
#endif
#include <ultra64.h>
#include "vector.h"
/* A7 prototypes used as declared: vector math (1EC8070.h), the light services (1EA1DA0.h), func_800F10B4
 * (1ECA640.h), mlAbsF (1ECB9F0.h) and sqrtf (PR/gu.h through ultra64.h). */
#include "core2/1EA1DA0.h"
#include "core2/1EC8070.h"
#include "core2/1ECA640.h"
#include "core2/1ECB9F0.h"

_Static_assert(sizeof(void *) == 4 && sizeof(u32) == 4 && sizeof(f32) == 4,
    "guest pointers and words are 32 bits: a token address or Gfx cursor passes losslessly as u32");
_Static_assert(sizeof(Gfx) == 8, "one display-list command is eight bytes");
_Static_assert(G_DL == 0xDE && G_RDPPIPESYNC == 0xE7 && G_SETOTHERMODE_H == 0xE3 && G_SETOTHERMODE_L == 0xE2 &&
    G_TEXRECT == 0xE4 && G_RDPHALF_1 == 0xE1 && G_RDPHALF_2 == 0xF1, "F3DEX2 command encodings selected");

/* The shadow actor drawn by the producer (the helpers' receiver). Prefix view only. */
typedef struct ShadowReceiver {
    /* 0x00 */ u8 unknown_00[0x04];
    /* 0x04 */ f32 position[3];
    /* 0x10 */ u8 unknown_10[0x14];
    /* 0x24 */ f32 ground_height;
    /* 0x28 */ u8 unknown_28[0x1C];
    /* 0x44 */ f32 rotation_x;     /* written by func_800F1988; blob rotation component 0 */
    /* 0x48 */ f32 rotation_y;     /* written by func_800F1988; blob rotation component 1 */
    /* 0x4C */ u8 unknown_4C[0x0C];
    /* 0x58 */ f32 scale;
    /* 0x5C */ u8 unknown_5C[0x1A];
    /* 0x76 */ u16 owner;          /* owner slot = owner >> 7 */
    /* 0x78 */ u8 unknown_78[0x06];
    /* 0x7E */ u8 shadow_flags;    /* public bitfield 3/1/4: bit 0x10 is set after a projected draw */
} ShadowReceiver;

_Static_assert(__builtin_offsetof(ShadowReceiver, position) == 0x04 && sizeof(((ShadowReceiver *)0)->position) == 12,
    "receiver position f32[3] +0x04");
_Static_assert(__builtin_offsetof(ShadowReceiver, ground_height) == 0x24 && sizeof(((ShadowReceiver *)0)->ground_height) == 4,
    "receiver ground f32 +0x24");
_Static_assert(__builtin_offsetof(ShadowReceiver, rotation_x) == 0x44 && sizeof(((ShadowReceiver *)0)->rotation_x) == 4 &&
    __builtin_offsetof(ShadowReceiver, rotation_y) == 0x48 && sizeof(((ShadowReceiver *)0)->rotation_y) == 4,
    "receiver separate f32 words +0x44/+0x48");
_Static_assert(__builtin_offsetof(ShadowReceiver, scale) == 0x58 && sizeof(((ShadowReceiver *)0)->scale) == 4,
    "receiver scale f32 +0x58");
_Static_assert(__builtin_offsetof(ShadowReceiver, owner) == 0x76 && sizeof(((ShadowReceiver *)0)->owner) == 2,
    "receiver owner u16 +0x76");
_Static_assert(__builtin_offsetof(ShadowReceiver, shadow_flags) == 0x7E && sizeof(((ShadowReceiver *)0)->shadow_flags) == 1,
    "receiver completion byte +0x7E");

#define TOOIE_SHADOW_RECEIVER_COMPLETED 0x10u

/* One element of the D_8012AB00 light vector (0x1C stride; handle = index + 1). Byte names for
 * +0x16..+0x18 follow the 1EA1DA0.c setter that writes them; +0x14 and +0x19 have no known meaning. */
typedef struct ShadowLightRecord {
    /* 0x00 */ u8 unknown_00[0x14];
    /* 0x14 */ u8 byte_14;
    /* 0x15 */ u8 flags;           /* nonzero: record in use; func_800C89A8 returns it */
    /* 0x16 */ u8 state_changed;
    /* 0x17 */ u8 state;
    /* 0x18 */ u8 state_cleared;
    /* 0x19 */ u8 byte_19;
    /* 0x1A */ u8 unknown_1A[0x02];
} ShadowLightRecord;

_Static_assert(sizeof(ShadowLightRecord) == 0x1C, "light record stride 0x1C");
_Static_assert(__builtin_offsetof(ShadowLightRecord, byte_14) == 0x14 && __builtin_offsetof(ShadowLightRecord, flags) == 0x15 &&
    __builtin_offsetof(ShadowLightRecord, state_changed) == 0x16 && __builtin_offsetof(ShadowLightRecord, state) == 0x17 &&
    __builtin_offsetof(ShadowLightRecord, state_cleared) == 0x18 && __builtin_offsetof(ShadowLightRecord, byte_19) == 0x19,
    "light record bytes 0x14..0x19");

/* Seam kinds of tooie_bk_shadow_begin (bk_shadow_attach.inc TOOIE_BK_SHADOW_SEAM_*). */
#define TOOIE_SHADOW_SEAM_BODY 0u
#define TOOIE_SHADOW_SEAM_ATTACHMENT 1u
#define TOOIE_SHADOW_SEAM_BLOB 2u

/* Existing guest helpers (bk_shadow_attach.inc, shadow_projection.c). Their bodies own all policy and state. */
void tooie_bk_shadow_route(u32 local_light, u32 handle);
void tooie_bk_shadow_light_event(u32 handle);
void tooie_bk_shadow_begin(u32 receiver, u32 frame, u32 seam);
void tooie_bk_shadow_end(u32 frame);
u32 *tooie_shadow_rectangle_args(u32 frame, u32 x, u32 y, u32 width, u32 height);
u32 tooie_shadow_mode_begin(u32 cursor);
u32 tooie_shadow_mode_end(u32 cursor);
void tooie_shadow_complete(u32 cursor);

/* Original external data, bound in place (no patch copies). */
extern Gfx D_8011A2F8[];      /* display list called before the compositor strips */
extern Gfx D_8011A350[];      /* display list called after the compositor strips */
extern Gfx *D_80127658;       /* original gfx cursor word; func_800A7180 returns its address */
extern Vector *D_8012AB00;    /* light record vector */
extern f32 D_8011A9CC[];      /* initial values for func_800C8CB8 (12 bytes before D_8011A9D8) */
extern f32 D_8011A9D8[];      /* initial values for func_800C8D4C (8 bytes before D_8011A9E0) */
extern u32 D_8011A9E0[];      /* initial values for func_800C8E84 (12 bytes before D_8011A9EC) */

/* A7 supplement view (header contract B2; guest_build_inputs.SUPPLEMENT_VIEWS lists every entry with its A7 header
 * and the difference, and tests/guest_header_contract_test.py refuses another A7-declared function in this header,
 * a listed entry missing from it and an A7 declaration that no longer differs as listed). The producer holds a
 * player slot or model as the raw word it received (s32, u32 or void *) where A7 types it PlayerState * or
 * ImageStruct *, and fills an f32[4][4] where A7 passes the MtxF struct pointer. Declarations are the original
 * caller views, unchanged. mlMtxRotYaw, mlMtxRotPitch and mlMtxRotRoll are identical to A7's; they stay here only
 * because include/core1/mlmtx.h also declares mlMtxGet with MtxF *, which cannot be included beside the f32[4][4]
 * view. */
/* A7 include/core2/1EAF950.h: ImageStruct *func_800D674C(s32). */
void *func_800D674C(s32 model_id);
/* A7 include/core2/1EB5E70.h: the last parameter is s32. a0 position, a1 rotation, a2 the scale's f32 bits, a3
 * zero, fifth word the model resource. */
void *func_800DE448(f32 *position, f32 *rotation, f32 scale, f32 *unknown, void *model);
/* A7 include/core2/1ECE0B0.h: PlayerState *func_800F53D0(s32). */
s32 func_800F53D0(u32 owner_slot);
/* A7 include/core2/1E6B900.h: PlayerState *func_80092B04(PlayerState *, s32). */
void *func_80092B04(s32 player, s32 index);
/* A7 include/core2/1E6B900.h: f32 func_80092BE8(PlayerState *). */
f32 func_80092BE8(s32 player);
/* A7 include/core2/1E75710.h: f32 func_8009BFCC(PlayerState *). */
f32 func_8009BFCC(s32 player);
/* A7 src/overlays/ba/roll.h: f32 baroll_get(PlayerState *). */
f32 baroll_get(s32 player);
/* A7 include/core1/mlmtx.h: identical, see above. */
void mlMtxRotYaw(f32 angle);
void mlMtxRotPitch(f32 angle);
void mlMtxRotRoll(f32 angle);
/* A7 include/core1/mlmtx.h: void mlMtxGet(MtxF *). */
void mlMtxGet(f32 matrix[4][4]);
/* A7 src/overlays/ba/anim.h: s32 func_8008CA74(PlayerState *). */
void *func_8008CA74(s32 player);
/* A7 include/core2/1EB5E70.h: void func_800DF41C(s32). */
void func_800DF41C(void *data);
/* A7 include/core2/1E6B900.h: PlayerState *func_800B27E0(PlayerState *). */
void *func_800B27E0(void *model);

/* Original callees without an A7 prototype, caller views. Pointer and f32 parameters follow the original A7
 * declarations. Under o32 an f32 that follows a non-floating first argument travels as its exact bits in an
 * integer argument word, as in the original calls. */
f32 func_800F554C(s32 owner_slot);
void func_800F5680(s32 owner_slot, f32 *normal);
s32 func_800F1988(f32 *vector, f32 *first_angle, f32 *second_angle);
void func_800DF830(s32 mode);

s32 func_800F5410(u32 owner_slot);
s32 _bapreload_entrypoint_1(s32 request, s32 *preloaded);
void func_800F274C(f32 matrix[4][4]);
f32 func_80013A7C(f32 value);
void func_800F254C(f32 matrix[4][4], f32 *axis, f32 angle);
void func_800F23D0(f32 matrix[4][4], f32 *first, f32 *second);
void func_80019CD4(void);
void func_800F27D4(f32 result[4][4], f32 first[4][4], f32 second[4][4]);
void **func_800DF330(void);
void *func_80092E80(s32 player);
void func_800AE708(void *player_data, void *current_data, void **transfer, void *requested_data);
void func_800DF72C(void *data);
void func_800A06E8(s32 player);
void func_800DF540(f32 matrix[4][4]);
void func_800A61D4(void);             /* existing original, outside this cut */
Gfx **func_800A7180(void);            /* returns &D_80127658 */
void *func_8001575C(void);            /* framebuffer getter */
f32 func_80092BDC(s32 player);
s32 func_80092738(s32 player);
void _babackpack_entrypoint_2(s32 player);
f32 _babackpack_get_scale(s32 player);
void *_babackpack_entrypoint_1(s32 player);
void func_800E7CF4(Gfx **gfx);
void *func_800B2840(void *model);
f32 func_800B2354(void *data);
void func_800E4190(f32 *world, f32 *screen, s32 *visible);

/* Formerly nonprototyped: the third word is the unconverted integer 0xC4FA0000 (the bits of -2000.0f). */
void func_800EF174(f32 *vector, f32 *direction, u32 third_word);
/* Caller view: all three vectors are f32[3] in A69F0. */
s32 func_800C6A7C(f32 *start, f32 *end, f32 *normal, s32 flags);

f32 func_800F5BC4(s32 owner_slot, f32 *offset);
void func_800EFB24(f32 *result, f32 *minuend, f32 *subtrahend);
/* Light iterator caller views (SHADOW_ORIGINAL_CALL_ABI_01). The predicate index selects a D_8011A9C0
 * table word; the predicate argument word reaches the callee's iterator unchanged. Results are handles. */
s32 func_800C8760(s32 predicate_index, s32 predicate_argument);
s32 func_800C878C(s32 handle, s32 predicate_index, s32 predicate_argument);
u8 func_800C89A8(s32 handle);                 /* zero-extended record flags (+0x15) */
void func_800C8800(s32 handle, f32 *position); /* return word ignored by the caller */
void func_800C8898(s32 handle, f32 *falloff);

void _gclightsDll_entrypoint_0(Vector **lights);
void _gclightsDll_entrypoint_1(Vector **lights);
s32 _gclightsDll_entrypoint_2(Vector **lights, s32 argument);

/* The nine providers; func_800C8A98 is declared by A7 core2/1EA1DA0.h (included above). */
void func_800A5DB0(ShadowReceiver *receiver);
void func_800A5EC4(Gfx **gfx, void *image, s32 x, s32 y, s32 width, s32 height, s32 alpha);
void func_800A6250(ShadowReceiver *receiver, f32 *origin, f32 *surface_normal, f32 *light_direction, s32 alpha);
s32 func_800A69F0(ShadowReceiver *receiver, f32 *origin, f32 *direction, s32 alpha);
void func_800A6B24(ShadowReceiver *receiver);
void func_800C90AC(void);
void func_800C90D0(void);
s32 func_800C90F4(s32 argument);

#endif
