// Focused actual-emission test for MIPS c.cond.fmt condition bits and regular original function
// reference call names in N64Recomp generators.
//
// Modes:
//   --emit-c OUTPUT_C
//       Uses the actual CGenerator to emit one synthetic function per comparison instruction,
//       followed by a self-contained C17 test main, into OUTPUT_C. A zero exit status means only
//       that the test source was emitted. The emitted program is compiled and run separately to
//       evaluate the generated C predicates.
//   --live
//       Uses the actual LiveGenerator to emit and execute the same synthetic functions and checks
//       the resulting condition bits against the same literal data.
//   --reference-call-names
//       Uses the actual CGenerator::emit_function_call_reference_symbol on small public-API Context
//       values and compares the emitted call text with authored literals: regular and absolute
//       original functions in the canonical rename policy gain _recomp; ordinary, already-suffixed,
//       data, imported and event symbols keep their raw name. Reference identity and lookup results
//       are checked unchanged after emission. It also checks that the actual SqrtFloat/SqrtDouble
//       unary emission keeps the native sqrtf/sqrt expressions. Source-emission regression only; not
//       native runtime, provider or player proof.
//
// Each synthetic function is built from the real N64Recomp::binary_ops row for one of the 32
// single/double comparison instructions: emit_function_start, process_binary_op on the mapped
// row, process_unary_op copying Cop1cs into GPR r2, emit_return and emit_function_end.
// Expected results come only from the literal relation rows below, indexed by the low three bits
// of the MIPS cond field. No BinaryOpType name is referenced, so the same source builds against
// patched and unpatched generator sources.
//
// Tested boundary: generator condition-bit output and reference call spelling only. This is not
// game, runtime, provider or player acceptance, and it does not test FCSR flags, traps or
// signaling-NaN exceptions.
// Correctness checks are explicit and remain active under NDEBUG; assert is not used.

#if defined(__FAST_MATH__)
#error "codegen_fp_condition_test must be built without fast-math"
#endif

#include <cinttypes>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <ios>
#include <iterator>
#include <ostream>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "recompiler/context.h"
#include "recompiler/generator.h"
#include "recompiler/operations.h"
#include "recompiler/live_recompiler.h"

