// Root-authored local regression qualification. Production algorithms are included
// unchanged from separately attested generated/native/runtime sources. The setup
// describes synthetic allocations; it does not implement an overlay loader.
// Load subject: the actual compiled G21 authored ovl_load, the guest C force replacement of
// the original load. Fresh-normal family: the actual resident stub _gsmaker_entrypoint_2, the
// G16 native dispatcher, the actual original syscall_handler, that load and the actual original
// ovl_clear_bss/func_80082088/ovl_relocate/func_800822C0/func_80081F64 prepare one authored
// synthetic image, once uncompressed and once compressed. The compressed policy is exercised
// only under synthetic scratch/header-copy/decoder/CRC boundaries; no codec, CRC or allocator
// is qualified. ROM, storage, key, PI/cache and entry are scripted boundaries only. Direct load
// cases expose flag80/decoded-size0, ROM-size0, side-1 and NULL-allocation forwarding only.
// The prepared ALT and nested cases remain post-loader setup; the fresh ALT and nested fresh normal cases are the
// O11 phase-2a groups below.
// Unload subject: the actual G11 ovl_unload veneer and its private C policy owner,
// reached through the actual guest defrag caller, the actual raw AGE, bulk and forced callers (G5+CTX), direct nested
// runner calls or the actual original wrapper func_80081E30. Native unload check/prefree are the actual G13
// typed endpoints. The earlier original-pair proof remains historical evidence only.
// O12 pressure-prefix groups: the actual canonical funcs_6.c/funcs_7.c/funcs_125.c allocator, A9D90 prefix, free,
// merge and helper bodies enter through the actual allocator alias or A9D90 and reach the actual raw AGE caller,
// unload veneer/policy, typed native endpoints and real runtime unpublication. Disclosed recording
// wrappers observe the predicate result, the reached native hook PC and the actual free; the getter and reset stay
// declared services and every other direct callee fails on use. Terminal cases stop at the actual native refusal.
// O11 boundary groups (O11-boundary/DESIGN.md): the fresh normal publication is the guest ready policy's one typed
// tooie_overlay_publish_recomp call inside the native ready window of the normal stub reentry. The fresh family is
// observed at publication (window, awaiting normal frame, completed preparation), refused before the window, refused
// a second time inside it and refused at both entries; the typed service is also driven against a prepared window.
// The policy is always the actual compiled guest subject. Its one typed call reaches the native service through the
// disclosed zero-frame import-site recorder o11_publish_boundary (a #define/#undef pair around the functions input only);
// mode 0 forwards unchanged and is the path of every case, modes 1-3 are deliberate fault injection at that declared
// import boundary for the policy-failure refusals (O11 phase 2a F4; the O11_READY_DOUBLE stand-in is retired).
// O11 phase 2a (O11-phase2/FIXTURES_P2.md): a nested fresh normal child prepared and published from its fresh parent's
// entry (F1), and fresh ALT episodes, top-level and nested, which since O11 phase 2c publish through the ALT ready
// window (F2). The ALT
// template at ovl_entrypoint_alternate and the reset service's stub restoration are declared inputs, not original data.
// O11 phase 2b (FIXTURES_P2.md F3): selectors only. f3a-decode: the fresh ALT 708 under its fresh normal parent ID 2,
// first and under the repeated parent. si-import, only in the SI target compiled with BASELINE_VI_CONTROLLER_CYCLE:
// the actual __osSi*_recomp imports over declared provider doubles. The 708 resident stub at 800888A8 is a declared double.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "recomp.h"
#include "ultramodern/ultramodern.hpp"
#include "overlay_callers_selection_layout.h"

// Only these two names are aliased. The complete runtime implementation is
// otherwise unchanged; public wrappers below log and forward each operation.
#define load_overlays runtime_load_overlays
#define unload_overlays runtime_unload_overlays
#include "overlays.hpp"
#include ACTUAL_OVERLAY_RUNTIME_SOURCE
#undef load_overlays
#undef unload_overlays

struct Refusal : std::runtime_error { using std::runtime_error::runtime_error; };
struct ProviderFailure : std::runtime_error { using std::runtime_error::runtime_error; };
// Declared observation stop raised by the allocation-mark double when it receives NULL.
struct NullMarkStop : std::runtime_error { using std::runtime_error::runtime_error; };

[[noreturn]] void rejected_body(const char* reason) { throw Refusal(reason); }
void camera_validate_published_section(const SectionTableEntry&, uint32_t);
extern "C" void load_overlays(uint32_t, int32_t, uint32_t);
extern "C" void unload_overlays(int32_t, uint32_t);
extern "C" void baseline_overlay_boundary_refusal(uint8_t*, recomp_context*, uint32_t);
extern "C" void tooie_overlay_unload_check_recomp(uint8_t*, recomp_context*);
extern "C" void tooie_overlay_unload_prefree_recomp(uint8_t*, recomp_context*);
extern "C" void tooie_overlay_move_check_recomp(uint8_t*, recomp_context*);
extern "C" void tooie_overlay_move_complete_recomp(uint8_t*, recomp_context*);
RECOMP_FUNC void ovl_unload(uint8_t*, recomp_context*);
RECOMP_FUNC void func_80081E30(uint8_t*, recomp_context*);
RECOMP_FUNC void func_8008160C(uint8_t*, recomp_context*); // G5+CTX: this and the next two are raw funcs_13.c originals
RECOMP_FUNC void func_80081744(uint8_t*, recomp_context*);
RECOMP_FUNC void func_800819B4(uint8_t*, recomp_context*);
RECOMP_FUNC void defragment_overlays(uint8_t*, recomp_context*);
void func_800A9F30(uint8_t*, recomp_context*);
void func_80081AA4(uint8_t*, recomp_context*);
void is_prev_free(uint8_t*, recomp_context*);
void defrag(uint8_t*, recomp_context*);
void ovl_shift(uint8_t*, recomp_context*);
void ovl_reset_syscalls(uint8_t*, recomp_context*);
void heap_free(uint8_t*, recomp_context*);
// Fresh-normal family subjects supplied by the root functions include: the actual G21 ovl_load
// and the actual original handler/BSS/relocation/thunk/stub bodies. func_80081E30 is declared
// once above.
RECOMP_FUNC void syscall_handler(uint8_t*, recomp_context*);
RECOMP_FUNC void ovl_load(uint8_t*, recomp_context*);
RECOMP_FUNC void func_80081F64(uint8_t*, recomp_context*);
RECOMP_FUNC void func_80082088(uint8_t*, recomp_context*);
RECOMP_FUNC void ovl_relocate(uint8_t*, recomp_context*);
RECOMP_FUNC void func_800822C0(uint8_t*, recomp_context*);
RECOMP_FUNC void ovl_clear_bss(uint8_t*, recomp_context*);
RECOMP_FUNC void _gsmaker_entrypoint_2(uint8_t*, recomp_context*);
RECOMP_FUNC void _gsmaker_entrypoint_3(uint8_t*, recomp_context*); // O11 phase 2a: the nested child's resident stub
// O11: the guest ready policy the native normal reentry calls, and the typed publication service it calls.
RECOMP_FUNC void tooie_overlay_fresh_normal_ready(uint8_t*, recomp_context*);
extern "C" void tooie_overlay_publish_recomp(uint8_t*, recomp_context*);
// O11 phase 2a F4: the disclosed import-site recorder the policy's one call reaches (defined below the inputs).
extern "C" void o11_publish_boundary(uint8_t*, recomp_context*);
// Declared fresh-path service boundaries, scripted below. None is a subject.
void rom_read_word(uint8_t*, recomp_context*);
void rom_dma_read(uint8_t*, recomp_context*);
void heap_alloc_sided(uint8_t*, recomp_context*);
void func_8001B3B0(uint8_t*, recomp_context*);
void heap_alloc(uint8_t*, recomp_context*);
void _bcopy(uint8_t*, recomp_context*);
void func_8001C2AC(uint8_t*, recomp_context*);
void func_8001C26C(uint8_t*, recomp_context*);
void func_8001C28C(uint8_t*, recomp_context*);
extern "C" void __osPiGetAccess_recomp(uint8_t*, recomp_context*);
extern "C" void __osPiRelAccess_recomp(uint8_t*, recomp_context*);
extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context*);
extern "C" void osInvalICache_recomp(uint8_t*, recomp_context*);
extern "C" int32_t baseline_overlay_hardware_word(uint32_t);
// O12 pressure-prefix subjects supplied by the pressure input. Five definitions enter under disclosed aliases in this P4 scratch qualification.
RECOMP_FUNC void o12_actual_has_free_block_after(uint8_t*, recomp_context*);
RECOMP_FUNC void o12_actual_heap_alloc_sided(uint8_t*, recomp_context*);
RECOMP_FUNC void o12_actual_heap_free(uint8_t*, recomp_context*);
RECOMP_FUNC void find_free_block(uint8_t*, recomp_context*);
RECOMP_FUNC void heap_init_empty_block(uint8_t*, recomp_context*);
RECOMP_FUNC void heap_update_empty_block(uint8_t*, recomp_context*);
RECOMP_FUNC void heap_merge_free_block(uint8_t*, recomp_context*);
RECOMP_FUNC void func_8001A6C0(uint8_t*, recomp_context*);
RECOMP_FUNC void heap_bytes_allocated(uint8_t*, recomp_context*);
RECOMP_FUNC void p4_actual_bd30(uint8_t*, recomp_context*);
RECOMP_FUNC void p4_actual_c0a0(uint8_t*, recomp_context*);
void func_8001BD30(uint8_t*, recomp_context*);
RECOMP_FUNC void func_800A9D90(uint8_t*, recomp_context*);
// Disclosed zero-guest-frame interpositions, defined below.
void has_free_block_after(uint8_t*, recomp_context*);
void o12_pressure_boundary_refusal(uint8_t*, recomp_context*, uint32_t);
// Count-and-fail-on-use boundaries for every other direct callee of the pressure bodies. None is a supported
// service; BFCC4's empty public stub is neither compiled nor assumed to be a no-op.
void func_800BFCC4(uint8_t*, recomp_context*);
void func_800D6E54(uint8_t*, recomp_context*);
void func_8008B6E0(uint8_t*, recomp_context*);
void func_800FFD10(uint8_t*, recomp_context*);
void func_80100670(uint8_t*, recomp_context*);
void func_800D58CC(uint8_t*, recomp_context*);
void func_800A8168(uint8_t*, recomp_context*);
void func_800B59E0(uint8_t*, recomp_context*);
void func_8001C0A0(uint8_t*, recomp_context*);
void func_8001E5DC(uint8_t*, recomp_context*);

#ifdef BASELINE_VI_CONTROLLER_CYCLE
// si-import: the actual __osSi*_recomp imports (pinned si_import_block) call these declared provider doubles by their
// real extern "C" names; si_adapter.cpp is not linked.
struct SiForeign { int code; };
enum class SiImportMode { pass, std_throw, foreign_throw, commit_then_throw, reject };
struct SiImportCall { const char* provider; uint8_t* rdram; recomp_context* ctx; };
std::vector<SiImportCall> si_import_calls;
SiImportMode si_import_mode = SiImportMode::pass;
constexpr uint32_t si_import_marker = 0x8007D850;
void si_import_provider(const char* provider, uint8_t* rdram, recomp_context* ctx) {
    si_import_calls.push_back({provider, rdram, ctx});
    if (si_import_mode == SiImportMode::std_throw) throw std::runtime_error("declared SI provider failure");
    if (si_import_mode == SiImportMode::foreign_throw) throw SiForeign{708};
}
extern "C" void tooie_si_get_access(uint8_t* rdram, recomp_context* ctx) { si_import_provider("get", rdram, ctx); }
extern "C" void tooie_si_rel_access(uint8_t* rdram, recomp_context* ctx) { si_import_provider("release", rdram, ctx); }
extern "C" void tooie_si_raw_start_dma(uint8_t* rdram, recomp_context* ctx) {
    if (si_import_mode == SiImportMode::reject) {             // a device rejection: before any commit or r2 write
        si_import_calls.push_back({"dma", rdram, ctx});
        throw std::runtime_error("declared SI device rejection");
    }
    if (si_import_mode == SiImportMode::commit_then_throw) {  // committed, r2=0, then the completion throws
        si_import_calls.push_back({"dma", rdram, ctx});
        MEM_W(0, static_cast<int64_t>(static_cast<int32_t>(si_import_marker))) = int32_t(0x5150C0DE);
        ctx->r2 = 0;
        throw std::runtime_error("declared SI completion failure");
    }
    si_import_provider("dma", rdram, ctx);
}
#endif
#include "overlay_callers_native.inc"
// The ready policy's one typed call is remapped only around the functions input; the native definition above and
// every direct call in this file keep the real service name. GR1: around the same input the compiled ready policy is
// defined as o11_compiled_ready_policy; the native reentry reaches it through the zero-frame return wrapper below.
#define tooie_overlay_publish_recomp o11_publish_boundary
#define tooie_overlay_fresh_normal_ready o11_compiled_ready_policy
#include "overlay_callers_functions.inc"
#undef tooie_overlay_fresh_normal_ready
#undef tooie_overlay_publish_recomp
// The native hook call is remapped only around the pressure input; the old loader input is unchanged.
#define baseline_overlay_boundary_refusal o12_pressure_boundary_refusal
#include "overlay_pressure_functions.inc"
#undef baseline_overlay_boundary_refusal

// O11 phase 2a F4 import-site recorder. Zero guest frame; it is reached only by the compiled ready policy's one call.
// Mode 0 forwards the same RDRAM/context to the native service and is the path of every case. Modes 1-3 are deliberate
// fault injection at this declared import boundary, not failures of the compiled policy: 1 returns without forwarding;
// 2 forwards, then changes s0, which the native return check compares (the ready return wrapper below leaves the same
// changed s0 at the policy's return, so a compiled save and restore of s0 is valid and cannot hide it); 3 forwards
// with a2 + 0x10.
int o11_boundary_mode = 0;
unsigned o11_boundary_calls = 0;
extern "C" void o11_publish_boundary(uint8_t* rdram, recomp_context* ctx) {
    ++o11_boundary_calls;
    if (o11_boundary_mode == 1) return;
    if (o11_boundary_mode == 3) ctx->r6 = int64_t(int32_t(uint32_t(ctx->r6) + 0x10));
    tooie_overlay_publish_recomp(rdram, ctx);
    if (o11_boundary_mode == 2) ctx->r16 = int64_t(int32_t(0xBAD01600));
}
// GR1 (review): observer at the ready policy's entry, after the original handler returned (SP = S-16).
std::function<void(const recomp_context&)> o11_before_ready;
// GR1 ready return boundary: the native reentry calls the compiled ready policy through this zero-frame wrapper of the
// policy's own name. It forwards the same RDRAM/context and changes nothing, except that mode 2 leaves the changed s0
// at the return, where the native callee-saved check reads it.
RECOMP_FUNC void tooie_overlay_fresh_normal_ready(uint8_t* rdram, recomp_context* ctx) {
    if (o11_before_ready) o11_before_ready(*ctx);
    o11_compiled_ready_policy(rdram, ctx);
    if (o11_boundary_mode == 2) ctx->r16 = int64_t(int32_t(0xBAD01600));
}

namespace {
constexpr uint32_t count_address = 0x80117C60;
constexpr uint32_t list_address = 0x80126738;
constexpr uint32_t cursor_address = 0x80117C68;
constexpr uint32_t busy_address = 0x80126CBC;
constexpr uint32_t first_header = 0x80200000;
constexpr uint32_t second_header = 0x80201000;
constexpr uint32_t third_header = 0x80202000;
constexpr uint32_t moved_header = 0x80300000;
constexpr uint32_t stack_top = 0x80500000;
// Synthetic stack allocation/guard capacity only. The maximum depth of the actual
// combined call chains is measured separately and is not asserted here.
constexpr uint32_t stack_bytes = 0x400;
constexpr uint32_t stub_address = 0x80400000;
constexpr uint32_t caller_ra = 0x80401000;

// Fresh-normal family (FRESH_HANDLER_SYNTHETIC_CONTRACT_01). Descriptor, ROM image, globals
// and template are authored synthetic data; they do not reproduce an original table or asset.
// G17 measured 184 fresh bytes with the original 104-byte load frame. The isolated G21 load
// frame is 64, suggesting handler 64 + outgoing 16 + load 64 = 144; root qualifies the
// connected image. Both fit the same guarded capacity and neither is asserted here.
constexpr uint32_t resident_base = 0x80081798;          // ovl_load, lowest measured original
constexpr uint32_t resident_size = 0xDD0;               // through _gsmaker_entrypoint_3 end 80082568
constexpr uint32_t fresh_stub = 0x80082558;             // actual _gsmaker_entrypoint_2 PC
constexpr uint32_t fresh_descriptor = (1u << 6) | 0xC;  // SYSCALL ID1, bit25 load 0
constexpr uint32_t fresh_delay = 0x20080000;            // normal addi $t0, $zero, slot0
constexpr uint32_t fresh_jump = 0x08000000 | (((first_header + 0x10) & 0x0FFFFFFF) >> 2);
constexpr uint32_t rom_table_global = 0x80126730;       // D_80126730
constexpr uint32_t side_override_global = 0x80126CB8;   // D_80126CB8
constexpr uint32_t normal_template = 0x80081E00;
// O11 phase 2a: ovl_entrypoint_alternate. Its authored content is a declared input derived from the maintained ALT
// admission (admit_alternate_reentry), not original template data.
constexpr uint32_t alternate_template = 0x80081E18;
constexpr uint32_t alternate_delay = 0x38080000;         // ALT xori $t0, $zero, slot0
// O11 phase 2b: the resource-708 resident stub (_gldbDll_entrypoint_0 in the selected symbols) and its sections.
constexpr uint32_t resource_stub = 0x800888A8;
constexpr uint32_t resource_stub_section_rom = 0x6000;   // the declared one-stub resident section
constexpr unsigned resource_section_ordinal = 4;         // ID 708's synthetic heap section
constexpr uint16_t resource_syscall_index = 3181;     // the actual handler's +0x2E store for the 708 stub PC
constexpr uint32_t fresh_table = first_header + 0x38;
constexpr uint32_t fresh_text = first_header + 0x40;
constexpr uint32_t fresh_bss = first_header + 0x140;
constexpr uint32_t fresh_allocation = 0x150;
constexpr uint32_t fresh_rom_body = 0x200;              // table 0x100 + start offset 0x100
constexpr uint32_t fresh_rom_size = 0x140;              // end offset 0x240 - start offset 0x100
constexpr uint32_t fresh_key_address = 0xB0000044;      // (B0000000 | ID1 << 2) + 0x40
constexpr uint32_t fresh_status = 0x0000FF01;           // FR0-compatible status
constexpr std::array<uint32_t, 6> normal_thunk(uint32_t table) {
    return {0x3C090000 | (table >> 16), 0x35290000 | (table & 0xFFFF), 0x01095020, 0x8D4B0000, 0x01600008, 0xA520FFFA};
}
constexpr std::array<uint32_t, 6> fresh_thunk = normal_thunk(fresh_table);
// The six-word ALT thunk the maintained admission checks: entry, then the original wrapper, then the caller word.
constexpr std::array<uint32_t, 6> alternate_thunk(uint32_t target, uint32_t caller) {
    return {0x0C000000 | ((target & 0x0FFFFFFF) >> 2), 0, 0x0C02078C, 0, caller, 0};
}
constexpr uint32_t stub_jump(uint32_t header) { return 0x08000000 | (((header + 0x10) & 0x0FFFFFFF) >> 2); }
constexpr uint32_t syscall_stub(unsigned id, unsigned reset) { return (id << 6) | (reset << 25) | 0xC; }
// Compressed fresh variant (LOAD_OPERATION_CONTRACT_SOL_01). The ROM extent is authored
// synthetic data, not a compressed stream; decoded layout, BSS16 and the 0x150-byte request
// are the uncompressed recipe's.
constexpr uint32_t compressed_rom_body = 0x380;          // table 0x100 + start offset 0x280
constexpr uint32_t compressed_rom_size = 0x30;           // header 16 + 0x20 authored bytes
constexpr uint32_t compressed_first_word = 0x0013C0DE;   // high16 19 blocks
constexpr uint32_t compressed_payload = 0x130;           // decoded bytes written at H+16
constexpr uint32_t compressed_word3 = 0x00000080;        // flag80; no name or long relocations
constexpr uint32_t compressed_scratch = 0x80210000;      // distinct fixed scratch allocation
constexpr uint32_t crc1_result = 0x10203040;
constexpr uint32_t crc2_result = 0x50607080;
constexpr uint32_t encoded_word0 = 0x10303040;           // stored header word 0
constexpr uint32_t encoded_word2 = 0x50617081;           // stored header word 2
constexpr uint32_t decoder_fault_result = 0xDEC0DE01;    // synthetic fault injection, never a codec status
static_assert(encoded_word0 == (0x00100000u ^ crc1_result), "stored word 0 is desired word 0 XOR CRC1");
static_assert(encoded_word2 == (0x00010001u ^ crc2_result), "stored word 2 is desired word 2 XOR CRC2");
static_assert((compressed_first_word >> 16) * 16 == compressed_payload, "first payload word high16 gives 0x130");
static_assert(compressed_payload + 16 + 16 == fresh_allocation, "decoded + header16 + BSS16 requests 0x150");
// Direct load cases: one fixed synthetic backing, deliberately independent of each request.
constexpr uint32_t direct_header = 0x80204000;
constexpr uint32_t direct_backing = 0x200;
constexpr uint32_t direct_arg1 = 0x5A5A0001;             // nontrivial second argument, unused by the load

// Candidate-load script for one active load: authored expectations and boundary records only.
// It holds no loader state; the actual load owns sizes, side, XOR, BSS, list and index.
struct LoadScript {
    bool active = false;
    bool compressed = false;                       // compressed-only services fail unless set
    uint32_t rom_start = fresh_rom_body;           // absolute ROM offset of the image
    uint32_t rom_size = fresh_rom_size;
    uint32_t request = fresh_allocation;           // expected primary allocation request bytes
    uint32_t side = 0;
    uint32_t count = 0;                            // list count while the load runs
    uint32_t header = first_header;                // scripted primary allocation result; 0 is NULL
    uint32_t backing = fresh_allocation;           // fixed scripted storage, independent of request
    bool poison_backing = true;                    // false when the case preseeds its backing
    uint32_t header_word3 = 0;                     // final fresh header word 3 (flags at +0xF)
    uint32_t scratch = 0;                          // compressed scratch allocation
    bool scratch_live = false;
    uint32_t decoder_result = 0;                   // unused decoder v0
    std::array<uint8_t, compressed_payload> decoded{}; // authored bytes for H+16..H+0x140
    // O11 phase 2a: the identity of the one image this script prepares. Every allocation and preparation check is
    // scoped to it and to the events and publications since it started, so a valid child can prepare after its
    // parent published. Defaults are the existing ID1 recipe.
    unsigned id = 1;                               // overlay ID and synthetic section index
    unsigned section = 0;                          // O11 phase 2b: the synthetic section index when it differs (708)
    uint32_t stub = fresh_stub;                    // resident stub PC
    uint32_t descriptor = fresh_descriptor;        // the fresh stub word
    uint32_t delay = fresh_delay;                  // normal or ALT delay word, retained by the rewrite
    uint32_t key_address = fresh_key_address;      // (B0000000 | ID << 2) + 0x40
    uint16_t syscall_index = 3;                    // the actual handler's +0x2E store for this stub
    bool alternate = false;                        // ALT template and thunk instead of the normal ones
    uint32_t caller = caller_ra;                   // the ALT thunk's caller word
    size_t event_base = 0;                         // first event of this load
    bool exact_neighbors = true;                   // the existing explicit guard/follower words around fresh_stub
    std::array<uint32_t, 4> neighbors{};           // otherwise: stub-8, stub-4, stub+8, stub+12 as at load start
};

// O12 pressure-prefix records: observations of actual bodies only. No field chooses an actual result.
struct PressureScript {
    bool c0_direct = false, c0_forward = false, c0_inside = false;
    uint32_t c0_request = 0, c0_heap_first = 0, c0_heap_end = 0;
    unsigned c0_entries = 0, c0_returns = 0, c0_leaf_returns = 0;
    unsigned c0_request_matches = 0, c0_heap_matches = 0, c0_changed_low = 0;
    bool active = false;                        // selects the recording heap_free forward to the actual free
    std::vector<uint32_t> predicate_results;    // r2 returned by each actual has_free_block_after
    std::vector<uint32_t> hooks_entered;        // actual native hook PCs reached
    std::vector<uint32_t> hooks_returned;       // hooks whose native service admitted and returned
    std::vector<std::string> forbidden_entries; // fail-on-use entries (each is a failure)
    unsigned actual_free_entries = 0;
    std::function<void()> after_actual_free;    // case observer at the actual free return
};

struct TestState {
    std::vector<uint8_t> memory = std::vector<uint8_t>(16 * 1024 * 1024);
    recomp_context context{};
    std::vector<std::string> events;
    std::vector<uint32_t> freed;
    int32_t thread = int32_t(0x80045788);
    int thread_id = 6;
    int priority = 35;
    int tidy_id = 2;           // O11-BULK-TEARDOWN: the tidy thread's declared ID and priority when queried from
    int tidy_priority = 10;    // another current thread (the A7350 admission asks for them from the main thread)
    int state_result = 0;
    uint32_t lookup_result = 0;
    int previous_free = 0;
    uint32_t move_destination = 0;
    uint32_t allocated_from = 0;
    unsigned getter_calls = 0;
    unsigned lookup_calls = 0;
    unsigned previous_calls = 0;
    unsigned allocator_calls = 0;
    unsigned shift_calls = 0;
    std::vector<std::pair<uint32_t, uint32_t>> allocator_visits;
    unsigned expected_camera_section = 0;
    uint32_t expected_camera_text = 0;
    bool fail_load = false;
    bool fail_unload = false;
    bool reset_alt_stub = false;
    std::function<void(uint8_t*, recomp_context*, uint32_t)> during_reset;
    // Fresh-normal and direct load cases: authored ROM vector and scripted boundary records only.
    std::array<uint8_t, 0x1000> rom{};
    LoadScript load;
    bool pi_held = false;
    bool cache_open = false;
    uint32_t cache_start = 0;
    uint32_t cache_size = 0;
    unsigned publications_before = 0;
    std::function<void(uint8_t*, recomp_context*)> during_entry;
    std::function<void(uint8_t*, recomp_context*)> after_entry; // O11 phase 2a: declared entry results override
    // O11 phase 2a: the declared reset service writes this fresh stub form when it resets this header.
    uint32_t reset_stub = 0, reset_stub_header = 0, reset_stub_id = 0;
    // O12 pressure-prefix observations.
    PressureScript pressure;
};
TestState test;

// O11 observers, outside TestState so reset_case keeps them; each is empty except inside its O11 case. The record is
// read from native state at every provider publication; it sets nothing.
struct O11Publication {
    bool window, awaiting_normal, alternate_top, alternate_window; // alternate_window: an ALT window (O11 phase 2c)
    uint32_t h, id, text;
    size_t ordinal;
};
std::vector<O11Publication> o11_publications;
std::function<void()> o11_during_publish;
std::function<void()> o11_after_camera;
std::function<void(const std::string&)> o11_after_invalidate;
std::function<void()> o11_during_entry;
// The frame F of the compiled guest ready policy and its rooted depth D with the source statics it calls, measured by
// the extractor from the same-run boot.elf and emitted at the head of overlay_callers_functions.inc (GR1). The statics
// return before the publication, so the publication sees the stub caller SP S - 16 - F; the lowest stack word the
// ready call may change is S - 16 - D. Each compiled frame holds its own homes; the external 16 are counted once.
constexpr uint32_t o11_ready_frame_bytes = OVERLAY_CALLERS_READY_FRAME_BYTES;
constexpr uint32_t o11_ready_depth_bytes = OVERLAY_CALLERS_READY_DEPTH_BYTES;
static_assert(o11_ready_frame_bytes > 0 && o11_ready_frame_bytes <= o11_ready_depth_bytes,
              "the ready depth includes the ready policy's own frame");
static_assert(16 + o11_ready_depth_bytes + 16 <= stack_bytes, "ready policy homes, full depth and guard fit the stack");
std::vector<uint32_t> o11_words(uint32_t low, uint32_t high);

void check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
}

void poison_volatile(recomp_context* ctx) {
    constexpr gpr recomp_context::* registers[] = {
        &recomp_context::r2, &recomp_context::r3, &recomp_context::r4, &recomp_context::r5,
        &recomp_context::r6, &recomp_context::r7, &recomp_context::r8, &recomp_context::r9,
        &recomp_context::r10, &recomp_context::r11, &recomp_context::r12, &recomp_context::r13,
        &recomp_context::r14, &recomp_context::r15, &recomp_context::r24, &recomp_context::r25,
    };
    for (auto member : registers) ctx->*member = int64_t(int32_t(0xBAD0C011));
    constexpr fpr recomp_context::* floats[] = {
        &recomp_context::f0, &recomp_context::f2, &recomp_context::f4, &recomp_context::f6,
        &recomp_context::f8, &recomp_context::f10, &recomp_context::f12, &recomp_context::f14,
        &recomp_context::f16, &recomp_context::f18,
    };
    for (auto member : floats) (ctx->*member).u64 = 0xBAD0BAD0BAD0BAD0ull;
}
gpr address(uint32_t value) { return int64_t(int32_t(value)); }
uint32_t word(uint32_t location) {
    uint8_t* rdram = test.memory.data();
    return uint32_t(MEM_W(0, address(location)));
}
void word(uint32_t location, uint32_t value) {
    uint8_t* rdram = test.memory.data();
    MEM_W(0, address(location)) = int32_t(value);
}
uint16_t half(uint32_t location) {
    uint8_t* rdram = test.memory.data();
    return uint16_t(MEM_H(0, address(location)));
}
void half(uint32_t location, uint16_t value) {
    uint8_t* rdram = test.memory.data();
    MEM_H(0, address(location)) = int16_t(value);
}
void byte(uint32_t location, uint8_t value) {
    uint8_t* rdram = test.memory.data();
    MEM_B(0, address(location)) = int8_t(value);
}

void normal_entry(uint8_t* rdram, recomp_context* ctx) {
    check(PendingOverlay::top && PendingOverlay::top->phase == PendingOverlay::Phase::entry,
          "ALT entry runs in the real pending entry phase");
    if (test.during_entry) test.during_entry(rdram, ctx); // Fresh-family observer; no effect.
    if (o11_during_entry) o11_during_entry();              // O11 observer; no effect.
    test.events.push_back("entry");
    ctx->r2 = address(0x87654321);
    ctx->r3 = address(0xABCDEF12);
    ctx->f2.u64 = 0x1020304050607080ull;
    if (test.after_entry) test.after_entry(rdram, ctx);
}
void other_entry(uint8_t*, recomp_context*) { throw std::runtime_error("unexpected secondary entry"); }

