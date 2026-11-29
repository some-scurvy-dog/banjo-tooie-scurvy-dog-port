// First-person operation fixture: actual translated MIPS candidate functions, including the
// whole player update func_800991B0, versus the fourteen pinned base-raw originals
// (tests/prepare_first_person_fixture.py).
// Helpers below observe boundaries as controlled doubles; this is not gameplay,
// aiming-feel, player acceptance or a complete stack-depth proof.
#include "recomp.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "fixture_functions.h"
#include "fixture_facts.h"
#include "fixture_original_sections.h"
#include "candidate_fixture.inc"
#include "original_fixture.inc"

static int32_t original_section_storage[FPS_ORIGINAL_SECTION_COUNT]{};
int32_t* section_addresses=original_section_storage;

namespace {
constexpr uint32_t PLAYER=0x80220000, STATE=0x80221000;
// Player update func_800991B0: two 8-byte PlayerState+0xB8 deferred-call records.
constexpr uint32_t DEFER=0x80224000, DEFER_RETARGET=0x80224010;
constexpr uint32_t STICK=0x80222000, FPS=0x80223000, CURSOR=0x80225000, STACK=0x80818000;
constexpr size_t RAM=16*1024*1024;
// Maintained selected-image layout precondition: the linked capture slot and
// literals must lie in fixture RAM and must not alias the harness's fixed guest
// records, stack window or original ramp words. No behavioral assertion changes.
constexpr bool disjoint(uint32_t a,uint32_t a_size,uint32_t b,uint32_t b_size){return uint64_t(a)+a_size<=b||uint64_t(b)+b_size<=a;}
constexpr bool clear_of_harness(uint32_t address,uint32_t size){
 if((address&0x1FFFFFFFu)+uint64_t(size)>RAM)return false;
 if(!disjoint(address,size,PLAYER,CURSOR+8-PLAYER)||!disjoint(address,size,STACK-512,512+16))return false;
 for(uint32_t ramp:fps_ramp_addresses)if(!disjoint(address,size,ramp,4))return false;
 return true;
}
// struct ModernFpsScope (first_person_patches.c "ephemeral sample layout"): sampled +0, active_owner +4, stick +8, packet
// +12, pending +20, state +24. Those fields are read below and bound the write allowance; a larger measured object never
// widens it.
constexpr uint32_t SCOPE_VIEW=28;
static_assert(FPS_SLOT_BYTES>=SCOPE_VIEW && sizeof(fps_slot_initial)==FPS_SLOT_BYTES,"measured capture slot covers its typed view");
// The owner's whole linked .data contribution (scope plus any private initialized state) holds the scope and is loaded
// at its linked position; only the scope view stays writable (memory_check).
static_assert(sizeof(fps_data_initial)==FPS_DATA_BYTES && FPS_DATA_ADDRESS<=FPS_SLOT &&
 uint64_t(FPS_SLOT)+FPS_SLOT_BYTES<=uint64_t(FPS_DATA_ADDRESS)+FPS_DATA_BYTES &&
 clear_of_harness(FPS_DATA_ADDRESS,FPS_DATA_BYTES) &&
 disjoint(FPS_DATA_ADDRESS,FPS_DATA_BYTES,FPS_LITERAL_ADDRESS,uint32_t(sizeof(fps_literal_bytes))),"linked owner data covers the scope, clear of the fixture layout");
static_assert(clear_of_harness(FPS_SLOT,FPS_SLOT_BYTES)&&clear_of_harness(FPS_LITERAL_ADDRESS,uint32_t(sizeof(fps_literal_bytes)))&&
 disjoint(FPS_SLOT,FPS_SLOT_BYTES,FPS_LITERAL_ADDRESS,uint32_t(sizeof(fps_literal_bytes))),"linked slot/literals alias the fixture layout");
std::vector<uint8_t> memory(RAM);
uint8_t* rdram=memory.data();
struct Event {std::string name;std::array<uint32_t,4> args;bool operator==(const Event&)const=default;};
std::vector<Event> trace;
bool candidate=true, swap_words=false, permission=true, automatic_pitch=false;
uint32_t native_sample=0,native_policy=0,port=0,map=1,playback=0,c_buttons=0;
float pitch_delta=0,offset=3.0f;
unsigned calls=0,off_cases=0,on_cases=0,gate_cases=0,native_queries=0;
uint32_t last_float_return=0;
void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
gpr guest(uint32_t value){return S32(value);}
uint32_t word(uint32_t address){return uint32_t(MEM_W(0,guest(address)));}
void word(uint32_t address,uint32_t value){MEM_W(0,guest(address))=value;}
float value(uint32_t address){return std::bit_cast<float>(word(address));}
void value(uint32_t address,float number){word(address,std::bit_cast<uint32_t>(number));}
void byte(uint32_t address,uint8_t number){MEM_BU(0,guest(address))=number;}
uint32_t bits(float number){return std::bit_cast<uint32_t>(number);}
void near(float actual,float expected,const char* why){require(std::abs(actual-expected)<.00001f,why);}
void note(const char* name,uint32_t a=0,uint32_t b=0,uint32_t c=0,uint32_t d=0){trace.push_back({name,{a,b,c,d}});}
void clobber(recomp_context* context){
 context->r1=0x101;context->r2=0x102;context->r3=0x103;
 context->r4=0x104;context->r5=0x105;context->r6=0x106;context->r7=0x107;
 context->r8=0x108;context->r9=0x109;context->r10=0x10A;context->r11=0x10B;
 context->r12=0x10C;context->r13=0x10D;context->r14=0x10E;context->r15=0x10F;
 context->r24=0x118;context->r25=0x119;
 context->f0.u64=context->f2.u64=context->f4.u64=context->f6.u64=context->f8.u64=0xABCDEF;
 context->f10.u64=context->f12.u64=context->f14.u64=context->f16.u64=context->f18.u64=0xFEDCBA;
}
constexpr std::array<gpr recomp_context::*,12> saved{
 &recomp_context::r16,&recomp_context::r17,&recomp_context::r18,&recomp_context::r19,
 &recomp_context::r20,&recomp_context::r21,&recomp_context::r22,&recomp_context::r23,
 &recomp_context::r28,&recomp_context::r29,&recomp_context::r30,&recomp_context::r31};
constexpr std::array<fpr recomp_context::*,12> fsaved{
 &recomp_context::f20,&recomp_context::f21,&recomp_context::f22,&recomp_context::f23,
 &recomp_context::f24,&recomp_context::f25,&recomp_context::f26,&recomp_context::f27,
 &recomp_context::f28,&recomp_context::f29,&recomp_context::f30,&recomp_context::f31};
recomp_context seed(uint32_t self=PLAYER,uint32_t argument=0,unsigned fr=0){
 recomp_context context{};unsigned index=0;
 for(auto reg:saved)context.*reg=guest(0x81230000+4*index++);
 index=0;for(auto reg:fsaved)(context.*reg).u64=0xCAFE123400000000ull+index++;
 context.r4=guest(self);context.r5=guest(argument);context.r29=guest(STACK);context.r31=guest(0x80045678);
 context.status_reg=0xFF01;context.mips3_float_mode=fr;
 context.f_odd=fr?&context.f1.u32l:&context.f0.u32h;
 return context;
}
void repair_float_pointer(recomp_context& context){context.f_odd=context.mips3_float_mode?&context.f1.u32l:&context.f0.u32h;}
void memory_check(const std::vector<uint8_t>& before){
 std::vector<std::pair<size_t,size_t>> spans;
 auto allow=[&](uint32_t address,size_t size){size_t start=address&0x1FFFFFFF;require(start+size<=RAM,"allowed range");spans.push_back({start,start+size});};
 allow(STACK-512,512+16);allow(FPS_SLOT,SCOPE_VIEW);allow(FPS+0x11C,0x80);
 // Player update: its deferred-call records and the test callback's repoint of PlayerState+0xB8.
 allow(DEFER,DEFER_RETARGET+8-DEFER);allow(PLAYER+0xB8,4);
 allow(FPS+0xB8,0x18);allow(FPS+0x208,8);allow(CURSOR,8);
 std::sort(spans.begin(),spans.end());size_t cursor=0;
 for(auto [lo,hi]:spans){if(lo>cursor)require(!std::memcmp(memory.data()+cursor,before.data()+cursor,lo-cursor),"guest write outside declared fields/stack/slot");cursor=std::max(cursor,hi);}
 require(!std::memcmp(memory.data()+cursor,before.data()+cursor,RAM-cursor),"guest high write outside declared ranges");
}
uint32_t invoke(recomp_func_t* function,uint32_t argument=0,unsigned fr=0){
 auto context=seed(PLAYER,argument,fr);repair_float_pointer(context);
 const auto before=context;const auto bytes=memory;function(rdram,&context);++calls;
 for(auto reg:saved)require(context.*reg==before.*reg,"callee-saved GPR/SP/RA");
 for(auto reg:fsaved)require((context.*reg).u64==(before.*reg).u64,"callee-saved FPR");
 require(context.f_odd==before.f_odd && context.mips3_float_mode==before.mips3_float_mode && context.status_reg==before.status_reg,"FR/status mapping");
 memory_check(bytes);last_float_return=context.f0.u32l;return uint32_t(context.r2);
}
void reset(uint32_t state=0xCA,int arrangement=0){
 std::fill(memory.begin(),memory.end(),0xCD);
 for(unsigned i=0;i<0x320;++i)byte(FPS+i,0);
 // The owner's first-use state is its current linked .data initializer (the scope and any private state), as the
 // literal pool below is the linked pool.
 for(uint32_t i=0;i<FPS_DATA_BYTES;++i)byte(FPS_DATA_ADDRESS+i,fps_data_initial[i]);
 for(uint32_t i=0;i<FPS_SLOT_BYTES;++i)require(uint8_t(MEM_BU(0,guest(FPS_SLOT+i)))==fps_slot_initial[i],"linked scope initializer inside the owner data");
 for(size_t i=0;i<sizeof(fps_literal_bytes);++i)byte(FPS_LITERAL_ADDRESS+uint32_t(i),fps_literal_bytes[i]);
 word(PLAYER+0x120,STATE);word(STATE+4,state);word(PLAYER+0x128,STICK);word(PLAYER+0x188,FPS);word(PLAYER+0x68,CURSOR);
 for(unsigned i=0;i<0x68;++i)byte(STICK+i,0);
 word(FPS+0xC,uint32_t(arrangement));MEM_H(0,guest(FPS+0x248))=2;
 value(FPS+0xA8,0);word(FPS+0xA8,2);value(FPS+0xB8,163);value(FPS+0xBC,127);
 value(FPS+0x1E8,30);value(FPS+0x1EC,-30);value(FPS+0x1F0,60);value(FPS+0x1F4,35);
 value(FPS+0x1F8,.25f);value(FPS+0x200,.15f);value(FPS+0x1FC,.4f);value(FPS+0x204,.05f);
 std::fill(std::begin(original_section_storage),std::end(original_section_storage),0);
 original_section_storage[FPS_ORIGINAL_SECTION_INDEX]=int32_t(FPS_ORIGINAL_SECTION_BASE);
 for(size_t i=0;i<std::size(fps_ramp_addresses);++i)word(fps_ramp_addresses[i],fps_ramp_words[i]);
 value(CURSOR,163);value(CURSOR+4,127);
 native_sample=0;native_policy=0;port=0;map=1;playback=0;c_buttons=0;
 permission=true;automatic_pitch=false;pitch_delta=0;trace.clear();native_queries=0;
}
void axes(float x,float y){value(STICK+0x54,x);value(STICK+0x58,y);}
void packet(int16_t x,int16_t y,uint32_t sensitivity=100,uint32_t invert=0){
 native_sample=(uint32_t(uint16_t(x))<<16)|uint16_t(y);native_policy=1u|(invert<<1)|(sensitivity<<8);
}
void capture(unsigned fr=0){invoke(tooie_modern_fps_capture,0,fr);}
void common(unsigned fr=0){invoke(candidate?func_80808E78_bsfirstp_candidate:func_80808E78_bsfirstp_original,0,fr);}
// Player update func_800991B0: controlled query results for its original callees, the PlayerState+0xB8
// deferred-call record, and what bakey_update/bastick_update observe of the capture scope.
constexpr uint32_t CALLBACK=0x80123450, CALLBACK_ARGUMENT=0x1234, SENTINEL=0x5A5A5A5Au;
struct UpdateQueries{
 uint32_t map_flag8=0;              // func_800EA068(8); zero sets the original sp24
 uint32_t flag_6b5=1;               // func_800DA298(0x6B5), the original sp20
 uint32_t player_flags=0x20|2|0x10; // func_80091E80 bits asked by the update
 uint32_t abilities=0xFFFFu;        // func_8009AD78 ids, one bit each
 uint32_t flag_8E454=1,cheat4=1,flag_8DAA8=1,flag_8E124=0;
};
UpdateQueries queries;
bool retarget_record=false;
uint32_t key_saw_pending=0,key_saw_sampled=0,stick_saw_pending=0,stick_saw_sampled=0;
unsigned update_cases=0;
void clear_observations(){
 key_saw_pending=key_saw_sampled=stick_saw_pending=stick_saw_sampled=0;native_queries=0;
}
// An admitting first-person player with a pending deferred call; the scope's pending and sampled words hold a
// sentinel so an observer can tell whether the capture has run yet.
void reset_update(uint32_t callback=CALLBACK,uint32_t word158=0){
 reset();packet(0,0);queries=UpdateQueries{};retarget_record=false;clear_observations();
 word(FPS_SLOT,SENTINEL);word(FPS_SLOT+20,SENTINEL);
 word(PLAYER+0xB8,DEFER);word(DEFER,callback);word(DEFER+4,CALLBACK_ARGUMENT);
 word(DEFER_RETARGET,CALLBACK);word(DEFER_RETARGET+4,0);
 word(PLAYER+0x158,word158);
}
// Runs the pinned original and then the actual translated candidate from identical memory; their traces must be
// equal. Leaves the candidate's trace, memory and observations.
void compare_update(unsigned fr,const char* why){
 const auto initial=memory;
 trace.clear();clear_observations();invoke(func_800991B0_original,0,fr);
 const auto original=trace;
 memory=initial;rdram=memory.data();
 trace.clear();clear_observations();invoke(func_800991B0_candidate,0,fr);
 require(trace==original,why);++update_cases;
}
size_t count(const char* name){return size_t(std::count_if(trace.begin(),trace.end(),[&](const Event& e){return e.name==name;}));}
const Event& first(const char* name){
 auto found=std::find_if(trace.begin(),trace.end(),[&](const Event& e){return e.name==name;});
 require(found!=trace.end(),name);return *found;
}
std::vector<std::string> trace_names(){std::vector<std::string> names;for(const auto& e:trace)names.push_back(e.name);return names;}
// A7 src/core2/1E72180.c:279-410 call order with every predicate admitted, +0x158 zero and a pending
// deferred call. The capture provider's own queries are not traced, so original and candidate traces compare.
const std::vector<std::string> a7_admitted_order={
 "func_800EA068","func_800DA298","func_80091E80","func_80092AB0","func_80099970","func_8009CF04",
 "bastatetimerlist_update","func_800A0DDC","bakey_update","bastick_update","bainput_update","func_8009AD78",
 "_baduo_entrypoint_13","func_8009E83C","func_80091E80","func_8008E454","func_8009B590","func_8009AD78",
 "_batranslate_entrypoint_4","func_8009C25C","func_8009561C","func_80095C94","func_80091E80","func_8009BF34",
 "baroll_update","func_8009D088","func_80091110","func_80091E80","baanim_update","func_800A2060","func_800987CC",
 "func_8009AD78","func_80090A4C","func_800951F4","func_8009AD78","_badust_entrypoint_13","func_8009C08C",
 "func_8008E6F0","func_8009AD78","_bahold_entrypoint_3","func_800A10A0","func_8009BDE4","func_800A3A80",
 "func_800A4B08","func_80094864","func_8009AD78","_bacough_entrypoint_5","func_8009AD78",
 "_baeggcursor_entrypoint_11","func_8009AD78","_bainvisible_entrypoint_6","func_8009AD78","_bamum_entrypoint_3",
 "func_8009AD78","_bafpctrl_entrypoint_15","func_8009AD78","_basquash_entrypoint_4","func_8009AD78",
 "_bashoes_entrypoint_13","func_80093448","func_800A2534","func_800D3E40","func_8008DAA8","func_8008E124",
 "func_800A18E8","func_80091F30","deferred_callback","func_800989E4"};
std::vector<uint8_t> observed_fields(){
 std::vector<uint8_t> result;
 for(auto [base,size]:std::array<std::pair<uint32_t,unsigned>,5>{{{FPS+0x11C,0x80},{FPS+0xB8,0x18},{FPS+0x208,8},{CURSOR,8},{FPS+0x248,2}}})
  for(unsigned i=0;i<size;++i)result.push_back(MEM_BU(i,guest(base)));
 return result;
}
void compare_off(recomp_func_t* original,recomp_func_t* replacement,uint32_t argument,int arrangement,int redirect,unsigned fr){
 reset(0xCA,arrangement);axes(.5f,-.25f);c_buttons=(1u<<0xA)|(1u<<0xC);
 word(FPS+0x118,uint32_t(redirect));word(FPS+0x10,uint32_t(redirect));value(FPS+0x184,-.3f);
 if(original==func_808099B4_bsfirstp_original)MEM_H(0,guest(FPS+0x248))=argument;
 if(original==func_808069FC_bsfirstp_original)word(FPS+0xA8,argument);
 word(FPS+0x18C,1);value(FPS+0x188,2);value(FPS+0x20C,12);
 auto initial=memory;candidate=false;invoke(original,argument,fr);auto original_float=last_float_return;auto events=trace;auto fields=observed_fields();
 memory=initial;rdram=memory.data();trace.clear();candidate=true;invoke(replacement,argument,fr);
 require(trace==events,"OFF original call order/argument parity");require(observed_fields()==fields,"OFF original output field parity");
 if(original==func_808069FC_bsfirstp_original || original==func_80806928_bsfirstp_original) {
  require(last_float_return==original_float,"OFF original f32 return bits exact");
 }
 ++off_cases;
}
bool has(const char* name){return std::any_of(trace.begin(),trace.end(),[&](const Event& e){return e.name==name;});}
}