namespace {

using N64Recomp::InstrId;

// Relation between the left (fs) and right (ft) comparison inputs.
enum class Relation {
    Less,
    Equal,
    Greater,
    Unordered,
};

// Literal expected condition results, indexed by the low three bits of the MIPS cond field.
// Bit 0 selects unordered, bit 1 selects equal and bit 2 selects less.
const bool expected_when_greater[8] = { false, false, false, false, false, false, false, false };
const bool expected_when_less[8] = { false, false, false, false, true, true, true, true };
const bool expected_when_equal[8] = { false, false, true, true, false, false, true, true };
const bool expected_when_unordered[8] = { false, true, false, true, false, true, false, true };

struct ComparisonInstruction {
    const char* mnemonic;
    InstrId id;
    bool is_double;
    // Low three bits of the MIPS cond field.
    unsigned int condition_bits;
};

// All 32 single/double comparison instructions. The signaling half (cond3 = 1) repeats the
// low-three-bit condition truth of the quiet half.
const ComparisonInstruction comparison_instructions[] = {
    // Single precision, cond3 = 0.
    { "c.f.s", InstrId::cpu_c_f_s, false, 0 },
    { "c.un.s", InstrId::cpu_c_un_s, false, 1 },
    { "c.eq.s", InstrId::cpu_c_eq_s, false, 2 },
    { "c.ueq.s", InstrId::cpu_c_ueq_s, false, 3 },
    { "c.olt.s", InstrId::cpu_c_olt_s, false, 4 },
    { "c.ult.s", InstrId::cpu_c_ult_s, false, 5 },
    { "c.ole.s", InstrId::cpu_c_ole_s, false, 6 },
    { "c.ule.s", InstrId::cpu_c_ule_s, false, 7 },
    // Single precision, cond3 = 1.
    { "c.sf.s", InstrId::cpu_c_sf_s, false, 0 },
    { "c.ngle.s", InstrId::cpu_c_ngle_s, false, 1 },
    { "c.seq.s", InstrId::cpu_c_seq_s, false, 2 },
    { "c.ngl.s", InstrId::cpu_c_ngl_s, false, 3 },
    { "c.lt.s", InstrId::cpu_c_lt_s, false, 4 },
    { "c.nge.s", InstrId::cpu_c_nge_s, false, 5 },
    { "c.le.s", InstrId::cpu_c_le_s, false, 6 },
    { "c.ngt.s", InstrId::cpu_c_ngt_s, false, 7 },
    // Double precision, cond3 = 0.
    { "c.f.d", InstrId::cpu_c_f_d, true, 0 },
    { "c.un.d", InstrId::cpu_c_un_d, true, 1 },
    { "c.eq.d", InstrId::cpu_c_eq_d, true, 2 },
    { "c.ueq.d", InstrId::cpu_c_ueq_d, true, 3 },
    { "c.olt.d", InstrId::cpu_c_olt_d, true, 4 },
    { "c.ult.d", InstrId::cpu_c_ult_d, true, 5 },
    { "c.ole.d", InstrId::cpu_c_ole_d, true, 6 },
    { "c.ule.d", InstrId::cpu_c_ule_d, true, 7 },
    // Double precision, cond3 = 1. The pinned rabbitizer spells c.sf.d and c.seq.d as
    // cpu_c_df_d and cpu_c_deq_d.
    { "c.sf.d", InstrId::cpu_c_df_d, true, 0 },
    { "c.ngle.d", InstrId::cpu_c_ngle_d, true, 1 },
    { "c.seq.d", InstrId::cpu_c_deq_d, true, 2 },
    { "c.ngl.d", InstrId::cpu_c_ngl_d, true, 3 },
    { "c.lt.d", InstrId::cpu_c_lt_d, true, 4 },
    { "c.nge.d", InstrId::cpu_c_nge_d, true, 5 },
    { "c.le.d", InstrId::cpu_c_le_d, true, 6 },
    { "c.ngt.d", InstrId::cpu_c_ngt_d, true, 7 },
};

struct ComparisonInput {
    const char* label;
    Relation relation;
    uint64_t left_bits;
    uint64_t right_bits;
};

// Exact 32-bit single precision input words.
const ComparisonInput single_inputs[] = {
    { "1.0 vs 2.0", Relation::Less, 0x3F800000u, 0x40000000u },
    { "2.0 vs 2.0", Relation::Equal, 0x40000000u, 0x40000000u },
    { "2.0 vs 1.0", Relation::Greater, 0x40000000u, 0x3F800000u },
    { "+0 vs -0", Relation::Equal, 0x00000000u, 0x80000000u },
    { "-0 vs +0", Relation::Equal, 0x80000000u, 0x00000000u },
    { "-inf vs +inf", Relation::Less, 0xFF800000u, 0x7F800000u },
    { "+inf vs +inf", Relation::Equal, 0x7F800000u, 0x7F800000u },
    { "+inf vs 1.0", Relation::Greater, 0x7F800000u, 0x3F800000u },
    { "qNaN vs 1.0", Relation::Unordered, 0x7FC00000u, 0x3F800000u },
    { "1.0 vs qNaN", Relation::Unordered, 0x3F800000u, 0x7FC00000u },
    { "qNaN vs qNaN", Relation::Unordered, 0x7FC00000u, 0x7FC00000u },
};

// Exact 64-bit double precision input words.
const ComparisonInput double_inputs[] = {
    { "1.0 vs 2.0", Relation::Less, 0x3FF0000000000000ull, 0x4000000000000000ull },
    { "2.0 vs 2.0", Relation::Equal, 0x4000000000000000ull, 0x4000000000000000ull },
    { "2.0 vs 1.0", Relation::Greater, 0x4000000000000000ull, 0x3FF0000000000000ull },
    { "+0 vs -0", Relation::Equal, 0x0000000000000000ull, 0x8000000000000000ull },
    { "-0 vs +0", Relation::Equal, 0x8000000000000000ull, 0x0000000000000000ull },
    { "-inf vs +inf", Relation::Less, 0xFFF0000000000000ull, 0x7FF0000000000000ull },
    { "+inf vs +inf", Relation::Equal, 0x7FF0000000000000ull, 0x7FF0000000000000ull },
    { "+inf vs 1.0", Relation::Greater, 0x7FF0000000000000ull, 0x3FF0000000000000ull },
    { "qNaN vs 1.0", Relation::Unordered, 0x7FF8000000000000ull, 0x3FF0000000000000ull },
    { "1.0 vs qNaN", Relation::Unordered, 0x3FF0000000000000ull, 0x7FF8000000000000ull },
    { "qNaN vs qNaN", Relation::Unordered, 0x7FF8000000000000ull, 0x7FF8000000000000ull },
};

const size_t expected_instruction_count = 32;
const size_t expected_instructions_per_format = 16;
// Written to r2 before each call so a missing result write cannot look like a 0 result.
const uint64_t result_sentinel = 0xA5A5A5A5A5A5A5A5ull;
// fs and ft select f0 and f2; rd selects GPR r2 for the copied condition bit.
const int left_fpr_index = 0;
const int right_fpr_index = 2;
const int result_gpr_index = 2;

bool expected_condition(Relation relation, unsigned int condition_bits) {
    switch (relation) {
        case Relation::Less:
            return expected_when_less[condition_bits];
        case Relation::Equal:
            return expected_when_equal[condition_bits];
        case Relation::Greater:
            return expected_when_greater[condition_bits];
        case Relation::Unordered:
            return expected_when_unordered[condition_bits];
    }
    return false;
}

uint64_t expected_result_word(Relation relation, unsigned int condition_bits) {
    if (expected_condition(relation, condition_bits)) {
        return 1;
    }
    return 0;
}

const char* precision_name(const ComparisonInstruction& instruction) {
    if (instruction.is_double) {
        return "double";
    }
    return "single";
}

std::span<const ComparisonInput> inputs_for(const ComparisonInstruction& instruction) {
    if (instruction.is_double) {
        return std::span<const ComparisonInput>(double_inputs);
    }
    return std::span<const ComparisonInput>(single_inputs);
}

std::string function_name_for(const ComparisonInstruction& instruction) {
    std::string name = "fpcond_";
    for (const char* cursor = instruction.mnemonic; *cursor != '\0'; cursor++) {
        if (*cursor == '.') {
            name.push_back('_');
        }
        else {
            name.push_back(*cursor);
        }
    }
    return name;
}

std::string hex_bits(uint64_t value, bool is_double) {
    int digit_count = 8;
    if (is_double) {
        digit_count = 16;
    }
    std::ostringstream text;
    text << "0x";
    text << std::uppercase << std::hex << std::setfill('0') << std::setw(digit_count);
    text << value;
    return text.str();
}

std::string c_string_literal(const char* text) {
    std::string literal;
    literal.push_back('"');
    literal.append(text);
    literal.push_back('"');
    return literal;
}

bool validate_metadata() {
    bool valid = true;
    size_t single_count = 0;
    size_t double_count = 0;
    for (const ComparisonInstruction& instruction : comparison_instructions) {
        if (instruction.condition_bits > 7) {
            std::fprintf(stderr, "ERROR: %s has condition bits %u outside 0..7\n", instruction.mnemonic, instruction.condition_bits);
            valid = false;
        }
        if (instruction.is_double) {
            double_count++;
        }
        else {
            single_count++;
        }
    }
    if (std::size(comparison_instructions) != expected_instruction_count) {
        std::fprintf(stderr, "ERROR: expected %zu comparison instructions, found %zu\n", expected_instruction_count, std::size(comparison_instructions));
        valid = false;
    }
    if (single_count != expected_instructions_per_format) {
        std::fprintf(stderr, "ERROR: expected %zu single comparisons, found %zu\n", expected_instructions_per_format, single_count);
        valid = false;
    }
    if (double_count != expected_instructions_per_format) {
        std::fprintf(stderr, "ERROR: expected %zu double comparisons, found %zu\n", expected_instructions_per_format, double_count);
        valid = false;
    }
    for (const ComparisonInput& input : single_inputs) {
        if (input.left_bits > 0xFFFFFFFFull) {
            std::fprintf(stderr, "ERROR: single input '%s' left word exceeds 32 bits\n", input.label);
            valid = false;
        }
        if (input.right_bits > 0xFFFFFFFFull) {
            std::fprintf(stderr, "ERROR: single input '%s' right word exceeds 32 bits\n", input.label);
            valid = false;
        }
    }
    return valid;
}

bool mapped_row_has_expected_shape(const ComparisonInstruction& instruction, const N64Recomp::BinaryOp& mapped_op) {
    N64Recomp::Operand expected_left = N64Recomp::Operand::Fs;
    N64Recomp::Operand expected_right = N64Recomp::Operand::Ft;
    if (instruction.is_double) {
        expected_left = N64Recomp::Operand::FsDouble;
        expected_right = N64Recomp::Operand::FtDouble;
    }
    bool valid = true;
    if (mapped_op.output != N64Recomp::Operand::Cop1cs) {
        std::fprintf(stderr, "ERROR: binary_ops row for %s does not output Cop1cs\n", instruction.mnemonic);
        valid = false;
    }
    if (mapped_op.operands.operands[0] != expected_left) {
        std::fprintf(stderr, "ERROR: binary_ops row for %s does not read the %s fs operand first\n", instruction.mnemonic, precision_name(instruction));
        valid = false;
    }
    if (mapped_op.operands.operands[1] != expected_right) {
        std::fprintf(stderr, "ERROR: binary_ops row for %s does not read the %s ft operand second\n", instruction.mnemonic, precision_name(instruction));
        valid = false;
    }
    if (mapped_op.operands.operand_operations[0] != N64Recomp::UnaryOpType::None) {
        std::fprintf(stderr, "ERROR: binary_ops row for %s transforms its fs operand\n", instruction.mnemonic);
        valid = false;
    }
    if (mapped_op.operands.operand_operations[1] != N64Recomp::UnaryOpType::None) {
        std::fprintf(stderr, "ERROR: binary_ops row for %s transforms its ft operand\n", instruction.mnemonic);
        valid = false;
    }
    return valid;
}

// Collects the actual binary_ops rows in comparison_instructions order.
bool collect_mapped_ops(std::vector<N64Recomp::BinaryOp>& mapped_ops_out) {
    mapped_ops_out.clear();
    bool all_found = true;
    for (const ComparisonInstruction& instruction : comparison_instructions) {
        auto found = N64Recomp::binary_ops.find(instruction.id);
        if (found == N64Recomp::binary_ops.end()) {
            std::fprintf(stderr, "ERROR: N64Recomp::binary_ops has no entry for %s\n", instruction.mnemonic);
            all_found = false;
            continue;
        }
        const N64Recomp::BinaryOp& mapped_op = found->second;
        if (!mapped_row_has_expected_shape(instruction, mapped_op)) {
            all_found = false;
            continue;
        }
        mapped_ops_out.push_back(mapped_op);
    }
    return all_found;
}

N64Recomp::InstructionContext make_instruction_context() {
    N64Recomp::InstructionContext instruction_context{};
    instruction_context.rd = result_gpr_index;
    instruction_context.rs = 0;
    instruction_context.rt = 0;
    instruction_context.sa = 0;
    instruction_context.fd = 0;
    instruction_context.fs = left_fpr_index;
    instruction_context.ft = right_fpr_index;
    instruction_context.cop1_cs = 0;
    instruction_context.imm16 = 0;
    instruction_context.reloc_tag_as_reference = false;
    instruction_context.reloc_type = N64Recomp::RelocType::R_MIPS_NONE;
    instruction_context.reloc_section_index = 0;
    instruction_context.reloc_target_section_offset = 0;
    return instruction_context;
}

// The existing None/Rd/Cop1cs unary copy makes the actual condition bit visible in r2.
N64Recomp::UnaryOp make_condition_copy_op() {
    N64Recomp::UnaryOp copy_op{};
    copy_op.operation = N64Recomp::UnaryOpType::None;
    copy_op.output = N64Recomp::Operand::Rd;
    copy_op.input = N64Recomp::Operand::Cop1cs;
    copy_op.check_fr = false;
    copy_op.check_nan = false;
    return copy_op;
}

// Emits one synthetic function through a generator's public methods. CGenerator inherits
// Generator privately, so the concrete type is used instead of a Generator reference.
template <typename GeneratorType>
void emit_synthetic_comparison(const GeneratorType& generator, const N64Recomp::Context& empty_context,
    const std::string& function_name, size_t function_index, const N64Recomp::BinaryOp& mapped_op)
{
    const N64Recomp::InstructionContext instruction_context = make_instruction_context();
    const N64Recomp::UnaryOp condition_copy = make_condition_copy_op();
    generator.emit_function_start(function_name, function_index);
    generator.process_binary_op(mapped_op, instruction_context);
    generator.process_unary_op(condition_copy, instruction_context);
    generator.emit_return(empty_context, function_index);
    generator.emit_function_end();
}

// Seeds the caller's context object in place for one comparison case.
void seed_context(recomp_context& ctx, const ComparisonInstruction& instruction, const ComparisonInput& input) {
    std::memset(&ctx, 0, sizeof(ctx));
    // FR = 0 float mode: odd single registers alias the high word of the even register.
    ctx.f_odd = &ctx.f0.u32h;
    ctx.status_reg = 0;
    ctx.mips3_float_mode = 0;
    ctx.r2 = result_sentinel;
    if (instruction.is_double) {
        ctx.f0.u64 = input.left_bits;
        ctx.f2.u64 = input.right_bits;
    }
    else {
        ctx.f0.u32l = static_cast<uint32_t>(input.left_bits);
        ctx.f2.u32l = static_cast<uint32_t>(input.right_bits);
    }
}

void report_mismatch(const ComparisonInstruction& instruction, const ComparisonInput& input,
    const char* checked_value, uint64_t expected, uint64_t observed)
{
    const std::string left_text = hex_bits(input.left_bits, instruction.is_double);
    const std::string right_text = hex_bits(input.right_bits, instruction.is_double);
    std::printf("FAIL live %s (%s) input '%s' left=%s right=%s: %s expected 0x%" PRIX64 " observed 0x%" PRIX64 "\n",
        instruction.mnemonic, precision_name(instruction), input.label, left_text.c_str(), right_text.c_str(),
        checked_value, expected, observed);
}

int check_inputs_unchanged(const recomp_context& ctx, const ComparisonInstruction& instruction, const ComparisonInput& input) {
    int failures = 0;
    if (instruction.is_double) {
        if (ctx.f0.u64 != input.left_bits) {
            report_mismatch(instruction, input, "f0 input word", input.left_bits, ctx.f0.u64);
            failures++;
        }
        if (ctx.f2.u64 != input.right_bits) {
            report_mismatch(instruction, input, "f2 input word", input.right_bits, ctx.f2.u64);
            failures++;
        }
    }
    else {
        const uint64_t observed_left = ctx.f0.u32l;
        const uint64_t observed_right = ctx.f2.u32l;
        if (observed_left != input.left_bits) {
            report_mismatch(instruction, input, "f0 input word", input.left_bits, observed_left);
            failures++;
        }
        if (observed_right != input.right_bits) {
            report_mismatch(instruction, input, "f2 input word", input.right_bits, observed_right);
            failures++;
        }
    }
    return failures;
}

int check_live_case(recomp_func_t* function, const ComparisonInstruction& instruction, const ComparisonInput& input) {
    recomp_context ctx;
    uint8_t rdram_placeholder[16];
    std::memset(rdram_placeholder, 0, sizeof(rdram_placeholder));
    seed_context(ctx, instruction, input);
    function(rdram_placeholder, &ctx);

    int failures = 0;
    const uint64_t expected_result = expected_result_word(input.relation, instruction.condition_bits);
    if (ctx.r2 != expected_result) {
        report_mismatch(instruction, input, "condition result in r2", expected_result, ctx.r2);
        failures++;
    }
    failures += check_inputs_unchanged(ctx, instruction, input);
    return failures;
}

int run_live_mode() {
    if (!validate_metadata()) {
        return 1;
    }
    std::vector<N64Recomp::BinaryOp> mapped_ops;
    if (!collect_mapped_ops(mapped_ops)) {
        return 1;
    }
    const size_t function_count = mapped_ops.size();

    N64Recomp::live_recompiler_init();
    const N64Recomp::LiveGeneratorInputs generator_inputs{};
    N64Recomp::LiveGenerator generator(function_count, generator_inputs);
    const N64Recomp::Context empty_context{};
    for (size_t function_index = 0; function_index < function_count; function_index++) {
        const ComparisonInstruction& instruction = comparison_instructions[function_index];
        const std::string function_name = function_name_for(instruction);
        emit_synthetic_comparison(generator, empty_context, function_name, function_index, mapped_ops[function_index]);
    }

    // The output owns the executable code and stays in scope for every call below.
    N64Recomp::LiveGeneratorOutput output = generator.finish();
    if (!output.good) {
        std::fprintf(stderr, "ERROR: LiveGenerator::finish() reported failure for the mapped comparison functions\n");
        return 1;
    }
    if (output.functions.size() != function_count) {
        std::fprintf(stderr, "ERROR: LiveGenerator produced %zu functions, expected %zu\n", output.functions.size(), function_count);
        return 1;
    }
    bool all_entries_present = true;
    for (size_t function_index = 0; function_index < function_count; function_index++) {
        if (output.functions[function_index] == nullptr) {
            std::fprintf(stderr, "ERROR: LiveGenerator entry for %s is null\n", comparison_instructions[function_index].mnemonic);
            all_entries_present = false;
        }
    }
    if (!all_entries_present) {
        return 1;
    }

    int failures = 0;
    size_t case_count = 0;
    for (size_t function_index = 0; function_index < function_count; function_index++) {
        const ComparisonInstruction& instruction = comparison_instructions[function_index];
        recomp_func_t* function = output.functions[function_index];
        for (const ComparisonInput& input : inputs_for(instruction)) {
            failures += check_live_case(function, instruction, input);
            case_count++;
        }
    }

    if (failures != 0) {
        std::printf("FAIL live: %d mismatches in %zu cases. Boundary: actual LiveGenerator condition bits for the mapped binary_ops rows.\n", failures, case_count);
        return 1;
    }
    std::printf("PASS live: %zu cases across %zu functions. Boundary: actual LiveGenerator condition bits for the mapped binary_ops rows; not game/runtime/provider/player acceptance.\n", case_count, function_count);
    return 0;
}

void write_c_prologue(std::ostream& output_file) {
    output_file << R"FPCOND(/*
 * Generated by codegen_fp_condition_test --emit-c.
 * The fpcond_* functions below were emitted by the actual N64Recomp CGenerator from the real
 * binary_ops rows for the 32 single/double comparison instructions. Expected results are literal
 * relation rows indexed by the low three cond bits. Build as C17 without fast-math and run it.
 * A pass covers only this CGenerator output, not game/runtime/provider/player acceptance.
 */
#if defined(__FAST_MATH__)
#error "emitted fp condition test must be built without fast-math"
#endif

#include "recomp.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char* mnemonic;
    const char* input_label;
    recomp_func_t* function;
    int is_double;
    uint64_t left_bits;
    uint64_t right_bits;
    uint64_t expected_result;
} fpcond_case;

)FPCOND";
}

