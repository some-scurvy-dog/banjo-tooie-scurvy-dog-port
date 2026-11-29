/* tests/baseline_graph_runtime_mapping_test.cpp
 *
 * Five-provider graph runtime mapping companion. RESULT SCOPE: one-core2-section fixture view.
 *
 * Executed: the unchanged maintained librecomp runtime map over ONE writable core2 SectionTableEntry.
 * The runtime calls are register_overlays, init_overlays, load_overlays and get_function, plus
 * unload_overlays in --unloaded only. The entry's funcs are root's five actual ordinary FuncEntry rows,
 * taken from the private graph_original_rows.inc that root extracted from the actual selected registry.
 * Those rows bind directly to the actual extracted candidate bodies.
 *
 * This file defines no map, registration, lookup, row array, section_addresses, wrapper or stand-in
 * provider. It executes the five graph providers func_800DE2A4, func_800DC634, func_800DC740,
 * func_800DC84C and func_800DD56C, and the guest helpers they reach on zero-child/index0 inputs. Root
 * compiles the complete authored 21-body closure, but not every one of those 21 bodies runs here.
 *
 * Not claimed:
 *  - the full startup registry. Every other registry section is deliberately omitted, and the section
 *    counts are bounded view counts.
 *  - original code/data relocation.
 *  - original table or data payloads. The six table cells are synthetic controlled inputs that
 *    reproduce root-normalized table words.
 *  - registration of all dynamic targets, or the production executable's interposition.
 *  - billboard pivot/matrix math, child graph recursion and animation.
 *  - GPU, player, visual or release acceptance.
 * Root's separate COFF/archive/MAP/PE check must still prove that the final native ordinary-row
 * pointers resolve to the actual selected graph owners.
 *
 * Modes: with no argument the runner does 5 runtime identity checks, 6 table-word route checks and
 * 6 zero-child dispatches, then prints one PASS and exits 0. The sole argument --unloaded repeats the
 * registration/load preamble and calls actual unload_overlays, then actual get_function(0x800DE2A4).
 * The unchanged runtime prints its missing-function diagnostic and exits nonzero.
 * Exit codes: 1 assertion failure, 2 usage, 3 lookup unexpectedly returned after unload,
 * 4 unexpected external service call.
 */
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "recomp.h"
#include "sections.h"
#include "overlays.hpp"

#include "graph_fixture_layout.h"

#if !defined(GRAPH_FIXTURE_IMAGE_ORIGIN) || !defined(GRAPH_FIXTURE_IMAGE_BYTES) || \
    !defined(GRAPH_FIXTURE_IMAGE_PATH) || !defined(GRAPH_FIXTURE_STACK_BYTES) || \
    !defined(GRAPH_FIXTURE_INCOMING_HOME_BYTES)
#error "graph_fixture_layout.h must provide the generated image/stack macros"
#endif
#if !defined(GRAPH_FIXTURE_BK_STATE) || !defined(GRAPH_FIXTURE_BK_STATE_BYTES) || \
    !defined(GRAPH_FIXTURE_BK_FLOAT) || !defined(GRAPH_FIXTURE_BK_FLOAT_BYTES) || \
    !defined(GRAPH_FIXTURE_BK_CUT) || !defined(GRAPH_FIXTURE_BK_CUT_BYTES) || \
    !defined(GRAPH_FIXTURE_BK_SHADOW) || !defined(GRAPH_FIXTURE_BK_SHADOW_BYTES) || \
    !defined(GRAPH_FIXTURE_CAMERA_STATE) || !defined(GRAPH_FIXTURE_CAMERA_STATE_BYTES) || \
    !defined(GRAPH_FIXTURE_BRIDGE_STATE) || !defined(GRAPH_FIXTURE_BRIDGE_STATE_BYTES)
#error "graph_fixture_layout.h must provide the six generated state address/extent macros"
#endif

/* Global extern-C prototypes of the exact twelve external services (failing doubles defined below). */
#include "graph_fixture_externals.inc"

