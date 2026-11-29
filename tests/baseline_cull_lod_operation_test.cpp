// Focused actual cull/LOD operation fixture: semantic runner for the ten extracted authored bodies.
//
// Subjects (generated includes only, byte-unchanged):
//   - the eight owners func_800DD214, func_800DD2E8, func_800DD37C, func_800DDC28, func_800DDD14, func_800DDDC4,
//     func_800DDF14 and func_800DDFA0 (cull_fixture_owners.inc, namespace candidate);
//   - the shared helpers tooie_bk_lod_distance and tooie_bk_bbox_visible (cull_fixture_helpers.inc, namespace
//     actual_helpers).
// Instrumentation, not provider binding evidence: two candidate-name forwarders record each helper call and invoke
// the unchanged actual_helpers:: body with the same rdram/context. They implement no return, policy, guest write or
// context adjustment.
// Boundaries, never subjects:
//   - the 13 original services are extern-C typed deterministic doubles. Each checks rdram, SP and argument words,
//     records literal arguments, writes only its declared output vector with a scripted literal value (the distance
//     and predicate services also write one fixture side-effect word), poisons volatile registers and sets only its
//     genuine return convention. No original math, geometry, visibility or LOD algorithm runs here;
//   - func_800DE2A4 is the same-image component boundary double. It records; in two bounded cases it invokes one
//     known second actual owner on one known synthetic node. It walks no graph and models no dispatcher or table;
//   - get_function throws: no dynamic provider exists.
// RAM: synthetic 16 MiB, word-swapped, holding the authenticated authored image at its origin plus synthetic node,
// context, buffer, vector and side-effect words. No original game bytes or assets.
// Float mappings: FR0 (f_odd -> f0.u32h) and FR1 (f_odd -> f1.u32l, mips3_float_mode 1, status FR bit).
// Not claimed: native runtime mapping, original table routes, RT64, pixels, a player, original math, the full graph
// or renderer. The stack bound is a finite two-active-owner fixture shape, not a game recursion maximum.

#include "recomp.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "cull_fixture_layout.h"

// Global extern-C boundaries: the 13 original services, then the func_800DE2A4 component boundary.
#include "cull_fixture_externals.inc"

static_assert(CULL_FIXTURE_OWNER_COUNT == 8u, "eight actual owners");
static_assert(CULL_FIXTURE_HELPER_COUNT == 2u, "two actual helpers");
static_assert(CULL_FIXTURE_SUBJECT_COUNT == 10u, "ten actual subjects");
static_assert(CULL_FIXTURE_ORIGINAL_SERVICE_COUNT == 13u, "thirteen original services");
static_assert(CULL_FIXTURE_COMPONENT_BOUNDARY_COUNT == 1u, "one component boundary");
static_assert(CULL_FIXTURE_MAX_ACTIVE_OWNERS == 2u, "finite two-active-owner fixture shape");
static_assert(CULL_FIXTURE_INCOMING_HOME_BYTES == 16u, "o32 incoming home bytes");
static_assert(CULL_FIXTURE_STACK_BYTES % 16u == 0u, "aligned fixture stack shape");
static_assert(CULL_FIXTURE_STACK_BYTES ==
                  (2u * CULL_FIXTURE_MAX_OWNER_FRAME_BYTES + CULL_FIXTURE_MAX_HELPER_FRAME_BYTES + 15u) / 16u * 16u,
              "stack shape is align16(2 * max owner frame + max helper frame)");
static_assert(CULL_FIXTURE_GUARDED_STACK_BYTES == CULL_FIXTURE_STACK_BYTES + CULL_FIXTURE_INCOMING_HOME_BYTES,
              "guarded stack adds the incoming home bytes");
static_assert(CULL_FIXTURE_DIRECT_STACK_BYTES <= CULL_FIXTURE_STACK_BYTES, "direct chain inside the fixture shape");
static_assert(CULL_FIXTURE_RELOCATION_COUNT == 0u, "root measured zero RELOC uses in the ten actual bodies");

// Root measured no relocation use: any generated row contradicts that and refuses to compile.
#define CULL_FIXTURE_RELOCATION(index, base, bytes) static_assert((index) != (index), "unexpected relocation row");
#include "cull_fixture_relocations.inc"
#undef CULL_FIXTURE_RELOCATION

using GuestFunction = void (*)(uint8_t*, recomp_context*);

// The recording forwarder used by the two candidate-name helper wrappers (defined below).
void forward_helper(uint8_t* rdram, recomp_context* context, const char* name, GuestFunction actual_body);

namespace actual_helpers {
#include "cull_fixture_helpers.inc"
}  // namespace actual_helpers

namespace candidate {
#include "cull_fixture_declarations.inc"

// Recording forwarders only: the same rdram/context goes into the unchanged actual helper body.
RECOMP_FUNC void tooie_bk_lod_distance(uint8_t* rdram, recomp_context* ctx) {
    forward_helper(rdram, ctx, "tooie_bk_lod_distance", actual_helpers::tooie_bk_lod_distance);
}

RECOMP_FUNC void tooie_bk_bbox_visible(uint8_t* rdram, recomp_context* ctx) {
    forward_helper(rdram, ctx, "tooie_bk_bbox_visible", actual_helpers::tooie_bk_bbox_visible);
}

#include "cull_fixture_owners.inc"
}  // namespace candidate

// ---- Failure kinds, each reported distinctly ----
struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct ArgumentMisuse : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct UnknownCall : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct DepthRefused : std::runtime_error {
    using std::runtime_error::runtime_error;
};
struct ChildCountMismatch : std::runtime_error {
    uint32_t actual;
    uint32_t expected;
    ChildCountMismatch(const std::string& why, uint32_t actual_count, uint32_t expected_count)
        : std::runtime_error(why), actual(actual_count), expected(expected_count) {}
};
// A deliberate test observation boundary at one named service; not a game failure and not a normal return.
struct ServiceStop : std::runtime_error {
    std::string service;
    explicit ServiceStop(const std::string& name)
        : std::runtime_error("deliberate ServiceStop at " + name), service(name) {}
};

std::string hex_word(uint32_t value) {
    char text[16];
    std::snprintf(text, sizeof text, "%08X", value);
    return std::string(text);
}

std::string hex_list(const std::vector<uint32_t>& words) {
    std::string text;
    for (size_t index = 0u; index < words.size(); ++index) {
        if (index != 0u) {
            text += " ";
        }
        text += hex_word(words[index]);
    }
    return text;
}

void require(bool condition, const std::string& why) {
    if (!condition) {
        throw Fail(why);
    }
}

// ---- Synthetic RAM layout ----
constexpr uint32_t RAM_BASE = 0x80000000u;
constexpr uint32_t RAM_BYTES = 0x01000000u;
constexpr uint32_t WORD_BYTES = 4u;
constexpr uint32_t HALFWORD_BYTES = 2u;
constexpr uint32_t VECTOR_WORDS = 3u;
constexpr uint32_t VECTOR_BYTES = 12u;
constexpr uint32_t HALF_TRIPLE_BYTES = 6u;

// Original data views: generated addresses with generated source-backed offsets.
constexpr uint32_t DATA_CONTEXT = CULL_FIXTURE_DATA_D_8012C948;
constexpr uint32_t CONTEXT_SCALE = DATA_CONTEXT + CULL_CONTEXT_SCALE_OFFSET;
constexpr uint32_t CONTEXT_POSITION = DATA_CONTEXT + CULL_CONTEXT_POSITION_POINTER_OFFSET;
constexpr uint32_t CONTEXT_ANIMATION = DATA_CONTEXT + CULL_CONTEXT_ANIMATION_POINTER_OFFSET;
constexpr uint32_t DATA_ORDINAL = CULL_FIXTURE_DATA_D_8012CA38;
constexpr uint32_t ORDINAL_REQUESTED = DATA_ORDINAL + CULL_ORDINAL_REQUESTED_OFFSET;
constexpr uint32_t ORDINAL_RUNNING = DATA_ORDINAL + CULL_ORDINAL_RUNNING_OFFSET;
constexpr uint32_t DATA_BONE_SCRATCH = CULL_FIXTURE_DATA_D_8012CE58;
constexpr uint32_t DATA_REFERENCE_POINT = CULL_FIXTURE_DATA_D_8012CE98;
constexpr uint32_t DATA_LOD_MATRIX_POINT = CULL_FIXTURE_DATA_D_8012CF60;
constexpr uint32_t DATA_LOD_SCALE_POINT = CULL_FIXTURE_DATA_D_8012CF70;
constexpr uint32_t DATA_LOD_POSITION_POINT = CULL_FIXTURE_DATA_D_8012CF80;

static_assert(CULL_CONTEXT_ANIMATION_POINTER_OFFSET + WORD_BYTES <= CULL_FIXTURE_VIEW_BYTES_D_8012C948,
              "consumed context fields lie inside the source view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CA38 == 4u, "ordinal pair view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CE58 == 0u, "address-only bone scratch view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CE98 == VECTOR_BYTES, "reference vector view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CF60 == VECTOR_BYTES, "matrix point vector view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CF70 == VECTOR_BYTES, "scaled point vector view");
static_assert(CULL_FIXTURE_VIEW_BYTES_D_8012CF80 == VECTOR_BYTES, "positioned point vector view");

// Synthetic fixture words: above every original data view, below the authored image.
constexpr uint32_t SYNTHETIC_BEGIN = 0x80400000u;
constexpr uint32_t NODE_PRIMARY = 0x80400000u;
constexpr uint32_t NODE_NESTED = 0x80401000u;
constexpr uint32_t NODE_THIRD = 0x80402000u;
constexpr uint32_t BUFFERS = 0x80410000u;
constexpr uint32_t BUFFER_GFX = 0x80500000u;
constexpr uint32_t BUFFER_MTX = 0x80510000u;
constexpr uint32_t POSITION_VECTOR = 0x80420000u;
constexpr uint32_t ALTERNATE_POSITION_VECTOR = 0x80420010u;
constexpr uint32_t ANIMATION_LIST = 0x80430000u;
constexpr uint32_t BONE_MATRIX = 0x80440000u;
constexpr uint32_t EFFECT_DISTANCE_WORD = 0x80450000u;
constexpr uint32_t EFFECT_BOX_PREDICATE_WORD = 0x80450004u;
constexpr uint32_t EFFECT_SPHERE_PREDICATE_WORD = 0x80450008u;
constexpr uint32_t NODE_HEADER_TYPE = 0x0000C0DEu;
constexpr uint32_t NODE_HEADER_SIBLING = 0x00000000u;
constexpr uint32_t STACK_TOP = 0x80700000u;
constexpr uint32_t STACK_LOW = STACK_TOP - CULL_FIXTURE_STACK_BYTES;
constexpr uint32_t STACK_HIGH = STACK_TOP + CULL_FIXTURE_INCOMING_HOME_BYTES;
constexpr uint32_t CANARY_BYTES = 256u;
constexpr uint32_t CANARY_LOW = STACK_LOW - CANARY_BYTES;
constexpr uint32_t CANARY_HIGH = STACK_HIGH + CANARY_BYTES;
constexpr uint8_t CANARY = 0xA5u;
constexpr uint32_t SYNTHETIC_RETURN_ADDRESS = 0x80700F00u;
constexpr uint32_t NESTED_RETURN_ADDRESS = 0x80700F40u;

static_assert(DATA_CONTEXT + CULL_FIXTURE_VIEW_BYTES_D_8012C948 <= SYNTHETIC_BEGIN, "context view below synthetic words");
static_assert(DATA_ORDINAL + WORD_BYTES <= SYNTHETIC_BEGIN, "ordinal view below synthetic words");
static_assert(DATA_BONE_SCRATCH < SYNTHETIC_BEGIN, "bone scratch address below synthetic words");
static_assert(DATA_REFERENCE_POINT + VECTOR_BYTES <= SYNTHETIC_BEGIN, "reference vector below synthetic words");
static_assert(DATA_LOD_MATRIX_POINT + VECTOR_BYTES <= SYNTHETIC_BEGIN, "vector view below synthetic words");
static_assert(DATA_LOD_SCALE_POINT + VECTOR_BYTES <= SYNTHETIC_BEGIN, "vector view below synthetic words");
static_assert(DATA_LOD_POSITION_POINT + VECTOR_BYTES <= SYNTHETIC_BEGIN, "vector view below synthetic words");
static_assert(CANARY_LOW > EFFECT_SPHERE_PREDICATE_WORD + WORD_BYTES, "stack canaries above synthetic words");
static_assert(CULL_FIXTURE_IMAGE_ORIGIN >= CANARY_HIGH, "synthetic words lie below the authored image");

std::vector<uint8_t> pristine;
std::vector<uint8_t> ram;
uint8_t* guest_ram = nullptr;

gpr sign_extend_guest_word(uint32_t value) {
    return gpr(int64_t(int32_t(value)));
}

void check_access(uint32_t address, uint32_t size) {
    const bool inside = address >= RAM_BASE && address - RAM_BASE <= RAM_BYTES - size;
    const bool aligned = (address & (size - 1u)) == 0u;
    if (!inside || !aligned) {
        throw Fail("synthetic RAM access " + hex_word(address) + " is outside 16 MiB or misaligned");
    }
}

uint32_t read_guest_word(uint32_t address) {
    check_access(address, WORD_BYTES);
    uint8_t* rdram = guest_ram;
    return uint32_t(MEM_W(0, sign_extend_guest_word(address)));
}

void write_guest_word(uint32_t address, uint32_t value) {
    check_access(address, WORD_BYTES);
    uint8_t* rdram = guest_ram;
    MEM_W(0, sign_extend_guest_word(address)) = int32_t(value);
}

int16_t read_guest_halfword(uint32_t address) {
    check_access(address, HALFWORD_BYTES);
    uint8_t* rdram = guest_ram;
    return int16_t(MEM_H(0, sign_extend_guest_word(address)));
}

void write_guest_halfword(uint32_t address, int16_t value) {
    check_access(address, HALFWORD_BYTES);
    uint8_t* rdram = guest_ram;
    MEM_H(0, sign_extend_guest_word(address)) = value;
}

uint8_t read_guest_byte(uint32_t address) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    return uint8_t(MEM_BU(0, sign_extend_guest_word(address)));
}

