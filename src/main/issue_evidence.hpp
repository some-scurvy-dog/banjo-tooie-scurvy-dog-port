#pragma once
// Retrospective, numeric diagnostics only. Producers retain no guest memory.
#include <array>
#include "menu_witness.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
// RT64 player correspondence row types and sink (no RT64 dependency).
#include "rt64_matrix_trace.hpp"

namespace baseline::issue_evidence {
struct FrameRecord {
    // Guest producer validity: Layout confirms its state; Frame confirms the active construction owner.
    enum Valid : uint32_t { Layout=1, Frame=2 };
    uint64_t sequence{}, time_us{};
    uint32_t phase{}, epoch{}, map{}, pool_index{}, view{}, camera{}, projection{},
        camera_active{}, camera_latch{}, bridge_poisoned{}, control_slot{};
    int32_t requested_period{}, measured_period{}, live_period{};
    uint32_t valid{};
    // Schema 2. Layout covers the bridge words. Without its bit a word serializes as null, never zero.
    uint32_t bridge_next_block{};
    // Optional shadow_pending words, read only at an authenticated End: the frame's final
    // state after its draws, never a per-draw event list. Not part of `valid`.
    uint32_t shadow_valid{}, shadow_source_pc{}, shadow_seen_epoch{}, shadow_id{}, shadow_group{},
        shadow_composite{}, shadow_mode_open{}, shadow_fault{};
    std::array<uint32_t,4> shadow_args{};
    // Guest-supplied menu values from the public frame report, never native event history.
    tooie_menu_witness::Snapshot menu{};
    uint32_t shadow_branch_valid{}, shadow_branch_frame{}, shadow_cuts{}, shadow_declined{};
};
struct HostRecord {
    uint64_t sequence{}, time_us{};
    int32_t width{}, height{}, wide{}, aspect{}, cutscene_aspect{}, resolution{}, output_rate{},
        manual_hz{}, vsync{}, texture_filter{}, output_filter{};
    uint32_t published_aspect{}, guest_publication{}, buttons{}, flags{};
    int32_t stick_x{}, stick_y{}; // Q15 mapped action axes; enums above are player preferences.
};
struct GraphicsRecord {
    // Graphics configuration enums are actual RT64 values, unlike HostRecord preferences.
    enum Kind : uint32_t { ParseBegin=1, ParseEnd=2, ScreenBegin=3, ScreenEnd=4,
        DummyBegin=5, DummyEnd=6, ConfigApplied=7 };
    uint64_t sequence{}, time_us{};
    uint32_t kind{}, task_sequence{}, data_ptr{}, data_size{}, swap_chain_rate{};
    int32_t resolution{}, output_rate{}, manual_hz{}, texture_filter{}, output_filter{};
};
struct PublicationRecord {
    uint64_t sequence{}, time_us{};
    uint32_t generation{}, flags{};
};
// RT64 CPU-side correspondence (legacy Player names; players plus actor/menu root supplement) (rt64_matrix_trace.hpp), recorded per presentation on the
// RT64 thread. Not guest-emitted state, not GPU or pixel output; joins guest rings by time only.
struct PlayerTransformRecord {
    uint64_t sequence{}, time_us{};
    RT64::TooiePlayerTransform row{};
};
struct PlayerProjectionRecord {
    uint64_t sequence{}, time_us{};
    RT64::TooiePlayerProjection row{};
};
inline constexpr uint64_t window_us = 10000000;
inline constexpr size_t frame_capacity=1024, host_capacity=1024,
    graphics_capacity=2048, publication_capacity=256;
// Shared unchanged ring: player transforms plus up to64 supplemental roots per presentation.
// Extra roots shorten retained wall time; the cap remains32768 records.
inline constexpr size_t player_transform_capacity=32768, player_projection_capacity=4096;
// The existing domains (written first, formerly 8 MiB) plus both saturated player domains.
inline constexpr size_t report_max_bytes=64*1024*1024;
inline constexpr size_t summary_max_bytes=64*1024;
inline constexpr unsigned report_limit=32;
struct Completion {
    unsigned marker{};
    bool success{};
    std::string filename; // Basename only, including on failure.
    std::string error;    // Fixed code, never an exception message or path.
    uint64_t bytes{};
};
void record(FrameRecord) noexcept;
void record(HostRecord) noexcept;
void record(GraphicsRecord) noexcept;
void record(PublicationRecord) noexcept;
// Last swap-chain observation only. The render thread owns the swap chain.
void observe_vsync(bool enabled, bool pending) noexcept;
// RT64::TooiePlayerSink: one call per presentation with that presentation's rows.
void record_player(const RT64::TooiePlayerTransform* rows, size_t row_count,
    const RT64::TooiePlayerProjection* projections, size_t projection_count) noexcept;
// Main/SDL serializes lifecycle and capture calls. stop drains the one accepted
// job before its acquired log root is released. A pending completion holds busy.
void start(const std::filesystem::path& log_root, const std::string& version, bool qa_detail=false) noexcept;
// QA arms before renderer setup. The normal launcher may opt in once at Play.
void enable_detail() noexcept;
bool detailed() noexcept;
std::optional<std::string> report_folder_url();
void stop() noexcept;
bool capture(unsigned marker) noexcept;
std::optional<Completion> poll();
} // namespace baseline::issue_evidence
