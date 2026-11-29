/* Guest data effects of the retained libultra initialize.c (J, FINALROM data
   subset only), with distinct boot and core1 linked storage. Native-runtime
   adaptations are @recomp: CU1 enable, PIF/AI MMIO, PI timing-register reads,
   cache/TLB maintenance and the Cause-IP5 hang are deliberately omitted. No full
   console or FCSR equivalence is claimed.
   TOOIE_BOOT_INITIALIZER_ONLY and TOOIE_CORE1_INITIALIZER_ONLY are compile
   selection flags only: either one emits its single entry, neither emits both. */
#if defined(TOOIE_BOOT_INITIALIZER_ONLY) && defined(TOOIE_CORE1_INITIALIZER_ONLY)
#error "TOOIE_BOOT_INITIALIZER_ONLY and TOOIE_CORE1_INITIALIZER_ONLY are mutually exclusive"
#endif
#include <ultra64.h>
#include <PR/R4300.h>
#define TOOIE_RECOMP_PATCH __attribute__((section(".recomp_patch")))

extern u32 boot___osFinalrom;
extern u64 boot_osClockRate;
extern s32 boot_osViClock;
extern OSPiHandle boot___Dom1SpeedParam, boot___Dom2SpeedParam;
extern u8 boot___osExceptionPreamble[16];
extern u32 __osFinalrom;
extern u64 osClockRate;
extern s32 osViClock;
extern OSPiHandle __Dom1SpeedParam, __Dom2SpeedParam;
extern u8 __osExceptionPreamble[16];
extern u32 boot___osSetFpcCsr(u32);

_Static_assert(sizeof(void*) == 4 && sizeof(long) == 4 && sizeof(u64) == 8,
               "initializer patch requires guest o32 types");
_Static_assert(sizeof(OSPiHandle) == 0x74 && __builtin_offsetof(OSPiHandle, type) == 4,
               "original PI handle layout changed");
_Static_assert(UT_VEC == 0x80000000 && XUT_VEC == 0x80000080 &&
               ECC_VEC == 0x80000100 && E_VEC == 0x80000180,
               "original exception destinations changed");

#ifndef TOOIE_CORE1_INITIALIZER_ONLY
TOOIE_RECOMP_PATCH void boot_osInitialize(void) {
    u32 vector, offset;
    boot___osFinalrom = TRUE;
    // @recomp Native FP has no CU1 gate. Restore the guest FP helper: recompiled
    // COP1 CS models rounding only (FS/EV are not simulated); this requests FE_TONEAREST.
    boot___osSetFpcCsr(FPCSR_FS | FPCSR_EV);
    for (vector = UT_VEC; vector <= E_VEC; vector += 0x80) {
        for (offset = 0; offset < 16; ++offset) {
            ((u8*)vector)[offset] = boot___osExceptionPreamble[offset];
        }
    }
    boot_osClockRate = boot_osClockRate * (u64)3 / (u64)4;
    if (osResetType == 0) {
        for (offset = 0; offset < OS_APP_NMI_BUFSIZE; ++offset) {
            ((u8*)osAppNMIBuffer)[offset] = 0;
        }
    }
    if (osTvType == OS_TV_PAL) {
        boot_osViClock = VI_PAL_CLOCK;
    } else if (osTvType == OS_TV_MPAL) {
        boot_osViClock = VI_MPAL_CLOCK;
    } else {
        boot_osViClock = VI_NTSC_CLOCK;
    }
    // @recomp Type sentinels only: the unsampled PI timing fields are not proven
    // unreachable in retained guest EPI readers.
    boot___Dom1SpeedParam.type = DEVICE_TYPE_INIT;
    boot___Dom2SpeedParam.type = DEVICE_TYPE_INIT;
}
#endif /* !TOOIE_CORE1_INITIALIZER_ONLY */

#ifndef TOOIE_BOOT_INITIALIZER_ONLY
TOOIE_RECOMP_PATCH void tooie_core1_osInitialize(void) {
    u32 vector, offset;
    __osFinalrom = TRUE;
    // @recomp Deliberately the actual boot guest FP helper (rounding only), not the
    // unprefixed native FCSR no-op or a synthetic FS/EV shadow.
    boot___osSetFpcCsr(FPCSR_FS | FPCSR_EV);
    for (vector = UT_VEC; vector <= E_VEC; vector += 0x80) {
        for (offset = 0; offset < 16; ++offset) {
            ((u8*)vector)[offset] = __osExceptionPreamble[offset];
        }
    }
    osClockRate = osClockRate * (u64)3 / (u64)4;
    if (osResetType == 0) {
        for (offset = 0; offset < OS_APP_NMI_BUFSIZE; ++offset) {
            ((u8*)osAppNMIBuffer)[offset] = 0;
        }
    }
    if (osTvType == OS_TV_PAL) {
        osViClock = VI_PAL_CLOCK;
    } else if (osTvType == OS_TV_MPAL) {
        osViClock = VI_MPAL_CLOCK;
    } else {
        osViClock = VI_NTSC_CLOCK;
    }
    // @recomp Type sentinels only, as in boot_osInitialize.
    __Dom1SpeedParam.type = DEVICE_TYPE_INIT;
    __Dom2SpeedParam.type = DEVICE_TYPE_INIT;
}
#endif /* !TOOIE_BOOT_INITIALIZER_ONLY */
