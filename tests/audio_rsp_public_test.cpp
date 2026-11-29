// Exercise the player's callback, instruction selection, stock DMA and overlay dispatch.
// The translated providers below expose the exact DMEM and return paths to this test.
#include "tooie_audio_rsp.hpp"
#include "audio_identity.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace image = tooie::audio_rsp::identity;
constexpr uint32_t ram_size = 0x800000;
enum class Flow { finish, both_overlays, second_overlay, wrong_slot, unsupported };
enum class Outcome { complete, rejected_before_dma, failed_after_dma };
Flow flow;
std::array<unsigned, 3> calls;
std::array<uint8_t, 0x1000> expected_dmem;
unsigned failures, reports, attempts;
uint64_t reported_sequence;
std::string failure_reason;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
std::vector<uint8_t> read_instructions(const char* path) {
    std::ifstream rom(path, std::ios::binary);
    require(bool(rom), "cannot open the decompressed game input");
    std::vector<uint8_t> program(std::max(image::initial_size, image::overlay1_offset + image::overlay1_size));
    rom.seekg(image::rom_offset);
    rom.read(reinterpret_cast<char*>(program.data()), static_cast<std::streamsize>(program.size()));
    require(bool(rom), "could not read the translated program input");
    return program;
}
void install(std::vector<uint8_t>& memory, uint32_t address, const std::vector<uint8_t>& program) {
    for (size_t i = 0; i < program.size(); ++i) memory[(address + i) ^ 3] = program[i];
}
void request_overlay(RspContext* context, unsigned slot) {
    OSTask task;
    std::memcpy(&task, dmem + 0xFC0, sizeof(task));
    context->dma_dram_address = (task.t.ucode & 0x00FFFFF8u) +
        (slot == 0 ? image::overlay0_offset : image::overlay1_offset);
    context->dma_mem_address = image::overlay_imem;
    context->r3 = (slot == 0 ? image::overlay0_size : image::overlay1_size) - 1u;
}
void exercise(const char* label, std::vector<uint8_t>& memory, OSTask task, Flow requested,
              Outcome outcome, std::array<unsigned, 3> expected_calls, const char* reason = "") {
    flow = requested;
    calls = {};
    failures = reports = 0;
    failure_reason.clear();
    const auto original_memory = memory;
    const auto original_task = task;
    std::fill_n(dmem, expected_dmem.size(), uint8_t(0xA6));
    expected_dmem.fill(0xA6);
    if (outcome != Outcome::rejected_before_dma) {
        const auto data = task.t.ucode_data & 0x00FFFFF8u;
        std::memcpy(expected_dmem.data(), memory.data() + data, 0xF80);
        std::memcpy(expected_dmem.data() + 0xFC0, &task, sizeof(task));
    }
    ++attempts;
    bool returned = false, threw = false;
    try {
        returned = recomp::rsp::run_task(memory.data(), &task);
    } catch (const std::exception&) {
        threw = true;
    }
    require(returned == (outcome == Outcome::complete) && threw == (outcome == Outcome::failed_after_dma),
            "unexpected stock RSP result");
    require(calls == expected_calls, "wrong translated provider calls");
    require(failures == (outcome == Outcome::complete ? 0u : 1u) && reports == failures &&
            reported_sequence == attempts, "wrong failure or task accounting");
    if (failures) require(failure_reason.find(reason) != std::string::npos, "wrong reason for failure");
    require(std::equal(expected_dmem.begin(), expected_dmem.end(), dmem), "stock data/task load changed");
    require(memory == original_memory && std::memcmp(&task, &original_task, sizeof(task)) == 0,
            "adapter changed task or RDRAM");
    std::cout << "PASS " << label << '\n';
}
}  // namespace