void write_guest_byte(uint32_t address, uint8_t value) {
    check_access(address, 1u);
    uint8_t* rdram = guest_ram;
    MEM_B(0, sign_extend_guest_word(address)) = int8_t(value);
}

std::vector<uint32_t> read_guest_vector(uint32_t address) {
    std::vector<uint32_t> bits;
    for (uint32_t index = 0u; index < VECTOR_WORDS; ++index) {
        bits.push_back(read_guest_word(address + WORD_BYTES * index));
    }
    return bits;
}

void write_guest_vector(uint32_t address, const std::vector<uint32_t>& bits) {
    require(bits.size() == VECTOR_WORDS, "a vector has three words");
    for (uint32_t index = 0u; index < VECTOR_WORDS; ++index) {
        write_guest_word(address + WORD_BYTES * index, bits[index]);
    }
}

void restore_pristine_ram() {
    std::memcpy(ram.data(), pristine.data(), RAM_BYTES);
    guest_ram = ram.data();
}

// ---- Literal float bits (exactly representable or deliberate special values; no signaling NaN) ----
constexpr uint32_t F_ZERO = 0x00000000u;           // +0.0f
constexpr uint32_t F_NEGATIVE_ZERO = 0x80000000u;  // -0.0f
constexpr uint32_t F_10 = 0x41200000u;             // 10.0f
constexpr uint32_t F_49_5 = 0x42460000u;           // 49.5f, squared 2450.25
constexpr uint32_t F_NEGATIVE_49_5 = 0xC2460000u;  // -49.5f
constexpr uint32_t F_50 = 0x42480000u;             // 50.0f, squared 2500
constexpr uint32_t F_50_5 = 0x424A0000u;           // 50.5f, squared 2550.25
constexpr uint32_t F_60 = 0x42700000u;             // 60.0f, squared 3600
constexpr uint32_t F_NEGATIVE_60 = 0xC2700000u;    // -60.0f
constexpr uint32_t F_100 = 0x42C80000u;            // 100.0f, squared 10000
constexpr uint32_t F_8000 = 0x45FA0000u;           // 8000.0f
constexpr uint32_t F_FLT_MAX = 0x7F7FFFFFu;        // largest finite f32
constexpr uint32_t F_INFINITY = 0x7F800000u;
constexpr uint32_t F_NEGATIVE_INFINITY = 0xFF800000u;
constexpr uint32_t F_QUIET_NAN = 0x7FC00000u;

constexpr uint32_t SCALE_DEFAULT_BITS = 0x40000000u;             // 2.0f
constexpr uint32_t SCALE_BOX_MUTATED_BITS = 0x40400000u;         // 3.0f
constexpr uint32_t SCALE_SPHERE_MUTATED_BITS = 0x40800000u;      // 4.0f
constexpr uint32_t SCALE_NEGATIVE_ONE_AND_HALF_BITS = 0xBFC00000u;  // -1.5f
constexpr uint32_t RADIUS_DEFAULT_BITS = 0x40C00000u;            // radius 3 * 2.0f
constexpr uint32_t RADIUS_MUTATED_BITS = 0x41400000u;            // radius 3 * 4.0f
constexpr uint32_t DEFAULT_DISTANCE_BITS = 0x447A0000u;          // 1000.0f original result

// Expected actual helper observations (never supplied by this file).
constexpr uint32_t LOD_DISTANCE_BITS = 0x451C4000u;  // 2500.0f
constexpr uint32_t BBOX_VISIBLE = 1u;

constexpr uint32_t DISTANCE_EFFECT_TAG = 0xEEB40000u;
constexpr uint32_t BOX_PREDICATE_EFFECT_TAG = 0xE3D0C000u;
constexpr uint32_t SPHERE_PREDICATE_EFFECT_TAG = 0xE3E8C000u;

constexpr uint32_t POSITIVE_EXPECTED_CHILDREN = 1u;
constexpr uint32_t NEGATIVE_EXPECTED_CHILDREN = 2u;

uint32_t float_bits(float value) {
    uint32_t bits = 0u;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}

std::vector<uint32_t> vector_bits(float x, float y, float z) {
    std::vector<uint32_t> bits;
    bits.push_back(float_bits(x));
    bits.push_back(float_bits(y));
    bits.push_back(float_bits(z));
    return bits;
}

struct FloatTriple {
    float x;
    float y;
    float z;
};

struct HalfTriple {
    int16_t x;
    int16_t y;
    int16_t z;
};

std::vector<uint32_t> triple_bits(const FloatTriple& triple) {
    return vector_bits(triple.x, triple.y, triple.z);
}

std::vector<uint32_t> half_words(const HalfTriple& triple) {
    std::vector<uint32_t> words;
    words.push_back(uint32_t(int32_t(triple.x)));
    words.push_back(uint32_t(int32_t(triple.y)));
    words.push_back(uint32_t(int32_t(triple.z)));
    return words;
}

std::vector<uint32_t> joined(const std::vector<uint32_t>& first, const std::vector<uint32_t>& second) {
    std::vector<uint32_t> words = first;
    for (uint32_t word : second) {
        words.push_back(word);
    }
    return words;
}

uint32_t relative_address(uint32_t node, int32_t offset) {
    return node + uint32_t(offset);
}

uint32_t count_of(bool present) {
    if (present) {
        return 1u;
    }
    return 0u;
}

// ---- Synthetic node and data contents ----
const std::vector<uint32_t> LOD_POINT_BITS = vector_bits(7.0f, 8.0f, 9.0f);
const std::vector<uint32_t> REFERENCE_POINT_BITS = vector_bits(91.0f, 92.0f, 93.0f);
const std::vector<uint32_t> POSITION_PRIMARY_BITS = vector_bits(101.0f, 102.0f, 103.0f);
const std::vector<uint32_t> POSITION_ALTERNATE_BITS = vector_bits(201.0f, 202.0f, 203.0f);
const HalfTriple BOX_MINIMUM = {-3, 4, 32767};
const HalfTriple BOX_MAXIMUM = {-32768, 10, 7};
const FloatTriple BOX_MINIMUM_SCALED = {-6.0f, 8.0f, 65534.0f};
const FloatTriple BOX_MAXIMUM_SCALED = {-65536.0f, 20.0f, 14.0f};
const HalfTriple SPHERE_CENTER = {5, -6, 7};
constexpr int16_t SPHERE_RADIUS = 3;
constexpr int32_t LOD_CHILD_OFFSET = 0x40;
constexpr int16_t BOX_CHILD_OFFSET = 0x20;
constexpr int16_t SPHERE_CHILD_OFFSET = 0x30;

// ---- Original service and boundary names ----
constexpr const char* SVC_MATRIX_POINT = "func_80019224";
constexpr const char* SVC_LOD_POINT_MATRIX = "func_800193C4";
constexpr const char* SVC_MATRIX_PUSH = "func_80019AA0";
constexpr const char* SVC_BONE_LOOKUP = "func_800ADE2C";
constexpr const char* SVC_LOD_POINT_SCALE = "func_800DC580";
constexpr const char* SVC_LOD_POINT_SCALE_POSITION = "func_800DC5BC";
constexpr const char* SVC_BOX_PREDICATE = "func_800E3D0C";
constexpr const char* SVC_SPHERE_PREDICATE = "func_800E3E8C";
constexpr const char* SVC_VEC3S_TO_VEC3F = "func_800EE88C";
constexpr const char* SVC_DISTANCE = "func_800EEB40";
constexpr const char* SVC_VECTOR_ADD = "func_800EF04C";
constexpr const char* SVC_VECTOR_SCALE = "func_800EF334";
constexpr const char* SVC_MATRIX_POP = "mlMtxPop";
constexpr const char* COMPONENT_DISPATCH = "func_800DE2A4";
constexpr const char* HELPER_LOD_DISTANCE = "tooie_bk_lod_distance";
constexpr const char* HELPER_BBOX_VISIBLE = "tooie_bk_bbox_visible";

// ---- Scripted literal output vectors (per service, per call ordinal within one case) ----
struct ScriptedVector {
    const char* service;
    uint32_t ordinal;
    float x;
    float y;
    float z;
};

const ScriptedVector SCRIPTED_VECTORS[] = {
    {SVC_LOD_POINT_MATRIX, 0u, 11.0f, 12.0f, 13.0f},
    {SVC_LOD_POINT_SCALE, 0u, 21.0f, 22.0f, 23.0f},
    {SVC_LOD_POINT_SCALE_POSITION, 0u, 31.0f, 32.0f, 33.0f},
    {SVC_VEC3S_TO_VEC3F, 0u, 41.0f, 42.0f, 43.0f},
    {SVC_VEC3S_TO_VEC3F, 1u, 44.0f, 45.0f, 46.0f},
    {SVC_VECTOR_SCALE, 0u, 51.0f, 52.0f, 53.0f},
    {SVC_VECTOR_SCALE, 1u, 54.0f, 55.0f, 56.0f},
    {SVC_VECTOR_ADD, 0u, 61.0f, 62.0f, 63.0f},
    {SVC_VECTOR_ADD, 1u, 64.0f, 65.0f, 66.0f},
    {SVC_MATRIX_POINT, 0u, 71.0f, 72.0f, 73.0f},
};

std::vector<uint32_t> scripted_vector(const std::string& service, uint32_t ordinal) {
    for (const ScriptedVector& entry : SCRIPTED_VECTORS) {
        if (service == entry.service && ordinal == entry.ordinal) {
            return vector_bits(entry.x, entry.y, entry.z);
        }
    }
    throw ArgumentMisuse(service + " call " + std::to_string(ordinal) + " has no scripted output vector");
}

// ---- Permitted write spans, stack canaries and the whole-RAM changed-byte check ----
struct Span {
    uint32_t begin;
    uint32_t end;
};
using Spans = std::vector<Span>;

Span word_span(uint32_t address) {
    return Span{address, address + WORD_BYTES};
}

Span halfword_span(uint32_t address) {
    return Span{address, address + HALFWORD_BYTES};
}

Span vector_span(uint32_t address) {
    return Span{address, address + VECTOR_BYTES};
}

Spans with_stack(const Spans& spans) {
    Spans permitted = spans;
    permitted.push_back(Span{STACK_LOW, STACK_HIGH});
    return permitted;
}

void write_canaries() {
    for (uint32_t address = CANARY_LOW; address < CANARY_HIGH; ++address) {
        write_guest_byte(address, CANARY);
    }
}

void check_canaries(const std::string& what) {
    for (uint32_t address = CANARY_LOW; address < STACK_LOW; ++address) {
        require(read_guest_byte(address) == CANARY,
            what + ": write below the finite fixture stack shape at " + hex_word(address));
    }
    for (uint32_t address = STACK_HIGH; address < CANARY_HIGH; ++address) {
        require(read_guest_byte(address) == CANARY,
            what + ": write above the 16 incoming home bytes at " + hex_word(address));
    }
}

bool span_contains(const Spans& spans, uint32_t address) {
    for (const Span& span : spans) {
        if (address >= span.begin && address < span.end) {
            return true;
        }
    }
    return false;
}

void check_changed_bytes(const std::vector<uint8_t>& before, const Spans& permitted, const std::string& what) {
    constexpr uint32_t CHUNK = 4096u;
    for (uint32_t chunk_offset = 0u; chunk_offset < RAM_BYTES; chunk_offset += CHUNK) {
        if (std::memcmp(&before[chunk_offset], &ram[chunk_offset], CHUNK) == 0) {
            continue;
        }
        for (uint32_t host_offset = chunk_offset; host_offset < chunk_offset + CHUNK; ++host_offset) {
            if (before[host_offset] == ram[host_offset]) {
                continue;
            }
            const uint32_t guest_address = RAM_BASE + (host_offset ^ 3u);
            require(span_contains(permitted, guest_address),
                what + ": nonpermitted write at " + hex_word(guest_address));
        }
    }
}

// ---- Context ABI and float mappings ----
enum class FloatMapping { Fr0, Fr1 };
FloatMapping float_mapping = FloatMapping::Fr0;
constexpr uint32_t STATUS_FR_BIT = 0x04000000u;

const char* mapping_name(FloatMapping mapping) {
    if (mapping == FloatMapping::Fr0) {
        return "FR0";
    }
    return "FR1";
}

void apply_float_mapping(recomp_context& context) {
    if (float_mapping == FloatMapping::Fr0) {
        context.f_odd = &context.f0.u32h;
        context.mips3_float_mode = 0;
        context.status_reg = 0u;
        return;
    }
    context.f_odd = &context.f1.u32l;
    context.mips3_float_mode = 1;
    context.status_reg = STATUS_FR_BIT;
}

bool odd_mapping_addresses_this_context(const recomp_context& context) {
    if (float_mapping == FloatMapping::Fr0) {
        return context.f_odd == &context.f0.u32h;
    }
    return context.f_odd == &context.f1.u32l;
}

void check_float_mapping(const recomp_context& context, const recomp_context& before, const std::string& when) {
    require(odd_mapping_addresses_this_context(context),
        when + ": f_odd addresses the executing context for " + mapping_name(float_mapping));
    require(context.mips3_float_mode == before.mips3_float_mode, when + ": mips3_float_mode preserved");
    require(context.status_reg == before.status_reg, when + ": status register preserved");
}

using GprMember = gpr recomp_context::*;
using FprMember = fpr recomp_context::*;

const GprMember CALLEE_GPRS[] = {&recomp_context::r16, &recomp_context::r17, &recomp_context::r18,
    &recomp_context::r19, &recomp_context::r20, &recomp_context::r21, &recomp_context::r22, &recomp_context::r23,
    &recomp_context::r28, &recomp_context::r30};