void write_c_case_table(std::ostream& output_file) {
    output_file << "static const fpcond_case fpcond_cases[] = {\n";
    for (const ComparisonInstruction& instruction : comparison_instructions) {
        const std::string function_name = function_name_for(instruction);
        int is_double_flag = 0;
        if (instruction.is_double) {
            is_double_flag = 1;
        }
        for (const ComparisonInput& input : inputs_for(instruction)) {
            const uint64_t expected_result = expected_result_word(input.relation, instruction.condition_bits);
            output_file << "    { ";
            output_file << c_string_literal(instruction.mnemonic) << ", ";
            output_file << c_string_literal(input.label) << ", ";
            output_file << function_name << ", ";
            output_file << is_double_flag << ", ";
            output_file << "UINT64_C(" << hex_bits(input.left_bits, instruction.is_double) << "), ";
            output_file << "UINT64_C(" << hex_bits(input.right_bits, instruction.is_double) << "), ";
            output_file << expected_result << " },\n";
        }
    }
    output_file << "};\n\n";
}

void write_c_main(std::ostream& output_file) {
    output_file << R"FPCOND(#define FPCOND_RESULT_SENTINEL UINT64_C(0xA5A5A5A5A5A5A5A5)

/* Seeds the caller's context object in place for one case. */
static void fpcond_seed_context(recomp_context* ctx, const fpcond_case* test_case) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->f_odd = &ctx->f0.u32h;
    ctx->status_reg = 0;
    ctx->mips3_float_mode = 0;
    ctx->r2 = FPCOND_RESULT_SENTINEL;
    if (test_case->is_double) {
        ctx->f0.u64 = test_case->left_bits;
        ctx->f2.u64 = test_case->right_bits;
    }
    else {
        ctx->f0.u32l = (uint32_t)test_case->left_bits;
        ctx->f2.u32l = (uint32_t)test_case->right_bits;
    }
}

