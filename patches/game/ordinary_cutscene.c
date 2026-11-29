/* Ordinary whole guest owner of func_80800018_glcutDll, Tooie's original glcut command dispatcher.

   Provenance: the dispatcher body below is the complete public A7 decompilation function at
   7f7beddac98802b2a9002eeb2fdaf06b0f219890, src/overlays/gl/cutDll.c func_80800018_glcutDll (body sha256
   f8e7f64553648bdabd57c16a138dd1d9fdb597d0736d1bce72809d16aa50431c): every original branch, call and field
   store, then the final narrowed command-byte store, in source order. Original data and the two glcut field
   setters are external references only; nothing original is defined or copied here. Root's normalized ELF facts
   (work/ELF_FACTS_CUTSCENE_ROOT.json): the replaced original is 792 bytes at 0x80800018 in .glcutDll.

   Ordinary preamble (marked below): before any original effect, exactly what the retired native
   tooie_cutscene_state_command did on ordinary products. The guest selects the full 32-bit command, makes every
   short-circuit decision and calls the original set_widescreen. The native transports only publish or sample the
   host cutscene mirror (in_cutscene and its interpolation state) with the same atomic operations and memory
   orders; they read no guest memory and call no guest code. This is not the selected minimum_cutscene policy.

   Native import slots (patches/game/heap.ld PROVIDE, defined only when this object references them):
   0x8F000090 mirror_enter, 0x8F000094 mirror_exit, 0x8F000098 request_skip, 0x8F00009C get_pillarbox_available,
   0x8F0000A0 get_active, 0x8F0000A4 get_latched_aspect; the existing raw HUD wide getter stays 0x8F000070.

   A cooperative unwind raised by any original call propagates through this generated owner; mirror
   publications already made by the preamble stay committed, as they did before. Compile with -fno-jump-tables:
   the image admits no .rodata from this object. */
#include "common.h"
#include "gl/cutDll.h"
#include "gc/sectionDll.h"
#include "core1/1E2D890.h"

#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))
#define TOOIE_INLINE static inline __attribute__((always_inline))

/* CutsceneAspect::Original as returned by tooie_cutscene_get_latched_aspect. */
#define TOOIE_CUTSCENE_ASPECT_ORIGINAL 0u

/* File-local view of original resident D_801275E8 (cutDll.c layout). */
typedef struct
{
    s16 unk0;
    s16 unk2;
    s16 unk4;
    u8 unk6;
    u8 unk7;
    u8 unk8;
    u8 unk9;
    u8 unkA;
    u8 unkB;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    u8 unk10;
} CutsceneInformation;

/* Original data: extern references only, no storage or initializers here. */
extern CutsceneInformation D_801275E8;
extern u8 D_8012762C;

/* Original glcut overlay field setters (cutDll.c definitions). */
extern void func_80800000_glcutDll(u32 arg0);
extern void func_8080000C_glcutDll(u32 arg0);
/* Original aspect switch, called with the argument the retired native hook passed in a0. */
extern void set_widescreen(s32 enabled);

/* Ordinary native host-mirror transports (src/game_features.cpp). Each returns at most one o32 word in v0. */
extern void tooie_cutscene_mirror_enter(void);
extern u32 tooie_cutscene_mirror_exit(void);
extern void tooie_cutscene_request_skip(void);
extern u32 tooie_cutscene_get_pillarbox_available(void);
extern u32 tooie_cutscene_get_active(void);
extern u32 tooie_cutscene_get_latched_aspect(void);
/* The raw, ungated latched widescreen boolean (src/widescreen.cpp), not the profile-gated settings word. */
extern u32 tooie_get_hud_widescreen_enabled(void);

/* Narrow width/layout checks for the accesses made below. */
_Static_assert(sizeof(u8) == 1 && sizeof(s8) == 1, "byte widths");
_Static_assert(sizeof(s16) == 2, "halfword width");
_Static_assert(sizeof(s32) == 4 && sizeof(u32) == 4, "word widths");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk0) == 0x00, "CutsceneInformation unk0");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk2) == 0x02, "CutsceneInformation unk2");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk4) == 0x04, "CutsceneInformation unk4");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk6) == 0x06, "CutsceneInformation unk6");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk7) == 0x07, "CutsceneInformation unk7");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk8) == 0x08, "CutsceneInformation unk8");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk9) == 0x09, "CutsceneInformation unk9");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkA) == 0x0A, "CutsceneInformation unkA");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkB) == 0x0B, "CutsceneInformation unkB");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkC) == 0x0C, "CutsceneInformation unkC");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkD) == 0x0D, "CutsceneInformation unkD");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkE) == 0x0E, "CutsceneInformation unkE");
_Static_assert(__builtin_offsetof(CutsceneInformation, unkF) == 0x0F, "CutsceneInformation unkF");
_Static_assert(__builtin_offsetof(CutsceneInformation, unk10) == 0x10, "CutsceneInformation unk10");
_Static_assert(sizeof(CutsceneInformation) == 0x12, "CutsceneInformation o32 size");

