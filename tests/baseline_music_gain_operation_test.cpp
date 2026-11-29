// Baseline music gain operation fixture: standalone C++20, no TooieBaseline/RT64/runtime library link.
//
// Executes the actual canonical original bodies and the actual selected generated bodies of
// func_80025ED0 and func_800123BC from the private disposable output of
// tests/prepare_music_gain_fixture.py. Guest memory starts from the exact pinned boot.bin.
// The five boundary doubles are synthetic observations only: no real queue, audio manager,
// handler, thread, listening or native preference runs. Covered profile: FR0 o32 only.
// PASS does not prove audible music, preference publication, runtime/player or whole-F acceptance.
#include "recomp.h"
#include "music_fixture_facts.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

extern "C" {
void func_80026500(uint8_t* rdram, recomp_context* ctx);
void func_800A7D84(uint8_t* rdram, recomp_context* ctx);
void func_800A7840(uint8_t* rdram, recomp_context* ctx);
void func_800A5D1C(uint8_t* rdram, recomp_context* ctx);
void tooie_baseline_music_volume(uint8_t* rdram, recomp_context* ctx);
}

// The actual original bodies, renamed only so both subjects coexist in one translation unit.
#define func_80025ED0 music_original_volume
#define func_800123BC music_original_update
#include "music_original.inc"
#undef func_80025ED0
#undef func_800123BC
// The actual selected generated bodies.
#include "music_candidate.inc"

