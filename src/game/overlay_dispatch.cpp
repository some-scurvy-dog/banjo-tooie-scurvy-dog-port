// Tooie overlay dispatch and mapping (the moving-overlay service): the syscall stub dispatcher and the mapping updates
// that the guest owners in patches/overlay_patches.c call. Registered tables come from native_registration.cpp.
#include <algorithm>
#include <mutex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <utility>
#include <vector>
#include "recomp.h"
#include "librecomp/sections.h"

extern "C" void load_overlays(uint32_t rom, int32_t ram_addr, uint32_t size);
extern "C" void unload_overlays(int32_t ram_addr, uint32_t size);
namespace baseline { void publish_overlay_metadata(std::span<SectionTableEntry>, std::span<const int>); }
extern "C" void tooie_overlay_unload_prefree_recomp(uint8_t* rdram, recomp_context* ctx);
extern "C" void tooie_overlay_move_complete_recomp(uint8_t* rdram, recomp_context* ctx);

namespace {
[[noreturn]] void rejected_body(const char* name) {
    std::fprintf(stderr, "baseline required stop: %s\n", name);
    std::fflush(stderr);
    std::quick_exit(EXIT_FAILURE);
}
}

// Overlay mapping services. Tooie's overlays are relocated heap images reached through two-word stubs; the game's own
// loader (syscall handler 80081E74), defragment_overlays and ovl_unload make every load, move, eviction and free
// decision. Native code keeps the provider mappings in step with those decisions and runs the call through the stub's
// thunk. It refuses only operations it cannot perform: an overlay ID with no translated section, a second live copy of
// one section, a loader that leaves its stub unprepared, and an unload under a native frame still executing that
// section.
namespace {
std::span<const SectionTableEntry> overlay_sections;
std::span<const int> overlay_ids;
// A fresh stub whose original loader is running on this thread, innermost on top, until the stub's re-execution enters it.
struct PendingStub {
    uint32_t pc;
    bool entered = false;
    PendingStub* previous;
    static thread_local PendingStub* top;
    explicit PendingStub(uint32_t p) : pc(p), previous(top) { top = this; }
    ~PendingStub() { top = previous; }
};
thread_local PendingStub* PendingStub::top = nullptr;
// Guest execution is serialized, but native termination can unwind several parked threads at once. The mutex
// protects only native counts/metadata reset; it is never held across a guest function or scheduler wait.
std::mutex executing_mutex;
std::vector<uint32_t> executing;
struct Executing {
    size_t ordinal;
    explicit Executing(size_t o) : ordinal(o) {
        std::lock_guard lock(executing_mutex);
        ++executing[o];
    }
    ~Executing() {
        std::lock_guard lock(executing_mutex);
        --executing[ordinal];
    }
};

uint32_t guest_word(uint8_t* rdram, uint32_t address) { return uint32_t(MEM_W(0, int32_t(address))); }
uint32_t guest_half(uint8_t* rdram, uint32_t address) { return uint16_t(MEM_H(0, int32_t(address))); }

// The translated section of an overlay header: its ID at H+0x2C indexes the registered overlay table.
size_t header_ordinal(uint8_t* rdram, uint32_t h) {
    const uint32_t id = guest_half(rdram, h + 0x2C);
    if (id >= overlay_ids.size() || overlay_ids[id] < 0 || size_t(overlay_ids[id]) >= overlay_sections.size())
        rejected_body("overlay ID has no translated section");
    return size_t(overlay_ids[id]);
}
uint32_t live_address(size_t ordinal) { return uint32_t(section_addresses[overlay_sections[ordinal].index]); }
bool is_live(size_t ordinal) { return live_address(ordinal) != overlay_sections[ordinal].ram_addr; }

// Map a section's translated functions at its loaded text address.
void publish_section(size_t ordinal, uint32_t text) {
    const auto& section = overlay_sections[ordinal];
    if (is_live(ordinal)) {
        if (live_address(ordinal) == text) return;
        rejected_body("a second live copy of one overlay section cannot be mapped");
    }
    load_overlays(section.rom_addr, int32_t(text), section.size);
}

// Remove a section's mapping at its live text address (the selected runtime's unload_overlays treats the range end as
// exclusive: dependency-patches/runtime/overlays-unload-exclusive-end.patch).
void unpublish_section(size_t ordinal) {
    unload_overlays(int32_t(live_address(ordinal)), overlay_sections[ordinal].size);
}

// The prepared stub (a jump to H+0x10): publish at the image's first entry, then run the thunk the original loader
// installed at H+0x10. The stub's delay slot sets t0 (addi, sign-extended, or xori, zero-extended, from $zero). The two
// installed forms:
//   table jump: lui t1, hi; ori t1, t1, lo; add t2, t0, t1; lw t3, 0(t2); jr t3; sh $zero, -6(t1)
//   alternate:  jal target; nop; jal 80081E30; nop; <caller ra>; 0 -- the entry with ra = H+0x18, then the original
//               unload wrapper with ra = H+0x20, which finds the header and the caller's return through ra.
void run_prepared_stub(uint8_t* rdram, recomp_context* ctx, uint32_t pc, uint32_t instruction) {
    const uint32_t h = (((instruction & 0x03FFFFFF) << 2) | ((pc + 4) & 0xF0000000)) - 0x10;
    const uint32_t delay = guest_word(rdram, pc + 4), opcode = delay >> 16, immediate = delay & 0xFFFF;
    if (opcode != 0x2008 && opcode != 0x3808) rejected_body("overlay stub delay slot does not set $t0 from $zero");
    const uint32_t t0 = opcode == 0x2008 ? uint32_t(int32_t(int16_t(immediate))) : immediate;
    const size_t ordinal = header_ordinal(rdram, h);
    const uint32_t text = guest_word(rdram, h + 0x34);
    publish_section(ordinal, text);
    if (PendingStub::top && PendingStub::top->pc == pc) PendingStub::top->entered = true;
    uint32_t thunk[6];
    for (uint32_t i = 0; i < 6; ++i) thunk[i] = guest_word(rdram, h + 0x10 + 4 * i);
    ctx->r8 = int32_t(t0);
    if ((thunk[0] >> 16) == 0x3C09 && (thunk[1] >> 16) == 0x3529 && thunk[2] == 0x01095020 && thunk[3] == 0x8D4B0000 &&
        thunk[4] == 0x01600008 && thunk[5] == 0xA520FFFA) {
        const uint32_t table = (thunk[0] << 16) | (thunk[1] & 0xFFFF);
        const uint32_t target = guest_word(rdram, table + t0);
        ctx->r9 = int32_t(table);
        ctx->r10 = int32_t(table + t0);
        ctx->r11 = int32_t(target);
        MEM_H(-6, int32_t(table)) = 0;
        Executing running(ordinal);
        LOOKUP_FUNC(int32_t(target))(rdram, ctx);
        return;
    }
    if ((thunk[0] >> 26) == 3 && thunk[1] == 0 && thunk[2] == 0x0C02078C && thunk[3] == 0) {
        const uint32_t target = ((thunk[0] & 0x03FFFFFF) << 2) | ((h + 0x14) & 0xF0000000);
        ctx->r31 = int32_t(h + 0x18);
        {
            Executing running(ordinal);
            LOOKUP_FUNC(int32_t(target))(rdram, ctx);
        }
        // While the entry ran, defragment_overlays may have moved this overlay; header and image move together, so the
        // wrapper gets the header's current address. (Unloading it was refused while the entry executed.)
        const uint32_t moved = live_address(ordinal) - text;
        ctx->r31 = int32_t(h + moved + 0x20);
        LOOKUP_FUNC(int32_t(0x80081E30))(rdram, ctx);
        return;
    }
    rejected_body("overlay thunk at H+0x10 is neither the table jump nor the alternate call");
}
}
namespace baseline {
// Fixed typed bridge for native_registration.cpp's register_overlay_metadata: the registered section and ID tables.
void publish_overlay_metadata(std::span<SectionTableEntry> sections, std::span<const int> ids) {
    std::lock_guard lock(executing_mutex);
    if (std::any_of(executing.begin(), executing.end(), [](uint32_t count) { return count != 0; }))
        rejected_body("overlay metadata reset while its function is still executing");
    overlay_sections = sections; overlay_ids = ids;
    executing.assign(sections.size(), 0);
}
}
// An overlay stub at pc: an instruction plus a delay word that sets $t0.
//   SYSCALL (fresh): the overlay ID is in bits 6..24. As the console's exception does, run the original handler at
//     80081E74 with t0 = pc; it loads and relocates the image, installs the thunk and rewrites the stub to jump to it,
//     then re-executes the stub, which arrives here as the jump with this awaiting frame on top.
//   jump to H+0x10 (prepared): publish at the image's first entry, then run the installed thunk.
extern "C" void recomp_syscall_handler(uint8_t* rdram, recomp_context* ctx, int32_t instruction_vram) {
    const uint32_t pc = uint32_t(instruction_vram);
    const uint32_t instruction = guest_word(rdram, pc);
    if ((instruction & 0xFC000000) == 0x08000000) {
        run_prepared_stub(rdram, ctx, pc, instruction);
        return;
    }
    if ((instruction & 0xFC00003F) != 0xC) rejected_body("overlay stub is neither a SYSCALL nor a prepared jump");
    const uint32_t id = (instruction >> 6) & 0x7FFFF;
    if (id >= overlay_ids.size() || overlay_ids[id] < 0) rejected_body("overlay ID has no translated section");
    PendingStub stub(pc);
    ctx->r8 = int32_t(pc);
    LOOKUP_FUNC(int32_t(0x80081E74))(rdram, ctx);
    if (!stub.entered) {
        // The handler returned without re-executing the stub; the console's return from the exception re-executes it.
        const uint32_t prepared = guest_word(rdram, pc);
        if ((prepared & 0xFC000000) != 0x08000000) rejected_body("overlay loader returned without preparing its stub");
        run_prepared_stub(rdram, ctx, pc, prepared);
    }
}
// ovl_unload's guest policy (patches/overlay_patches.c) calls this after its list update and before heap_free, with a0
// the header: remove the image's mapping while its memory is still allocated. An overlay whose function is still
// executing on a native frame (any thread) cannot be unmapped; an alternate call's wrapper unloads after its entry
// returned. An image that was never mapped needs nothing; another live image of the section is never removed.
extern "C" void tooie_overlay_unload_prefree_recomp(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t h = uint32_t(ctx->r4);
    const size_t ordinal = header_ordinal(rdram, h);
    std::lock_guard lock(executing_mutex);
    if (executing[ordinal]) rejected_body("overlay unload while its function is still executing");
    if (!is_live(ordinal)) return;
    if (live_address(ordinal) != guest_word(rdram, h + 0x34))
        rejected_body("overlay unload of an image whose section is mapped at another address");
    unpublish_section(ordinal);
}
// defragment_overlays' guest owner calls this after each defrag step (a0 old header, a1 old text, a2 new header): a
// moved mapped image is remapped at its new text address. A never-mapped image is mapped at its first entry.
extern "C" void tooie_overlay_move_complete_recomp(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t old_h = uint32_t(ctx->r4), old_text = uint32_t(ctx->r5), new_h = uint32_t(ctx->r6);
    if (new_h == old_h) return;
    const size_t ordinal = header_ordinal(rdram, new_h);
    if (!is_live(ordinal)) return;
    if (live_address(ordinal) != old_text) rejected_body("overlay move of an image whose section is mapped at another address");
    unpublish_section(ordinal);
    publish_section(ordinal, guest_word(rdram, new_h + 0x34));
}
