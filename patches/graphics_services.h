#ifndef TOOIE_GRAPHICS_SERVICES_H
#define TOOIE_GRAPHICS_SERVICES_H
/* Guest-only declarations of the native services called by patches/graphics_patches.c.
 * Declarations only: each symbol is a native import bound by root's import ledger/linker
 * contract; nothing here is implemented, stubbed or given an address in guest code.
 * Alias-before-include pattern adapted from BanjoRecomp patches/ultra_extensions.h
 * @ dbd52154bc1e00e56867b1fac94a8f907052f41b. BanjoRecomp licence: maintained LICENSE is
 * byte-identical to pinned BK COPYING (SHA-256
 * 3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986); THIRD_PARTY_NOTICES.md credits BK. */
#if defined(__cplusplus)
#error graphics_services.h is a guest C header; native wrappers keep their own declarations
#endif
#if !defined(mips)
#error graphics_services.h requires the guest MIPS patch path of ultramodern/extensions.h
#endif

/* Existing runtime export osExQueueDisplaylistEvent_recomp: four o32 word arguments a0-a3. */
#define osExQueueDisplaylistEvent osExQueueDisplaylistEvent_recomp
#include "ultramodern/extensions.h"

/* PARSED: the renderer has parsed the list and its referenced data; not GPU completion. */
_Static_assert(OS_EX_DISPLAYLIST_EVENT_PARSED == 1, "runtime PARSED event value");

/* FRAME_OBSERVER_CONTRACT_01 observation services. Observation only: they never wait, submit,
 * arm, commit, select a pool, advance an epoch or write guest game state. */
#include "frame_report.h"
#define tooie_observe_frame_boundary tooie_observe_frame_boundary_recomp

/* Synchronous public value; native code copies it before returning.
 * PreBegin passes a null pointer and produces no sample. */
void tooie_observe_frame_boundary(u32 owner_key, u32 phase, const TooieFrameReport *report);

/* Frame boundary phases. PreBegin produces no sample; Begin/End keep the
 * existing construction points and match the public frame report protocol. */
#define TOOIE_FRAME_PHASE_PRE_BEGIN 0u
#define TOOIE_FRAME_PHASE_BEGIN 1u
#define TOOIE_FRAME_PHASE_END 2u

#endif