extern "C" void tooie_baseline_first_person_aim(uint8_t*,recomp_context* context){
 ++native_queries;clobber(context);
 context->r2=guest(swap_words?native_policy:native_sample);context->r3=guest(swap_words?native_sample:native_policy);
}
extern "C" void func_800EA05C(uint8_t*,recomp_context* c){clobber(c);c->r2=map;}
extern "C" void func_800A9CAC(uint8_t*,recomp_context* c){clobber(c);c->r2=playback;}
extern "C" void bakey_getControllerIndex(uint8_t*,recomp_context* c){clobber(c);c->r2=port;}
// The capture provider asks bit 0x40 (untraced, so original and candidate update traces compare); the player
// update asks 0x20, 2 and 0x10. Any other bit is a failure.
extern "C" void func_80091E80(uint8_t*,recomp_context* c){
 uint32_t bit=uint32_t(c->r5);
 if(bit==0x40){clobber(c);c->r2=permission;return;}
 require(bit==0x20||bit==2||bit==0x10,"player update permission bit");
 note("func_80091E80",uint32_t(c->r4),bit);clobber(c);c->r2=bool(queries.player_flags&bit);
}
extern "C" void bakey_held(uint8_t*,recomp_context* c){auto button=uint32_t(c->r5);clobber(c);c->r2=bool(c_buttons&(1u<<button));}
extern "C" void mlAbsF(uint8_t*,recomp_context* c){float result=std::abs(c->f12.fl);clobber(c);c->f0.fl=result;}
extern "C" void bastick_getX(uint8_t* m,recomp_context* c){bastick_getX_original(m,c);}
extern "C" void bastick_getY(uint8_t* m,recomp_context* c){bastick_getY_original(m,c);}
extern "C" void func_800F2108(uint8_t* m,recomp_context* c){func_800F2108_original(m,c);}
extern "C" void func_80804488_bsfirstp(uint8_t* m,recomp_context* c){note("ramp",uint32_t(c->r5),uint32_t(c->r6),uint32_t(c->r7));func_80804488_bsfirstp_original(m,c);}
extern "C" void func_808045FC_bsfirstp(uint8_t* m,recomp_context* c){note("channel",uint32_t(c->r4),uint32_t(c->r5));func_808045FC_bsfirstp_original(m,c);}
#define ROUTE(name) extern "C" void name(uint8_t* m,recomp_context* c){(candidate?name##_candidate:name##_original)(m,c);}
ROUTE(func_80804848_bsfirstp)
ROUTE(func_80808E78_bsfirstp)
ROUTE(func_808099B4_bsfirstp)
ROUTE(func_808069FC_bsfirstp)
ROUTE(func_80806928_bsfirstp)
#undef ROUTE
extern "C" void func_8080682C_bsfirstp(uint8_t* m,recomp_context* c){note("pitch_bounds");func_8080682C_bsfirstp_original(m,c);}
extern "C" void func_808068E8_bsfirstp(uint8_t* m,recomp_context* c){note("rate_dispatch");func_808068E8_bsfirstp_original(m,c);}
extern "C" void func_80809D6C_bsfirstp(uint8_t*,recomp_context* c){clobber(c);c->r2=automatic_pitch;}
extern "C" void func_808069BC_bsfirstp(uint8_t*,recomp_context* c){note("automatic_pitch");clobber(c);c->f0.fl=2.5f;}
extern "C" void func_80809D94_bsfirstp(uint8_t*,recomp_context* c){note("pitch_offset");clobber(c);c->f0.fl=offset;}
extern "C" void func_80013728(uint8_t*,recomp_context* c){float f=c->f12.fl;note("wrap",bits(f));clobber(c);c->f0.fl=f;}
extern "C" void func_800F122C(uint8_t*,recomp_context* c){float f=c->f12.fl,g=c->f14.fl,h=std::bit_cast<float>(uint32_t(c->r6));note("target",bits(f),bits(g),bits(h));clobber(c);c->f0.fl=f*h;}
extern "C" void func_80806AD0_bsfirstp(uint8_t*,recomp_context* c){note("integrate_pitch",uint32_t(c->r5),uint32_t(c->r6));float f=std::bit_cast<float>(uint32_t(c->r5));clobber(c);c->f0.fl=pitch_delta==0?f/30.0f:pitch_delta;}
extern "C" void func_80809A10_bsfirstp(uint8_t*,recomp_context* c){note("direct_yaw",word(FPS+0x168));clobber(c);}
extern "C" void func_80809A7C_bsfirstp(uint8_t*,recomp_context* c){note("cursor_yaw",word(FPS+0xC0));clobber(c);}
extern "C" void _baeggcursor_entrypoint_10(uint8_t* m,recomp_context* c){note("cursor_set",uint32_t(c->r5),uint32_t(c->r6));baeggcursor_entrypoint_10_original(m,c);}
#define OBSERVE(name,label) extern "C" void name(uint8_t*,recomp_context* c){note(label);clobber(c);}
OBSERVE(func_80801928_bsfirstp,"camera")
OBSERVE(func_80801DC0_bsfirstp,"cursor_update")
OBSERVE(func_80808DB0_bsfirstp,"configuration")
OBSERVE(func_80809D24_bsfirstp,"automatic_update")
OBSERVE(func_80808EF0_bsfirstp,"event")
OBSERVE(func_80802F20_bsfirstp,"camera_publish")
#undef OBSERVE
extern "C" void func_808023A0_bsfirstp(uint8_t*,recomp_context* c){note("pose_offsets");value(FPS+0xC8,114-value(FPS+0xBC));value(FPS+0xCC,152-value(FPS+0xB8));clobber(c);}
extern "C" void func_80800830_bsfirstp(uint8_t*,recomp_context* c){note("fire_cursor",word(CURSOR),word(CURSOR+4));clobber(c);}
// Player update callees: each records its a0 (and any selector) and clobbers caller-saved state.
#define UPDATE_STEP(name) extern "C" void name(uint8_t*,recomp_context* c){note(#name,uint32_t(c->r4));clobber(c);}
#define UPDATE_QUERY(name,result) extern "C" void name(uint8_t*,recomp_context* c){note(#name,uint32_t(c->r4));clobber(c);c->r2=(result);}
UPDATE_QUERY(func_800EA068,queries.map_flag8)
UPDATE_QUERY(func_800DA298,queries.flag_6b5)
UPDATE_QUERY(func_8008E454,queries.flag_8E454)
UPDATE_QUERY(func_800D3E40,queries.cheat4)
UPDATE_QUERY(func_8008DAA8,queries.flag_8DAA8)
UPDATE_QUERY(func_8008E124,queries.flag_8E124)
extern "C" void func_8009AD78(uint8_t*,recomp_context* c){
 uint32_t id=uint32_t(c->r5);note("func_8009AD78",uint32_t(c->r4),id);clobber(c);c->r2=bool(queries.abilities&(1u<<id));
}
extern "C" void bakey_update(uint8_t*,recomp_context* c){
 note("bakey_update",uint32_t(c->r4));key_saw_pending=word(FPS_SLOT+20);key_saw_sampled=word(FPS_SLOT);clobber(c);
}
extern "C" void bastick_update(uint8_t*,recomp_context* c){
 note("bastick_update",uint32_t(c->r4));stick_saw_pending=word(FPS_SLOT+20);stick_saw_sampled=word(FPS_SLOT);clobber(c);
}
UPDATE_STEP(func_80092AB0) UPDATE_STEP(func_80099970) UPDATE_STEP(func_8009CF04) UPDATE_STEP(bastatetimerlist_update)
UPDATE_STEP(func_800A0DDC) UPDATE_STEP(bainput_update) UPDATE_STEP(_baduo_entrypoint_13) UPDATE_STEP(func_8009E83C)
UPDATE_STEP(func_8009B590) UPDATE_STEP(_batranslate_entrypoint_4) UPDATE_STEP(func_8009C25C) UPDATE_STEP(func_8009561C)
UPDATE_STEP(func_80095C94) UPDATE_STEP(func_8009BF34) UPDATE_STEP(baroll_update) UPDATE_STEP(func_8009D088)
UPDATE_STEP(func_80091110) UPDATE_STEP(baanim_update) UPDATE_STEP(func_800A2060) UPDATE_STEP(func_800987CC)
UPDATE_STEP(func_80090A4C) UPDATE_STEP(func_800951F4) UPDATE_STEP(_badust_entrypoint_13) UPDATE_STEP(func_8009C08C)
UPDATE_STEP(func_8008E6F0) UPDATE_STEP(_bahold_entrypoint_3) UPDATE_STEP(func_800A10A0) UPDATE_STEP(func_8009BDE4)
UPDATE_STEP(func_800A3A80) UPDATE_STEP(func_800A4B08) UPDATE_STEP(func_80094864) UPDATE_STEP(_badeathmatch_entrypoint_3)
UPDATE_STEP(_bacough_entrypoint_5) UPDATE_STEP(_baeggcursor_entrypoint_11) UPDATE_STEP(_bainvisible_entrypoint_6)
UPDATE_STEP(_bamum_entrypoint_3) UPDATE_STEP(_bafpctrl_entrypoint_15) UPDATE_STEP(_basquash_entrypoint_4)
UPDATE_STEP(_bashoes_entrypoint_13) UPDATE_STEP(func_80093448) UPDATE_STEP(func_800A2534) UPDATE_STEP(func_800A18E8)
UPDATE_STEP(func_80091F30) UPDATE_STEP(func_800989E4)
#undef UPDATE_STEP
#undef UPDATE_QUERY
// The deferred callback reached through the indirect-call lookup. With retarget_record it repoints
// PlayerState+0xB8, so the clearing store shows whether the record pointer is read again after the call.
extern "C" void deferred_callback(uint8_t*,recomp_context* c){
 note("deferred_callback",uint32_t(c->r4));if(retarget_record)word(PLAYER+0xB8,DEFER_RETARGET);clobber(c);
}
extern "C" recomp_func_t* get_function(int32_t vram){
 if(vram==int32_t(CALLBACK))return deferred_callback;
 throw std::runtime_error("unexpected indirect guest call");
}