const char* const CALLEE_GPR_NAMES[] = {"s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "gp", "s8"};
const FprMember CALLEE_FPRS[] = {&recomp_context::f20, &recomp_context::f21, &recomp_context::f22,
    &recomp_context::f23, &recomp_context::f24, &recomp_context::f25, &recomp_context::f26, &recomp_context::f27,
    &recomp_context::f28, &recomp_context::f29, &recomp_context::f30, &recomp_context::f31};
const GprMember SCRATCH_GPRS[] = {&recomp_context::r1, &recomp_context::r2, &recomp_context::r3,
    &recomp_context::r4, &recomp_context::r5, &recomp_context::r6, &recomp_context::r7, &recomp_context::r8,
    &recomp_context::r9, &recomp_context::r10, &recomp_context::r11, &recomp_context::r12, &recomp_context::r13,
    &recomp_context::r14, &recomp_context::r15, &recomp_context::r24, &recomp_context::r25};
const FprMember SCRATCH_FPRS[] = {&recomp_context::f0, &recomp_context::f1, &recomp_context::f2,
    &recomp_context::f3, &recomp_context::f4, &recomp_context::f5, &recomp_context::f6, &recomp_context::f7,
    &recomp_context::f8, &recomp_context::f9, &recomp_context::f10, &recomp_context::f11, &recomp_context::f12,
    &recomp_context::f13, &recomp_context::f14, &recomp_context::f15, &recomp_context::f16, &recomp_context::f17,
    &recomp_context::f18, &recomp_context::f19};

constexpr uint32_t CALLEE_GPR_SEED = 0xA5A50010u;
constexpr uint64_t CALLEE_FPR_SEED = 0x4142434400000020ull;
constexpr uint32_t POISON_GPR = 0xC1A0B000u;
constexpr uint64_t POISON_FPR = 0x7FF4C1A000000000ull;
constexpr uint32_t POISON_HI = 0xC1A0B0FEu;
constexpr uint32_t POISON_LO = 0xC1A0B0FFu;

// Initialize the caller's FINAL context object in place: f_odd addresses this object, never a temporary.
// o32 saved words are sign-extended 32-bit values.
void seed_context(recomp_context& context, uint32_t stack_pointer) {
    context = recomp_context{};
    uint32_t seed_index = 0u;
    for (GprMember member : CALLEE_GPRS) {
        context.*member = sign_extend_guest_word(CALLEE_GPR_SEED + seed_index);
        seed_index += 1u;
    }
    for (FprMember member : CALLEE_FPRS) {
        (context.*member).u64 = CALLEE_FPR_SEED + seed_index;
        seed_index += 1u;
    }
    context.r29 = sign_extend_guest_word(stack_pointer);
    context.r31 = sign_extend_guest_word(SYNTHETIC_RETURN_ADDRESS);
    apply_float_mapping(context);
}

// Normal-return ABI check. Caller-saved outputs (including a void owner's v0/f0) are deliberately not compared.
void check_preserved(const recomp_context& context, const recomp_context& before, const std::string& who) {
    size_t index = 0u;
    for (GprMember member : CALLEE_GPRS) {
        require(context.*member == before.*member, who + ": callee-saved " + CALLEE_GPR_NAMES[index] + " preserved");
        index += 1u;
    }
    uint32_t number = 20u;
    for (FprMember member : CALLEE_FPRS) {
        require((context.*member).u64 == (before.*member).u64,
            who + ": callee-saved f" + std::to_string(number) + " preserved");
        number += 1u;
    }
    require(context.r29 == before.r29, who + ": SP preserved");
    require(context.r31 == before.r31, who + ": RA preserved");
    check_float_mapping(context, before, who);
}

// Poison the volatile GPR/FPR/HI/LO state after a double has captured and recorded its inputs.
void poison_volatile_context(recomp_context* context) {
    uint32_t poison_index = 0u;
    for (GprMember member : SCRATCH_GPRS) {
        context->*member = sign_extend_guest_word(POISON_GPR + poison_index);
        poison_index += 1u;
    }
    for (FprMember member : SCRATCH_FPRS) {
        (context->*member).u64 = POISON_FPR + poison_index;
        poison_index += 1u;
    }
    context->hi = sign_extend_guest_word(POISON_HI);
    context->lo = sign_extend_guest_word(POISON_LO);
}

// ---- Recorded trace ----
// Payload layouts:
//   func_800193C4, func_800DC580, func_800DC5BC, func_80019224: the source vector (3 words);
//   func_800EE88C: the source signed halfwords, sign-extended (3 words);
//   func_800EF334: the vector before the call (3 words); a1 carries the f32 scale bits;
//   func_800EF04C: the vector before the call, then the added vector (6 words);
//   func_800EEB40: the first vector, then the second vector (6 words);
//   func_800E3D0C: the minimum vector, then the maximum vector (6 words);
//   func_800E3E8C: the center vector (3 words); a1 carries the f32 radius bits;
//   helper forwarders: the actual helper v0 (1 word);
//   func_800ADE2C, func_80019AA0, mlMtxPop, func_800DE2A4 and nested entries: none.
struct Event {
    std::string name;
    uint32_t a0 = 0u;
    uint32_t a1 = 0u;
    uint32_t stack_pointer = 0u;
    uint32_t active_owners = 0u;
    uint32_t ordinal = 0u;
    std::vector<uint32_t> payload;
};

std::vector<Event> events;
std::map<std::string, std::function<void(const Event&)>> hooks;
std::map<std::string, uint32_t> service_ordinals;

struct OwnerSubject {
    const char* name;
    GuestFunction function;
    uint32_t frame;
};

const OwnerSubject OWNER_DD214 = {"func_800DD214", candidate::func_800DD214, CULL_FIXTURE_FRAME_FUNC_800DD214};
const OwnerSubject OWNER_DD2E8 = {"func_800DD2E8", candidate::func_800DD2E8, CULL_FIXTURE_FRAME_FUNC_800DD2E8};
const OwnerSubject OWNER_DD37C = {"func_800DD37C", candidate::func_800DD37C, CULL_FIXTURE_FRAME_FUNC_800DD37C};
const OwnerSubject OWNER_DDC28 = {"func_800DDC28", candidate::func_800DDC28, CULL_FIXTURE_FRAME_FUNC_800DDC28};
const OwnerSubject OWNER_DDD14 = {"func_800DDD14", candidate::func_800DDD14, CULL_FIXTURE_FRAME_FUNC_800DDD14};
const OwnerSubject OWNER_DDDC4 = {"func_800DDDC4", candidate::func_800DDDC4, CULL_FIXTURE_FRAME_FUNC_800DDDC4};
const OwnerSubject OWNER_DDF14 = {"func_800DDF14", candidate::func_800DDF14, CULL_FIXTURE_FRAME_FUNC_800DDF14};
const OwnerSubject OWNER_DDFA0 = {"func_800DDFA0", candidate::func_800DDFA0, CULL_FIXTURE_FRAME_FUNC_800DDFA0};

// ---- Active actual owners (at most CULL_FIXTURE_MAX_ACTIVE_OWNERS) ----
struct ActiveOwner {
    const char* name;
    uint32_t stack_pointer;
    uint32_t frame;
};
std::vector<ActiveOwner> owner_stack;

class OwnerScope {
public:
    OwnerScope(const OwnerSubject& owner, uint32_t entry_stack_pointer) {
        owner_stack.push_back(ActiveOwner{owner.name, entry_stack_pointer - owner.frame, owner.frame});
    }
    ~OwnerScope() {
        owner_stack.pop_back();
    }
    OwnerScope(const OwnerScope&) = delete;
    OwnerScope& operator=(const OwnerScope&) = delete;
};

// ---- Per-case script consumed by the doubles ----
struct Script {
    uint32_t distance_bits = DEFAULT_DISTANCE_BITS;
    uint32_t box_predicate = 1u;
    uint32_t sphere_predicate = 1u;
    uint32_t bone_matrix = BONE_MATRIX;
};
Script script;

struct NestedOwner {
    const OwnerSubject* owner;
    uint32_t node;
};
std::vector<NestedOwner> nested_schedule;
size_t nested_next = 0u;

// ---- Double steps: capture -> record -> declared hook -> poison -> declared effect -> return convention ----
void require_sign_extended(gpr value, const char* service, const char* role) {
    if (value != sign_extend_guest_word(uint32_t(value))) {
        throw ArgumentMisuse(std::string(service) + ": " + role + " is not a sign-extended o32 word");
    }
}

void require_guest_pointer(uint32_t address, uint32_t bytes, uint32_t alignment, const char* service) {
    const bool inside = address >= RAM_BASE && address - RAM_BASE <= RAM_BYTES - bytes;
    const bool aligned = (address % alignment) == 0u;
    if (!inside || !aligned) {
        throw ArgumentMisuse(std::string(service) + ": pointer " + hex_word(address) +
            " is outside synthetic RAM or misaligned");
    }
}

uint32_t next_ordinal(const std::string& service) {
    uint32_t& count = service_ordinals[service];
    const uint32_t ordinal = count;
    count += 1u;
    return ordinal;
}

size_t capture_event(uint8_t* rdram, const recomp_context* context, const char* service, uint32_t argument_words) {
    if (rdram != guest_ram) {
        throw ArgumentMisuse(std::string(service) + " received foreign RAM");
    }
    if (owner_stack.empty()) {
        throw ArgumentMisuse(std::string(service) + " was reached with no active actual owner");
    }
    require_sign_extended(context->r29, service, "SP");
    const ActiveOwner& owner = owner_stack.back();
    const uint32_t stack_pointer = uint32_t(context->r29);
    bool permitted = stack_pointer == owner.stack_pointer;
    const bool dispatch = std::string(service) == COMPONENT_DISPATCH;
    if (!permitted && dispatch) {
        // A tail call may restore the owner frame before branching to the component boundary.
        permitted = stack_pointer == owner.stack_pointer + owner.frame;
    }
    if (!permitted) {
        throw ArgumentMisuse(std::string(service) + ": SP " + hex_word(stack_pointer) + " is not the active " +
            owner.name + " frame SP " + hex_word(owner.stack_pointer));
    }
    if (argument_words >= 1u) {
        require_sign_extended(context->r4, service, "a0");
    }
    if (argument_words >= 2u) {
        require_sign_extended(context->r5, service, "a1");
    }
    Event event;
    event.name = service;
    event.a0 = uint32_t(context->r4);
    event.a1 = uint32_t(context->r5);
    event.stack_pointer = stack_pointer;
    event.active_owners = uint32_t(owner_stack.size());
    event.ordinal = next_ordinal(service);
    events.push_back(event);
    return events.size() - 1u;
}

void run_service_hook(size_t index) {
    const Event recorded = events[index];
    const auto found = hooks.find(recorded.name);
    if (found == hooks.end()) {
        return;
    }
    const std::function<void(const Event&)> hook = found->second;
    hook(recorded);
}

void require_local_vector(uint32_t address, const char* service, const char* role) {
    const ActiveOwner& owner = owner_stack.back();
    const bool inside = address >= owner.stack_pointer && address + VECTOR_BYTES <= owner.stack_pointer + owner.frame;
    const bool aligned = (address % WORD_BYTES) == 0u;
    if (!inside || !aligned) {
        throw ArgumentMisuse(std::string(service) + ": " + role + " " + hex_word(address) +
            " is not a local vector inside the active " + owner.name + " frame");
    }
}

std::vector<uint32_t> read_service_vector(uint32_t address, const char* service) {
    require_guest_pointer(address, VECTOR_BYTES, WORD_BYTES, service);
    return read_guest_vector(address);
}

std::vector<uint32_t> read_service_halves(uint32_t address, const char* service) {
    require_guest_pointer(address, HALF_TRIPLE_BYTES, HALFWORD_BYTES, service);
    std::vector<uint32_t> words;
    for (uint32_t index = 0u; index < VECTOR_WORDS; ++index) {
        words.push_back(uint32_t(int32_t(read_guest_halfword(address + HALFWORD_BYTES * index))));
    }
    return words;
}

void write_effect(uint32_t address, uint32_t tag, uint32_t ordinal) {
    write_guest_word(address, tag + ordinal + 1u);
}

void set_word_return(recomp_context* context, uint32_t value) {
    context->r2 = sign_extend_guest_word(value);
}

// func_800193C4, func_800DC580, func_800DC5BC: (f32 destination[3] a0, f32 source[3] a1).
void data_point_double(uint8_t* rdram, recomp_context* context, const char* service) {
    const size_t index = capture_event(rdram, context, service, 2u);
    const uint32_t destination = events[index].a0;
    const uint32_t source = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    require_guest_pointer(destination, VECTOR_BYTES, WORD_BYTES, service);
    events[index].payload = read_service_vector(source, service);
    run_service_hook(index);
    poison_volatile_context(context);
    write_guest_vector(destination, scripted_vector(service, ordinal));
}

extern "C" void func_800193C4(uint8_t* rdram, recomp_context* ctx) {
    data_point_double(rdram, ctx, SVC_LOD_POINT_MATRIX);
}

extern "C" void func_800DC580(uint8_t* rdram, recomp_context* ctx) {
    data_point_double(rdram, ctx, SVC_LOD_POINT_SCALE);
}

extern "C" void func_800DC5BC(uint8_t* rdram, recomp_context* ctx) {
    data_point_double(rdram, ctx, SVC_LOD_POINT_SCALE_POSITION);
}

// func_80019224: (f32 destination[3] a0, f32 source[3] a1), both owner locals.
extern "C" void func_80019224(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_MATRIX_POINT, 2u);
    const uint32_t destination = events[index].a0;
    const uint32_t source = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(destination, SVC_MATRIX_POINT, "destination");
    require_local_vector(source, SVC_MATRIX_POINT, "source");
    events[index].payload = read_service_vector(source, SVC_MATRIX_POINT);
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_guest_vector(destination, scripted_vector(SVC_MATRIX_POINT, ordinal));
}

// func_800EE88C: (f32 destination[3] a0 local, s16 source[3] a1).
extern "C" void func_800EE88C(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_VEC3S_TO_VEC3F, 2u);
    const uint32_t destination = events[index].a0;
    const uint32_t source = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(destination, SVC_VEC3S_TO_VEC3F, "destination");
    events[index].payload = read_service_halves(source, SVC_VEC3S_TO_VEC3F);
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_guest_vector(destination, scripted_vector(SVC_VEC3S_TO_VEC3F, ordinal));
}

// func_800EF334: (f32 vector[3] a0 local, f32 scale in a1 bits: o32 float after a pointer).
extern "C" void func_800EF334(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_VECTOR_SCALE, 2u);
    const uint32_t vector = events[index].a0;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(vector, SVC_VECTOR_SCALE, "vector");
    events[index].payload = read_service_vector(vector, SVC_VECTOR_SCALE);
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_guest_vector(vector, scripted_vector(SVC_VECTOR_SCALE, ordinal));
}

