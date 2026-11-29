// Focused check of the Tooie overlay dispatcher (src/game/overlay_dispatch.cpp) on the selected runtime's real mapping
// operation (the materialized librecomp overlays.cpp child with dependency-patches/runtime/
// overlays-unload-exclusive-end.patch): load_overlays, unload_overlays, get_function and section_addresses are the real
// ones. Guest RAM and the translated functions are synthetic; no game data.
//   no argument: the supported cases, each checked;
//   unknown-thunk | unload-executing | prefree-other-image | move-other-image: one refused case, which must stop with
//   its message (ctest matches it).
#include <atomic>
#include <thread>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <span>
#include <string>
#include <vector>
#include "recomp.h"
#include "librecomp/sections.h"
#include "librecomp/overlays.hpp"

namespace baseline { void publish_overlay_metadata(std::span<SectionTableEntry>, std::span<const int>); }
extern "C" void recomp_syscall_handler(uint8_t* rdram, recomp_context* ctx, int32_t instruction_vram);
extern "C" void tooie_overlay_unload_prefree_recomp(uint8_t* rdram, recomp_context* ctx);
extern "C" void tooie_overlay_move_complete_recomp(uint8_t* rdram, recomp_context* ctx);

// The two ultramodern services overlays.cpp references (duplicate manual patch symbols only).
namespace ultramodern::error_handling {
void message_box(const char* msg) { std::fprintf(stderr, "%s\n", msg); }
[[noreturn]] void quick_exit(const char*, int, const char*, int status) { std::exit(status); }
}

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}
std::vector<uint8_t> memory(0x800000);
uint8_t* rdram = memory.data();
recomp_context ctx{};

void w32(uint32_t a, uint32_t v) { MEM_W(0, int32_t(a)) = int32_t(v); }
void w16(uint32_t a, uint16_t v) { MEM_H(0, int32_t(a)) = int16_t(v); }
uint32_t r32(uint32_t a) { return uint32_t(MEM_W(0, int32_t(a))); }
uint16_t r16(uint32_t a) { return uint16_t(MEM_H(0, int32_t(a))); }
uint32_t jump_to(uint32_t target) { return 0x08000000 | ((target >> 2) & 0x03FFFFFF); }
uint32_t jal_to(uint32_t target) { return 0x0C000000 | ((target >> 2) & 0x03FFFFFF); }
uint32_t syscall_for(uint32_t id) { return (id << 6) | 0xC; }
uint32_t live(size_t index) { return uint32_t(section_addresses[index]); }

// Header at h: ID, text start, entry table at h+0x38 (two entries, both the text start), age 7.
void header(uint32_t h, uint16_t id, uint32_t text) {
    w16(h + 0x2C, id);
    w32(h + 0x34, text);
    w32(h + 0x38, text);
    w32(h + 0x3C, text);
    w16(h + 0x32, 7);
}
void table_thunk(uint32_t h) {
    const uint32_t table = h + 0x38;
    const uint32_t words[] = {0x3C090000 | (table >> 16), 0x35290000 | (table & 0xFFFF), 0x01095020, 0x8D4B0000, 0x01600008,
                              0xA520FFFA};
    for (uint32_t i = 0; i < 6; ++i) w32(h + 0x10 + 4 * i, words[i]);
}
void alternate_thunk(uint32_t h, uint32_t target, uint32_t caller) {
    const uint32_t words[] = {jal_to(target), 0, 0x0C02078C, 0, caller, 0};
    for (uint32_t i = 0; i < 6; ++i) w32(h + 0x10 + 4 * i, words[i]);
}

