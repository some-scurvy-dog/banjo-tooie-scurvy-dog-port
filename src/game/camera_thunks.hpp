#pragma once
// Mechanical guest ABI marshalling only. Guest leaves own all camera policy.
#if BASELINE_CAMERA_IDENTITY
// Guest code has already established that an emitted push cannot be closed.
extern "C" void tooie_bridge_required_stop(uint8_t*, recomp_context* ctx) {
    switch (uint32_t(ctx->r4)) {
    case 1: rejected_body("Honey guest paid-close ownership tripwire");
    case 2: rejected_body("Actor palette guest paid-close ownership tripwire");
    case 3: rejected_body("Shadow guest paid-mode ownership tripwire");
    case 7: rejected_body("PRE background paid scope cannot close on its list");
    default: rejected_body("Bridge guest paid-close ownership tripwire");
    }
}
#include "guest_selection.h"
#ifdef BASELINE_PLAYER
#include "issue_evidence_guest.hpp"
#endif
// The BK composition joins only with the selected shadow owner (its BK shadow helpers and attachment rows).
#if !TOOIE_SHADOW_SELECTED
#error "L06b-1a: the BK image requires the selected shadow owner"
#endif
#endif