// func_800EF04C: (f32 vector[3] a0 local, f32 added[3] a1).
extern "C" void func_800EF04C(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_VECTOR_ADD, 2u);
    const uint32_t vector = events[index].a0;
    const uint32_t added = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(vector, SVC_VECTOR_ADD, "vector");
    events[index].payload = joined(read_service_vector(vector, SVC_VECTOR_ADD), read_service_vector(added, SVC_VECTOR_ADD));
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_guest_vector(vector, scripted_vector(SVC_VECTOR_ADD, ordinal));
}

// func_800EEB40: (f32 a[3] a0, f32 b[3] a1) -> f32 in f0.
extern "C" void func_800EEB40(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_DISTANCE, 2u);
    const uint32_t first = events[index].a0;
    const uint32_t second = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    events[index].payload = joined(read_service_vector(first, SVC_DISTANCE), read_service_vector(second, SVC_DISTANCE));
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_effect(EFFECT_DISTANCE_WORD, DISTANCE_EFFECT_TAG, ordinal);
    // o32 f32 return: the low word of f0 in both mappings.
    ctx->f0.u32l = script.distance_bits;
}

// func_800E3D0C: (f32 minimum[3] a0 local, f32 maximum[3] a1 local) -> s32 in v0.
extern "C" void func_800E3D0C(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_BOX_PREDICATE, 2u);
    const uint32_t minimum = events[index].a0;
    const uint32_t maximum = events[index].a1;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(minimum, SVC_BOX_PREDICATE, "minimum");
    require_local_vector(maximum, SVC_BOX_PREDICATE, "maximum");
    events[index].payload = joined(read_service_vector(minimum, SVC_BOX_PREDICATE), read_service_vector(maximum, SVC_BOX_PREDICATE));
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_effect(EFFECT_BOX_PREDICATE_WORD, BOX_PREDICATE_EFFECT_TAG, ordinal);
    set_word_return(ctx, script.box_predicate);
}

// func_800E3E8C: (f32 center[3] a0 local, f32 radius in a1 bits) -> s32 in v0.
extern "C" void func_800E3E8C(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_SPHERE_PREDICATE, 2u);
    const uint32_t center = events[index].a0;
    const uint32_t ordinal = events[index].ordinal;
    require_local_vector(center, SVC_SPHERE_PREDICATE, "center");
    events[index].payload = read_service_vector(center, SVC_SPHERE_PREDICATE);
    run_service_hook(index);
    poison_volatile_context(ctx);
    write_effect(EFFECT_SPHERE_PREDICATE_WORD, SPHERE_PREDICATE_EFFECT_TAG, ordinal);
    set_word_return(ctx, script.sphere_predicate);
}

// func_800ADE2C: (void* animation a0, s32 bone a1) -> scripted pointer in v0.
extern "C" void func_800ADE2C(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_BONE_LOOKUP, 2u);
    run_service_hook(index);
    poison_volatile_context(ctx);
    set_word_return(ctx, script.bone_matrix);
}

// func_80019AA0: (void* scratch a0, void* matrix a1); push is recorded only.
extern "C" void func_80019AA0(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_MATRIX_PUSH, 2u);
    run_service_hook(index);
    poison_volatile_context(ctx);
}

// mlMtxPop: no arguments; pop is recorded only.
extern "C" void mlMtxPop(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, SVC_MATRIX_POP, 0u);
    run_service_hook(index);
    poison_volatile_context(ctx);
}

// One known second actual owner on one known synthetic node; no graph walk, table or dispatcher model.
void run_nested_owner(uint8_t* rdram, recomp_context* context, uint32_t buffers, const NestedOwner& nested) {
    if (owner_stack.size() >= CULL_FIXTURE_MAX_ACTIVE_OWNERS) {
        throw DepthRefused(std::string("a third active actual owner ") + nested.owner->name + " at " +
            hex_word(nested.node) + " was refused before entry");
    }
    const uint32_t entry_stack_pointer = uint32_t(context->r29);
    Event enter;
    enter.name = std::string("enter ") + nested.owner->name;
    enter.a0 = buffers;
    enter.a1 = nested.node;
    enter.stack_pointer = entry_stack_pointer;
    enter.active_owners = uint32_t(owner_stack.size());
    events.push_back(enter);
    context->r4 = sign_extend_guest_word(buffers);
    context->r5 = sign_extend_guest_word(nested.node);
    context->r31 = sign_extend_guest_word(NESTED_RETURN_ADDRESS);
    const recomp_context before = *context;
    {
        OwnerScope scope(*nested.owner, entry_stack_pointer);
        nested.owner->function(rdram, context);
    }
    check_preserved(*context, before, std::string("nested ") + nested.owner->name);
}

// func_800DE2A4 component boundary double: (SiloBuffers* a0, void* list a1).
extern "C" void func_800DE2A4(uint8_t* rdram, recomp_context* ctx) {
    const size_t index = capture_event(rdram, ctx, COMPONENT_DISPATCH, 2u);
    const uint32_t buffers = events[index].a0;
    const gpr return_address = ctx->r31;
    run_service_hook(index);
    poison_volatile_context(ctx);
    if (nested_next < nested_schedule.size()) {
        const NestedOwner nested = nested_schedule[nested_next];
        nested_next += 1u;
        run_nested_owner(rdram, ctx, buffers, nested);
        poison_volatile_context(ctx);
    }
    // A well-behaved callee returns with its caller's RA (this matters in the tail-call form).
    ctx->r31 = return_address;
}

// Recording forwarder: record, invoke the unchanged actual helper with the same rdram/context, observe only.
void forward_helper(uint8_t* rdram, recomp_context* context, const char* name, GuestFunction actual_body) {
    const size_t index = capture_event(rdram, context, name, 0u);
    const uint32_t stack_pointer = events[index].stack_pointer;
    const std::vector<uint8_t> before_ram = ram;
    const recomp_context before = *context;
    actual_body(rdram, context);
    check_preserved(*context, before, std::string("actual ") + name);
    const Spans helper_frame = {Span{stack_pointer - CULL_FIXTURE_MAX_HELPER_FRAME_BYTES, stack_pointer}};
    check_changed_bytes(before_ram, helper_frame, std::string("actual ") + name + " has no RDRAM state effect");
    events[index].payload.push_back(uint32_t(context->r2));
}

// No dynamic provider exists: every lookup is an unrecognized call.
extern "C" recomp_func_t* get_function(int32_t vram) {
    throw UnknownCall("get_function(" + hex_word(uint32_t(vram)) + "): no dynamic provider exists in this fixture");
}

// ---- Synthetic seeding ----
void seed_node_header(uint32_t node) {
    write_guest_word(node, NODE_HEADER_TYPE);
    write_guest_word(node + WORD_BYTES, NODE_HEADER_SIBLING);
}

void seed_halves(uint32_t address, const HalfTriple& halves) {
    write_guest_halfword(address, halves.x);
    write_guest_halfword(address + HALFWORD_BYTES, halves.y);
    write_guest_halfword(address + 2u * HALFWORD_BYTES, halves.z);
}

void seed_lod_node(uint32_t node, uint32_t maximum_bits, uint32_t minimum_bits, int32_t child_offset) {
    seed_node_header(node);
    write_guest_word(node + CULL_LOD_MAXIMUM_OFFSET, maximum_bits);
    write_guest_word(node + CULL_LOD_MINIMUM_OFFSET, minimum_bits);
    write_guest_vector(node + CULL_LOD_POINT_OFFSET, LOD_POINT_BITS);
    write_guest_word(node + CULL_LOD_CHILD_OFFSET, uint32_t(child_offset));
}

void seed_box_node(uint32_t node, const HalfTriple& minimum, const HalfTriple& maximum, int16_t child_offset) {
    seed_node_header(node);
    seed_halves(node + CULL_BOX_MINIMUM_OFFSET, minimum);
    seed_halves(node + CULL_BOX_MAXIMUM_OFFSET, maximum);
    write_guest_halfword(node + CULL_BOX_CHILD_OFFSET, child_offset);
}

void seed_sphere_node(uint32_t node, int16_t child_offset, int16_t bone_index) {
    seed_node_header(node);
    seed_halves(node + CULL_SPHERE_CENTER_OFFSET, SPHERE_CENTER);
    write_guest_halfword(node + CULL_SPHERE_RADIUS_OFFSET, SPHERE_RADIUS);
    write_guest_halfword(node + CULL_SPHERE_CHILD_OFFSET, child_offset);
    write_guest_halfword(node + CULL_SPHERE_BONE_OFFSET, bone_index);
}

void seed_ordinal(int16_t requested, int16_t running) {
    write_guest_halfword(ORDINAL_REQUESTED, requested);
    write_guest_halfword(ORDINAL_RUNNING, running);
}

uint32_t cases_run = 0u;

void begin_case() {
    require(owner_stack.empty(), "no actual owner is active between cases");
    restore_pristine_ram();
    events.clear();
    hooks.clear();
    service_ordinals.clear();
    nested_schedule.clear();
    nested_next = 0u;
    script = Script{};
    write_guest_word(BUFFERS + CULL_BUFFERS_GFX_OFFSET, BUFFER_GFX);
    write_guest_word(BUFFERS + CULL_BUFFERS_MTX_OFFSET, BUFFER_MTX);
    write_guest_word(CONTEXT_SCALE, SCALE_DEFAULT_BITS);
    write_guest_word(CONTEXT_POSITION, POSITION_VECTOR);
    write_guest_word(CONTEXT_ANIMATION, 0u);
    write_guest_vector(POSITION_VECTOR, POSITION_PRIMARY_BITS);
    write_guest_vector(ALTERNATE_POSITION_VECTOR, POSITION_ALTERNATE_BITS);
    write_guest_vector(DATA_REFERENCE_POINT, REFERENCE_POINT_BITS);
    seed_ordinal(0, 0);
    cases_run += 1u;
}

// ---- Declared service callbacks ----
void install_word_mutation(const char* service, uint32_t ordinal, uint32_t address, uint32_t value) {
    hooks[service] = [ordinal, address, value](const Event& event) {
        if (event.ordinal == ordinal) {
            write_guest_word(address, value);
        }
    };
}

void install_halfword_mutation(const char* service, uint32_t address, int16_t value) {
    hooks[service] = [address, value](const Event& event) {
        if (event.ordinal == 0u) {
            write_guest_halfword(address, value);
        }
    };
}

void install_stop(const char* service) {
    const std::string name = service;
    hooks[service] = [name](const Event&) {
        throw ServiceStop(name);
    };
}

// ---- Top-level actual owner calls ----
void run_owner(const OwnerSubject& owner, uint32_t node, const Spans& spans, const std::string& label) {
    write_canaries();
    const std::vector<uint8_t> before_ram = ram;
    recomp_context context;
    seed_context(context, STACK_TOP);
    context.r4 = sign_extend_guest_word(BUFFERS);
    context.r5 = sign_extend_guest_word(node);
    const recomp_context before = context;
    check_float_mapping(context, before, label + " before entry");
    {
        OwnerScope scope(owner, STACK_TOP);
        owner.function(guest_ram, &context);
    }
    check_preserved(context, before, label);
    check_canaries(label);
    check_changed_bytes(before_ram, with_stack(spans), label);
}

enum class AbnormalEnd { ServiceStopped, DepthRefusedEnd };

// Deliberate unwinding before the guest epilogue: only the reached prefix, canaries and writes are checked.
void run_owner_to_abnormal_end(const OwnerSubject& owner, uint32_t node, const Spans& spans, AbnormalEnd expected_end,
                               const std::string& expected_service, const std::string& label) {
    write_canaries();
    const std::vector<uint8_t> before_ram = ram;
    recomp_context context;
    seed_context(context, STACK_TOP);
    context.r4 = sign_extend_guest_word(BUFFERS);
    context.r5 = sign_extend_guest_word(node);
    bool ended = false;
    try {
        OwnerScope scope(owner, STACK_TOP);
        owner.function(guest_ram, &context);
    } catch (const ServiceStop& stop) {
        require(expected_end == AbnormalEnd::ServiceStopped, label + ": unexpected ServiceStop at " + stop.service);
        require(stop.service == expected_service, label + ": ServiceStop at " + stop.service + ", expected " + expected_service);
        ended = true;
    } catch (const DepthRefused& refused) {
        require(expected_end == AbnormalEnd::DepthRefusedEnd, label + ": unexpected depth refusal: " + refused.what());
        ended = true;
    }
    require(ended, label + ": the owner returned normally before the expected deliberate end");
    require(owner_stack.empty(), label + ": owner scopes unwound");
    check_canaries(label);
    check_changed_bytes(before_ram, with_stack(spans), label);
}

// ---- Literal trace expectations ----
enum class WordKind { Exact, Any, LocalA, LocalB };

struct Word {
    WordKind kind = WordKind::Any;
    uint32_t value = 0u;
};

Word exact(uint32_t value) {
    Word word;
    word.kind = WordKind::Exact;
    word.value = value;
    return word;
}

Word any_word() {
    return Word{};
}

// Stack-local vectors: the first sighting binds the address; later sightings must match; A and B never overlap.
Word local_a() {
    Word word;
    word.kind = WordKind::LocalA;
    return word;
}

Word local_b() {
    Word word;
    word.kind = WordKind::LocalB;
    return word;
}

struct Expected {
    std::string name;
    Word a0;
    Word a1;
    std::vector<uint32_t> payload;
    bool tail_position_allowed = false;
    bool depth_given = false;
    uint32_t frame_stack_pointer = 0u;
    uint32_t entry_stack_pointer = 0u;
    uint32_t active_owners = 1u;
};

Expected row(const std::string& name, Word a0, Word a1, const std::vector<uint32_t>& payload) {
    Expected expected;
    expected.name = name;
    expected.a0 = a0;
    expected.a1 = a1;
    expected.payload = payload;
    return expected;
}

Expected helper_row(const char* helper, uint32_t result) {
    return row(helper, any_word(), any_word(), std::vector<uint32_t>{result});
}

Expected dispatch_row(uint32_t child_address) {
    Expected expected = row(COMPONENT_DISPATCH, exact(BUFFERS), exact(child_address), std::vector<uint32_t>{});
    expected.tail_position_allowed = true;
    return expected;
}

