#ifndef TOOIE_MENU_WITNESS_HPP
#define TOOIE_MENU_WITNESS_HPP
#include <array>
#include <cstdint>
namespace tooie_menu_witness {
// Menu values supplied through the public frame report and copied by value.
// The guest owns its private state layout; this diagnostic representation does not mirror it.
// No counters, live global or native event history.
enum Availability : uint32_t { Unavailable=0, NotSelected=1, Observed=2 };
struct Slot { uint32_t owner{}, frame{}, draws{}, fresh{}, emitted{}; };
struct Context { uint32_t valid{}, slot{}, owner{}, gfx{}, invocation{}, box{}, role{}, cut{}; };
static_assert(sizeof(Slot)==20 && sizeof(Context)==32,"guest menu slot and context word counts");
struct Snapshot {
    // Observed only when the guest producer marks the values available; otherwise unavailable.
    uint32_t availability{};
    // The frame sample's own phase (issue_evidence_guest.hpp FramePhase).
    uint32_t sample_phase{};
    // Guest-reported identity; state_address/state_bytes are values, never a native memory-read contract.
    uint32_t selected{}, layout_version{}, state_address{}, state_bytes{};
    uint32_t raw_frame{};
    std::array<Slot,3> slots{};
    Context active{};
};
}
#endif