// What the console's syscall handler does for these cases: install a thunk at the header, rewrite the stub at t0 to
// jump to it, and (when asked) re-execute the stub.
uint32_t loader_header = 0;
bool loader_alternate = false, loader_reexecutes = true;
int loader_calls = 0;
void loader(uint8_t* rd, recomp_context* c) {
    ++loader_calls;
    const uint32_t pc = uint32_t(c->r8);
    if (loader_alternate) alternate_thunk(loader_header, r32(loader_header + 0x34), 0x80051234);
    else table_thunk(loader_header);
    w32(pc, jump_to(loader_header + 0x10));
    if (loader_reexecutes) recomp_syscall_handler(rd, c, int32_t(pc));
}
struct Seen { int calls = 0; gpr r8 = 0, r9 = 0, r10 = 0, r11 = 0, r31 = 0; uint16_t age = 0; uint32_t caller = 0; };
Seen entry_seen, wrapper_seen;
std::atomic_int parked_entries{0};
std::atomic_bool release_entries{false};
bool concurrent_unwind = false;
struct TestTermination {};
uint32_t entry_header = 0;
void (*entry_action)() = nullptr;
void entry(uint8_t*, recomp_context* c) {
    if (concurrent_unwind) {
        parked_entries.fetch_add(1);
        while (!release_entries.load()) std::this_thread::yield();
        throw TestTermination{};
    }
    ++entry_seen.calls;
    entry_seen.r8 = c->r8; entry_seen.r9 = c->r9; entry_seen.r10 = c->r10; entry_seen.r11 = c->r11;
    entry_seen.r31 = c->r31;
    entry_seen.age = r16(entry_header + 0x32);
    if (entry_action) entry_action();
    c->r2 = 0x1234;
}
void wrapper(uint8_t* rd, recomp_context* c) {
    // The original wrapper finds its header through ra (H+0x20) and unloads it through ovl_unload -> prefree.
    ++wrapper_seen.calls;
    wrapper_seen.r31 = c->r31;
    const uint32_t h = uint32_t(c->r31) - 0x20;
    wrapper_seen.caller = r32(h + 0x20);  // the thunk's saved caller return, found through ra
    c->r4 = int32_t(h);
    tooie_overlay_unload_prefree_recomp(rd, c);
}
void core_lookup_stub(uint8_t*, recomp_context*) {}

// Sections: a core section holding the loader (80081E74) and wrapper (80081E30) at their addresses, and three
// relocatable overlay sections of 0x100 bytes with one function at offset 0.
FuncEntry core_funcs[] = {{wrapper, 0xE30, 4}, {loader, 0xE74, 4}, {core_lookup_stub, 0x0, 4}};
FuncEntry entry_funcs1[] = {{entry, 0, 0x100}}, entry_funcs2[] = {{entry, 0, 0x100}}, entry_funcs3[] = {{entry, 0, 0x100}};
SectionTableEntry sections[4] = {
    {0x00001000, 0x80081000, 0x1000, core_funcs, 3, nullptr, 0, 0},
    {0x01000000, 0x80800000, 0x100, entry_funcs1, 1, nullptr, 0, 1},
    {0x01001000, 0x80800000, 0x100, entry_funcs2, 1, nullptr, 0, 2},
    {0x01002000, 0x80800000, 0x100, entry_funcs3, 1, nullptr, 0, 3},
};
int overlay_table[] = {0, 1, 2, 3};
const int ids[] = {-1, 1, 2, 3};  // overlay ID -> section ordinal (sections are already in ROM order)

void setup() {
    recomp::overlays::register_overlays({sections, 4, 4}, {overlay_table, 4});
    recomp::overlays::init_overlays();
    load_overlays(sections[0].rom_addr, int32_t(sections[0].ram_addr), sections[0].size);
    baseline::publish_overlay_metadata(std::span<SectionTableEntry>(sections, 4), std::span<const int>(ids, 4));
}
void call_stub(uint32_t pc) { recomp_syscall_handler(rdram, &ctx, int32_t(pc)); }
void fresh_stub(uint32_t pc, uint32_t id, uint32_t delay) {
    w32(pc, syscall_for(id));
    w32(pc + 4, delay);
}