void place(Expected& expected, uint32_t frame_stack_pointer, uint32_t entry_stack_pointer, uint32_t active) {
    expected.depth_given = true;
    expected.frame_stack_pointer = frame_stack_pointer;
    expected.entry_stack_pointer = entry_stack_pointer;
    expected.active_owners = active;
}

Expected enter_row(const OwnerSubject& owner, uint32_t node, uint32_t dispatch_stack_pointer) {
    Expected expected = row(std::string("enter ") + owner.name, exact(BUFFERS), exact(node), std::vector<uint32_t>{});
    place(expected, dispatch_stack_pointer, dispatch_stack_pointer, 1u);
    return expected;
}

std::vector<Expected> first_rows(std::vector<Expected> rows, size_t count) {
    require(count <= rows.size(), "a prefix lies within its trace");
    rows.resize(count);
    return rows;
}

struct LocalBindings {
    bool a_bound = false;
    uint32_t a = 0u;
    bool b_bound = false;
    uint32_t b = 0u;
};

uint32_t distance_between(uint32_t first, uint32_t second) {
    if (first > second) {
        return first - second;
    }
    return second - first;
}

void bind_local(bool& bound, uint32_t& value, bool other_bound, uint32_t other, uint32_t actual, const std::string& where) {
    if (bound) {
        require(actual == value, where + ": local vector moved from " + hex_word(value) + " to " + hex_word(actual));
        return;
    }
    if (other_bound) {
        require(distance_between(actual, other) >= VECTOR_BYTES,
            where + ": local vector " + hex_word(actual) + " overlaps the other local " + hex_word(other));
    }
    bound = true;
    value = actual;
}

void check_word(uint32_t actual, const Word& expected, LocalBindings& locals, const std::string& where) {
    if (expected.kind == WordKind::Any) {
        return;
    }
    if (expected.kind == WordKind::Exact) {
        require(actual == expected.value, where + " " + hex_word(actual) + " != " + hex_word(expected.value));
        return;
    }
    if (expected.kind == WordKind::LocalA) {
        bind_local(locals.a_bound, locals.a, locals.b_bound, locals.b, actual, where);
        return;
    }
    bind_local(locals.b_bound, locals.b, locals.a_bound, locals.a, actual, where);
}

std::string event_names() {
    std::string text;
    for (const Event& event : events) {
        if (!text.empty()) {
            text += ", ";
        }
        text += event.name;
    }
    return text;
}

std::string expected_names(const std::vector<Expected>& rows) {
    std::string text;
    for (const Expected& expected : rows) {
        if (!text.empty()) {
            text += ", ";
        }
        text += expected.name;
    }
    return text;
}

void check_stack_pointer(uint32_t actual, const Expected& expected, uint32_t frame_sp, uint32_t entry_sp,
                         const std::string& where) {
    if (actual == frame_sp) {
        return;
    }
    if (expected.tail_position_allowed && actual == entry_sp) {
        return;
    }
    throw Fail(where + ": SP " + hex_word(actual) + " is not the owner frame SP " + hex_word(frame_sp));
}

void expect_trace(const std::vector<Expected>& rows, const OwnerSubject& owner, const std::string& label) {
    require(events.size() == rows.size(),
        label + ": trace [" + event_names() + "] differs from expected [" + expected_names(rows) + "]");
    LocalBindings locals;
    for (size_t index = 0u; index < rows.size(); ++index) {
        const Event& event = events[index];
        const Expected& expected = rows[index];
        const std::string where = label + ": event " + std::to_string(index) + " " + expected.name;
        require(event.name == expected.name, where + ": found " + event.name + " in [" + event_names() + "]");
        check_word(event.a0, expected.a0, locals, where + " a0");
        check_word(event.a1, expected.a1, locals, where + " a1");
        require(event.payload == expected.payload,
            where + ": payload [" + hex_list(event.payload) + "] != [" + hex_list(expected.payload) + "]");
        uint32_t frame_sp = STACK_TOP - owner.frame;
        uint32_t entry_sp = STACK_TOP;
        if (expected.depth_given) {
            frame_sp = expected.frame_stack_pointer;
            entry_sp = expected.entry_stack_pointer;
        }
        check_stack_pointer(event.stack_pointer, expected, frame_sp, entry_sp, where);
        require(event.active_owners == expected.active_owners, where + ": " + std::to_string(event.active_owners) +
            " active owners, expected " + std::to_string(expected.active_owners));
    }
}

void expect_word(uint32_t address, uint32_t expected, const std::string& what) {
    const uint32_t found = read_guest_word(address);
    require(found == expected, what + ": word at " + hex_word(address) + " " + hex_word(found) + " != " + hex_word(expected));
}

void expect_vector(uint32_t address, const std::vector<uint32_t>& expected, const std::string& what) {
    const std::vector<uint32_t> found = read_guest_vector(address);
    require(found == expected, what + ": vector at " + hex_word(address) + " [" + hex_list(found) + "] != [" +
        hex_list(expected) + "]");
}

void expect_halfword(uint32_t address, int16_t expected, const std::string& what) {
    const int16_t found = read_guest_halfword(address);
    require(found == expected, what + ": halfword at " + hex_word(address) + " " + std::to_string(found) + " != " +
        std::to_string(expected));
}

void expect_child_count(uint32_t expected, const std::string& label) {
    uint32_t dispatched = 0u;
    for (const Event& event : events) {
        if (event.name == COMPONENT_DISPATCH) {
            dispatched += 1u;
        }
    }
    if (dispatched != expected) {
        throw ChildCountMismatch("expected child count mismatch: " + label + ": " + std::to_string(dispatched) +
            " component dispatches, expected " + std::to_string(expected), dispatched, expected);
    }
}

// ---- LOD rows (func_800DD214, func_800DD2E8, func_800DD37C) ----
struct LodVariant {
    const OwnerSubject* owner;
    const char* transform;
    uint32_t destination;
};

const LodVariant LOD_VARIANTS[] = {
    {&OWNER_DD214, SVC_LOD_POINT_MATRIX, DATA_LOD_MATRIX_POINT},
    {&OWNER_DD2E8, SVC_LOD_POINT_SCALE, DATA_LOD_SCALE_POINT},
    {&OWNER_DD37C, SVC_LOD_POINT_SCALE_POSITION, DATA_LOD_POSITION_POINT},
};
constexpr size_t LOD_VARIANT_COUNT = 3u;

std::vector<Expected> lod_prefix_rows(const LodVariant& variant, uint32_t node) {
    std::vector<Expected> rows;
    rows.push_back(row(variant.transform, exact(variant.destination), exact(node + CULL_LOD_POINT_OFFSET), LOD_POINT_BITS));
    rows.push_back(row(SVC_DISTANCE, exact(variant.destination), exact(DATA_REFERENCE_POINT),
        joined(scripted_vector(variant.transform, 0u), REFERENCE_POINT_BITS)));
    return rows;
}

std::vector<Expected> lod_rows(const LodVariant& variant, uint32_t node, bool dispatched, uint32_t child_address) {
    std::vector<Expected> rows = lod_prefix_rows(variant, node);
    rows.push_back(helper_row(HELPER_LOD_DISTANCE, LOD_DISTANCE_BITS));
    if (dispatched) {
        rows.push_back(dispatch_row(child_address));
    }
    return rows;
}

Spans lod_spans(const LodVariant& variant) {
    return Spans{vector_span(variant.destination), word_span(EFFECT_DISTANCE_WORD)};
}

void expect_lod_effects(const LodVariant& variant, const std::string& label) {
    expect_vector(variant.destination, scripted_vector(variant.transform, 0u), label + ": original transform destination");
    expect_word(EFFECT_DISTANCE_WORD, DISTANCE_EFFECT_TAG + 1u, label + ": original distance side effect");
}

// ---- Family 1: direct actual helpers and entry guards ----
void case_direct_helper(GuestFunction body, uint32_t expected, const std::string& label) {
    begin_case();
    write_canaries();
    const std::vector<uint8_t> before_ram = ram;
    recomp_context context;
    seed_context(context, STACK_TOP);
    const recomp_context before = context;
    body(guest_ram, &context);
    check_preserved(context, before, label);
    require(context.r2 == sign_extend_guest_word(expected),
        label + ": returned " + hex_word(uint32_t(context.r2)) + ", expected " + hex_word(expected));
    check_canaries(label);
    const Spans helper_frame = {Span{STACK_TOP - CULL_FIXTURE_MAX_HELPER_FRAME_BYTES, STACK_TOP}};
    check_changed_bytes(before_ram, helper_frame, label + ": no guest-memory effect");
    require(events.empty(), label + ": a direct helper reaches no boundary");
}

void case_lod_entry_guard(const LodVariant& variant) {
    const std::string label = std::string(variant.owner->name) + " entry child 0 skips transform, distance, helper and dispatch";
    begin_case();
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, 0);
    run_owner(*variant.owner, NODE_PRIMARY, Spans{}, label);
    expect_trace(std::vector<Expected>{}, *variant.owner, label);
    expect_child_count(0u, label);
}

void case_box_entry_guard(const OwnerSubject& owner) {
    const std::string label = std::string(owner.name) + " entry child 0 skips conversions, predicate, helper and dispatch";
    begin_case();
    seed_box_node(NODE_PRIMARY, BOX_MINIMUM, BOX_MAXIMUM, 0);
    run_owner(owner, NODE_PRIMARY, Spans{}, label);
    expect_trace(std::vector<Expected>{}, owner, label);
    expect_child_count(0u, label);
}

void family_helpers_and_guards() {
    case_direct_helper(actual_helpers::tooie_bk_lod_distance, LOD_DISTANCE_BITS, "actual tooie_bk_lod_distance returns 2500.0f bits");
    case_direct_helper(actual_helpers::tooie_bk_bbox_visible, BBOX_VISIBLE, "actual tooie_bk_bbox_visible returns 1");
    for (const LodVariant& variant : LOD_VARIANTS) {
        case_lod_entry_guard(variant);
    }
    case_box_entry_guard(OWNER_DDC28);
    case_box_entry_guard(OWNER_DDD14);
}

// ---- Family 2: func_800DD214 ordinal route ----
struct OrdinalCase {
    const char* label;
    int16_t requested;
    int16_t running_before;
    int16_t running_after;
    bool dispatched;
};

const OrdinalCase ORDINAL_CASES[] = {
    {"requested 3, running 1 -> 2: mismatch draws nothing", 3, 1, 2, false},
    {"requested 3, running 2 -> 3: match draws the child", 3, 2, 3, true},
    {"requested -32768, running 32767 wraps to -32768 and matches", -32768, 32767, -32768, true},
    {"requested 5, running 32767 wraps to -32768 without a match", 5, 32767, -32768, false},
};

void expect_ordinal(int16_t requested, int16_t running, const std::string& label) {
    expect_halfword(ORDINAL_REQUESTED, requested, label + ": requested ordinal untouched");
    expect_halfword(ORDINAL_RUNNING, running, label + ": running ordinal");
}

std::vector<Expected> ordinal_rows(bool dispatched) {
    std::vector<Expected> rows;
    if (dispatched) {
        rows.push_back(dispatch_row(relative_address(NODE_PRIMARY, LOD_CHILD_OFFSET)));
    }
    return rows;
}

void run_ordinal_case(const OrdinalCase& ordinal_case) {
    const std::string label = std::string("func_800DD214 ordinal: ") + ordinal_case.label;
    begin_case();
    seed_ordinal(ordinal_case.requested, ordinal_case.running_before);
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    run_owner(OWNER_DD214, NODE_PRIMARY, Spans{halfword_span(ORDINAL_RUNNING)}, label);
    expect_trace(ordinal_rows(ordinal_case.dispatched), OWNER_DD214, label);
    expect_ordinal(ordinal_case.requested, ordinal_case.running_after, label);
    expect_child_count(count_of(ordinal_case.dispatched), label);
}

void case_ordinal_sequence() {
    const std::string label = "func_800DD214 ordinal: sequential observations count 1 then 2 and draw only the second";
    begin_case();
    seed_ordinal(2, 0);
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    run_owner(OWNER_DD214, NODE_PRIMARY, Spans{halfword_span(ORDINAL_RUNNING)}, label + " (first)");
    expect_trace(ordinal_rows(false), OWNER_DD214, label + " (first)");
    expect_ordinal(2, 1, label + " (first)");
    run_owner(OWNER_DD214, NODE_PRIMARY, Spans{halfword_span(ORDINAL_RUNNING)}, label + " (second)");
    expect_trace(ordinal_rows(true), OWNER_DD214, label + " (second)");
    expect_ordinal(2, 2, label + " (second)");
    expect_child_count(1u, label);
}

void case_ordinal_requested_zero() {
    const std::string label = "func_800DD214 ordinal: requested 0 takes the ordinary distance path, running untouched";
    const LodVariant& variant = LOD_VARIANTS[0];
    begin_case();
    seed_ordinal(0, 7);
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    run_owner(OWNER_DD214, NODE_PRIMARY, lod_spans(variant), label);
    expect_trace(lod_rows(variant, NODE_PRIMARY, true, relative_address(NODE_PRIMARY, LOD_CHILD_OFFSET)), OWNER_DD214, label);
    expect_lod_effects(variant, label);
    expect_ordinal(0, 7, label);
    expect_child_count(1u, label);
}

void case_ordinal_child_zero() {
    const std::string label = "func_800DD214 ordinal: entry child 0 makes no ordinal change";
    begin_case();
    seed_ordinal(3, 1);
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, 0);
    run_owner(OWNER_DD214, NODE_PRIMARY, Spans{}, label);
    expect_trace(std::vector<Expected>{}, OWNER_DD214, label);
    expect_ordinal(3, 1, label);
    expect_child_count(0u, label);
}

void family_ordinal_route() {
    for (const OrdinalCase& ordinal_case : ORDINAL_CASES) {
        run_ordinal_case(ordinal_case);
    }
    case_ordinal_sequence();
    case_ordinal_requested_zero();
    case_ordinal_child_zero();
}

// ---- Family 3: the three LOD transform variants ----
struct LodRangeCase {
    const char* label;
    uint32_t minimum_bits;
    uint32_t maximum_bits;
    bool dispatched;
};

