// Tooie's translated audio program and its two IMEM overlays. The selected runtime
// copies the task and the initial data into DMEM; it does not execute a boot image.
#include "tooie_audio_rsp.hpp"
#include "platform_support.hpp"
#include "audio_identity.hpp"
#include <cstring>
#include <mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

RspExitReason tooie_n_aspMain_mission_initial(uint8_t*, RspContext*);
RspExitReason tooie_n_aspMain_mission0(uint8_t*, RspContext*);
RspExitReason tooie_n_aspMain_mission1(uint8_t*, RspContext*);

namespace tooie::audio_rsp {
namespace {
constexpr uint32_t rdram_size = 0x800000;
constexpr uint32_t initial_dmem_bytes = 0xF80;
std::mutex task_mutex;
Log logger;
Failure failure_handler;
uint64_t task_sequence = 0;
bool detailed_success_logging = true;
std::vector<uint8_t> initial_instructions;
std::vector<uint8_t> overlay1_instructions;

bool log_success_detail() noexcept {
    return detailed_success_logging || task_sequence == 1;
}
// Same 24-bit, eight-byte-aligned bus address as the selected RSP DMA implementation.
uint32_t dma_source(uint32_t address) {
    return address & 0x00FFFFF8u;
}
bool dma_fits(uint32_t address, uint32_t size) {
    const uint32_t physical = dma_source(address);
    return physical < rdram_size && size <= rdram_size - physical;
}

// Learn each translated image once from the user's RDRAM. Its generated hash is
// in guest byte order. Keep the verified copy in native RDRAM order for memcmp,
// so identical relocated code works and modifying code in place is detected.
bool matches_instructions(std::span<const uint8_t> source, const char* sha256,
                          std::vector<uint8_t>& verified) {
    if (verified.empty()) {
        std::vector<uint8_t> snapshot(source.begin(), source.end());
        std::vector<uint8_t> guest_order(snapshot.size());
        for (size_t i = 0; i < snapshot.size(); ++i) guest_order[i] = snapshot[i ^ 3u];
        if (platform::digest(guest_order, true) != sha256) return false;
        verified = std::move(snapshot);
        return true;
    }
    return source.size() == verified.size() && std::memcmp(source.data(), verified.data(), source.size()) == 0;
}
void log(const char* event, const nlohmann::json& data) {
    if (logger) logger(event, data);
}
bool fail(const std::string& reason) noexcept {
    try { log("audio_rsp_failure", {{"task_sequence", task_sequence}, {"reason", reason}}); } catch (...) {}
    try { if (failure_handler) failure_handler(reason); } catch (...) {}
    return false;
}
Recognition task_inputs(const OSTask* task) {
    if (!task) return {false, "null audio task"};
    const auto& t = task->t;
    if (t.type != M_AUDTASK) return {false, "unsupported RSP task type"};
    if (!dma_fits(t.ucode_data, initial_dmem_bytes)) return {false, "audio initial DMEM DMA exceeds RDRAM"};
    if (!t.data_size || (t.data_size & 7u) || !dma_fits(t.data_ptr, t.data_size))
        return {false, "audio command list needs whole eight-byte commands inside RDRAM"};
    if (!dma_fits(t.ucode, identity::initial_size)) return {false, "audio instruction DMA exceeds RDRAM"};
    return {true, {}};
}
Recognition initial_program(const uint8_t* rdram, uint32_t ucode) {
    if (!rdram) return {false, "null audio RDRAM"};
    if (!dma_fits(ucode, identity::initial_size)) return {false, "audio instruction DMA exceeds RDRAM"};
    std::span source(rdram + dma_source(ucode), identity::initial_size);
    if (!matches_instructions(source, identity::initial_sha256, initial_instructions))
        return {false, "untranslated audio instructions"};
    return {true, {}};
}
RspExitReason execute(uint8_t* rdram, uint32_t ucode) {
    RspContext context{};
    auto result = tooie_n_aspMain_mission_initial(rdram, &context);
    uint64_t swaps = 0;
    while (result == RspExitReason::SwapOverlay) {
        const uint32_t source = dma_source(context.dma_dram_address);
        const uint32_t offset = source - dma_source(ucode);
        const int overlay = overlay_index(context.dma_mem_address, offset, context.r3);
        ++swaps;
        if (log_success_detail()) {
            log("audio_rsp_overlay", {{"task_sequence", task_sequence}, {"ordinal", swaps},
                {"imem", context.dma_mem_address}, {"source_offset", offset},
                {"dma_length_register", context.r3}, {"permutation", overlay},
                {"resume_address", context.resume_address}, {"resume_delay", context.resume_delay}});
        }
        if (overlay < 0) return RspExitReason::Unsupported;
        if (overlay == 0) {
            // This DMA reloads the suffix of the initial instruction image.
            if (std::memcmp(rdram + source, initial_instructions.data() + identity::overlay0_offset,
                            identity::overlay0_size) != 0)
                throw std::runtime_error("untranslated audio overlay instructions");
            result = tooie_n_aspMain_mission0(rdram, &context);
        } else {
            if (!dma_fits(source, identity::overlay1_size))
                throw std::runtime_error("audio overlay instruction DMA exceeds RDRAM");
            if (!matches_instructions({rdram + source, identity::overlay1_size},
                                      identity::overlay1_sha256, overlay1_instructions))
                throw std::runtime_error("untranslated audio overlay instructions");
            result = tooie_n_aspMain_mission1(rdram, &context);
        }
    }
    return result;
}
RspExitReason run(uint8_t* rdram, uint32_t ucode) {
    std::lock_guard lock(task_mutex); // The selected runtime uses shared DMEM.
    try {
        OSTask task;
        std::memcpy(&task, dmem + 0xFC0, sizeof(task));
        if (uint32_t(task.t.ucode) != ucode)
            throw std::runtime_error("audio ucode differs from the loaded OSTask");
        const auto recognition = initial_program(rdram, ucode);
        if (!recognition.supported) throw std::runtime_error(recognition.reason);
        const auto& t = task.t;
        if (log_success_detail()) {
            log("audio_rsp_task", {{"task_sequence", task_sequence}, {"type", t.type}, {"flags", t.flags},
                {"ucode", t.ucode}, {"ucode_size", t.ucode_size}, {"ucode_data", t.ucode_data},
                {"ucode_data_size", t.ucode_data_size}, {"boot", t.ucode_boot},
                {"data_ptr", t.data_ptr}, {"data_size", t.data_size}});
        }
        const auto result = execute(rdram, ucode);
        if (log_success_detail()) {
            log("audio_rsp_exit", {{"task_sequence", task_sequence}, {"exit_reason", static_cast<int>(result)},
                {"broke", result == RspExitReason::Broke}});
        }
        if (result != RspExitReason::Broke)
            throw std::runtime_error("Tooie audio RSP did not exit with Broke");
        return result;
    } catch (const std::exception& e) {
        fail(e.what());
        throw;
    } catch (...) {
        fail("unknown exception in Tooie audio RSP");
        throw;
    }
}
RspUcodeFunc* get_rsp_microcode(const OSTask* task) {
    std::lock_guard lock(task_mutex);
    ++task_sequence;
    try {
        const auto recognition = task_inputs(task);
        if (!recognition.supported) {
            fail(recognition.reason);
            return nullptr;
        }
        return run;
    } catch (const std::exception& e) {
        fail(e.what());
        return nullptr;
    } catch (...) {
        fail("unknown exception in Tooie audio RSP");
        return nullptr;
    }
}
}
Recognition recognize_task(const uint8_t* rdram, const OSTask* task) {
    std::lock_guard lock(task_mutex);
    const auto inputs = task_inputs(task);
    if (!inputs.supported) return inputs;
    return initial_program(rdram, task->t.ucode);
}
int overlay_index(uint32_t imem, uint32_t offset, uint32_t length) noexcept {
    if (imem != identity::overlay_imem) return -1;
    if (offset == identity::overlay0_offset && length == identity::overlay0_size - 1u) return 0;
    if (offset == identity::overlay1_offset && length == identity::overlay1_size - 1u) return 1;
    return -1;
}
void configure(Log log_callback, Failure failure_callback, bool detailed_logging) {
    std::lock_guard lock(task_mutex);
    logger = std::move(log_callback);
    failure_handler = std::move(failure_callback);
    task_sequence = 0;
    detailed_success_logging = detailed_logging;
    initial_instructions.clear();
    overlay1_instructions.clear();
}
recomp::rsp::callbacks_t callbacks() { return {get_rsp_microcode}; }
}