int main(int argc,char** argv){try{
 if(argc==2 && std::string(argv[1])=="--negative-swap-abi")swap_words=true;
 for(unsigned fr:{0u,1u}){
  for(int arrangement:{0,1})for(int redirect:{0,1}){
   for(int mode:{-1,0,1,7})compare_off(func_80804848_bsfirstp_original,func_80804848_bsfirstp_candidate,uint32_t(mode),arrangement,redirect,fr);
   compare_off(func_80808E78_bsfirstp_original,func_80808E78_bsfirstp_candidate,0,arrangement,redirect,fr);
   for(uint32_t mode:{0u,1u,2u,7u})compare_off(func_808099B4_bsfirstp_original,func_808099B4_bsfirstp_candidate,mode,arrangement,redirect,fr);
   for(uint32_t mode:{0u,1u,2u})compare_off(func_808069FC_bsfirstp_original,func_808069FC_bsfirstp_candidate,mode,arrangement,redirect,fr);
   compare_off(func_80806928_bsfirstp_original,func_80806928_bsfirstp_candidate,0,arrangement,redirect,fr);
  }
  for(uint32_t state:{0xCAu,0xD1u,0xD2u,0xD6u,0xD8u})for(int arrangement:{0,1}){
   reset(state,arrangement);axes(.5f,.75f);packet(0,0);capture(fr);require(word(FPS_SLOT+20)==1,"admitted neutral capture");
   trace.clear();common(fr);near(value(FPS+0x12C),.5f,"left strafe");near(value(FPS+0x148),.75f,"left forward");
   near(value(FPS+0x164),0,"neutral right has no left yaw fallback");near(value(FPS+0x180),0,"neutral right has no left pitch fallback");
   near(value(CURSOR),152,"authoritative cursor X");near(value(CURSOR+4),114,"authoritative cursor Y");
   require(has("direct_yaw")&&!has("cursor_yaw")&&has("fire_cursor"),"direct yaw and real firing-coordinate source");
   require(word(FPS_SLOT+4)==0&&word(FPS_SLOT+20)==0,"scope and pending consumed");++on_cases;
  }
  reset();axes(0,0);c_buttons=(1u<<0xD)|(1u<<0xB);packet(16384,-8192,50,1);capture(fr);common(fr);
  near(value(FPS+0x164),-float(16384)/32767*.5f,"sample high/low word X inversion/gain");
  near(value(FPS+0x180),-float(8192)/32767*.5f,"signed Y/gain");near(value(FPS+0x12C),0,"right creates no strafe");near(value(FPS+0x148),0,"right creates no forward");++on_cases;
  reset(0xCA,1);packet(0,0);automatic_pitch=true;capture(fr);common(fr);near(value(FPS+0x20C),2.5f,"automatic pitch retained in arrangement1");++on_cases;
  for(float initial:{-80.0f,80.0f}){reset();packet(0,0);value(FPS+0x20C,initial);capture(fr);common(fr);near(value(FPS+0x20C),initial<0?-27.0f:30.0f,"original outer pitch bounds");++on_cases;}
  for(unsigned gate=0;gate<14;++gate){reset();packet(10000,-9000);
   if(gate==0)port=1;if(gate==1)map=0xBC;if(gate==2)map=0x124;if(gate==3)playback=1;
   if(gate==4)permission=false;if(gate==5)byte(STICK+0x64,1);if(gate==6)byte(STICK+0x65,1);if(gate==7)byte(STICK+0x67,1);
   if(gate==8)word(STATE+4,0xCF);if(gate==9)word(FPS+0xC,uint32_t(-1));if(gate==10)native_policy=0;
   if(gate==11)native_policy|=8;if(gate==12)native_policy=1|(24u<<8);if(gate==13)native_sample=0x80000000;
   capture(fr);require(word(FPS_SLOT+20)==0,"gate rejects capture");if(gate<10)require(native_queries==0,"guest gates precede native sample");++gate_cases;
  }
  reset();packet(12000,0);capture(fr);word(STATE+4,0xD2);common(fr);near(value(FPS+0x164),0,"state mismatch cannot reuse capture");++gate_cases;
  // Player update func_800991B0: the actual translated candidate against the pinned original raw body.
  {
   const std::pair<uint32_t,const char*> gated[]={{2,"_baduo_entrypoint_13"},{6,"_batranslate_entrypoint_4"},
    {4,"func_80090A4C"},{3,"_badust_entrypoint_13"},{0xE,"_bahold_entrypoint_3"},{9,"_bacough_entrypoint_5"},
    {8,"_baeggcursor_entrypoint_11"},{0xC,"_bainvisible_entrypoint_6"},{5,"_bamum_entrypoint_3"},
    {7,"_bafpctrl_entrypoint_15"},{0xA,"_basquash_entrypoint_4"},{0xD,"_bashoes_entrypoint_13"}};
   // 1. Guard refused: the two early queries and the guard run, nothing else.
   reset_update();queries.player_flags=0;compare_update(fr,"update guard parity");
   const std::vector<Event> guard_only={{"func_800EA068",{8,0,0,0}},{"func_800DA298",{0x6B5,0,0,0}},
    {"func_80091E80",{PLAYER,0x20,0,0}}};
   require(trace==guard_only,"guard runs only the two queries, then stops");
   require(word(FPS_SLOT)==SENTINEL&&word(FPS_SLOT+20)==SENTINEL&&native_queries==0,"guard skips the capture");
   require(word(DEFER)==CALLBACK&&word(DEFER+4)==CALLBACK_ARGUMENT,"guard leaves the deferred record");
   // 2. Admitted: A7 order, self in every player call, capture between bakey_update and bastick_update.
   reset_update();compare_update(fr,"update admitted parity");
   require(trace_names()==a7_admitted_order,"A7 player update call order");
   for(const auto& e:trace){
    const bool constant=e.name=="func_800EA068"||e.name=="func_800DA298"||e.name=="func_800D3E40"||e.name=="deferred_callback";
    require(constant||e.args[0]==PLAYER,"player update passes self");
   }
   require(first("func_800EA068").args[0]==8&&first("func_800DA298").args[0]==0x6B5&&
    first("func_800D3E40").args[0]==4,"query arguments");
   require(key_saw_pending==SENTINEL&&key_saw_sampled==SENTINEL,"capture has not run at bakey_update");
   require(stick_saw_pending==1&&stick_saw_sampled==PLAYER,"capture admitted self before bastick_update");
   require(native_queries==1&&word(FPS_SLOT+20)==1&&word(FPS_SLOT)==PLAYER,"one admitted sample pending");
   common(fr);require(word(FPS_SLOT+20)==0,"the common update consumes the sample once");
   // 2b. Refused capture: the update is unchanged and nothing is pending.
   reset_update();byte(STICK+0x67,1);compare_update(fr,"update refused-capture parity");
   require(stick_saw_pending==0&&native_queries==0&&word(FPS_SLOT+20)==0,"refused capture leaves nothing pending");
   // 3. Predicates.
   for(auto [id,callee]:gated){
    reset_update();queries.abilities&=~(1u<<id);compare_update(fr,"update ability parity");
    require(!has(callee)&&count("func_8009AD78")==12,"ability id gates only its update");
   }
   reset_update();queries.player_flags=0x20|0x10;compare_update(fr,"update bit 2 parity");
   require(!has("func_8008E454")&&!has("func_8009B590")&&!has("func_8009BF34")&&!has("baroll_update")&&
    !has("func_8009D088")&&count("func_80091E80")==4,"bit 2 gates and short-circuits");
   reset_update();queries.flag_8E454=0;compare_update(fr,"update 8E454 parity");
   require(has("func_8008E454")&&!has("func_8009B590")&&has("baroll_update"),"8E454 gates only 9B590");
   reset_update();queries.player_flags=0x20|2;compare_update(fr,"update bit 0x10 parity");
   require(!has("baanim_update"),"bit 0x10 gates baanim_update");
   reset_update();queries.map_flag8=1;compare_update(fr,"update sp24 parity");
   require(!has("func_8009561C")&&!has("func_800987CC")&&!has("func_800951F4")&&count("func_800EA068")==1,
    "sp24 comes from the one query before the guard");
   reset_update();queries.flag_6b5=0;compare_update(fr,"update sp20 parity");
   require(!has("func_80091110")&&count("func_800DA298")==1,"sp20 comes from the one query before the guard");
   reset_update(CALLBACK,1);compare_update(fr,"update +0x158 parity");
   require(has("_badeathmatch_entrypoint_3")&&!has("func_80094864"),"nonzero +0x158 selects the deathmatch entry");
   reset_update();queries.cheat4=0;compare_update(fr,"update D3E40 parity");
   require(has("func_800D3E40")&&!has("func_8008DAA8")&&!has("func_8008E124")&&!has("func_800A18E8"),"D3E40 short-circuits");
   reset_update();queries.flag_8DAA8=0;compare_update(fr,"update 8DAA8 parity");
   require(has("func_8008DAA8")&&!has("func_8008E124")&&!has("func_800A18E8"),"8DAA8 short-circuits");
   reset_update();queries.flag_8E124=1;compare_update(fr,"update 8E124 parity");
   require(has("func_8008E124")&&!has("func_800A18E8"),"8E124 refuses 18E8");
   // 4. Deferred call: once, with the +4 argument, then +0 of the re-read record cleared; zero calls nothing.
   reset_update();compare_update(fr,"update deferred parity");
   require(count("deferred_callback")==1&&first("deferred_callback").args[0]==CALLBACK_ARGUMENT,
    "deferred callback once with +4");
   require(word(DEFER)==0&&word(DEFER+4)==CALLBACK_ARGUMENT,"deferred +0 cleared, +4 kept");
   reset_update();retarget_record=true;compare_update(fr,"update deferred re-read parity");
   require(word(DEFER)==CALLBACK&&word(DEFER_RETARGET)==0,"clear re-reads PlayerState+0xB8 after the call");
   reset_update(0);compare_update(fr,"update zero deferred parity");
   require(!has("deferred_callback")&&word(DEFER)==0&&word(DEFER+4)==CALLBACK_ARGUMENT,"zero callback: no call");
  }
 }
 std::cout<<"PASS modern-fps actual-translated off="<<off_cases<<" on="<<on_cases<<" gates="<<gate_cases<<" updates="<<update_cases<<" abi_calls="<<calls<<"\n";return 0;
}catch(const std::exception& error){std::cerr<<"FAIL modern-fps: "<<error.what()<<"\n";return 1;}}
