// Synthetic observation contract test, not evidence of a live guest challenge.
#include "si_adapter.hpp"
#include "ultramodern/ultramodern.hpp"
#include <algorithm>
#include <cstring>
#include <string>
#include <cstdio>
#include <stdexcept>
#include <vector>

static std::vector<tooie::si::Observation> observations;
static unsigned completion_calls=0;
static bool fail_completion=false, fail_observer=false;
static void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
static void observe(const tooie::si::Observation& observation){
    if(fail_observer)throw std::runtime_error("synthetic observer failure");
    observations.push_back(observation);
}
namespace ultramodern {
void send_si_message(){++completion_calls;if(fail_completion)throw std::runtime_error("synthetic completion failure");}
}
// One-slot non-blocking double of the guest access queue: receive on empty throws "would block" (entry to the blocking
// receive, not scheduler blocking).
static int32_t queue_address=0;static unsigned queue_valid=0,queue_creates=0,queue_sends=0,queue_recvs=0;
extern "C" void osCreateMesgQueue(uint8_t*,PTR(OSMesgQueue) mq,PTR(OSMesg) buffer,s32 count){
    require(mq==int32_t(0x80081218u)&&buffer==int32_t(0x80081210u)&&count==1,"access queue shape");
    queue_address=mq;queue_valid=0;++queue_creates;}
extern "C" s32 osSendMesg(uint8_t*,PTR(OSMesgQueue) mq,OSMesg,s32 flag){
    require(queue_creates&&mq==queue_address&&flag==OS_MESG_NOBLOCK,"access queue send");
    ++queue_sends;if(queue_valid)return -1;queue_valid=1;return 0;}
extern "C" s32 osRecvMesg(uint8_t*,PTR(OSMesgQueue) mq,PTR(OSMesg) msg,s32 flag){
    require(queue_creates&&mq==queue_address&&flag==OS_MESG_BLOCK&&msg==NULLPTR,"access queue receive");
    ++queue_recvs;if(!queue_valid)throw std::runtime_error("would block");queue_valid=0;return 0;}
