#pragma once
#include "librecomp/rsp.hpp"
#include "json/json.hpp"
#include <functional>
#include <string>

namespace tooie::audio_rsp {
using Log = std::function<void(const char*, const nlohmann::json&)>;
using Failure = std::function<void(const std::string&)>;
struct Recognition {
    bool supported;
    std::string reason;
};
// Checks the initial translated instruction image and the actual DMA spans.
// Overlay instructions are checked when requested. RDRAM uses the runtime's word-swapped layout.
Recognition recognize_task(const uint8_t* rdram, const OSTask* task);
// A pure description of the two translated IMEM permutations; -1 rejects an
// unsupported destination/source/DMA length. Does not execute a microcode task.
int overlay_index(uint32_t imem, uint32_t source_offset, uint32_t dma_length) noexcept;
// Configure while runtime workers are stopped. Failure reports never post guest
// events. Invalid DMA inputs are rejected before the stock data copy.
void configure(Log log, Failure failure = {}, bool detailed_success_logging = true);
recomp::rsp::callbacks_t callbacks();
}