/* The 21 actual compiled authored bodies come first, then root's private five actual ordinary rows.
 * The rows' unqualified function names resolve to the actual bodies declared above them. */
namespace candidate {
#include "graph_fixture_declarations.inc"
#include "graph_fixture.inc"
#include "graph_original_rows.inc"
}

/* Declaration only: overlays.cpp owns this symbol and init_overlays allocates it. */
extern "C" int32_t* section_addresses;

/* ---- The exact twelve external services: finite failing doubles ----
 * The zero-child/index0 probes call none of them. Any call is reported and terminates the process.
 * No double implements math, bone animation, traversal or owner policy. Guest helpers inside the
 * 21-body closure are never stubbed. */
namespace graph_runtime_mapping_services {
[[noreturn]] void unexpected(const char* name)
{
    std::fprintf(stderr, "FAIL graph_runtime_mapping: unexpected external service call %s (zero-child/index0 probes call none)\n", name);
    std::fflush(stderr);
    std::exit(4);
}
}

#define GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(name) \
    extern "C" void name(uint8_t* rdram, recomp_context* ctx) \
    { \
        (void)rdram; \
        (void)ctx; \
        graph_runtime_mapping_services::unexpected(#name); \
    }
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(func_800193C4)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(func_80019AA0)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(func_800ADE2C)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(func_800DC580)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(func_800DC5BC)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxApply)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxPop)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxRotPitch)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxRotYaw)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxScale)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtxTranslate)
GRAPH_RUNTIME_MAPPING_FAILING_SERVICE(mlMtx_push_translation)
#undef GRAPH_RUNTIME_MAPPING_FAILING_SERVICE

