// Included in the device owner only for the optional Windows test player.
// Keep normal observation sparse. Retain all call boundaries, even a skipped
// wait. Never write output inside a guest call or while submitting audio.
namespace opening {
using Clock = std::chrono::steady_clock;
using Microseconds = std::chrono::microseconds;
bool enabled = false; // Set before guest workers start, fixed until they join.
struct Output {
    unsigned long long offered = 0, kept = 0, chunks = 0, nonzero_chunks = 0;
    unsigned long long other_worker_chunks = 0;
    long long last_submit_us = 0;
    unsigned generation = 0;
};
Output output; // audio_mutex
// Compare only the running game thread during a positive wait. No guest
// addresses in the report, no writes to the guest or changes to priority.
static decltype(ultramodern::this_thread()) waiting_thread{}; // audio_mutex
struct Sample {
    const char* phase;
    unsigned map, count, elapsed_raw, goal_raw, sweeps;
    int thread, priority;
    long long wall_us;
    unsigned speed, revision, hz, queued_frames;
    bool playing;
    int master, music;
    Output totals;
};
std::array<Sample, 1280> rows{};
size_t used = 0;
bool overflow = false;
unsigned last_map = 0;
long long last_frame_us = 0;
std::atomic<unsigned> sweeps{0};

long long now_us() {
    return std::chrono::duration_cast<Microseconds>(Clock::now().time_since_epoch()).count();
}

void sample(uint8_t* rdram, unsigned point, unsigned first, unsigned second) {
    if (!enabled) return;
    static constexpr const char* phases[]{"frame", "load", "call", "positive", "satisfied", "return"};
    // A Frame-valid End is the last observed draw, never a guessed destination.
    // Guest callbacks run under the scheduler's single running-thread permit.
    if (point == 0) {
        const auto now = now_us();
        if (last_map == first && now - last_frame_us < 1000000) return;
        last_map = first;
        last_frame_us = now;
        first = 0;
    }
    if (used == rows.size() || point >= std::size(phases) || !ultramodern::this_thread()) {
        overflow = true;
        return;
    }
    const auto thread = osGetThreadId(rdram, 0);
    const auto priority = osGetThreadPri(rdram, 0);
    std::lock_guard guard(audio_mutex);
    if (point == 3) {
        if (waiting_thread) overflow = true;
        waiting_thread = ultramodern::this_thread();
    } else if (point == 5) {
        if (waiting_thread && waiting_thread != ultramodern::this_thread()) overflow = true;
        waiting_thread = 0;
    }
    const auto clock = tooie::guest_clock::applied();
    const auto count = osGetCount();
    const auto wall = now_us();
    const unsigned queued = audio ? SDL_GetQueuedAudioSize(audio) / 4u : 0;
    rows[used++] = {phases[point], last_map, count, first, second, sweeps.load(),
        thread, priority, wall, clock.rate, clock.revision, audio_frequency, queued,
        audio && SDL_GetAudioDeviceStatus(audio) == SDL_AUDIO_PLAYING,
        host::requested_master_volume(), host::requested_music_volume(), output};
}

void finish() {
    if (!enabled) return;
    for (size_t i = 0; i < used; ++i) {
        const auto& r = rows[i];
        const auto& o = r.totals;
        std::fprintf(stderr, "opening phase=%s last_map=%X count=%u elapsed_raw=%u goal_raw=%u sweeps=%u "
            "thread=%d priority=%d wall_us=%lld speed=%u revision=%u hz=%u queued_frames=%u playing=%d "
            "master=%d music=%d generation=%u offered=%llu kept=%llu chunks=%llu nonzero_chunks=%llu "
            "other_worker_chunks=%llu last_submit_us=%lld\n",
            r.phase, r.map, r.count, r.elapsed_raw, r.goal_raw, r.sweeps, r.thread, r.priority, r.wall_us,
            r.speed, r.revision, r.hz, r.queued_frames, int(r.playing), r.master, r.music, o.generation,
            o.offered, o.kept, o.chunks, o.nonzero_chunks, o.other_worker_chunks, o.last_submit_us);
    }
    std::fprintf(stderr, "opening rows=%zu invalid=%d\n", used, int(overflow));
}
}