// Synthetic resident section covering the measured original interval 80081798..80082568.
FuncEntry resident_functions[] = {
    {ovl_load, 0x000, 0},              // 80081798
    {func_80081E30, 0x698, 0},         // 80081E30
    {syscall_handler, 0x6DC, 0},       // 80081E74
    {func_80081F64, 0x7CC, 0},         // 80081F64
    {func_80082088, 0x8F0, 0},         // 80082088
    {ovl_relocate, 0xA64, 0},          // 800821FC
    {func_800822C0, 0xB28, 0},         // 800822C0
    {ovl_clear_bss, 0xBE8, 0},         // 80082380
    {_gsmaker_entrypoint_2, 0xDC0, 0}, // 80082558
    {_gsmaker_entrypoint_3, 0xDC8, 0}, // 80082560
};
FuncEntry heap_functions[] = {{normal_entry, 0, 0}, {other_entry, 0x20, 0}};
// O11 phase 2b: a declared double of the 708 resident stub. A generated resident stub body is exactly one dispatcher
// call with its own PC (the actual _gsmaker_entrypoint_2/3 subjects of this runner have that form); the 708 stub's unit
// is not a pinned artifact of this fixture, so a declared double of that form is registered at 800888A8.
void resource_stub_double(uint8_t* rdram, recomp_context* ctx) {
    recomp_syscall_handler(rdram, ctx, int32_t(resource_stub));
}
FuncEntry resource_stub_functions[] = {{resource_stub_double, 0, 0}};
SectionTableEntry synthetic_sections[] = {
    {0x1000, resident_base, resident_size, resident_functions, 10, nullptr, 0, 0}, // VROM 1000..1DD0
    {0x2000, 0x80800000, 0x100, heap_functions, 2, nullptr, 0, 1},
    {0x3000, 0x80800000, 0x100, heap_functions, 2, nullptr, 0, 2},
    {0x4000, 0x80800000, 0x100, heap_functions, 2, nullptr, 0, 3},
    {0x5000, 0x80800000, 0x100, heap_functions, 2, nullptr, 0, 4},                 // O11 phase 2b: ID 708
    {resource_stub_section_rom, resource_stub, 8, resource_stub_functions, 1, nullptr, 0, 5}, // 708 resident stub
};
int synthetic_ids[709] = {-1, 1, 2, 3};

void initialize_runtime() {
    for (size_t id = 4; id < std::size(synthetic_ids); ++id) synthetic_ids[id] = -1;
    synthetic_ids[708] = int(resource_section_ordinal);
    recomp::overlays::register_overlays({synthetic_sections, std::size(synthetic_sections), std::size(synthetic_sections)},
                                        {synthetic_ids, std::size(synthetic_ids)});
    recomp::overlays::init_overlays();
    overlay_sections = synthetic_sections;
    overlay_ids = synthetic_ids;
}
void reset_case() {
    check(PendingOverlay::top == nullptr, "no pending frame survives a case");
    if (!loaded_sections.empty()) {
        uint32_t first = UINT32_MAX;
        uint32_t end = 0;
        for (const auto& loaded : loaded_sections) {
            const uint32_t start = uint32_t(loaded.loaded_ram_addr);
            first = std::min(first, start);
            end = std::max(end, start + synthetic_sections[loaded.section_table_index].size);
        }
        // Negative cases deliberately register overlapping synthetic sections.
        // Teardown removes their complete envelope through the actual API.
        runtime_unload_overlays(int32_t(first), end - first);
        check(loaded_sections.empty(), "actual API removes the synthetic section envelope");
    }
    test = TestState{};
    test.context.r29 = address(stack_top);
    test.context.r31 = address(caller_ra);
    test.context.r16 = 0x10101010;
    test.context.r17 = 0x11111111;
    test.context.r18 = 0x12121212;
    test.context.r19 = 0x13131313;
    test.context.r20 = 0x14141414;
    test.context.r21 = 0x15151515;
    test.context.r22 = 0x16161616;
    test.context.r23 = 0x17171717;
    test.context.r30 = 0x30303030;
    test.context.f20.u64 = 0x2020202020202020;
    test.context.f22.u64 = 0x2222222222222222;
    test.context.f24.u64 = 0x2424242424242424;
    test.context.f26.u64 = 0x2626262626262626;
    test.context.f28.u64 = 0x2828282828282828;
    test.context.f30.u64 = 0x3030303030303030;
    test.context.f_odd = &test.context.f0.u32h;
    test.context.status_reg = 0x34000000;
    word(stack_top - stack_bytes - 4, 0xA5A5B6B6);
    word(stack_top + 0x10, 0xC7C7D8D8);
    bulk_started = true;
    bulk_completed = true;
    active_sync = false;
    tidy_promoted = false;
    runtime_load_overlays(0x1000, int32_t(resident_base), resident_size);
}

void prepare_header(uint32_t header, unsigned id, unsigned index, uint8_t flags = 1, uint16_t age = 0) {
    half(header, 8);
    half(header + 2, 4);
    half(header + 4, 4);
    half(header + 6, 1);
    half(header + 8, 2);
    byte(header + 0xF, flags);
    half(header + 0x2C, id);
    half(header + 0x30, index);
    half(header + 0x32, age);
    const uint32_t table = header + 0x38;
    const uint32_t text = header + 0x40;
    word(header + 0x10, 0x3C090000 | (table >> 16));
    word(header + 0x14, 0x35290000 | (table & 0xFFFF));
    word(header + 0x18, 0x01095020);
    word(header + 0x1C, 0x8D4B0000);
    word(header + 0x20, 0x01600008);
    word(header + 0x24, 0xA520FFFA);
    word(header + 0x34, text);
    word(table, text);
    word(table + 4, text + 0x20);
    word(list_address + 4 * index, header);
    runtime_load_overlays(synthetic_sections[id].rom_addr, int32_t(text), 0x100);
}
void prepare_one(uint8_t flags = 1, uint16_t age = 0) {
    prepare_header(first_header, 1, 0, flags, age);
    word(count_address, 1);
}
void prepare_tidy() {
    test.thread = int32_t(0x80076A20);
    test.thread_id = 2;
    active_sync = true;
    tidy_promoted = true;
}
void check_saved(const recomp_context& before) {
    constexpr gpr recomp_context::* saved[] = {&recomp_context::r16, &recomp_context::r17,
        &recomp_context::r18, &recomp_context::r19, &recomp_context::r20, &recomp_context::r21,
        &recomp_context::r22, &recomp_context::r23, &recomp_context::r29, &recomp_context::r30, &recomp_context::r31};
    for (auto member : saved) check(test.context.*member == before.*member, "saved GPR preservation");
    constexpr fpr recomp_context::* floats[] = {&recomp_context::f20, &recomp_context::f22,
        &recomp_context::f24, &recomp_context::f26, &recomp_context::f28, &recomp_context::f30};
    for (auto member : floats) check((test.context.*member).u64 == (before.*member).u64, "saved FPR preservation");
    check(test.context.mips3_float_mode == 0 && test.context.f_odd == &test.context.f0.u32h,
          "FR0 carrier identity");
    check(test.context.status_reg == before.status_reg, "status preservation");
    check(word(stack_top - stack_bytes - 4) == 0xA5A5B6B6 && word(stack_top + 0x10) == 0xC7C7D8D8,
          "bounded stack guards");
}
void invoke(recomp_func_t* function, uint32_t argument = 0) {
    test.context.r4 = address(argument);
    const recomp_context before = test.context;
    function(test.memory.data(), &test.context);
    check_saved(before);
}
void expect_trace(std::initializer_list<const char*> expected) {
    std::vector<std::string> names;
    for (const char* name : expected) names.emplace_back(name);
    check(test.events == names, "exact operation order");
}
void expect_refusal(const char* reason, const std::function<void()>& operation) {
    const auto map_before = func_map;
    const auto memory_before = test.memory;
    const auto events_before = test.events;
    try { operation(); }
    catch (const Refusal& error) {
        check(error.what() == std::string(reason), "exact native refusal reason");
        check(func_map == map_before && test.memory == memory_before && test.events == events_before,
              "direct pre-publication refusal has no effects");
        return;
    }
    throw std::runtime_error("expected native refusal was not raised");
}
}

namespace ultramodern { PTR(OSThread) this_thread() { return test.thread; } }
// A query of the tidy thread from another current thread reads the declared tidy facts; every other query answers for
// the current thread, as before (O11-BULK-TEARDOWN).
OSId osGetThreadId(uint8_t*, PTR(OSThread) t) {
    return t == int32_t(0x80076A20) && t != test.thread ? test.tidy_id : test.thread_id;
}
OSPri osGetThreadPri(uint8_t*, PTR(OSThread) t) {
    return t == int32_t(0x80076A20) && t != test.thread ? test.tidy_priority : test.priority;
}

extern "C" void load_overlays(uint32_t rom, int32_t ram, uint32_t size) {
    {
        const FreshNormalReady* window = fresh_normal_ready;
        const PendingOverlay* top = PendingOverlay::top;
        o11_publications.push_back({window != nullptr,
            top && !top->alternate && top->phase == PendingOverlay::Phase::awaiting, top && top->alternate,
            window != nullptr && window->alternate,
            window ? window->h : 0, window ? window->id : 0, window ? window->text : 0, window ? window->ordinal : 0});
    }
    if (o11_during_publish) o11_during_publish();
    test.events.push_back("publish");
    if (test.fail_load) throw ProviderFailure("load");
    runtime_load_overlays(rom, ram, size);
}
extern "C" void unload_overlays(int32_t ram, uint32_t size) {
    test.events.push_back("unpublish");
    if (test.fail_unload) throw ProviderFailure("unload");
    runtime_unload_overlays(ram, size);
}
void camera_validate_published_section(const SectionTableEntry& section, uint32_t text) {
    check(&section == &synthetic_sections[test.expected_camera_section] &&
          text == test.expected_camera_text, "camera observes the expected section and text base");
    check(uint32_t(section_addresses[section.index]) == text, "camera observation follows real publication");
    check(!test.events.empty() && test.events.back() == "publish", "camera ordering");
    test.events.push_back("camera");
    if (o11_after_camera) o11_after_camera();
}
void func_800A9F30(uint8_t*, recomp_context* ctx) {
    ++test.getter_calls;
    ctx->r2 = test.state_result;
}
void func_80081AA4(uint8_t*, recomp_context* ctx) {
    ++test.lookup_calls;
    check(uint32_t(ctx->r4) == stub_address, "forced lookup argument");
    ctx->r2 = address(test.lookup_result);
}
void is_prev_free(uint8_t*, recomp_context* ctx) {
    ++test.previous_calls;
    check(word(busy_address) == 1 && word(list_address + 4 * word(cursor_address)) == uint32_t(ctx->r4),
          "prev-free sees current cursor while busy");
    ctx->r2 = test.previous_free;
}
void ovl_reset_syscalls(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t header = uint32_t(ctx->r4);
    check(uint32_t(ctx->r5) == 1, "reset bit from flags and BSS");
    check(word(list_address + 4 * half(header + 0x30)) == header, "reset precedes removal");
    test.events.push_back("reset");
    if (test.reset_alt_stub && header == second_header) {
        word(stub_address, (2 << 6) | (1 << 25) | 0xC);
    }
    if (test.reset_stub && header == test.reset_stub_header) {
        word(test.reset_stub, syscall_stub(test.reset_stub_id, 1)); // declared restoration, reset bit 1
    }
    if (test.during_reset) test.during_reset(rdram, ctx, header);
    ctx->r4 = address(0xBAD0A000);
    ctx->r5 = address(0xBAD0A100);
    ctx->r8 = address(0xBAD08000);
    ctx->r9 = address(0xBAD09000);
    ctx->r2 = address(0xBAD02000);
    ctx->r3 = address(0xBAD03000);
    ctx->f0.u64 = 0xBAD0BAD0BAD0BAD0ull;
    ctx->f2.u64 = 0xBAD2BAD2BAD2BAD2ull;
}
namespace {
// Defined with the fresh-family helpers below.
void check_fresh_unpublished(const char* description);
bool last_event_is(const char* name);
}
void heap_free(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t header = uint32_t(ctx->r4);
    if (test.load.active) {
        // Active load script: the only legal free is the load's exact live compressed scratch.
        // Release only; no storage, list or provider effect.
        const LoadScript& script = test.load;
        const uint32_t bss = script.header + fresh_rom_size;
        check(script.scratch_live && header == script.scratch, "active-load free names the exact live scratch block");
        check(last_event_is("crc2"), "scratch free follows CRC2");
        check(word(script.header) == 0x00100000 && word(script.header + 4) == 0x00000001 &&
              word(script.header + 8) == 0x00010001 && word(script.header + 0xC) == compressed_word3,
              "actual XOR stores restored header words 0 and 2 before the scratch free");
        check(word(bss) == 0xEEEEEEEE && word(bss + 12) == 0xEEEEEEEE, "BSS still uncleared at the scratch free");
        check(word(count_address) == script.count && word(list_address + 4 * script.count) == 0,
              "list and count unchanged at the scratch free");
        check(word(script.scratch - 4) == 0x6D6D6D6D && word(script.scratch + script.rom_size) == 0x6E6E6E6E,
              "guards outside the scratch block");
        check_fresh_unpublished("scratch free precedes first heap publication");
        test.events.push_back("free-scratch");
        test.load.scratch_live = false;
        poison_volatile(ctx);
        return;
    }
    if (test.pressure.active) {
        // Pressure-active recording boundary. The actual unload already cleared the old tail slot and the actual
        // native prefree already unpublished the section: check that frontier, record, then forward the same
        // RDRAM/context to actual heap_free, which owns used accounting, insertion and merging. Its effects stand.
        check(word(list_address + 4 * word(count_address)) == 0, "pressure: old tail slot is cleared before actual free");
        const unsigned id = half(header + 0x2C);
        check(id < std::size(synthetic_sections) &&
              uint32_t(section_addresses[synthetic_sections[id].index]) == 0x80800000 &&
              !func_map.contains(int32_t(header + 0x40)) && !func_map.contains(int32_t(header + 0x60)),
              "pressure: real unpublication precedes actual heap_free");
        test.events.push_back("free");
        test.freed.push_back(header);
        ++test.pressure.actual_free_entries;
        o12_actual_heap_free(rdram, ctx);
        if (test.pressure.after_actual_free) test.pressure.after_actual_free();
        return;
    }
    check(word(list_address + 4 * word(count_address)) == 0, "old tail slot is cleared before free");
    const unsigned id = half(header + 0x2C);
    check(section_addresses[synthetic_sections[synthetic_ids[id]].index] == int32_t(0x80800000),
          "real unpublication precedes free");
    test.events.push_back("free");
    test.freed.push_back(header);
    ctx->r4 = address(0xBAD0A000);
    ctx->r2 = address(0xBAD02000);
}
void defrag(uint8_t*, recomp_context* ctx) {
    ++test.allocator_calls;
    check(word(busy_address) == 1, "allocator runs while busy");
    const uint32_t old = uint32_t(ctx->r4);
    check(word(list_address + 4 * word(cursor_address)) == old, "allocator sees old list slot");
    test.allocator_visits.emplace_back(word(cursor_address), old);
    test.events.push_back("allocate");
    uint32_t next = test.move_destination ? test.move_destination : old;
    test.allocated_from = old;
    if (next != old) {
        std::memcpy(test.memory.data() + next - 0x80000000, test.memory.data() + old - 0x80000000, 0x150);
        std::memset(test.memory.data() + old - 0x80000000, 0xDD, 0x150);
    }
    poison_volatile(ctx);
    ctx->r2 = address(next);
}
void ovl_shift(uint8_t*, recomp_context* ctx) {
    ++test.shift_calls;
    const uint32_t next = uint32_t(ctx->r4);
    const int32_t delta = int32_t(ctx->r5);
    check(next == test.move_destination && int64_t(next) - test.allocated_from == delta, "shift exact allocation/delta");
    check(word(list_address + 4 * word(cursor_address)) == test.allocated_from, "shift precedes list store");
    test.events.push_back("shift");
    word(next + 0x34, word(next + 0x34) + delta);
    word(next + 0x38, word(next + 0x38) + delta);
    word(next + 0x3C, word(next + 0x3C) + delta);
    const uint32_t table = next + 0x38;
    word(next + 0x10, 0x3C090000 | (table >> 16));
    word(next + 0x14, 0x35290000 | (table & 0xFFFF));
    poison_volatile(ctx);
}

namespace {
// Fresh-normal family helpers: authored data and literal stage expectations only.
void store_be(std::span<uint8_t> bytes, uint32_t offset, uint32_t value) {
    check(offset + 4 <= bytes.size(), "authored word inside its byte vector");
    for (uint32_t i = 0; i < 4; ++i) {
        bytes[offset + i] = uint8_t(value >> (24 - 8 * i));
    }
}
void rom_word(uint32_t offset, uint32_t value) {
    store_be(test.rom, offset, value);
}
uint32_t rom_read(uint32_t offset) {
    return uint32_t(test.rom.at(offset)) << 24 | uint32_t(test.rom.at(offset + 1)) << 16 |
           uint32_t(test.rom.at(offset + 2)) << 8 | uint32_t(test.rom.at(offset + 3));
}
constexpr uint32_t inert_text_word(uint32_t offset) { return 0x7E000000u | offset; }
// The one valid decoded layout shared by the uncompressed and compressed encodings
// (FRESH_HANDLER_SYNTHETIC_CONTRACT_01): bytes H+0..H+0x140 before BSS.
void author_fresh_image(std::span<uint8_t> image, uint32_t word3) {
    check(image.size() == fresh_rom_size, "authored image spans header, prefix and text");
    store_be(image, 0x00, 0x00100000); // text 16 blocks, rodata 0
    store_be(image, 0x04, 0x00000001); // data 0, BSS 1 block
    store_be(image, 0x08, 0x00010001); // 1 entrypoint, 1 short relocation
    store_be(image, 0x0C, word3);      // 0 long relocations, name 0, flags byte
    // +0x10..+0x27 (no thunk), +0x34 text_start offset 0 and +0x38 entry0 offset 0 stay zero.
    store_be(image, 0x2C, 0x71717272); // ID/group sentinels for the handler's writes
    store_be(image, 0x30, 0x73737474); // index/age sentinels for load/thunk writes
    store_be(image, 0x3C, 0x00040000); // short record (4 | type0) XOR key0, text+4
    for (uint32_t offset = 0; offset < 0x100; offset += 4) {
        store_be(image, 0x40 + offset, inert_text_word(offset)); // inert data, never executed
    }
    store_be(image, 0x44, 0x10);       // relative word; relocated value is text+0x10
}
std::span<uint8_t> fresh_rom_image() {
    return std::span<uint8_t>(test.rom).subspan(fresh_rom_body, fresh_rom_size);
}
void require_fresh_service(const char* service) {
    if (!test.load.active) throw std::runtime_error(std::string("loader service outside an active load script: ") + service);
}
// O11 phase 2a: every check below is scoped to the active script's one image and to the events and publications since
// that load started (test.load.event_base, test.publications_before).
void check_fresh_unpublished(const char* description) {
    const LoadScript& script = test.load;
    check(uint32_t(section_addresses[synthetic_sections[script.section ? script.section : script.id].index]) == 0x80800000 &&
          !func_map.contains(int32_t(script.header + 0x40)) && overlay_publications == test.publications_before &&
          std::count(test.events.begin() + std::ptrdiff_t(script.event_base), test.events.end(), "publish") == 0,
          description);
}
// State the actual preparation chain has produced by the relocation text cache operation.
void check_fresh_loaded_image() {
    const LoadScript& script = test.load;
    const uint32_t h = script.header;
    const uint32_t text = h + 0x40, bss = h + 0x140;
    check(word(h) == 0x00100000 && word(h + 4) == 0x00000001 &&
          word(h + 8) == 0x00010001 && word(h + 0xC) == script.header_word3,
          "DMA, or header copy/decode plus the actual XOR stores, produced the authored header");
    check(word(count_address) == script.count + 1 && word(list_address + 4 * script.count) == h &&
          word(list_address + 4 * (script.count + 1)) == 0 && half(h + 0x30) == script.count,
          "actual ovl_load list append, signed index and count");
    if (half(h + 0x2C) != script.id || half(h + 0x2E) != script.syscall_index)
        throw std::runtime_error("actual handler ID " + std::to_string(half(h + 0x2C)) + " and syscall index " +
                                 std::to_string(half(h + 0x2E)) + " are not this load's");
    check(word(bss) == 0 && word(bss + 4) == 0 && word(bss + 8) == 0 && word(bss + 12) == 0,
          "actual ovl_clear_bss zeroed the 16-byte BSS");
    check(word(h + 0x38) == text && word(h + 0x34) == text, "actual relocator entry0 and text_start");
    check(word(text + 4) == text + 0x10, "actual type0 short relocation");
    check(word(text) == inert_text_word(0) && word(text + 8) == inert_text_word(8) &&
          word(text + 0xFC) == inert_text_word(0xFC), "inert synthetic text outside the record unchanged");
    check(word(h - 4) == 0x6B6B6B6B && word(h + fresh_allocation) == 0x6C6C6C6C,
          "allocation guards outside the 0x150-byte block");
}
void check_fresh_thunk() {
    const LoadScript& script = test.load;
    const auto thunk = script.alternate ? alternate_thunk(script.header + 0x40, script.caller)
                                        : normal_thunk(script.header + 0x38);
    for (uint32_t i = 0; i < thunk.size(); ++i)
        check(word(script.header + 0x10 + 4 * i) == thunk[i],
              script.alternate ? "actual copier installed the patched ALT thunk"
                               : "actual copier installed the patched normal thunk");
    check(word(normal_template) == 0x3C090000 && word(normal_template + 4) == 0x35290000,
          "resident template keeps its unpatched operands");
    if (script.alternate) {
        const auto authored = alternate_thunk(0, 0);
        for (uint32_t i = 0; i < authored.size(); ++i)
            check(word(alternate_template + 4 * i) == authored[i], "declared ALT template unchanged by the copier");
    }
}
void check_fresh_stub_group(uint32_t first_word, const char* description) {
    const LoadScript& script = test.load;
    check(word(script.stub) == first_word && word(script.stub + 4) == script.delay, description);
    if (script.exact_neighbors) {
        check(script.stub == fresh_stub && word(fresh_stub - 8) == ((3u << 6) | 0xC) &&
              word(fresh_stub - 4) == 0x20080008 && word(fresh_stub + 8) == ((2u << 6) | 0xC) &&
              word(fresh_stub + 12) == 0x20080004, "guard and following stub outside the one rewritten group");
    } else {
        check(word(script.stub - 8) == script.neighbors[0] && word(script.stub - 4) == script.neighbors[1] &&
              word(script.stub + 8) == script.neighbors[2] && word(script.stub + 12) == script.neighbors[3],
              "stub words around this load's one group unchanged since the load started");
    }
}
const char* fresh_cache_region(uint32_t start, uint32_t size) {
    const LoadScript& script = test.load;
    if (start == script.header + 0x40 && size == 0x100) return "text";
    if (start == script.header + 0x10 && size == 24) return "thunk";
    if (start == script.stub && size == 8) return "group";
    throw std::runtime_error("cache range is not the recipe's text, thunk or one stub group");
}
void check_fresh_cache_stage(const std::string& region) {
    const LoadScript& script = test.load;
    check_fresh_unpublished("heap section stays nominal through every preparation cache operation");
    check_fresh_loaded_image();
    if (region == "text") {
        for (uint32_t offset = 0x10; offset < 0x28; offset += 4)
            check(word(script.header + offset) == 0, "relocation text cache precedes thunk installation");
        check_fresh_stub_group(script.descriptor, "relocation text cache precedes stub rewrite");
    } else if (region == "thunk") {
        check_fresh_thunk();
        check_fresh_stub_group(script.descriptor, "thunk cache precedes stub rewrite");
    } else {
        check_fresh_thunk();
        check_fresh_stub_group(stub_jump(script.header), "group cache follows the jump rewrite with retained delay");
    }
}
[[noreturn]] void compressed_path(const char* service) {
    throw std::runtime_error(std::string("unexpected compressed-path ") + service);
}
void require_compressed_service(const char* service) {
    require_fresh_service(service);
    if (!test.load.compressed) {
        compressed_path(service);
    }
}
bool last_event_is(const char* name) {
    return !test.events.empty() && test.events.back() == name;
}
}

// Fresh-path storage services: capture arguments, record, perform only the declared effect,
// then use the existing legal volatile poison and declared return.
void rom_read_word(uint8_t*, recomp_context* ctx) {
    require_fresh_service("rom_read_word");
    const uint32_t source = uint32_t(ctx->r4);
    const uint32_t out = uint32_t(ctx->r5);
    check(!(source & 3) && source + 4 <= test.rom.size(), "ROM word inside the authored vector");
    check(!(out & 3) && out >= stack_top - stack_bytes && out < stack_top, "ROM word output in the guest loader frame");
    check_fresh_unpublished("ROM reads precede first heap publication");
    char name[16];
    std::snprintf(name, sizeof(name), "read %X", unsigned(source));
    test.events.push_back(name);
    word(out, rom_read(source));
    poison_volatile(ctx);
}
void heap_alloc_sided(uint8_t*, recomp_context* ctx) {
    require_fresh_service("heap_alloc_sided");
    const uint32_t size = uint32_t(ctx->r4);
    const uint32_t side = uint32_t(ctx->r5);
    const LoadScript& script = test.load;
    if (size != script.request || side != script.side)
        throw std::runtime_error("primary allocation request " + std::to_string(size) + " bytes, side " +
                                 std::to_string(side) + " is not this load's");
    check(std::count(test.events.begin() + std::ptrdiff_t(script.event_base), test.events.end(), "alloc-sided") == 0,
          "one primary allocation request per load, no retry or fallback");
    check(word(count_address) == script.count && word(list_address + 4 * script.count) == 0,
          "allocation precedes the actual list append");
    check(!(script.poison_backing && script.header == 0), "a NULL result has no scripted backing to poison");
    check_fresh_unpublished("allocation precedes first heap publication");
    test.events.push_back("alloc-sided");
    // Scripted storage only: poison the fixed backing; no header, BSS, list, entry or thunk.
    if (script.poison_backing) {
        std::memset(test.memory.data() + (script.header - 0x80000000), 0xEE, script.backing);
    }
    poison_volatile(ctx);
    ctx->r2 = address(script.header);
}
void func_8001B3B0(uint8_t*, recomp_context* ctx) {
    require_fresh_service("func_8001B3B0");
    const uint32_t allocation = uint32_t(ctx->r4);
    check(allocation == test.load.header, "allocation mark receives the scripted allocation result");
    check(last_event_is("alloc-sided"), "allocation mark immediately follows the primary allocation");
    check_fresh_unpublished("allocation hint precedes first heap publication");
    test.events.push_back("alloc-hint"); // Record only; no flag-byte effect.
    if (allocation == 0) {
        // Declared observation stop before the actual leaf would dereference NULL.
        throw NullMarkStop("mark(NULL) observation stop");
    }
    poison_volatile(ctx);
}
void rom_dma_read(uint8_t*, recomp_context* ctx) {
    require_fresh_service("rom_dma_read");
    const uint32_t destination = uint32_t(ctx->r4);
    const uint32_t source = uint32_t(ctx->r5);
    const uint32_t size = uint32_t(ctx->r6);
    const LoadScript& script = test.load;
    const bool to_scratch = script.compressed;
    const uint32_t expected_destination = to_scratch ? script.scratch : script.header;
    const uint32_t capacity = to_scratch ? script.rom_size : script.backing;
    check(destination == expected_destination && source == script.rom_start && size == script.rom_size,
          "DMA of the authored ROM extent into its declared destination");
    check(source + size <= test.rom.size() && size <= capacity, "DMA inside the ROM vector and the scripted storage");
    check(last_event_is(to_scratch ? "alloc-scratch" : "alloc-hint"), "DMA follows its storage");
    const bool poisoned_tail = !to_scratch && script.poison_backing && size + 4 <= script.backing;
    if (poisoned_tail) {
        check(word(destination + size) == 0xEEEEEEEE, "DMA receives poisoned storage beyond its extent");
    }
    check_fresh_unpublished("DMA precedes first heap publication");
    test.events.push_back(to_scratch ? "dma scratch" : "dma");
    for (uint32_t i = 0; i < size; ++i) {
        byte(destination + i, test.rom[source + i]);
    }
    if (poisoned_tail) {
        check(word(destination + size) == 0xEEEEEEEE, "DMA leaves storage beyond its extent, including BSS, for later owners");
    }
    poison_volatile(ctx);
}
// Compressed-only services: each fails outside the compressed load script, consumes its
// arguments before legal volatile poisoning and returns only its declared result. None performs
// the load's XOR, BSS clear, list append, index/count store, relocation, thunk, stub or publication.
void heap_alloc(uint8_t*, recomp_context* ctx) {
    require_compressed_service("heap_alloc");
    const uint32_t size = uint32_t(ctx->r4);
    LoadScript& script = test.load;
    check(size == script.rom_size, "scratch request is the compressed ROM extent");
    check(!script.scratch_live && last_event_is("alloc-hint"), "one scratch allocation after the primary mark");
    check(word(count_address) == script.count && word(list_address + 4 * script.count) == 0,
          "scratch allocation precedes the actual list append");
    check_fresh_unpublished("scratch allocation precedes first heap publication");
    test.events.push_back("alloc-scratch");
    // Scripted scratch storage at a distinct fixed address; its guards lie outside the block.
    std::memset(test.memory.data() + (script.scratch - 0x80000000), 0xCC, script.rom_size);
    script.scratch_live = true;
    poison_volatile(ctx);
    ctx->r2 = address(script.scratch);
}
void _bcopy(uint8_t*, recomp_context* ctx) {
    require_compressed_service("_bcopy");
    const uint32_t source = uint32_t(ctx->r4);
    const uint32_t destination = uint32_t(ctx->r5);
    const uint32_t length = uint32_t(ctx->r6);
    const LoadScript& script = test.load;
    check(source == script.scratch && destination == script.header && length == 16,
          "header copy of exactly 16 bytes from scratch to the allocation");
    check(script.scratch_live && last_event_is("dma scratch"), "header copy follows the scratch DMA");
    check_fresh_unpublished("header copy precedes first heap publication");
    test.events.push_back("copy-header");
    // Copy only, no XOR: the actual load owns the CRC stores.
    for (uint32_t offset = 0; offset < length; offset += 4) {
        word(destination + offset, word(source + offset));
    }
    poison_volatile(ctx);
}
void func_8001C2AC(uint8_t*, recomp_context* ctx) {
    require_compressed_service("func_8001C2AC");
    const uint32_t source = uint32_t(ctx->r4);
    const uint32_t destination = uint32_t(ctx->r5);
    const LoadScript& script = test.load;
    const uint32_t bss = script.header + fresh_rom_size;
    check(source == script.scratch + 16 && destination == script.header + 16,
          "decoder reads scratch+16 and writes header+16");
    check(script.scratch_live && last_event_is("copy-header"), "decode follows the header copy");
    check(word(script.header) == encoded_word0 && word(script.header + 4) == 0x00000001 &&
          word(script.header + 8) == encoded_word2 && word(script.header + 0xC) == compressed_word3,
          "decoder sees the stored encoded header");
    check_fresh_unpublished("decode precedes first heap publication");
    test.events.push_back("decode");
    // Scripted boundary, not a codec: exactly the authored decoded bytes H+16..H+0x140.
    for (uint32_t i = 0; i < script.decoded.size(); ++i) {
        byte(destination + i, script.decoded[i]);
    }
    check(word(bss) == 0xEEEEEEEE && word(bss + 12) == 0xEEEEEEEE,
          "decoder leaves BSS for the actual ovl_clear_bss");
    poison_volatile(ctx);
    // Synthetic fault injection: the actual wrapper returns 0 and the load ignores v0.
    ctx->r2 = address(script.decoder_result);
}
void func_8001C26C(uint8_t*, recomp_context* ctx) {
    require_compressed_service("func_8001C26C");
    check(last_event_is("decode"), "CRC1 follows the decode");
    check(word(test.load.header) == encoded_word0 && word(test.load.header + 8) == encoded_word2,
          "CRC1 precedes the actual header XOR stores");
    check_fresh_unpublished("CRC1 precedes first heap publication");
    test.events.push_back("crc1");
    poison_volatile(ctx);
    ctx->r2 = address(crc1_result);
}
void func_8001C28C(uint8_t*, recomp_context* ctx) {
    require_compressed_service("func_8001C28C");
    check(last_event_is("crc1"), "CRC2 follows CRC1");
    check(word(test.load.header) == encoded_word0 && word(test.load.header + 8) == encoded_word2,
          "CRC2 entry still sees both encoded header words");
    check_fresh_unpublished("CRC2 precedes first heap publication");
    test.events.push_back("crc2");
    // Poison caller-saved state, including any CRC1 copy, before the declared v0 result.
    poison_volatile(ctx);
    ctx->r2 = address(crc2_result);
}
// The current runtime PI and cache implementations are no-ops (pi.cpp, ultra_translation.cpp).
// These recorders therefore change neither the context nor guest RAM.
extern "C" void __osPiGetAccess_recomp(uint8_t*, recomp_context*) {
    require_fresh_service("__osPiGetAccess");
    check(!test.pi_held, "PI acquire is not nested");
    check_fresh_unpublished("PI acquire precedes first heap publication");
    test.pi_held = true;
    test.events.push_back("pi-get");
}
extern "C" void __osPiRelAccess_recomp(uint8_t*, recomp_context*) {
    require_fresh_service("__osPiRelAccess");
    check(test.pi_held, "PI release follows acquire");
    check_fresh_unpublished("PI release precedes first heap publication");
    test.pi_held = false;
    test.events.push_back("pi-release");
}
extern "C" int32_t baseline_overlay_hardware_word(uint32_t location) {
    require_fresh_service("baseline_overlay_hardware_word");
    check(test.pi_held && location == test.load.key_address,
          "short-relocation key read at (B0000000 | ID << 2) + 0x40 for this load's ID under PI access");
    check_fresh_unpublished("key read precedes first heap publication");
    test.events.push_back("key");
    return 0; // Ordinary scalar key 0; no context or RAM effect.
}
extern "C" void osWritebackDCache_recomp(uint8_t*, recomp_context* ctx) {
    require_fresh_service("osWritebackDCache");
    const uint32_t start = uint32_t(ctx->r4);
    const uint32_t size = uint32_t(ctx->r5);
    check(!test.cache_open, "writeback opens one cache pair");
    const std::string region = fresh_cache_region(start, size);
    check_fresh_cache_stage(region);
    test.events.push_back("writeback " + region);
    test.cache_open = true;
    test.cache_start = start;
    test.cache_size = size;
}
extern "C" void osInvalICache_recomp(uint8_t*, recomp_context* ctx) {
    require_fresh_service("osInvalICache");
    check(test.cache_open && uint32_t(ctx->r4) == test.cache_start && uint32_t(ctx->r5) == test.cache_size,
          "invalidation reuses the paired writeback's actual a0/a1");
    test.events.push_back("invalidate " + std::string(fresh_cache_region(test.cache_start, test.cache_size)));
    test.cache_open = false;
    if (o11_after_invalidate) o11_after_invalidate(fresh_cache_region(test.cache_start, test.cache_size));
}