/* @ordinary preamble: the ordinary cutscene mirror, on the full 32-bit command, before any original effect.
   Command 2 publishes the mirror and a skip, then samples available, active, latched aspect and the raw
   widescreen boolean in that lazy order, calling the original set_widescreen(0) only when all hold. Commands
   1/4/5 exchange the mirror to zero; only a previously active mirror requests a skip and, with the raw
   widescreen boolean, the original set_widescreen(1). Every other full word publishes nothing. */
TOOIE_INLINE void tooie_ordinary_cutscene_preamble(u32 command)
{
    switch (command)
    {
    case 2:
        tooie_cutscene_mirror_enter();
        tooie_cutscene_request_skip();
        if ((tooie_cutscene_get_pillarbox_available() != 0) && (tooie_cutscene_get_active() != 0) &&
            (tooie_cutscene_get_latched_aspect() == TOOIE_CUTSCENE_ASPECT_ORIGINAL) &&
            (tooie_get_hud_widescreen_enabled() != 0))
        {
            set_widescreen(0);
        }
        break;
    case 1:
    case 4:
    case 5:
    {
        u32 was_active = tooie_cutscene_mirror_exit();
        if (was_active != 0)
        {
            tooie_cutscene_request_skip();
        }
        if ((was_active != 0) && (tooie_get_hud_widescreen_enabled() != 0))
        {
            set_widescreen(1);
        }
        break;
    }
    default:
        break;
    }
}

/* Original glcut command dispatcher. */
TOOIE_RECOMP_PATCH void func_80800018_glcutDll(u32 command)
{
    tooie_ordinary_cutscene_preamble(command);

    switch (command)
    {
    case 1:
        func_8080000C_glcutDll(0U);
        func_80800000_glcutDll(0U);
        D_801275E8.unkC = 0;
        func_800FE734(0);
        break;
    case 2:
        if ((D_801275E8.unk0 != D_801275E8.unk2) || (func_800DA298(FLAG3_A52_UNK) != 0))
        {
            if (D_801275E8.unkA != 0)
            {
                func_800FE844(2);
                func_800FE734(1);
            }
            if (_gcsectionDll_entrypoint_4(D_801275E8.unk0) != D_8012762C)
            {
                func_800A8230();
            }
            func_800A7990(D_801275E8.unk0, 0, D_801275E8.unk10);
        }
        func_800DA544(FLAG2_641_CUTSCENE_STORAGE_ACTIVE);
        if ((D_801275E8.unkB == 0) && (D_801275E8.unkF == 0))
        {
            func_800C78CC(1);
            D_801275E8.unkF = 1U;
        }
        D_801275E8.unkC = 1;
        break;
    case 3:
        if ((D_801275E8.unk8 == 2) &&
            ((D_801275E8.unk0 != D_801275E8.unk2) || (func_800DA298(FLAG3_A52_UNK) != 0)) &&
            (D_801275E8.unk7 != 0))
        {
            func_80800000_glcutDll(1U);
            func_8080000C_glcutDll(0U);
            func_800D9290();
            func_800D9330(1);
        }
        break;
    case 4:
        if (D_801275E8.unk6 != 0)
        {
            func_800D92F4();
        }
        func_800DA524(FLAG2_641_CUTSCENE_STORAGE_ACTIVE);
        if ((D_801275E8.unkB == 0) && (D_801275E8.unkF != 0))
        {
            func_800C78CC(0);
            D_801275E8.unkF = 0U;
        }
        if (D_801275E8.unkE != 0)
        {
            func_80090708(0);
        }
        func_8080000C_glcutDll(0U);
        D_801275E8.unk4 = 0;
        func_800DA524(FLAG3_A52_UNK);
        break;
    case 5:
        if (D_801275E8.unkA != 0)
        {
            func_800FE844(2);
            func_800FE734(1);
        }
        if (_gcsectionDll_entrypoint_4(D_801275E8.unk2) != D_8012762C)
        {
            func_800A8230();
        }
        func_800A7990(D_801275E8.unk2, 0, D_801275E8.unk10);
        func_800DA524(FLAG2_641_CUTSCENE_STORAGE_ACTIVE);
        if ((D_801275E8.unkB == 0) && (D_801275E8.unkF != 0))
        {
            func_800C78CC(0);
            D_801275E8.unkF = 0U;
        }
        if (D_801275E8.unk6 != 0)
        {
            func_8080000C_glcutDll(1U);
        }
        D_801275E8.unk4 = 0;
        D_801275E8.unkD = 1;
        func_800DA524(FLAG3_A52_UNK);
        break;
    case 6:
        if (D_801275E8.unk9 != 0)
        {
            func_800D92F4();
            func_80800000_glcutDll(0U);
            func_8080000C_glcutDll(0U);
            func_800FE734(0);
        }
        if (D_801275E8.unkC != 0)
        {
            D_801275E8.unkC = 0U;
        }
        if (D_801275E8.unkD != 0)
        {
            D_801275E8.unkD = 0U;
        }
        break;
    }

    D_801275E8.unk8 = (s8)command;
}