static void fpcond_report(const fpcond_case* test_case, const char* checked_value, uint64_t expected, uint64_t observed) {
    printf("FAIL c-emitted %s input '%s' left=0x%016" PRIX64 " right=0x%016" PRIX64 ": %s expected 0x%" PRIX64 " observed 0x%" PRIX64 "\n",
        test_case->mnemonic, test_case->input_label, test_case->left_bits, test_case->right_bits,
        checked_value, expected, observed);
}

static int fpcond_check_inputs_unchanged(const recomp_context* ctx, const fpcond_case* test_case) {
    int failures = 0;
    if (test_case->is_double) {
        if (ctx->f0.u64 != test_case->left_bits) {
            fpcond_report(test_case, "f0 input word", test_case->left_bits, ctx->f0.u64);
            failures++;
        }
        if (ctx->f2.u64 != test_case->right_bits) {
            fpcond_report(test_case, "f2 input word", test_case->right_bits, ctx->f2.u64);
            failures++;
        }
    }
    else {
        uint64_t observed_left = ctx->f0.u32l;
        uint64_t observed_right = ctx->f2.u32l;
        if (observed_left != test_case->left_bits) {
            fpcond_report(test_case, "f0 input word", test_case->left_bits, observed_left);
            failures++;
        }
        if (observed_right != test_case->right_bits) {
            fpcond_report(test_case, "f2 input word", test_case->right_bits, observed_right);
            failures++;
        }
    }
    return failures;
}