int refused(const std::string& mode) {
    if (mode == "unknown-thunk") {
        header(0x80200000, 1, 0x80200100);
        for (uint32_t i = 0; i < 6; ++i) w32(0x80200010 + 4 * i, 0x24000000 + i);
        w32(0x80100000, jump_to(0x80200010));
        w32(0x80100004, 0x20080000);
        call_stub(0x80100000);
    } else if (mode == "unload-executing") {
        header(0x80200000, 1, 0x80200100);
        fresh_stub(0x80100000, 1, 0x20080000);
        loader_header = entry_header = 0x80200000;
        entry_action = [] { ctx.r4 = int32_t(0x80200000); tooie_overlay_unload_prefree_recomp(rdram, &ctx); };
        call_stub(0x80100000);
    } else if (mode == "reset-executing") {
        header(0x80200000, 1, 0x80200100);
        fresh_stub(0x80100000, 1, 0x20080000);
        loader_header = entry_header = 0x80200000;
        entry_action = [] { baseline::publish_overlay_metadata(sections, ids); };
        call_stub(0x80100000);
    } else if (mode == "prefree-other-image") {
        header(0x80200000, 1, 0x80200100);
        fresh_stub(0x80100000, 1, 0x20080000);
        loader_header = entry_header = 0x80200000;
        call_stub(0x80100000);
        header(0x80300000, 1, 0x80300100);  // another header of the same overlay, never mapped
        ctx.r4 = int32_t(0x80300000);
        tooie_overlay_unload_prefree_recomp(rdram, &ctx);
    } else if (mode == "move-other-image") {
        header(0x80200000, 1, 0x80200100);
        fresh_stub(0x80100000, 1, 0x20080000);
        loader_header = entry_header = 0x80200000;
        call_stub(0x80100000);
        header(0x80180000, 1, 0x80180100);
        ctx.r4 = int32_t(0x80300000); ctx.r5 = int32_t(0x80300100); ctx.r6 = int32_t(0x80180000);
        tooie_overlay_move_complete_recomp(rdram, &ctx);
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    std::printf("FAIL %s was not refused\n", mode.c_str());
    return 1;
}
}

