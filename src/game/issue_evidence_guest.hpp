#pragma once
// Decode one synchronous public report value. No private guest symbols, layouts,
// guest calls, retained pointers, or route/admission decisions live here.
#include "issue_evidence.hpp"
#include "../../include/frame_report.h"
#include <bit>
#include <optional>
#include <type_traits>

namespace baseline::issue_evidence::guest {
enum FramePhase : uint32_t { Begin=TOOIE_FRAME_REPORT_BEGIN, End=TOOIE_FRAME_REPORT_END };

inline bool range(uint32_t p, uint32_t bytes) noexcept {
    return p>=0x80000000u && uint64_t(p)+bytes<=0x81000000ull && !(p&3u);
}
inline std::optional<FrameRecord> read_frame(uint8_t* rdram, uint32_t owner_key,
                                           uint32_t phase, uint32_t report_address) noexcept {
    if ((phase!=Begin && phase!=End) || !rdram || !range(report_address,sizeof(TooieFrameReport)))
        return std::nullopt;
    static_assert(std::is_trivially_copyable_v<TooieFrameReport> && alignof(TooieFrameReport)==4);
    std::array<uint32_t,sizeof(TooieFrameReport)/4> words{};
    for (size_t i=0;i<words.size();++i)
        words[i]=uint32_t(MEM_W(0,(gpr)(int32_t)(report_address+uint32_t(i)*4u)));
    const auto sample=std::bit_cast<TooieFrameReport>(words);
    if (sample.version!=TOOIE_FRAME_REPORT_VERSION || sample.bytes!=sizeof(sample) ||
        sample.owner_key!=owner_key || sample.phase!=phase ||
        (sample.valid&~uint32_t(FrameRecord::Layout|FrameRecord::Frame)) ||
        ((sample.valid&FrameRecord::Frame) && !(sample.valid&FrameRecord::Layout)) ||
        sample.shadow_valid>1u || sample.shadow_branch_valid>1u ||
        (sample.shadow_valid && (phase!=End || !(sample.valid&FrameRecord::Frame))) ||
        sample.menu.sample_phase!=phase || sample.menu.selected>1u ||
        (sample.menu.availability!=TOOIE_FRAME_MENU_UNAVAILABLE &&
         sample.menu.availability!=TOOIE_FRAME_MENU_OBSERVED))
        return std::nullopt;

    FrameRecord out{};
    out.phase=sample.phase;
    out.epoch=sample.epoch;
    out.map=sample.map;
    out.pool_index=sample.pool_index;
    out.view=sample.view;
    out.camera=sample.camera;
    out.projection=sample.projection;
    out.camera_active=sample.camera_active;
    out.camera_latch=sample.camera_latch;
    out.bridge_poisoned=sample.bridge_poisoned;
    out.control_slot=sample.control_slot;
    out.requested_period=sample.requested_period;
    out.measured_period=sample.measured_period;
    out.live_period=sample.live_period;
    out.valid=sample.valid;
    out.bridge_next_block=sample.bridge_next_block;
    out.shadow_valid=sample.shadow_valid;
    out.shadow_source_pc=sample.shadow_source_pc;
    out.shadow_seen_epoch=sample.shadow_seen_epoch;
    out.shadow_id=sample.shadow_id;
    out.shadow_group=sample.shadow_group;
    out.shadow_composite=sample.shadow_composite;
    out.shadow_mode_open=sample.shadow_mode_open;
    out.shadow_fault=sample.shadow_fault;
    for (size_t i=0;i<out.shadow_args.size();++i) out.shadow_args[i]=sample.shadow_args[i];
    out.shadow_branch_valid=sample.shadow_branch_valid;
    out.shadow_branch_frame=sample.shadow_branch_frame;
    out.shadow_cuts=sample.shadow_cuts;
    out.shadow_declined=sample.shadow_declined;
    out.menu.availability=sample.menu.availability;
    out.menu.sample_phase=sample.menu.sample_phase;
    out.menu.selected=sample.menu.selected;
    out.menu.layout_version=sample.menu.layout_version;
    out.menu.state_address=sample.menu.state_address;
    out.menu.state_bytes=sample.menu.state_bytes;
    out.menu.raw_frame=sample.menu.raw_frame;
    for (size_t i=0;i<out.menu.slots.size();++i) {
        const auto& s=sample.menu.slots[i];
        out.menu.slots[i]={s.owner,s.frame,s.draws,s.fresh,s.emitted};
    }
    const auto& a=sample.menu.active;
    out.menu.active={a.valid,a.slot,a.owner,a.gfx,a.invocation,a.box,a.role,a.cut};
    return out;
}

inline void record_frame(uint8_t* rdram, uint32_t owner_key, uint32_t phase,
                         uint32_t report_address) noexcept {
    if (const auto sample=read_frame(rdram,owner_key,phase,report_address)) record(*sample);
}
} // namespace baseline::issue_evidence::guest