// The actual helper always supplies 2500.0f: dispatch iff minimum^2 < 2500 and 2500 <= maximum^2.
const LodRangeCase LOD_RANGE_CASES[] = {
    {"ordinary inside [0, 100]", F_ZERO, F_100, true},
    {"minimum 50 is exclusive", F_50, F_100, false},
    {"maximum 50 is inclusive", F_ZERO, F_50, true},
    {"minimum just below 50 (49.5)", F_49_5, F_100, true},
    {"minimum just above 50 (50.5)", F_50_5, F_100, false},
    {"maximum just below 50 (49.5)", F_ZERO, F_49_5, false},
    {"maximum just above 50 (50.5)", F_ZERO, F_50_5, true},
    {"negative minimum -60 squares above 2500", F_NEGATIVE_60, F_100, false},
    {"negative minimum -49.5 squares below 2500", F_NEGATIVE_49_5, F_100, true},
    {"negative maximum -60 squares above 2500", F_ZERO, F_NEGATIVE_60, true},
    {"negative maximum -49.5 squares below 2500", F_ZERO, F_NEGATIVE_49_5, false},
    {"reversed bounds [100, 10]", F_100, F_10, false},
    {"empty bounds [50, 50]", F_50, F_50, false},
    {"minimum -0", F_NEGATIVE_ZERO, F_100, true},
    {"maximum +0", F_ZERO, F_ZERO, false},
    {"maximum -0", F_ZERO, F_NEGATIVE_ZERO, false},
    {"minimum +infinity", F_INFINITY, F_100, false},
    {"minimum -infinity", F_NEGATIVE_INFINITY, F_100, false},
    {"maximum +infinity", F_ZERO, F_INFINITY, true},
    {"maximum -infinity", F_ZERO, F_NEGATIVE_INFINITY, true},
    {"quiet NaN minimum", F_QUIET_NAN, F_100, false},
    {"quiet NaN maximum", F_ZERO, F_QUIET_NAN, false},
};

struct LodDistanceCase {
    const char* label;
    uint32_t distance_bits;
    uint32_t minimum_bits;
    uint32_t maximum_bits;
    bool dispatched;
};

// The original distance result still runs (side effect observed) but never decides the outcome.
const LodDistanceCase LOD_DISTANCE_CASES[] = {
    {"original distance 0.0 ignored", F_ZERO, F_ZERO, F_100, true},
    {"original distance FLT_MAX ignored", F_FLT_MAX, F_ZERO, F_100, true},
    {"original distance quiet NaN ignored", F_QUIET_NAN, F_ZERO, F_100, true},
    {"original distance +infinity ignored", F_INFINITY, F_ZERO, F_100, true},
    {"original distance 8000 inside [60, 100] still rejected", F_8000, F_60, F_100, false},
};

struct LodMutationCase {
    const char* label;
    size_t variant;
    uint32_t minimum_bits;
    uint32_t maximum_bits;
    uint32_t field_offset;
    uint32_t mutated_value;
    bool dispatched;
    int32_t final_child_offset;
};

// Every mutation happens inside the declared distance-service callback, before the actual helper call.
const LodMutationCase LOD_MUTATION_CASES[] = {
    {"late child read: distance service sets child 0, node itself dispatched", 2u, F_ZERO, F_100,
        CULL_LOD_CHILD_OFFSET, 0u, true, 0},
    {"late minimum read: distance service lowers minimum 60 to 0, child dispatched", 1u, F_60, F_100,
        CULL_LOD_MINIMUM_OFFSET, F_ZERO, true, LOD_CHILD_OFFSET},
    {"late maximum read: distance service lowers maximum 100 to 10, no dispatch", 0u, F_ZERO, F_100,
        CULL_LOD_MAXIMUM_OFFSET, F_10, false, LOD_CHILD_OFFSET},
};

void run_lod_case(const LodVariant& variant, uint32_t minimum_bits, uint32_t maximum_bits, uint32_t distance_bits,
                  bool dispatched, const std::string& label) {
    begin_case();
    script.distance_bits = distance_bits;
    seed_lod_node(NODE_PRIMARY, maximum_bits, minimum_bits, LOD_CHILD_OFFSET);
    run_owner(*variant.owner, NODE_PRIMARY, lod_spans(variant), label);
    expect_trace(lod_rows(variant, NODE_PRIMARY, dispatched, relative_address(NODE_PRIMARY, LOD_CHILD_OFFSET)),
        *variant.owner, label);
    expect_lod_effects(variant, label);
    expect_child_count(count_of(dispatched), label);
}

void run_lod_mutation_case(const LodMutationCase& mutation) {
    const LodVariant& variant = LOD_VARIANTS[mutation.variant];
    const std::string label = std::string(variant.owner->name) + " " + mutation.label;
    const uint32_t field = NODE_PRIMARY + mutation.field_offset;
    begin_case();
    seed_lod_node(NODE_PRIMARY, mutation.maximum_bits, mutation.minimum_bits, LOD_CHILD_OFFSET);
    install_word_mutation(SVC_DISTANCE, 0u, field, mutation.mutated_value);
    Spans spans = lod_spans(variant);
    spans.push_back(word_span(field));
    run_owner(*variant.owner, NODE_PRIMARY, spans, label);
    const uint32_t child_address = relative_address(NODE_PRIMARY, mutation.final_child_offset);
    expect_trace(lod_rows(variant, NODE_PRIMARY, mutation.dispatched, child_address), *variant.owner, label);
    expect_lod_effects(variant, label);
    expect_word(field, mutation.mutated_value, label + ": declared mutation kept");
    expect_child_count(count_of(mutation.dispatched), label);
}

// The single negative-mode target: an ordinary actual positive case whose one child-count literal may change.
void case_negative_target(bool negative_expectation) {
    const LodVariant& variant = LOD_VARIANTS[1];
    const std::string label = "func_800DD2E8 ordinary inside [0, 100] (negative-expectation target)";
    begin_case();
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    run_owner(*variant.owner, NODE_PRIMARY, lod_spans(variant), label);
    expect_trace(lod_rows(variant, NODE_PRIMARY, true, relative_address(NODE_PRIMARY, LOD_CHILD_OFFSET)),
        *variant.owner, label);
    expect_lod_effects(variant, label);
    uint32_t expected_children = POSITIVE_EXPECTED_CHILDREN;
    if (negative_expectation) {
        expected_children = NEGATIVE_EXPECTED_CHILDREN;
    }
    expect_child_count(expected_children, label);
}

void family_lod_variants() {
    for (const LodVariant& variant : LOD_VARIANTS) {
        run_lod_case(variant, F_ZERO, F_100, DEFAULT_DISTANCE_BITS, true,
            std::string(variant.owner->name) + " ordinary transform, distance, actual helper and dispatch");
    }
    size_t rotation = 0u;
    for (const LodRangeCase& range : LOD_RANGE_CASES) {
        const LodVariant& variant = LOD_VARIANTS[rotation % LOD_VARIANT_COUNT];
        rotation += 1u;
        run_lod_case(variant, range.minimum_bits, range.maximum_bits, DEFAULT_DISTANCE_BITS, range.dispatched,
            std::string(variant.owner->name) + " range: " + range.label);
    }
    for (const LodDistanceCase& distance : LOD_DISTANCE_CASES) {
        const LodVariant& variant = LOD_VARIANTS[rotation % LOD_VARIANT_COUNT];
        rotation += 1u;
        run_lod_case(variant, distance.minimum_bits, distance.maximum_bits, distance.distance_bits, distance.dispatched,
            std::string(variant.owner->name) + " " + distance.label);
    }
    for (const LodMutationCase& mutation : LOD_MUTATION_CASES) {
        run_lod_mutation_case(mutation);
    }
    case_negative_target(false);
}

// ---- Family 4: box owners func_800DDC28 and func_800DDD14 ----
struct ScalarBoxCase {
    const char* label;
    uint32_t scale_bits;
    HalfTriple minimum;
    HalfTriple maximum;
    FloatTriple expected_minimum;
    FloatTriple expected_maximum;
    int16_t child;
    uint32_t predicate;
};

const ScalarBoxCase SCALAR_BOX_CASES[] = {
    {"signed16 extremes times 2.0, negative child, predicate 1", SCALE_DEFAULT_BITS,
        {-3, 4, 32767}, {-32768, 10, 7}, {-6.0f, 8.0f, 65534.0f}, {-65536.0f, 20.0f, 14.0f}, -0x40, 1u},
    {"times -1.5 with a signed zero result, predicate 0 still dispatches", SCALE_NEGATIVE_ONE_AND_HALF_BITS,
        {2, -4, 1}, {6, 0, -2}, {-3.0f, 6.0f, -1.5f}, {-9.0f, -0.0f, 3.0f}, 0x18, 0u},
};

std::vector<Expected> scalar_box_rows(const FloatTriple& minimum, const FloatTriple& maximum, uint32_t child_address) {
    std::vector<Expected> rows;
    rows.push_back(row(SVC_BOX_PREDICATE, local_a(), local_b(), joined(triple_bits(minimum), triple_bits(maximum))));
    rows.push_back(helper_row(HELPER_BBOX_VISIBLE, BBOX_VISIBLE));
    rows.push_back(dispatch_row(child_address));
    return rows;
}

void run_scalar_box_case(const ScalarBoxCase& scalar) {
    const std::string label = std::string("func_800DDC28 ") + scalar.label;
    begin_case();
    write_guest_word(CONTEXT_SCALE, scalar.scale_bits);
    script.box_predicate = scalar.predicate;
    seed_box_node(NODE_PRIMARY, scalar.minimum, scalar.maximum, scalar.child);
    run_owner(OWNER_DDC28, NODE_PRIMARY, Spans{word_span(EFFECT_BOX_PREDICATE_WORD)}, label);
    expect_trace(scalar_box_rows(scalar.expected_minimum, scalar.expected_maximum,
        relative_address(NODE_PRIMARY, scalar.child)), OWNER_DDC28, label);
    expect_word(EFFECT_BOX_PREDICATE_WORD, BOX_PREDICATE_EFFECT_TAG + 1u, label + ": original predicate side effect");
    expect_child_count(1u, label);
}

void case_scalar_box_late_child() {
    const std::string label = "func_800DDC28 late child read: predicate service sets child 0, node itself dispatched";
    const uint32_t child_field = NODE_PRIMARY + CULL_BOX_CHILD_OFFSET;
    begin_case();
    seed_box_node(NODE_PRIMARY, BOX_MINIMUM, BOX_MAXIMUM, BOX_CHILD_OFFSET);
    install_halfword_mutation(SVC_BOX_PREDICATE, child_field, 0);
    run_owner(OWNER_DDC28, NODE_PRIMARY, Spans{word_span(EFFECT_BOX_PREDICATE_WORD), halfword_span(child_field)}, label);
    expect_trace(scalar_box_rows(BOX_MINIMUM_SCALED, BOX_MAXIMUM_SCALED, NODE_PRIMARY), OWNER_DDC28, label);
    expect_word(EFFECT_BOX_PREDICATE_WORD, BOX_PREDICATE_EFFECT_TAG + 1u, label + ": original predicate side effect");
    expect_child_count(1u, label);
}

// Conversions (min, max), scales (min, max), adds (min, max), then the predicate.
std::vector<Expected> converted_box_prefix_rows(uint32_t node, uint32_t second_scale_bits, uint32_t second_position,
                                                const std::vector<uint32_t>& second_position_bits) {
    std::vector<Expected> rows;
    rows.push_back(row(SVC_VEC3S_TO_VEC3F, local_a(), exact(node + CULL_BOX_MINIMUM_OFFSET), half_words(BOX_MINIMUM)));
    rows.push_back(row(SVC_VEC3S_TO_VEC3F, local_b(), exact(node + CULL_BOX_MAXIMUM_OFFSET), half_words(BOX_MAXIMUM)));
    rows.push_back(row(SVC_VECTOR_SCALE, local_a(), exact(SCALE_DEFAULT_BITS), scripted_vector(SVC_VEC3S_TO_VEC3F, 0u)));
    rows.push_back(row(SVC_VECTOR_SCALE, local_b(), exact(second_scale_bits), scripted_vector(SVC_VEC3S_TO_VEC3F, 1u)));
    rows.push_back(row(SVC_VECTOR_ADD, local_a(), exact(POSITION_VECTOR),
        joined(scripted_vector(SVC_VECTOR_SCALE, 0u), POSITION_PRIMARY_BITS)));
    rows.push_back(row(SVC_VECTOR_ADD, local_b(), exact(second_position),
        joined(scripted_vector(SVC_VECTOR_SCALE, 1u), second_position_bits)));
    rows.push_back(row(SVC_BOX_PREDICATE, local_a(), local_b(),
        joined(scripted_vector(SVC_VECTOR_ADD, 0u), scripted_vector(SVC_VECTOR_ADD, 1u))));
    return rows;
}

std::vector<Expected> converted_box_rows(uint32_t node, uint32_t second_scale_bits, uint32_t second_position,
                                         const std::vector<uint32_t>& second_position_bits, uint32_t child_address) {
    std::vector<Expected> rows = converted_box_prefix_rows(node, second_scale_bits, second_position, second_position_bits);
    rows.push_back(helper_row(HELPER_BBOX_VISIBLE, BBOX_VISIBLE));
    rows.push_back(dispatch_row(child_address));
    return rows;
}

struct ConvertedBoxCase {
    const char* label;
    uint32_t predicate;
    int16_t child;
    bool mutate_scale_and_position;
    bool late_child_zero;
};

const ConvertedBoxCase CONVERTED_BOX_CASES[] = {
    {"conversions, scales, adds, then predicate; actual helper dispatches", 1u, BOX_CHILD_OFFSET, false, false},
    {"predicate 0 still dispatches; negative child sign-extends", 0u, -0x20, false, false},
    {"scale and position pointer are read after each original service", 1u, BOX_CHILD_OFFSET, true, false},
    {"late child read: predicate service sets child 0, node itself dispatched", 1u, BOX_CHILD_OFFSET, false, true},
};