namespace {

constexpr uint32_t RAM_BASE = 0x80000000u;
constexpr size_t RAM_BYTES = size_t(16u) * 1024u * 1024u;

/* Normalized actual core2 identity (GRAPH_ORIGINAL_MAPPING_01). */
constexpr uint32_t CORE2_ROM = 0x01E5AEB0u;
constexpr uint32_t CORE2_RAM = 0x800815C0u;
constexpr uint32_t CORE2_SIZE = 0x000A5170u;
constexpr size_t CORE2_INDEX = 2u;
/* Bounded fixture-view counts, not actual whole-registry counts. */
constexpr size_t VIEW_CODE_SECTIONS = 1u;
constexpr size_t VIEW_TOTAL_SECTIONS = 3u;

constexpr uint32_t VRAM_DISPATCHER = 0x800DE2A4u;
constexpr uint32_t VRAM_BILLBOARD_634 = 0x800DC634u;
constexpr uint32_t VRAM_BILLBOARD_740 = 0x800DC740u;
constexpr uint32_t VRAM_BILLBOARD_84C = 0x800DC84Cu;
constexpr uint32_t VRAM_SELECTOR = 0x800DD56Cu;

/* Source-qualified handler tables and views (GRAPH_TABLE_ROUTES_01). */
constexpr uint32_t TABLE_8012306C = 0x8012306Cu;
constexpr uint32_t TABLE_801230D0 = 0x801230D0u;
constexpr uint32_t TABLE_80123134 = 0x80123134u;
constexpr uint32_t ROW_BILLBOARD = 0u;
constexpr uint32_t ROW_SELECTOR = 12u;
constexpr uint32_t CURRENT_TABLE = 0x8012CF8Cu;   /* D_8012CF8C */
constexpr uint32_t CONTROL_WORDS = 0x8012C850u;   /* D_8012C850 */

/* Generated layout of the bound image. */
constexpr uint32_t IMAGE_ORIGIN = uint32_t(GRAPH_FIXTURE_IMAGE_ORIGIN);
constexpr uint32_t IMAGE_BYTES = uint32_t(GRAPH_FIXTURE_IMAGE_BYTES);
constexpr uint32_t STACK_BYTES = uint32_t(GRAPH_FIXTURE_STACK_BYTES);
constexpr uint32_t HOME_BYTES = uint32_t(GRAPH_FIXTURE_INCOMING_HOME_BYTES);
static_assert(IMAGE_ORIGIN == 0x80801000u && IMAGE_BYTES > 0u && IMAGE_BYTES % 4u == 0u,
    "bound image origin and nonempty word-aligned extent (upper bound: scratch separation below)");
static_assert(STACK_BYTES % 16u == 0u && HOME_BYTES == 16u && STACK_BYTES + HOME_BYTES <= 4096u,
    "measured body ceiling inside the 4096-byte fixture stack window, and incoming homes");
// Camera and bridge extents are C's shared-header rows; the BK coverage is asserted beside the BK words below.
static_assert(uint32_t(GRAPH_FIXTURE_CAMERA_STATE_BYTES) == 1380u && uint32_t(GRAPH_FIXTURE_BRIDGE_STATE_BYTES) == 23036u,
    "measured camera/bridge extents of the bound image");

struct Region {
    uint32_t address;
    uint32_t bytes;
};
constexpr Region STATES[] = {
    {uint32_t(GRAPH_FIXTURE_BK_STATE), uint32_t(GRAPH_FIXTURE_BK_STATE_BYTES)},
    {uint32_t(GRAPH_FIXTURE_BK_FLOAT), uint32_t(GRAPH_FIXTURE_BK_FLOAT_BYTES)},
    {uint32_t(GRAPH_FIXTURE_BK_CUT), uint32_t(GRAPH_FIXTURE_BK_CUT_BYTES)},
    {uint32_t(GRAPH_FIXTURE_BK_SHADOW), uint32_t(GRAPH_FIXTURE_BK_SHADOW_BYTES)},
    {uint32_t(GRAPH_FIXTURE_CAMERA_STATE), uint32_t(GRAPH_FIXTURE_CAMERA_STATE_BYTES)},
    {uint32_t(GRAPH_FIXTURE_BRIDGE_STATE), uint32_t(GRAPH_FIXTURE_BRIDGE_STATE_BYTES)},
};

/* BK resident state (bk_pipeline.h layout 1): only the prefix words and seeded producer words. */
constexpr uint32_t BK = uint32_t(GRAPH_FIXTURE_BK_STATE);
constexpr uint32_t BK_STATE_BYTES = uint32_t(GRAPH_FIXTURE_BK_STATE_BYTES);
constexpr uint32_t BK_MAGIC = 0x424B5031u;              /* 'BKP1' */
constexpr uint32_t BK_LAYOUT = 1u;
constexpr uint32_t BK_ORDINAL = BK + 60u;               /* cur_model_transform_id_offset */
constexpr uint32_t BK_ROOT_DEPTH = BK + 68u;            /* root_depth */
constexpr uint32_t BK_HANDLER_DEPTH = BK + 592u;        /* handler_depth */
constexpr uint32_t BK_SELECT_ROOTS = BK + 776u;         /* select_roots */
static_assert(BK_STATE_BYTES >= 776u + 4u && uint32_t(GRAPH_FIXTURE_BK_FLOAT_BYTES) > 0u &&
    uint32_t(GRAPH_FIXTURE_BK_CUT_BYTES) > 0u && uint32_t(GRAPH_FIXTURE_BK_SHADOW_BYTES) > 0u,
    "measured BK extents cover the words this fixture reads (BK through select_roots)");
static_assert(BK % 4u == 0u && BK >= IMAGE_ORIGIN &&
    uint64_t(BK) + BK_STATE_BYTES <= uint64_t(IMAGE_ORIGIN) + IMAGE_BYTES,
    "BK resident initializer lies inside the linked image");

/* Fixture scratch: two-word buffers, one node, sentinel output pools and the guest stack. */
constexpr uint32_t SCRATCH_LO = 0x80F00000u;
constexpr uint32_t BUFFERS = 0x80F00000u;      /* SiloBuffers: gfx cursor word, mtx cursor word */
constexpr uint32_t NODE = 0x80F00100u;
constexpr uint32_t GFX_POOL = 0x80F10000u;
constexpr uint32_t MTX_POOL = 0x80F20000u;
constexpr uint32_t POOL_WORDS = 64u;
constexpr uint32_t STACK = 0x80F80000u;
constexpr uint32_t GUARD = STACK_BYTES + 0x100u;
constexpr uint32_t ABOVE = 0x40u;
constexpr uint32_t SCRATCH_HI = STACK + ABOVE;
constexpr uint32_t RETURN_SENTINEL = 0x80F0F0F0u;
constexpr uint32_t ORDINAL_SEED = 17u;
constexpr uint32_t CONTROL_SEED = 1u;
static_assert(STACK % 16u == 0u && GUARD > STACK_BYTES && ABOVE > HOME_BYTES, "stack canary geometry");
static_assert(uint64_t(IMAGE_ORIGIN) + IMAGE_BYTES <= SCRATCH_LO &&
    uint64_t(SCRATCH_HI) <= uint64_t(RAM_BASE) + RAM_BYTES, "scratch lies above the image inside 16 MiB");

constexpr bool state_regions_fit()
{
    for (const Region& region : STATES) {
        if (region.address < RAM_BASE || uint64_t(region.address) + region.bytes > uint64_t(RAM_BASE) + RAM_BYTES) {
            return false;
        }
        if (!(uint64_t(region.address) + region.bytes <= SCRATCH_LO || uint64_t(SCRATCH_HI) <= region.address)) {
            return false;
        }
    }
    return true;
}
static_assert(state_regions_fit(), "generated state regions lie inside RAM and outside the fixture scratch");

/* ---- Word-swapped 16 MiB RAM and full-word guest access ---- */
std::vector<uint8_t> g_ram;
std::vector<uint8_t> g_pristine;
std::vector<uint8_t> g_snapshot;
uint8_t* g_rdram = nullptr;

std::string format_hex_word(uint32_t value)
{
    char buffer[16];
    std::snprintf(buffer, sizeof buffer, "%08X", unsigned(value));
    return buffer;
}
[[noreturn]] void fail(const std::string& why)
{
    std::fprintf(stderr, "FAIL graph_runtime_mapping: %s\n", why.c_str());
    std::fflush(stderr);
    std::exit(1);
}
void require(bool ok, const std::string& why)
{
    if (!ok) {
        fail(why);
    }
}
gpr sign_extend_guest_word(uint32_t word)
{
    return S32(word);
}
uint32_t read_guest_word(uint32_t guest_address)
{
    uint8_t* rdram = g_rdram;
    return uint32_t(MEM_W(0, sign_extend_guest_word(guest_address)));
}
void write_guest_word(uint32_t guest_address, uint32_t value)
{
    uint8_t* rdram = g_rdram;
    MEM_W(0, sign_extend_guest_word(guest_address)) = int32_t(value);
}
void write_guest_byte(uint32_t guest_address, uint32_t value)
{
    uint8_t* rdram = g_rdram;
    MEM_B(0, sign_extend_guest_word(guest_address)) = int8_t(uint8_t(value));
}

/* ---- Root's five actual ordinary rows, checked against the normalized facts ---- */
static_assert(ARRLEN(candidate::graph_original_rows) == 5u, "exactly five ordinary rows");

void check_row(const char* name, recomp_func_t* provider, uint32_t offset, uint32_t rom_size, uint32_t original_vram)
{
    const FuncEntry* found = nullptr;
    size_t matches = 0;
    for (size_t i = 0; i < ARRLEN(candidate::graph_original_rows); ++i) {
        if (candidate::graph_original_rows[i].func == provider) {
            found = &candidate::graph_original_rows[i];
            ++matches;
        }
    }
    const std::string row_context = std::string("row ") + name;
    require(provider != nullptr && matches == 1u && found != nullptr,
        row_context + ": exactly one actual row binds the actual extracted provider");
    require(found->offset == offset, row_context + ": original offset");
    require(found->rom_size == rom_size, row_context + ": original rom_size");
    require(uint32_t(CORE2_RAM + found->offset) == original_vram, row_context + ": core2 ram + offset == original vram");
}

void validate_rows()
{
    check_row("func_800DE2A4", &candidate::func_800DE2A4, 380132u, 116u, VRAM_DISPATCHER);
    check_row("func_800DC634", &candidate::func_800DC634, 372852u, 268u, VRAM_BILLBOARD_634);
    check_row("func_800DC740", &candidate::func_800DC740, 373120u, 268u, VRAM_BILLBOARD_740);
    check_row("func_800DC84C", &candidate::func_800DC84C, 373388u, 268u, VRAM_BILLBOARD_84C);
    check_row("func_800DD56C", &candidate::func_800DD56C, 376748u, 240u, VRAM_SELECTOR);
}

/* ---- One writable core2 view registered with the actual runtime ---- */
SectionTableEntry g_core2_view[VIEW_CODE_SECTIONS] = {
    {CORE2_ROM, CORE2_RAM, CORE2_SIZE, candidate::graph_original_rows, ARRLEN(candidate::graph_original_rows),
        nullptr, 0u, CORE2_INDEX},
};

void register_and_load_core2_view()
{
    const recomp::overlays::overlay_section_table_data_t sections{g_core2_view, VIEW_CODE_SECTIONS, VIEW_TOTAL_SECTIONS};
    const recomp::overlays::overlays_by_index_t by_index{nullptr, 0u};
    recomp::overlays::register_overlays(sections, by_index);
    recomp::overlays::init_overlays();
    require(section_addresses != nullptr, "actual init_overlays allocated section_addresses");
    const SectionTableEntry& section = g_core2_view[0];
    require(section.rom_addr == CORE2_ROM && section.ram_addr == CORE2_RAM && section.size == CORE2_SIZE &&
        section.index == CORE2_INDEX && section.funcs == candidate::graph_original_rows && section.num_funcs == 5u &&
        section.relocs == nullptr && section.num_relocs == 0u,
        "core2 view entry intact after init_overlays");
    load_overlays(CORE2_ROM, int32_t(CORE2_RAM), CORE2_SIZE);
    require(section_addresses[CORE2_INDEX] == int32_t(CORE2_RAM),
        "actual section_addresses[2] is the original core2 RAM address after load_overlays");
}

void check_mapped(const char* name, uint32_t vram, recomp_func_t* provider)
{
    require(get_function(int32_t(vram)) == provider,
        std::string("actual get_function(") + format_hex_word(vram) + ") is the selected candidate " + name);
}

void check_mapped_identities()
{
    check_mapped("func_800DE2A4", VRAM_DISPATCHER, &candidate::func_800DE2A4);
    check_mapped("func_800DC634", VRAM_BILLBOARD_634, &candidate::func_800DC634);
    check_mapped("func_800DC740", VRAM_BILLBOARD_740, &candidate::func_800DC740);
    check_mapped("func_800DC84C", VRAM_BILLBOARD_84C, &candidate::func_800DC84C);
    check_mapped("func_800DD56C", VRAM_SELECTOR, &candidate::func_800DD56C);
}

/* ---- Authenticated image, loaded unchanged into word-swapped RAM ---- */
void load_pristine_image()
{
    std::ifstream image_stream(GRAPH_FIXTURE_IMAGE_PATH, std::ios::binary);
    require(bool(image_stream), "open the generated graph_fixture.bin image path");
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(image_stream)), std::istreambuf_iterator<char>());
    require(bytes.size() == IMAGE_BYTES, "image file extent equals the generated image extent");
    g_ram.assign(RAM_BYTES, 0u);
    g_rdram = g_ram.data();
    for (uint32_t i = 0; i < IMAGE_BYTES; i += 4u) {
        const uint32_t word = (uint32_t(bytes[i]) << 24) | (uint32_t(bytes[i + 1u]) << 16) |
            (uint32_t(bytes[i + 2u]) << 8) | uint32_t(bytes[i + 3u]);
        write_guest_word(IMAGE_ORIGIN + i, word);
    }
    require(read_guest_word(BK) == BK_MAGIC, "linked BK initializer magic BKP1 (not repaired)");
    require(read_guest_word(BK + 4u) == BK_LAYOUT, "linked BK initializer layout 1 (not repaired)");
    g_pristine = g_ram;
    g_snapshot.assign(RAM_BYTES, 0u);
}

