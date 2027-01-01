#include "issue_evidence.hpp"
#include "platform_support.hpp"
#include "../../patches/silo/bk_pipeline.h"
#include <json/json.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <ctime>
#include <memory>
#include <map>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace baseline::issue_evidence {
namespace detail {
using Json = nlohmann::json;
// The one steady microsecond clock of every ring, run identity and export (the retired audio ring's clock base).
inline uint64_t steady_us() noexcept {
    return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
inline bool invalid(const FrameRecord& record) {
    constexpr uint32_t required=FrameRecord::Layout|FrameRecord::Frame;
    return (record.valid&required)!=required;
}
inline bool invalid(const HostRecord&) { return false; }
inline bool invalid(const GraphicsRecord& record) { return record.kind<1 || record.kind>7; }
inline bool invalid(const PublicationRecord&) { return false; }
// Player rows carry explicit absent-field flags instead of an invalid state.
inline bool invalid(const PlayerTransformRecord&) { return false; }
inline bool invalid(const PlayerProjectionRecord&) { return false; }

template<class Record> struct Snapshot {
    uint64_t end_us{}, written{}, overwritten{}, invalid_total{}, record_failures{};
    bool truncated{};
    std::vector<Record> events;
};
// Each producer ring owns exactly one mutex. Copying one ring never locks another.
template<class Record, size_t Capacity> class Ring {
    std::mutex mutex;
    std::array<Record,Capacity> events{};
    uint64_t written{}, last_overwritten_us{}, invalid_total{};
    std::atomic<uint64_t> record_failures{};
public:
    void record(Record record, uint64_t time_us=0) noexcept {
        try {
            std::lock_guard guard(mutex);
            if (written>=Capacity) last_overwritten_us=events[written%Capacity].time_us;
            record.sequence=++written;
            record.time_us=time_us ? time_us : steady_us();
            invalid_total+=invalid(record);
            events[(written-1)%Capacity]=record;
        } catch (...) { ++record_failures; }
    }
    Snapshot<Record> snapshot(uint64_t end_us=0) {
        Snapshot<Record> result{};
        result.events.reserve(Capacity); // Allocation does not hold the producer lock.
        std::lock_guard guard(mutex);
        if (!end_us) end_us=steady_us();
        result.end_us=end_us;
        result.written=written;
        result.overwritten=written>Capacity ? written-Capacity : 0;
        result.invalid_total=invalid_total;
        result.record_failures=record_failures.load();
        result.truncated=result.overwritten && (last_overwritten_us>end_us ||
            end_us-last_overwritten_us<=window_us);
        for (uint64_t i=result.overwritten; i<written; ++i) {
            const auto& record=events[i%Capacity];
            if (record.time_us<=end_us && end_us-record.time_us<=window_us)
                result.events.push_back(record);
        }
        return result;
    }
};
using FrameRing=Ring<FrameRecord,frame_capacity>;
using HostRing=Ring<HostRecord,host_capacity>;
using GraphicsRing=Ring<GraphicsRecord,graphics_capacity>;
using PublicationRing=Ring<PublicationRecord,publication_capacity>;
constexpr size_t ring_bytes=sizeof(FrameRing)+sizeof(HostRing)+
    sizeof(GraphicsRing)+sizeof(PublicationRing);
static_assert(ring_bytes<=3*1024*1024, "Issue evidence rings exceed the agreed memory cap");
FrameRing frames;
HostRing hosts;
GraphicsRing graphics;
PublicationRing publications;
// New player domains have their own memory cap; the existing rings keep theirs.
using PlayerTransformRing=Ring<PlayerTransformRecord,player_transform_capacity>;
using PlayerProjectionRing=Ring<PlayerProjectionRecord,player_projection_capacity>;
constexpr size_t player_ring_bytes=sizeof(PlayerTransformRing)+sizeof(PlayerProjectionRing);
// One f32 witness adds 8 bytes after alignment per transform row: 256 KiB for the unchanged 32768-row ring.
static_assert(player_ring_bytes<=12*1024*1024+256*1024, "Player rows exceed their bounded witness memory cap");
PlayerTransformRing player_transforms;
PlayerProjectionRing player_projections;
std::atomic<int> last_vsync{-1};

struct Job {
    unsigned marker{}, ordinal{};
    bool detailed{};
    int vsync{-1};
    uint64_t trigger_us{};
    std::string utc;
    Snapshot<FrameRecord> frames;
    Snapshot<HostRecord> hosts;
    Snapshot<GraphicsRecord> graphics;
    Snapshot<PublicationRecord> publications;
    Snapshot<PlayerTransformRecord> player_transforms;
    Snapshot<PlayerProjectionRecord> player_projections;
};
struct State {
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::filesystem::path root;
    std::string version, run;
    bool started{}, stopping{}, busy{};
    unsigned reports{};
    std::unique_ptr<Job> pending;
    std::optional<Completion> completion;
};
State state;

std::string utc_now() {
    const auto now=std::chrono::system_clock::now();
    const auto seconds=std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
#ifdef _WIN32
    if (gmtime_s(&utc,&seconds)!=0) return "unavailable";
#else
    if (!gmtime_r(&seconds,&utc)) return "unavailable";
#endif
    char text[32]{};
    if (!std::strftime(text,sizeof(text),"%Y-%m-%dT%H:%M:%SZ",&utc)) return "unavailable";
    return text;
}
std::string safe_version(const std::string& version) {
    if (version.empty() || version.size()>96) return "unavailable";
    for (unsigned char c:version) {
        if (!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') ||
              c=='.' || c=='_' || c=='-' || c=='+')) return "unavailable";
    }
    return version;
}
// No error string from a filesystem/platform exception is ever exported.
FILE* open_exclusive(const std::filesystem::path& path, bool* created=nullptr) noexcept {
    if (created) *created=false;
#ifdef _WIN32
    int descriptor=-1;
    if (_wsopen_s(&descriptor,path.c_str(),_O_CREAT|_O_EXCL|_O_WRONLY|_O_BINARY,
        _SH_DENYRW,_S_IREAD|_S_IWRITE)!=0) return nullptr;
    if (created) *created=true;
    FILE* file=_wfdopen(descriptor,L"wb");
    if (!file) _close(descriptor);
#else
    const int descriptor=::open(path.c_str(),O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC,0600);
    if (descriptor<0) return nullptr;
    if (created) *created=true;
    FILE* file=fdopen(descriptor,"wb");
    if (!file) ::close(descriptor);
#endif
    return file;
}
class BoundedWriter {
    FILE* file;
    size_t limit;
public:
    uint64_t bytes{};
    const char* error="";
    explicit BoundedWriter(FILE* file, size_t limit=report_max_bytes):file(file),limit(limit) {}
    bool append(const Json& value) {
        if (*error) return false;
        std::string line=value.dump();
        line+='\n';
        // Normal rows cannot spend the footer reserve or partially enter the report.
        const auto row_limit=limit>256 ? limit-256 : 0;
        if (line.size()>row_limit || bytes>row_limit-line.size()) { error="byte_cap"; return false; }
        const auto written=std::fwrite(line.data(),1,line.size(),file);
        bytes+=written;
        if (written!=line.size()) { error="file_write"; return false; }
        return true;
    }
    bool finish(bool success, const char* failure) {
        // Fixed codes only. Even allocation failure can append this footer without allocating.
        char line[192];
        const auto length=std::snprintf(line,sizeof(line),
            "{\"type\":\"completion\",\"complete\":%s,\"error\":\"%s\"}\n",success ? "true" : "false",failure);
        if (length<0 || size_t(length)>=sizeof(line) || size_t(length)>limit || bytes>limit-size_t(length)) {
            error="byte_cap"; return false;
        }
        const auto written=std::fwrite(line,1,size_t(length),file);
        bytes+=written;
        if (written!=size_t(length)) { error="file_write"; return false; }
        return true;
    }
};

template<class Record> Json header(const char* type, const Record& r) {
    return Json{{"type",type},{"sequence",r.sequence},{"time_us",r.time_us}};
}
// menu_admission version 1 was written by the retired native hook observer. Version 2 keeps every key so
// readers of historical files see the same names; each value is null with the retirement reason.
constexpr const char* retired_menu_fields[]={"counts","bk_frame","owner","gfx","box","slot","role","id",
    "resource","token","live_slots","active_valid","gate","model_box","model_gfx","dialog_gfx",
    "group_delta","root_delta","graph_group_delta","init_owner","free_owner","registered"};
Json retired_menu_admission() {
    Json j{{"version",2},{"reason","native_hook_observer_retired"}};
    for (const char* name:retired_menu_fields) j[name]=nullptr;
    return j;
}
Json menu_sample_phase(uint32_t phase) {
    if (phase==1) return Json("begin");
    if (phase==2) return Json("end");
    return Json(nullptr);
}
// The guest menu state as read once at this frame row's sample: availability, compiled identity, phase and,
// only when observed, the copied words. Observed zero stays zero; unavailable words are null.
Json menu_guest_state(const tooie_menu_witness::Snapshot& s) {
    const bool selected=s.selected!=0;
    const bool observed=selected && s.availability==tooie_menu_witness::Observed;
    const char* availability="unavailable";
    if (observed) availability="observed";
    else if (s.availability==tooie_menu_witness::NotSelected) availability="not_selected";
    const auto identity=[&](uint32_t value) { return selected ? Json(value) : Json(nullptr); };
    Json j{{"version",1},{"kind","read_only_sample_not_event_history"},
        {"source",selected ? Json("guest_tooie_menu_state") : Json(nullptr)},
        {"availability",availability},{"layout_version",identity(s.layout_version)},
        {"state_address",identity(s.state_address)},{"state_bytes",identity(s.state_bytes)},
        {"sample_phase",menu_sample_phase(s.sample_phase)},
        {"raw_frame",nullptr},{"slots",nullptr},{"active_context",nullptr}};
    if (!observed) return j;
    Json slots=Json::array();
    for (const auto& slot:s.slots) {
        slots.push_back(Json{{"owner",slot.owner},{"frame",slot.frame},{"draws",slot.draws},
            {"fresh",slot.fresh},{"emitted",slot.emitted}});
    }
    const auto& a=s.active;
    j["raw_frame"]=s.raw_frame;
    j["slots"]=std::move(slots);
    j["active_context"]=Json{{"valid",a.valid},{"slot",a.slot},{"owner",a.owner},{"gfx",a.gfx},
        {"invocation",a.invocation},{"box",a.box},{"role",a.role},{"cut",a.cut}};
    return j;
}
Json row(const FrameRecord& r) {
    auto j=header("frame",r);
    // Schema 2: an unauthenticated source is null, never a zero allocator cursor.
    const bool layout=(r.valid&FrameRecord::Layout)!=0;
    const auto known=[](bool valid,uint32_t value) { return valid ? Json(value) : Json(nullptr); };
    j.update(Json{{"phase",r.phase},{"epoch",r.epoch},{"map",r.map},{"pool_index",r.pool_index},
        {"view",r.view},{"camera",r.camera},{"projection",r.projection},{"camera_active",r.camera_active},
        {"camera_latch",r.camera_latch},{"bridge_poisoned",r.bridge_poisoned},{"control_slot",r.control_slot},
        {"requested_period",r.requested_period},{"measured_period",r.measured_period},
        {"live_period",r.live_period},{"valid",r.valid}});
    j["bridge_next_block"]=known(layout,r.bridge_next_block);
    // Version 2: the native hook observer is retired; every version-1 field is null, never a fake zero.
    j["menu_admission"]=retired_menu_admission();
    // Separate read-only guest state sample; it is not event or last-call history.
    j["menu_guest_state"]=menu_guest_state(r.menu);
    if(r.shadow_branch_valid)
        j["shadow_branch"]=Json{{"bk_frame",r.shadow_branch_frame},{"cuts",r.shadow_cuts},{"declined",r.shadow_declined}};
    // Optional, schema-2 compatible: present only on an authenticated End sample.
    if (r.shadow_valid)
        j["shadow"]=Json{{"source_pc",r.shadow_source_pc},{"seen_epoch",r.shadow_seen_epoch},
            {"id",r.shadow_id},{"group",r.shadow_group},{"composite",r.shadow_composite},
            {"mode_open",r.shadow_mode_open},{"fault",r.shadow_fault},{"args",r.shadow_args}};
    return j;
}
Json row(const HostRecord& r) {
    auto j=header("host",r);
    j.update(Json{{"width",r.width},{"height",r.height},{"wide",r.wide},{"aspect",r.aspect},
        {"cutscene_aspect",r.cutscene_aspect},{"resolution",r.resolution},{"output_rate",r.output_rate},
        {"manual_hz",r.manual_hz},{"vsync",r.vsync},{"texture_filter",r.texture_filter},
        {"output_filter",r.output_filter},{"published_aspect",r.published_aspect},
        {"guest_publication",r.guest_publication},{"buttons",r.buttons},{"flags",r.flags},
        {"stick_x",r.stick_x},{"stick_y",r.stick_y}});
    return j;
}
Json row(const GraphicsRecord& r) {
    auto j=header("graphics",r);
    j.update(Json{{"kind",r.kind},{"task_sequence",r.task_sequence},{"data_ptr",r.data_ptr},
        {"data_size",r.data_size},{"swap_chain_rate",r.swap_chain_rate},{"resolution",r.resolution},
        {"output_rate",r.output_rate},{"manual_hz",r.manual_hz},
        {"texture_filter",r.texture_filter},{"output_filter",r.output_filter}});
    return j;
}
Json row(const PublicationRecord& r) {
    auto j=header("publication",r);
    j.update(Json{{"generation",r.generation},{"flags",r.flags}});
    return j;
}
// Player rows: f32 matrix words as 16 space-separated hex words (row-major), exact including NaN.
std::string hex16(const uint32_t (&words)[16]) {
    std::string text;
    text.reserve(16*9);
    char word[9];
    for (int i=0; i<16; ++i) {
        std::snprintf(word,sizeof(word),"%08x",words[i]);
        if (i) text+=' ';
        text+=word;
    }
    return text;
}
// BK ID arithmetic only (bk_pipeline.h), decoded as the guest reader does; never a bone identity.
Json player_label(uint32_t id) {
    uint32_t slot=0, relative=0;
    if (id>=TOOIE_BK_PLAYER_ID_START && id<TOOIE_BK_PLAYER_ID_END) relative=id-TOOIE_BK_PLAYER_ID_START;
    else if (id>=TOOIE_BK_PLAYER_SLOT_ID_START && id<TOOIE_BK_PLAYER_SLOT_ID_END) {
        slot=1+(id-TOOIE_BK_PLAYER_SLOT_ID_START)/TOOIE_BK_PLAYER_SLOT_STRIDE;
        relative=(id-TOOIE_BK_PLAYER_SLOT_ID_START)%TOOIE_BK_PLAYER_SLOT_STRIDE;
    }
    else return nullptr;
    return Json{{"roster_slot",slot},{"attachment",relative/TOOIE_BK_OWNER_STRIDE},
        {"sample",relative%TOOIE_BK_OWNER_STRIDE/TOOIE_BK_TRANSFORM_ID_COUNT},
        {"offset",relative%TOOIE_BK_TRANSFORM_ID_COUNT}};
}
Json row(const PlayerTransformRecord& record) {
    using Row=RT64::TooiePlayerTransform;
    const auto& r=record.row;
    const auto has=[&](uint32_t bit) { return (r.flags&bit)!=0; };
    auto j=header("player_transform",record);
    j.update(Json{{"presentation",r.presentation},{"flags",r.flags},
        {"workload",Json{{"slot",r.workload_slot},{"id",r.workload_id}}},
        {"prior_workload",Json{{"recorded_slot",has(Row::OwnerMapped) ? Json(r.previous_slot) : Json(nullptr)},
            {"valid",has(Row::PriorSlotValid)},
            {"id",has(Row::PriorSlotValid) ? Json(r.previous_workload_id) : Json(nullptr)}}},
        {"weight",r.weight},{"previous_weight",r.previous_weight},
        {"index",r.index},{"group_id",r.group_id},{"label",player_label(r.group_id)},
        {"representative",has(Row::Representative)},{"auto_ortho",has(Row::AutoOrtho)},
        {"unrooted_ortho",has(Row::UnrootedOrtho)},{"vertex_skip",has(Row::VertexSkip)},
        {"vertex_delta",has(Row::VertexMeasured) && r.vertex_delta >= 0.0f && std::isfinite(r.vertex_delta) ? Json(r.vertex_delta) : Json(nullptr)},
        {"vertex_delta_nonfinite",has(Row::VertexMeasured) && !std::isfinite(r.vertex_delta)},
        {"group_matrix_count",has(Row::Representative) || has(Row::AutoOrtho) ? Json(r.group_matrix_count) : Json(nullptr)},
        {"vertices",r.vertices},{"physical",r.physical},{"mapped",has(Row::Mapped)},
        {"previous_index",has(Row::Mapped) ? Json(r.previous_index) : Json(nullptr)},
        {"prior_index_valid",has(Row::PriorIndexValid)},
        {"previous_group_id",has(Row::PriorIndexValid) ? Json(r.previous_group_id) : Json(nullptr)},
        {"previous_vertices",has(Row::PriorIndexValid) ? Json(r.previous_vertices) : Json(nullptr)},
        {"projection",has(Row::ProjectionKnown) ? Json(r.projection) : Json(nullptr)},
        {"raw",hex16(r.raw)},
        {"prior",has(Row::PriorIndexValid) ? Json(hex16(r.prior)) : Json(nullptr)},
        {"interpolated",has(Row::Interpolated) ? Json(hex16(r.interpolated)) : Json(nullptr)}});
    if(r.transition_source.flags & RT64::TooieTransitionSourceDraw::Observed) {
        const auto& o=r.transition_source;using O=RT64::TooieTransitionSourceDraw;
        j["transition_source_draw"]=Json{{"flags",o.flags},{"calls",o.calls},{"triangles",o.triangles},
            {"pose","current_raw_world"},{"projection",(o.flags&O::ProcessedProjection)?"processed":"raw"},
            {"source_scissor_first_q4",(o.flags&O::Source)?Json(o.scissor):Json(nullptr)},
            {"source_viewport_first_q4",(o.flags&O::Source)?Json(o.viewport):Json(nullptr)},
            {"current_pose_rsp_ndc_xy",(o.flags&O::Bounds)?Json(o.ndc):Json(nullptr)}};
    }
    return j;
}
Json row(const PlayerProjectionRecord& record) {
    using Row=RT64::TooiePlayerProjection;
    const auto& r=record.row;
    const auto has=[&](uint32_t bit) { return (r.flags&bit)!=0; };
    auto j=header("player_projection",record);
    j.update(Json{{"presentation",r.presentation},{"flags",r.flags},
        {"workload",Json{{"slot",r.workload_slot},{"id",r.workload_id}}},
        {"prior_workload",Json{{"recorded_slot",has(Row::OwnerMapped) ? Json(r.previous_slot) : Json(nullptr)},
            {"valid",has(Row::PriorSlotValid)},
            {"id",has(Row::PriorSlotValid) ? Json(r.previous_workload_id) : Json(nullptr)}}},
        {"weight",r.weight},
        {"index",r.index},{"group_id",has(Row::GroupKnown) ? Json(r.group_id) : Json(nullptr)},
        {"mapped",has(Row::Mapped)},
        {"previous_index",has(Row::Mapped) ? Json(r.previous_index) : Json(nullptr)},
        {"previous_group_id",has(Row::PriorIndexValid) ? Json(r.previous_group_id) : Json(nullptr)},
        {"raw",hex16(r.raw)},
        {"prior",has(Row::PriorIndexValid) ? Json(hex16(r.prior)) : Json(nullptr)},
        {"final",has(Row::Final) ? Json(hex16(r.final)) : Json(nullptr)}});
    // Warp-UI witness: one RT64 orthographic scene's representative projection.
    if (has(Row::OrthoScene))
        j["ortho_scene"]=Json{{"scene",r.scene&0xFFFFu},{"representative_position",r.scene>>16},
            {"projections",r.scene_projections},{"scenes",r.scene_counts&0xFFFFu},
            {"previous_scenes",r.scene_counts>>16},{"census",has(Row::SceneCensus)},
            {"truncated_after",has(Row::SceneTruncated)},{"cross_workload",has(Row::SceneCrossWorkload)},
            {"paired",has(Row::PairKnown) ? Json{
                {"previous_scene",r.paired_scene==UINT32_MAX ? Json(nullptr) : Json(r.paired_scene)},
                {"first_group_id",r.paired_scene==UINT32_MAX ? Json(nullptr) : Json(r.paired_group_id)}} : Json(nullptr)}};
    return j;
}
template<class Record> bool write_domain(BoundedWriter& writer, const char* name,
    const Snapshot<Record>& snapshot, size_t capacity, const char* validity) {
    uint64_t invalid_retained=0;
    for (const auto& event:snapshot.events) invalid_retained+=invalid(event);
    const auto first=snapshot.events.empty() ? 0 : snapshot.events.front().time_us;
    const auto last=snapshot.events.empty() ? 0 : snapshot.events.back().time_us;
    if (!writer.append(Json{{"type","domain"},{"domain",name},{"capacity",capacity},
        {"observed_total",snapshot.written},{"invalid_total",snapshot.invalid_total},
        {"invalid_retained",invalid_retained},{"validity",validity},
        {"record_failures",snapshot.record_failures},
        {"overwritten_total",snapshot.overwritten},{"capacity_truncated",snapshot.truncated},
        {"window_us",window_us},{"end_us",snapshot.end_us},{"first_us",first},{"last_us",last},
        {"retained",snapshot.events.size()},{"retained_span_us",last-first}})) return false;
    for (const auto& event:snapshot.events) if (!writer.append(row(event))) return false;
    return true;
}
Json coverage() {
    return Json{{"type","coverage"},
        {"unavailable",{"full_bone_pose","per_helper_admission","collision","surface_texture_selection",
            "all_camera_views","ui_draw_internals","rt64_present_timing","bk_per_root_cpu_provenance"}},
        {"limits",{"independent_domain_snapshots_not_atomic",
            "input_is_mapped_sdl_actions_not_guest_consumption","graphics_times_are_cpu_callbacks",
            "no_footer_or_incomplete_footer_means_incomplete","empty_domain_is_no_observation",
            "next_block_is_allocator_cursor_not_live_identity_count",
            "shadow_is_authenticated_frame_end_state_not_per_draw_events",
            "shadow_source_pc_is_last_callsite_in_frame_zero_none",
            "shadow_args_persist_until_the_next_rectangle_call",
            "shadow_branch_cuts_and_declined_are_session_cumulative_not_per_root_reasons",
            "menu_admission_version2_native_hook_observer_retired_every_version1_field_null_not_zero",
            "menu_event_counts_last_call_values_and_refusal_attribution_unavailable_after_native_observer_retirement",
            "menu_text_event_history_retired_no_text_event_tracing_or_inference",
            "menu_guest_state_is_read_only_sample_at_this_frame_row_phase_not_event_or_last_call_history",
            "menu_guest_state_requires_selected_layout_version_extent_range_and_bk_magic_layout_else_unavailable_null",
            "menu_guest_state_active_context_is_lexical_context_at_sample_not_last_option_call",
            "menu_guest_state_source_is_compiled_layout_version_and_address_not_content_digest",
            "menu_guest_state_slots_and_context_are_port_state_not_original_game_layout",
            "player_rows_are_rt64_cpu_draw_data_and_frame_map_after_processing_not_gpu_or_pixels",
            "player_rows_recorded_only_when_matrix_trace_selected_windows_dev_preset",
            "player_rows_join_guest_rings_by_time_only_no_guest_task_or_bk_frame_join",
            "player_presentation_is_hook_call_ordinal_joining_player_transform_and_projection_rows",
            "legacy_player_transform_and_projection_names_include_supplemental_owned_roots",
            "players_collected_first_all_workloads_then_at_most64_actor_or_menu_model_roots",
            "shared_presentation_cap1024_transform_ring32768_projection_cap8_unchanged",
            "supplemental_roots_use_remaining_capacity_and_shorten_ring_time_retention",
            "actor_supplement_domain50000000_90000000_root_low8_zero_bones_excluded",
            "menu_supplement_proposed_domain30000000_30060000_model_and_sprite256_blocks_root_only",
            "transition_supplement_domain30060000_30060500_all_five256_blocks_root_only_shared64_cap",
            "untagged_id0_excluded_shadow_roots_in_shared_supplement_no_pointer_to_object_inference",
            "root_id_ordinal0_can_repeat_for_list_identity_matrix_keep_workload_and_index",
            "root_group_id_correlates_with_time_not_unique_matrix_or_exact_guest_frame",
            "player_label_is_only_for_player_id_arithmetic_not_actor_or_menu_or_bone_identity",
            "player_projection_is_first_owned_vertex_in_allocation_range_mixed_and_incomplete_flagged",
            "player_vertices_is_allocation_range_count_not_exact_drawn_count_zero_may_be_unavailable",
            "player_projection_rows_include_other_valid_owned_projections_in_that_range",
            "player_processed_flags_distinguish_raw_path_from_missing_processed_output",
            "player_rows_per_presentation_1024_projections_8_truncation_flagged",
            "player_prior_and_interpolated_absent_unless_flagged",
            "ortho_scene_rows_follow_player_projections_own_cap16_per_presentation_truncated_after_flagged",
            "ortho_scene_census_is_first_presentation_with_a_new_first_rt64_workload_id_not_bk_frame",
            "ortho_scene_census_lists_every_scene_in_order_other_presentations_only_interpolating_auto_scenes",
            "ortho_scene_representative_is_first_projection_mapped_in_its_own_workload_map_else_first",
            "ortho_scene_prior_is_the_index_rt64_processing_reads_in_the_recorded_prior_workload",
            "ortho_scene_pairing_recomputed_from_rt64_matchscenes_inputs_up_to32x32_absent_means_not_claimed",
            "auto_ortho_rows_are_census_only_own_cap8_after_player_rows_truncated_after_flagged",
            "auto_ortho_includes_auto_ignore_and_explicit_nonroot_nonplayer_parts_on_orthographic_scene_projections",
            "auto_ortho_rank_is_max_translation_and_modelspace_vertex_delta_nonfinite_first_unmapped_last_draw_order_ties",
            "auto_ortho_group_matrix_count_is_eligible_transforms_in_that_workload"}},
        {"shadow_semantics",{{"source_local",0x800A6CF0u},{"source_fallback",0x800A6D60u},
            {"admitted_this_frame","seen_epoch_equals_epoch"},{"fullframe_composite_args",{0,0,304,228}},
            {"nonzero_id_or_group_at_end","admitted_shadow_did_not_reach_rectangle_or_complete"}}},
        {"projection_semantics","last_saved_world_production"},
        {"menu_admission_retirement",{{"version",2},{"reason","native_hook_observer_retired"}}},
        {"menu_guest_state_availability",{"observed","unavailable","not_selected"}},
        {"projection_not_observed",{"effective_projection_stack","per_model_projection"}},
        {"host_stick_units","Q15"},
        {"host_enum_domain","player_preferences"},
        {"graphics_enum_domain","actual_rt64"},
        {"footer_scope","serialized_rows_complete_not_durable_persistence"},
        {"frame_valid_bits",{{"layout",1},{"frame",2}}},
        // Schema 5: the draw and bk_draw rings had no live producer; they are neither recorded nor written.
        // Schema 6: the native sound-trace ring, its raw hooks and the PCM fingerprint are retired.
        {"retired_domains",{{"draw","read_draw_retired_with_npc665_admit"},{"bk_draw","native_de498_frame_retired"},
            {"audio","native_audio_trace_retired_no_documented_consumer"}}},
        {"host_flag_bits",{{"focused",1},{"menu",2},{"suppressed",4},{"game_enabled",8},
            {"withheld",16},{"fullscreen",32}}},
        {"graphics_kinds",{{"parse_begin",1},{"parse_end",2},{"screen_begin",3},{"screen_end",4},
            {"dummy_begin",5},{"dummy_end",6},{"config_applied",7}}},
        {"player_transform_flag_bits",{{"owner_mapped",1},{"prior_slot_valid",2},{"mapped",4},
            {"prior_index_valid",8},{"interpolated",16},{"current_matched",32},{"previous_matched",64},
            {"paused",128},{"projection_known",256},{"projection_mixed",512},{"lerp_decompose",1024},
            {"lerp_translation",2048},{"lerp_rotation",4096},{"lerp_scale",8192},{"lerp_skew",16384},
            {"truncated_after",32768},{"projection_truncated",65536},{"transforms_processed",131072},
            {"projection_incomplete",262144},{"representative",524288},{"auto_ortho",1048576},{"unrooted_ortho",2097152},{"vertex_skip",4194304},{"vertex_measured",8388608}}},
        {"player_projection_flag_bits",{{"owner_mapped",1},{"prior_slot_valid",2},{"mapped",4},
            {"prior_index_valid",8},{"final",16},{"group_known",32},{"lerp_decompose",1024},
            {"lerp_translation",2048},{"lerp_rotation",4096},{"projections_processed",65536},
            {"ortho_scene",131072},{"scene_census",262144},{"scene_truncated_after",524288},
            {"scene_cross_workload",1048576},{"pair_known",2097152}}},
        {"transition_source_draw_flag_bits",{{"observed",1},{"current_raw_world_pose",2},{"first_source_rects",4},
            {"qualified_current_pose_rsp_ndc_xy",8},{"invalid_input",16},{"scan_truncated",32},{"mixed_triangle_ownership",64},
            {"mixed_projection",128},{"modified_screen_vertex_or_modify_cap",256},{"invalid_or_nonpositive_w",512},
            {"mixed_source_rects_first_retained",1024},{"custom_origin_not_applied",2048},{"processed_projection",4096}}},
        {"transition_source_draw_semantics","indexed RSP triangles; current raw world pose with selected CPU projection; RSP NDC y=-clip_y/w; no velocity, clipping, raster conversion or opaque coverage"},
        {"player_matrix_encoding","f32_bits_hex_row_major"}};
}
// Summary rows are a small, deliberately separate format. They omit input
// values, guest pointers and matrix contents, even when those are in a ring.
template<class Record>
Json history(const Snapshot<Record>& ring) {
    const auto& events = ring.events;
    const auto incomplete = std::count_if(events.begin(), events.end(),
        [](const auto& event) { return invalid(event); });
    Json result = {
        {"rows", events.size()}, {"invalid_rows", incomplete}, {"truncated", ring.truncated},
        {"lifetime", {{"rows", ring.written}, {"overwritten", ring.overwritten},
            {"invalid", ring.invalid_total}, {"record_failures", ring.record_failures}}},
        {"first_us", nullptr}, {"last_us", nullptr}, {"span_us", nullptr}
    };
    if (!events.empty()) {
        result["first_us"] = events.front().time_us;
        result["last_us"] = events.back().time_us;
        result["span_us"] = events.back().time_us - events.front().time_us;
    }
    return result;
}

template<class Record, class Value>
Json changes(const std::vector<Record>& events, Value value) {
    if (events.empty()) return nullptr;
    size_t count = 0;
    for (size_t i = 1; i < events.size(); ++i)
        count += value(events[i]) != value(events[i - 1]);
    return count;
}

Json host_summary(const Snapshot<HostRecord>& ring) {
    const auto& events = ring.events;
    if (events.empty()) return nullptr;
    const auto& last = events.back();
    const auto size = [](const HostRecord& h) { return std::pair(h.width, h.height); };
    int min_width = last.width, min_height = last.height;
    int max_width = last.width, max_height = last.height;
    for (const auto& event : events) {
        min_width = std::min(min_width, event.width);
        max_width = std::max(max_width, event.width);
        min_height = std::min(min_height, event.height);
        max_height = std::max(max_height, event.height);
    }
    return {
        {"age_us", ring.end_us - last.time_us},
        {"drawable_pixels", {{"last", size(last)}, {"minimum_width", min_width},
            {"maximum_width", max_width}, {"minimum_height", min_height},
            {"maximum_height", max_height}, {"changes", changes(events, size)}}},
        {"focused", bool(last.flags & 1)}, {"menu_open", bool(last.flags & 2)},
        {"fullscreen", bool(last.flags & 32)},
        {"focus_changes", changes(events, [](const auto& h) { return h.flags & 1; })},
        {"menu_changes", changes(events, [](const auto& h) { return h.flags & 2; })},
        {"mapped_input_changes", changes(events, [](const auto& h) {
            return std::array<int64_t,3>{h.buttons, h.stick_x, h.stick_y};
        })},
        {"requested", {{"resolution", last.resolution}, {"output_rate", last.output_rate},
            {"manual_hz", last.manual_hz}, {"wide", last.wide}, {"aspect", last.aspect},
            {"cutscene_aspect", last.cutscene_aspect}, {"vsync", last.vsync},
            {"texture_filter", last.texture_filter}, {"output_filter", last.output_filter}}}
    };
}

// ParseEnd closes one graphics task on the CPU. Task bytes describe its
// command list. They do not measure texture uploads or displayed frames.
Json parse_summary(const Snapshot<GraphicsRecord>& ring) {
    using G = GraphicsRecord;
    struct Task {
        const G* begin{};
        const G* end{};
        bool duplicate{};
    };
    struct Bin {
        size_t tasks{};
        uint64_t bytes{}, elapsed_us{}, max_us{};
        bool uncertain{};
    };
    constexpr uint64_t second = 1000000;
    std::array<Bin, window_us / second> bins{};
    const auto bin_of = [&](const G& row) -> Bin& {
        // Age ranges start at zero. The oldest bin includes exactly 10 s.
        return bins[std::min<size_t>((ring.end_us - row.time_us) / second, bins.size() - 1)];
    };
    std::map<uint32_t, Task> tasks;
    const G* first = nullptr;
    const G* last = nullptr;
    for (const auto& event : ring.events) {
        if (invalid(event)) {
            bin_of(event).uncertain = true;
            continue;
        }
        if (!first) first = &event;
        last = &event;
        if (event.kind != G::ParseBegin && event.kind != G::ParseEnd) continue;
        auto& task = tasks[event.task_sequence];
        auto& slot = event.kind == G::ParseBegin ? task.begin : task.end;
        if (slot) {
            task.duplicate = true;
            bin_of(event).uncertain = true;
        } else slot = &event;
    }
    size_t duplicates = 0, unmatched = 0, reversed = 0, size_mismatch = 0;
    for (const auto& [sequence, task] : tasks) {
        if (task.duplicate) ++duplicates;
        else if (!task.begin || !task.end) ++unmatched;
        else if (task.begin->sequence >= task.end->sequence || task.begin->time_us > task.end->time_us)
            ++reversed;
        else if (task.begin->data_size != task.end->data_size) ++size_mismatch;
        else {
            auto& bin = bin_of(*task.end);
            const auto elapsed = task.end->time_us - task.begin->time_us;
            ++bin.tasks;
            bin.bytes += task.end->data_size;
            bin.elapsed_us += elapsed;
            bin.max_us = std::max(bin.max_us, elapsed);
            continue;
        }
        if (task.begin) bin_of(*task.begin).uncertain = true;
        if (task.end) bin_of(*task.end).uncertain = true;
    }
    Json entries = Json::array();
    for (size_t i = 0; i < bins.size(); ++i) {
        const auto& bin = bins[i];
        const auto near_us = i * second, far_us = near_us + second;
        const bool observed = first && ring.end_us - first->time_us >= near_us &&
            (ring.end_us - last->time_us < far_us || i + 1 == bins.size());
        // Record failures are cumulative and cannot be placed in a particular
        // second. Preserve observed pairs, but withhold an unsupported zero.
        const bool partial = !observed || bin.uncertain || ring.record_failures ||
            (ring.truncated && i + 1 == bins.size()) ||
            ring.end_us - first->time_us < far_us ||
            ring.end_us - last->time_us > near_us;
        // A bin with no retained evidence cannot establish zero activity.
        const bool count_known = bin.tasks || !partial;
        entries.push_back({
            {"age_from_us", near_us}, {"age_to_us", far_us},
            {"coverage", !observed ? "unavailable" : partial ? "partial" : "retained"},
            {"paired_tasks", count_known ? Json(bin.tasks) : Json(nullptr)},
            {"command_bytes", count_known ? Json(bin.bytes) : Json(nullptr)},
            {"parse_total_us", count_known ? Json(bin.elapsed_us) : Json(nullptr)},
            {"parse_max_us", bin.tasks ? Json(bin.max_us) : Json(nullptr)}
        });
    }
    return {{"by_end_time", entries}, {"duplicate_tasks", duplicates}, {"unmatched_tasks", unmatched},
        {"out_of_order_tasks", reversed}, {"size_mismatch_tasks", size_mismatch}};
}

Json summary(const Job& job, const std::string& run, const std::string& version,
             const std::string& hash, const char* hash_error) {
    Json context = nullptr, renderer = nullptr, publication = nullptr;
    for (auto it = job.frames.events.rbegin(); it != job.frames.events.rend(); ++it) {
        // The guest camera accepts views 0..4, including its fifth viewport.
        if (invalid(*it) || it->view >= 5 || it->map > 0xffff) continue;
        context = {{"age_us", job.trigger_us - it->time_us}, {"map", it->map}, {"view", it->view},
            {"phase", it->phase}, {"requested_period", it->requested_period},
            {"measured_period", it->measured_period}, {"live_period", it->live_period}};
        break;
    }
    for (auto it = job.graphics.events.rbegin(); it != job.graphics.events.rend(); ++it) {
        if (invalid(*it)) continue;
        renderer = {{"age_us", job.trigger_us - it->time_us}, {"callback", it->kind},
            {"resolution", it->resolution}, {"output_rate", it->output_rate},
            {"manual_hz", it->manual_hz}, {"texture_filter", it->texture_filter},
            {"output_filter", it->output_filter},
            {"reported_swap_chain_hz", it->swap_chain_rate ? Json(it->swap_chain_rate) : Json(nullptr)}};
        break;
    }
    if (!job.publications.events.empty()) {
        const auto& events = job.publications.events;
        publication = {{"age_us", job.trigger_us - events.back().time_us},
            {"generation", events.back().generation}, {"flags", events.back().flags},
            {"flag_changes", changes(events, [](const auto& p) { return p.flags; })}};
    }
    return {
        {"type","issue_summary"}, {"schema",1}, {"version",version}, {"run",run},
        {"executable_sha256_file_on_disk",hash}, {"executable_hash_error",hash_error},
        {"marker",job.marker}, {"utc",job.utc}, {"clock","steady_microseconds"},
        {"trigger_us",job.trigger_us}, {"window_us",window_us},
        {"history",{{"frame",history(job.frames)},{"host",history(job.hosts)},
            {"graphics",history(job.graphics)},{"publication",history(job.publications)}}},
        {"last_valid_context",context}, {"host",host_summary(job.hosts)},
        {"observed_rt64_config",renderer}, {"guest_publication",publication},
        {"last_swap_chain_vsync", job.vsync < 0 ? Json(nullptr) :
            Json{{"enabled", bool(job.vsync & 1)}, {"pending", bool(job.vsync & 2)}}},
        {"graphics_cpu",parse_summary(job.graphics)}
    };
}

struct FileCloser { void operator()(FILE* file) const noexcept { if(file) std::fclose(file); } };
Completion export_job(const Job& job, const std::filesystem::path& root,
    const std::string& run, const std::string& version, const std::string& hash, const char* hash_error) {
    Completion result{};
    result.marker=job.marker;
    // If a collision exists (including a process restart), claim another basename.
    // Exclusive creation is the only operation; existing files are never opened.
    std::unique_ptr<FILE,FileCloser> file;
    for (unsigned attempt=0; attempt<64; ++attempt) {
        const auto filename=(job.detailed ? "issue-evidence-" : "issue-summary-")+run+"-"+std::to_string(job.ordinal)+"-"+
            std::to_string(attempt)+".jsonl";
        result.filename=filename; // Allocate the reported basename before creating any file.
        bool created=false;
        file.reset(open_exclusive(root/filename,&created));
        if (file) break;
        // A descriptor-to-stream failure already owns one incomplete file. Do not
        // create another: at most one new filename is owned by each accepted job.
        if (created) { result.error="file_stream"; return result; }
        result.filename.clear();
        std::error_code error;
        if (!std::filesystem::exists(root/filename,error)) break;
    }
    if (!file) { result.error="file_create"; return result; }
    // Keep enough of the hard cap for the completion footer, even on a byte failure.
    BoundedWriter writer(file.get(), job.detailed ? report_max_bytes : summary_max_bytes);
    bool ok=false;
    const char* failure="";
    try {
        if (!job.detailed) {
            ok=writer.append(summary(job, run, version, hash, hash_error));
        } else {
        // Schema 5: the draw and bk_draw domains (coverage retired_domains) and the CPU625 and secondary-route
        // frame words are retired; the other row layouts, bits, caps and accounting stayed schema 4's until the
        // player-boundary frame reader was retired without a schema change: from then on schema 5 frame rows carry no
        // player_* words, no player_primary object and no legacy_player validity bit. Schema 6: the audio domain is
        // retired (coverage retired_domains); no audio row, envelope or stderr dump is written. Frame rows declare
        // only the layout and frame validity bits.
        ok=writer.append(Json{{"type","report"},{"schema",6},{"run",run},{"marker",job.marker},
            {"ordinal",job.ordinal},{"utc",job.utc},{"trigger_us",job.trigger_us},{"version",version},
            {"clock","steady_microseconds"},{"executable_sha256_file_on_disk",hash},
            {"executable_hash_error",hash_error},{"ring_bytes",ring_bytes},
            {"player_ring_bytes",player_ring_bytes},
            {"record_bytes",{{"frame",sizeof(FrameRecord)},
                {"host",sizeof(HostRecord)},{"graphics",sizeof(GraphicsRecord)},{"publication",sizeof(PublicationRecord)},
                {"player_transform",sizeof(PlayerTransformRecord)},
                {"player_projection",sizeof(PlayerProjectionRecord)}}},
            {"window_us",window_us},{"max_report_bytes",report_max_bytes},{"max_reports_per_run",report_limit}});
        if (ok) ok=writer.append(coverage());
        if (ok) ok=write_domain(writer,"frame",job.frames,frame_capacity,"missing_layout_or_frame_is_incomplete");
        if (ok) ok=write_domain(writer,"host",job.hosts,host_capacity,"not_applicable");
        if (ok) ok=write_domain(writer,"graphics",job.graphics,graphics_capacity,"unknown_kind_is_invalid");
        if (ok) ok=write_domain(writer,"publication",job.publications,publication_capacity,"not_applicable");
        // Player domains last: every existing domain is written ahead of them under the same cap.
        if (ok) ok=write_domain(writer,"player_transform",job.player_transforms,player_transform_capacity,
            "flags_declare_absent_fields");
        if (ok) ok=write_domain(writer,"player_projection",job.player_projections,player_projection_capacity,
            "flags_declare_absent_fields");
        }
        failure=ok ? "" : writer.error;
    } catch(const std::bad_alloc&) { ok=false; failure="allocation"; }
      catch(...) { ok=false; failure="export_failed"; }
    // Permit only the reserved footer bytes beyond the normal-row limit.
    // A cap failure has already refused its row in full.
    if (std::fflush(file.get())!=0) { ok=false; failure="file_flush"; }
    if (!writer.finish(ok,failure)) { ok=false; failure=writer.error; }
    if (std::fflush(file.get())!=0) { ok=false; failure="file_flush"; }
    FILE* closing=file.release();
    if (std::fclose(closing)!=0) { ok=false; failure="file_close"; }
    result.bytes=writer.bytes;
    result.success=ok;
    if (!ok) result.error=*failure ? failure : "file_write";
    return result;
}
void publish(Completion completion) {
    std::lock_guard guard(state.mutex);
    state.completion=std::move(completion);
}
void worker_main() noexcept {
    std::string hash;
    const char* hash_error="";
    try { hash=tooie::platform::file_sha256(tooie::platform::executable_path()); }
    catch (...) { hash_error="hash_failed"; }
    for (;;) {
        std::unique_ptr<Job> job;
        try {
            {
                std::unique_lock lock(state.mutex);
                state.wake.wait(lock,[]{return state.stopping || bool(state.pending);});
                if (!state.pending) return;
                job=std::move(state.pending);
            }
            auto completion=export_job(*job,state.root,state.run,state.version,hash,hash_error);
            publish(std::move(completion));
        } catch (const std::bad_alloc&) {
            Completion failure{}; failure.marker=job ? job->marker : 0; failure.error="allocation";
            try { publish(std::move(failure)); } catch (...) {}
        } catch (...) {
            Completion failure{}; failure.marker=job ? job->marker : 0; failure.error="export_failed";
            try { publish(std::move(failure)); } catch (...) {}
        }
    }
}
} // namespace detail

