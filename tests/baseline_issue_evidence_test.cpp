// Include the implementation for deterministic, private ring and writer tests.
// This target must not separately compile issue_evidence.cpp.
#include "../src/main/issue_evidence.cpp"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace evidence = baseline::issue_evidence;
using Json = nlohmann::json;
static void require(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}
static evidence::Completion completion() {
    for (int i=0; i<10000; ++i) {
        if (auto value=evidence::poll()) return std::move(*value);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    throw std::runtime_error("worker completion timeout");
}
static std::vector<Json> read_report(const std::filesystem::path& path) {
    std::ifstream file(path);
    require(bool(file), "report readable");
    std::vector<Json> rows;
    std::string line;
    while (std::getline(file,line)) rows.push_back(Json::parse(line));
    require(!rows.empty(), "report has rows");
    return rows;
}
static void check_summary() {
    using namespace evidence;
    using namespace evidence::detail;
    using G = GraphicsRecord;
    Job job{};
    job.trigger_us = 12'000'000;
    const auto empty = summary(job, "run", "version", "", "hash_failed");
    require(empty["executable_hash_error"] == "hash_failed" &&
        empty["last_valid_context"].is_null() && empty["observed_rt64_config"].is_null() &&
        empty["last_swap_chain_vsync"].is_null() && empty["host"].is_null() &&
        empty["history"]["frame"]["span_us"].is_null() &&
        empty["graphics_cpu"]["by_end_time"][0]["command_bytes"].is_null(),
        "Empty observation invented game state, coverage or work");

    Ring<G, 32> graphics;
    auto emit = [&](uint64_t when, uint32_t id, G::Kind kind, uint32_t bytes = 8) {
        G g{};
        g.kind = kind;
        g.task_sequence = id;
        g.data_size = bytes;
        g.data_ptr = 0x80123456;
        g.resolution = 4;
        graphics.record(g, when);
    };
    emit(8'000'100, 1, G::ParseEnd);                  // no begin
    emit(8'000'200, 2, G::ParseEnd);
    emit(8'000'300, 2, G::ParseBegin);                // reversed
    emit(8'000'400, 3, G::ParseBegin);
    emit(8'000'500, 3, G::ParseEnd, 16);              // different size
    emit(8'000'600, 4, G::ParseBegin);
    emit(8'000'700, 4, G::ParseEnd);
    emit(8'000'800, 4, G::ParseEnd);                  // duplicate after a plausible pair
    emit(10'999'990, 5, G::ParseBegin, 64);
    emit(11'000'010, 5, G::ParseEnd, 64);             // crosses a second boundary
    emit(11'500'000, 6, G::ParseBegin, 32);
    emit(11'500'002, 6, G::ParseEnd, 32);
    emit(12'000'001, 7, G::ParseBegin, 128);          // after the marker
    job.graphics = graphics.snapshot(job.trigger_us);
    Ring<FrameRecord,4> frames;
    FrameRecord frame{};
    frame.valid = FrameRecord::Layout | FrameRecord::Frame;
    frame.map = 10;
    frame.view = 1;
    frames.record(frame, 11'500'000);
    frames.record(frame, 11'600'000);
    frame.view = 4;
    frames.record(frame, 11'700'000);
    frame.view = 5;
    frames.record(frame, 11'750'000);
    frame.valid = FrameRecord::Frame;
    frame.view = 2;
    frame.map = 11;
    frames.record(frame, 11'800'000);
    job.frames = frames.snapshot(job.trigger_us);
    Ring<HostRecord,8> hosts;
    HostRecord host{};
    host.width = 960;
    host.height = 540;
    host.resolution = 2;
    hosts.record(host, 11'600'000);
    host.width = 1600;
    host.height = 900;
    host.buttons = 1;
    host.flags = 3;
    hosts.record(host, 11'800'000);
    job.hosts = hosts.snapshot(job.trigger_us);
    const auto report = summary(job, "run", "version", "hash", "");
    const auto& cpu = report.at("graphics_cpu");
    const auto& bins = cpu.at("by_end_time");
    require(cpu.at("duplicate_tasks") == 1 && cpu.at("unmatched_tasks") == 1 &&
        cpu.at("size_mismatch_tasks") == 1 && cpu.at("out_of_order_tasks") == 1 &&
        bins.size() == 10 && bins[0]["coverage"] == "partial" &&
        bins[0]["paired_tasks"] == 2 && bins[0]["command_bytes"] == 96 &&
        bins[0]["parse_total_us"] == 22 && bins[0]["parse_max_us"] == 20 &&
        bins[1]["command_bytes"] == 0 && bins[3]["command_bytes"].is_null() &&
        bins[9]["coverage"] == "unavailable", "Graphics counted malformed tasks or the wrong interval");
    job.graphics.record_failures = 1;
    const auto incomplete = parse_summary(job.graphics).at("by_end_time");
    require(incomplete[0]["command_bytes"] == 96 && incomplete[1]["coverage"] == "partial" &&
        incomplete[1]["paired_tasks"].is_null() && incomplete[1]["command_bytes"].is_null(),
        "An unlocated graphics recording loss left a supposedly complete empty second");
    Ring<G, 2> tied;
    G callback{};
    callback.kind = G::ScreenBegin;
    tied.record(callback, job.trigger_us - window_us);
    tied.record(callback, job.trigger_us - window_us);
    tied.record(callback, job.trigger_us);
    const auto oldest = parse_summary(tied.snapshot(job.trigger_us)).at("by_end_time")[9];
    require(oldest["coverage"] == "partial" && oldest["command_bytes"].is_null(),
        "Lost row tied with the oldest inclusive timestamp went unreported");
    const auto& coverage = report.at("history").at("frame");
    require(report["last_valid_context"]["map"] == 10 &&
        report["last_valid_context"]["view"] == 4 &&
        report["last_valid_context"]["age_us"] == 300'000 &&
        coverage["truncated"] == true && coverage["invalid_rows"] == 1 &&
        coverage["span_us"] == 200'000 && coverage["lifetime"]["overwritten"] == 1 &&
        report["host"]["focus_changes"] == 1 && report["host"]["menu_changes"] == 1 &&
        report["host"]["mapped_input_changes"] == 1 &&
        report["host"]["drawable_pixels"]["minimum_width"] == 960 &&
        report["host"]["drawable_pixels"]["maximum_height"] == 900 &&
        report["host"]["drawable_pixels"]["changes"] == 1 &&
        report["host"]["requested"]["resolution"] == 2 &&
        report["observed_rt64_config"]["resolution"] == 4, "Lost history, settings or frame validity");
    const auto text = report.dump();
    require(text.find("data_ptr") == std::string::npos &&
        text.find(std::to_string(0x80123456u)) == std::string::npos &&
        text.find("buttons") == std::string::npos, "Summary leaked an address or raw button state");
}

int main(int argc, char** argv) {
    using namespace evidence;
    using namespace evidence::detail;
    try {
        static_assert(sizeof(RT64::TooiePlayerTransform)==336);
        static_assert(sizeof(PlayerTransformRecord)==352);
        std::printf("transition source player_ring_bytes=%zu\n",player_ring_bytes);
        PlayerTransformRecord source_probe{};
        require(!row(source_probe).contains("transition_source_draw"),"ordinary rows unchanged");
        PlayerTransformRecord part_probe{};
        using T=RT64::TooiePlayerTransform;
        part_probe.row.flags=T::AutoOrtho|T::UnrootedOrtho|T::VertexSkip|T::VertexMeasured;
        part_probe.row.vertex_delta=24.0f;
        auto part_json=row(part_probe);
        require(part_json["vertex_delta"]==24.0f && part_json["unrooted_ortho"]==true && part_json["vertex_skip"]==true,
            "ortho part vertex evidence serializes");
        part_probe.row.flags=T::Representative|T::VertexMeasured|T::VertexSkip;
        require(row(part_probe)["vertex_delta"]==24.0f && row(part_probe)["auto_ortho"]==false,
            "supplemental menu vertex measurement serializes without AUTO flag");
        part_probe.row.vertex_delta=-1.0f;
        require(row(part_probe)["vertex_delta"].is_null(),"unavailable vertex delta withheld");
        part_probe.row.vertex_delta=std::numeric_limits<float>::infinity();
        require(row(part_probe)["vertex_delta"].is_null() && row(part_probe)["vertex_delta_nonfinite"]==true,
            "nonfinite vertex delta remains explicit and JSON safe");
        part_probe.row.flags=0;part_probe.row.vertex_delta=24.0f;
        require(row(part_probe)["vertex_delta"].is_null(),"ordinary row does not claim ortho vertex evidence");
        using O=RT64::TooieTransitionSourceDraw;
        source_probe.row.transition_source.flags=O::Observed|O::CurrentPose|O::Invalid;
        auto source_json=row(source_probe)["transition_source_draw"];
        require(source_json["current_pose_rsp_ndc_xy"].is_null() && source_json["source_scissor_first_q4"].is_null(),"invalid source values withheld");
        source_probe.row.transition_source.flags=O::Observed|O::CurrentPose|O::Source|O::Bounds|O::ProcessedProjection;
        source_probe.row.transition_source.calls=1;source_probe.row.transition_source.triangles=2;
        source_probe.row.transition_source.ndc[2]=1.25f;
        source_json=row(source_probe)["transition_source_draw"];
        require(source_json["pose"]=="current_raw_world" && source_json["projection"]=="processed" && source_json["current_pose_rsp_ndc_xy"][2]==1.25f,"source-only semantics and numeric bounds");

        require(safe_version("test-1.2.3+4")=="test-1.2.3+4","build version retained");
        require(safe_version("C:\\private\\profile")=="unavailable" &&
            safe_version("/private/profile")=="unavailable","paths cannot enter version metadata");
        namespace mw=tooie_menu_witness;
        const char* const version1_menu_fields[]={"counts","bk_frame","owner","gfx","box","slot","role","id",
            "resource","token","live_slots","active_valid","gate","model_box","model_gfx","dialog_gfx",
            "group_delta","root_delta","graph_group_delta","init_owner","free_owner","registered"};
        const auto retired_menu=[&](const Json& menu) {
            if (menu.size()!=std::size(version1_menu_fields)+2u) return false;
            if (menu.at("version")!=2 || menu.at("reason")!="native_hook_observer_retired") return false;
            for (const char* name:version1_menu_fields) {
                if (!menu.contains(name) || !menu.at(name).is_null()) return false;
            }
            return true;
        };
        FrameRecord menu_frame{};
        menu_frame.menu.availability=mw::Observed;
        menu_frame.menu.selected=1;
        menu_frame.menu.layout_version=1;
        menu_frame.menu.state_address=0x80810000u;
        menu_frame.menu.state_bytes=96;
        menu_frame.menu.sample_phase=2;
        menu_frame.menu.raw_frame=41;
        menu_frame.menu.slots[1]={0x80700000u,42,2,1,1};
        menu_frame.menu.active={1,1,0x80700000u,0x80127658u,1,3,2,1};
        menu_frame.shadow_branch_valid=1;menu_frame.shadow_branch_frame=42;
        menu_frame.shadow_cuts=7;menu_frame.shadow_declined=3;
        const auto menu_json=row(menu_frame);
        require(retired_menu(menu_json.at("menu_admission")),"every version-1 menu field is null with version and reason");
        const auto& observed_menu=menu_json.at("menu_guest_state");
        require(observed_menu.at("availability")=="observed" && observed_menu.at("source")=="guest_tooie_menu_state" &&
            observed_menu.at("layout_version")==1 && observed_menu.at("state_address")==0x80810000u &&
            observed_menu.at("state_bytes")==96 && observed_menu.at("sample_phase")=="end" &&
            observed_menu.at("raw_frame")==41,"observed menu identity, phase and raw frame serialize");
        const auto& observed_slots=observed_menu.at("slots");
        require(observed_slots.size()==3 && observed_slots[1]==Json{{"owner",0x80700000u},{"frame",42},{"draws",2},
            {"fresh",1},{"emitted",1}} && observed_slots[0].at("owner")==0,"actual menu slots serialize in order");
        require(observed_menu.at("active_context")==Json{{"valid",1},{"slot",1},{"owner",0x80700000u},
            {"gfx",0x80127658u},{"invocation",1},{"box",3},{"role",2},{"cut",1}},"active context serializes as sampled");
        FrameRecord zero_frame{};
        zero_frame.menu.availability=mw::Observed;
        zero_frame.menu.selected=1;
        zero_frame.menu.layout_version=1;
        zero_frame.menu.state_address=0x80810000u;
        zero_frame.menu.state_bytes=96;
        zero_frame.menu.sample_phase=1;
        const auto zero_menu=row(zero_frame).at("menu_guest_state");
        require(zero_menu.at("availability")=="observed" && zero_menu.at("sample_phase")=="begin" &&
            zero_menu.at("raw_frame")==0 && zero_menu.at("slots")[2].at("emitted")==0 &&
            zero_menu.at("active_context").at("valid")==0,"observed zero stays zero, never null");
        FrameRecord unavailable_frame=zero_frame;
        unavailable_frame.menu.availability=mw::Unavailable;
        unavailable_frame.menu.raw_frame=9;
        unavailable_frame.menu.slots[0].owner=9;
        const auto unavailable_menu=row(unavailable_frame).at("menu_guest_state");
        require(unavailable_menu.at("availability")=="unavailable" && unavailable_menu.at("layout_version")==1 &&
            unavailable_menu.at("raw_frame").is_null() && unavailable_menu.at("slots").is_null() &&
            unavailable_menu.at("active_context").is_null(),"unauthenticated menu words serialize null, never as state");
        FrameRecord unselected_frame{};
        unselected_frame.menu.availability=mw::NotSelected;
        const auto unselected_json=row(unselected_frame);
        const auto& unselected_menu=unselected_json.at("menu_guest_state");
        require(unselected_menu.at("availability")=="not_selected" && unselected_menu.at("source").is_null() &&
            unselected_menu.at("layout_version").is_null() && unselected_menu.at("state_address").is_null() &&
            unselected_menu.at("raw_frame").is_null(),"an unselected route claims no compiled menu state");
        require(retired_menu(unselected_json.at("menu_admission")),"menu observer retirement is route independent");
        require(menu_json["shadow_branch"]["cuts"]==7 && menu_json["shadow_branch"]["declined"]==3,
            "existing shadow branch counters serialize independently");
        Ring<FrameRecord,4> ring;
        for (unsigned i=0; i<7; ++i) {
            FrameRecord frame{};
            frame.epoch=100+i;
            frame.valid=(i==4) ? FrameRecord::Layout : FrameRecord::Layout|FrameRecord::Frame;
            frame.sequence=999; frame.time_us=999; // Producer cannot forge header.
            ring.record(frame,100+i);
        }
        auto history=ring.snapshot(110);
        require(history.written==7 && history.overwritten==3, "overwrite accounting");
        require(history.truncated && history.events.size()==4, "capacity truncation");
        require(history.invalid_total==1, "lifetime invalid accounting");
        for (unsigned i=0; i<4; ++i) {
            require(history.events[i].sequence==4+i && history.events[i].time_us==103+i,
                "original order and recorder header");
            require(history.events[i].epoch==103+i, "latest payload retained");
        }
        auto expired=ring.snapshot(window_us+111);
        require(expired.events.empty() && !expired.truncated, "expired overwrite is not truncation");
        Ring<FrameRecord,2> boundary;
        boundary.record(FrameRecord{},100);
        require(boundary.snapshot(window_us+100).events.size()==1,"ten second boundary retained");
        require(boundary.snapshot(window_us+101).events.empty(),"older than ten seconds excluded");
        Ring<HostRecord,32> concurrent;
        std::atomic<bool> done=false;
        std::jthread producer([&] {
            for (unsigned i=1; i<=20000; ++i) {
                HostRecord h{}; h.width=i; h.height=-int(i);
                concurrent.record(h,i);
            }
            done=true;
        });
        do {
            const auto copy=concurrent.snapshot(20001);
            uint64_t prior=0;
            for (const auto& h:copy.events) {
                require(h.width==-h.height, "snapshot must not tear a producer record");
                require(h.sequence>prior, "concurrent snapshot ordered");
                prior=h.sequence;
            }
        } while (!done);
        producer.join();
        require(concurrent.snapshot(20001).written==20000, "all concurrent writes observed");

        require(!capture(1), "capture requires start");
        require(completion().error=="not_started", "missing start explicit");
        check_summary();
        const auto temp=std::filesystem::temp_directory_path()/
            ("baseline-issue-evidence-test-"+std::to_string(baseline::issue_evidence::detail::steady_us()));
        std::filesystem::create_directory(temp);
        // No application profile is used. A sentinel is evidence that unrelated bytes survive.
        { std::ofstream file(temp/"profile-sentinel"); file<<"unchanged"; }
        start(temp,"test-1.2.3",true);
        require(detailed() && RT64::tooiePlayerSink.load() == &record_player,
            "QA did not install the selected renderer callback");
        FrameRecord f{}; f.epoch=123456; f.map=42;
        f.valid=3;
        f.bridge_next_block=29;
        f.shadow_valid=1; f.shadow_source_pc=0x800A6CF0u; f.shadow_seen_epoch=0xFFFFFFFFu;
        f.shadow_args={1,2,3,4}; record(f);
        // Unauthenticated sources serialize as null even if a producer left words behind.
        FrameRecord no_layout{}; no_layout.epoch=654321; no_layout.valid=FrameRecord::Frame;
        no_layout.bridge_next_block=5; record(no_layout);
        FrameRecord no_shadow{}; no_shadow.epoch=654322; no_shadow.valid=3;
        no_shadow.shadow_source_pc=0x800A6D60u; record(no_shadow); // Words without their bits stay absent.
        HostRecord h{}; h.width=1921; h.height=1081; h.stick_x=-17; h.flags=9; record(h);
        GraphicsRecord g{}; g.kind=GraphicsRecord::ParseBegin; g.task_sequence=77; record(g);
        PublicationRecord p{}; p.generation=99; p.flags=7; record(p);
        // Player rows: absent fields serialize as null; NaN words survive as hex.
        {
            using PlayerRow=RT64::TooiePlayerTransform;
            PlayerRow mapped{};
            mapped.presentation=41; mapped.workload_id=900; mapped.workload_slot=2; mapped.previous_slot=1;
            mapped.previous_workload_id=899; mapped.weight=0.25f; mapped.index=5; mapped.group_id=0x20000503u;
            mapped.flags=PlayerRow::OwnerMapped|PlayerRow::PriorSlotValid|PlayerRow::Mapped|PlayerRow::PriorIndexValid|
                PlayerRow::Interpolated|PlayerRow::ProjectionKnown|PlayerRow::Representative;
            mapped.group_matrix_count=7;
            mapped.previous_index=7; mapped.previous_group_id=0x20000503u; mapped.projection=0;
            mapped.raw[0]=0x3f800000u; mapped.prior[0]=0x3f000000u; mapped.interpolated[0]=0x3f200000u;
            PlayerRow unmatched{};
            unmatched.presentation=41; unmatched.group_id=TOOIE_BK_PLAYER_SLOT_ID_START+0x101u;
            unmatched.raw[0]=0x7fc00000u; // Quiet NaN bits.
            unmatched.group_matrix_count=999; // Unflagged value must not serialize as evidence.
            unmatched.previous_index=12; unmatched.previous_slot=3; // Words without flags must not serialize.
            RT64::TooiePlayerProjection projection{};
            projection.presentation=41; projection.flags=RT64::TooiePlayerProjection::Final |
                RT64::TooiePlayerProjection::OrthoScene | RT64::TooiePlayerProjection::SceneCensus |
                RT64::TooiePlayerProjection::PairKnown;
            projection.scene=3u|(2u<<16); projection.scene_counts=6u|(4u<<16);
            projection.scene_projections=5; projection.paired_scene=1; projection.paired_group_id=0xA0000010u;
            projection.weight=0.25f;
            projection.raw[15]=0x3f800000u;
            const PlayerRow player_rows[2]={mapped,unmatched};
            record_player(player_rows,2,&projection,1);
        }
        require(capture(17), "first capture accepted");
        require(!capture(18), "one outstanding capture, no queue");
        const auto result=completion();
        require(result.success && result.error.empty(), "export succeeds");
        require(result.filename==std::filesystem::path(result.filename).filename().string(), "basename only");
        require(result.bytes==std::filesystem::file_size(temp/result.filename) && result.bytes<=report_max_bytes,
            "size is actual report bytes");
        auto rows=read_report(temp/result.filename);
        require(rows.front().at("schema")==6 && rows.front().at("marker")==17, "versioned marker header");
        require(rows.back().at("type")=="completion" && rows.back().at("complete")==true, "last completion footer");
        require(!rows.front().at("record_bytes").contains("draw") && !rows.front().at("record_bytes").contains("bk_draw"),
            "retired record sizes are not declared");
        require(rows.front().at("record_bytes").at("player_transform")==sizeof(PlayerTransformRecord) &&
            rows.front().at("player_ring_bytes")==player_ring_bytes,"player record and ring sizes declared");
        bool frame=false,host=false,graphics=false,publication=false,missing=false;
        bool frame_no_layout=false,frame_no_shadow=false;
        bool bk_coverage=false,menu_coverage=false;
        unsigned player_rows=0; bool player_domain=false,player_coverage=false;
        for (const auto& row:rows) {
            const auto text=row.dump();
            require(text.find(temp.string())==std::string::npos, "no root path in report");
            require(!row.contains("executable_path"), "no executable path");
            if (row.at("type")=="frame" && row.at("epoch")==123456)
                frame=row.at("bridge_next_block")==29 && !row.contains("player_last_reason") && !row.contains("player_owner") &&
                    !row.contains("cpu625_next_block") && row.at("shadow").at("source_pc")==0x800A6CF0u &&
                    row.at("shadow").at("seen_epoch")==0xFFFFFFFFu && row.at("shadow").at("id")==0 &&
                    row.at("shadow").at("args")==Json{1,2,3,4} && row.at("shadow").size()==8 &&
                    !row.contains("player_primary") &&
                    !row.contains("secondary_route") &&
                    retired_menu(row.at("menu_admission")) && row.at("menu_guest_state").at("availability")=="unavailable" &&
                    row.at("menu_guest_state").at("raw_frame").is_null();
            if (row.at("type")=="frame" && row.at("epoch")==654321)
                frame_no_layout=row.at("bridge_next_block").is_null() && !row.contains("player_primary") &&
                    !row.contains("player_last_reason") && !row.contains("player_owner");
            if (row.at("type")=="frame" && row.at("epoch")==654322)
                frame_no_shadow=row.at("bridge_next_block")==0 && !row.contains("shadow") && row.at("valid")==3u;
            // No frame row serializes a retired player-boundary word, null or otherwise.
            if (row.at("type")=="frame")
                for (const char* name:{"player_owner","player_model","player_asset","player_admissions",
                        "player_refusals","player_last_reason","player_primary"})
                    require(!row.contains(name),"retired player-boundary words are never serialized");
            if (row.at("type")=="host") host|=row.at("width")==1921 && row.at("stick_x")==-17;
            if (row.at("type")=="graphics") graphics|=row.at("task_sequence")==77;
            if (row.at("type")=="publication") publication|=row.at("generation")==99;
            require(row.at("type")!="audio" && (row.at("type")!="domain" || row.at("domain")!="audio"),
                "the retired audio domain is never written");
            if (row.at("type")=="player_transform" && row.at("presentation")==41 && row.at("index")==5)
                player_rows+=row.at("representative")==true && row.at("group_matrix_count")==7 &&
                    row.at("previous_index")==7 && row.at("prior_index_valid")==true &&
                    row.at("prior").get<std::string>().rfind("3f000000 ",0)==0 &&
                    row.at("interpolated").get<std::string>().rfind("3f200000 ",0)==0 &&
                    row.at("raw").get<std::string>().size()==143 && row.at("prior_workload").at("id")==899 &&
                    row.at("label")==Json{{"roster_slot",0},{"attachment",0},{"sample",5},{"offset",3}};
            if (row.at("type")=="player_transform" && row.at("presentation")==41 && row.at("index")==0)
                player_rows+=row.at("representative")==false && row.at("group_matrix_count").is_null() &&
                    row.at("mapped")==false && row.at("previous_index").is_null() &&
                    row.at("prior").is_null() && row.at("interpolated").is_null() &&
                    row.at("prior_workload").at("recorded_slot").is_null() && row.at("projection").is_null() &&
                    row.at("raw").get<std::string>().rfind("7fc00000 ",0)==0 && row.at("label").at("roster_slot")==1;
            if (row.at("type")=="player_projection" && row.at("presentation")==41)
                player_rows+=row.at("final").get<std::string>().size()==143 && row.at("prior").is_null() &&
                    row.at("group_id").is_null() && row.at("mapped")==false && row.at("weight")==0.25f &&
                    row.at("ortho_scene").at("scene")==3 && row.at("ortho_scene").at("representative_position")==2 &&
                    row.at("ortho_scene").at("census")==true && row.at("ortho_scene").at("scenes")==6 &&
                    row.at("ortho_scene").at("previous_scenes")==4 && row.at("ortho_scene").at("projections")==5 &&
                    row.at("ortho_scene").at("paired").at("previous_scene")==1 &&
                    row.at("ortho_scene").at("paired").at("first_group_id")==0xA0000010u;
            if (row.at("type")=="domain" && row.at("domain")=="player_transform")
                player_domain=row.at("capacity")==player_transform_capacity && row.at("retained")==2 &&
                    row.at("validity")=="flags_declare_absent_fields";
            if (row.at("type")=="coverage") {
                missing=row.at("unavailable").size()>=7;
                require(row.at("projection_semantics")=="last_saved_world_production" &&
                    row.at("host_stick_units")=="Q15" && row.at("graphics_enum_domain")=="actual_rt64",
                    "projection and input/settings domain semantics are explicit");
                require(row.at("frame_valid_bits")==Json{{"layout",1},{"frame",2}},
                    "frame validity bits declared (layout and frame only)");
                require(!row.contains("draw_valid_bits"),"retired draw validity bits are not declared");
                require(row.at("shadow_semantics").at("source_fallback")==0x800A6D60u &&
                    row.at("shadow_semantics").at("fullframe_composite_args")==Json{0,0,304,228},
                    "optional shadow words declare their frame-end semantics");
                const auto& limits=row.at("limits");
                const auto limited=[&](const char* name) { return std::find(limits.begin(),limits.end(),name)!=limits.end(); };
                bk_coverage=row.at("retired_domains")==Json{{"draw","read_draw_retired_with_npc665_admit"},
                        {"bk_draw","native_de498_frame_retired"},
                        {"audio","native_audio_trace_retired_no_documented_consumer"}} &&
                    !row.contains("bk_draw_valid_bits") && !row.contains("bk_draw_collection") &&
                    limited("player_rows_recorded_only_when_matrix_trace_selected_windows_dev_preset") &&
                    std::find(row.at("unavailable").begin(),row.at("unavailable").end(),"bk_per_root_cpu_provenance")!=
                        row.at("unavailable").end();
                menu_coverage=row.at("menu_admission_retirement")==Json{{"version",2},{"reason","native_hook_observer_retired"}} &&
                    row.at("menu_guest_state_availability")==Json{"observed","unavailable","not_selected"} &&
                    limited("menu_admission_version2_native_hook_observer_retired_every_version1_field_null_not_zero") &&
                    limited("menu_text_event_history_retired_no_text_event_tracing_or_inference") &&
                    limited("menu_guest_state_is_read_only_sample_at_this_frame_row_phase_not_event_or_last_call_history") &&
                    limited("menu_guest_state_active_context_is_lexical_context_at_sample_not_last_option_call") &&
                    !limited("menu_admission_is_native_guest_thread_cumulative_counters_and_last_values_not_per_root");
                player_coverage=row.at("player_transform_flag_bits").at("prior_index_valid")==8 &&
                    row.at("player_matrix_encoding")=="f32_bits_hex_row_major" &&
                    limited("player_rows_are_rt64_cpu_draw_data_and_frame_map_after_processing_not_gpu_or_pixels") &&
                    limited("player_rows_join_guest_rings_by_time_only_no_guest_task_or_bk_frame_join") &&
                    limited("legacy_player_transform_and_projection_names_include_supplemental_owned_roots") &&
                    limited("players_collected_first_all_workloads_then_at_most64_actor_or_menu_model_roots") &&
                    limited("supplemental_roots_use_remaining_capacity_and_shorten_ring_time_retention") &&
                    !limited("legacy_player_words_null_or_absent_unless_legacy_player_bit_boundary_enabled");
            }
        }
        require(bk_coverage,"retired draw domains, the matrix-trace player-row limit and the BK provenance gap are declared");
        require(menu_coverage,"menu observer retirement and guest-state limits are declared");
        require(frame&&host&&graphics&&publication&&missing,"all allowlisted domains and explicit gaps");
        require(player_rows==3 && player_domain && player_coverage,"player rows: actual words, absent fields null, domain and coverage");
        require(frame_no_layout && frame_no_shadow,
            "unauthenticated or unavailable frame words serialize as null or absent");
        // Export twice retains the first file exactly and generates a distinct name.
        const auto before=tooie::platform::file_sha256(temp/result.filename);
        require(capture(19),"second capture accepted");
        const auto second=completion();
        require(second.success && second.filename!=result.filename,"unique second report");
        require(before==tooie::platform::file_sha256(temp/result.filename),"old report preserved");
        for(unsigned i=2;i<report_limit;++i) {
            require(capture(100+i),"bounded capture accepted");
            require(completion().success,"bounded capture completed");
        }
        require(!capture(200),"run limit enforced");
        require(completion().error=="report_limit","limit is explicit");
        stop();
        require(!detailed() && !report_folder_url(), "Stopped run retained detail or a folder request");

        // One synthetic full-capacity capture, never a gameplay performance claim.
        // Maximum-width numeric payloads also exercise the actual serialized byte cap.
        start(temp,"test-saturated");
        require(!detailed() && !RT64::tooiePlayerSink.load(), "Ordinary Play armed renderer inspection");
        constexpr auto maximum=std::numeric_limits<uint32_t>::max();
        constexpr auto minimum=std::numeric_limits<int32_t>::min();
        FrameRecord full_frame{};
        full_frame.phase=full_frame.epoch=full_frame.map=full_frame.pool_index=full_frame.view=
            full_frame.camera=full_frame.projection=full_frame.camera_active=full_frame.camera_latch=
            full_frame.bridge_poisoned=full_frame.control_slot=full_frame.bridge_next_block=maximum;
        full_frame.requested_period=full_frame.measured_period=full_frame.live_period=minimum;
        full_frame.valid=3; // Every frame word at full width.
        full_frame.shadow_valid=1; // The optional shadow object also bounds the worst frame row.
        full_frame.shadow_source_pc=full_frame.shadow_seen_epoch=full_frame.shadow_id=full_frame.shadow_group=
            full_frame.shadow_composite=full_frame.shadow_mode_open=full_frame.shadow_fault=maximum;
        full_frame.shadow_args.fill(maximum);
        // Largest observed menu guest-state snapshot. This is a numeric serialization bound only,
        // not a physically admitted game state or a policy fixture.
        full_frame.menu.availability=mw::Observed;
        full_frame.menu.selected=1;
        full_frame.menu.layout_version=1;
        full_frame.menu.state_address=0x80810000u; // Nonzero, aligned guest address.
        full_frame.menu.state_bytes=96;
        full_frame.menu.sample_phase=2; // End phase.
        full_frame.menu.raw_frame=maximum;
        for (auto& slot:full_frame.menu.slots) {
            slot={maximum,maximum,maximum,maximum,maximum}; // owner, frame, draws, fresh, emitted
        }
        full_frame.menu.active={maximum,maximum,maximum,maximum,
            maximum,maximum,maximum,maximum}; // valid, slot, owner, gfx, invocation, box, role, cut
        // The optional shadow_branch object also bounds the worst frame row.
        full_frame.shadow_branch_valid=1;
        full_frame.shadow_branch_frame=maximum;
        full_frame.shadow_cuts=maximum;
        full_frame.shadow_declined=maximum;
        HostRecord full_host{};
        full_host.width=full_host.height=full_host.wide=full_host.aspect=full_host.cutscene_aspect=
            full_host.resolution=full_host.output_rate=full_host.manual_hz=full_host.vsync=
            full_host.texture_filter=full_host.output_filter=full_host.stick_x=full_host.stick_y=minimum;
        full_host.published_aspect=full_host.guest_publication=full_host.buttons=full_host.flags=maximum;
        GraphicsRecord full_graphics{};
        full_graphics.kind=GraphicsRecord::ConfigApplied;
        full_graphics.task_sequence=full_graphics.data_ptr=full_graphics.data_size=
            full_graphics.swap_chain_rate=maximum;
        full_graphics.resolution=full_graphics.output_rate=full_graphics.manual_hz=
            full_graphics.texture_filter=full_graphics.output_filter=minimum;
        PublicationRecord full_publication{};
        full_publication.generation=full_publication.flags=maximum;
        const auto enqueue_begin=baseline::issue_evidence::detail::steady_us();
        for (size_t i=0;i<frame_capacity;++i) record(full_frame);
        for (size_t i=0;i<host_capacity;++i) record(full_host);
        for (size_t i=0;i<graphics_capacity;++i) record(full_graphics);
        for (size_t i=0;i<publication_capacity;++i) record(full_publication);
        RT64::TooiePlayerTransform full_player{};
        full_player.presentation=full_player.workload_id=full_player.previous_workload_id=
            std::numeric_limits<uint64_t>::max();
        full_player.weight=full_player.previous_weight=-std::numeric_limits<float>::max();
        full_player.workload_slot=full_player.previous_slot=full_player.flags=full_player.index=
            full_player.vertices=full_player.physical=full_player.previous_index=full_player.previous_group_id=
            full_player.previous_vertices=full_player.projection=maximum;
        full_player.group_id=TOOIE_BK_PLAYER_SLOT_ID_END-1u; // Widest label; every optional field present.
        RT64::TooiePlayerProjection full_projection{};
        full_projection.presentation=full_projection.workload_id=full_projection.previous_workload_id=
            std::numeric_limits<uint64_t>::max();
        full_projection.workload_slot=full_projection.previous_slot=full_projection.flags=full_projection.index=
            full_projection.group_id=full_projection.previous_index=maximum;
        observe_vsync(true, false);
        const auto summary_begin=baseline::issue_evidence::detail::steady_us();
        require(capture(200), "Ordinary capture failed");
        const auto summary_end=baseline::issue_evidence::detail::steady_us();
        require(!capture(201), "Ordinary capture was queued twice");
        const auto saved=completion();
        require(saved.success && saved.bytes <= summary_max_bytes &&
            saved.bytes == std::filesystem::file_size(temp/saved.filename) &&
            saved.filename.starts_with("issue-summary-"), "Ordinary file size or identity");
        const auto small_rows = read_report(temp/saved.filename);
        require(small_rows.size() == 2 && small_rows[0]["type"] == "issue_summary" &&
            small_rows[0]["schema"] == 1 && small_rows[0]["history"].size() == 4 &&
            small_rows[0]["last_swap_chain_vsync"]["enabled"] == true &&
            small_rows[0]["last_swap_chain_vsync"]["pending"] == false &&
            small_rows[1]["type"] == "completion" && small_rows[1]["complete"] == true,
            "Ordinary summary shape or completion");
        std::cout<<"synthetic_summary_caller_us="<<(summary_end-summary_begin)
            <<" synthetic_summary_bytes="<<saved.bytes<<'\n';
        enable_detail();
        require(detailed(), "Pre-Play request did not enable details");
        const auto player_enqueue_begin=baseline::issue_evidence::detail::steady_us();
        for (size_t i=0;i<player_transform_capacity;++i) record_player(&full_player,1,nullptr,0);
        for (size_t i=0;i<player_projection_capacity;++i) record_player(nullptr,0,&full_projection,1);
        const auto enqueue_end=baseline::issue_evidence::detail::steady_us();
        require(capture(202),"saturated capture accepted");
        const auto snapshot_end=baseline::issue_evidence::detail::steady_us();
        stop(); // No poll before shutdown: an accepted pending job must drain.
        const auto drain_end=baseline::issue_evidence::detail::steady_us();
        const auto drained=poll();
        require(drained.has_value() && drained->marker==202,"stop publishes accepted job completion before returning");
        require(!poll().has_value(),"shutdown completion delivered exactly once");
        require(drained->success,"raised cap holds every saturated domain, both player domains included");
        require(drained->bytes==std::filesystem::file_size(temp/drained->filename) &&
            drained->bytes<=report_max_bytes,"saturated actual bytes obey hard cap");
        const std::array<const char*,6> domain_names={"frame","host","graphics","publication",
            "player_transform","player_projection"};
        const std::array<size_t,6> expected_counts={frame_capacity,host_capacity,graphics_capacity,
            publication_capacity,player_transform_capacity,player_projection_capacity};
        std::array<size_t,6> serialized_counts{};
        size_t domain_count=0;
        std::ifstream saturated_file(temp/drained->filename);
        std::string saturated_line;
        Json saturated_footer;
        while (std::getline(saturated_file,saturated_line)) {
            const auto parsed=Json::parse(saturated_line);
            const auto type=parsed.at("type").get<std::string>();
            for (size_t i=0;i<domain_names.size();++i) {
                if (type==domain_names[i]) ++serialized_counts[i];
                if (type=="domain" && parsed.at("domain")==domain_names[i]) {
                    ++domain_count;
                    require(parsed.at("retained")==expected_counts[i],"saturated snapshot retains actual capacity");
                }
            }
            saturated_footer=parsed;
        }
        saturated_file.close();
        require(saturated_footer.at("type")=="completion" &&
            saturated_footer.at("complete")==drained->success,"shutdown report has final honest completion footer");
        if (drained->success) {
            require(domain_count==domain_names.size() && serialized_counts==expected_counts,
                "successful saturated export contains every retained record");
        } else {
            require(saturated_footer.at("error")=="byte_cap","saturated cap failure cannot claim successful truncation");
        }
        std::cout<<"synthetic_not_gameplay=1 ring_enqueue_us="<<
            ((summary_begin-enqueue_begin)+(enqueue_end-player_enqueue_begin))
            <<" capture_snapshot_enqueue_us="<<(snapshot_end-enqueue_end)
            <<" worker_export_drain_stop_us="<<(drain_end-snapshot_end)
            <<" worker_time_includes_startup_hash_wait=1 saturated_report_bytes="<<drained->bytes
            <<" saturated_report_success="<<drained->success<<" saturated_report_error="<<drained->error<<'\n';
        if (argc>1) {
            // Optional, explicitly requested fixture artifact; never a player profile.
            // The caller creates the output directory. Only this fixed synthetic basename may be replaced.
            const auto output=std::filesystem::path(argv[1]);
            require(std::filesystem::is_directory(output),"synthetic artifact output directory must exist");
            std::filesystem::copy_file(temp/drained->filename,output/"synthetic-saturated.jsonl",
                std::filesystem::copy_options::overwrite_existing);
        }

        // A full writer must report failure, and cannot write a successful completion footer.
        FILE* small=std::tmpfile();
        require(small!=nullptr,"temporary file");
        BoundedWriter limited(small,512);
        require(!limited.append(Json{{"type","oversized"},{"data",std::string(400,'a')}}),"byte cap refuses whole row");
        require(std::string(limited.error)=="byte_cap","byte cap explicit");
        require(limited.finish(false,limited.error),"failure footer has reserved room");
        require(limited.bytes<=512,"hard cap includes footer");
        std::rewind(small);
        char footer[256]{};
        require(std::fgets(footer,sizeof(footer),small)!=nullptr,"failed export retains footer");
        const auto failed_footer=Json::parse(footer);
        require(failed_footer.at("complete")==false && failed_footer.at("error")=="byte_cap",
            "cap failure cannot claim successful truncation");
        std::fclose(small);
        // Exclusive file creation never touches an existing report, including restart collisions.
        const auto occupied=temp/"occupied.jsonl";
        {std::ofstream file(occupied);file<<"original";}
        require(open_exclusive(occupied)==nullptr,"exclusive claim refuses existing file");
        std::ifstream original(occupied); std::string original_text; original>>original_text;
        require(original_text=="original","collision bytes preserved"); original.close();
        const auto collision=temp/"issue-evidence-collision-1-0.jsonl";
        {std::ofstream file(collision); file<<"old-report";}
        Job colliding_job{}; colliding_job.marker=300; colliding_job.ordinal=1; colliding_job.detailed=true;
        const auto claimed=export_job(colliding_job,temp,"collision","test","","");
        require(claimed.success && claimed.filename=="issue-evidence-collision-1-1.jsonl",
            "restart collision claims another unique name");
        std::ifstream old_report(collision); old_report>>original_text;
        require(original_text=="old-report","restart collision preserves prior report"); old_report.close();
        // Fresh empty report (no injected rows): the retired draw and bk_draw domains are declared in coverage and
        // never written as rows or domain envelopes. A complete footer means serialization only.
        {
            const auto empty_rows=read_report(temp/claimed.filename);
            require(empty_rows.front().at("schema")==6,"fresh empty report is schema 6");
            require(empty_rows.back().at("type")=="completion" && empty_rows.back().at("complete")==true,
                "fresh empty report footer");
            bool empty_retired=false;
            for (const auto& empty_row:empty_rows) {
                const auto type=empty_row.at("type").get<std::string>();
                require(type!="draw" && type!="bk_draw","no retired domain row");
                require(type!="domain" || (empty_row.at("domain")!="draw" && empty_row.at("domain")!="bk_draw"),
                    "no retired domain envelope");
                if (type=="coverage")
                    empty_retired=empty_row.at("retired_domains")==Json{{"draw","read_draw_retired_with_npc665_admit"},
                        {"bk_draw","native_de498_frame_retired"},
                        {"audio","native_audio_trace_retired_no_documented_consumer"}};
            }
            require(empty_retired,"a fresh report declares the retired domains");
        }
        std::ifstream sentinel(temp/"profile-sentinel"); sentinel>>original_text;
        require(original_text=="unchanged","unrelated profile sentinel preserved"); sentinel.close();
        // Non-directory log root is a fixed-code export failure, without leaking the path.
        start(occupied,"test");
        require(!report_folder_url(), "A file was offered as a report directory");
        require(capture(201),"worker handles bad root asynchronously");
        const auto failed=completion();
        require(!failed.success && failed.error=="file_create" && failed.filename.empty(),"file failure explicit/private");
        stop();
        const auto folder = temp / std::filesystem::path(u8"reports #100% \u00e9");
        std::filesystem::create_directory(folder);
        start(folder,"test");
        const auto uri = report_folder_url();
        require(uri && uri->starts_with("file://") && uri->ends_with("reports%20%23100%25%20%C3%A9"),
            "Report folder escaped its local path, lost Unicode or introduced a URI fragment");
        stop();
        // Every removal names a test-created file; no recursive deletion or application profile.
        for (const auto& entry:std::filesystem::directory_iterator(temp)) std::filesystem::remove(entry.path());
        std::filesystem::remove(temp);
        std::cout<<"issue evidence record sizes: "<<sizeof(FrameRecord)<<','
            <<sizeof(HostRecord)<<','<<sizeof(GraphicsRecord)<<','<<sizeof(PublicationRecord)
            <<" rings="<<ring_bytes<<'\n';
        return 0;
    } catch(const std::exception& e) {
        stop(); std::cerr<<e.what()<<'\n'; return 1;
    }
}