namespace {
void age_cases() {
    reset_case();
    invoke(func_8008160C, 2);
    check(test.getter_calls == 1 && test.events.empty(), "empty age scan still calls getter");
    reset_case();
    prepare_one(3, 3);
    invoke(func_8008160C, 2);
    check(test.freed == std::vector<uint32_t>{first_header} && word(count_address) == 0, "mode2 qualifying eviction");
    expect_trace({"reset", "unpublish", "free"});
    reset_case();
    prepare_header(first_header, 1, 0, 1, 30);
    prepare_header(second_header, 2, 1, 1, 30);
    word(count_address, 2);
    invoke(func_8008160C);
    check(word(count_address) == 0 && test.freed.size() == 2, "age removal revisits swapped tail");
    reset_case();
    prepare_one(1, 5);
    invoke(func_8008160C);
    check(half(first_header + 0x32) == 6 && word(count_address) == 1 && test.events.empty(), "no invented age-six eviction");
    reset_case();
    prepare_one(1, 0x7FFF);
    invoke(func_8008160C);
    check(half(first_header + 0x32) == 0x8000 && test.events.empty(), "signed16 age wrap");
    reset_case();
    prepare_one(7, 3);
    invoke(func_8008160C, 2);
    check(test.events.empty() && word(count_address) == 1, "protected return keeps publication");
    reset_case();
    prepare_header(first_header, 1, 0, 3, 2);
    prepare_header(second_header, 2, 1, 1, 3);
    word(count_address, 2);
    invoke(func_8008160C, 2);
    check(half(first_header + 0x32) == 2 && half(second_header + 0x32) == 3 && test.events.empty(),
          "mode2 neither increments age nor ignores its flag threshold");
}
void bulk_and_forced_cases() {
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    bulk_completed = false;
    invoke(func_80081744);
    check(word(count_address) == 0 && test.freed.size() == 2, "bulk removes every unprotected record");
    expect_trace({"reset", "unpublish", "free", "reset", "unpublish", "free"});
    reset_case();
    invoke(func_800819B4, stub_address);
    check(test.lookup_calls == 1 && test.events.empty(), "forced lookup miss");
    reset_case();
    prepare_one();
    test.lookup_result = first_header;
    invoke(func_800819B4, stub_address);
    check(test.freed == std::vector<uint32_t>{first_header}, "forced lookup hit");
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    prepare_header(third_header, 3, 2);
    word(count_address, 3);
    test.lookup_result = second_header;
    invoke(func_800819B4, stub_address);
    check(test.freed == std::vector<uint32_t>{second_header} && word(count_address) == 2 &&
          word(list_address) == first_header && word(list_address + 4) == third_header &&
          half(third_header + 0x30) == 1, "forced nonzero index removes and swaps the actual located slot");
    check(get_function(int32_t(first_header + 0x40)) == normal_entry &&
          get_function(int32_t(third_header + 0x40)) == normal_entry &&
          !func_map.contains(int32_t(second_header + 0x40)), "forced nonzero removal preserves unrelated providers");
    expect_trace({"reset", "unpublish", "free"});
}
void defrag_cases() {
    // N1: the tidy mover object with another current label (priority 35 and episode unchanged): the actual move.
    reset_case();
    prepare_one();
    prepare_tidy();
    test.thread_id = 6;
    test.move_destination = moved_header;
    test.expected_camera_section = 1;
    test.expected_camera_text = moved_header + 0x40;
    invoke(defragment_overlays);
    check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header,
          "N1 label only: the tidy mover stores the moved allocation");
    check(!func_map.contains(int32_t(first_header + 0x40)) && get_function(int32_t(moved_header + 0x40)) == normal_entry,
          "N1 label only: the tidy mover relocates the provider through the actual runtime");
    check(std::count(test.events.begin(), test.events.end(), "unpublish") == 1 &&
          std::count(test.events.begin(), test.events.end(), "publish") == 1,
          "N1 label only: the tidy mover unpublishes and publishes once");
    // N1 active35 retired: the same actual tidy-mover defrag with ONLY the mover's priority changed (35 -> 10, both inside
    // the gate-promoted active episode) has the same real effects: guest memory, events, freed list, allocator visits,
    // allocator/shift calls and the relocated provider.
    {
        struct MoveEffects {
            std::vector<uint8_t> memory;
            std::vector<std::string> events;
            std::vector<uint32_t> freed;
            std::vector<std::pair<uint32_t, uint32_t>> allocator_visits;
            unsigned allocator_calls, shift_calls;
            bool operator==(const MoveEffects&) const = default;
        };
        const auto tidy_move = [](int priority) {
            reset_case();
            prepare_one();
            prepare_tidy();
            test.thread_id = 6;
            test.priority = priority;
            test.move_destination = moved_header;
            test.expected_camera_section = 1;
            test.expected_camera_text = moved_header + 0x40;
            invoke(defragment_overlays);
            check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header &&
                  !func_map.contains(int32_t(first_header + 0x40)) && get_function(int32_t(moved_header + 0x40)) == normal_entry,
                  "active35 retired: the tidy mover stores the moved allocation and relocates the provider");
            return MoveEffects{test.memory, test.events, test.freed, test.allocator_visits, test.allocator_calls, test.shift_calls};
        };
        const MoveEffects baseline = tidy_move(35);
        check(tidy_move(10) == baseline, "active35 retired: the tidy mover at priority 10 has the baseline-35 real move effects");
    }
    reset_case();
    prepare_tidy();
    invoke(defragment_overlays);
    check(word(busy_address) == 0 && word(cursor_address) == 0 && test.events.empty(), "empty defrag releases busy flag");
    reset_case();
    prepare_one(1, 2);
    prepare_tidy();
    invoke(defragment_overlays);
    check(test.previous_calls == 15 && test.allocator_calls == 0 && word(busy_address) == 0, "fifteen prev-free skips without move fallthrough");
    reset_case();
    prepare_one(1, 2);
    prepare_tidy();
    test.previous_free = 1;
    invoke(defragment_overlays);
    check(test.previous_calls == 1 && word(count_address) == 0 && word(busy_address) == 0, "defrag unload then empty iterations");
    reset_case();
    prepare_one(0x11, 0);
    prepare_tidy();
    invoke(defragment_overlays);
    check(test.allocator_calls == 0 && test.events.empty(), "flag10 suppresses movement");
    reset_case();
    prepare_one();
    prepare_tidy();
    invoke(defragment_overlays);
    check(test.allocator_calls == 15 && test.shift_calls == 0 && word(list_address) == first_header,
          "same allocation stays published on fifteen iterations");
    check(std::count(test.events.begin(), test.events.end(), "publish") == 0 &&
          std::count(test.events.begin(), test.events.end(), "unpublish") == 0, "no-move has no provider mutation");
    reset_case();
    prepare_one();
    prepare_tidy();
    test.move_destination = moved_header;
    test.expected_camera_section = 1;
    test.expected_camera_text = moved_header + 0x40;
    invoke(defragment_overlays);
    check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header, "moved allocation stored by actual caller");
    check(word(first_header) == 0xDDDDDDDD && half(moved_header + 0x30) == 0, "old allocation poisoned without reread");
    check(!func_map.contains(int32_t(first_header + 0x40)) && !func_map.contains(int32_t(first_header + 0x60)) &&
          get_function(int32_t(moved_header + 0x40)) == normal_entry &&
          get_function(int32_t(moved_header + 0x60)) == other_entry, "actual runtime moves both providers");
    check(get_function(int32_t(0x80081E30)) == func_80081E30 && get_function(int32_t(0x80081E74)) == syscall_handler,
          "moving heap section preserves unrelated resident providers");
    std::vector<std::string> expected = {"allocate", "shift", "unpublish", "publish", "camera"};
    expected.insert(expected.end(), 14, "allocate");
    check(test.events == expected, "one move followed by fourteen unchanged allocations");

    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    prepare_header(third_header, 3, 2);
    word(count_address, 3);
    prepare_tidy();
    invoke(defragment_overlays);
    const std::vector<std::pair<uint32_t, uint32_t>> traversal = {
        {1, second_header}, {2, third_header}, {0, first_header},
        {1, second_header}, {2, third_header}, {0, first_header},
        {1, second_header}, {2, third_header}, {0, first_header},
        {1, second_header}, {2, third_header}, {0, first_header},
        {1, second_header}, {2, third_header}, {0, first_header},
    };
    check(test.allocator_visits == traversal && word(cursor_address) == 0 && word(busy_address) == 0,
          "defrag advances and wraps across all three eligible slots");

    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(third_header, 3, 2, 5);
    word(count_address, 3); // Slot one deliberately remains NULL.
    prepare_tidy();
    invoke(defragment_overlays);
    const std::vector<std::pair<uint32_t, uint32_t>> sparse_visits = {
        {0, first_header}, {0, first_header}, {0, first_header}, {0, first_header}, {0, first_header},
    };
    check(test.allocator_visits == sparse_visits && test.previous_calls == 0 && test.shift_calls == 0 &&
          word(cursor_address) == 0 && word(busy_address) == 0 && word(list_address + 4) == 0 &&
          word(list_address + 8) == third_header, "defrag skips NULL and protected slots while advancing");
    check(test.events == std::vector<std::string>(5, "allocate"), "skipped slots have no provider or allocator effects");
}
void lexical_nesting_case() {
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1, 5);
    word(count_address, 2);
    test.lookup_result = first_header;
    bool nested = false;
    test.during_reset = [&](uint8_t* rdram, recomp_context* outer, uint32_t header) {
        check(header == first_header && !nested, "one outer reset");
        nested = true;
        recomp_context inner = *outer;
        inner.f_odd = &inner.f0.u32h;
        inner.r4 = address(second_header);
        inner.r5 = 1;
        ovl_unload(rdram, &inner);
        check(uint32_t(inner.r2) == 0 && word(count_address) == 2 && test.freed.empty(),
              "protected inner ovl_unload returns 0 and changes nothing");
    };
    invoke(func_800819B4, stub_address);
    check(nested && word(count_address) == 1 && word(list_address) == second_header && half(second_header + 0x30) == 0,
          "outer unload performs swap after inner protected return");
}

// B10 L-native: a non-protected unload nested inside an enclosing unload's reset re-enters the check and prefree on
// main; the inner removal is checked and unpublished at its own prefree, and the enclosing removal then sees its list update.
void nested_removal_case() {
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    test.lookup_result = first_header;
    const unsigned before = overlay_unpublications;
    bool nested = false;
    test.during_reset = [&](uint8_t* rdram, recomp_context* outer, uint32_t header) {
        if (header != first_header) return;
        check(!nested, "one outer reset");
        nested = true;
        recomp_context inner = *outer;
        inner.f_odd = &inner.f0.u32h;
        inner.r4 = address(second_header);
        inner.r5 = 1;
        ovl_unload(rdram, &inner);
        check(word(count_address) == 1 && word(list_address + 4) == 0, "inner non-protected removal completes inside the outer reset");
    };
    invoke(func_800819B4, stub_address);
    check(nested && word(count_address) == 0 && test.freed == std::vector<uint32_t>{second_header, first_header} &&
          !func_map.contains(int32_t(first_header + 0x40)) && !func_map.contains(int32_t(second_header + 0x40)),
          "outer removal follows the nested removal; both providers unpublished");
    expect_trace({"reset", "reset", "unpublish", "free", "unpublish", "free"});
    check(overlay_unpublications == before + 2, "witness: one line per nested and enclosing removal");
}

void alternate_precedence_case() {
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    // Declared post-loader setup: ALT has joined the original list but is not
    // published until the actual native awaiting-reentry path runs.
    runtime_unload_overlays(int32_t(second_header + 0x40), 0x100);
    const uint32_t target = second_header + 0x40;
    test.expected_camera_section = 2;
    test.expected_camera_text = target;
    word(second_header + 0x10, 0x0C000000 | ((target & 0x0FFFFFFF) >> 2));
    word(second_header + 0x14, 0);
    word(second_header + 0x18, 0x0C02078C);
    word(second_header + 0x1C, 0);
    word(second_header + 0x20, caller_ra);
    word(second_header + 0x24, 0);
    word(stub_address, 0x08000000 | (((second_header + 0x10) & 0x0FFFFFFF) >> 2));
    word(stub_address + 4, 0x38080000);
    test.lookup_result = first_header;
    test.reset_alt_stub = true;
    bool ran = false;
    test.during_reset = [&](uint8_t* rdram, recomp_context* outer, uint32_t header) {
        if (header == second_header) return;
        check(header == first_header && !ran, "one outer reset contains ALT reentry");
        ran = true;
        recomp_context nested = *outer;
        nested.f_odd = &nested.f0.u32h;
        nested.r31 = address(caller_ra);
        const gpr supplied_sp = nested.r29;
        PendingOverlay pending(stub_address, 2, true, 1, caller_ra, 0x38080000);
        recomp_syscall_handler(rdram, &nested, int32_t(stub_address));
        check(pending.phase == PendingOverlay::Phase::done, "actual ALT reaches done through entry and wrapper");
        check(nested.r29 == supplied_sp && nested.r31 == address(caller_ra), "ALT real SP and caller RA restored");
        check(nested.r2 == address(0x87654321) && nested.r3 == address(0xABCDEF12) &&
              nested.f2.u64 == 0x1020304050607080ull, "ALT integer and F2 results preserved");
        check(nested.f0.u64 == ((uint64_t(second_header) << 32) | 1),
              "original wrapper F0 reload of the actual unload home-area stores");
    };
    invoke(func_800819B4, stub_address);
    check(ran && word(count_address) == 0 && test.freed == std::vector<uint32_t>{second_header, first_header},
          "ALT then outer unload removals");
    expect_trace({"reset", "publish", "camera", "entry", "reset", "unpublish", "free", "unpublish", "free"});
}

