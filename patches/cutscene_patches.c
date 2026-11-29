/*
 * Banjo-Tooie recompilation: complete glcut command and intro-ticker caller
 * providers for the explicit TOOIE_BASELINE_HOST=1 route.
 *
 * Provenance: the three operation bodies below are the complete public
 * decompilation functions at revision 7f7beddac98802b2a9002eeb2fdaf06b0f219890:
 *   src/overlays/gl/cutDll.c        func_80800018_glcutDll
 *     sha256 f8e7f64553648bdabd57c16a138dd1d9fdb597d0736d1bce72809d16aa50431c
 *   src/overlays/ch/intro/ticker.c  func_808005AC_chintroticker
 *     sha256 2e2f772054da15f8f00d4a6fa84199887c04ecf7faa21c710b8c7e3d9446c241
 *   src/overlays/ch/intro/ticker.c  func_808003BC_chintroticker
 *     sha256 a1e7af6b6d6148bdb2a05255187282d9cfd94db8c4b24800eb933f2ba1c552cc
 *
 * The only changes from those bodies are these two kinds. First, local
 * variables and the two fields of the file-local table view are renamed for
 * readability. Second, the bodies add exactly three @recomp notifications into
 * the existing guest policy owned by
 * patches/minimum_cutscene.c.
 * That file alone owns the cutscene/ticker state, eligibility, settings
 * sampling and widescreen application. No original data, table contents or
 * other original functions are defined or copied here; every original symbol
 * below is an ordinary external reference.
 */
#if !defined(TOOIE_BASELINE_HOST) || (TOOIE_BASELINE_HOST != 0 && TOOIE_BASELINE_HOST != 1)
#error Explicit boolean TOOIE_BASELINE_HOST selection required
#endif
#if !TOOIE_BASELINE_HOST
#error cutscene_patches.c provides the TOOIE_BASELINE_HOST=1 route only; it must not be selected for another profile
#endif

#include "common.h"
#include "gl/cutDll.h"
#include "gc/sectionDll.h"
#include "core1/1E2D890.h"

/* Ordinary original-function provider: forced patch section, never inlined. */
#define CUTSCENE_PATCH __attribute__((section(".recomp_force_patch"), noinline))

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

/* File-local view of one original ticker map-trigger entry (ticker.c layout). */
typedef struct
{
    s16 map;    /* compared with the current map */
    s16 target; /* forwarded to func_808004A8_chintroticker */
} IntroTickerEntry;

/* Original data: extern views only, no storage or initializers here. */
extern CutsceneInformation D_801275E8;
extern u8 D_8012762C;
extern IntroTickerEntry D_808008C4_chintroticker[28];

/* Existing guest policy helpers defined in minimum_cutscene.c. */
extern void tooie_baseline_cutscene_command(u32 command);
extern void tooie_baseline_cutscene_ticker_claim(u32 actor);
extern void tooie_baseline_cutscene_ticker_retire(u32 actor);

/* Original glcut overlay helpers (cutDll.c definitions). */
extern void func_80800000_glcutDll(u32 arg0);
extern void func_8080000C_glcutDll(u32 arg0);

/* Original callees that have no supplied public header declaration. */
extern int func_800A8264(void);
extern s32 _gcfrontend_entrypoint_10(void);
extern void _glintrosyncDll_entrypoint_4(f32 arg0);
extern f32 func_800D9004(void);
extern f32 func_800D8FF8(void);
extern void func_808004A8_chintroticker(Actor *actor, s32 target);
extern void func_80800530_chintroticker(s32 actor_address, s32 map);

/* Providers defined in this file. */
void func_808005AC_chintroticker(Actor *actor);
void func_808003BC_chintroticker(s32 actor_address);

/* Narrow width/layout checks for the accesses made below. */
_Static_assert(sizeof(u8) == 1 && sizeof(s8) == 1, "byte widths");
_Static_assert(sizeof(s16) == 2, "halfword width");
_Static_assert(sizeof(s32) == 4 && sizeof(u32) == 4 && sizeof(int) == 4, "word widths");
_Static_assert(sizeof(f32) == 4, "single float width");
_Static_assert(sizeof(Actor *) == sizeof(u32), "guest actor pointer is one o32 word");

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

_Static_assert(__builtin_offsetof(IntroTickerEntry, map) == 0, "IntroTickerEntry map");
_Static_assert(__builtin_offsetof(IntroTickerEntry, target) == 2, "IntroTickerEntry target");
_Static_assert(sizeof(IntroTickerEntry) == 4, "IntroTickerEntry stride");
_Static_assert(sizeof(D_808008C4_chintroticker) == 28 * 4, "ticker trigger table extent");

_Static_assert(__builtin_offsetof(Actor, actorData) == 0x18, "Actor actorData");
_Static_assert(__builtin_offsetof(Actor, actorData) + 4 * sizeof(u32) == 0x28, "ticker float at actor+0x28");
_Static_assert(__builtin_offsetof(Actor, actorData) + 5 * sizeof(u32) == 0x2C, "ticker float at actor+0x2C");
_Static_assert(__builtin_offsetof(Actor, unk78) == 0x78, "Actor classifier byte follows 0x78");

/* Original glcut command dispatcher. */
CUTSCENE_PATCH void func_80800018_glcutDll(u32 command)
{
    /* @recomp Notify the existing guest cutscene policy first, before any
     * original branch, call or store (former native hook at 0x80800018). */
    tooie_baseline_cutscene_command(command);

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

/* Original intro-ticker actor update (descriptor +0x0C). */
CUTSCENE_PATCH void func_808005AC_chintroticker(Actor *actor)
{
    s32 current_map;
    s32 index;

    current_map = func_800EA05C();
    if (func_800DA9E4(0, 0))
    {
        for (index = 0; index < 28; index++)
        {
            if (current_map == D_808008C4_chintroticker[index].map)
            {
                func_808004A8_chintroticker(actor, D_808008C4_chintroticker[index].target);
            }
        }
    }

    /* @recomp Offer this ticker to the existing guest cutscene policy after the
     * original map-trigger loop and immediately before the original classifier
     * read (former native hook before 0x80800614 lbu 0x79(s3)). */
    tooie_baseline_cutscene_ticker_claim((u32)(uintptr_t)actor);

    switch (actor->unk79_4)
    {
    case 1:
        if (func_800DA298(0xD56) && !func_800A8264() && (func_80015FA0(0) == 1))
        {
            _gcfrontend_entrypoint_10();
        }
        break;
    case 2:
    default:
        if (func_80016B30(0, 1) == 1)
        {
            func_80800530_chintroticker((s32)(uintptr_t)actor, current_map);
        }
        break;
    }

    /* Original tail: three separate time queries, stores in original order. */
    _glintrosyncDll_entrypoint_4(func_800D9004());
    ((f32 *)actor->actorData)[4] += func_800D9004(); /* actor+0x28 */
    ((f32 *)actor->actorData)[5] += func_800D8FF8(); /* actor+0x2C */
}

/* Original intro-ticker destruction entry (descriptor +0x28, run once by
 * func_800FF3EC before it sets the actor's once-only flag). The original body
 * is empty; the one-word s32 parameter is the original ABI. */
CUTSCENE_PATCH void func_808003BC_chintroticker(s32 actor_address)
{
    /* @recomp State-only retirement of a matching ticker owner; the guest frame
     * owner applies the restored aspect later (former native hook at 0x808003BC). */
    tooie_baseline_cutscene_ticker_retire((u32)actor_address);
}