void restore_pristine_ram()
{
    std::memcpy(g_ram.data(), g_pristine.data(), RAM_BYTES);
    g_rdram = g_ram.data();
}

/* Controlled synthetic inputs that reproduce the root-normalized table words: row0 and row12 only. */
void seed_table_cells()
{
    write_guest_word(TABLE_8012306C + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_634);
    write_guest_word(TABLE_8012306C + 4u * ROW_SELECTOR, VRAM_SELECTOR);
    write_guest_word(TABLE_801230D0 + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_740);
    write_guest_word(TABLE_801230D0 + 4u * ROW_SELECTOR, VRAM_SELECTOR);
    write_guest_word(TABLE_80123134 + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_84C);
    write_guest_word(TABLE_80123134 + 4u * ROW_SELECTOR, VRAM_SELECTOR);
}

void check_table_word(const char* label, uint32_t cell, uint32_t expected_word, recomp_func_t* provider)
{
    const uint32_t word = read_guest_word(cell);
    require(word == expected_word, std::string(label) + ": seeded RAM word read back");
    require(get_function(int32_t(word)) == provider,
        std::string(label) + ": actual get_function(word) is the correct candidate provider");
}

void check_table_word_routes()
{
    restore_pristine_ram();
    seed_table_cells();
    check_table_word("D_8012306C[0] -> func_800DC634", TABLE_8012306C + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_634, &candidate::func_800DC634);
    check_table_word("D_801230D0[0] -> func_800DC740", TABLE_801230D0 + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_740, &candidate::func_800DC740);
    check_table_word("D_80123134[0] -> func_800DC84C", TABLE_80123134 + 4u * ROW_BILLBOARD, VRAM_BILLBOARD_84C, &candidate::func_800DC84C);
    check_table_word("D_8012306C[12] -> func_800DD56C", TABLE_8012306C + 4u * ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);
    check_table_word("D_801230D0[12] -> func_800DD56C", TABLE_801230D0 + 4u * ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);
    check_table_word("D_80123134[12] -> func_800DD56C", TABLE_80123134 + 4u * ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);
}