void prepare_direct_entry(uint8_t flags = 1) {
    reset_case();
    prepare_one(flags);
    test.context.r4 = address(first_header);
    test.context.r5 = 0;
}
void call_entry() {
    tooie_overlay_unload_check_recomp(test.memory.data(), &test.context);
}
// O11-BULK-TEARDOWN. The original func_800A7380 teardown (called by func_800A76F4 and func_800A7B24) and the
// func_800A76F4 call after its map load reach func_80081724 -> func_80081744 after the boot bulk completed, outside
// any A7350..A7358 episode (A7 src/core2/1E80A70.c). reset_case() leaves exactly that state (bulk_started and
// bulk_completed). The raw original bulk caller func_80081744 (G5+CTX) unloads every record through the actual
// ovl_unload policy and typed endpoints; the native stage guard admits BULK on the main thread with no carrier once the
// boot bulk has started.
void bulk_teardown_cases() {
    reset_case();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    invoke(func_80081744);
    check(word(count_address) == 0 && test.freed.size() == 2,
          "teardown bulk after the completed boot bulk removes every unprotected record");
    expect_trace({"reset", "unpublish", "free", "reset", "unpublish", "free"});
    prepare_direct_entry();
    test.context.r5 = 1;
    call_entry();
    check(test.events.empty(), "teardown BULK unload entry is admitted after the completed boot bulk");
    // B10 L-native: no bulk label or context is read; main is admitted, and a carrier of the removed section is refused
    // at prefree by the retained same-thread carrier guard.
    prepare_direct_entry();
    test.context.r5 = 1;
    bulk_started = false;
    bulk_completed = false;
    call_entry();
    check(test.events.empty(), "the check admits main without reading the bulk labels");
    prepare_direct_entry();
    test.context.r5 = 1;
    word(count_address, 0);
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        call_entry();
        expect_refusal("unload within active carrier section/ALT", [] {
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_direct_entry();
    test.context.r5 = 1;
    test.thread_id = 2;
    call_entry();   // N1: main address, label 2: admitted
    check(test.events.empty(), "N1 label only: the BULK unload entry admits main with label 2");
}
// O11-BULK-TEARDOWN (R21 review): continue the func_800A76F4 map change past the teardown bulk through the ACTUAL
// maintained A7350 and A7358 witnesses (baseline_stop_before_preworld_unload and baseline_bulk_returned, now in the
// native closure): A7380(1) teardown bulk -> A71E0 and A72A4's guest calls (which may load again) -> the repeat A7350
// snapshot -> the bulk -> A7358 -> A76F4's own func_80081724. The facts the repeat admission records (it requires only main, its frame window and completion) -- the tidy
// thread blocked receiving on 0x800769E0, both tidy queues empty, sync inactive, the busy and is-tidying flags clear, the
// tidy ID 2 and priority 10, the saved choice (0x18B, and 0x18C on the admitted repeat: recorded, not required) -- are DECLARED inputs here: this proves the admission and the
// registry/list agreement over them, not that the game is in that state at a real map change (boot B establishes that).
constexpr uint32_t main_frame_initial = 0x800456D0;  // the boot A7350 frame witness
constexpr uint32_t main_frame_repeat = 0x80045600;   // a later func_800A72A4 frame (no fixed witness)
void declare_idle_tidy(bool waiting_on_first = true) {
    uint8_t* rdram = test.memory.data();
    for (uint32_t q : {0x800769E0u, 0x80076A00u}) {
        word(q, 0);              // blocked receivers
        word(q + 8, 0);          // validCount: empty
        word(q + 16, 1);         // msgCount: one slot
        word(q + 20, q + 0x18);  // msg: its own storage
    }
    const uint32_t queue = waiting_on_first ? 0x800769E0 : 0x80076A00;
    auto* tidy = TO_PTR(OSThread, int32_t(0x80076A20));
    tidy->queue = int32_t(queue);
    tidy->next = 0;
    word(queue, 0x80076A20);
    word(busy_address, 0);
    word(0x800773E0, 0);
    word(0x800459CC, 0x18B);
    active_sync = false;
    test.tidy_id = 2;
    test.tidy_priority = 10;
}
void call_hook(void (*hook)(uint8_t*, recomp_context*), uint32_t sp) {
    recomp_context frame{};
    frame.r29 = address(sp);
    hook(test.memory.data(), &frame);
}
void bulk_repeat_admission_case() {
    const auto repeat_refusal = [](const char* reason) {
        expect_refusal(reason, [] { call_hook(baseline_stop_before_preworld_unload, main_frame_repeat); });
    };
    // 1. Boot: the first func_800A72A4 episode over two loaded records.
    reset_case();
    bulk_started = false;
    bulk_completed = false;
    declare_idle_tidy();
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    word(main_frame_initial + 0x20, 0x18B);
    word(main_frame_initial + 0x24, 0);
    call_hook(baseline_stop_before_preworld_unload, main_frame_initial);
    check(bulk_started && !bulk_completed, "boot A7350 opens the bulk episode");
    invoke(func_80081744);
    call_hook(baseline_bulk_returned, main_frame_initial);
    check(bulk_completed && word(count_address) == 0 && word(list_address) == 0, "boot A7358 returns with count 0");
    // 2. func_800A76F4: the func_800A7380(1) teardown bulk over the records loaded in the world.
    prepare_header(first_header, 1, 0);
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    invoke(func_80081744);
    check(bulk_completed && word(count_address) == 0, "the teardown bulk empties the list and keeps the completed boot bulk");
    // 3. func_800A71E0 and func_800A72A4's guest calls before A7350 may load again: the repeat snapshot is not empty.
    prepare_header(third_header, 3, 0);
    word(count_address, 1);
    // 4. The repeat A7350: the scheduler facts and the saved choice are recorded, not required; the episode order refuses.
    // Kept terms, independent of the scheduler-witness retirement: each refuses over the declared idle tidy, which the
    // pre- and post-retirement admissions both accept, and leaves the completed episode closed.
    declare_idle_tidy();
    test.thread = int32_t(0x8007D8B0);
    repeat_refusal("preworld terminal main thread");                        // N1: another thread object with the main label
    test.thread = int32_t(0x80045788);
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        repeat_refusal("original overlay lifetime/frame/SFX boundary");     // a pending overlay frame
    }
    expect_refusal("bulk main-local frame window", [] { call_hook(baseline_stop_before_preworld_unload, 0x807FFFE0); });
    check(bulk_started && bulk_completed, "the kept-term refusals leave the completed episode closed");
    declare_idle_tidy();
    bulk_completed = false;
    repeat_refusal("bulk prior completion admission");                     // an episode left open
    bulk_completed = true;
    word(count_address, 2);
    repeat_refusal("bulk list count/published heap section count");        // list and registry disagree
    word(count_address, 1);
    bulk_completed = true;                                                  // that refusal follows the episode reset
    declare_idle_tidy(false);
    word(0x800769E0 + 8, 1);
    active_sync = true;
    word(busy_address, 1);
    word(0x800773E0, 1);
    test.tidy_priority = 35;
    test.thread_id = 2; // N1 label only: A7350, the bulk and A7358 on the main object with label 2
    word(0x800459CC, 0x18C); // an alternate saved choice is recorded, not required
    call_hook(baseline_stop_before_preworld_unload, main_frame_repeat);
    check(bulk_started && !bulk_completed, "the repeat A7350 is admitted over a declared non-idle tidy and saved choice 0x18C");
    declare_idle_tidy();
    word(0x800459CC, 0x18C); // the same episode closes under the alternate saved choice
    // 5. A7358 requires count 0 at the return, not at the snapshot.
    expect_refusal("bulk genuine return/count/list/main admission",
                   [] { call_hook(baseline_bulk_returned, main_frame_repeat); });
    invoke(func_80081744);
    test.thread = int32_t(0x8007D8B0); // N1: another thread object with the main label refuses at A7358
    test.thread_id = 6;
    expect_refusal("bulk genuine return/count/list/main admission",
                   [] { call_hook(baseline_bulk_returned, main_frame_repeat); });
    test.thread = int32_t(0x80045788);
    test.thread_id = 2;
    call_hook(baseline_bulk_returned, main_frame_repeat);
    check(bulk_completed && word(count_address) == 0 && word(list_address) == 0 && word(0x800459CC) == 0x18C,
          "the repeat A7358 returns with count 0 under saved choice 0x18C");
    word(0x800459CC, 0x18B);
    test.thread_id = 6;
    // 6. func_800A76F4's own func_80081724 after the map load.
    prepare_header(first_header, 1, 0);
    word(count_address, 1);
    invoke(func_80081744);
    check(bulk_completed && word(count_address) == 0, "the post-load bulk after the repeat episode is admitted");
}
void prepare_direct_move() {
    reset_case();
    prepare_one();
    prepare_tidy();
    word(busy_address, 1);
    test.context.r4 = address(first_header);
    test.context.r5 = address(first_header + 0x40);
    test.context.r6 = address(first_header);
    test.context.r7 = 0;
}
void call_move_complete() {
    tooie_overlay_move_complete_recomp(test.memory.data(), &test.context);
}
void entry_and_prefree_guards() {
    // B10 L-native: the non-ALT check reads no origin, mode, cursor or bulk label (ordinary guest-call preconditions
    // are trusted); it admits by thread/episode only, at the check and again at prefree. G5+CTX: no guest context exists.
    prepare_direct_entry();
    test.context.r5 = 1;
    bulk_completed = false;
    call_entry();
    check(test.events.empty(), "main is admitted with any mode and bulk state");
    prepare_direct_entry();
    test.thread_id = 2;
    call_entry();              // N1: main address, label 2: admitted
    check(test.events.empty(), "N1 label only: the unload entry admits main with label 2");
    prepare_direct_entry();
    test.thread = int32_t(0x8007D8B0);
    test.thread_id = 6;
    expect_refusal("move first-sync/tidy/busy phase", call_entry);              // wrong thread: neither main nor tidy, with the main label
    prepare_direct_entry();
    prepare_tidy();
    word(busy_address, 1);
    call_entry();
    check(test.events.empty(), "tidy is admitted inside its checked sync episode");
    prepare_direct_entry();
    prepare_tidy();
    word(busy_address, 1);
    active_sync = false;
    expect_refusal("move first-sync/tidy/busy phase", call_entry);              // inactive tidy: sync not active
    prepare_direct_entry();
    prepare_tidy();
    word(busy_address, 1);
    word(count_address, 0);
    active_sync = false;
    expect_refusal("move first-sync/tidy/busy phase", [] {                      // inactive tidy, re-evaluated at prefree
        tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
    });
    prepare_direct_entry();
    test.thread = int32_t(0x8007D8B0);
    test.thread_id = 6;
    word(count_address, 0);
    expect_refusal("move first-sync/tidy/busy phase", [] {                      // wrong thread (main label) at prefree
        tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
    });
    prepare_direct_entry();
    {
        PendingOverlay pending(stub_address, 1, true, 1, caller_ra, 0);         // ALT precedence is unchanged
        pending.phase = PendingOverlay::Phase::wrapper;
        pending.h = second_header;
        expect_refusal("overlay callers unload inside ALT wrapper phase with other arguments", call_entry);
        word(count_address, 0);
        expect_refusal("alternate original prefree parent/count", [] {
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_direct_entry();
    {
        // N1: the ALT wrapper arguments on another thread object with the main label: the wrapper exception needs the
        // main object, so the check refuses and the prefree falls to the ordinary path, whose move phase refuses.
        PendingOverlay pending(stub_address, 1, true, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::wrapper;
        pending.h = first_header;
        test.context.r5 = 1;
        test.thread = int32_t(0x8007D8B0);
        test.thread_id = 6;
        expect_refusal("overlay callers unload inside ALT wrapper phase with other arguments", call_entry);
        word(count_address, 0);
        expect_refusal("move first-sync/tidy/busy phase", [] {
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_direct_entry();
    test.thread = int32_t(0x80076A20); // N1: the dispatcher refuses another thread object with the main label
    test.thread_id = 6;
    expect_refusal("normal overlay stub/main/live-address admission", [] {
        recomp_syscall_handler(test.memory.data(), &test.context, int32_t(stub_address));
    });

    prepare_direct_entry(5);
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        call_entry(); // A protected return never reaches the successful-free guard.
        check(test.events.empty(), "protected entry admits a carrier without unpublication");
    }
    prepare_direct_entry();
    // Exact prefree poststate for removing the sole record. This is direct-probe
    // setup; no execution double supplies a list transition.
    word(count_address, 0);
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        expect_refusal("unload within active carrier section/ALT", [] {
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_direct_entry();
    word(count_address, 0);
    word(list_address, second_header);
    expect_refusal("overlay callers prefree original swap-tail shape", [] {
        tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
    });
    prepare_direct_entry();
    word(count_address, 352);
    expect_refusal("overlay callers prefree header/count/protected state", [] {
        tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
    });
    prepare_direct_entry();
    word(count_address, 0);
    half(first_header + 0x30, 1);
    expect_refusal("overlay callers prefree compiled ID/index", [] {
        tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
    });
}

void movement_guards() {
    for (uint32_t invalid : {first_header + 1, 0x7FFFFFFCu, 0x80800000u}) {
        prepare_direct_move();
        test.context.r4 = address(invalid);
        expect_refusal("move old header numeric window", call_move_complete);
    }
    for (uint32_t invalid : {0x80800000u, 0x807FFF80u}) {
        prepare_direct_move();
        test.context.r5 = address(invalid);
        expect_refusal("move old text image window", call_move_complete);
    }
    prepare_direct_move();
    test.context.r7 = 1;
    expect_refusal("move join current original cursor", call_move_complete);
    prepare_direct_move();
    prepare_header(second_header, 2, 1);
    word(count_address, 2);
    test.context.r6 = address(second_header);
    expect_refusal("overlay callers list slot/header load index", call_move_complete);
    prepare_direct_move();
    half(first_header, 9);
    expect_refusal("overlay callers header/compiled geometry", call_move_complete);
    prepare_direct_move();
    word(first_header + 0x10, 0);
    expect_refusal("overlay callers NORMAL thunk", call_move_complete);
    prepare_direct_move();
    word(first_header + 0x38, first_header + 0x44);
    expect_refusal("overlay callers compiled entry target", call_move_complete);
    prepare_direct_move();
    test.context.r5 = address(first_header + 0x80);
    expect_refusal("move old published identity", call_move_complete);

    for (uint32_t offset : {0x80u, 0x100u}) {
        prepare_direct_move();
        runtime_load_overlays(0x3000, int32_t(first_header + 0x40 + offset), 0x100);
        expect_refusal("public unpublication overlaps/right-adjoins live section", [] {
            tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
        });
    }
    reset_case();
    constexpr uint32_t boundary_header = 0x807FFEC0;
    prepare_header(boundary_header, 1, 0);
    half(boundary_header + 6, 0); // Declared zero BSS permits the exact half-open boundary.
    word(count_address, 1);
    prepare_tidy();
    word(busy_address, 1);
    test.context.r4 = address(boundary_header);
    test.context.r5 = address(boundary_header + 0x40);
    test.context.r6 = address(boundary_header);
    test.context.r7 = 0;
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();
    check(test.events.empty(), "exact image end at 80800000 remains valid without other live intervals");

    prepare_direct_move();
    test.thread = int32_t(0x80045788);
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
    prepare_direct_move();
    test.thread_id = 6; // N1: the tidy object in its episode with another label: admitted
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();
    check(test.events.empty(), "N1 label only: the tidy mover arm admits both move imports for an unmoved record");
    prepare_direct_move();
    test.thread = int32_t(0x8007D8B0); // N1: another thread object with the tidy label and priority 35
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
    prepare_direct_move();
    test.priority = 10; // N1 active35 retired: the tidy mover at 10 in its promoted episode is admitted unchanged
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();
    check(test.events.empty(), "active35 retired: the tidy mover arm at priority 10 admits both move imports for an unmoved record");
    prepare_direct_move();
    active_sync = false;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
    prepare_direct_move();
    tidy_promoted = false;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
    prepare_direct_move();
    word(busy_address, 0);
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
}
// O11-MAIN-DEFRAG. A7 func_800A7840 (src/core2/1E80A70.c:298-303) runs do_tidy (func_800A7FD4, whose entry stores
// 80127650 = 1 at :589) -> defragment_overlays on the MAIN thread after func_80015410 returned, when tidy did not enter
// do_tidy this frame and the heap is fragmented. reset_case() leaves main (0x80045788, id 6), sync and promotion clear,
// the boot bulk completed and no carrier; the declared tidy ID 2 and priority 10 are tidy's demoted state after the sync
// (src/core1/1E2C940.c:253). These cases run the actual guest defragment_overlays and the actual typed unload and move
// imports on main. The tidy-episode cases above are unchanged; movement_guards' main-thread case still refuses because
// prepare_direct_move() leaves active_sync set.
void declare_main_fallback() {
    word(0x800773E0, 0);   // tidy is outside its do_tidy loop
    word(0x80127650, 1);   // do_tidy's own entry store
    test.priority = 20;    // main after the sync's priority drop (src/core1/1E2C940.c:244)
}
void prepare_main_move() {
    reset_case();
    prepare_one();
    declare_main_fallback();
    word(busy_address, 1);
    test.context.r4 = address(first_header);
    test.context.r5 = address(first_header + 0x40);
    test.context.r6 = address(first_header);
    test.context.r7 = 0;
}
void prepare_main_defrag_entry() {
    prepare_direct_entry();
    declare_main_fallback();
    word(busy_address, 1);
}
void main_defrag_fallback_cases() {
    // 1. A main do_tidy pass whose defragment_overlays unloads (two admissions: entry and prefree).
    reset_case();
    prepare_one(1, 2);
    declare_main_fallback();
    test.previous_free = 1;
    invoke(defragment_overlays);
    check(test.previous_calls == 1 && word(count_address) == 0 && word(busy_address) == 0 &&
          test.freed == std::vector<uint32_t>{first_header}, "main do_tidy fallback admits the DEFRAG unload and clears busy");
    // 2. A later frame's main pass whose defragment_overlays moves (thirty admissions: check and complete, 15 times).
    reset_case();
    prepare_one();
    declare_main_fallback();
    ++sync_episode;        // the observation prints one line per sync episode
    test.move_destination = moved_header;
    test.expected_camera_section = 1;
    test.expected_camera_text = moved_header + 0x40;
    invoke(defragment_overlays);
    check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header &&
          word(busy_address) == 0, "main do_tidy fallback admits the move and clears busy");
    check(!func_map.contains(int32_t(first_header + 0x40)) && get_function(int32_t(moved_header + 0x40)) == normal_entry,
          "main do_tidy fallback moves the provider through the actual runtime");
    std::vector<std::string> expected = {"allocate", "shift", "unpublish", "publish", "camera"};
    expected.insert(expected.end(), 14, "allocate");
    check(test.events == expected, "main do_tidy fallback: one move followed by fourteen unchanged allocations");
    // 3. The imports themselves (three admissions).
    prepare_main_move();
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();
    check(test.events.empty(), "main fallback admits both move imports for an unmoved record");
    prepare_main_defrag_entry();
    call_entry();
    check(test.events.empty(), "main fallback admits the DEFRAG unload entry");
    // 4. Refusals: each fact of the fallback that does not hold, with the exact maintained reason.
    prepare_main_move();
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        expect_refusal("move first-sync/tidy/busy phase", call_move_complete);   // a carrier on main
    }
    prepare_main_defrag_entry();
    word(count_address, 0);
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        call_entry();                                                            // B10 L-native: main is admitted
        expect_refusal("unload within active carrier section/ALT", [] {         // the carrier refuses at prefree
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_main_defrag_entry();
    word(count_address, 0);
    test.thread_id = 2; // N1: the same carrier refusal with main label 2
    {
        PendingOverlay pending(stub_address, 1, false, 1, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        call_entry();
        expect_refusal("unload within active carrier section/ALT", [] {
            tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
        });
    }
    prepare_main_move();
    word(0x800773E0, 1);
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);       // tidy inside its do_tidy loop
    prepare_main_move();
    test.tidy_priority = 35;    // a parked tidy at 35 outside the episode: its priority is not an admission term
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();
    check(test.events.empty(), "parked tidy priority 35 only: both move imports are admitted with no effects");
    prepare_main_move();
    test.tidy_priority = 35;    // the same parked-35 state with tidy itself as the mover: the active arm has no priority
    test.thread = int32_t(0x80076A20);  // term, so the cleared sync/promotion flags are the guard that refuses it (Fable TURN 52)
    test.thread_id = 2;
    test.priority = 35;
    expect_refusal("move first-sync/tidy/busy phase", [] {
        tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    });
    prepare_main_move();
    active_sync = true;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);       // inside the sync episode
    prepare_main_move();
    tidy_promoted = true;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);
    prepare_main_move();
    word(busy_address, 0);
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);       // busy clear
    prepare_main_move();
    test.thread = int32_t(0x8007D8B0);
    test.thread_id = 6;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);       // off main and off tidy, main label
    prepare_main_move();
    test.thread_id = 2;
    tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
    call_move_complete();       // N1: main address, label 2: admitted
    check(test.events.empty(), "N1 label only: main fallback admits both move imports with label 2");
    prepare_main_move();
    test.thread = int32_t(0x80076A20);
    test.thread_id = 2;
    test.priority = 10;
    expect_refusal("move first-sync/tidy/busy phase", call_move_complete);       // tidy outside its sync episode
    // 5. The parked tidy label only (ROOT_PARKED_TIDY_ID_PREPARATION_DECISION): its numeric ID is not an admission
    // term. Same main/priority/context fixture state as cases 1-3 with only the parked label changed (the getter
    // stub; not an observed live renamed thread): the actual DEFRAG unload and move, both move imports and the
    // DEFRAG unload entry behave exactly as admitted above. The move subcases are the discriminating ones (they
    // pass overlay_move_phase); the unload subcases return at require_unload_thread on main and only show that
    // nothing else changed. The negatives in 4 are unchanged.
    // N1 (E13): the current main label varies too, alone and with the parked label; (6, 0) and (6, 7) are unchanged.
    for (const auto& [main_label, label] : {std::pair{6, 0}, std::pair{6, 7}, std::pair{2, 2}, std::pair{9, 6}}) {
        reset_case();
        prepare_one(1, 2);
        declare_main_fallback();
        test.tidy_id = label;
        test.thread_id = main_label;
        test.previous_free = 1;
        invoke(defragment_overlays);
        check(test.previous_calls == 1 && word(count_address) == 0 && word(busy_address) == 0 &&
              test.freed == std::vector<uint32_t>{first_header}, "parked tidy label only: the DEFRAG unload is unchanged");
        reset_case();
        prepare_one();
        declare_main_fallback();
        test.tidy_id = label;
        test.thread_id = main_label;
        ++sync_episode;
        test.move_destination = moved_header;
        test.expected_camera_section = 1;
        test.expected_camera_text = moved_header + 0x40;
        invoke(defragment_overlays);
        check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header &&
              word(busy_address) == 0, "parked tidy label only: the move, list and busy results are unchanged");
        check(!func_map.contains(int32_t(first_header + 0x40)) && get_function(int32_t(moved_header + 0x40)) == normal_entry,
              "parked tidy label only: the provider relocation is unchanged");
        check(test.events == expected, "parked tidy label only: the same allocate/shift/unpublish/publish/camera sequence");
        prepare_main_move();
        test.tidy_id = label;
        test.thread_id = main_label;
        tooie_overlay_move_check_recomp(test.memory.data(), &test.context);
        call_move_complete();
        check(test.events.empty(), "parked tidy label only: both move imports are admitted with no effects");
        prepare_main_defrag_entry();
        test.tidy_id = label;
        test.thread_id = main_label;
        call_entry();
        check(test.events.empty(), "parked tidy label only: the DEFRAG unload entry is admitted");
    }
    // 6. The parked tidy priority only (MAIN_FALLBACK_PARKED_TIDY_10): with main, its priority, both labels and every other
    // input fixed, the baseline parked 10 and a changed parked 35 give the same actual move (old-provider removal, new-provider
    // lookup, list update, busy clear and event order). The getter is the runner double: a declared parked value, not a live
    // alternate-priority schedule. The active-episode/promotion/tidy-loop/busy/wrong-thread/carrier negatives in 4 are unchanged.
    for (const int parked : {10, 35}) {
        reset_case();
        prepare_one();
        declare_main_fallback();
        test.tidy_priority = parked;
        ++sync_episode;
        test.move_destination = moved_header;
        test.expected_camera_section = 1;
        test.expected_camera_text = moved_header + 0x40;
        invoke(defragment_overlays);
        check(test.allocator_calls == 15 && test.shift_calls == 1 && word(list_address) == moved_header &&
              word(busy_address) == 0, "parked tidy priority only: the move, list and busy results are unchanged");
        check(!func_map.contains(int32_t(first_header + 0x40)) && get_function(int32_t(moved_header + 0x40)) == normal_entry,
              "parked tidy priority only: the provider relocation is unchanged");
        check(test.events == expected, "parked tidy priority only: the same allocate/shift/unpublish/publish/camera sequence");
    }
}

// N1 (E13): the actual maintained seed_thread_status (extracted native segment) under the fresh-callback contract.
// Each context is built in place with f_odd naming its own f0, as the runtime builds a fresh worker context.
// this_thread and the getters are the runner stubs: labels and priorities are declared inputs, not live threads.
constexpr uint32_t n1_roles[] = {0x800775F0, 0x80045788, 0x8007D8B0, 0x80079140, 0x80078C98, 0x80079BA8, 0x8007AF10,
                                 0x800459F8, 0x80076A20};
constexpr int n1_labels[] = {1, 6, 3, 0, 5, 7, 8, 4, 2};
constexpr int n1_priorities[] = {0, 20, 30, 80, 60, 40, 25, 50, 10};
void n1_fresh(recomp_context& ctx) {
    ctx = recomp_context{};
    ctx.f_odd = &ctx.f0.u32h;
}
void n1_seed_as(uint32_t thread, int label, int priority, recomp_context& ctx) {
    test.thread = int32_t(thread);
    test.thread_id = label;
    test.priority = priority;
    seed_thread_status(test.memory.data(), &ctx);
}
bool n1_initialized(const recomp_context& ctx) {
    return ctx.status_reg == 0xFF01 && ctx.mips3_float_mode == 0 && ctx.f_odd == &ctx.f0.u32h;
}
void n1_seed_cases() {
    reset_case();
    word(0x800413A0, 0x003FFF01);
    // 1. Fresh former-role addresses with shipped and varied labels/priorities (tidy at 35 without sync flags): FF01.
    active_sync = false;
    tidy_promoted = false;
    for (unsigned i = 0; i < std::size(n1_roles); ++i) {
        for (int variant = 0; variant < 2; ++variant) {
            recomp_context ctx;
            n1_fresh(ctx);
            n1_seed_as(n1_roles[i], variant ? n1_labels[i] + 20 : n1_labels[i], variant ? (i == 8 ? 35 : 99) : n1_priorities[i], ctx);
            check(n1_initialized(ctx), "N1 a fresh former-role context is initialized FF01 regardless of label and priority");
        }
    }
    // 2. A fresh unknown address: FF01.
    {
        recomp_context ctx;
        n1_fresh(ctx);
        n1_seed_as(0x80100000, 6, 20, ctx);
        check(n1_initialized(ctx), "N1 a fresh unknown address is initialized FF01");
    }
    // 3. A second fresh context at the same address: both FF01, no refusal.
    {
        recomp_context first;
        recomp_context second;
        n1_fresh(first);
        n1_fresh(second);
        n1_seed_as(0x80045788, 6, 20, first);
        n1_seed_as(0x80045788, 6, 20, second);
        check(n1_initialized(first) && n1_initialized(second), "N1 a second fresh context at the same address is initialized FF01");
    }
    // 4. Non-fresh status, FR1, a foreign odd map and a changed global mask refuse and keep the status.
    for (int variant = 0; variant < 4; ++variant) {
        recomp_context ctx;
        n1_fresh(ctx);
        if (variant == 0) ctx.status_reg = 0xFF01;
        if (variant == 1) ctx.mips3_float_mode = 1;
        if (variant == 2) ctx.f_odd = &ctx.f2.u32h;
        if (variant == 3) word(0x800413A0, 0x003FFF00);
        const auto status = ctx.status_reg;
        expect_refusal("thread status fresh FR0/global admission", [&] { n1_seed_as(0x80045788, 6, 20, ctx); });
        check(ctx.status_reg == status, "N1 a refused seed keeps the status");
        word(0x800413A0, 0x003FFF01);
    }
    reset_case();
}

// O11-G12-HEAP-PRESSURE (DESIGN_DC0 r2 section 4). One failed fact of the stage-1/stage-2 predicate, then the pressure
// hook PC as a direct probe that must refuse with no effect: 0 sync active, 1 an ALT frame alone, 2 a normal frame on
// an ALT ancestor (a top-only check would admit it), 3 off main, 4 another thread object with the main label (N1), 5 bulk incomplete, 6 a
// normal frame in phase done; -1 is no failed fact (the admitted state), used for 800A9DE0, which never admits.
void pressure_fact_refusal(uint32_t pc, int fact) {
    if (fact == 0) active_sync = true;
    if (fact == 3) {
        test.thread = int32_t(0x8007D8B0);
        test.thread_id = 3;
    }
    if (fact == 4) test.thread = int32_t(0x8007D8B0); // N1: another thread object with the main label
    if (fact == 5) bulk_completed = false;
    const auto probe = [pc] { baseline_overlay_boundary_refusal(test.memory.data(), &test.context, pc); };
    if (fact == 1 || fact == 2) {
        PendingOverlay ancestor(stub_address, 1, true, 0, caller_ra, 0);
        ancestor.phase = PendingOverlay::Phase::entry;
        if (fact == 2) {
            PendingOverlay top(stub_address, 2, false, 0, caller_ra, 0);
            top.phase = PendingOverlay::Phase::entry;
            expect_refusal("original overlay lifetime/frame/SFX boundary", probe);
        } else {
            expect_refusal("original overlay lifetime/frame/SFX boundary", probe);
        }
    } else if (fact == 6) {
        PendingOverlay done(stub_address, 1, false, 0, caller_ra, 0);
        done.phase = PendingOverlay::Phase::done;
        expect_refusal("original overlay lifetime/frame/SFX boundary", probe);
    } else {
        expect_refusal("original overlay lifetime/frame/SFX boundary", probe);
    }
}
void residual_and_pressure_cases() {
    reset_case();
    prepare_one();
    test.context.r5 = 0;
    invoke(ovl_unload, first_header);
    check(word(count_address) == 0 && test.freed == std::vector<uint32_t>{first_header},
          "inactive residual original path still removes and unpublishes");
    reset_case();
    baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DA8);
    check(test.events.empty(), "stage1 pressure admits completed main and empty carrier chain");
    reset_case();
    test.thread_id = 2; // N1 label only
    baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DA8);
    baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DC0);
    check(test.events.empty(), "N1 label only: both pressure stages admit main with label 2");
    test.thread_id = 6;
    active_sync = true;
    expect_refusal("original overlay lifetime/frame/SFX boundary", [] {
        baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DA8);
    });
    reset_case();
    {
        PendingOverlay pending(stub_address, 1, true, 0, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        expect_refusal("original overlay lifetime/frame/SFX boundary", [] {
            baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DA8);
        });
    }
    reset_case();
    // O11-G12-HEAP-PRESSURE: stage 2 (800A9DC0) admits under the unchanged stage-1 predicate; 800A9DE0 never admits
    // and 8001A6C0 stays the original-fault refusal.
    baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DC0);
    check(test.events.empty(), "stage2 pressure admits completed main and empty carrier chain");
    {
        PendingOverlay parent(stub_address, 1, false, 0, caller_ra, 0);
        parent.phase = PendingOverlay::Phase::entry;
        PendingOverlay child(stub_address, 2, false, 0, caller_ra, 0);
        child.phase = PendingOverlay::Phase::entry;
        baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x800A9DC0);
        check(test.events.empty(), "stage2 pressure admits a nested normal entry chain");
    }
    for (uint32_t pc : {0x800A9DA8u, 0x800A9DC0u, 0x800A9DE0u}) {
        for (int fact = pc == 0x800A9DE0u ? -1 : pc == 0x800A9DA8u ? 2 : 0; fact < 7; ++fact) {
            reset_case();
            pressure_fact_refusal(pc, fact);
        }
    }
    reset_case();
    expect_refusal("original overlay lifetime/frame/SFX boundary", [] {
        baseline_overlay_boundary_refusal(test.memory.data(), &test.context, 0x8001A6C0);
    });
}

void provider_failures() {
    for (bool fail_load : {false, true}) {
        reset_case();
        prepare_one();
        prepare_tidy();
        test.move_destination = moved_header;
        test.fail_load = fail_load;
        test.fail_unload = !fail_load;
        bool caught = false;
        try { defragment_overlays(test.memory.data(), &test.context); }
        catch (const ProviderFailure& error) {
            check(error.what() == std::string(fail_load ? "load" : "unload"), "exact provider failure category");
            caught = true;
        }
        check(caught, "provider failure was injected");
        check(word(list_address) == moved_header && word(busy_address) == 1,
              "host failure leaves actual guest move and busy partial state");
        check(!func_map.contains(int32_t(moved_header + 0x40)), "no new mapping after provider failure");
        check(func_map.contains(int32_t(first_header + 0x40)) == !fail_load,
              "old map reflects whether unpublication completed");
        if (fail_load) expect_trace({"allocate", "shift", "unpublish", "publish"});
        else expect_trace({"allocate", "shift", "unpublish"});
        check(test.freed.empty(), "no free after moving provider failure");
    }
}
// O11-E1-REMOVAL-WITNESS. Each successful native unpublication prints one `baseline overlay-unpublication` line after
// unload_overlays returned, and that print is the only increment of overlay_unpublications, so a counter delta is the
// number of lines a call printed. Each path prints once per removal: AGE, BULK, FORCED and DEFRAG, the move, the
// residual path and the ALT wrapper. A refusal before or inside unpublish_overlay and a failing unload provider print
// none; a failing load after a successful unload keeps the move's line. No case here prints another stderr line (no
// ALT episode, caller-stop or move-phase diagnostic), so every other default-run line is unchanged.
void expect_witnessed(unsigned lines, const std::function<void()>& operation, const char* description) {
    const unsigned before = overlay_unpublications;
    operation();
    check(overlay_unpublications == before + lines, description);
}
void call_prefree() {
    tooie_overlay_unload_prefree_recomp(test.memory.data(), &test.context);
}
void removal_witness_cases() {
    expect_witnessed(1, [] {
        reset_case();
        prepare_one(3, 3);
        invoke(func_8008160C, 2);
        expect_trace({"reset", "unpublish", "free"});
    }, "witness: one line for the typed AGE removal");
    expect_witnessed(2, [] {
        reset_case();
        prepare_header(first_header, 1, 0);
        prepare_header(second_header, 2, 1);
        word(count_address, 2);
        invoke(func_80081744);
        expect_trace({"reset", "unpublish", "free", "reset", "unpublish", "free"});
    }, "witness: one line per raw BULK removal");
    expect_witnessed(1, [] {
        reset_case();
        prepare_one();
        test.lookup_result = first_header;
        invoke(func_800819B4, stub_address);
        expect_trace({"reset", "unpublish", "free"});
    }, "witness: one line for the raw FORCED removal");
    expect_witnessed(1, [] {
        reset_case();
        prepare_one(1, 2);
        prepare_tidy();
        test.previous_free = 1;
        invoke(defragment_overlays);
        check(word(count_address) == 0 && test.freed == std::vector<uint32_t>{first_header},
              "witness: tidy DEFRAG removal");
    }, "witness: one line for the typed DEFRAG removal");
    expect_witnessed(1, [] {
        reset_case();
        prepare_one();
        prepare_tidy();
        test.move_destination = moved_header;
        test.expected_camera_section = 1;
        test.expected_camera_text = moved_header + 0x40;
        invoke(defragment_overlays);
        check(test.shift_calls == 1 && uint32_t(section_addresses[synthetic_sections[1].index]) == moved_header + 0x40,
              "witness: the moved image stays published at the line's new_text");
    }, "witness: one line for the move");
    expect_witnessed(1, [] {
        reset_case();
        prepare_one();
        test.context.r5 = 0;
        invoke(ovl_unload, first_header);
        check(test.freed == std::vector<uint32_t>{first_header}, "witness: residual removal");
    }, "witness: one line for the residual removal");
    for (const bool refused : {false, true}) {
        // The ALT wrapper's prefree as a direct probe at the policy's poststate for removing the ALT at index 1 of two
        // records; with the survivor's load index wrong it refuses with its exact reason and prints nothing.
        reset_case();
        prepare_header(first_header, 1, 0);
        prepare_header(second_header, 2, 1);
        word(count_address, 1);
        if (refused) half(second_header + 0x30, 0);
        test.context.r4 = address(second_header);
        PendingOverlay pending(stub_address, 2, true, 1, caller_ra, alternate_delay);
        pending.phase = PendingOverlay::Phase::wrapper;
        pending.h = second_header;
        pending.text = second_header + 0x40;
        if (refused) {
            expect_witnessed(0, [] { expect_refusal("alternate original prefree swap-tail shape", call_prefree); },
                             "witness: no line for a refused ALT wrapper prefree");
        } else {
            expect_witnessed(1, call_prefree, "witness: one line for the ALT wrapper removal");
            check(test.events == std::vector<std::string>{"unpublish"} &&
                  uint32_t(section_addresses[synthetic_sections[2].index]) == 0x80800000,
                  "witness: the ALT wrapper prefree unpublished the ALT image");
        }
    }
    // Typed prefree refusals inside unpublish_overlay itself, at the policy's poststate for removing the sole record.
    prepare_direct_entry();
    word(count_address, 0);
    runtime_load_overlays(0x3000, int32_t(first_header + 0xC0), 0x100); // ID2 live inside the removed interval
    expect_witnessed(0, [] {
        expect_refusal("public unpublication overlaps/right-adjoins live section", call_prefree);
    }, "witness: no line for an interval refusal inside unpublish_overlay");
    prepare_direct_entry();
    word(count_address, 0);
    word(first_header + 0x34, first_header + 0x80); // the header names a text its section is not published at
    expect_witnessed(0, [] { expect_refusal("prefree live identity", call_prefree); },
                     "witness: no line for a live-identity refusal inside unpublish_overlay");
    // A move refused before its unpublication: ID2 is live inside the new interval.
    reset_case();
    prepare_one();
    prepare_tidy();
    test.move_destination = moved_header;
    runtime_load_overlays(0x3000, int32_t(moved_header + 0xC0), 0x100);
    expect_witnessed(0, [] {
        bool refused = false;
        try { defragment_overlays(test.memory.data(), &test.context); }
        catch (const Refusal& error) {
            refused = error.what() == std::string("public unpublication overlaps/right-adjoins live section");
        }
        check(refused && std::count(test.events.begin(), test.events.end(), "unpublish") == 0,
              "witness: the move refuses before its unpublication");
    }, "witness: no line for a move refused before its unpublication");
    // Provider failures: the line follows a returned unload only.
    for (const bool fail_load : {false, true}) {
        reset_case();
        prepare_one();
        prepare_tidy();
        test.move_destination = moved_header;
        test.fail_load = fail_load;
        test.fail_unload = !fail_load;
        expect_witnessed(fail_load ? 1u : 0u, [] {
            try { defragment_overlays(test.memory.data(), &test.context); }
            catch (const ProviderFailure&) { return; }
            throw std::runtime_error("witness: provider failure was not injected");
        }, fail_load ? "witness: a failing load after a returned unload keeps the move's line"
                     : "witness: a failing unload provider prints no line");
    }
}

