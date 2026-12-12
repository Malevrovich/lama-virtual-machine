#include <cstdint>
#include <string_view>

#include <gtest/gtest.h>

#include "code_bytes.hpp"
#include "diagnostics/error.hpp"
#include "dumper/module.hpp"

namespace lama::dumper {
namespace {

void ExpectErrorContaining(auto run, std::string_view reason) {
  try {
    run();
    FAIL() << "Expected error containing: " << reason;
  } catch (const diagnostics::Error& error) {
    EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
  }
}

TEST(InstructionDecoder, JumpMustTargetAnInstructionBoundary) {
  const auto decode = [](std::uint8_t target_offset) {
    distribution_bytecode::test::CodeBytes code;
    code.Op(distribution_bytecode::Opcode::kConst);
    code.Int32(42);
    code.Op(distribution_bytecode::Opcode::kJmp);
    code.Int32(target_offset);
    code.Op(distribution_bytecode::Opcode::kEof);

    BytecodeModule raw;
    raw.code.assign(code.View().begin(), code.View().end());
    return DecodeModule(raw).code;
  };

  const auto code = decode(0);
  const auto jump = code.FindByOffset(5);
  ASSERT_NE(jump, code.end());
  EXPECT_EQ(jump->instruction.As<op::Jump>().target.index, 0u);

  ExpectErrorContaining([&] { decode(1); }, "not an instruction boundary");
}

TEST(BytecodeValidator, JumpAcceptsOwnEndAndRejectsNeighborEnd) {
  const auto validate = [](InstructionIndex target) {
    Module module;
    module.code = InstructionSequence({{0, Instruction{op::Begin{}}},
                                       {9, Instruction{op::Jump{.target = target}}},
                                       {14, Instruction{op::End{}}},
                                       {15, Instruction{op::Begin{}}},
                                       {24, Instruction{op::End{}}},
                                       {25, Instruction{op::Eof{}}}});
    ValidateModule(module);
  };

  constexpr InstructionIndex own_end{2};
  constexpr InstructionIndex neighbor_end{4};
  EXPECT_NO_THROW(validate(own_end));
  ExpectErrorContaining([&] { validate(neighbor_end); }, "jump target outside function body");
}

}  // namespace
}  // namespace lama::dumper