static int fpcond_run_case(const fpcond_case* test_case) {
    recomp_context ctx;
    uint8_t rdram_placeholder[16];
    int failures = 0;
    memset(rdram_placeholder, 0, sizeof(rdram_placeholder));
    fpcond_seed_context(&ctx, test_case);
    test_case->function(rdram_placeholder, &ctx);
    if (ctx.r2 != test_case->expected_result) {
        fpcond_report(test_case, "condition result in r2", test_case->expected_result, ctx.r2);
        failures++;
    }
    failures += fpcond_check_inputs_unchanged(&ctx, test_case);
    return failures;
}

int main(void) {
    size_t case_count = sizeof(fpcond_cases) / sizeof(fpcond_cases[0]);
    size_t case_index;
    int failures = 0;
    for (case_index = 0; case_index < case_count; case_index++) {
        failures += fpcond_run_case(&fpcond_cases[case_index]);
    }
    if (failures != 0) {
        printf("FAIL: %d mismatches in %u cases. Boundary: actual mapped CGenerator output compiled as C.\n", failures, (unsigned int)case_count);
        return 1;
    }
    printf("PASS: %u cases. Boundary: actual mapped CGenerator output compiled as C; not game/runtime/provider/player acceptance.\n", (unsigned int)case_count);
    return 0;
}
)FPCOND";
}