// Fresh-normal family: actual resident stub -> G16 native dispatcher -> actual original
// handler -> actual G21 load (direct DMA, or scripted scratch/copy/decode/CRC boundaries with
// the load's own XOR stores and scratch free) -> actual BSS/list -> actual relocation/thunk ->
// real lookup of the same resident stub -> first publication -> declared entry; then one
// repeated normal entry through the same stub.
enum class FreshEncoding { uncompressed, compressed };
void author_uncompressed_fresh_rom() {
    rom_word(0x100, fresh_rom_body - 0x100);                  // ID1 start offset 0x100
    rom_word(0x104, fresh_rom_body - 0x100 + fresh_rom_size); // ID1 end offset 0x240
    author_fresh_image(fresh_rom_image(), 0);
}
void author_compressed_fresh_rom() {
    rom_word(0x100, compressed_rom_body - 0x100);                       // ID1 start offset 0x280
    rom_word(0x104, compressed_rom_body - 0x100 + compressed_rom_size); // ID1 end offset 0x2B0
    rom_word(compressed_rom_body + 0x00, encoded_word0);         // text16/rodata0 XOR CRC1
    rom_word(compressed_rom_body + 0x04, 0x00000001);            // data 0, BSS 1 block, not encoded
    rom_word(compressed_rom_body + 0x08, encoded_word2);         // 1 entry/1 short relocation XOR CRC2
    rom_word(compressed_rom_body + 0x0C, compressed_word3);      // flag80; no name or long relocations
    rom_word(compressed_rom_body + 0x10, compressed_first_word); // high16 19 blocks: 0x130 decoded bytes
    for (uint32_t offset = 0x14; offset < compressed_rom_size; offset += 4) {
        rom_word(compressed_rom_body + offset, 0x5C000000u | offset); // authored filler, never decoded
    }
    // Authored decoded bytes for H+16..H+0x140: the shared valid layout, never a codec output.
    std::array<uint8_t, fresh_rom_size> image{};
    author_fresh_image(image, compressed_word3);
    std::copy(image.begin() + 16, image.end(), test.load.decoded.begin());
}
void check_resident_providers() {
    check(get_function(int32_t(resident_base)) == ovl_load && get_function(int32_t(0x80081E30)) == func_80081E30 &&
          get_function(int32_t(0x80081E74)) == syscall_handler && get_function(int32_t(0x80081F64)) == func_80081F64 &&
          get_function(int32_t(0x80082088)) == func_80082088 && get_function(int32_t(0x800821FC)) == ovl_relocate &&
          get_function(int32_t(0x800822C0)) == func_800822C0 && get_function(int32_t(0x80082380)) == ovl_clear_bss &&
          get_function(int32_t(fresh_stub)) == _gsmaker_entrypoint_2 &&
          get_function(int32_t(fresh_stub + 8)) == _gsmaker_entrypoint_3 &&
          uint32_t(section_addresses[synthetic_sections[0].index]) == resident_base,
          "actual resident providers at their measured addresses");
}
void set_fresh_arguments(uint32_t base) {
    test.context.r4 = address(base | 0x04);
    test.context.r5 = address(base | 0x05);
    test.context.r6 = address(base | 0x06);
    test.context.r7 = address(base | 0x07);
    test.context.f12.u32l = base | 0x12;
    test.context.f12.u32h = 0x13131313;
    test.context.f14.u32l = base | 0x14;
    test.context.f14.u32h = 0x15151515;
    test.context.r2 = 0;
    test.context.r3 = 0;
    test.context.f2.u64 = 0;
}
void fresh_normal_and_repeat_case(FreshEncoding encoding) {
    const bool compressed = encoding == FreshEncoding::compressed;
    reset_case();
    test.load.active = true;
    // Authored ROM vector: ID1 table words at 0x100 and one image with the shared decoded layout.
    if (compressed) {
        author_compressed_fresh_rom();
        test.load.compressed = true;
        test.load.rom_start = compressed_rom_body;
        test.load.rom_size = compressed_rom_size;
        test.load.header_word3 = compressed_word3;
        test.load.scratch = compressed_scratch;
        test.load.decoder_result = decoder_fault_result; // synthetic fault injection; the load ignores v0
        word(compressed_scratch - 4, 0x6D6D6D6D);
        word(compressed_scratch + compressed_rom_size, 0x6E6E6E6E);
    } else {
        author_uncompressed_fresh_rom();
    }
    std::vector<std::string> fresh_trace;
    if (compressed) {
        fresh_trace = {"read 100", "read 104", "read 384", "read 38C", "read 390", "alloc-sided", "alloc-hint",
            "alloc-scratch", "dma scratch", "copy-header", "decode", "crc1", "crc2", "free-scratch"};
    } else {
        fresh_trace = {"read 100", "read 104", "read 204", "read 20C", "alloc-sided", "alloc-hint", "dma"};
    }
    const std::vector<std::string> preparation_tail = {"pi-get", "key", "pi-release", "writeback text",
        "invalidate text", "writeback thunk", "invalidate thunk", "writeback group", "invalidate group",
        "publish", "camera", "entry"};
    fresh_trace.insert(fresh_trace.end(), preparation_tail.begin(), preparation_tail.end());

    word(rom_table_global, 0x100);
    word(side_override_global, 0);
    // Unpatched normal template from maintained G16 check_normal_thunk semantics: the first
    // two low16 operands are zero and the actual copier supplies the table address.
    const uint32_t template_words[] = {0x3C090000, 0x35290000, 0x01095020, 0x8D4B0000, 0x01600008, 0xA520FFFA};
    for (uint32_t i = 0; i < 6; ++i) word(normal_template + 4 * i, template_words[i]);
    // Authored descriptor group: harmless preceding guard, ID1/slot0 normal stub, distinct follower.
    word(fresh_stub - 8, (3u << 6) | 0xC);
    word(fresh_stub - 4, 0x20080008);
    word(fresh_stub, fresh_descriptor);
    word(fresh_stub + 4, fresh_delay);
    word(fresh_stub + 8, (2u << 6) | 0xC);
    word(fresh_stub + 12, 0x20080004);
    word(first_header - 4, 0x6B6B6B6B);
    word(first_header + fresh_allocation, 0x6C6C6C6C);
    test.expected_camera_section = 1;
    test.expected_camera_text = fresh_text;
    test.context.status_reg = fresh_status;
    test.context.mips3_float_mode = 0;
    test.context.f_odd = &test.context.f0.u32h;
    check_resident_providers();

    // Native counters are global; compare deltas rather than assuming reset_case clears them.
    const unsigned publications = overlay_publications;
    const unsigned repeated = overlay_repeated;
    const unsigned nested = overlay_nested;
    test.publications_before = publications;
    check_fresh_unpublished("fresh case starts with the heap section nominal");
    check(word(count_address) == 0 && loaded_sections.size() == 1,
          "fresh case starts with an empty list and only the resident section");

    bool repeating = false;
    uint32_t argument_base = 0x8A000000;
    test.during_entry = [&](uint8_t*, recomp_context* ctx) {
        const PendingOverlay* frame = PendingOverlay::top;
        check(ctx == &test.context && frame->previous == nullptr && frame->pc == fresh_stub && frame->id == 1 &&
              !frame->alternate && frame->delay == fresh_delay && frame->caller == caller_ra,
              "entry runs under the stub's own normal entry-phase frame in the caller's context");
        check(repeating ? (frame->h == first_header && frame->text == fresh_text) : (frame->h == 0 && frame->text == 0),
              "fresh reentry keeps the handler frame; repeat uses its own prepared frame");
        check(test.events.size() == fresh_trace.size() - (repeating ? 0u : 1u) &&
              test.events.back() == (repeating ? "entry" : "camera"),
              "entry follows publication/camera, or the first entry when repeated");
        check(uint32_t(section_addresses[synthetic_sections[1].index]) == fresh_text &&
              get_function(int32_t(fresh_text)) == normal_entry, "entry provider base and real lookup");
        check(overlay_publications == publications + 1 && overlay_repeated == repeated + (repeating ? 1u : 0u) &&
              overlay_nested == nested, "native publication/repeat counter deltas at entry");
        check_fresh_loaded_image();
        check_fresh_thunk();
        check_fresh_stub_group(fresh_jump, "entry follows the one-group stub rewrite");
        check(half(first_header + 0x32) == 0, "real normal thunk age store precedes entry");
        check(ctx->r8 == 0 && ctx->r9 == address(fresh_table) && ctx->r10 == address(fresh_table) &&
              ctx->r11 == address(fresh_text), "real normal thunk r8/r9/r10/r11 effects");
        check(ctx->r4 == address(argument_base | 0x04) && ctx->r5 == address(argument_base | 0x05) &&
              ctx->r6 == address(argument_base | 0x06) && ctx->r7 == address(argument_base | 0x07),
              "original a0..a3 reach the declared entry");
        check(ctx->f12.u32l == (argument_base | 0x12) && ctx->f14.u32l == (argument_base | 0x14),
              "original FR0 F12/F14 reach the declared entry");
        check(ctx->r29 == address(stack_top) && ctx->r31 == address(caller_ra),
              "handler frame restored: caller SP and RA at entry");
        check(ctx->mips3_float_mode == 0 && ctx->f_odd == &ctx->f0.u32h && ctx->status_reg == fresh_status,
              "FR0 mode, odd-register carrier and status at entry");
    };

    set_fresh_arguments(argument_base);
    const recomp_context fresh_before = test.context;
    _gsmaker_entrypoint_2(test.memory.data(), &test.context); // actual compiled resident stub
    check_saved(fresh_before);
    check(PendingOverlay::top == nullptr && !test.pi_held && !test.cache_open,
          "fresh path leaves no pending frame, PI hold or open cache pair");
    check(test.context.r2 == address(0x87654321) && test.context.r3 == address(0xABCDEF12) &&
          test.context.f2.u64 == 0x1020304050607080ull, "declared entry results return to the stub caller");
    check(test.events == fresh_trace, "exact fresh preparation, publication and entry order");
    check(overlay_publications == publications + 1 && overlay_repeated == repeated && overlay_nested == nested,
          "one native first publication, no repeat or nesting");
    check(loaded_sections.size() == 2, "one heap publication beside the resident section");
    check_fresh_loaded_image();
    check_fresh_thunk();
    check_fresh_stub_group(fresh_jump, "fresh path leaves the rewritten stub");
    check_resident_providers();

    repeating = true;
    argument_base = 0x8B000000;
    set_fresh_arguments(argument_base);
    half(first_header + 0x32, 4); // nonzero age for the real normal thunk store
    const auto memory_before_repeat = test.memory;
    const recomp_context repeat_before = test.context;
    _gsmaker_entrypoint_2(test.memory.data(), &test.context); // same actual resident stub
    check_saved(repeat_before);
    check(PendingOverlay::top == nullptr, "repeat leaves no pending frame");
    check(test.context.r2 == address(0x87654321) && test.context.r3 == address(0xABCDEF12) &&
          test.context.f2.u64 == 0x1020304050607080ull, "repeated entry results return to the stub caller");
    std::vector<std::string> repeat_trace = fresh_trace;
    repeat_trace.push_back("entry");
    check(test.events == repeat_trace,
          "repeat adds only the second entry: no ROM, allocation, DMA, key, cache, publication or camera");
    check(overlay_publications == publications + 1 && overlay_repeated == repeated + 1 && overlay_nested == nested,
          "native repeated count increments without a second publication");
    check(loaded_sections.size() == 2 && get_function(int32_t(fresh_text)) == normal_entry,
          "repeat keeps the same published provider identity");
    check(half(first_header + 0x32) == 0, "repeat thunk zeroes the nonzero age");
    half(first_header + 0x32, 4);
    check(test.memory == memory_before_repeat, "repeat writes guest RAM only through the thunk age store");
    half(first_header + 0x32, 0);
    check(word(count_address) == 1 && word(list_address + 4) == 0, "repeat adds no list entry or count");
    check_resident_providers();
    if (compressed) {
        check(!test.load.scratch_live && word(compressed_scratch) == encoded_word0,
              "scratch released exactly once with release-only behavior");
        check(word(compressed_scratch - 4) == 0x6D6D6D6D &&
              word(compressed_scratch + compressed_rom_size) == 0x6E6E6E6E,
              "guards outside the 0x30-byte scratch block");
    }
    test.load.active = false;
}

// O11 boundary cases (O11-boundary/DESIGN.md).
// One typed call outside the policy: a probe context carrying the given o32 words, the expected exact refusal and no
// effect on providers, guest memory, events, the ready window or the publication count.
void o11_expect_publication_refusal(const char* reason, uint32_t h, uint32_t id, uint32_t text) {
    recomp_context probe = test.context;
    probe.r4 = address(h);
    probe.r5 = address(id);
    probe.r6 = address(text);
    const auto map_before = func_map;
    const auto memory_before = test.memory;
    const auto events_before = test.events;
    const unsigned publications_before = overlay_publications;
    const FreshNormalReady* window_before = fresh_normal_ready;
    const bool claimed_before = window_before && window_before->published;
    try {
        tooie_overlay_publish_recomp(test.memory.data(), &probe);
    } catch (const Refusal& error) {
        check(error.what() == std::string(reason), "O11 exact typed-service refusal reason");
        check(func_map == map_before && test.memory == memory_before && test.events == events_before &&
              overlay_publications == publications_before && fresh_normal_ready == window_before &&
              (!window_before || window_before->published == claimed_before),
              "O11 refused publication has no provider, memory, event, window or count effect");
        return;
    }
    throw std::runtime_error("O11 expected typed-service refusal was not raised");
}

std::vector<uint32_t> o11_words(uint32_t low, uint32_t high) {
    std::vector<uint32_t> out;
    for (uint32_t at = low; at < high; at += 4) out.push_back(word(at));
    return out;
}

void o11_clear_observers() {
    o11_after_invalidate = nullptr;
    o11_during_publish = nullptr;
    o11_after_camera = nullptr;
    o11_during_entry = nullptr;
    o11_before_ready = nullptr;
}

// Group A/B: the actual fresh-normal family (resident stub, native dispatcher, original handler, actual load, BSS,
// relocation, thunk and stub rewrite) with the O11 observers. Publication happens once, inside the open window, under
// the still-awaiting normal frame, after the last preparation event; calls before the window, a second call inside
// it and calls at the first and the repeated entry are all refused; the repeat publishes nothing.
void o11_fresh_publication_case(FreshEncoding encoding) {
    const size_t records_before = o11_publications.size();
    unsigned observed = 0, early_refusals = 0, late_refusals = 0, entry_refusals = 0;
    // R21: between the last preparation event and the first entry only the ready policy and the statics it calls write
    // the stack, and only inside its own 16 argument homes and its measured rooted depth. The caller's home words and
    // every word below that depth (down to the guarded stack floor) are unchanged. The statics have returned at the
    // publication, which runs at the caller SP - 16 - the ready policy's own frame.
    const uint32_t floor = stack_top - stack_bytes;
    const uint32_t publication_sp = stack_top - 16 - o11_ready_frame_bytes;
    const uint32_t policy_bottom = stack_top - 16 - o11_ready_depth_bytes;
    std::vector<uint32_t> homes_before, below_before, band_before;
    bool bracketed = false;
    o11_after_invalidate = [&](const std::string& region) {
        // Preparation is in progress (text, thunk) or complete but not yet re-entered (group): no window.
        check(fresh_normal_ready == nullptr, "O11 no ready window during the original handler");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point",
            first_header, 1, fresh_text);
        ++early_refusals;
        check(region == "text" || region == "thunk" || region == "group", "O11 preparation cache regions");
        if (region == "group") {
            homes_before = o11_words(stack_top, stack_top + 16);
            below_before = o11_words(floor, policy_bottom);
        }
    };
    o11_before_ready = [&](const recomp_context& ctx) {
        check(uint32_t(ctx.r29) == stack_top - 16, "O11 ready policy entered 16 below the caller SP");
        for (uint32_t at = policy_bottom; at < publication_sp; at += 4) word(at, 0xA11CE000u ^ at);  // poison S-16-D..S-16-F
        band_before = o11_words(policy_bottom, publication_sp);
    };
    o11_during_publish = [&] {
        const FreshNormalReady* window = fresh_normal_ready;
        const PendingOverlay* top = PendingOverlay::top;
        check(window && window->published && window->h == first_header && window->id == 1 &&
              window->text == fresh_text && window->ordinal == 1 && window->pc == fresh_stub && window->slot == 0 &&
              window->target == fresh_text, "O11 publication inside the window of exactly this prepared image");
        check(top && top->previous == nullptr && top->pc == fresh_stub && top->id == 1 && !top->alternate &&
              top->phase == PendingOverlay::Phase::awaiting && top->h == 0 && top->text == 0,
              "O11 publication under the stub's still-awaiting normal frame");
        check(!test.events.empty() && test.events.back() == "invalidate group" && !test.cache_open,
              "O11 publication follows the last preparation event (group cache pair)");
        check_fresh_loaded_image();
        check_fresh_thunk();
        check_fresh_stub_group(fresh_jump, "O11 publication follows the stub rewrite");
        check(uint32_t(section_addresses[synthetic_sections[1].index]) == 0x80800000 &&
              !func_map.contains(int32_t(fresh_text)), "O11 nothing published before this call");
        check(uint32_t(test.context.r29) == publication_sp,
              "O11 the policy publishes from its own measured frame below its 16 argument homes");
        ++observed;
    };
    o11_after_camera = [&] {
        o11_expect_publication_refusal("overlay publication repeated in one ready point", first_header, 1, fresh_text);
        ++late_refusals;
    };
    o11_during_entry = [&] {
        check(fresh_normal_ready == nullptr, "O11 window closed before every entry");
        if (!bracketed) {
            check(!homes_before.empty() && o11_words(stack_top, stack_top + 16) == homes_before,
                  "O11 caller home words intact across the ready call");
            check(!below_before.empty() && o11_words(floor, policy_bottom) == below_before,
                  "O11 nothing written below the policy's full measured depth");
            if (o11_ready_depth_bytes > o11_ready_frame_bytes)
                check(o11_words(policy_bottom, publication_sp) != band_before,
                      "O11 ready helper used S-16-D..S-16-F (D>F observed)");
            bracketed = true;
        }
        o11_expect_publication_refusal("overlay publication outside a fresh ready point",
            first_header, 1, fresh_text);
        ++entry_refusals;
    };
    try {
        fresh_normal_and_repeat_case(encoding); // the unchanged actual family and its own oracles
    } catch (...) {
        o11_clear_observers();
        throw;
    }
    o11_clear_observers();
    check(observed == 1 && late_refusals == 1, "O11 exactly one publication, and one refused second call inside it");
    check(early_refusals == 3, "O11 refused before the window after each of the text, thunk and group cache pairs");
    check(entry_refusals == 2, "O11 refused at the first entry and at the repeated entry");
    check(bracketed, "O11 the caller-home and below-depth oracles ran at the first entry");
    check(o11_publications.size() == records_before + 1, "O11 the repeated entry adds no publication record");
    const O11Publication& record = o11_publications.back();
    check(record.window && record.awaiting_normal && !record.alternate_top && record.h == first_header &&
          record.id == 1 && record.text == fresh_text && record.ordinal == 1,
          "O11 the one record is (H, ID1, text, ordinal1) inside the window");
    check(fresh_normal_ready == nullptr, "O11 no window survives the family");
}

// Group C: the typed service's own admission against a prepared window over an authored, unpublished image (the
// fixture's existing prepared-frame idiom). Exact refusal for each wrong field, wrong thread, a live image, no window
// and a second call; one admitted publication of exactly the window's image.
void o11_prepared_window_case() {
    reset_case();
    const uint32_t h = first_header;
    const uint32_t text = first_header + 0x40;
    half(h + 0x2C, 1);
    word(h + 0x34, text);
    word(count_address, 1);
    word(list_address, h);
    test.expected_camera_section = 1;
    test.expected_camera_text = text;
    o11_expect_publication_refusal("overlay publication outside a fresh ready point", h, 1, text);
    FreshNormalReady window{fresh_stub, 1, h, text, 0, text, 1, false};
    struct Close { ~Close() { fresh_normal_ready = nullptr; } } close;
    fresh_normal_ready = &window;
    test.thread = int32_t(0x80076A20); // N1: another thread object carrying the main label 6
    o11_expect_publication_refusal("overlay publication main admission", h, 1, text);
    test.thread = int32_t(0x80045788);
    test.thread_id = 2; // N1 label only: the window keeps its one admitted call, made below with label 2
    o11_expect_publication_refusal("overlay publication identity differs from the prepared image", h + 0x1000, 1, text);
    o11_expect_publication_refusal("overlay publication identity differs from the prepared image", h, 2, text);
    o11_expect_publication_refusal("overlay publication identity differs from the prepared image", h, 1, text + 0x10);
    // A live image of the window's section refuses; the actual API removes it again before the admitted call.
    runtime_load_overlays(synthetic_sections[1].rom_addr, int32_t(text), 0x100);
    o11_expect_publication_refusal("overlay publication over a live image", h, 1, text);
    runtime_unload_overlays(int32_t(text), 0x100);
    check(uint32_t(section_addresses[synthetic_sections[1].index]) == 0x80800000, "O11 prepared section nominal again");
    const unsigned publications = overlay_publications;
    const size_t records = o11_publications.size();
    recomp_context call = test.context;
    call.r4 = address(h);
    call.r5 = address(1);
    call.r6 = address(text);
    tooie_overlay_publish_recomp(test.memory.data(), &call);
    check(window.published && overlay_publications == publications + 1 && o11_publications.size() == records + 1 &&
          uint32_t(section_addresses[synthetic_sections[1].index]) == text &&
          get_function(int32_t(text)) == normal_entry && test.events == std::vector<std::string>{"publish", "camera"},
          "O11 one admitted publication of exactly the window's image, through the real provider and camera");
    o11_expect_publication_refusal("overlay publication repeated in one ready point", h, 1, text);
    fresh_normal_ready = nullptr;
    o11_expect_publication_refusal("overlay publication outside a fresh ready point", h, 1, text);
}

// Group D (O11 phase 2a F4): ready-policy failures through the actual fresh path, the actual compiled helper and the
// disclosed import-site recorder. Each ends in its exact native refusal with mode-specific effects. Mode 1 (no forward)
// and mode 3 (wrong text, refused by the service before its claim) leave no publication or provider, and the trace
// ends at the last preparation event. Mode 2 (s0 changed after the forward and at the ready return) leaves exactly
// one publication of the window's image and reaches no entry. No window or pending frame survives any mode.
void o11_policy_failure_case(int mode, const char* reason) {
    const unsigned publications = overlay_publications;
    const size_t records = o11_publications.size();
    const unsigned calls = o11_boundary_calls;
    o11_boundary_mode = mode;
    bool refused = false;
    try {
        fresh_normal_and_repeat_case(FreshEncoding::uncompressed);
    } catch (const Refusal& error) {
        check(error.what() == std::string(reason), "O11 exact ready-policy refusal reason");
        refused = true;
    }
    o11_boundary_mode = 0;
    check(refused, "O11 ready-policy failure is refused");
    check(o11_boundary_calls == calls + 1, "O11 the compiled policy reached its one import call exactly once");
    check(fresh_normal_ready == nullptr && PendingOverlay::top == nullptr, "O11 refusal leaves no window or frame");
    check(std::count(test.events.begin(), test.events.end(), "entry") == 0, "O11 refused policy never reaches the entry");
    const bool live = uint32_t(section_addresses[synthetic_sections[1].index]) == fresh_text;
    if (mode == 2) {
        check(overlay_publications == publications + 1 && o11_publications.size() == records + 1 &&
              o11_publications.back().window && o11_publications.back().awaiting_normal && live &&
              get_function(int32_t(fresh_text)) == normal_entry && test.events.size() >= 2 &&
              test.events.back() == "camera" && test.events[test.events.size() - 2] == "publish",
              "O11 mode 2: exactly one publication of the window's image, the trace ends at it, and no entry");
    } else {
        check(overlay_publications == publications && o11_publications.size() == records && !live &&
              !func_map.contains(int32_t(fresh_text)) && !test.events.empty() &&
              test.events.back() == "invalidate group",
              "O11 modes 1 and 3: no publication or provider; the trace ends at the last preparation event");
    }
}

void o11_boundary_cases() {
    o11_fresh_publication_case(FreshEncoding::uncompressed);
    o11_fresh_publication_case(FreshEncoding::compressed);
    o11_prepared_window_case();
    o11_policy_failure_case(1, "fresh normal ready policy returned without its one publication");
    o11_policy_failure_case(2, "fresh normal ready policy SP/callee-saved/FR return");
    o11_policy_failure_case(3, "overlay publication identity differs from the prepared image");
}

// O11 phase 2a shared authoring. The child stub is the next resident stub PC; its image is a second copy of the shared
// valid layout, at ID2's ROM extent (its start offset is ID1's end offset).
constexpr uint32_t child_stub = fresh_stub + 8;
constexpr uint32_t child_header = second_header;
constexpr uint32_t child_text = child_header + 0x40;
constexpr uint32_t child_rom_body = fresh_rom_body + fresh_rom_size; // table 0x100 + start offset 0x240
constexpr uint32_t child_key_address = 0xB0000048;                  // (B0000000 | ID2 << 2) + 0x40
constexpr uint32_t parent_entry_frame = 0x20;                       // the declared parent entry's own frame
constexpr uint32_t parent_return = fresh_text + 0x10;               // inside the parent's text
constexpr uint32_t child_argument_base = 0x8C000000;
constexpr uint32_t policy_reservation = 16 + o11_ready_frame_bytes; // homes + ready frame: the SP at the publication
constexpr uint32_t policy_depth = 16 + o11_ready_depth_bytes;       // homes + rooted depth: the lowest changeable word
// The nested child's caller SP is below the parent entry's own frame: its depth and the guard still fit the stack.
static_assert(parent_entry_frame + policy_depth + 16 <= stack_bytes, "nested ready depth and guard fit the stack");
const std::vector<std::string> o11_fresh_preparation(const char* table0, const char* table1, const char* word1,
                                                     const char* word3) {
    return {table0, table1, word1, word3, "alloc-sided", "alloc-hint", "dma", "pi-get", "key", "pi-release",
            "writeback text", "invalidate text", "writeback thunk", "invalidate thunk", "writeback group",
            "invalidate group"};
}
void o11_author_two_images(uint32_t parent_word3, uint32_t child_word3) {
    rom_word(0x100, fresh_rom_body - 0x100);                    // ID1 start offset 0x100
    rom_word(0x104, fresh_rom_body - 0x100 + fresh_rom_size);   // ID1 end offset 0x240 = ID2 start offset
    rom_word(0x108, child_rom_body - 0x100 + fresh_rom_size);   // ID2 end offset 0x380
    author_fresh_image(fresh_rom_image(), parent_word3);
    author_fresh_image(std::span<uint8_t>(test.rom).subspan(child_rom_body, fresh_rom_size), child_word3);
    word(rom_table_global, 0x100);
    word(side_override_global, 0);
    const auto normal = normal_thunk(0);
    for (uint32_t i = 0; i < normal.size(); ++i) word(normal_template + 4 * i, normal[i]);
    const auto alternate = alternate_thunk(0, 0); // declared ALT template (see alternate_template)
    for (uint32_t i = 0; i < alternate.size(); ++i) word(alternate_template + 4 * i, alternate[i]);
    for (uint32_t h : {first_header, child_header}) {
        word(h - 4, 0x6B6B6B6B);
        word(h + fresh_allocation, 0x6C6C6C6C);
    }
    test.context.status_reg = fresh_status;
    test.context.mips3_float_mode = 0;
    test.context.f_odd = &test.context.f0.u32h;
}
void o11_capture_neighbors(LoadScript& script) {
    script.exact_neighbors = false;
    script.neighbors = {word(script.stub - 8), word(script.stub - 4), word(script.stub + 8), word(script.stub + 12)};
}
// Start one load script now: its checks see only the events and publications from here on.
void o11_begin_load(const LoadScript& script, unsigned camera_section, uint32_t camera_text) {
    test.load = script;
    test.load.active = true;
    test.load.event_base = test.events.size();
    o11_capture_neighbors(test.load);
    test.publications_before = overlay_publications;
    test.expected_camera_section = camera_section;
    test.expected_camera_text = camera_text;
}
LoadScript o11_parent_script() {
    LoadScript parent{};
    return parent; // the existing ID1 recipe at fresh_stub and first_header
}
LoadScript o11_child_script(uint32_t delay, uint32_t word3, uint32_t caller) {
    LoadScript child{};
    child.id = 2;
    child.stub = child_stub;
    child.descriptor = syscall_stub(2, 0);
    child.delay = delay;
    child.rom_start = child_rom_body;
    child.header = child_header;
    child.count = 1;
    child.key_address = child_key_address;
    child.syscall_index = 4; // the actual handler's +0x2E store for the next stub PC: one more than fresh_stub's 3
    child.header_word3 = word3;
    child.alternate = delay == alternate_delay;
    child.caller = caller;
    return child;
}
void o11_set_arguments(recomp_context* ctx, uint32_t base) {
    ctx->r4 = address(base | 0x04);
    ctx->r5 = address(base | 0x05);
    ctx->r6 = address(base | 0x06);
    ctx->r7 = address(base | 0x07);
    ctx->f12.u32l = base | 0x12;
    ctx->f14.u32l = base | 0x14;
}
bool o11_arguments_are(const recomp_context* ctx, uint32_t base) {
    return ctx->r4 == address(base | 0x04) && ctx->r5 == address(base | 0x05) && ctx->r6 == address(base | 0x06) &&
           ctx->r7 == address(base | 0x07) && ctx->f12.u32l == (base | 0x12) && ctx->f14.u32l == (base | 0x14);
}
// The callee-saved words a stub caller must get back from a stub call.
std::array<gpr, 11> o11_callee_saved(const recomp_context* ctx) {
    return {ctx->r16, ctx->r17, ctx->r18, ctx->r19, ctx->r20, ctx->r21, ctx->r22, ctx->r23, ctx->r28, ctx->r30, ctx->r29};
}

// The parent's declared entry body: from its own frame, call the actual compiled child stub _gsmaker_entrypoint_3 once,
// with the child's own arguments and a return address inside the parent's text, then check what the child stub
// returned and restore the parent frame. The parent's volatile argument registers are not preserved across the child
// call (o32).
uint32_t o11_child_caller_sp = 0;
void o11_parent_calls_child(uint8_t* rdram, recomp_context* ctx, const LoadScript& child_script, bool fresh,
                            uint32_t expected_v0, uint32_t expected_v1, uint64_t expected_f2) {
    const gpr parent_sp = ctx->r29;
    const gpr parent_ra = ctx->r31;
    ctx->r29 = parent_sp - parent_entry_frame;
    ctx->r31 = address(parent_return);
    o11_child_caller_sp = uint32_t(ctx->r29);
    o11_set_arguments(ctx, child_argument_base);
    if (fresh) o11_begin_load(child_script, 2, child_text);
    const auto saved = o11_callee_saved(ctx);
    _gsmaker_entrypoint_3(rdram, ctx); // the actual compiled resident stub at child_stub
    check(o11_callee_saved(ctx) == saved && ctx->r31 == address(parent_return),
          "child stub returns the child caller's callee-saved registers, SP and RA");
    check(ctx->r2 == address(expected_v0) && ctx->r3 == address(expected_v1) && ctx->f2.u64 == expected_f2,
          "the child's results reach the parent entry");
    check(PendingOverlay::top && PendingOverlay::top->pc == fresh_stub && PendingOverlay::top->id == 1 &&
          PendingOverlay::top->phase == PendingOverlay::Phase::entry,
          "the parent's entry-phase frame is on top again after the child stub");
    ctx->r29 = parent_sp;
    ctx->r31 = parent_ra;
}