int main(){try{
    using namespace tooie::si;
    std::vector<uint8_t> ram(0x81220,0xa5); // holds 0x800414A0 and the 0x80081218 queue (MEM_W, recomp.h:95-96)
    constexpr uint32_t address=0xA0000100u;
    std::array<uint8_t,64> payload{};payload.fill(0xff);payload[46]=payload[47]=15;payload[63]=2;
    Challenge challenge{};for(unsigned i=0;i<15;++i)payload[48+i]=challenge[i]=uint8_t(i*13+7);
    for(unsigned i=0;i<64;++i)ram[(0x100+i)^3]=payload[i];
    const auto source=ram;
    recomp_context ctx{};ctx.r4=1;ctx.r5=address;ctx.r31=0x8001e100;ctx.r29=0x8007ff00;ctx.r2=99;
    reset(ram.size());configure_observer(observe);
    tooie_si_raw_start_dma(ram.data(),&ctx);
    require(ram==source && ctx.r2==0,"write semantics changed");
    require(completion_calls==1 && observations.size()==3,"write completion/events count");
    for(unsigned i=0;i<3;++i){
        const auto& o=observations[i];
        require(o.transfer_id==1 && o.challenge_id==1 && o.direction==1 && o.guest_address==address && o.physical_address==0x100,"write identity mismatch");
        require(o.challenge==challenge && o.payload==payload && o.ra==0x8001e100 && o.sp==0x8007ff00,"original challenge/payload/context lost");
    }
    require(observations[0].phase==Phase::DmaTransferred && observations[1].phase==Phase::CompletionCall && observations[2].phase==Phase::CompletionReturned,"phase ordering");
    ctx.r4=0;std::fill(ram.begin()+0x100,ram.begin()+0x140,0xcc);
    tooie_si_raw_start_dma(ram.data(),&ctx);
    const auto expected=cic6105_response(challenge);
    for(unsigned i=0;i<15;++i)payload[48+i]=expected[i];payload[46]=payload[47]=payload[63]=0;
    for(unsigned i=0;i<64;++i)require(ram[(0x100+i)^3]==payload[i],"read response mismatch");
    require(observations.size()==6 && completion_calls==2,"read event count");
    require(observations[3].transfer_id==2 && observations[3].challenge_id==1 && observations[3].direction==0 && observations[3].payload==payload && observations[3].challenge==challenge,"read lost original challenge or actual payload");
    tooie_si_raw_start_dma(ram.data(),&ctx);
    require(observations[6].challenge_id==1 && observations[6].payload==payload,"repeat read observation changed device state");
    // Rejection must produce neither committed-transfer events nor completion.
    auto count=observations.size();auto calls=completion_calls;ctx.r4=7;ctx.r2=99;
    bool rejected=false;try{tooie_si_raw_start_dma(ram.data(),&ctx);}catch(const std::runtime_error&){rejected=true;}
    require(rejected && observations.size()==count && completion_calls==calls && ctx.r2==99,"invalid transfer fabricated completion");
    ctx.r4=0;fail_completion=true;rejected=false;
    try{tooie_si_raw_start_dma(ram.data(),&ctx);}catch(const std::runtime_error&){rejected=true;}
    require(rejected && observations.back().phase==Phase::CompletionThrew && observations.size()==count+3,"failed completion reported returned");
    fail_completion=false;fail_observer=true;calls=completion_calls;
    tooie_si_raw_start_dma(ram.data(),&ctx);
    require(completion_calls==calls+1 && observer_failures()==3,"observer failure changed completion or was not counted");
    fail_observer=false;configure_observer(nullptr);count=observations.size();calls=completion_calls;
    tooie_si_raw_start_dma(ram.data(),&ctx);
    require(observations.size()==count && completion_calls==calls+1,"disabled observer changed completion");
    reset(ram.size());require(observer_failures()==0,"reset did not clear observation failure count");
    const auto message=[&](void(*call)(uint8_t*,recomp_context*))->std::string{
        try{call(ram.data(),&ctx);}catch(const std::runtime_error&e){return e.what();}return "";};
    // After reset, READ before any WRITE: rejected, no completion, r2 unchanged.
    calls=completion_calls;ctx.r4=0;ctx.r2=99;
    require(message(tooie_si_raw_start_dma)=="SI: read before a supported PIF transaction"&&completion_calls==calls&&ctx.r2==99,"read before write");
    // WRITE whose completion throws stays committed: the next READ returns that challenge's response.
    Challenge second{};for(unsigned i=0;i<15;++i)second[i]=uint8_t(i*29+3);
    payload.fill(0xff);payload[46]=payload[47]=15;payload[63]=2;for(unsigned i=0;i<15;++i)payload[48+i]=second[i];
    for(unsigned i=0;i<64;++i)ram[(0x100+i)^3]=payload[i];
    ctx.r4=1;ctx.r2=99;fail_completion=true;
    require(message(tooie_si_raw_start_dma)=="synthetic completion failure"&&ctx.r2==0&&completion_calls==calls+1,"completion throw after commit");
    fail_completion=false;ctx.r4=0;std::fill(ram.begin()+0x100,ram.begin()+0x140,0xcc);
    tooie_si_raw_start_dma(ram.data(),&ctx);
    const auto second_response=cic6105_response(second);
    for(unsigned i=0;i<15;++i)payload[48+i]=second_response[i];payload[46]=payload[47]=payload[63]=0;
    for(unsigned i=0;i<64;++i)require(ram[(0x100+i)^3]==payload[i],"committed write lost after its completion threw");
    // Access protocol; the guest access word and queue double are reset between independent cases.
    const auto reset_access=[&]{const int32_t zero=0;std::memcpy(ram.data()+0x414A0,&zero,4);
        queue_address=0;queue_valid=queue_creates=queue_sends=queue_recvs=0;};
    const auto access_word=[&]{int32_t v;std::memcpy(&v,ram.data()+0x414A0,4);return v;};
    reset_access();tooie_si_get_access(ram.data(),&ctx);
    require(access_word()==1&&queue_creates==1&&queue_sends==1&&queue_recvs==1&&queue_valid==0,"first get initialises once and acquires");
    tooie_si_rel_access(ram.data(),&ctx);require(queue_valid==1&&queue_sends==2,"release returns the token");
    tooie_si_get_access(ram.data(),&ctx);require(queue_creates==1&&queue_valid==0,"second get after release does not reinitialise");
    require(message(tooie_si_get_access)=="would block"&&queue_creates==1,"get without release reaches the blocking receive");
    reset_access();tooie_si_get_access(ram.data(),&ctx);tooie_si_rel_access(ram.data(),&ctx);
    require(message(tooie_si_rel_access)=="SI: access queue release failed","release on a full queue fails");
    std::puts("PASS synthetic SI observations: exact original challenge/write/read payloads, correlated phases, repeated read, rejected transfer, completion failure, observer failure, default-off behavior, read-before-write, committed write after completion failure, access get/release/blocking/release-on-full");
    return 0;
}catch(const std::exception&e){std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}}