/* ---- o32 context: final object initialized in place, FR0, callee-saved preservation ---- */
using saved_gpr = decltype(&recomp_context::r16);
using saved_fpr = decltype(&recomp_context::f20);
const saved_gpr callee_gprs[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23, &recomp_context::r28, &recomp_context::r30};
const saved_fpr callee_fprs[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27, &recomp_context::f28,
    &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};

void seed_context(recomp_context& context, uint32_t stack_pointer)
{
    context = recomp_context{};
    uint32_t seed_index = 16u;
    for (saved_gpr register_member : callee_gprs) {
        context.*register_member = sign_extend_guest_word(0x5A5A0000u + seed_index);
        ++seed_index;
    }
    for (saved_fpr float_member : callee_fprs) {
        (context.*float_member).u64 = 0x4142434400000000ull + seed_index;
        ++seed_index;
    }
    context.r29 = sign_extend_guest_word(stack_pointer);
    context.r31 = sign_extend_guest_word(RETURN_SENTINEL);
    context.f_odd = &context.f0.u32h;
    context.mips3_float_mode = 0;
}
void require_fr0_context(const recomp_context& context, const recomp_context& before, const std::string& when)
{
    require(context.f_odd == &context.f0.u32h, "f_odd addresses the final context's own f0 " + when);
    require(context.mips3_float_mode == 0 && context.status_reg == before.status_reg &&
        (context.status_reg & 0x04000000u) == 0u,
        "FR0 mode/status " + when);
}
void require_preserved_context(const recomp_context& context, const recomp_context& before, const std::string& probe_context)
{
    for (saved_gpr register_member : callee_gprs) {
        require(context.*register_member == before.*register_member, probe_context + ": callee-saved GPR preserved");
    }
    for (saved_fpr float_member : callee_fprs) {
        require((context.*float_member).u64 == (before.*float_member).u64,
            probe_context + ": callee-saved FPR preserved");
    }
    require(context.r29 == before.r29 && context.r31 == before.r31, probe_context + ": SP/RA preserved");
    require_fr0_context(context, before, probe_context + " after the dispatch");
}
void fill_stack_canaries()
{
    for (uint32_t guest_address = STACK - GUARD; guest_address < STACK + ABOVE; ++guest_address) {
        write_guest_byte(guest_address, 0xA5u);
    }
}