int run_emit_c_mode(const char* output_path) {
    if (!validate_metadata()) {
        return 1;
    }
    std::vector<N64Recomp::BinaryOp> mapped_ops;
    if (!collect_mapped_ops(mapped_ops)) {
        return 1;
    }

    std::ofstream output_file(output_path, std::ios::out | std::ios::trunc);
    if (!output_file.is_open()) {
        std::fprintf(stderr, "ERROR: could not open %s for writing\n", output_path);
        return 1;
    }

    write_c_prologue(output_file);

    N64Recomp::CGenerator generator(output_file);
    const N64Recomp::Context empty_context{};
    const size_t function_count = mapped_ops.size();
    size_t case_count = 0;
    for (size_t function_index = 0; function_index < function_count; function_index++) {
        const ComparisonInstruction& instruction = comparison_instructions[function_index];
        const std::string function_name = function_name_for(instruction);
        output_file << "/* " << instruction.mnemonic << " (" << precision_name(instruction) << ") from the actual binary_ops row */\n";
        emit_synthetic_comparison(generator, empty_context, function_name, function_index, mapped_ops[function_index]);
        output_file << "\n";
        case_count += inputs_for(instruction).size();
    }

    write_c_case_table(output_file);
    write_c_main(output_file);

    output_file.flush();
    if (!output_file.good()) {
        std::fprintf(stderr, "ERROR: failed while writing %s\n", output_path);
        return 1;
    }
    output_file.close();
    if (output_file.fail()) {
        std::fprintf(stderr, "ERROR: failed to close %s\n", output_path);
        return 1;
    }

    std::printf("Emitted %zu synthetic CGenerator functions and %zu literal cases to %s.\n", function_count, case_count, output_path);
    std::printf("This status covers C test-source emission only; compile and run the emitted C17 program to evaluate the predicates.\n");
    std::printf("Boundary: actual mapped CGenerator output; not game/runtime/provider/player acceptance.\n");
    return 0;
}

// --reference-call-names cases. Every expected call string is an authored literal; none is derived from
// N64Recomp::renamed_funcs or from the production rename decision.
enum class ReferenceKind {
    Regular,
    Absolute,
    Import,
    Event,
};

struct ReferenceCallCase {
    const char* label;
    ReferenceKind kind;
    const char* name;
    bool is_function;
    const char* expected_call;
};

const ReferenceCallCase reference_call_cases[] = {
    { "regular original function sqrtf", ReferenceKind::Regular, "sqrtf", true, "sqrtf_recomp(rdram, ctx);\n" },
    { "regular original function memcpy", ReferenceKind::Regular, "memcpy", true, "memcpy_recomp(rdram, ctx);\n" },
    { "regular ordinary function func_80001234", ReferenceKind::Regular, "func_80001234", true, "func_80001234(rdram, ctx);\n" },
    { "regular already-suffixed function sqrtf_recomp", ReferenceKind::Regular, "sqrtf_recomp", true, "sqrtf_recomp(rdram, ctx);\n" },
    // Synthetic type-guard check only: a data symbol is passed to this formatter to prove the is_function guard.
    { "regular original data symbol sqrtf", ReferenceKind::Regular, "sqrtf", false, "sqrtf(rdram, ctx);\n" },
    { "imported function sqrtf", ReferenceKind::Import, "sqrtf", true, "sqrtf(rdram, ctx);\n" },
    { "event sqrtf", ReferenceKind::Event, "sqrtf", true, "sqrtf(rdram, ctx);\n" },
    { "absolute original function sqrtf", ReferenceKind::Absolute, "sqrtf", true, "sqrtf_recomp(rdram, ctx);\n" },
};

// Each case builds its own Context, so equal raw names never share one context.
const uint16_t regular_section_index = 0;
const uint32_t regular_section_rom = 0x00001000u;
const uint32_t regular_section_vram = 0x80000400u;
const uint32_t regular_section_size = 0x00010000u;
const uint32_t reference_symbol_vram = 0x80001234u;
// reference_symbol_vram - regular_section_vram, written out by hand.
const uint32_t regular_symbol_offset = 0x00000E34u;
const char* const reference_dependency_name = "reference_call_dependency";