// O11 phase 2a F1: nested fresh normal child under a fresh parent entry, then the nested repeat.
void o11_nested_fresh_normal_case() {
    reset_case();
    o11_author_two_images(0, 0);
    // Descriptor words: preceding guard, parent ID1/slot0, child ID2/slot0 (normal), a distinct follower.
    word(fresh_stub - 8, syscall_stub(3, 0));
    word(fresh_stub - 4, 0x20080008);
    word(fresh_stub, fresh_descriptor);
    word(fresh_stub + 4, fresh_delay);
    word(child_stub, syscall_stub(2, 0));
    word(child_stub + 4, fresh_delay);
    word(child_stub + 8, syscall_stub(3, 0));
    word(child_stub + 12, 0x20080004);
    check_resident_providers();
    const LoadScript child_script = o11_child_script(fresh_delay, 0, parent_return);
    o11_begin_load(o11_parent_script(), 1, fresh_text);
    const unsigned publications = overlay_publications, repeated = overlay_repeated, nested = overlay_nested;
    const size_t records = o11_publications.size();
    const uint32_t floor = stack_top - stack_bytes;
    constexpr uint32_t child_v0 = 0x2468ACE0, child_v1 = 0x13579BDF;
    constexpr uint64_t child_f2 = 0x0A0B0C0D0E0F0102ull;
    bool repeating = false;
    unsigned windows = 0, early_refusals = 0, late_refusals = 0, entry_refusals = 0, parent_entries = 0,
             child_entries = 0;
    // Bracket of the child's ready call: the child caller's homes and everything above them (the parent's frame and
    // the caller's homes) and every word below the policy's measured depth (16 homes + o11_ready_depth_bytes), from the
    // child's last preparation event to its entry.
    std::vector<uint32_t> child_above, child_below;
    o11_after_invalidate = [&](const std::string& region) {
        check(fresh_normal_ready == nullptr, "O11 F1 no ready window during either preparation");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point", test.load.header,
                                       test.load.id, test.load.header + 0x40);
        ++early_refusals;
        if (region == "group" && test.load.id == 2) {
            check(o11_child_caller_sp <= stack_top && o11_child_caller_sp >= floor + policy_depth + 16,
                  "O11 F1 the observed child caller SP leaves room for the ready depth and the stack guard");
            child_above = o11_words(o11_child_caller_sp, stack_top + 16);
            child_below = o11_words(floor, o11_child_caller_sp - policy_depth);
        }
    };
    o11_during_publish = [&] {
        const FreshNormalReady* window = fresh_normal_ready;
        const PendingOverlay* top = PendingOverlay::top;
        const LoadScript& script = test.load;
        const uint32_t caller_sp = script.id == 2 ? o11_child_caller_sp : stack_top;
        check(window && window->published && window->id == script.id && window->h == script.header &&
              window->text == script.header + 0x40 && window->ordinal == script.id && window->pc == script.stub &&
              window->slot == 0 && window->target == script.header + 0x40,
              "O11 F1 publication inside the window of exactly this load's prepared image");
        check(top && top->pc == script.stub && top->id == script.id && !top->alternate &&
              top->phase == PendingOverlay::Phase::awaiting &&
              (script.id == 1 ? top->previous == nullptr
                              : top->previous && top->previous->pc == fresh_stub && top->previous->id == 1 &&
                                top->previous->phase == PendingOverlay::Phase::entry),
              "O11 F1 publication under this load's awaiting frame; the child's encloses the parent's entry frame");
        check(test.events.back() == "invalidate group" && !test.cache_open,
              "O11 F1 publication follows this load's last preparation event");
        check(uint32_t(test.context.r29) == caller_sp - policy_reservation,
              "O11 F1 the policy runs in its measured frame below its own 16 homes at this load's caller SP");
        check_fresh_loaded_image();
        check_fresh_thunk();
        check_fresh_stub_group(stub_jump(script.header), "O11 F1 publication follows this load's stub rewrite");
        ++windows;
    };
    o11_after_camera = [&] {
        o11_expect_publication_refusal("overlay publication repeated in one ready point", test.load.header,
                                       test.load.id, test.load.header + 0x40);
        ++late_refusals;
    };
    test.during_entry = [&](uint8_t* rdram, recomp_context* ctx) {
        const PendingOverlay* frame = PendingOverlay::top;
        check(fresh_normal_ready == nullptr, "O11 F1 window closed before every entry");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point", frame->id == 1 ?
                                       first_header : child_header, frame->id, frame->id == 1 ? fresh_text : child_text);
        ++entry_refusals;
        if (frame->id == 1) {
            ++parent_entries;
            check(ctx == &test.context && frame->pc == fresh_stub && !frame->alternate && frame->previous == nullptr &&
                  frame->phase == PendingOverlay::Phase::entry && ctx->r29 == address(stack_top) &&
                  ctx->r31 == address(caller_ra), "O11 F1 parent entry under its frame with the caller SP and RA");
            check(o11_arguments_are(ctx, repeating ? 0x8B000000 : 0x8A000000), "O11 F1 parent arguments at its entry");
            check(overlay_publications == publications + (repeating ? 2u : 1u) &&
                  overlay_nested == nested + (repeating ? 1u : 0u) &&
                  overlay_repeated == repeated + (repeating ? 1u : 0u), "O11 F1 counters at the parent entry");
            if (repeating) test.load.active = false; // the repeat may not reach any loader service
            o11_parent_calls_child(rdram, ctx, child_script, !repeating, child_v0, child_v1, child_f2);
            return;
        }
        ++child_entries;
        check(ctx == &test.context && frame->pc == child_stub && frame->id == 2 && !frame->alternate &&
              frame->phase == PendingOverlay::Phase::entry && frame->previous && frame->previous->pc == fresh_stub &&
              frame->previous->id == 1 && frame->previous->phase == PendingOverlay::Phase::entry,
              "O11 F1 child entry under its own frame, above the parent's entry frame");
        check(ctx->r29 == address(o11_child_caller_sp) && ctx->r31 == address(parent_return),
              "O11 F1 child entry at the child caller SP and RA");
        check(o11_arguments_are(ctx, child_argument_base), "O11 F1 the child's arguments reach the child entry");
        check(overlay_publications == publications + 2 && overlay_nested == nested + 1 &&
              overlay_repeated == repeated + (repeating ? 2u : 0u), "O11 F1 counters at the child entry");
        check(uint32_t(section_addresses[synthetic_sections[1].index]) == fresh_text &&
              uint32_t(section_addresses[synthetic_sections[2].index]) == child_text &&
              get_function(int32_t(child_text)) == normal_entry, "O11 F1 both images live at the child entry");
        if (!repeating) {
            check(!child_above.empty() && o11_words(o11_child_caller_sp, stack_top + 16) == child_above,
                  "O11 F1 child caller homes, parent frame and caller homes intact across the child ready call");
            check(!child_below.empty() &&
                  o11_words(floor, o11_child_caller_sp - policy_depth) == child_below,
                  "O11 F1 nothing written below the child policy's measured depth");
            check_fresh_loaded_image();
            check_fresh_thunk();
            check_fresh_stub_group(stub_jump(child_header), "O11 F1 child entry follows its stub rewrite");
        }
    };
    test.after_entry = [&](uint8_t*, recomp_context* ctx) {
        if (PendingOverlay::top->id != 2) return;
        ctx->r2 = address(child_v0);
        ctx->r3 = address(child_v1);
        ctx->f2.u64 = child_f2;
    };
    auto finish = [&] { o11_clear_observers(); test.during_entry = nullptr; test.after_entry = nullptr; };
    try {
        set_fresh_arguments(0x8A000000);
        const recomp_context before = test.context;
        _gsmaker_entrypoint_2(test.memory.data(), &test.context);
        check_saved(before);
        check(test.context.r2 == address(0x87654321) && test.context.r3 == address(0xABCDEF12) &&
              test.context.f2.u64 == 0x1020304050607080ull, "O11 F1 the parent's results return to the stub caller");
        check(PendingOverlay::top == nullptr && !test.pi_held &&
              !test.cache_open, "O11 F1 no frame, PI hold or cache pair survives");
        std::vector<std::string> expected = o11_fresh_preparation("read 100", "read 104", "read 204", "read 20C");
        for (const char* name : {"publish", "camera"}) expected.emplace_back(name);
        const auto child = o11_fresh_preparation("read 104", "read 108", "read 344", "read 34C");
        expected.insert(expected.end(), child.begin(), child.end());
        for (const char* name : {"publish", "camera", "entry", "entry"}) expected.emplace_back(name);
        check(test.events == expected, "O11 F1 exact order: parent preparation and publication, then the child's "
                                       "preparation, publication and entry inside the parent entry");
        check(overlay_publications == publications + 2 && overlay_nested == nested + 1 && overlay_repeated == repeated,
              "O11 F1 two publications, one nested carrier, no repeat");
        check(windows == 2 && late_refusals == 2 && early_refusals == 6 && entry_refusals == 2 &&
              parent_entries == 1 && child_entries == 1, "O11 F1 two windows, the probes and one entry each");
        check(o11_publications.size() == records + 2 && o11_publications[records].window &&
              o11_publications[records].id == 1 && o11_publications[records + 1].window &&
              o11_publications[records + 1].awaiting_normal && o11_publications[records + 1].id == 2,
              "O11 F1 both publications are window publications, parent then child");
        check(word(count_address) == 2 && word(list_address) == first_header && word(list_address + 4) == child_header &&
              word(list_address + 8) == 0 && half(first_header + 0x30) == 0 && half(child_header + 0x30) == 1,
              "O11 F1 list: parent at index 0, child at index 1");
        check(word(fresh_stub) == stub_jump(first_header) && word(child_stub) == stub_jump(child_header) &&
              word(fresh_stub - 8) == syscall_stub(3, 0) && word(child_stub + 8) == syscall_stub(3, 0),
              "O11 F1 both stubs rewritten; the guard and follower untouched");
        // Repeat: both stubs are jumps; nothing is prepared or published.
        repeating = true;
        const auto memory_before = test.memory;
        const size_t events_before = test.events.size();
        set_fresh_arguments(0x8B000000);
        const recomp_context repeat_before = test.context;
        _gsmaker_entrypoint_2(test.memory.data(), &test.context);
        check_saved(repeat_before);
        check(PendingOverlay::top == nullptr && test.events.size() == events_before + 2 &&
              test.events[events_before] == "entry" && test.events[events_before + 1] == "entry",
              "O11 F1 the nested repeat adds only the two entries");
        check(overlay_publications == publications + 2 && overlay_repeated == repeated + 2 && overlay_nested == nested + 1 &&
              o11_publications.size() == records + 2, "O11 F1 the nested repeat publishes nothing and counts two repeats");
        check(test.memory == memory_before,
              "O11 F1 the nested repeat writes no guest RAM (both thunk age stores find zero)");
        check(parent_entries == 2 && child_entries == 2 && entry_refusals == 4, "O11 F1 the repeat entered both once");
    } catch (...) {
        finish();
        throw;
    }
    finish();
    test.load.active = false;
}

// O11 phase 2a F2, flipped in O11 phase 2c: fresh ALT episodes publish through the ALT ready window (the shared guest
// policy and the typed service); before 2c they characterised the native publish_first_image site, now deleted.
// Top-level: the actual stub with the authored ALT delay form, twice in a row (an ALT is fresh again after its own
// wrapper unloads it). Nested: the child stub as a fresh ALT under a fresh normal parent's entry (the 708 shape).
// o11_alternate_side is the allocation side the actual handler requests for these authored ALT loads (the guest load
// takes side 1 for a nonzero third argument); the allocator double refuses any other side.
constexpr uint32_t o11_alternate_side = 1;
void o11_fresh_alternate_case(bool nested, int main_label = 6) {
    reset_case();
    test.thread_id = main_label; // N1: the main object label only; 6 is the shipped label
    o11_author_two_images(nested ? 0 : 1, 1); // flags bit0 with one BSS block: reset bit 1
    word(fresh_stub - 8, syscall_stub(3, 0));
    word(fresh_stub - 4, 0x20080008);
    word(fresh_stub, fresh_descriptor);
    word(fresh_stub + 4, nested ? fresh_delay : alternate_delay);
    word(child_stub, syscall_stub(2, 0));
    word(child_stub + 4, nested ? alternate_delay : 0x20080004);
    word(child_stub + 8, syscall_stub(3, 0));
    word(child_stub + 12, 0x20080004);
    check_resident_providers();
    LoadScript alternate_script = nested ? o11_child_script(alternate_delay, 1, parent_return) : o11_parent_script();
    if (!nested) {
        alternate_script.delay = alternate_delay;
        alternate_script.header_word3 = 1;
        alternate_script.alternate = true;
        alternate_script.caller = caller_ra;
    }
    alternate_script.side = o11_alternate_side;
    const uint32_t h = alternate_script.header, text = h + 0x40;
    const unsigned id = alternate_script.id;
    test.reset_stub = alternate_script.stub;
    test.reset_stub_header = h;
    test.reset_stub_id = id;
    const unsigned publications = overlay_publications, completed = alternate_completed, nested_count = overlay_nested;
    const size_t records = o11_publications.size();
    unsigned alt_publications = 0, alt_entries = 0, wrapper_probes = 0, early_refusals = 0;
    o11_after_invalidate = [&](const std::string&) {
        check(fresh_normal_ready == nullptr, "O11 F2 no ready window during the preparation");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point", test.load.header,
                                       test.load.id, test.load.header + 0x40);
        ++early_refusals;
    };
    o11_during_publish = [&] {
        const PendingOverlay* top = PendingOverlay::top;
        if (!test.load.alternate) return; // the nested variant's parent publishes through its window
        const FreshNormalReady* window = fresh_normal_ready;
        check(window && window->alternate && window->published && window->id == id && window->h == h &&
              window->text == text && window->pc == alternate_script.stub && window->slot == 0 && window->target == text,
              "O11 2c F2 ALT publication inside the ALT window of exactly this prepared image");
        check(uint32_t(test.context.r29) == (nested ? o11_child_caller_sp : stack_top) - policy_reservation,
              "O11 2c F2 the shared policy runs in its measured reservation below the ALT stub caller's SP");
        check(top && top->alternate && top->pc == alternate_script.stub && top->id == id &&
              top->phase == PendingOverlay::Phase::awaiting && top->h == h && top->text == text &&
              (nested ? top->previous && top->previous->id == 1 && top->previous->phase == PendingOverlay::Phase::entry
                      : top->previous == nullptr),
              "O11 F2 ALT publication under the admitted awaiting ALT frame");
        check(test.events.back() == "invalidate group" && !test.cache_open,
              "O11 F2 ALT publication follows its last preparation event");
        check_fresh_loaded_image();
        check_fresh_thunk();
        check_fresh_stub_group(stub_jump(h), "O11 F2 ALT publication follows the stub rewrite");
        ++alt_publications;
    };
    o11_after_camera = [&] {
        if (!test.load.alternate) return;
        o11_expect_publication_refusal("overlay publication repeated in one ready point", h, id, text);
    };
    test.during_reset = [&](uint8_t*, recomp_context*, uint32_t header) {
        if (header != h) return;
        check(PendingOverlay::top && PendingOverlay::top->alternate &&
              PendingOverlay::top->phase == PendingOverlay::Phase::wrapper, "O11 F2 reset runs in the wrapper phase");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point", h, id, text);
        ++wrapper_probes;
    };
    test.during_entry = [&](uint8_t* rdram, recomp_context* ctx) {
        const PendingOverlay* frame = PendingOverlay::top;
        if (nested && frame->id == 1) {
            o11_parent_calls_child(rdram, ctx, alternate_script, true, 0x87654321, 0xABCDEF12, 0x1020304050607080ull);
            return;
        }
        ++alt_entries;
        check(frame->alternate && frame->id == id && frame->pc == alternate_script.stub &&
              frame->phase == PendingOverlay::Phase::entry && frame->h == h && frame->text == text,
              "O11 F2 ALT entry under its entry-phase frame");
        check(fresh_normal_ready == nullptr, "O11 F2 no window during the ALT entry");
        o11_expect_publication_refusal("overlay publication outside a fresh ready point", h, id, text);
        check(ctx->r31 == address(h + 0x18) && ctx->r8 == 0, "O11 F2 the checked thunk's entry call: ra H+0x18, t0 slot");
        // The reentry (and so a future ALT ready window) runs at the SP the stub caller had at the fresh SYSCALL, which
        // is the SP the resource-entry line logs for 708.
        check(ctx->r29 == address(nested ? o11_child_caller_sp : stack_top),
              "O11 F2 the ALT entry runs at the stub caller's SP: the reentry SP equals the fresh-entry SP");
        check(o11_arguments_are(ctx, nested ? child_argument_base : (alt_entries == 1 ? 0x8A000000 : 0x8B000000)),
              "O11 F2 the stub caller's arguments reach the ALT entry");
        check(uint32_t(section_addresses[synthetic_sections[id].index]) == text && get_function(int32_t(text)) == normal_entry,
              "O11 F2 the ALT image is live at its entry");
        check(overlay_publications == publications + (nested ? 1u : 0u) + alt_entries,
              "O11 F2 one publication per ALT episode at its entry");
        test.load.active = false; // the load is complete; the wrapper's free is the ordinary one
    };
    auto finish = [&] {
        o11_clear_observers();
        test.during_entry = nullptr;
        test.during_reset = nullptr;
    };
    try {
        const unsigned episodes = nested ? 1 : 2;
        for (unsigned episode = 0; episode < episodes; ++episode) {
            if (nested) {
                o11_begin_load(o11_parent_script(), 1, fresh_text);
            } else {
                if (episode) alternate_script.descriptor = syscall_stub(1, 1); // the restored fresh form
                o11_begin_load(alternate_script, 1, fresh_text);
            }
            const size_t base = test.events.size();
            set_fresh_arguments(episode ? 0x8B000000 : 0x8A000000);
            const recomp_context before = test.context;
            _gsmaker_entrypoint_2(test.memory.data(), &test.context);
            check_saved(before);
            check(PendingOverlay::top == nullptr && !test.pi_held &&
                  !test.cache_open, "O11 F2 no frame, PI hold or cache pair survives");
            check(test.context.r2 == address(0x87654321) && test.context.r3 == address(0xABCDEF12) &&
                  test.context.f2.u64 == 0x1020304050607080ull, "O11 F2 the entry's results return to the stub caller");
            if (!nested) {
                check(test.context.f0.u64 == ((uint64_t(h) << 32) | 1),
                      "O11 F2 the original wrapper's F0 reload of the unload home-area stores");
            }
            std::vector<std::string> expected(test.events.begin(), test.events.begin() + std::ptrdiff_t(base));
            if (nested) {
                const auto parent = o11_fresh_preparation("read 100", "read 104", "read 204", "read 20C");
                expected.insert(expected.end(), parent.begin(), parent.end());
                for (const char* name : {"publish", "camera"}) expected.emplace_back(name);
                const auto child = o11_fresh_preparation("read 104", "read 108", "read 344", "read 34C");
                expected.insert(expected.end(), child.begin(), child.end());
                for (const char* name : {"publish", "camera", "entry", "reset", "unpublish", "free", "entry"})
                    expected.emplace_back(name);
            } else {
                const auto prep = o11_fresh_preparation("read 100", "read 104", "read 204", "read 20C");
                expected.insert(expected.end(), prep.begin(), prep.end());
                for (const char* name : {"publish", "camera", "entry", "reset", "unpublish", "free"})
                    expected.emplace_back(name);
            }
            check(test.events == expected, "O11 F2 exact order: preparation, one publication, entry, then the actual "
                                           "wrapper's reset, unpublication and free");
            check(uint32_t(section_addresses[synthetic_sections[id].index]) == 0x80800000 &&
                  !func_map.contains(int32_t(text)), "O11 F2 the ALT image is unpublished after its wrapper");
            check(word(alternate_script.stub) == syscall_stub(id, 1) && word(alternate_script.stub + 4) == alternate_delay,
                  "O11 F2 the ALT stub is its fresh form again (declared reset restoration), delay retained");
            check(word(count_address) == (nested ? 1u : 0u) && word(list_address + 4 * (nested ? 1 : 0)) == 0,
                  "O11 F2 the ALT left the list: count and tail");
            if (nested) {
                check(word(list_address) == first_header &&
                      uint32_t(section_addresses[synthetic_sections[1].index]) == fresh_text &&
                      overlay_nested == nested_count + 1, "O11 F2 nested: the parent stays listed and live");
            }
        }
        check(alt_publications == episodes && alt_entries == episodes && wrapper_probes == episodes &&
              alternate_completed == completed + episodes, "O11 F2 one publication, entry and wrapper per episode");
        check(overlay_publications == publications + episodes + (nested ? 1u : 0u),
              "O11 F2 publications: one per ALT episode (plus the nested parent's window publication)");
        unsigned alt_records = 0;
        for (size_t i = records; i < o11_publications.size(); ++i) {
            const auto& record = o11_publications[i];
            if (record.alternate_top) {
                ++alt_records;
                check(record.window && record.alternate_window && record.id == id && record.h == h,
                      "O11 2c F2 every ALT publication is through its ALT window");
            } else {
                check(nested && record.window && record.id == 1, "O11 F2 the only other record is the parent's window");
            }
        }
        check(alt_records == episodes, "O11 F2 one ALT publication record per episode");
        check(early_refusals == 3 * episodes + (nested ? 3u : 0u), "O11 F2 refused before each window or ALT site");
    } catch (...) {
        finish();
        throw;
    }
    finish();
    test.load.active = false;
}

void o11_phase2a_cases() {
    o11_nested_fresh_normal_case();
    o11_fresh_alternate_case(false);
    o11_fresh_alternate_case(true);
    o11_fresh_alternate_case(true, 9); // N1: dispatcher, publication, wrapper and prefree with main label 9
}

// Every recorded provider publication (O11 phase 2c): every first publication was inside a ready window; every one
// under an ALT frame was inside an ALT window, and every other window was a normal one.
void o11_publication_summary() {
    unsigned window_records = 0, alternate_records = 0;
    for (const auto& record : o11_publications) {
        if (record.alternate_top)
            check(record.window && record.alternate_window, "O11 2c every ALT publication is through an ALT window");
        else if (record.window)
            check(!record.alternate_window, "O11 2c a normal publication is through a normal window");
        if (record.window) ++window_records;
        if (record.alternate_top) ++alternate_records;
    }
    check(window_records >= 9 && alternate_records >= 4,
          "O11 2c fresh normal, prepared-window and ALT publications all used a ready window");
}

// O11 phase 2c F4 (ALT): the same three import-boundary faults under the ALT window, through a top-level fresh ALT.
// Mode-specific effects as for normal loads; the ALT entry and its wrapper are never reached.
void o11_alternate_policy_failure_case(int mode, const char* reason) {
    const unsigned publications = overlay_publications, completed = alternate_completed;
    const size_t records = o11_publications.size();
    o11_boundary_mode = mode;
    bool refused = false;
    try {
        o11_fresh_alternate_case(false);
    } catch (const Refusal& error) {
        o11_boundary_mode = 0;
        if (error.what() != std::string(reason))
            throw std::runtime_error(std::string("O11 2c ALT refusal '") + error.what() + "' is not '" + reason + "'");
        refused = true;
    }
    o11_boundary_mode = 0;
    check(refused, "O11 2c ALT ready-policy failure is refused");
    check(fresh_normal_ready == nullptr && PendingOverlay::top == nullptr, "O11 2c ALT refusal leaves no window or frame");
    check(alternate_completed == completed && std::count(test.events.begin(), test.events.end(), "entry") == 0 &&
          std::count(test.events.begin(), test.events.end(), "reset") == 0,
          "O11 2c a refused ALT policy reaches neither the entry nor the wrapper");
    const bool live = uint32_t(section_addresses[synthetic_sections[1].index]) == fresh_text;
    if (mode == 2) {
        check(overlay_publications == publications + 1 && o11_publications.size() == records + 1 &&
              o11_publications.back().alternate_window && live,
              "O11 2c ALT mode 2: exactly one ALT window publication and no entry");
    } else {
        check(overlay_publications == publications && o11_publications.size() == records && !live,
              "O11 2c ALT modes 1 and 3: no publication or provider");
    }
}
void o11_phase2c_cases() {
    o11_alternate_policy_failure_case(1, "fresh alternate ready policy returned without its one publication");
    o11_alternate_policy_failure_case(2, "fresh alternate ready policy SP/callee-saved/FR return");
    o11_alternate_policy_failure_case(3, "overlay publication identity differs from the prepared image");
}

// Direct candidate-load cases (LOAD_OPERATION_CONTRACT_SOL_01). They expose the authored load's
// forwarding of side-choice, malformed, zero-size and NULL-allocation inputs to its declared
// services. They establish neither allocator validity nor safe malformed-image acceptance, and
// the direct load never publishes or changes pending/context ownership.
void begin_direct_load(uint32_t start_offset, uint32_t end_offset) {
    reset_case();
    word(rom_table_global, 0x100);
    word(side_override_global, 0);
    rom_word(0x100, start_offset); // ID1 start offset from table base
    rom_word(0x104, end_offset);   // ID1 end offset from table base
    test.load.active = true;
    test.load.rom_start = 0x100 + start_offset;
    test.load.rom_size = end_offset - start_offset;
    test.load.header = direct_header;
    test.load.backing = direct_backing;
    word(direct_header - 4, 0x6B6B6B6B);
    word(direct_header + direct_backing, 0x6C6C6C6C);
    test.publications_before = overlay_publications;
}
void begin_direct_ordinary_load(uint32_t word3) {
    begin_direct_load(fresh_rom_body - 0x100, fresh_rom_body - 0x100 + fresh_rom_size);
    author_fresh_image(fresh_rom_image(), word3);
}
std::vector<uint8_t> guest_bytes(uint32_t start, uint32_t size) {
    const uint8_t* first = test.memory.data() + (start - 0x80000000);
    return std::vector<uint8_t>(first, first + size);
}
void call_load(uint32_t id, uint32_t arg2) {
    test.context.r4 = address(id);
    test.context.r5 = address(direct_arg1);
    test.context.r6 = address(arg2);
    const recomp_context before = test.context;
    const auto providers_before = func_map;
    const size_t sections_before = loaded_sections.size();
    ovl_load(test.memory.data(), &test.context);
    check_saved(before);
    check(test.context.r2 == address(test.load.header), "load returns the sign-extended allocation in v0");
    check(PendingOverlay::top == nullptr, "direct load creates no pending frame");
    check(func_map == providers_before && loaded_sections.size() == sections_before &&
          overlay_publications == test.publications_before, "direct load never publishes or unpublishes");
    check(word(direct_header - 4) == 0x6B6B6B6B && word(direct_header + direct_backing) == 0x6C6C6C6C,
          "guards outside the fixed scripted backing");
}
void expect_direct_ordinary_trace() {
    expect_trace({"read 100", "read 104", "read 204", "read 20C", "alloc-sided", "alloc-hint", "dma"});
}
void check_direct_ordinary_image(uint32_t word3, uint32_t index) {
    const uint32_t h = direct_header;
    check(word(h) == 0x00100000 && word(h + 4) == 0x00000001 && word(h + 8) == 0x00010001 &&
          word(h + 0xC) == word3, "direct DMA copied the authored header");
    for (uint32_t offset = 0x10; offset < 0x28; offset += 4) {
        check(word(h + offset) == 0, "direct load installs no thunk");
    }
    check(word(h + 0x2C) == 0x71717272 && half(h + 0x30) == index && half(h + 0x32) == 0x7474,
          "direct load stores only the signed load index: no handler ID/group or age write");
    check(word(h + 0x34) == 0 && word(h + 0x38) == 0 && word(h + 0x3C) == 0x00040000 && word(h + 0x44) == 0x10,
          "direct load performs no relocation");
    check(word(h + 0x40) == inert_text_word(0) && word(h + 0x13C) == inert_text_word(0xFC),
          "authored text copied unchanged");
    check(word(h + 0x140) == 0 && word(h + 0x144) == 0 && word(h + 0x148) == 0 && word(h + 0x14C) == 0,
          "actual ovl_clear_bss zeroed the 16-byte BSS");
    check(word(h + 0x150) == 0xEEEEEEEE && word(h + direct_backing - 4) == 0xEEEEEEEE,
          "scripted backing beyond the 0x150-byte request untouched");
}
void load_side_cases() {
    // Global override nonzero: side 1 although arg2 and the flags are zero.
    begin_direct_ordinary_load(0);
    word(side_override_global, 7);
    test.load.side = 1;
    call_load(1, 0);
    expect_direct_ordinary_trace();
    check(word(side_override_global) == 7, "the load reads but never changes the side override");
    check(word(count_address) == 1 && word(list_address) == direct_header && word(list_address + 4) == 0,
          "empty-list append and count increment");
    check_direct_ordinary_image(0, 0);
    test.load.active = false;

    // Override zero, arg2 nonzero: side 1, appended to a nonempty list.
    begin_direct_ordinary_load(0);
    prepare_header(second_header, 2, 0);
    word(count_address, 1);
    test.load.count = 1;
    test.load.side = 1;
    const auto previous_header = guest_bytes(second_header, 0x140);
    call_load(1, 0x40);
    expect_direct_ordinary_trace();
    check(word(count_address) == 2 && word(list_address) == second_header && word(list_address + 4) == direct_header &&
          word(list_address + 8) == 0, "nonempty-list append at the current count");
    check(guest_bytes(second_header, 0x140) == previous_header, "previous header and image bytes unchanged");
    check(uint32_t(section_addresses[synthetic_sections[2].index]) == second_header + 0x40 &&
          get_function(int32_t(second_header + 0x40)) == normal_entry &&
          get_function(int32_t(second_header + 0x60)) == other_entry, "unrelated published providers unchanged");
    check_direct_ordinary_image(0, 1);
    test.load.active = false;

    // Override zero, arg2 zero, header flag8: side 1.
    begin_direct_ordinary_load(0x00000008);
    test.load.side = 1;
    call_load(1, 0);
    expect_direct_ordinary_trace();
    check(word(count_address) == 1 && word(list_address) == direct_header && word(list_address + 4) == 0,
          "flag8 image appended at index 0");
    check_direct_ordinary_image(0x00000008, 0);
    test.load.active = false;
}
void load_flag80_zero_decoded_case() {
    // Flag80 whose first payload word has high16 0: decoded size 0, so the fifth ROM read is made,
    // header16 + BSS0 is requested and the later branch is direct DMA of the whole 0x40-byte
    // extent. The request is smaller than the body; that is forwarded, not validated.
    constexpr uint32_t body = 0x340;
    constexpr uint32_t body_size = 0x40;
    begin_direct_load(body - 0x100, body - 0x100 + body_size);
    rom_word(body + 0x00, 0x00040000); // text 4 blocks; never relocated here
    rom_word(body + 0x04, 0x00000000); // data 0, BSS 0
    rom_word(body + 0x08, 0x00010000); // 1 entrypoint, no short relocations
    rom_word(body + 0x0C, 0x00000080); // flag80
    rom_word(body + 0x10, 0x0000C0DE); // first payload word: high16 0
    rom_word(body + 0x2C, 0x71717272); // runtime ID/group sentinels
    rom_word(body + 0x30, 0x73737474); // runtime index/age sentinels
    rom_word(body + 0x3C, 0x3C3C3C3C); // last authored word of the extent
    test.load.request = 16;
    call_load(1, 0);
    expect_trace({"read 100", "read 104", "read 344", "read 34C", "read 350", "alloc-sided", "alloc-hint", "dma"});
    for (uint32_t offset = 0; offset < body_size; offset += 4) {
        if (offset == 0x30) {
            continue;
        }
        check(word(direct_header + offset) == rom_read(body + offset), "direct DMA copied the whole flagged extent");
    }
    check(half(direct_header + 0x30) == 0 && half(direct_header + 0x32) == 0x7474,
          "the signed load index store keeps the DMA'd age");
    check(word(direct_header + body_size) == 0xEEEEEEEE && word(direct_header + direct_backing - 4) == 0xEEEEEEEE,
          "zero BSS leaves the poisoned backing beyond the DMA");
    check(word(count_address) == 1 && word(list_address) == direct_header && word(list_address + 4) == 0,
          "flagged zero-decoded image appended at index 0");
    test.load.active = false;
}
void load_zero_rom_size_case() {
    // ROM start == end, header words BSS0/flags0: request 0, mark, zero-byte DMA, actual zero-BSS
    // helper, append/index/increment/return. The backing is preseeded and must survive.
    constexpr uint32_t body = 0x3C0;
    constexpr uint32_t preseed = 0x5D5D5D5D;
    begin_direct_load(body - 0x100, body - 0x100);
    rom_word(body + 0x04, 0x00000000); // BSS 0
    rom_word(body + 0x0C, 0x00000000); // flags 0
    test.load.request = 0;
    test.load.poison_backing = false;
    for (uint32_t offset = 0x10; offset < direct_backing; offset += 4) {
        word(direct_header + offset, preseed);
    }
    for (uint32_t offset = 0; offset < 0x10; offset += 4) {
        word(direct_header + offset, 0); // zero header: BSS 0 for the actual helper
    }
    word(direct_header + 0x30, 0x5E5E1357); // distinctive load index and age
    call_load(1, 0);
    expect_trace({"read 100", "read 104", "read 3C4", "read 3CC", "alloc-sided", "alloc-hint", "dma"});
    for (uint32_t offset = 0; offset < 0x10; offset += 4) {
        check(word(direct_header + offset) == 0, "zero-byte DMA leaves the zero header");
    }
    check(half(direct_header + 0x30) == 0 && half(direct_header + 0x32) == 0x1357,
          "the actual index store replaces the preseeded index and keeps the age");
    for (uint32_t offset = 0x10; offset < direct_backing; offset += 4) {
        if (offset == 0x30) {
            continue;
        }
        check(word(direct_header + offset) == preseed, "zero-byte DMA and zero BSS replace no backing byte");
    }
    check(word(count_address) == 1 && word(list_address) == direct_header && word(list_address + 4) == 0,
          "zero-size image appended at index 0");
    test.load.active = false;
}
void load_null_allocation_case() {
    // A NULL primary allocation is forwarded to the mark call, whose double stops there before
    // any dereference. No returned failure path or restored ABI is asserted after the stop.
    begin_direct_ordinary_load(0);
    test.load.header = 0;
    test.load.poison_backing = false;
    const auto providers_before = func_map;
    const auto backing_before = guest_bytes(direct_header - 4, direct_backing + 8);
    test.context.r4 = address(1);
    test.context.r5 = address(direct_arg1);
    test.context.r6 = 0;
    bool stopped = false;
    try {
        ovl_load(test.memory.data(), &test.context);
    } catch (const NullMarkStop&) {
        stopped = true;
    }
    check(stopped, "NULL allocation reaches the declared mark(NULL) stop");
    expect_trace({"read 100", "read 104", "read 204", "read 20C", "alloc-sided", "alloc-hint"});
    check(word(count_address) == 0 && word(list_address) == 0, "NULL forwarding leaves the list and count unchanged");
    check(func_map == providers_before && PendingOverlay::top == nullptr &&
          overlay_publications == test.publications_before,
          "NULL forwarding leaves providers and pending frames unchanged");
    check(guest_bytes(direct_header - 4, direct_backing + 8) == backing_before, "no scripted storage written");
    test.load.active = false;
}
}