/* Whole-RAM comparison. The admitted changes are the guest stack window between the measured body ceiling
 * and the 16 incoming home bytes, plus (billboards only) the one BK ordinal word. */
void compare_ram(const std::string& probe_context, bool ordinal_may_change)
{
    const uint32_t window_lo = STACK - STACK_BYTES;
    const uint32_t window_hi = STACK + HOME_BYTES;
    for (size_t k = 0; k < RAM_BYTES; ++k) {
        if (g_ram[k] == g_snapshot[k]) {
            continue;
        }
        const uint32_t word_address = RAM_BASE + uint32_t(k & ~size_t(3));
        if (word_address >= window_lo && word_address < window_hi) {
            continue;
        }
        if (ordinal_may_change && word_address == BK_ORDINAL) {
            continue;
        }
        const uint32_t guest_address = RAM_BASE + uint32_t(k ^ size_t(3));
        const char* location = nullptr;
        if (guest_address >= STACK - GUARD && guest_address < window_lo) {
            location = "below the measured conservative frame ceiling";
        } else if (guest_address >= window_hi && guest_address < STACK + ABOVE) {
            location = "above the 16 incoming home bytes";
        } else if (guest_address >= BK && guest_address < BK + BK_STATE_BYTES) {
            location = "inside BK resident state";
        } else {
            location = "outside every admitted change";
        }
        fail(probe_context + ": unexpected write at guest byte " + format_hex_word(guest_address) + " (" + location + ")");
    }
}