uint16_t expected_section_index(ReferenceKind kind) {
    switch (kind) {
        case ReferenceKind::Regular:
            return regular_section_index;
        case ReferenceKind::Absolute:
            return N64Recomp::SectionAbsolute;
        case ReferenceKind::Import:
            return N64Recomp::SectionImport;
        case ReferenceKind::Event:
            return N64Recomp::SectionEvent;
    }
    return regular_section_index;
}

uint32_t expected_section_offset(ReferenceKind kind) {
    switch (kind) {
        case ReferenceKind::Regular:
            return regular_symbol_offset;
        case ReferenceKind::Absolute:
            return reference_symbol_vram;
        case ReferenceKind::Import:
            return 0;
        case ReferenceKind::Event:
            return 0;
    }
    return 0;
}

std::string visible_text(const std::string& text) {
    std::string visible;
    for (char character : text) {
        if (character == '\n') {
            visible.append("\\n");
        }
        else {
            visible.push_back(character);
        }
    }
    return visible;
}

// Adds exactly one reference symbol for the case through the public Context API.
bool build_reference_context(const ReferenceCallCase& test_case, N64Recomp::Context& context, size_t& dependency_index_out) {
    const std::string name = test_case.name;
    dependency_index_out = 0;
    switch (test_case.kind) {
        case ReferenceKind::Regular: {
            N64Recomp::ReferenceSection section{};
            section.rom_addr = regular_section_rom;
            section.ram_addr = regular_section_vram;
            section.size = regular_section_size;
            section.relocatable = false;
            context.add_reference_section(section);
            return context.add_reference_symbol(name, regular_section_index, reference_symbol_vram, test_case.is_function);
        }
        case ReferenceKind::Absolute:
            return context.add_reference_symbol(name, N64Recomp::SectionAbsolute, reference_symbol_vram, test_case.is_function);
        case ReferenceKind::Import: {
            const std::string dependency_name = reference_dependency_name;
            if (!context.add_dependency(dependency_name)) {
                return false;
            }
            if (!context.find_dependency(dependency_name, dependency_index_out)) {
                return false;
            }
            context.add_import_symbol(name, dependency_index_out);
            return true;
        }
        case ReferenceKind::Event:
            context.add_event_symbol(name);
            return true;
    }
    return false;
}

// The ordinary public lookup for the case's symbol.
bool find_case_reference(const ReferenceCallCase& test_case, const N64Recomp::Context& context, size_t dependency_index,
    N64Recomp::SymbolReference& ref_out)
{
    const std::string name = test_case.name;
    switch (test_case.kind) {
        case ReferenceKind::Regular:
        case ReferenceKind::Absolute:
            return context.find_regular_reference_symbol(name, ref_out);
        case ReferenceKind::Import:
            return context.find_import_symbol(name, dependency_index, ref_out);
        case ReferenceKind::Event:
            return context.find_event_symbol(name, ref_out);
    }
    return false;
}

// The lookup result and the stored reference symbol keep their authored name, section, offset and type.
int check_reference_identity(const ReferenceCallCase& test_case, const N64Recomp::Context& context,
    const N64Recomp::SymbolReference& ref, const char* stage)
{
    const uint16_t expected_section = expected_section_index(test_case.kind);
    const uint32_t expected_offset = expected_section_offset(test_case.kind);
    int failures = 0;
    const size_t symbol_count = context.num_regular_reference_symbols() + context.import_symbols.size() + context.event_symbols.size();
    if (symbol_count != 1) {
        std::printf("FAIL reference-call '%s' %s: context holds %zu reference symbols, expected 1\n", test_case.label, stage, symbol_count);
        failures++;
    }
    if (ref.section_index != expected_section || ref.symbol_index != 0) {
        std::printf("FAIL reference-call '%s' %s: lookup returned section 0x%X index %zu, expected section 0x%X index 0\n",
            test_case.label, stage, static_cast<unsigned int>(ref.section_index), ref.symbol_index,
            static_cast<unsigned int>(expected_section));
        failures++;
    }
    if (failures != 0) {
        return failures;
    }
    const N64Recomp::ReferenceSymbol& sym = context.get_reference_symbol(ref);
    const std::string expected_name = test_case.name;
    if (sym.name != expected_name) {
        std::printf("FAIL reference-call '%s' %s: symbol name '%s', expected '%s'\n", test_case.label, stage, sym.name.c_str(), expected_name.c_str());
        failures++;
    }
    if (sym.section_index != expected_section) {
        std::printf("FAIL reference-call '%s' %s: symbol section 0x%X, expected 0x%X\n", test_case.label, stage,
            static_cast<unsigned int>(sym.section_index), static_cast<unsigned int>(expected_section));
        failures++;
    }
    if (sym.section_offset != expected_offset) {
        std::printf("FAIL reference-call '%s' %s: symbol offset 0x%" PRIX32 ", expected 0x%" PRIX32 "\n", test_case.label, stage,
            sym.section_offset, expected_offset);
        failures++;
    }
    if (sym.is_function != test_case.is_function) {
        std::printf("FAIL reference-call '%s' %s: symbol is_function %d, expected %d\n", test_case.label, stage,
            static_cast<int>(sym.is_function), static_cast<int>(test_case.is_function));
        failures++;
    }
    return failures;
}

