// Two synchronous o32 imports. The gameplay owner passes only its public
// scalar sample. No player/component pointers or guest symbols are kept.
#include "recomp.h"
#include "main/details_sample.hpp"
#include <array>
#include <bit>

namespace details = baseline::host::details;

extern "C" void tooie_details_requested(uint8_t*, recomp_context* ctx) {
    ctx->r2 = (gpr)(int32_t)details::requested();
}

extern "C" void tooie_details_publish(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t generation = uint32_t(ctx->r4);
    if (!generation || generation != details::requested()) return;
    const uint32_t address = uint32_t(ctx->r5);
    if (!rdram || address < 0x80000000u || address > 0x81000000u - sizeof(TooiePlayerDetails) ||
            (address & 3u)) {
        details::publish(generation, nullptr);
        return;
    }
    std::array<uint32_t, sizeof(TooiePlayerDetails) / 4> words;
    for (size_t i = 0; i < words.size(); ++i)
        words[i] = uint32_t(MEM_W(0, (gpr)(int32_t)(address + uint32_t(i) * 4u)));
    const auto value = std::bit_cast<TooiePlayerDetails>(words);
    details::publish(generation, &value);
}