/* One real dispatch: the actual get_function(0x800DE2A4) provider receives a single zero-sibling node. The
 * dispatcher reaches its handler through the real runtime map (its LOOKUP_FUNC is the actual get_function). */
void dispatch_probe(const char* label, uint32_t table, uint32_t row, uint32_t handler_vram, recomp_func_t* handler)
{
    const bool billboard = row == ROW_BILLBOARD;
    const std::string probe_context = std::string("dispatch ") + label;
    restore_pristine_ram();
    seed_table_cells();
    write_guest_word(CURRENT_TABLE, table);
    /* Input producer state, not a host owner algorithm. */
    write_guest_word(BK_ORDINAL, ORDINAL_SEED);
    write_guest_word(BK_HANDLER_DEPTH, 0u);
    write_guest_word(BK_ROOT_DEPTH, 0u);
    write_guest_word(BK_SELECT_ROOTS, 0u);
    if (!billboard) {
        write_guest_word(CONTROL_WORDS, CONTROL_SEED);   /* readable nonzero D_8012C850[0] */
    }
    write_guest_word(BUFFERS, GFX_POOL);
    write_guest_word(BUFFERS + 4u, MTX_POOL);
    for (uint32_t i = 0; i < POOL_WORDS; ++i) {
        write_guest_word(GFX_POOL + 4u * i, 0x47460000u + i);
        write_guest_word(MTX_POOL + 4u * i, 0x4D540000u + i);
    }
    write_guest_word(NODE + 0x00u, row);   /* type: 0 billboard, 12 selector */
    write_guest_word(NODE + 0x04u, 0u);    /* sibling_offset 0 */
    write_guest_word(NODE + 0x08u, 0u);    /* billboard child_offset0/pitch0; selector child_count0/control_index0 */
    if (billboard) {
        write_guest_word(NODE + 0x0Cu, 0x3F800000u);
        write_guest_word(NODE + 0x10u, 0x40000000u);
        write_guest_word(NODE + 0x14u, 0x40400000u);
    }
    const uint32_t routed = read_guest_word(table + 4u * row);
    require(routed == handler_vram, probe_context + ": current table word");
    require(get_function(int32_t(routed)) == handler,
        probe_context + ": actual get_function(table word) is the candidate handler");
    recomp_func_t* const dispatcher = get_function(int32_t(VRAM_DISPATCHER));
    require(dispatcher == &candidate::func_800DE2A4,
        probe_context + ": actual get_function(800DE2A4) is the candidate dispatcher");
    fill_stack_canaries();
    g_snapshot = g_ram;
    recomp_context context;
    seed_context(context, STACK);
    context.r4 = sign_extend_guest_word(BUFFERS);
    context.r5 = sign_extend_guest_word(NODE);
    const recomp_context before = context;
    require_fr0_context(context, before, probe_context + " before the dispatch");
    dispatcher(g_rdram, &context);
    require_preserved_context(context, before, probe_context);
    const uint32_t expected_ordinal = billboard ? ORDINAL_SEED + 1u : ORDINAL_SEED;
    require(read_guest_word(BK_ORDINAL) == expected_ordinal,
        probe_context + ": BK ordinal " + std::to_string(expected_ordinal));
    require(read_guest_word(BUFFERS) == GFX_POOL && read_guest_word(BUFFERS + 4u) == MTX_POOL,
        probe_context + ": Gfx/Mtx cursor words unchanged");
    compare_ram(probe_context, billboard);
}

}  // namespace

