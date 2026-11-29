// rom_read_word's native provider: a C RECOMP_FUNC definition in the same emitted form as the raw original
// (recomp.h), forwarding the unchanged rdram/ctx to the C++ ROM-PIO helper in adapters.cpp. Its original keeps its
// raw core1 row; which definition the link selects is measured, never assumed.
#include "adapters.h"
#ifdef BASELINE_ROM_PIO_BRIDGE
RECOMP_FUNC void rom_read_word(uint8_t* rdram, recomp_context* ctx) {
    baseline_rom_pio_read_word(rdram, ctx);
}
#endif