namespace {

constexpr uint32_t KSEG0_BASE = 0x80000000u;
constexpr size_t RAM_BYTES = 16u * 1024u * 1024u;
constexpr uint32_t RAM_END = KSEG0_BASE + uint32_t(RAM_BYTES);
constexpr uint32_t STACK = MUSIC_FIXTURE_STACK;
constexpr uint32_t CALLER_HOME_BYTES = 16u;
constexpr uint32_t FRAME_LOW = STACK - MUSIC_MAX_FRAME_BYTES;
constexpr uint32_t FRAME_HIGH = STACK + CALLER_HOME_BYTES;
constexpr uint32_t RETURN_ADDRESS = 0x80045678u;

constexpr unsigned PLAYER_COUNT = 6u;
constexpr uint32_t RECORD_BYTES = 0x274u;
constexpr uint32_t PLAYER_OFFSET = 0x1E0u;
constexpr uint32_t QUEUE_OFFSET = 0x48u;
constexpr uint32_t VOLUME_EVENT_TYPE = 10u;
constexpr uint32_t RECORD_END = MUSIC_RECORD_BASE + PLAYER_COUNT * RECORD_BYTES;
constexpr uint32_t IMAGE_END = MUSIC_IMAGE_ORIGIN + MUSIC_IMAGE_BYTES;

// Accessed fields: six s16 last_req (+0), u32 valid (+12), u32 last_percent (+16). The measured state may be larger;
// it is never a larger write allowance.
constexpr uint32_t STATE_FIELD_BYTES = 20u;
static_assert(MUSIC_STATE_BYTES >= STATE_FIELD_BYTES, "measured state covers last_req[6], valid and last_percent");
// The preparer measures the maximum of the selected candidate frames and the original reference frames (40/24):
// an 8-aligned o32 frame that covers the original bodies; the window placement asserts below bound it.
static_assert(MUSIC_MAX_FRAME_BYTES % 8u == 0u && MUSIC_MAX_FRAME_BYTES >= 40u,
              "measured maximum guest frame: 8-aligned and at least the original 40-byte frame");
static_assert(MUSIC_STATE_ADDRESS % 4u == 0u && MUSIC_IMAGE_ORIGIN % 4u == 0u, "word-aligned image and state");
static_assert(MUSIC_IMAGE_ORIGIN >= KSEG0_BASE && MUSIC_IMAGE_BYTES <= RAM_END - MUSIC_IMAGE_ORIGIN,
              "pinned image fits the fixture's 16 MiB RDRAM");
static_assert(MUSIC_STATE_ADDRESS >= MUSIC_IMAGE_ORIGIN && MUSIC_STATE_BYTES <= IMAGE_END - MUSIC_STATE_ADDRESS,
              "owned state lies inside the pinned image");
static_assert(IMAGE_END <= FRAME_LOW && FRAME_HIGH <= RAM_END,
              "pinned image is disjoint from the guest frame and caller home");
static_assert(MUSIC_RECORD_BASE >= KSEG0_BASE && RECORD_END <= MUSIC_IMAGE_ORIGIN,
              "synthetic records are disjoint from the image and stack");

std::vector<uint8_t> memory(RAM_BYTES);
uint8_t* const rdram = memory.data();
std::vector<uint8_t> pinned_image;

enum class Kind { query, draw, cleanup, post };

// One observed boundary call. Only declared formal arguments carry meaning.
struct Event {
    Kind kind = Kind::query;
    uint32_t queue = 0;   // post a0
    uint32_t delay = 0;   // post a2
    uint32_t flags = 0;   // post a3
    int32_t volume = 0;   // post event +4, signed16 payload
    uint32_t type = 0;    // post event +0
    uint32_t mode = 0;    // draw a0
    bool operator==(const Event&) const = default;
};

std::vector<Event> trace;
int32_t preference_percent = 100;  // the getter's declared scalar return
int32_t query_result = 0;          // the query's declared scalar return
bool refuse_posts = false;         // synthetic delivery refusal observation
uint32_t poison_seed = 0;
unsigned getter_calls = 0;
unsigned delivered_posts = 0;
unsigned invocations = 0;
unsigned cases = 0;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Guest addresses travel through sign-extended gprs, as generated code holds them.
gpr guest(uint32_t address) {
    return gpr(int64_t(int32_t(address)));
}

size_t rdram_offset(uint32_t address) {
    require(address >= KSEG0_BASE && address <= RAM_END, "guest address inside fixture RDRAM");
    return size_t(address - KSEG0_BASE);
}

uint32_t load_word(uint32_t address) {
    return uint32_t(MEM_W(0, guest(address)));
}

int16_t load_half(uint32_t address) {
    return int16_t(MEM_H(0, guest(address)));
}

void store_half(uint32_t address, int16_t value) {
    MEM_H(0, guest(address)) = value;
}

void store_byte(uint32_t address, uint8_t value) {
    MEM_BU(0, guest(address)) = value;
}

uint32_t player(unsigned slot) {
    return MUSIC_RECORD_BASE + slot * RECORD_BYTES + PLAYER_OFFSET;
}

int16_t last_request(unsigned slot) {
    return load_half(MUSIC_STATE_ADDRESS + 2u * slot);
}

uint32_t valid_mask() {
    return load_word(MUSIC_STATE_ADDRESS + 12u);
}

uint32_t last_percent() {
    return load_word(MUSIC_STATE_ADDRESS + 16u);
}

// Assertion oracle only, never an executed subject: the expected signed16 post of a request.
int16_t expected_scaled(int32_t request, int32_t gain) {
    const int32_t clamped_gain = std::clamp(gain, 0, 100);
    const int32_t low16_request = int16_t(request);
    return int16_t(low16_request * clamped_gain / 100);
}

Event post_event(uint32_t player_address, int16_t volume) {
    return Event{.kind = Kind::post,
                 .queue = player_address + QUEUE_OFFSET,
                 .delay = 0u,
                 .flags = 0u,
                 .volume = volume,
                 .type = VOLUME_EVENT_TYPE};
}

Event query_event() {
    return Event{.kind = Kind::query};
}

Event draw_event() {
    return Event{.kind = Kind::draw, .mode = 0u};
}

Event cleanup_event() {
    return Event{.kind = Kind::cleanup};
}

bool trace_is(std::initializer_list<Event> expected) {
    return std::equal(trace.begin(), trace.end(), expected.begin(), expected.end());
}

uint64_t fnv1a64(const std::vector<uint8_t>& bytes) {
    uint64_t value = 0xCBF29CE484222325ull;
    for (const uint8_t byte : bytes) {
        value ^= byte;
        value *= 0x100000001B3ull;
    }
    return value;
}

void load_pinned_image() {
    std::ifstream stream(MUSIC_IMAGE_PATH, std::ios::binary);
    require(stream.is_open(), "open the pinned boot.bin named by the fixture facts");
    pinned_image.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    require(pinned_image.size() == MUSIC_IMAGE_BYTES, "pinned image size");
    require(fnv1a64(pinned_image) == MUSIC_IMAGE_FNV1A64, "pinned image content checksum");
}

// Behaviorally consumed initial fields only: valid gates which last_req are ever read; last_percent 100 is the
// default-gain no-republish baseline. Unread request slots need no initializer approval.
void require_initial_state() {
    require(valid_mask() == 0u, "image initializer: valid is zero");
    require(last_percent() == 100u, "image initializer: last_percent is 100");
}

// Fresh guest memory from the exact pinned image (guest byte order), then the actual initial state is asserted.
void reset() {
    std::fill(memory.begin(), memory.end(), uint8_t(0xA5));  // synthetic fill outside the image
    for (size_t index = 0; index < pinned_image.size(); ++index) {
        store_byte(MUSIC_IMAGE_ORIGIN + uint32_t(index), pinned_image[index]);
    }
    require_initial_state();

    trace.clear();
    preference_percent = 100;
    query_result = 0;
    refuse_posts = false;
    getter_calls = 0;
    delivered_posts = 0;
}

void clear_observations() {
    trace.clear();
    getter_calls = 0;
    delivered_posts = 0;
}

constexpr std::array<gpr recomp_context::*, 12> saved_gprs{
    &recomp_context::r16, &recomp_context::r17, &recomp_context::r18, &recomp_context::r19,
    &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r29, &recomp_context::r30, &recomp_context::r31};

constexpr std::array<fpr recomp_context::*, 12> saved_fprs{
    &recomp_context::f20, &recomp_context::f21, &recomp_context::f22, &recomp_context::f23,
    &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};

// o32 caller-saved registers that a boundary service may leave undefined.
constexpr std::array<gpr recomp_context::*, 17> volatile_gprs{
    &recomp_context::r1, &recomp_context::r2, &recomp_context::r3, &recomp_context::r4,
    &recomp_context::r5, &recomp_context::r6, &recomp_context::r7, &recomp_context::r8,
    &recomp_context::r9, &recomp_context::r10, &recomp_context::r11, &recomp_context::r12,
    &recomp_context::r13, &recomp_context::r14, &recomp_context::r15, &recomp_context::r24,
    &recomp_context::r25};

constexpr std::array<fpr recomp_context::*, 10> volatile_fprs{
    &recomp_context::f0, &recomp_context::f2, &recomp_context::f4, &recomp_context::f6,
    &recomp_context::f8, &recomp_context::f10, &recomp_context::f12, &recomp_context::f14,
    &recomp_context::f16, &recomp_context::f18};

// Poison volatile state so a subject cannot rely on a value the real service would not preserve.
void poison_volatile(recomp_context* context) {
    uint32_t index = 0;
    for (const auto reg : volatile_gprs) {
        context->*reg = guest((0x0BAD0100u + index) ^ poison_seed);
        ++index;
    }
    index = 0;
    for (const auto reg : volatile_fprs) {
        (context->*reg).u64 = 0xF00DF00D00000000ull | ((0x200u + index) ^ poison_seed);
        ++index;
    }
}

// Only the measured frame plus the caller's 16-byte home area and the owned state's accessed fields may change.
void require_memory_preserved(const std::vector<uint8_t>& before) {
    std::array<std::pair<size_t, size_t>, 2> allowed{{
        {rdram_offset(FRAME_LOW), rdram_offset(FRAME_HIGH)},
        {rdram_offset(MUSIC_STATE_ADDRESS), rdram_offset(MUSIC_STATE_ADDRESS + STATE_FIELD_BYTES)},
    }};
    std::sort(allowed.begin(), allowed.end());

    size_t cursor = 0;
    for (const auto& [begin, end] : allowed) {
        if (begin > cursor) {
            require(std::memcmp(memory.data() + cursor, before.data() + cursor, begin - cursor) == 0,
                    "guest write outside the frame, caller home and owned state");
        }
        cursor = std::max(cursor, end);
    }
    require(std::memcmp(memory.data() + cursor, before.data() + cursor, memory.size() - cursor) == 0,
            "guest write above the frame, caller home and owned state");
}

// Calls one subject with canonical saved registers, then checks the o32 callee contract.
void invoke(recomp_func_t* subject, uint32_t a0 = 0, int32_t a1 = 0, uint32_t seed = 0,
            bool a1_high_junk = false) {
    recomp_context context{};
    for (size_t index = 0; index < saved_gprs.size(); ++index) {
        context.*saved_gprs[index] = guest(0x81230000u + 4u * uint32_t(index));
    }
    for (size_t index = 0; index < saved_fprs.size(); ++index) {
        (context.*saved_fprs[index]).u64 = 0xCAFEBABE12340000ull + index;
    }

    context.r4 = guest(a0);
    context.r5 = guest(uint32_t(a1));
    if (a1_high_junk) {
        // Non-canonical upper half: only the low16 request may be consumed.
        context.r5 = gpr(0x1234567800000000ull | uint32_t(a1));
    }
    context.r6 = guest(0x66770000u ^ seed);
    context.r7 = guest(0x77880000u ^ seed);
    context.r8 = guest(0x88990000u ^ seed);
    context.r9 = guest(0x99AA0000u ^ seed);
    context.r29 = guest(STACK);
    context.r31 = guest(RETURN_ADDRESS);
    context.status_reg = 0xFF01u;
    context.mips3_float_mode = 0;  // FR0: the historically covered profile
    context.f_odd = &context.f0.u32h;

    // The copy's f_odd still names the live context's f0; it is never compared.
    const recomp_context before = context;
    const std::vector<uint8_t> memory_before = memory;
    poison_seed = seed;

    subject(rdram, &context);

    for (const auto reg : saved_gprs) {
        require(context.*reg == before.*reg, "callee-saved GPR, SP and RA preserved");
    }
    for (const auto reg : saved_fprs) {
        require((context.*reg).u64 == (before.*reg).u64, "callee-saved FPR preserved");
    }
    require(context.status_reg == before.status_reg && context.mips3_float_mode == before.mips3_float_mode,
            "status and FR mode preserved");
    require(context.f_odd == &context.f0.u32h, "self-owned FR0 f_odd mapping preserved");
    require_memory_preserved(memory_before);
    ++invocations;
}

void check_one_post(uint32_t owner, int16_t volume) {
    require(trace.size() == 1u && trace[0] == post_event(owner, volume),
            "exact single queue post fields and arguments");
}

void send(unsigned slot, int32_t request) {
    invoke(func_80025ED0, player(slot), request);
}

// func_800123BC has no consumed result at its original caller, so its v0 is never compared.
void update(uint32_t seed = 0) {
    invoke(func_800123BC, 0, 0, seed);
}

void neutral_and_scaling() {
    const std::array<int32_t, 8> requests{
        -32768, -1, 0, 1, 32767,
        int32_t(0x12348001u), int32_t(0x7FFF8000u), int32_t(0xFFFF7FFFu)};
    for (const int32_t request : requests) {
        for (const bool high_junk : {false, true}) {
            reset();
            invoke(music_original_volume, player(2), request, 0x1234u, high_junk);
            const std::vector<Event> original_trace = trace;

            reset();
            invoke(func_80025ED0, player(2), request, 0x1234u, high_junk);
            require(trace == original_trace, "100 percent actual-body differential");
            require(getter_calls == 1u, "one preference sample per admitted request");
            require(valid_mask() == (1u << 2), "slot 2 request recorded");
            require(last_request(2) == int16_t(request), "explicit low16 request truncation");

            for (const int32_t gain : {50, 0, -1, 101}) {
                reset();
                preference_percent = gain;
                send(2, request);
                check_one_post(player(2), expected_scaled(request, gain));
                require(getter_calls == 1u, "one preference sample");
                require(last_request(2) == int16_t(request), "cached request stays unscaled");
            }
            ++cases;
        }
    }
}

void exact_membership() {
    for (unsigned slot = 0; slot < PLAYER_COUNT; ++slot) {
        reset();
        preference_percent = 50;
        send(slot, 12345);
        check_one_post(player(slot), expected_scaled(12345, 50));
        require(valid_mask() == (1u << slot), "each exact player is admitted");
        require(last_request(slot) == 12345, "each exact player caches its request");
        require(getter_calls == 1u, "one preference sample per admitted request");
        ++cases;
    }

    const std::array<uint32_t, 4> nonmembers{
        player(0) - 1u, player(0) + 1u, player(PLAYER_COUNT - 1u) + RECORD_BYTES, 0x80230000u};
    for (const uint32_t owner : nonmembers) {
        reset();
        preference_percent = 0;
        invoke(func_80025ED0, owner, int32_t(0x12348001u));
        check_one_post(owner, int16_t(0x8001u));
        require(getter_calls == 0u, "nonmember samples no preference");
        require(valid_mask() == 0u && last_percent() == 100u, "nonmember leaves owned state untouched");
        for (unsigned slot = 0; slot < PLAYER_COUNT; ++slot) {
            require(last_request(slot) == 0, "nonmember cannot change any cached request");
        }
        ++cases;
    }
}

void unchanged_boundary() {
    for (const int32_t result : {0, 1, -7}) {
        for (const uint32_t seed : {0x13579u, 0x24680u}) {
            reset();
            query_result = result;
            invoke(music_original_update, 0, 0, seed);
            const std::vector<Event> original_trace = trace;

            reset();
            query_result = result;
            update(seed);
            require(trace == original_trace, "unchanged boundary formal-call differential");
            require(getter_calls == 1u, "one preference sample per update");
            require(!trace.empty() && trace.front() == query_event(), "query comes first");
            if (result != 0) {
                require(trace.size() == 3u && trace[1] == draw_event() && trace[2] == cleanup_event(),
                        "draw(0) then cleanup after a nonzero query");
            } else {
                require(trace.size() == 2u && trace[1] == cleanup_event(), "cleanup also follows a zero query");
            }
            require(valid_mask() == 0u && last_percent() == 100u, "unchanged gain mutates no owned state");
            ++cases;
        }
    }
}

void republish_and_pending() {
    reset();
    preference_percent = 50;
    update();
    require(trace_is({query_event(), cleanup_event()}), "changed gain with no valid players posts nothing");
    require(last_percent() == 50u && valid_mask() == 0u, "changed gain is recorded without requests");
    ++cases;

    reset();
    for (unsigned slot = 0; slot < PLAYER_COUNT; ++slot) {
        send(slot, int32_t(slot + 1u) * 1001);
    }
    require(valid_mask() == 63u, "all six request bits");

    clear_observations();
    update();
    require(trace_is({query_event(), cleanup_event()}) && getter_calls == 1u, "default 100 percent: no republish");

    clear_observations();
    preference_percent = 50;
    update();
    require(trace.size() == PLAYER_COUNT + 2u && getter_calls == 1u && last_percent() == 50u,
            "one-sample six-player republish");
    for (unsigned slot = 0; slot < PLAYER_COUNT; ++slot) {
        require(trace[slot] == post_event(player(slot), expected_scaled(int32_t(slot + 1u) * 1001, 50)),
                "ascending valid-only cached republish");
    }
    require(trace[PLAYER_COUNT] == query_event() && trace[PLAYER_COUNT + 1u] == cleanup_event(),
            "republish precedes the original query and cleanup");

    clear_observations();
    update();
    require(trace_is({query_event(), cleanup_event()}) && getter_calls == 1u, "same gain suppresses repeat posts");
    ++cases;

    reset();
    send(0, 12345);
    send(5, -23457);
    // Declared test setup: the original pending-volume field of record 0 changes after its request.
    store_half(MUSIC_RECORD_BASE, int16_t(-30000));
    clear_observations();
    preference_percent = 50;
    update();
    require(trace.size() == 4u && getter_calls == 1u && valid_mask() == 33u, "only valid players republished");
    require(trace[0] == post_event(player(0), expected_scaled(12345, 50)) &&
                trace[1] == post_event(player(5), expected_scaled(-23457, 50)),
            "pending original cache cannot replace the last request or double scale");
    require(last_request(0) == 12345 && last_request(5) == -23457, "cached requests stay unscaled");
    require(load_half(MUSIC_RECORD_BASE) == -30000, "original pending field preserved");
    ++cases;
}

void refused_request() {
    reset();
    refuse_posts = true;
    send(3, -12345);
    check_one_post(player(3), -12345);
    require(delivered_posts == 0u && valid_mask() == 8u && last_request(3) == -12345,
            "refusal retains the requested value without claiming delivery");

    clear_observations();
    update();
    require(trace_is({query_event(), cleanup_event()}) && delivered_posts == 0u, "no retry at the same gain");

    clear_observations();
    preference_percent = 50;
    update();
    require(trace.size() == 3u && trace[0] == post_event(player(3), expected_scaled(-12345, 50)) &&
                delivered_posts == 0u,
            "changed gain makes one new request, no retry loop");

    clear_observations();
    update();
    require(trace_is({query_event(), cleanup_event()}), "refused republish is not retried");
    ++cases;
}

} // namespace