// O12 pressure-prefix interpositions: host calls that add no guest frame and change no guest register or memory
// beyond the actual subject or native service they forward to. Every exception propagates unchanged.
void has_free_block_after(uint8_t* rdram, recomp_context* ctx) {
    check(!test.pressure.c0_direct, "pressure predicate entered during the direct finder case");
    o12_actual_has_free_block_after(rdram, ctx);
    test.pressure.predicate_results.push_back(uint32_t(ctx->r2)); // Records the actual r2; returns it unchanged.
}
void o12_pressure_boundary_refusal(uint8_t* rdram, recomp_context* ctx, uint32_t pc) {
    test.pressure.hooks_entered.push_back(pc);
    baseline_overlay_boundary_refusal(rdram, ctx, pc); // Current native admission or refusal, unchanged.
    test.pressure.hooks_returned.push_back(pc);
}
[[noreturn]] void forbidden_pressure_service(const char* name) {
    test.pressure.forbidden_entries.emplace_back(name);
    throw std::runtime_error(std::string("forbidden pressure service entered: ") + name);
}
void func_800BFCC4(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800BFCC4"); }
void func_800D6E54(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800D6E54"); }
void func_8008B6E0(uint8_t*, recomp_context*) { forbidden_pressure_service("func_8008B6E0"); }
void func_800FFD10(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800FFD10"); }
void func_80100670(uint8_t*, recomp_context*) { forbidden_pressure_service("func_80100670"); }
void func_800D58CC(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800D58CC"); }
void func_800A8168(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800A8168"); }
void func_800B59E0(uint8_t*, recomp_context*) { forbidden_pressure_service("func_800B59E0"); }
void func_8001C0A0(uint8_t* rdram, recomp_context* ctx) {
    auto& p = test.pressure;
    if (!p.c0_forward) forbidden_pressure_service("func_8001C0A0");
    check(!p.c0_inside && rdram == test.memory.data() && ctx == &test.context,
          "C0A0 uses the direct allocator's RDRAM and current guest context");
    const auto sp = ctx->r29;
    check(uint32_t(sp) == stack_top - 48 - 40, "C0A0 entered below allocator and finder frames");
    ++p.c0_entries;
    p.c0_inside = true;
    try {
        p4_actual_c0a0(rdram, ctx);
    } catch (...) {
        p.c0_inside = false;
        throw;
    }
    p.c0_inside = false;
    ++p.c0_returns;
    check(ctx->r29 == sp, "C0A0 restored its actual entry SP");
}

void func_8001BD30(uint8_t* rdram, recomp_context* ctx) {
    auto& p = test.pressure;
    if (!p.c0_inside) {
        p4_actual_bd30(rdram, ctx);
        return;
    }
    const auto sp = ctx->r29;
    check(uint32_t(sp) == stack_top - 48 - 40 - 40, "BD30 called inside the measured C0A0 frame");
    const uint32_t arg = uint32_t(ctx->r4);
    p4_actual_bd30(rdram, ctx);
    ++p.c0_leaf_returns;
    if (arg == p.c0_request) ++p.c0_request_matches;
    if (p.c0_heap_first <= arg && arg < p.c0_heap_end) ++p.c0_heap_matches;
    if (uint32_t(ctx->r2) != arg) ++p.c0_changed_low;
    check(ctx->r29 == sp, "actual BD30 restored SP");
}
void func_8001E5DC(uint8_t*, recomp_context*) { forbidden_pressure_service("func_8001E5DC"); }

namespace {
// O12 pressure-prefix groups (GEOMETRY_ASSERTIONS_SOL_02): authored constants and expected extents for the S/L/B/R/T
// heap around the existing overlay header H. Headers use the recomp.h word macros at the normalized offsets/masks;
// no host struct models the guest ABI and no test code makes an allocator decision.
constexpr uint32_t heap_start_global = 0x8007E990; // D_8007E990
constexpr uint32_t heap_size_global = 0x8007BF00;  // D_8007BF00
constexpr uint32_t heap_used_global = 0x8003F750;  // D_8003F750
constexpr uint32_t heap_prev = 0, heap_next = 4, heap_unknown8 = 8, heap_flags = 12;
constexpr uint32_t heap_prev_free = 16, heap_next_free = 20;
// Flags word: overhead 0xFFFFFF00 >> 8, state 0xC0 >> 6, unknown26 0x30, marks 0x0C, side 0x03.
constexpr uint32_t heap_state_empty = 0, heap_state_used = 1, heap_state_permanent = 2;
constexpr uint32_t pressure_heap_start = first_header - 0x90; // S, first permanent sentinel
constexpr uint32_t pressure_heap_bytes = 0x260;
constexpr uint32_t pressure_heap_end = pressure_heap_start + pressure_heap_bytes;
constexpr uint32_t pressure_left = first_header - 0x70;       // L, free total 0x60
constexpr uint32_t pressure_block = first_header - 0x10;      // B, overlay allocation total 0x160
constexpr uint32_t pressure_right = first_header + 0x150;     // R, free total 0x60
constexpr uint32_t pressure_last = first_header + 0x1B0;      // T, last permanent sentinel
constexpr uint32_t pressure_retry_payload = first_header - 0x60;
constexpr uint32_t pressure_residual = first_header + 0x160;
constexpr uint32_t pressure_request = 0x1C0;
constexpr uint32_t pressure_fit_request = 0x40;
constexpr uint32_t overlay_image_bytes = 0x150;               // prefix 0x40 + section 0x100 + BSS 0x10
constexpr uint32_t overlay_payload = pressure_right - pressure_block - 16;
constexpr uint32_t overlay_plus_neighbor_payload = pressure_last - pressure_block - 16;
constexpr uint32_t coalesced_payload = pressure_last - pressure_left - 16;
constexpr uint32_t heap_guard_low = 0x5E5E5E5E;
constexpr uint32_t heap_guard_high = 0x5F5F5F5F;
constexpr const char* pressure_stop_reason = "original overlay lifetime/frame/SFX boundary";
static_assert(pressure_left - pressure_heap_start == 0x20 && pressure_block - pressure_left == 0x60 &&
              pressure_right - pressure_block == 0x160 && pressure_last - pressure_right == 0x60 &&
              pressure_heap_end - pressure_last == 0x20, "authored S/L/B/R/T totals conserve the 0x260-byte heap");
static_assert(0x50 < overlay_payload && overlay_payload < overlay_plus_neighbor_payload &&
              overlay_plus_neighbor_payload < pressure_request && pressure_request <= coalesced_payload,
              "0x50 < 0x150 < 0x1B0 < 0x1C0 <= 0x210");
static_assert(overlay_image_bytes == overlay_payload, "the overlay image is exactly its allocation payload");
static_assert(pressure_retry_payload == pressure_left + 16 && pressure_residual + 0x50 == pressure_last &&
              pressure_retry_payload <= first_header + 0x40 && first_header + 0x60 < pressure_residual,
              "expected retry allocation spans both old entry providers; residual total 0x50 ends at T");

void author_heap_block(uint32_t block, uint32_t prev, uint32_t next, uint32_t state) {
    word(block + heap_prev, prev);
    word(block + heap_next, next);
    word(block + heap_unknown8, 0);
    word(block + heap_flags, state << 6); // overhead 0, side 0, unknown and mark bits 0
}
void author_free_links(uint32_t block, uint32_t prev_free, uint32_t next_free) {
    word(block + heap_prev_free, prev_free);
    word(block + heap_next_free, next_free);
}
uint32_t heap_state(uint32_t block) {
    return (word(block + heap_flags) >> 6) & 3;
}
void author_pressure_heap(bool neighbors_free, uint32_t last = pressure_last) {
    const uint32_t end = last + 0x20;
    const uint32_t neighbor_state = neighbors_free ? heap_state_empty : heap_state_used;
    author_heap_block(pressure_heap_start, 0, pressure_left, heap_state_permanent);
    author_heap_block(pressure_left, pressure_heap_start, pressure_block, neighbor_state);
    author_heap_block(pressure_block, pressure_left, pressure_right, heap_state_used);
    author_heap_block(pressure_right, pressure_block, last, neighbor_state);
    author_heap_block(last, pressure_right, end, heap_state_permanent);
    if (neighbors_free) {
        author_free_links(pressure_heap_start, 0, pressure_left);
        author_free_links(pressure_left, pressure_heap_start, pressure_right);
        author_free_links(pressure_right, pressure_left, last);
        author_free_links(last, pressure_right, 0);
    } else {
        author_free_links(pressure_heap_start, 0, last); // FIRST.next_free == LAST
        author_free_links(last, pressure_heap_start, 0);
    }
    word(heap_start_global, pressure_heap_start);
    word(heap_size_global, end - pressure_heap_start);
    word(heap_used_global, neighbors_free ? 0x160 : last - pressure_left);
    word(pressure_heap_start - 4, heap_guard_low);
    word(end, heap_guard_high);
}
// Asserts an authored or observed shape: physical extents/backlinks, sentinels, reciprocal free links, accounting.
void check_pressure_heap(const std::vector<uint32_t>& physical, const std::vector<uint32_t>& states,
                         const std::vector<uint32_t>& free_order, uint32_t used, const char* stage, uint32_t last = pressure_last) {
    const uint32_t end = last + 0x20;
    check(physical.size() == states.size() && physical.size() >= 2 && physical.front() == pressure_heap_start &&
          physical.back() == last && states.front() == heap_state_permanent &&
          states.back() == heap_state_permanent, stage);
    check(word(heap_start_global) == pressure_heap_start && word(heap_size_global) == (end - pressure_heap_start) &&
          word(heap_used_global) == used, stage);
    check(word(pressure_heap_start + heap_prev) == 0 && word(last + heap_next) == end, stage);
    for (size_t i = 0; i < physical.size(); ++i) {
        check(heap_state(physical[i]) == states[i], stage);
        if (i + 1 < physical.size()) {
            check(physical[i] + 0x20 <= physical[i + 1] && word(physical[i] + heap_next) == physical[i + 1] &&
                  word(physical[i + 1] + heap_prev) == physical[i], stage);
        }
    }
    check(free_order.size() >= 2 && free_order.front() == pressure_heap_start && free_order.back() == last &&
          word(pressure_heap_start + heap_prev_free) == 0 && word(last + heap_next_free) == 0, stage);
    const auto empty_blocks = std::count(states.begin(), states.end(), heap_state_empty);
    check(size_t(empty_blocks) + 2 == free_order.size(), stage);
    for (size_t i = 0; i + 1 < free_order.size(); ++i) {
        check(word(free_order[i] + heap_next_free) == free_order[i + 1] &&
              word(free_order[i + 1] + heap_prev_free) == free_order[i], stage);
    }
    for (size_t i = 1; i + 1 < free_order.size(); ++i) {
        const auto found = std::find(physical.begin(), physical.end(), free_order[i]);
        check(found != physical.end() && states[size_t(found - physical.begin())] == heap_state_empty, stage);
    }
    check(word(pressure_heap_start - 4) == heap_guard_low && word(end) == heap_guard_high, stage);
}
void check_authored_heap(bool neighbors_free, const char* stage) {
    if (neighbors_free) {
        check_pressure_heap({pressure_heap_start, pressure_left, pressure_block, pressure_right, pressure_last},
                            {heap_state_permanent, heap_state_empty, heap_state_used, heap_state_empty,
                             heap_state_permanent},
                            {pressure_heap_start, pressure_left, pressure_right, pressure_last}, 0x160, stage);
    } else {
        check_pressure_heap({pressure_heap_start, pressure_left, pressure_block, pressure_right, pressure_last},
                            {heap_state_permanent, heap_state_used, heap_state_used, heap_state_used,
                             heap_state_permanent},
                            {pressure_heap_start, pressure_last}, 0x220, stage);
    }
}
void check_pressure_envelopes(uint32_t heap_end = pressure_heap_end) {
    struct Envelope { uint32_t start, end; };
    const Envelope envelopes[] = {
        {pressure_heap_start - 4, heap_end + 4},      // heap with guards
        {stack_top - stack_bytes - 4, stack_top + 0x14},       // stack, entry homes and guards
        {list_address, list_address + 4 * 352},                // overlay list capacity
        {count_address, count_address + 4},
        {cursor_address, cursor_address + 4},
        {heap_start_global, heap_start_global + 4},
        {heap_size_global, heap_size_global + 4},
        {heap_used_global, heap_used_global + 4},
        {stub_address, stub_address + 8},
        {resident_base, resident_base + resident_size},
        {busy_address, busy_address + 4},
        {side_override_global, side_override_global + 4},
    };
    for (size_t i = 0; i < std::size(envelopes); ++i) {
        for (size_t j = i + 1; j < std::size(envelopes); ++j) {
            check(envelopes[i].end <= envelopes[j].start || envelopes[j].end <= envelopes[i].start,
                  "pressure guest envelopes are pairwise disjoint");
        }
    }
    check(pressure_block + 16 <= first_header && first_header + overlay_image_bytes <= word(pressure_block + heap_next),
          "overlay image lies inside its used heap allocation payload");
}
void check_overlay_retained(const char* stage) {
    check(word(count_address) == 1 && word(list_address) == first_header && word(list_address + 4) == 0 &&
          uint32_t(section_addresses[synthetic_sections[1].index]) == first_header + 0x40 &&
          get_function(int32_t(first_header + 0x40)) == normal_entry &&
          get_function(int32_t(first_header + 0x60)) == other_entry, stage);
}
void prepare_pressure(uint8_t overlay_flags, bool neighbors_free) {
    reset_case();
    prepare_one(overlay_flags, 3); // existing ID1/ordinal1 header at H: index0, count1, age3, published H+0x40
    author_pressure_heap(neighbors_free);
    check_pressure_envelopes();
    check_authored_heap(neighbors_free, "authored pressure heap shape before entry");
    check_overlay_retained("overlay listed and published before entry");
    check(word(busy_address) == 0 && word(cursor_address) == 0 && word(side_override_global) == 0 &&
          PendingOverlay::top == nullptr, "busy, cursor, side override and pending chain start inactive");
    test.pressure.active = true;
}
void check_pressure_services(unsigned getter_calls, const char* stage) {
    check(test.getter_calls == getter_calls && test.pressure.forbidden_entries.empty() && test.lookup_calls == 0 &&
          test.previous_calls == 0 && test.allocator_calls == 0 && test.shift_calls == 0, stage);
}
// Connected-prefix terminal expectation. Unlike the direct-probe expect_refusal, it allows the actual guest stack and
// entry-home stores before the stop and compares every other guest byte, the providers and the recorded services.
void expect_connected_stop(uint32_t pc, const std::function<void()>& operation) {
    const auto providers_before = func_map;
    const auto memory_before = test.memory;
    const auto events_before = test.events;
    const size_t entered_before = test.pressure.hooks_entered.size();
    bool stopped = false;
    try {
        operation();
    } catch (const Refusal& error) {
        check(error.what() == std::string(pressure_stop_reason), "exact native pressure refusal reason");
        stopped = true;
    }
    check(stopped, "expected connected-prefix native refusal was not raised");
    const auto& entered = test.pressure.hooks_entered;
    check(entered.size() > entered_before && entered.back() == pc &&
          test.pressure.hooks_returned.size() + 1 == entered.size(),
          "the refusal propagated from inside the expected actual hook PC");
    check(func_map == providers_before && test.events == events_before,
          "connected prefix leaves providers and recorded services unchanged");
    const uint32_t stack_low = stack_top - stack_bytes;
    const uint32_t stack_high = stack_top + 16; // the entry's outgoing home words
    for (size_t offset = 0; offset < test.memory.size(); ++offset) {
        const uint32_t location = 0x80000000u + uint32_t(offset);
        const bool stack_or_home = location >= stack_low && location < stack_high;
        if (!stack_or_home && test.memory[offset] != memory_before[offset]) {
            throw std::runtime_error("connected prefix changed guest memory outside the measured stack/home area");
        }
    }
}

// The two arms differ only in the six camera placeholder requests. The side-2
// operation is the real allocator with the previously bound C0A0 provider.
void p4_camera_layout_pair() {
    constexpr uint32_t last = pressure_right + 0x437a0;
    constexpr uint32_t end = last + 0x20;
    auto arm = [&](bool retained) {
        reset_case();
        prepare_one(3, 3);
        author_pressure_heap(true, last);
        check_pressure_envelopes(end);
        const auto start_memory = test.memory;
        const auto providers = func_map;
        auto& script = test.pressure;
        script.active = true;
        std::vector<uint32_t> blocks;
        uint32_t right = pressure_right;
        uint32_t expected_used = 0x160;
        auto verify = [&](const std::vector<uint32_t>& ordered, uint32_t count, const char* stage) {
            std::vector<uint32_t> physical{pressure_heap_start, pressure_left, pressure_block};
            std::vector<uint32_t> states{heap_state_permanent, heap_state_empty, heap_state_used};
            for (uint32_t p : ordered) {
                physical.push_back(p - 16);
                states.push_back(heap_state_used);
            }
            physical.push_back(right); states.push_back(heap_state_empty);
            physical.push_back(last); states.push_back(heap_state_permanent);
            check_pressure_heap(physical, states, {pressure_heap_start, pressure_left, right, last}, count, stage, last);
        };
        verify(blocks, expected_used, "paired initial heap");
        auto add = [&](uint32_t bytes) {
            test.context.r5 = 0;
            invoke(o12_actual_heap_alloc_sided, bytes);
            const uint32_t payload = uint32_t(test.context.r2);
            check(payload == right + 16 && payload <= last - bytes, "camera request returned wrong span");
            blocks.push_back(payload);
            right = payload + bytes;
            expected_used += bytes + 16;
        };
        if (retained) { add(0x76c0); add(0x76c0); add(0x12c00); add(0x12c00); }
        add(0x1ae0); add(0x1ae0);
        if (retained) { add(0x5dc0); add(0x5dc0); }
        verify(blocks, expected_used, "live camera allocations before side-2 request");
        check(last-right == (retained ? 0x60u : 0x401c0u), "pair has wrong free extent");
        for (size_t i=0; i<blocks.size(); ++i) {
            const uint32_t stop=(i+1<blocks.size()) ? blocks[i+1]-16 : right;
            word(blocks[i],0x13570000u+uint32_t(i));
            word(stop-4,0xace90000u+uint32_t(i));
        }
        const auto live = test.memory;
        script.c0_direct = true;
        script.c0_forward = true;
        script.c0_request = pressure_fit_request;
        script.c0_heap_first = pressure_heap_start;
        script.c0_heap_end = end;
        test.context.r5 = 2;
        invoke(o12_actual_heap_alloc_sided, pressure_fit_request);
        script.c0_forward = false;
        script.c0_direct = false;
        check(!script.c0_inside && script.c0_entries == script.c0_returns, "unbalanced C0A0 scope");
        const uint32_t result = uint32_t(test.context.r2);
        const uint32_t after_used = word(heap_used_global);
        auto in_span = [&](uint32_t lo, uint32_t hi) {
            return result >= lo+16 && result <= hi-pressure_fit_request;
        };
        const bool left = in_span(pressure_left, pressure_block);
        const bool tail = in_span(right, last);
        if (result) {
            check(left != tail && (result & 15u) == 0 && heap_state(result-16) == heap_state_used,
                  "side-2 result does not own a live payload in a former free extent");
            const uint32_t next = word(result-16+heap_next);
            check(next >= result+pressure_fit_request && next <= (left ? pressure_block : last) &&
                  word(next+heap_prev) == result-16 && after_used == expected_used + next-(result-16),
                  "side-2 allocation physical link or accounting drift");
        }
        for (size_t i=0; i<blocks.size(); ++i) {
            const uint32_t begin = blocks[i];
            const uint32_t stop = (i+1<blocks.size()) ? blocks[i+1]-16 : right;
            const uint32_t offset = begin-0x80000000u;
            check(std::equal(live.begin()+offset, live.begin()+offset+(stop-begin), test.memory.begin()+offset),
                  "side-2 changed a live camera payload");
        }
        if (result) invoke(o12_actual_heap_free, result);
        verify(blocks,expected_used,"side-2 return/free disturbed the live layout");
        // Release in the calibrated owner order: redirected, MAIN, matrix, then Vtx.
        if (retained) {
            for (unsigned i : {6u,7u,0u,1u,2u,3u,4u,5u}) invoke(o12_actual_heap_free, blocks[i]);
        } else {
            for (auto p : blocks) invoke(o12_actual_heap_free,p);
        }
        right=pressure_right;
        verify({},0x160,"paired release did not recover the original lists");
        for (size_t i=0; i<start_memory.size(); ++i) {
            const uint32_t a=0x80000000u+uint32_t(i);
            const bool heap=pressure_heap_start<=a && a<end && !(first_header<=a && a<pressure_right);
            const bool used=heap_used_global<=a && a<heap_used_global+4;
            const bool stack=stack_top-stack_bytes<=a && a<stack_top+16;
            if (!heap && !used && !stack) check(test.memory[i]==start_memory[i],"final byte outside paired windows");
        }
        check(providers==func_map && PendingOverlay::top==nullptr && test.events.empty() && test.freed.empty() &&
              script.predicate_results.empty() && script.hooks_entered.empty() && script.actual_free_entries==0,
              "unexpected pressure, teardown or provider change");
        check_pressure_services(0,"paired operation entered an unsupported service");
        check_overlay_retained("paired lifecycle retained live overlay");
        std::printf("P4 retained=%u parent_nonnull=%u extent=%s charged=%u C0A0=%u/%u BD30=%u\n",
                    unsigned(retained),unsigned(result!=0),left?"left":tail?"right":"none",after_used-expected_used,
                    script.c0_entries,script.c0_returns,script.c0_leaf_returns);
        return result!=0;
    };
    const bool q=arm(true);
    const bool qp=arm(false);
    check(q && qp,"paired setup had space but a common allocation failed; inspect per-arm facts");
}

// Group 1: initial fit without AGE.
void pressure_initial_fit_case() {
    prepare_pressure(3, true);
    const auto providers_before = func_map;
    const auto heap_before = guest_bytes(pressure_heap_start - 4, pressure_heap_bytes + 8);
    const auto list_before = guest_bytes(list_address, 4 * 352);
    invoke(func_800A9D90, pressure_fit_request);
    check(test.context.r2 == 1, "actual A9D90 returns 1 for an initial fit");
    check(test.pressure.predicate_results == std::vector<uint32_t>(6, 1), "six actual predicate calls, all successful");
    check(test.pressure.hooks_entered.empty() && test.events.empty() && test.freed.empty() &&
          test.pressure.actual_free_entries == 0, "no stage-1 admission, reset, unpublication or free");
    check_pressure_services(0, "initial fit enters no getter or forbidden pressure service");
    check(guest_bytes(pressure_heap_start - 4, pressure_heap_bytes + 8) == heap_before &&
          guest_bytes(list_address, 4 * 352) == list_before && func_map == providers_before,
          "initial fit leaves heap, list and providers unchanged");
    check_authored_heap(true, "initial fit leaves the authored heap shape and accounting");
    check_overlay_retained("initial fit keeps the overlay listed and published");
}
// Group 2: actual miss, stage-1 admission and AGE eviction, both-neighbor coalescing and the actual retry/split.
void pressure_age_retry_case() {
    prepare_pressure(3, true);
    bool observed_free = false;
    test.pressure.after_actual_free = [&observed_free] {
        check(!observed_free, "one actual heap_free in the AGE eviction");
        observed_free = true;
        check_pressure_heap({pressure_heap_start, pressure_left, pressure_last},
                            {heap_state_permanent, heap_state_empty, heap_state_permanent},
                            {pressure_heap_start, pressure_left, pressure_last}, 0,
                            "actual heap_free leaves one free node L..T, total 0x220, with used 0");
        check((word(pressure_left + heap_flags) >> 8) == 0, "the coalesced node keeps allocation overhead 0");
        check(word(count_address) == 0 && word(list_address) == 0, "actual free follows the actual list removal");
    };
    test.context.r5 = 0;
    invoke(o12_actual_heap_alloc_sided, pressure_request);
    test.pressure.after_actual_free = nullptr;
    check(test.context.r2 == address(pressure_retry_payload), "actual retry returns H-0x60");
    check(observed_free && test.pressure.actual_free_entries == 1 && test.freed == std::vector<uint32_t>{first_header},
          "exactly one actual free of the evicted overlay");
    check(test.pressure.predicate_results == std::vector<uint32_t>{0, 1, 1, 1, 1, 1},
          "A9D90 makes six actual predicate calls: one miss, then five successes");
    check(test.pressure.hooks_entered == std::vector<uint32_t>{0x800A9DA8} &&
          test.pressure.hooks_returned == std::vector<uint32_t>{0x800A9DA8},
          "only the actual stage-1 hook is reached, and the native admission returns");
    expect_trace({"reset", "unpublish", "free"});
    check_pressure_services(1, "AGE calls the getter once; no cache, fallback, side2 or fault service");
    check_pressure_heap({pressure_heap_start, pressure_left, pressure_residual, pressure_last},
                        {heap_state_permanent, heap_state_used, heap_state_empty, heap_state_permanent},
                        {pressure_heap_start, pressure_residual, pressure_last}, 0x1D0,
                        "actual retry: allocation total 0x1D0, residual total 0x50 at H+0x160, used 0x1D0");
    check((word(pressure_left + heap_flags) & 0xFFFFFFCFu) == (heap_state_used << 6),
          "allocation overhead 0, state used, marks 0 and side 0");
    check((word(pressure_residual + heap_flags) & 0xFFFFFFCCu) == 0, "residual overhead 0, state empty and marks 0");
    check(word(count_address) == 0 && word(list_address) == 0 && word(cursor_address) == 0 &&
          word(busy_address) == 0 && word(side_override_global) == 0, "list, count, cursor, busy and side override");
    check(uint32_t(section_addresses[synthetic_sections[1].index]) == 0x80800000 &&
          !func_map.contains(int32_t(first_header + 0x40)) && !func_map.contains(int32_t(first_header + 0x60)),
          "both old entry providers stay unpublished although the new allocation spans them");
    check(PendingOverlay::top == nullptr, "no pending frame after the returning prefix");
}
// O11-G12-HEAP-PRESSURE: connected-prefix cut at a declared fail-on-use boundary. The hook PCs admitted and returned,
// then the actual guest entered the named fail-on-use service. The guest stack and entry homes may change; every other
// guest byte, the providers and the recorded services are compared as in expect_connected_stop.
void expect_connected_cut(const char* name, const std::function<void()>& operation) {
    const auto providers_before = func_map;
    const auto memory_before = test.memory;
    const auto events_before = test.events;
    bool cut = false;
    try {
        operation();
    } catch (const Refusal& error) {
        throw std::runtime_error(std::string("unexpected native refusal before the declared cut: ") + error.what());
    } catch (const std::runtime_error& error) {
        check(error.what() == std::string("forbidden pressure service entered: ") + name, "exact declared cut");
        cut = true;
    }
    check(cut, "expected connected-prefix cut was not reached");
    check(test.pressure.forbidden_entries == std::vector<std::string>{name} &&
          test.pressure.hooks_returned.size() == test.pressure.hooks_entered.size(),
          "the cut is the named service, after every reached hook returned");
    check(func_map == providers_before && test.events == events_before,
          "connected prefix leaves providers and recorded services unchanged");
    const uint32_t stack_low = stack_top - stack_bytes;
    const uint32_t stack_high = stack_top + 16; // the entry's outgoing home words
    for (size_t offset = 0; offset < test.memory.size(); ++offset) {
        const uint32_t location = 0x80000000u + uint32_t(offset);
        const bool stack_or_home = location >= stack_low && location < stack_high;
        if (!stack_or_home && test.memory[offset] != memory_before[offset]) {
            throw std::runtime_error("connected prefix changed guest memory outside the measured stack/home area");
        }
    }
}
// One O12 heap, same side-2 invocation as the measured entry cut. The actual
// finder chooses the block. Only this selector enables the actual C0A0 body.
void c0a0_provider_case(bool forward) {
    prepare_pressure(3, true);
    auto& p = test.pressure;
    p.c0_direct = true;
    p.c0_forward = forward;
    p.c0_request = pressure_fit_request;
    p.c0_heap_first = pressure_heap_start;
    p.c0_heap_end = pressure_heap_end;
    test.context.r4 = address(pressure_fit_request);
    test.context.r5 = 2;
    if (!forward) {
        expect_connected_cut("func_8001C0A0", [] {
            o12_actual_heap_alloc_sided(test.memory.data(), &test.context);
        });
        check(p.c0_entries == 0 && p.c0_leaf_returns == 0, "negative cut did not enter the real body");
        check_authored_heap(true, "entry cut preserves the starting heap");
        check_overlay_retained("entry cut preserves the live overlay");
        return;
    }
    const auto before = test.memory;
    const auto providers = func_map;
    auto check_memory = [&] {
        for (size_t i = 0; i < before.size(); ++i) {
            const uint32_t a = 0x80000000u + uint32_t(i);
            const bool heap = pressure_heap_start <= a && a < pressure_heap_end &&
                              !(first_header <= a && a < pressure_right);
            const bool used = heap_used_global <= a && a < heap_used_global + 4;
            const bool stack = stack_top - stack_bytes <= a && a < stack_top + 16;
            if (!heap && !used && !stack) check(test.memory[i] == before[i], "write outside case windows");
        }
        check(word(pressure_heap_start - 4) == heap_guard_low && word(pressure_heap_end) == heap_guard_high &&
              PendingOverlay::top == nullptr && func_map == providers, "heap guards, carrier and live providers");
        check_overlay_retained("existing live overlay still published");
        check(p.predicate_results.empty() && p.hooks_entered.empty() && p.actual_free_entries == 0 &&
              test.events.empty() && test.freed.empty(), "no eviction, pressure callback or service event");
        check_pressure_services(0, "no forbidden service or allocator double");
    };

    try {
        invoke(o12_actual_heap_alloc_sided, pressure_fit_request);
    } catch (...) {
        std::printf("C0A0 incomplete parent: entries=%u returns=%u nested_BD30_returns=%u\n",
                    p.c0_entries, p.c0_returns, p.c0_leaf_returns);
        throw;
    }
    p.c0_forward = false;
    const uint32_t payload = uint32_t(test.context.r2);
    const uint32_t used = word(heap_used_global);
    std::printf("C0A0 entries=%u returns=%u nested_BD30_returns=%u a0_eq_request=%u a0_in_heap=%u "
                "low_word_changed=%u parent_nonnull=%u\n",
                p.c0_entries, p.c0_returns, p.c0_leaf_returns, p.c0_request_matches,
                p.c0_heap_matches, p.c0_changed_low, unsigned(payload != 0));
    check(p.c0_entries && p.c0_entries == p.c0_returns && p.c0_leaf_returns && !p.c0_inside,
          "actual C0A0 returned and actual BD30 returned inside it");
    check_memory();
    const auto contains = [&](uint32_t start, uint32_t end) {
        return payload >= start + 16 && payload <= end - pressure_fit_request;
    };
    const bool left = contains(pressure_left, pressure_block);
    const bool right = contains(pressure_right, pressure_last);
    check((left != right) && (payload & 15) == 0, "requested payload fits one formerly free span");
    check(used > 0x160 && used <= 0x160 + 0x60, "allocation charge lies inside one original free extent");
    // A 0x60 node holding a 0x40 request plus its 16-byte header cannot also
    // hold a 0x20 free node. Do not predict which node was used or its overhead.
    check_pressure_heap({pressure_heap_start, pressure_left, pressure_block, pressure_right, pressure_last},
                        {heap_state_permanent, left ? heap_state_used : heap_state_empty, heap_state_used,
                         right ? heap_state_used : heap_state_empty, heap_state_permanent},
                        {pressure_heap_start, left ? pressure_right : pressure_left, pressure_last},
                        used, "actual side-2 placement and all peer links");
    std::printf("C0A0 allocator returned %s extent, used delta=%u\n", left ? "left" : "right",
                unsigned(used - 0x160));
    invoke(o12_actual_heap_free, payload);
    check_authored_heap(true, "actual free restores both free spans, sentinels and original used count");
    check_memory();
}

// Group 3: protected AGE retains the overlay; the second actual predicate fails, actual A9DC0 admits (O11-G12) and the
// guest enters func_800BFCC4, a declared fail-on-use boundary: the cut.
void pressure_protected_stage2_case() {
    prepare_pressure(7, true);
    test.context.r4 = address(pressure_request);
    test.context.r5 = 0;
    expect_connected_cut("func_800BFCC4", [] { o12_actual_heap_alloc_sided(test.memory.data(), &test.context); });
    check(test.pressure.predicate_results == std::vector<uint32_t>{0, 0}, "first and second actual predicates fail");
    check(test.pressure.hooks_entered == std::vector<uint32_t>{0x800A9DA8, 0x800A9DC0} &&
          test.pressure.hooks_returned == std::vector<uint32_t>{0x800A9DA8, 0x800A9DC0},
          "stage 1 and stage 2 admitted and returned; the guest then enters BFCC4");
    check(test.events.empty() && test.freed.empty() && test.pressure.actual_free_entries == 0,
          "protected AGE: no reset, unpublication or free");
    check(test.getter_calls == 1 && test.lookup_calls == 0 && test.previous_calls == 0 && test.allocator_calls == 0 &&
          test.shift_calls == 0, "protected AGE calls the getter once; no other declared service");
    check_authored_heap(true, "the stage-2 cut leaves the authored heap unchanged");
    check_overlay_retained("the protected overlay stays listed and published");
    check(PendingOverlay::top == nullptr, "AGE leaves no pending frame before the stage-2 stop");
}
void expect_pre_age_lifetime_stop(const char* stage) {
    test.context.r4 = address(pressure_request);
    expect_connected_stop(0x800A9DA8, [] { func_800A9D90(test.memory.data(), &test.context); });
    check(test.pressure.predicate_results == std::vector<uint32_t>{0} &&
          test.pressure.hooks_entered == std::vector<uint32_t>{0x800A9DA8} && test.pressure.hooks_returned.empty(),
          stage);
    check(test.events.empty() && test.freed.empty() && test.pressure.actual_free_entries == 0, stage);
    check_pressure_services(0, stage);
    check_authored_heap(true, stage);
    check_overlay_retained(stage);
}
// Group 4: wrong lifetime before AGE, under the existing sync-active and real ALT PendingOverlay setups.
void pressure_wrong_lifetime_case() {
    prepare_pressure(3, true);
    active_sync = true;
    expect_pre_age_lifetime_stop("sync-active lifetime refuses at actual A9DA8 before AGE/getter/reset/free");
    prepare_pressure(3, true);
    {
        PendingOverlay pending(stub_address, 1, true, 0, caller_ra, 0);
        pending.phase = PendingOverlay::Phase::entry;
        expect_pre_age_lifetime_stop("active ALT carrier refuses at actual A9DA8 before AGE/getter/reset/free");
    }
}
// Group 5: empty free list; the actual 1A6C0 entry hook stops before its prologue/home/fault effects.
void pressure_exhaustion_case() {
    prepare_pressure(3, false);
    test.context.r4 = address(pressure_fit_request);
    test.context.r5 = 0;
    expect_connected_stop(0x8001A6C0, [] { o12_actual_heap_alloc_sided(test.memory.data(), &test.context); });
    check(test.pressure.predicate_results.empty() &&
          test.pressure.hooks_entered == std::vector<uint32_t>{0x8001A6C0} && test.pressure.hooks_returned.empty(),
          "the actual exhaustion entry hook stops before alignment, predicate or AGE");
    check(test.events.empty() && test.freed.empty() && test.pressure.actual_free_entries == 0,
          "exhaustion: no cleanup, unpublication or free");
    check_pressure_services(0, "no getter; the original fault service func_8001E5DC is not entered");
    check_authored_heap(false, "exhaustion stop leaves the empty-list heap unchanged");
    check_overlay_retained("exhaustion keeps the overlay listed and published");
}
}

namespace {

// ===== O11 phase 2b (O11-phase2/FIXTURES_P2.md F3): the resource-708 episode =====
// F3a runs in this runner: the dispatcher-side resource owner contract for the fresh ALT 708 at 800888A8 under a
// fresh normal parent ID 2 at 80082558. F3b runs only in the separately compiled SI target, which defines
// BASELINE_VI_CONTROLLER_CYCLE as the production route does, so the owner's SI half is compiled there. The episode is a
// process singleton with no reset: every case that follows an episode mutation runs in its own process, chosen by the
// case selector (argv[1]); only refusals that stop before any mutation share a process, and each such process ends
// with the admitted path as a probe that the episode is still in its initial state.
// Declared: the 708 resident stub double (the generated stub body form, see resource_stub_double), the 708 entry's
// decode results, the bulk/preparation preconditions (bulk_completed and record_prepared() stand in for the A7358 and
// 800EA10C witnesses), the SI providers (F3b), and the ALT template and reset restoration of F2.
constexpr uint32_t resource_header = second_header;
constexpr uint32_t resource_text = resource_header + 0x40;
constexpr uint32_t resource_rom_body = 0xD40;                       // table 0x100 + start offset 0xC40
constexpr uint32_t resource_key_address = 0xB0000B50;               // (B0000000 | 708 << 2) + 0x40
constexpr uint32_t resource_descriptor_first = 0xAE0;               // the first decode's a0
constexpr uint32_t resource_output_pointer = 0x8012B7E8;            // a1; its first word is the decode capacity
constexpr uint32_t resource_decoded_count = 0x8007C700;
constexpr uint32_t resource_guard_low = 0x80043788, resource_guard_high = 0x8004378C;
constexpr uint32_t resource_output = 0x80600000;                    // the declared decode output window
constexpr uint32_t resource_capacity = 0x200;
constexpr uint32_t resource_produced = 0x180;

// The resource case's declared decode result, written by the 708 entry double (after_entry).
struct ResourceDecode {
    uint32_t produced = resource_produced;
    uint32_t output = resource_output;
    bool break_guard = false;
};
ResourceDecode resource_decode;

void resource_author_common() {
    // ID2 (parent) at the table words 0x104/0x108, ID 708 at 0xC0C/0xC10: the shared valid image layout each.
    rom_word(0x104, child_rom_body - 0x100);
    rom_word(0x108, child_rom_body - 0x100 + fresh_rom_size);
    rom_word(0x100 + 708 * 4 - 4, resource_rom_body - 0x100);
    rom_word(0x100 + 708 * 4, resource_rom_body - 0x100 + fresh_rom_size);
    author_fresh_image(std::span<uint8_t>(test.rom).subspan(child_rom_body, fresh_rom_size), 0);
    author_fresh_image(std::span<uint8_t>(test.rom).subspan(resource_rom_body, fresh_rom_size), 1); // reset bit 1
    word(rom_table_global, 0x100);
    word(side_override_global, 0);
    const auto normal = normal_thunk(0);
    for (uint32_t i = 0; i < normal.size(); ++i) word(normal_template + 4 * i, normal[i]);
    const auto alternate = alternate_thunk(0, 0);
    for (uint32_t i = 0; i < alternate.size(); ++i) word(alternate_template + 4 * i, alternate[i]);
    for (uint32_t h : {first_header, resource_header}) {
        word(h - 4, 0x6B6B6B6B);
        word(h + fresh_allocation, 0x6C6C6C6C);
    }
    word(resource_output_pointer, resource_capacity);
    word(resource_guard_low, 0x01020304);
    word(resource_guard_high, 0x05060708);
    test.context.status_reg = fresh_status;
    test.context.mips3_float_mode = 0;
    test.context.f_odd = &test.context.f0.u32h;
    runtime_load_overlays(resource_stub_section_rom, int32_t(resource_stub), 8); // the declared 708 resident stub
    resource_decode = ResourceDecode{};
}
// The parent stub words: guard, the parent at `pc`, its follower. `alternate` makes the parent itself an ALT.
void resource_author_parent(uint32_t pc, unsigned id, bool alternate) {
    if (alternate) author_fresh_image(std::span<uint8_t>(test.rom).subspan(id == 2 ? child_rom_body : fresh_rom_body,
                                                                         fresh_rom_size), 1); // ALT parent: reset bit 1
    word(fresh_stub - 8, syscall_stub(3, 0));
    word(fresh_stub - 4, 0x20080008);
    word(fresh_stub, pc == fresh_stub ? syscall_stub(id, 0) : syscall_stub(3, 0));
    word(fresh_stub + 4, pc == fresh_stub ? (alternate ? alternate_delay : fresh_delay) : 0x20080004);
    word(child_stub, pc == child_stub ? syscall_stub(id, 0) : syscall_stub(3, 0));
    word(child_stub + 4, pc == child_stub ? (alternate ? alternate_delay : fresh_delay) : 0x20080004);
}
void resource_author_stub(uint32_t delay) {
    word(resource_stub, syscall_stub(708, 0));
    word(resource_stub + 4, delay);
}
LoadScript resource_parent_script(uint32_t pc, unsigned id, bool alternate) {
    LoadScript parent{};
    parent.id = id;
    parent.section = id;
    parent.stub = pc;
    parent.descriptor = syscall_stub(id, 0);
    parent.delay = alternate ? alternate_delay : fresh_delay;
    parent.rom_start = id == 2 ? child_rom_body : fresh_rom_body;
    parent.key_address = id == 2 ? child_key_address : fresh_key_address;
    parent.syscall_index = pc == fresh_stub ? 3 : 4;
    parent.alternate = alternate;
    parent.header_word3 = alternate ? 1 : 0;
    parent.side = alternate ? o11_alternate_side : 0;
    return parent;
}
LoadScript resource_script(uint32_t delay, uint32_t descriptor) {
    LoadScript resource{};
    resource.id = 708;
    resource.section = resource_section_ordinal;
    resource.stub = resource_stub;
    resource.descriptor = descriptor;
    resource.delay = delay;
    resource.rom_start = resource_rom_body;
    resource.header = resource_header;
    resource.count = 1;
    resource.key_address = resource_key_address;
    resource.syscall_index = resource_syscall_index;
    resource.header_word3 = 1;
    resource.alternate = delay == alternate_delay;
    resource.caller = parent_return;
    resource.side = o11_alternate_side;
    return resource;
}

// One resource episode from a parent entry (or, with parent_pc 0, from the test directly). The parent's declared
// entry calls the declared 708 stub with a0/a1 from its frame; the 708 entry (normal_entry) records the declared
// decode result. Returns normally or throws the native refusal.
struct ResourceRun {
    uint32_t parent_pc = fresh_stub;
    unsigned parent_id = 2;
    bool parent_alternate = false;
    uint32_t stub_delay = alternate_delay;
    uint32_t a0 = resource_descriptor_first;
    uint32_t a1 = resource_output_pointer;
    bool restored_stub = false; // keep the wrapper-restored fresh form (reset bit 25) instead of authoring slot 0
    bool entered_708 = false;
    bool returned_to_parent = false;
};
void resource_episode_run(ResourceRun& run) {
    if (!run.restored_stub) resource_author_stub(run.stub_delay);
    const LoadScript resource = resource_script(run.stub_delay, syscall_stub(708, run.restored_stub));
    test.reset_stub = resource_stub;
    test.reset_stub_header = resource_header;
    test.reset_stub_id = 708;
    auto call_resource = [&](uint8_t* rdram, recomp_context* ctx) {
        ctx->r4 = address(run.a0);
        ctx->r5 = address(run.a1);
        o11_begin_load(resource, resource_section_ordinal, resource_text);
        resource_stub_double(rdram, ctx);
    };
    test.during_entry = [&](uint8_t* rdram, recomp_context* ctx) {
        const PendingOverlay* frame = PendingOverlay::top;
        if (frame->id != 708) {
            const gpr sp = ctx->r29, ra = ctx->r31;
            ctx->r29 = sp - parent_entry_frame;
            ctx->r31 = address(parent_return);
            call_resource(rdram, ctx);
            run.returned_to_parent = true;
            ctx->r29 = sp;
            ctx->r31 = ra;
            return;
        }
        run.entered_708 = true;
        check(frame->alternate && frame->pc == resource_stub && frame->phase == PendingOverlay::Phase::entry &&
              ctx->r4 == address(run.a0) && ctx->r5 == address(run.a1),
              "F3a the 708 entry under its ALT entry frame with the caller's a0/a1");
        test.load.active = false;
    };
    test.after_entry = [&](uint8_t*, recomp_context* ctx) {
        if (PendingOverlay::top->id != 708) return;
        word(resource_decoded_count, resource_decode.produced);
        if (resource_decode.break_guard) word(resource_guard_low, 0);
        ctx->r2 = address(resource_decode.output);
    };
    struct Clear { ~Clear() { test.during_entry = nullptr; test.after_entry = nullptr; } } clear;
    set_fresh_arguments(0x8A000000);
    if (!run.parent_pc) {
        call_resource(test.memory.data(), &test.context);
        return;
    }
    o11_begin_load(resource_parent_script(run.parent_pc, run.parent_id, run.parent_alternate), run.parent_id,
                   first_header + 0x40);
    if (run.parent_pc == fresh_stub) _gsmaker_entrypoint_2(test.memory.data(), &test.context);
    else _gsmaker_entrypoint_3(test.memory.data(), &test.context);
}
bool resource_published() {
    return uint32_t(section_addresses[synthetic_sections[resource_section_ordinal].index]) == resource_text;
}

// The admitted first decode, with its order and effect oracles.
void resource_admitted_first_decode() {
    const unsigned publications = overlay_publications, completed = alternate_completed, nested = overlay_nested;
    ResourceRun run;
    resource_episode_run(run);
    check(run.entered_708 && run.returned_to_parent && PendingOverlay::top == nullptr,
          "F3a the admitted decode enters 708 and returns to the parent entry");
    std::vector<std::string> expected = o11_fresh_preparation("read 104", "read 108", "read 344", "read 34C");
    for (const char* name : {"publish", "camera"}) expected.emplace_back(name);
    const auto child = o11_fresh_preparation("read C0C", "read C10", "read D44", "read D4C");
    expected.insert(expected.end(), child.begin(), child.end());
    for (const char* name : {"publish", "camera", "entry", "reset", "unpublish", "free", "entry"}) expected.emplace_back(name);
    check(test.events == expected, "F3a exact order: parent ID2 preparation and publication, then the 708 preparation, "
                                   "publication, entry and the actual wrapper's reset, unpublication and free");
    check(overlay_publications == publications + 2 && alternate_completed == completed + 1 &&
          overlay_nested == nested + 1, "F3a one parent publication, one 708 publication, one nested ALT completion");
    check(!o11_publications.empty() && o11_publications.back().alternate_window && o11_publications.back().id == 708 &&
          o11_publications.back().h == resource_header, "F3a 2c the 708 publication is inside its ALT window");
    check(!resource_published() && word(resource_stub) == syscall_stub(708, 1) && word(resource_stub + 4) == alternate_delay,
          "F3a 708 unpublished and its stub restored by the wrapper");
    check(word(count_address) == 1 && word(list_address) == first_header && word(list_address + 4) == 0,
          "F3a the parent stays listed; 708 left the list");
}

void resource_case_decode() {
    reset_case();
    resource_author_common();
    resource_author_parent(fresh_stub, 2, false);
    resource_admitted_first_decode();
    // Repeat, with no reset_case: parent ID2 stays live behind its jump stub, so _gsmaker_entrypoint_2 takes the
    // repeated-normal path, and that entry-phase frame admits a nested fresh ALT 708 from the wrapper-restored fresh
    // form. Any leftover 708 one-shot gate refuses here.
    const unsigned publications = overlay_publications, repeated = overlay_repeated, completed = alternate_completed,
                   nested = overlay_nested;
    const size_t base = test.events.size(), windows = o11_publications.size();
    ResourceRun repeat;
    repeat.restored_stub = true;
    resource_episode_run(repeat);
    check(repeat.entered_708 && repeat.returned_to_parent && PendingOverlay::top == nullptr,
          "F3a the repeated parent enters 708 again and returns to the parent entry");
    std::vector<std::string> expected(test.events.begin(), test.events.begin() + std::ptrdiff_t(base));
    const auto child = o11_fresh_preparation("read C0C", "read C10", "read D44", "read D4C");
    expected.insert(expected.end(), child.begin(), child.end());
    for (const char* name : {"publish", "camera", "entry", "reset", "unpublish", "free", "entry"}) expected.emplace_back(name);
    check(test.events == expected, "F3a repeat exact order: only the 708 preparation, publication, entry and the actual "
                                   "wrapper's reset, unpublication and free under the repeated parent");
    check(overlay_repeated == repeated + 1 && overlay_publications == publications + 1 &&
          alternate_completed == completed + 1 && overlay_nested == nested + 1,
          "F3a one repeated parent, one 708 publication, one nested ALT completion");
    check(o11_publications.size() == windows + 1 && o11_publications.back().alternate_window &&
          o11_publications.back().id == 708, "F3a the repeated 708 publication is inside its ALT window");
    check(!resource_published() && word(resource_stub) == syscall_stub(708, 1) && word(resource_stub + 4) == alternate_delay,
          "F3a 708 unpublished again and its stub restored again");
    check(word(count_address) == 1 && word(list_address) == first_header && word(list_address + 4) == 0,
          "F3a the parent stays listed; 708 left the list again");
}

#ifdef BASELINE_VI_CONTROLLER_CYCLE
// si-import: each actual import forwards once; std::exception -> the exact required stop; other types propagate;
// a committed transfer whose completion throws keeps its effects; a rejection leaves r2 unchanged.
std::string si_import_stop(void (*call)(uint8_t*, recomp_context*), recomp_context& ctx) {
    try { call(test.memory.data(), &ctx); } catch (const Refusal& error) { return error.what(); }
    return "";
}
void si_import_case() {
    reset_case();
    uint8_t* const rdram = test.memory.data();
    recomp_context ctx = test.context;
    struct Import { const char* provider; void (*call)(uint8_t*, recomp_context*); };
    for (const Import import : {Import{"get", __osSiGetAccess_recomp}, Import{"dma", __osSiRawStartDma_recomp},
                                Import{"release", __osSiRelAccess_recomp}}) {
        const auto once = [&] {
            return si_import_calls.size() == 1 && si_import_calls[0].provider == std::string(import.provider) &&
                   si_import_calls[0].rdram == rdram && si_import_calls[0].ctx == &ctx;
        };
        si_import_calls.clear();
        si_import_mode = SiImportMode::pass;
        import.call(rdram, &ctx);
        check(once(), "SI import calls its provider exactly once with the same RDRAM/context");
        si_import_calls.clear();
        si_import_mode = SiImportMode::std_throw;
        check(si_import_stop(import.call, ctx) == "resource SI provider failure" && once(),
              "SI import: a provider std::exception is exactly the required stop, no retry");
        si_import_calls.clear();
        si_import_mode = SiImportMode::foreign_throw;
        bool foreign = false;
        try { import.call(rdram, &ctx); } catch (const SiForeign& error) { foreign = error.code == 708; }
        check(foreign && once(), "SI import: a non-std exception propagates unchanged");
    }
    word(si_import_marker, 0);
    ctx.r2 = address(99);
    si_import_calls.clear();
    si_import_mode = SiImportMode::commit_then_throw;
    check(si_import_stop(__osSiRawStartDma_recomp, ctx) == "resource SI provider failure" && si_import_calls.size() == 1 &&
          word(si_import_marker) == 0x5150C0DE && ctx.r2 == 0, "SI completion failure after commit: stop, no rollback");
    word(si_import_marker, 0);
    ctx.r2 = address(99);
    si_import_calls.clear();
    si_import_mode = SiImportMode::reject;
    check(si_import_stop(__osSiRawStartDma_recomp, ctx) == "resource SI provider failure" && si_import_calls.size() == 1 &&
          word(si_import_marker) == 0 && ctx.r2 == address(99), "SI rejection: stop, r2 unchanged, nothing committed");
    si_import_mode = SiImportMode::pass;
}
#endif

void run_selector(const std::string& name) {
    if (name == "f3a-decode") resource_case_decode();
#ifdef BASELINE_VI_CONTROLLER_CYCLE
    else if (name == "si-import") si_import_case();
#endif
    else throw std::runtime_error("unknown case selector " + name);
}

}

int main(int argc, char** argv) {
    try {
        initialize_runtime();
        if (argc==2 && std::string(argv[1])=="p4-camera-layout-pair") {
            p4_camera_layout_pair();
            std::puts("PASS paired camera allocator lifecycle");
            return 0;
        }
        if (argc == 2 && (std::string(argv[1]) == "p4-c0a0-entry" ||
                          std::string(argv[1]) == "p4-c0a0-forward")) {
            c0a0_provider_case(std::string(argv[1]) == "p4-c0a0-forward");
            std::printf("PASS %s\n", argv[1]);
            return 0;
        }
        if (argc > 1) {
            run_selector(argv[1]);
            std::printf("PASS O11 phase 2b %s\n", argv[1]);
            std::puts("LIMITS (O11 phase 2b): declared 708 resident stub double and bulk/preparation preconditions; first and repeated-parent fresh ALT 708 dispatch; SI import wrapper with declared provider doubles; the ALT template and reset restoration of F2; uncompressed authored images; no decode count/window/guard, SI transaction, PIF/CIC semantics or player claim");
            return 0;
        }
#ifdef BASELINE_VI_CONTROLLER_CYCLE
        throw std::runtime_error("the SI contract target runs only with a case selector");
#endif
        age_cases();
        bulk_and_forced_cases();
        defrag_cases();
        lexical_nesting_case();
        nested_removal_case();
        alternate_precedence_case();
        entry_and_prefree_guards();
        bulk_teardown_cases();
        bulk_repeat_admission_case();
        movement_guards();
        main_defrag_fallback_cases();
        n1_seed_cases();
        residual_and_pressure_cases();
        provider_failures();
        removal_witness_cases();
        fresh_normal_and_repeat_case(FreshEncoding::uncompressed);
        fresh_normal_and_repeat_case(FreshEncoding::compressed);
        o11_boundary_cases();
        o11_phase2a_cases();
        o11_phase2c_cases();
        load_side_cases();
        load_flag80_zero_decoded_case();
        load_zero_rom_size_case();
        load_null_allocation_case();
        pressure_initial_fit_case();
        pressure_age_retry_case();
        pressure_protected_stage2_case();
        pressure_wrong_lifetime_case();
        pressure_exhaustion_case();
        o11_publication_summary();
        std::puts("PASS O11 boundary: fresh normal publication is the guest ready policy's one typed call inside the native ready window, after the completed original preparation and before the entry, uncompressed and compressed; refused before the window, a second time inside it and at the first and repeated entries; the repeat publishes nothing; typed-service admission refuses wrong thread, header, ID, text, live image, no window and a second call; since O11 phase 2c every ALT publication is the same policy's one call inside an ALT window, and the ALT policy failures end in their exact ALT refusals");
        std::puts("PASS O11 phase 2a: a nested fresh normal child prepares after its fresh parent published and publishes through its own ready window from the parent's entry, with the child's arguments at its entry, the ready policy's measured homes-plus-depth reservation bracketed at the child caller SP and no publication on the nested repeat; fresh ALT episodes, top-level and nested, publish once per episode inside their ALT window, run the actual original wrapper, unload, unpublish and restore the stub, and publish again only after that; policy failures through the compiled helper end in their exact refusals with mode-specific effects, and direct import refusals have no effect");
        std::puts("LIMITS (O11 phase 2a): one nesting level, uncompressed only; the parent entry and the ALT entries are declared doubles, and the parent double enters the child through the actual compiled resident stub _gsmaker_entrypoint_3; the ALT template and the reset service's stub restoration are declared inputs, not original data; ALT allocation side and syscall index are the actual handler's values for these authored stubs; policy failures are fault injection at the declared import boundary (mode 2's changed s0 also at the disclosed ready return wrapper), not failures of the compiled policy; no resource-708, SI, body-tail survivor, compressed ALT or player claim");
        std::puts("PASS local G synthetic caller/context/native/provider regression groups, uncompressed and compressed fresh-normal/repeat families through the actual authored G21 load, and direct load forwarding cases");
        std::puts("LIMITS: load is the actual authored G21 ovl_load; declared allocator/reset/shift/OS/camera boundaries; fresh scope is one real type0/BSS/thunk/resident-reentry path plus one normal repeat for an uncompressed and for a compressed synthetic image, with scripted ROM/storage/key/PI/cache/entry boundaries; compressed policy is exercised only under synthetic scratch/header-copy/decoder/CRC boundaries, and the nonzero decoder result is synthetic fault injection; direct flag80/decoded-size0, ROM-size0, side-1 and NULL-mark-stop cases verify original forwarding only, not allocator validity, safe malformed images or null recovery; BSS-before-append chronology rests on reviewed C and root object evidence; the ALT and nested cases of these groups remain prepared post-loader (fresh ALT and nested fresh normal are the O11 phase-2a groups); no actual codec/CRC, allocator, DMA, hardware, other relocation-kind, SI, scheduling, resource, recovery, arbitrary-recursion, snapshot or player claim; component fixture, not whole-G acceptance");
        std::puts("PASS O12 pressure-prefix groups through the actual allocator/A9D90/AGE/context/unload/native/runtime/free chain: initial fit, AGE eviction with both-neighbor merge and real retry/split, protected AGE admitted through actual A9DC0 to the declared func_800BFCC4 cut, sync-active and ALT lifetimes stopped at actual A9DA8, and empty-list exhaustion stopped at actual 8001A6C0");
        std::puts("LIMITS (pressure): bounded admitted AGE/heap prefix and its tested terminal cuts only; the load-family LIMITS above still bind the old groups; getter and reset remain declared services, cache/fallback/side2/fault callees are fail-on-use boundaries and native diagnostics are observations; finite cases under the 0x400 guard, not arbitrary recursion or scheduling; no stopped-suffix disposition, whole O12, cache cascade, heap relief, image admission, snapshot, whole-G/H or player claim");
        std::puts("PASS N1: the actual maintained seed_thread_status (extracted segment) initializes FF01 for each fresh context under status 0, FR0, its own odd map and global mask 0x003FFF01 with no role, label, priority or history gate (former-role addresses with shipped and varied labels/priorities, tidy at 35 without sync flags, an unknown address, a second fresh context at the same address) and refuses non-fresh, FR1, foreign odd-map and changed-mask contexts keeping the status; label-only variations keep the same effects for the move tidy arm and main fallback (imports and actual defrag), the unload entry and prefree, the nested fresh ALT dispatcher, publication, wrapper check and prefree, the one admitted typed publication, both AGE pressure stages and bulk A7350/A7358, while another thread object carrying the right label still refuses");
        std::puts("LIMITS (N1): this_thread and the getters are runner stubs, so labels are declared inputs, not observed live threads; the runtime once-per-fresh-context callback and its absence on resume are source facts, not exercised here; the preaudio guards (its seed-history term is removed, ROOT_FABLE37_N1_SCOPE_R2) and the label-only conjuncts of the startup and worker observers (main entry, CIC, CRC, VI creation and handler, core2, scheduler, joy, preaudio, audio, PCM), the SFX sweep service before and after its wait, the ALT return 800DA0F4, resource preparation 800EA10C and first-sync main and promotion are outside this closure and rest on source-conjunct proof; no changed mask, interrupt, saved-context, extra-thread, guest-ID or player claim");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
