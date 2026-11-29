// The actual report decoder, with authored public guest-word inputs only. Private
// game/patch symbols and layouts are intentionally unavailable to this fixture.
#include "recomp.h"
#include "../src/game/issue_evidence_guest.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {
using baseline::issue_evidence::FrameRecord;
namespace guest=baseline::issue_evidence::guest;
constexpr uint32_t address=0x807FE000u, owner=0x807FD000u;
unsigned checks=0;
void require(bool condition,const char* message) {
    ++checks;
    if (!condition) { std::fprintf(stderr,"FAIL %s\n",message); std::exit(1); }
}
struct Fixture {
    std::vector<uint8_t> ram=std::vector<uint8_t>(16*1024*1024);
    TooieFrameReport sample{};
    Fixture() {
        sample.version=TOOIE_FRAME_REPORT_VERSION; sample.bytes=sizeof(sample);
        sample.owner_key=owner; sample.phase=guest::End;
        sample.valid=FrameRecord::Layout|FrameRecord::Frame;
        sample.epoch=17; sample.map=0x4567; sample.pool_index=1; sample.view=2;
        sample.camera=0x80123450; sample.projection=0x80123460;
        sample.camera_active=1; sample.camera_latch=6; sample.bridge_poisoned=7;
        sample.control_slot=3; sample.requested_period=-3; sample.measured_period=-2;
        sample.live_period=0x12345678; sample.bridge_next_block=0x1234;
        sample.shadow_valid=1; sample.shadow_source_pc=0x800A6D60;
        sample.shadow_seen_epoch=17; sample.shadow_id=18; sample.shadow_group=19;
        sample.shadow_composite=1; sample.shadow_mode_open=1; sample.shadow_fault=1;
        for (unsigned i=0;i<4;++i) sample.shadow_args[i]=30+i;
        sample.shadow_branch_valid=1; sample.shadow_branch_frame=40;
        sample.shadow_cuts=41; sample.shadow_declined=42;
        sample.menu.availability=TOOIE_FRAME_MENU_OBSERVED; sample.menu.sample_phase=guest::End;
        sample.menu.selected=1; sample.menu.layout_version=1;
        // A moved, resized private menu object is metadata, not a native admission condition.
        sample.menu.state_address=0x80ABC000; sample.menu.state_bytes=160; sample.menu.raw_frame=50;
        for (unsigned i=0;i<3;++i) sample.menu.slots[i]={100+i,200+i,300+i,400+i,500+i};
        sample.menu.active={1,2,3,4,5,6,7,8};
    }
    void put(uint32_t at=address) {
        const auto words=std::bit_cast<std::array<uint32_t,sizeof(sample)/4>>(sample);
        uint8_t* rdram=ram.data();
        for (size_t i=0;i<words.size();++i) MEM_W(0,(gpr)(int32_t)(at+uint32_t(i)*4u))=words[i];
    }
    auto read(uint32_t key=owner,uint32_t phase=guest::End,uint32_t at=address) {
        return guest::read_frame(ram.data(),key,phase,at);
    }
};
}
int main() {
    Fixture f; f.put(); const auto before=f.ram;
    const auto r=f.read(); require(bool(r),"valid public report is decoded");
    require(f.ram==before,"decoding never writes guest memory");
    require(r->valid==3 && r->phase==2 && r->epoch==17 && r->map==0x4567 && r->pool_index==1 &&
        r->view==2 && r->camera==0x80123450 && r->projection==0x80123460,"frame coordinates and identity");
    require(r->camera_active==1 && r->camera_latch==6 && r->bridge_poisoned==7 && r->control_slot==3 &&
        r->bridge_next_block==0x1234,"frame diagnostic fields");
    require(r->requested_period==-3 && r->measured_period==-2 && r->live_period==0x12345678,"signed timing words");
    require(r->shadow_valid==1 && r->shadow_source_pc==0x800A6D60 && r->shadow_seen_epoch==17 &&
        r->shadow_id==18 && r->shadow_group==19 && r->shadow_composite==1 && r->shadow_mode_open==1 &&
        r->shadow_fault==1 && r->shadow_args==std::array<uint32_t,4>{30,31,32,33},"all final shadow fields");
    require(r->shadow_branch_valid==1 && r->shadow_branch_frame==40 && r->shadow_cuts==41 &&
        r->shadow_declined==42,"shadow branch diagnostics");
    require(r->menu.availability==2 && r->menu.sample_phase==2 && r->menu.selected==1 &&
        r->menu.layout_version==1 && r->menu.state_address==0x80ABC000 && r->menu.state_bytes==160 &&
        r->menu.raw_frame==50,"menu identity is reported without following its private address or fixing its size");
    for (unsigned i=0;i<3;++i) {
        const auto& s=r->menu.slots[i];
        require(s.owner==100+i && s.frame==200+i && s.draws==300+i && s.fresh==400+i && s.emitted==500+i,
                "all menu slot values");
    }
    const auto& a=r->menu.active;
    require(a.valid==1 && a.slot==2 && a.owner==3 && a.gfx==4 && a.invocation==5 && a.box==6 && a.role==7 && a.cut==8,
            "all menu context values");
    f.sample.map=99; f.put(); require(r->map==0x4567,"sample is copied, not retained guest memory");
    require(!f.read(owner+4),"wrong import owner cannot authenticate another sample");
    for (uint32_t phase:{0u,3u,1u}) require(!f.read(owner,phase),"absent/unknown/mismatched phase is not a sample");
    for (uint32_t at:{0u,0x7FFFFFFCu,address+2u,0x80FFFFFCu,0xFFFFFFFCu})
        require(!f.read(owner,guest::End,at),"bad span is rejected before reading");
    require(!guest::read_frame(nullptr,owner,guest::End,address),"null RDRAM is unavailable");
    for (unsigned test=0;test<8;++test) {
        Fixture bad;
        switch(test) {
        case 0: ++bad.sample.version; break;
        case 1: --bad.sample.bytes; break;
        case 2: bad.sample.valid=4; break;
        case 3: bad.sample.valid=FrameRecord::Frame; break;
        case 4: bad.sample.shadow_valid=2; break;
        case 5: bad.sample.shadow_branch_valid=2; break;
        case 6: bad.sample.menu.sample_phase=1; break;
        case 7: bad.sample.menu.availability=99; break;
        }
        bad.put(); require(!bad.read(),"malformed public envelope is unavailable, not a fabricated frame");
    }
    Fixture begin; begin.sample.phase=guest::Begin; begin.sample.menu.sample_phase=guest::Begin;
    begin.sample.shadow_valid=0; begin.put();
    require(bool(begin.read(owner,guest::Begin)),"Begin remains a real sample with no final shadow claim");
    begin.sample.shadow_valid=1; begin.put();
    require(!begin.read(owner,guest::Begin),"Begin cannot claim final shadow state");
    Fixture partial; partial.sample.valid=FrameRecord::Layout; partial.sample.shadow_valid=0; partial.put();
    require(partial.read()->valid==FrameRecord::Layout,"layout-only and complete construction remain distinct");
    partial.sample.valid=0; partial.sample.menu.availability=TOOIE_FRAME_MENU_UNAVAILABLE; partial.put();
    require(partial.read()->valid==0 && partial.read()->menu.availability==0,"unavailable is not an observed zero");
    f.put(0x81000000u-sizeof(TooieFrameReport));
    require(bool(f.read(owner,guest::End,0x81000000u-sizeof(TooieFrameReport))),"last complete aligned span is accepted");
    std::printf("PASS public guest frame report: %u checks\n",checks);
}