extern "C" void tooie_baseline_music_volume(uint8_t*, recomp_context* context) {
    // No formal arguments. Observation: one native preference sample.
    ++getter_calls;
    poison_volatile(context);
    // Declared scalar return.
    context->r2 = guest(uint32_t(preference_percent));
}

extern "C" void func_80026500(uint8_t* rdram, recomp_context* context) {
    // Capture queue, event, delay and flags before any poisoning.
    const uint32_t queue = uint32_t(context->r4);
    const uint32_t event = uint32_t(context->r5);
    const uint32_t delay = uint32_t(context->r6);
    const uint32_t flags = uint32_t(context->r7);
    require(event % 8u == 0u, "original volume event is eight-byte aligned");
    const uint16_t type = uint16_t(MEM_H(0, guest(event)));
    const int16_t volume = int16_t(MEM_H(4, guest(event)));

    // Observation. Refusal is synthetic: it only withholds the delivered count.
    trace.push_back(Event{.kind = Kind::post,
                          .queue = queue,
                          .delay = delay,
                          .flags = flags,
                          .volume = volume,
                          .type = type});
    if (!refuse_posts) {
        ++delivered_posts;
    }

    poison_volatile(context);
    // Declared void: no return value.
}

extern "C" void func_800A7D84(uint8_t*, recomp_context* context) {
    // No formal arguments are given meaning.
    trace.push_back(query_event());
    poison_volatile(context);
    // Declared scalar return.
    context->r2 = guest(uint32_t(query_result));
}

extern "C" void func_800A7840(uint8_t*, recomp_context* context) {
    // Draw consumes only its mode argument, which the original caller passes as zero.
    const uint32_t mode = uint32_t(context->r4);
    require(mode == 0u, "original draw mode argument is zero");
    trace.push_back(Event{.kind = Kind::draw, .mode = mode});
    poison_volatile(context);
}

extern "C" void func_800A5D1C(uint8_t*, recomp_context* context) {
    // No formal arguments are given meaning.
    trace.push_back(cleanup_event());
    poison_volatile(context);
}

int main() {
    try {
        load_pinned_image();
        neutral_and_scaling();
        exact_membership();
        unchanged_boundary();
        republish_and_pending();
        refused_request();
        std::cout << "PASS baseline music gain operation fixture: actual original and selected bodies, FR0, "
                  << "synthetic boundary doubles; cases=" << cases << " invocations=" << invocations
                  << "; func_800123BC v0 not compared (no consumed result)" << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL baseline music gain operation fixture: " << error.what() << '\n';
        return 1;
    }
}