int main(int argc, char** argv) {
    setup();
    if (argc > 1) return refused(argv[1]);

    // Fresh normal stub: the loader installs the table thunk and re-executes the stub; mapped at the header's text
    // before the entry, which runs once with the thunk's registers and its H+0x32 store.
    const uint32_t pc = 0x80100000, h = 0x80200000, text = 0x80200100;
    header(h, 1, text);
    fresh_stub(pc, 1, 0x20080004);  // addi $t0, $zero, 4
    loader_header = entry_header = h;
    call_stub(pc);
    check(loader_calls == 1 && entry_seen.calls == 1 && live(1) == text, "fresh table stub: loaded, mapped, entered once");
    check(entry_seen.r8 == 4 && entry_seen.r9 == gpr(int32_t(h + 0x38)) && entry_seen.r10 == gpr(int32_t(h + 0x3C)) &&
          entry_seen.r11 == gpr(int32_t(text)) && entry_seen.age == 0, "table thunk: t0..t3 and its H+0x32 store");
    check(ctx.r2 == 0x1234, "entry result returns to the caller");
    call_stub(pc);
    check(loader_calls == 1 && entry_seen.calls == 2, "repeated stub: entry again without the loader");

    // A loader that returns without re-executing: the dispatcher re-executes the stub, as the console's eret does.
    fresh_stub(0x80100010, 1, 0x20080000);
    loader_reexecutes = false;
    call_stub(0x80100010);
    loader_reexecutes = true;
    check(loader_calls == 2 && entry_seen.calls == 3, "returning loader: stub re-executed once");

    // The installed thunk decides the call, not the stub's delay opcode: an XORI slot over a table thunk is a table
    // jump (no wrapper), and an ADDI slot over an alternate thunk calls its JAL target and then the wrapper.
    fresh_stub(0x80100020, 1, 0x38080004);  // xori $t0, $zero, 4, already prepared table thunk
    w32(0x80100020, jump_to(h + 0x10));
    call_stub(0x80100020);
    check(entry_seen.calls == 4 && wrapper_seen.calls == 0 && entry_seen.r8 == 4, "xori slot over a table thunk: table jump");

    // Move: the mapped image is remapped at the moved header's text.
    const uint32_t moved_h = 0x80180000, moved_text = 0x80180100;
    header(moved_h, 1, moved_text);
    table_thunk(moved_h);
    ctx.r4 = int32_t(h); ctx.r5 = int32_t(text); ctx.r6 = int32_t(moved_h);
    tooie_overlay_move_complete_recomp(rdram, &ctx);
    check(live(1) == moved_text && get_function(int32_t(moved_text)) == entry, "move: remapped at the new text");

    // Adjacency on the real runtime unload: a section mapped exactly at the end of the unloaded one stays mapped.
    load_overlays(sections[2].rom_addr, int32_t(moved_text + 0x100), sections[2].size);
    ctx.r4 = int32_t(moved_h);
    tooie_overlay_unload_prefree_recomp(rdram, &ctx);
    check(live(1) == sections[1].ram_addr, "prefree: the image's mapping removed");
    check(live(2) == moved_text + 0x100 && get_function(int32_t(moved_text + 0x100)) == entry,
          "real exclusive-end unload: the adjoining section and its function stay mapped");
    unload_overlays(int32_t(moved_text + 0x100), 0x100);

    // Alternate: entry with ra = H+0x18, then the wrapper with ra = H+0x20, which unloads it. The entry moves its own
    // overlay (defragment_overlays on a parked call); the wrapper gets the moved header.
    const uint32_t pc3 = 0x80100030, h3 = 0x80300000, text3 = 0x80300100, h3m = 0x80280000, text3m = 0x80280100;
    header(h3, 3, text3);
    fresh_stub(pc3, 3, 0x20080000);  // addi slot: the installed alternate thunk still decides
    loader_header = entry_header = h3;
    loader_alternate = true;
    entry_seen = {};
    entry_action = [] {
        for (uint32_t i = 0x10; i < 0x40; i += 4) w32(0x80280000 + i, r32(0x80300000 + i));
        w32(0x80280000 + 0x34, 0x80280100);
        ctx.r4 = int32_t(0x80300000); ctx.r5 = int32_t(0x80300100); ctx.r6 = int32_t(0x80280000);
        recomp_context saved = ctx;
        tooie_overlay_move_complete_recomp(rdram, &ctx);
        ctx = saved;
    };
    call_stub(pc3);
    entry_action = nullptr;
    loader_alternate = false;
    check(entry_seen.calls == 1 && entry_seen.r31 == gpr(int32_t(h3 + 0x18)), "alternate: entry with ra H+0x18");
    check(wrapper_seen.calls == 1 && wrapper_seen.r31 == gpr(int32_t(h3m + 0x20)) && wrapper_seen.caller == 0x80051234,
          "alternate: wrapper ra follows the header moved during the entry, reaching its saved caller");
    check(live(3) == sections[3].ram_addr && uint32_t(text3m) != 0, "alternate: wrapper unload removed the moved mapping");

    // Entry is serialized like the guest scheduler; only the native exception unwinds overlap, as they do on stop.
    // The real dispatcher owns every count. Successful prefree after joins proves no frame remains counted.
    constexpr int count = 16;
    header(h, 1, text);
    table_thunk(h);
    w32(pc, jump_to(h + 0x10));
    w32(pc + 4, 0x20080000);
    load_overlays(sections[1].rom_addr, int32_t(text), sections[1].size);
    concurrent_unwind = true;
    std::vector<std::thread> unwinding;
    for (int i = 0; i < count; ++i) {
        unwinding.emplace_back([&] {
            recomp_context local{};
            try { recomp_syscall_handler(rdram, &local, int32_t(pc)); }
            catch (const TestTermination&) {}
        });
        while (parked_entries.load() != i + 1) std::this_thread::yield();
    }
    release_entries.store(true);
    for (auto& worker : unwinding) worker.join();
    concurrent_unwind = false;
    ctx.r4 = int32_t(h);
    tooie_overlay_unload_prefree_recomp(rdram, &ctx);
    check(live(1) == sections[1].ram_addr, "concurrent exception unwind releases every actual overlay frame");
    baseline::publish_overlay_metadata(sections, ids);
    check(live(1) == sections[1].ram_addr, "quiescent metadata reset after native unwinds");

    std::printf("%s\n", failures ? "overlay_dispatch: FAILED" : "overlay_dispatch: ok");
    return failures ? 1 : 0;
}