void record(FrameRecord r) noexcept { detail::frames.record(r); }
void record(HostRecord r) noexcept { detail::hosts.record(r); }
void record(GraphicsRecord r) noexcept { detail::graphics.record(r); }
void record(PublicationRecord r) noexcept { detail::publications.record(r); }
void observe_vsync(bool enabled, bool pending) noexcept {
    detail::last_vsync.store(int(enabled) | (int(pending) << 1), std::memory_order_relaxed);
}
void record_player(const RT64::TooiePlayerTransform* rows, size_t row_count,
    const RT64::TooiePlayerProjection* projections, size_t projection_count) noexcept {
    // One timestamp per presentation: its rows share it exactly (0 lets each ring stamp).
    uint64_t now=0;
    try { now=detail::steady_us(); } catch (...) {}
    for (size_t i=0; i<row_count; ++i) {
        PlayerTransformRecord entry{}; entry.row=rows[i];
        detail::player_transforms.record(entry,now);
    }
    for (size_t i=0; i<projection_count; ++i) {
        PlayerProjectionRecord entry{}; entry.row=projections[i];
        detail::player_projections.record(entry,now);
    }
}

bool detailed() noexcept {
    return RT64::tooiePlayerSink.load(std::memory_order_acquire) == &record_player;
}
std::optional<std::string> report_folder_url() {
    // The caller supplies no path. Resolve the held Linux directory descriptor
    // here because another application's /proc/self would address itself.
    if (!detail::state.started || detail::state.stopping) return std::nullopt;
    std::error_code ec;
    const auto path = std::filesystem::canonical(detail::state.root, ec);
    if (ec || !std::filesystem::is_directory(path, ec)) return std::nullopt;
    auto bytes = path.generic_u8string();
    std::string uri = "file://";
#ifdef _WIN32
    if (bytes.starts_with(u8"//")) bytes.erase(0, 2);
    else uri += '/';
#endif
    constexpr char hex[] = "0123456789ABCDEF";
    for (const auto ch : bytes) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '/' || ch == ':' ||
            ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            uri += char(ch);
        } else {
            uri += '%';
            uri += hex[ch >> 4];
            uri += hex[ch & 15];
        }
    }
    return uri;
}
void enable_detail() noexcept {
    // Only called from the start/Play owner, never during shutdown.
    if (detail::state.started && !detail::state.stopping)
        RT64::tooiePlayerSink.store(&record_player, std::memory_order_release);
}
void start(const std::filesystem::path& log_root, const std::string& version, bool qa_detail) noexcept {
    const char* failure_code="start_failed";
    try {
        std::lock_guard guard(detail::state.mutex);
        if (detail::state.started) return;
        detail::state.root=log_root;
        detail::state.version=detail::safe_version(version);
        const auto system_us=std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        detail::state.run=std::to_string(system_us)+"-"+std::to_string(detail::steady_us());
        detail::state.stopping=false;
        detail::last_vsync.store(-1);
        detail::state.busy=false;
        detail::state.reports=0;
        detail::state.completion.reset();
        detail::state.started=true;
        try { detail::state.worker=std::thread(detail::worker_main); }
        catch (const std::bad_alloc&) { detail::state.started=false; throw; }
        catch (...) { detail::state.started=false; failure_code="thread_start"; throw; }
        if (qa_detail) enable_detail();
    } catch (const std::bad_alloc&) {
        try { detail::publish(Completion{0,false,"","allocation",0}); } catch (...) {}
    } catch (...) {
        try {
            Completion failure{}; failure.error=failure_code;
            detail::publish(std::move(failure));
        } catch (...) {}
    }
}
void stop() noexcept {
    RT64::tooiePlayerSink.store(nullptr, std::memory_order_release);
    try {
        {
            std::lock_guard guard(detail::state.mutex);
            if (!detail::state.started) return;
            detail::state.stopping=true;
        }
        detail::state.wake.notify_one();
        if (detail::state.worker.joinable()) detail::state.worker.join();
        std::lock_guard guard(detail::state.mutex);
        detail::state.started=false;
        detail::state.busy=false;
    } catch (...) {}
}
bool capture(unsigned marker) noexcept {
    try {
        unsigned ordinal{};
        {
            std::lock_guard guard(detail::state.mutex);
            if (detail::state.busy || detail::state.completion) return false;
            const char* failure="";
            if (!detail::state.started || detail::state.stopping) failure="not_started";
            else if (detail::state.reports>=report_limit) failure="report_limit";
            if (*failure) {
                detail::state.completion=Completion{marker,false,"",failure,0};
                return false;
            }
            detail::state.busy=true;
            ordinal=++detail::state.reports;
        }
        auto job=std::make_unique<detail::Job>();
        job->marker=marker;
        job->ordinal=ordinal;
        job->detailed=detailed();
        job->vsync=detail::last_vsync.load(std::memory_order_relaxed);
        job->trigger_us=detail::steady_us();
        job->utc=detail::utc_now();
        // Summary rings end at the marker, even when a producer is running.
        // Detail retains schema 6's original per-domain endpoints.
        const auto cutoff = job->detailed ? 0 : job->trigger_us;
        job->frames=detail::frames.snapshot(cutoff);
        job->hosts=detail::hosts.snapshot(cutoff);
        job->graphics=detail::graphics.snapshot(cutoff);
        job->publications=detail::publications.snapshot(cutoff);
        if (job->detailed) {
            job->player_transforms=detail::player_transforms.snapshot();
            job->player_projections=detail::player_projections.snapshot();
        }
        {
            std::lock_guard guard(detail::state.mutex);
            if (detail::state.stopping) {
                detail::state.completion=Completion{marker,false,"","stopped",0};
                return false;
            }
            detail::state.pending=std::move(job);
        }
        detail::state.wake.notify_one();
        return true;
    } catch (const std::bad_alloc&) {
        try { detail::publish(Completion{marker,false,"","allocation",0}); } catch (...) {}
        return false;
    } catch (...) {
        try { detail::publish(Completion{marker,false,"","capture_failed",0}); } catch (...) {}
        return false;
    }
}
std::optional<Completion> poll() {
    std::lock_guard guard(detail::state.mutex);
    auto result=std::move(detail::state.completion);
    detail::state.completion.reset();
    if (result) detail::state.busy=false;
    return result;
}
} // namespace baseline::issue_evidence