void run_converted_box_case(const ConvertedBoxCase& converted) {
    const std::string label = std::string("func_800DDD14 ") + converted.label;
    begin_case();
    script.box_predicate = converted.predicate;
    seed_box_node(NODE_PRIMARY, BOX_MINIMUM, BOX_MAXIMUM, converted.child);
    Spans spans{word_span(EFFECT_BOX_PREDICATE_WORD)};
    uint32_t second_scale = SCALE_DEFAULT_BITS;
    uint32_t second_position = POSITION_VECTOR;
    std::vector<uint32_t> second_position_bits = POSITION_PRIMARY_BITS;
    if (converted.mutate_scale_and_position) {
        install_word_mutation(SVC_VECTOR_SCALE, 0u, CONTEXT_SCALE, SCALE_BOX_MUTATED_BITS);
        install_word_mutation(SVC_VECTOR_ADD, 0u, CONTEXT_POSITION, ALTERNATE_POSITION_VECTOR);
        spans.push_back(word_span(CONTEXT_SCALE));
        spans.push_back(word_span(CONTEXT_POSITION));
        second_scale = SCALE_BOX_MUTATED_BITS;
        second_position = ALTERNATE_POSITION_VECTOR;
        second_position_bits = POSITION_ALTERNATE_BITS;
    }
    uint32_t child_address = relative_address(NODE_PRIMARY, converted.child);
    if (converted.late_child_zero) {
        const uint32_t child_field = NODE_PRIMARY + CULL_BOX_CHILD_OFFSET;
        install_halfword_mutation(SVC_BOX_PREDICATE, child_field, 0);
        spans.push_back(halfword_span(child_field));
        child_address = NODE_PRIMARY;
    }
    run_owner(OWNER_DDD14, NODE_PRIMARY, spans, label);
    expect_trace(converted_box_rows(NODE_PRIMARY, second_scale, second_position, second_position_bits, child_address),
        OWNER_DDD14, label);
    expect_word(EFFECT_BOX_PREDICATE_WORD, BOX_PREDICATE_EFFECT_TAG + 1u, label + ": original predicate side effect");
    expect_child_count(1u, label);
}

void family_boxes() {
    for (const ScalarBoxCase& scalar : SCALAR_BOX_CASES) {
        run_scalar_box_case(scalar);
    }
    case_scalar_box_late_child();
    for (const ConvertedBoxCase& converted : CONVERTED_BOX_CASES) {
        run_converted_box_case(converted);
    }
}

// ---- Family 5: sphere owners func_800DDF14, func_800DDFA0 and func_800DDDC4 ----
enum class SphereRoute { ScaleOnly, ScalePosition, BoneScaled, BoneStatic, BoneAnimated };

std::vector<Expected> sphere_rows(SphereRoute route, uint32_t node, Word center, uint32_t ordinal, int16_t bone,
                                  uint32_t radius_bits, bool dispatched, uint32_t child_address) {
    std::vector<Expected> rows;
    rows.push_back(row(SVC_VEC3S_TO_VEC3F, center, exact(node + CULL_SPHERE_CENTER_OFFSET), half_words(SPHERE_CENTER)));
    std::vector<uint32_t> predicate_center;
    if (route == SphereRoute::ScaleOnly || route == SphereRoute::BoneScaled) {
        rows.push_back(row(SVC_VECTOR_SCALE, center, exact(SCALE_DEFAULT_BITS), scripted_vector(SVC_VEC3S_TO_VEC3F, ordinal)));
        predicate_center = scripted_vector(SVC_VECTOR_SCALE, ordinal);
    } else if (route == SphereRoute::ScalePosition) {
        rows.push_back(row(SVC_VECTOR_SCALE, center, exact(SCALE_DEFAULT_BITS), scripted_vector(SVC_VEC3S_TO_VEC3F, ordinal)));
        rows.push_back(row(SVC_VECTOR_ADD, center, exact(POSITION_VECTOR),
            joined(scripted_vector(SVC_VECTOR_SCALE, ordinal), POSITION_PRIMARY_BITS)));
        predicate_center = scripted_vector(SVC_VECTOR_ADD, ordinal);
    } else if (route == SphereRoute::BoneStatic) {
        rows.push_back(row(SVC_MATRIX_POINT, center, center, scripted_vector(SVC_VEC3S_TO_VEC3F, ordinal)));
        predicate_center = scripted_vector(SVC_MATRIX_POINT, ordinal);
    } else {
        const uint32_t bone_word = uint32_t(int32_t(bone));
        rows.push_back(row(SVC_BONE_LOOKUP, exact(ANIMATION_LIST), exact(bone_word), std::vector<uint32_t>{}));
        rows.push_back(row(SVC_MATRIX_PUSH, exact(DATA_BONE_SCRATCH), exact(BONE_MATRIX), std::vector<uint32_t>{}));
        rows.push_back(row(SVC_MATRIX_POINT, center, center, scripted_vector(SVC_VEC3S_TO_VEC3F, ordinal)));
        rows.push_back(row(SVC_MATRIX_POP, any_word(), any_word(), std::vector<uint32_t>{}));
        predicate_center = scripted_vector(SVC_MATRIX_POINT, ordinal);
    }
    rows.push_back(row(SVC_SPHERE_PREDICATE, center, exact(radius_bits), predicate_center));
    rows.push_back(helper_row(HELPER_BBOX_VISIBLE, BBOX_VISIBLE));
    if (dispatched) {
        rows.push_back(dispatch_row(child_address));
    }
    return rows;
}

struct SphereCase {
    const char* label;
    const OwnerSubject* owner;
    SphereRoute route;
    int16_t bone;
    int16_t child;
    uint32_t predicate;
    const char* scale_mutation_service;
    bool late_child_zero;
    uint32_t radius_bits;
    bool dispatched;
};

const SphereCase SPHERE_CASES[] = {
    {"scale-only route", &OWNER_DDF14, SphereRoute::ScaleOnly, 0, SPHERE_CHILD_OFFSET, 1u, nullptr, false,
        RADIUS_DEFAULT_BITS, true},
    {"predicate 0 still dispatches; negative child sign-extends", &OWNER_DDF14, SphereRoute::ScaleOnly, 0, -0x10, 0u,
        nullptr, false, RADIUS_DEFAULT_BITS, true},
    {"child 0 keeps original effects and one actual helper, no dispatch", &OWNER_DDF14, SphereRoute::ScaleOnly, 0, 0,
        1u, nullptr, false, RADIUS_DEFAULT_BITS, false},
    {"radius reads scale after the scale service", &OWNER_DDF14, SphereRoute::ScaleOnly, 0, SPHERE_CHILD_OFFSET, 1u,
        SVC_VECTOR_SCALE, false, RADIUS_MUTATED_BITS, true},
    {"late child read: predicate service sets child 0, dispatch suppressed", &OWNER_DDF14, SphereRoute::ScaleOnly, 0,
        SPHERE_CHILD_OFFSET, 1u, nullptr, true, RADIUS_DEFAULT_BITS, false},
    {"scale and position route", &OWNER_DDFA0, SphereRoute::ScalePosition, 0, SPHERE_CHILD_OFFSET, 1u, nullptr, false,
        RADIUS_DEFAULT_BITS, true},
    {"predicate 0 still dispatches", &OWNER_DDFA0, SphereRoute::ScalePosition, 0, SPHERE_CHILD_OFFSET, 0u, nullptr,
        false, RADIUS_DEFAULT_BITS, true},
    {"child 0 keeps original effects and one actual helper, no dispatch", &OWNER_DDFA0, SphereRoute::ScalePosition, 0,
        0, 1u, nullptr, false, RADIUS_DEFAULT_BITS, false},
    {"radius reads scale after the add service", &OWNER_DDFA0, SphereRoute::ScalePosition, 0, SPHERE_CHILD_OFFSET, 1u,
        SVC_VECTOR_ADD, false, RADIUS_MUTATED_BITS, true},
    {"bone -1 scaled route", &OWNER_DDDC4, SphereRoute::BoneScaled, -1, SPHERE_CHILD_OFFSET, 1u, nullptr, false,
        RADIUS_DEFAULT_BITS, true},
    {"bone -1 child 0 keeps original effects and one actual helper", &OWNER_DDDC4, SphereRoute::BoneScaled, -1, 0, 1u,
        nullptr, false, RADIUS_DEFAULT_BITS, false},
    {"bone 5 with NULL animation: point transform only", &OWNER_DDDC4, SphereRoute::BoneStatic, 5, SPHERE_CHILD_OFFSET,
        1u, nullptr, false, RADIUS_DEFAULT_BITS, true},
    {"bone 5 animated: lookup, push, point transform, pop", &OWNER_DDDC4, SphereRoute::BoneAnimated, 5,
        SPHERE_CHILD_OFFSET, 1u, nullptr, false, RADIUS_DEFAULT_BITS, true},
    {"bone -2 animated, predicate 0, negative child", &OWNER_DDDC4, SphereRoute::BoneAnimated, -2, -0x10, 0u, nullptr,
        false, RADIUS_DEFAULT_BITS, true},
    {"transformed radius reads scale after the conversion", &OWNER_DDDC4, SphereRoute::BoneAnimated, 5,
        SPHERE_CHILD_OFFSET, 1u, SVC_VEC3S_TO_VEC3F, false, RADIUS_MUTATED_BITS, true},
    {"bone 5 NULL animation late child 0 suppresses dispatch", &OWNER_DDDC4, SphereRoute::BoneStatic, 5,
        SPHERE_CHILD_OFFSET, 1u, nullptr, true, RADIUS_DEFAULT_BITS, false},
};

void run_sphere_case(const SphereCase& sphere) {
    const std::string label = std::string(sphere.owner->name) + " " + sphere.label;
    begin_case();
    script.sphere_predicate = sphere.predicate;
    if (sphere.route == SphereRoute::BoneAnimated) {
        write_guest_word(CONTEXT_ANIMATION, ANIMATION_LIST);
    }
    seed_sphere_node(NODE_PRIMARY, sphere.child, sphere.bone);
    Spans spans{word_span(EFFECT_SPHERE_PREDICATE_WORD)};
    if (sphere.scale_mutation_service != nullptr) {
        install_word_mutation(sphere.scale_mutation_service, 0u, CONTEXT_SCALE, SCALE_SPHERE_MUTATED_BITS);
        spans.push_back(word_span(CONTEXT_SCALE));
    }
    if (sphere.late_child_zero) {
        const uint32_t child_field = NODE_PRIMARY + CULL_SPHERE_CHILD_OFFSET;
        install_halfword_mutation(SVC_SPHERE_PREDICATE, child_field, 0);
        spans.push_back(halfword_span(child_field));
    }
    run_owner(*sphere.owner, NODE_PRIMARY, spans, label);
    expect_trace(sphere_rows(sphere.route, NODE_PRIMARY, local_a(), 0u, sphere.bone, sphere.radius_bits, sphere.dispatched,
        relative_address(NODE_PRIMARY, sphere.child)), *sphere.owner, label);
    expect_word(EFFECT_SPHERE_PREDICATE_WORD, SPHERE_PREDICATE_EFFECT_TAG + 1u, label + ": original predicate side effect");
    expect_child_count(count_of(sphere.dispatched), label);
}

void family_spheres() {
    for (const SphereCase& sphere : SPHERE_CASES) {
        run_sphere_case(sphere);
    }
}

// ---- Family 6: one bounded nested owner at the component double ----
void case_nested_component_dispatch() {
    const std::string label = "nested: func_800DD2E8 dispatch schedules func_800DDD14 on one synthetic node";
    const LodVariant& outer = LOD_VARIANTS[1];
    constexpr size_t OUTER_DISPATCH_INDEX = 3u;
    begin_case();
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    seed_box_node(NODE_NESTED, BOX_MINIMUM, BOX_MAXIMUM, BOX_CHILD_OFFSET);
    nested_schedule.push_back(NestedOwner{&OWNER_DDD14, NODE_NESTED});
    Spans spans = lod_spans(outer);
    spans.push_back(word_span(EFFECT_BOX_PREDICATE_WORD));
    run_owner(*outer.owner, NODE_PRIMARY, spans, label);
    require(events.size() > OUTER_DISPATCH_INDEX, label + ": outer dispatch was not reached: [" + event_names() + "]");
    const uint32_t dispatch_sp = events[OUTER_DISPATCH_INDEX].stack_pointer;
    const uint32_t nested_sp = dispatch_sp - OWNER_DDD14.frame;
    require(nested_sp >= STACK_LOW, label + ": nested frame inside the finite fixture stack shape");
    std::vector<Expected> rows = lod_rows(outer, NODE_PRIMARY, true, relative_address(NODE_PRIMARY, LOD_CHILD_OFFSET));
    rows.push_back(enter_row(OWNER_DDD14, NODE_NESTED, dispatch_sp));
    std::vector<Expected> nested_rows = converted_box_rows(NODE_NESTED, SCALE_DEFAULT_BITS, POSITION_VECTOR,
        POSITION_PRIMARY_BITS, relative_address(NODE_NESTED, BOX_CHILD_OFFSET));
    for (Expected& nested : nested_rows) {
        place(nested, nested_sp, dispatch_sp, 2u);
        rows.push_back(nested);
    }
    expect_trace(rows, *outer.owner, label);
    expect_lod_effects(outer, label);
    expect_word(EFFECT_BOX_PREDICATE_WORD, BOX_PREDICATE_EFFECT_TAG + 1u, label + ": nested predicate side effect");
    require(nested_next == 1u, label + ": exactly one scheduled nested owner ran");
    expect_child_count(2u, label);
}

void family_nested() {
    case_nested_component_dispatch();
}

// ---- Family 7: deliberate ServiceStops, the depth guard and unknown dynamic lookups ----
void case_stop_at_distance() {
    const LodVariant& variant = LOD_VARIANTS[1];
    const std::string label = "ServiceStop at func_800EEB40 inside func_800DD2E8";
    begin_case();
    seed_lod_node(NODE_PRIMARY, F_100, F_ZERO, LOD_CHILD_OFFSET);
    install_stop(SVC_DISTANCE);
    run_owner_to_abnormal_end(*variant.owner, NODE_PRIMARY, Spans{vector_span(variant.destination)},
        AbnormalEnd::ServiceStopped, SVC_DISTANCE, label);
    expect_trace(lod_prefix_rows(variant, NODE_PRIMARY), *variant.owner, label);
    expect_vector(variant.destination, scripted_vector(variant.transform, 0u), label + ": reached transform effect kept");
    expect_word(EFFECT_DISTANCE_WORD, 0u, label + ": the stopped distance service left no effect");
    expect_child_count(0u, label);
}