RspExitReason tooie_n_aspMain_mission_initial(uint8_t*, RspContext* context) {
    ++calls[0];
    require(std::equal(expected_dmem.begin(), expected_dmem.end(), dmem), "executor saw wrong DMEM");
    require(context->r3 == 0 && context->dma_mem_address == 0 && context->resume_address == 0,
            "fresh initial context expected");
    if (flow == Flow::finish) return RspExitReason::Broke;
    if (flow == Flow::unsupported) return RspExitReason::Unsupported;
    request_overlay(context, flow == Flow::both_overlays ? 0 : 1);
    if (flow == Flow::wrong_slot) context->dma_mem_address += 8;
    return RspExitReason::SwapOverlay;
}
RspExitReason tooie_n_aspMain_mission0(uint8_t*, RspContext* context) {
    ++calls[1];
    request_overlay(context, 1);
    return RspExitReason::SwapOverlay;
}
RspExitReason tooie_n_aspMain_mission1(uint8_t*, RspContext*) {
    ++calls[2];
    return RspExitReason::Broke;
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "usage: audio_rsp_public_test <decompressed game input>");
        const auto program = read_instructions(argv[1]);
        // A small guard area keeps an erroneous pre-DMA admission observable without
        // accessing host memory outside this fixture. The player's RDRAM bound stays 8 MiB.
        std::vector<uint8_t> memory(ram_size + 0x1000, 0x39);
        constexpr uint32_t code = 0x10000, moved_code = 0x24000;
        install(memory, code, program);
        install(memory, moved_code, program);
        OSTask task{};
        task.t.type = M_AUDTASK;
        task.t.ucode = code;
        task.t.ucode_size = 0x1000;
        task.t.ucode_data = ram_size - 0xF80;
        task.t.ucode_data_size = 0x800;
        task.t.ucode_boot = 0x7000;
        task.t.ucode_boot_size = 0xD0;
        task.t.data_ptr = 0x9000;
        task.t.data_size = 8;
        tooie::audio_rsp::configure([](const char* event, const nlohmann::json& data) {
            reported_sequence = data.at("task_sequence").get<uint64_t>();
            if (std::strcmp(event, "audio_rsp_failure") == 0) ++reports;
        }, [](const std::string& reason) { ++failures; failure_reason = reason; });
        recomp::rsp::set_callbacks(tooie::audio_rsp::callbacks());

        memory[code ^ 3u] ^= 1;
        exercise("wrong initial instructions on first task", memory, task, Flow::finish,
                 Outcome::failed_after_dma, {0, 0, 0}, "untranslated audio instructions");
        memory[code ^ 3u] ^= 1;
        exercise("initial instructions with data DMA ending at RDRAM end", memory, task, Flow::finish,
                 Outcome::complete, {1, 0, 0});
        memory[code ^ 3u] ^= 1;
        exercise("same-address instruction mutation after a successful task", memory, task, Flow::finish,
                 Outcome::failed_after_dma, {0, 0, 0}, "untranslated audio instructions");
        memory[code ^ 3u] ^= 1;
        auto changed = task;
        changed.t.ucode = 0x80000000u | moved_code;
        changed.t.flags = 0x40;
        changed.t.ucode_size = 1;
        changed.t.ucode_data_size = 1;
        changed.t.ucode_boot = 0xFFFFFFFFu;
        changed.t.ucode_boot_size = 0x12345;
        changed.t.ucode_data = 0x80005003u; // the public DMA rounds its source down
        for (uint32_t i = 0; i < 0xF80; ++i) memory[0x5000u + i] = uint8_t(i * 13u + 7u);
        exercise("relocated code; flags, declared sizes, boot and live data can change", memory, changed,
                 Flow::both_overlays, Outcome::complete, {1, 1, 1});

        memory[(code + image::overlay1_offset) ^ 3u] ^= 1;
        exercise("unused second overlay is not an admission condition", memory, task, Flow::finish,
                 Outcome::complete, {1, 0, 0});
        exercise("changed second overlay at its actual request", memory, task, Flow::second_overlay,
                 Outcome::failed_after_dma, {1, 0, 0}, "untranslated audio overlay instructions");
        memory[(code + image::overlay1_offset) ^ 3u] ^= 1;
        memory[(code + program.size()) ^ 3u] ^= 1;
        exercise("untranslated trailing bytes can change", memory, task, Flow::both_overlays,
                 Outcome::complete, {1, 1, 1});
        exercise("unsupported IMEM request", memory, task, Flow::wrong_slot,
                 Outcome::failed_after_dma, {1, 0, 0}, "did not exit with Broke");
        exercise("unsupported executor exit", memory, task, Flow::unsupported,
                 Outcome::failed_after_dma, {1, 0, 0}, "did not exit with Broke");

        changed = task;
        changed.t.type = M_GFXTASK;
        exercise("wrong task type", memory, changed, Flow::finish, Outcome::rejected_before_dma,
                 {0, 0, 0}, "unsupported RSP task type");
        changed = task;
        changed.t.ucode_data += 8;
        exercise("initial data DMA past RDRAM end", memory, changed, Flow::finish, Outcome::rejected_before_dma,
                 {0, 0, 0}, "initial DMEM DMA");
        changed = task;
        changed.t.data_ptr = ram_size - 8;
        changed.t.data_size = 16;
        exercise("command list crosses RDRAM end", memory, changed, Flow::finish, Outcome::rejected_before_dma,
                 {0, 0, 0}, "whole eight-byte commands");
        changed = task;
        changed.t.data_size = 7;
        exercise("partial audio command", memory, changed, Flow::finish, Outcome::rejected_before_dma,
                 {0, 0, 0}, "whole eight-byte commands");
        changed = task;
        changed.t.ucode = ram_size - image::initial_size;
        for (uint32_t i = 0; i < image::initial_size; ++i) memory[(changed.t.ucode + i) ^ 3u] = program[i];
        exercise("initial program fits but second overlay crosses RDRAM end", memory, changed,
                 Flow::second_overlay, Outcome::failed_after_dma, {1, 0, 0}, "overlay instruction DMA exceeds");
        changed.t.ucode += 8;
        exercise("initial instruction DMA past RDRAM end", memory, changed, Flow::finish,
                 Outcome::rejected_before_dma, {0, 0, 0}, "instruction DMA exceeds");
    } catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << '\n'; return 1; }
}