int check_reference_call_case(const ReferenceCallCase& test_case) {
    N64Recomp::Context context{};
    size_t dependency_index = 0;
    if (!build_reference_context(test_case, context, dependency_index)) {
        std::printf("FAIL reference-call '%s': the public Context API rejected the reference symbol\n", test_case.label);
        return 1;
    }
    N64Recomp::SymbolReference before_ref{};
    if (!find_case_reference(test_case, context, dependency_index, before_ref)) {
        std::printf("FAIL reference-call '%s': the reference symbol lookup failed before emission\n", test_case.label);
        return 1;
    }
    int failures = check_reference_identity(test_case, context, before_ref, "before emission");
    if (failures != 0) {
        return failures;
    }

    std::ostringstream emitted;
    N64Recomp::CGenerator generator(emitted);
    generator.emit_function_call_reference_symbol(context, before_ref.section_index, before_ref.symbol_index, expected_section_offset(test_case.kind));
    const std::string observed = emitted.str();
    const std::string expected = test_case.expected_call;
    if (observed != expected) {
        std::printf("FAIL reference-call '%s': emitted '%s', expected '%s'\n", test_case.label,
            visible_text(observed).c_str(), visible_text(expected).c_str());
        failures++;
    }

    N64Recomp::SymbolReference after_ref{};
    if (!find_case_reference(test_case, context, dependency_index, after_ref)) {
        std::printf("FAIL reference-call '%s': the reference symbol lookup failed after emission\n", test_case.label);
        return failures + 1;
    }
    if (after_ref.section_index != before_ref.section_index || after_ref.symbol_index != before_ref.symbol_index) {
        std::printf("FAIL reference-call '%s': lookup changed across emission\n", test_case.label);
        failures++;
    }
    failures += check_reference_identity(test_case, context, after_ref, "after emission");
    return failures;
}

// The actual unary path keeps the native host math expressions: no RECOMP call signature and no suffix.
int check_native_sqrt_emission(const char* label, N64Recomp::UnaryOpType operation, N64Recomp::Operand output,
    N64Recomp::Operand input, const char* expected_text)
{
    N64Recomp::UnaryOp sqrt_op{};
    sqrt_op.operation = operation;
    sqrt_op.output = output;
    sqrt_op.input = input;
    sqrt_op.check_fr = false;
    sqrt_op.check_nan = false;
    const N64Recomp::InstructionContext instruction_context = make_instruction_context();
    std::ostringstream emitted;
    N64Recomp::CGenerator generator(emitted);
    generator.process_unary_op(sqrt_op, instruction_context);
    const std::string observed = emitted.str();
    const std::string expected = expected_text;
    int failures = 0;
    if (observed != expected) {
        std::printf("FAIL native %s: emitted '%s', expected '%s'\n", label, visible_text(observed).c_str(), visible_text(expected).c_str());
        failures++;
    }
    if (observed.find("_recomp") != std::string::npos) {
        std::printf("FAIL native %s: emitted expression contains a _recomp suffix: '%s'\n", label, visible_text(observed).c_str());
        failures++;
    }
    if (observed.find("(rdram, ctx)") != std::string::npos) {
        std::printf("FAIL native %s: emitted expression contains the RECOMP call signature: '%s'\n", label, visible_text(observed).c_str());
        failures++;
    }
    return failures;
}

int run_reference_call_names_mode() {
    int failures = 0;
    size_t case_count = 0;
    for (const ReferenceCallCase& test_case : reference_call_cases) {
        failures += check_reference_call_case(test_case);
        case_count++;
    }
    failures += check_native_sqrt_emission("SqrtFloat", N64Recomp::UnaryOpType::SqrtFloat, N64Recomp::Operand::Fd,
        N64Recomp::Operand::Fs, "ctx->f0.fl = sqrtf(ctx->f0.fl);\n");
    case_count++;
    failures += check_native_sqrt_emission("SqrtDouble", N64Recomp::UnaryOpType::SqrtDouble, N64Recomp::Operand::FdDouble,
        N64Recomp::Operand::FsDouble, "ctx->f0.d = sqrt(ctx->f0.d);\n");
    case_count++;
    if (failures != 0) {
        std::printf("FAIL reference-call-names: %d mismatches in %zu cases. Boundary: actual CGenerator source emission only.\n", failures, case_count);
        return 1;
    }
    std::printf("PASS reference-call-names: %zu cases. Boundary: actual CGenerator reference call spelling and native sqrt unary expressions; source emission only, not native runtime/provider/player acceptance.\n", case_count);
    return 0;
}

void print_usage() {
    std::fprintf(stderr, "Usage:\n");
    std::fprintf(stderr, "  codegen_fp_condition_test --emit-c OUTPUT_C\n");
    std::fprintf(stderr, "  codegen_fp_condition_test --live\n");
    std::fprintf(stderr, "  codegen_fp_condition_test --reference-call-names\n");
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::strcmp(argv[1], "--emit-c") == 0) {
        if (argv[2][0] == '\0') {
            std::fprintf(stderr, "ERROR: --emit-c requires a non-empty OUTPUT_C path\n");
            print_usage();
            return 2;
        }
        return run_emit_c_mode(argv[2]);
    }
    if (argc == 2 && std::strcmp(argv[1], "--live") == 0) {
        return run_live_mode();
    }
    if (argc == 2 && std::strcmp(argv[1], "--reference-call-names") == 0) {
        return run_reference_call_names_mode();
    }
    print_usage();
    return 2;
}