int main(int argc, char** argv)
{
    bool unloaded = false;
    if (argc == 2 && std::strcmp(argv[1], "--unloaded") == 0) {
        unloaded = true;
    } else if (argc != 1) {
        std::fprintf(stderr, "usage: baseline_graph_runtime_mapping_test [--unloaded]\n");
        return 2;
    }

    validate_rows();
    register_and_load_core2_view();
    check_mapped_identities();

    if (unloaded) {
        unload_overlays(int32_t(CORE2_RAM), CORE2_SIZE);
        std::printf("graph_runtime_mapping --unloaded: core2 view unloaded; invoking actual get_function(0x%08X)\n",
            unsigned(VRAM_DISPATCHER));
        std::fflush(stdout);
        recomp_func_t* const after = get_function(int32_t(VRAM_DISPATCHER));
        std::fprintf(stderr, "FAIL graph_runtime_mapping --unloaded: actual get_function returned (%s) after unload_overlays\n",
            after != nullptr ? "non-null" : "null");
        std::fflush(stderr);
        return 3;
    }

    load_pristine_image();
    check_table_word_routes();

    dispatch_probe("type0 D_8012306C[0] -> func_800DC634", TABLE_8012306C, ROW_BILLBOARD, VRAM_BILLBOARD_634, &candidate::func_800DC634);
    dispatch_probe("type0 D_801230D0[0] -> func_800DC740", TABLE_801230D0, ROW_BILLBOARD, VRAM_BILLBOARD_740, &candidate::func_800DC740);
    dispatch_probe("type0 D_80123134[0] -> func_800DC84C", TABLE_80123134, ROW_BILLBOARD, VRAM_BILLBOARD_84C, &candidate::func_800DC84C);
    dispatch_probe("type12 D_8012306C[12] -> func_800DD56C", TABLE_8012306C, ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);
    dispatch_probe("type12 D_801230D0[12] -> func_800DD56C", TABLE_801230D0, ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);
    dispatch_probe("type12 D_80123134[12] -> func_800DD56C", TABLE_80123134, ROW_SELECTOR, VRAM_SELECTOR, &candidate::func_800DD56C);

    std::printf("PASS graph_runtime_mapping one-core2-section-view: rows=5 runtime_identities=5 table_word_routes=6 "
        "zero_child_dispatches=6 [executed: five graph providers and their reached zero-child helpers; "
        "not executed: other closure bodies, original table/data payloads, full registry/startup, production interposition; "
        "native COFF/archive/MAP/PE provider proof remains root-owned; no pivot/animation/child-recursion/GPU/player/visual/release acceptance]\n");
    return 0;
}