void case_stop_at_box_predicate() {
    const std::string label = "ServiceStop at func_800E3D0C inside func_800DDD14";
    begin_case();
    seed_box_node(NODE_PRIMARY, BOX_MINIMUM, BOX_MAXIMUM, BOX_CHILD_OFFSET);
    install_stop(SVC_BOX_PREDICATE);
    run_owner_to_abnormal_end(OWNER_DDD14, NODE_PRIMARY, Spans{}, AbnormalEnd::ServiceStopped, SVC_BOX_PREDICATE, label);
    expect_trace(converted_box_prefix_rows(NODE_PRIMARY, SCALE_DEFAULT_BITS, POSITION_VECTOR, POSITION_PRIMARY_BITS),
        OWNER_DDD14, label);
    expect_word(EFFECT_BOX_PREDICATE_WORD, 0u, label + ": the stopped predicate left no effect");
    expect_child_count(0u, label);
}

void case_stop_in_animated_sphere(const char* service, size_t reached_rows) {
    const std::string label = std::string("ServiceStop at ") + service + " inside animated func_800DDDC4";
    begin_case();
    write_guest_word(CONTEXT_ANIMATION, ANIMATION_LIST);
    seed_sphere_node(NODE_PRIMARY, SPHERE_CHILD_OFFSET, 5);
    install_stop(service);
    run_owner_to_abnormal_end(OWNER_DDDC4, NODE_PRIMARY, Spans{}, AbnormalEnd::ServiceStopped, service, label);
    const std::vector<Expected> rows = sphere_rows(SphereRoute::BoneAnimated, NODE_PRIMARY, local_a(), 0u, 5,
        RADIUS_DEFAULT_BITS, true, relative_address(NODE_PRIMARY, SPHERE_CHILD_OFFSET));
    expect_trace(first_rows(rows, reached_rows), OWNER_DDDC4, label);
    expect_word(EFFECT_SPHERE_PREDICATE_WORD, 0u, label + ": the predicate was not reached");
    expect_child_count(0u, label);
}

void case_stop_at_component() {
    const std::string label = "ServiceStop at the func_800DE2A4 component boundary inside func_800DDF14";
    begin_case();
    seed_sphere_node(NODE_PRIMARY, SPHERE_CHILD_OFFSET, 0);
    install_stop(COMPONENT_DISPATCH);
    run_owner_to_abnormal_end(OWNER_DDF14, NODE_PRIMARY, Spans{word_span(EFFECT_SPHERE_PREDICATE_WORD)},
        AbnormalEnd::ServiceStopped, COMPONENT_DISPATCH, label);
    expect_trace(sphere_rows(SphereRoute::ScaleOnly, NODE_PRIMARY, local_a(), 0u, 0, RADIUS_DEFAULT_BITS, true,
        relative_address(NODE_PRIMARY, SPHERE_CHILD_OFFSET)), OWNER_DDF14, label);
    expect_word(EFFECT_SPHERE_PREDICATE_WORD, SPHERE_PREDICATE_EFFECT_TAG + 1u, label + ": reached predicate effect kept");
    expect_child_count(1u, label);
}

void case_depth_refused() {
    const std::string label = "depth guard: a third active actual owner is refused at the nested component double";
    constexpr size_t OUTER_DISPATCH_INDEX = 4u;
    begin_case();
    seed_sphere_node(NODE_PRIMARY, SPHERE_CHILD_OFFSET, 0);
    seed_sphere_node(NODE_NESTED, SPHERE_CHILD_OFFSET, 0);
    seed_sphere_node(NODE_THIRD, SPHERE_CHILD_OFFSET, 0);
    nested_schedule.push_back(NestedOwner{&OWNER_DDF14, NODE_NESTED});
    nested_schedule.push_back(NestedOwner{&OWNER_DDF14, NODE_THIRD});
    run_owner_to_abnormal_end(OWNER_DDF14, NODE_PRIMARY, Spans{word_span(EFFECT_SPHERE_PREDICATE_WORD)},
        AbnormalEnd::DepthRefusedEnd, "", label);
    require(events.size() > OUTER_DISPATCH_INDEX, label + ": outer dispatch was not reached: [" + event_names() + "]");
    const uint32_t dispatch_sp = events[OUTER_DISPATCH_INDEX].stack_pointer;
    const uint32_t nested_sp = dispatch_sp - OWNER_DDF14.frame;
    std::vector<Expected> rows = sphere_rows(SphereRoute::ScaleOnly, NODE_PRIMARY, local_a(), 0u, 0, RADIUS_DEFAULT_BITS,
        true, relative_address(NODE_PRIMARY, SPHERE_CHILD_OFFSET));
    rows.push_back(enter_row(OWNER_DDF14, NODE_NESTED, dispatch_sp));
    std::vector<Expected> nested_rows = sphere_rows(SphereRoute::ScaleOnly, NODE_NESTED, local_b(), 1u, 0,
        RADIUS_DEFAULT_BITS, true, relative_address(NODE_NESTED, SPHERE_CHILD_OFFSET));
    for (Expected& nested : nested_rows) {
        place(nested, nested_sp, dispatch_sp, 2u);
        rows.push_back(nested);
    }
    expect_trace(rows, OWNER_DDF14, label);
    expect_word(EFFECT_SPHERE_PREDICATE_WORD, SPHERE_PREDICATE_EFFECT_TAG + 2u, label + ": both reached predicate effects");
    require(nested_next == 2u, label + ": the third owner was consumed and refused");
    expect_child_count(2u, label);
}

void case_unknown_dynamic_lookup() {
    const std::string label = "get_function refuses every dynamic lookup";
    begin_case();
    bool refused = false;
    try {
        static_cast<void>(get_function(int32_t(CULL_FIXTURE_COMPONENT_LINKED_ADDRESS)));
    } catch (const UnknownCall&) {
        refused = true;
    }
    require(refused, label + ": no fallback provider may answer");
    require(events.empty(), label + ": no boundary was reached");
}

void family_stops_and_guards() {
    case_stop_at_distance();
    case_stop_at_box_predicate();
    case_stop_in_animated_sphere(SVC_BONE_LOOKUP, 2u);
    case_stop_in_animated_sphere(SVC_MATRIX_POINT, 4u);
    case_stop_at_component();
    case_depth_refused();
    case_unknown_dynamic_lookup();
}

// ---- Image custody and process modes ----
void require_extent_in_image(const char* name, uint32_t address, uint32_t bytes) {
    const uint32_t image_end = CULL_FIXTURE_IMAGE_ORIGIN + CULL_FIXTURE_IMAGE_BYTES;
    require(address >= CULL_FIXTURE_IMAGE_ORIGIN && address + bytes <= image_end,
        std::string(name) + " extent lies outside the generated image");
}

void load_image() {
    std::ifstream file(CULL_FIXTURE_IMAGE_PATH, std::ios::binary);
    require(bool(file), std::string("cannot open ") + CULL_FIXTURE_IMAGE_PATH);
    const std::vector<uint8_t> image((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    require(image.size() == CULL_FIXTURE_IMAGE_BYTES, "image size differs from the generated extent");
    const uint32_t origin_offset = CULL_FIXTURE_IMAGE_ORIGIN - RAM_BASE;
    require(CULL_FIXTURE_IMAGE_BYTES <= RAM_BYTES - origin_offset, "image does not fit the synthetic RAM");
    pristine.assign(RAM_BYTES, 0u);
    for (uint32_t index = 0u; index < CULL_FIXTURE_IMAGE_BYTES; ++index) {
        // Big-endian image byte i lands at guest origin + i (MEM_B convention); no image byte is repaired.
        pristine[(origin_offset + index) ^ 3u] = image[index];
    }
    ram = pristine;
    guest_ram = ram.data();
    require_extent_in_image("func_800DD214", CULL_FIXTURE_ADDRESS_FUNC_800DD214, CULL_FIXTURE_BYTES_FUNC_800DD214);
    require_extent_in_image("func_800DD2E8", CULL_FIXTURE_ADDRESS_FUNC_800DD2E8, CULL_FIXTURE_BYTES_FUNC_800DD2E8);
    require_extent_in_image("func_800DD37C", CULL_FIXTURE_ADDRESS_FUNC_800DD37C, CULL_FIXTURE_BYTES_FUNC_800DD37C);
    require_extent_in_image("func_800DDC28", CULL_FIXTURE_ADDRESS_FUNC_800DDC28, CULL_FIXTURE_BYTES_FUNC_800DDC28);
    require_extent_in_image("func_800DDD14", CULL_FIXTURE_ADDRESS_FUNC_800DDD14, CULL_FIXTURE_BYTES_FUNC_800DDD14);
    require_extent_in_image("func_800DDDC4", CULL_FIXTURE_ADDRESS_FUNC_800DDDC4, CULL_FIXTURE_BYTES_FUNC_800DDDC4);
    require_extent_in_image("func_800DDF14", CULL_FIXTURE_ADDRESS_FUNC_800DDF14, CULL_FIXTURE_BYTES_FUNC_800DDF14);
    require_extent_in_image("func_800DDFA0", CULL_FIXTURE_ADDRESS_FUNC_800DDFA0, CULL_FIXTURE_BYTES_FUNC_800DDFA0);
    require_extent_in_image("tooie_bk_lod_distance", CULL_FIXTURE_ADDRESS_TOOIE_BK_LOD_DISTANCE,
        CULL_FIXTURE_BYTES_TOOIE_BK_LOD_DISTANCE);
    require_extent_in_image("tooie_bk_bbox_visible", CULL_FIXTURE_ADDRESS_TOOIE_BK_BBOX_VISIBLE,
        CULL_FIXTURE_BYTES_TOOIE_BK_BBOX_VISIBLE);
    require_extent_in_image("func_800DE2A4", CULL_FIXTURE_COMPONENT_LINKED_ADDRESS, CULL_FIXTURE_COMPONENT_BYTES);
}

void run_group(const std::string& label, const std::function<void()>& body) {
    try {
        body();
    } catch (const ServiceStop& stop) {
        throw Fail(label + ": unexpected ServiceStop: " + stop.what());
    } catch (const DepthRefused& refused) {
        throw Fail(label + ": depth guard: " + refused.what());
    } catch (const UnknownCall& unknown) {
        throw Fail(label + ": unrecognized dynamic call: " + unknown.what());
    } catch (const ArgumentMisuse& misuse) {
        throw Fail(label + ": boundary argument misuse: " + misuse.what());
    } catch (const ChildCountMismatch& mismatch) {
        throw Fail(label + ": child-count assertion: " + mismatch.what());
    } catch (const Fail& failure) {
        throw Fail(label + ": assertion: " + failure.what());
    }
}

int run_positive() {
    const FloatMapping mappings[] = {FloatMapping::Fr0, FloatMapping::Fr1};
    for (FloatMapping mapping : mappings) {
        float_mapping = mapping;
        const std::string prefix = std::string("[") + mapping_name(mapping) + "] ";
        run_group(prefix + "family 1 direct actual helpers and entry guards", family_helpers_and_guards);
        run_group(prefix + "family 2 func_800DD214 ordinal route", family_ordinal_route);
        run_group(prefix + "family 3 LOD transform variants and ranges", family_lod_variants);
        run_group(prefix + "family 4 box owners", family_boxes);
        run_group(prefix + "family 5 sphere routes", family_spheres);
        run_group(prefix + "family 6 bounded nested component dispatch", family_nested);
        run_group(prefix + "family 7 deliberate stops and guards", family_stops_and_guards);
    }
    std::cout << "cull operation fixture: all 7 declared families completed under FR0 and FR1 (" << cases_run
              << " cases)" << std::endl;
    std::cout << "  subjects: 8 actual owners and 2 actual helpers, byte-unchanged from the generated includes; helper"
              << " calls pass through recording forwarders (instrumentation, not provider binding evidence)" << std::endl;
    std::cout << "  boundaries: 13 original-service doubles and the func_800DE2A4 component double; no original math,"
              << " graph walk, table route, native registry or dynamic provider" << std::endl;
    std::cout << "  limits: synthetic 16 MiB RAM with the authenticated authored image; finite two-owner stack shape of "
              << CULL_FIXTURE_STACK_BYTES << " bytes plus " << CULL_FIXTURE_INCOMING_HOME_BYTES
              << " home bytes; no RT64, pixels, player, full graph/renderer or final E/G/F/B2/H pass" << std::endl;
    std::cout << "  input: EXTRACTED_CULL_FIXTURE_INPUT_NOT_OPERATION_PASS; this run is fixture evidence only" << std::endl;
    return 0;
}

int run_negative() {
    float_mapping = FloatMapping::Fr0;
    try {
        case_negative_target(true);
    } catch (const ChildCountMismatch& mismatch) {
        const bool designated = mismatch.actual == POSITIVE_EXPECTED_CHILDREN &&
            mismatch.expected == NEGATIVE_EXPECTED_CHILDREN;
        if (designated) {
            std::cout << "cull negative expectation refused: " << mismatch.what() << std::endl;
            return 1;
        }
        std::cout << "cull negative mode: FAIL: actual child count " << mismatch.actual
                  << " differs from the positive literal" << std::endl;
        return 1;
    }
    std::cout << "cull negative mode: FAIL: the altered child-count literal was not refused" << std::endl;
    return 1;
}

int main(int argc, char** argv) {
    bool negative_mode = false;
    if (argc == 2 && std::string(argv[1]) == "--negative-expectation") {
        negative_mode = true;
    } else if (argc != 1) {
        std::cerr << "usage: BaselineCullLodOperationTest [--negative-expectation]" << std::endl;
        return 2;
    }
    try {
        load_image();
        if (negative_mode) {
            return run_negative();
        }
        return run_positive();
    } catch (const std::exception& error) {
        std::cout << "cull operation fixture: FAIL: " << error.what() << std::endl;
        return 1;
    } catch (...) {
        std::cout << "cull operation fixture: FAIL: unknown exception" << std::endl;
        return 1;
    }
}
