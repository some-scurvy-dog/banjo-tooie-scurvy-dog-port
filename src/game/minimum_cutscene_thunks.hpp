#pragma once
// Mechanical o32 ABI only. The typed guest helper owns all command dispatch.
extern "C" void tooie_baseline_cutscene_command(uint8_t*,recomp_context*);
// The complete guest command and intro-ticker providers call these helpers directly.
extern "C" void tooie_baseline_cutscene_ticker_claim(uint8_t*,recomp_context*);
extern "C" void tooie_baseline_cutscene_ticker_retire(uint8_t*,recomp_context*);
extern "C" void tooie_baseline_presentation_settings(uint8_t*,recomp_context* ctx) {
    ctx->r2=(gpr)(int32_t)baseline::host::render::settings_word();
}
extern "C" void tooie_baseline_presentation_publish(uint8_t*,recomp_context* ctx) {
    baseline::host::render::publish_guest(uint32_t(ctx->r4),uint32_t(ctx->r5));
}
extern "C" void tooie_baseline_quiet_talon_trot(uint8_t*,recomp_context* ctx) {
    ctx->r2=(gpr)(int32_t)baseline::host::requested_quiet_talon_trot();
}
extern "C" void tooie_baseline_trot_toggle(uint8_t*,recomp_context* ctx) {
    ctx->r2=(gpr)(int32_t)baseline::host::requested_talon_trot_toggle();
}
extern "C" void tooie_baseline_music_volume(uint8_t*,recomp_context* ctx) {
    ctx->r2=(gpr)(int32_t)baseline::host::requested_music_volume();
}
