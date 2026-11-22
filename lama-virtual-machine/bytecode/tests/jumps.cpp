#include <gtest/gtest.h>

#include <cstdint>
#include <span>
#include <stdexcept>
#include <string_view>

#include "bytecode/bytecode_module.hpp"
#include "instruction_decoder.hpp"
#include "opcode.hpp"

namespace lama::bytecode {
namespace {

void ExpectErrorContaining(auto run, std::string_view reason) {
  try {
    run();
    FAIL() << "Expected error containing: " << reason;
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
  }
}

TEST(InstructionDecoder, JumpMustTargetAnInstructionBoundary) {
  const auto decode = [](std::uint8_t target_offset) {
    // clang-format off
    const std::uint8_t code[] = {
        static_cast<std::uint8_t>(Opcode::kConst), 42, 0, 0, 0,
        static_cast<std::uint8_t>(Opcode::kJmp), target_offset, 0, 0, 0,
        static_cast<std::uint8_t>(Opcode::kEof),
    };
    // clang-format on
    return DecodeInstructions(std::as_bytes(std::span(code)));
  };

  const auto code = decode(0);
  const auto jump = code.FindByOffset(5);
  ASSERT_NE(jump, code.end());
  EXPECT_EQ(jump->instruction.As<op::Jump>().target.index, 0u);

  ExpectErrorContaining([&] { decode(1); }, "not an instruction boundary");
}

TEST(BytecodeValidator, JumpAcceptsOwnEndAndRejectsNeighborEnd) {
  const auto validate = [](InstructionIndex target) {
    BytecodeModule module;
    module.code = InstructionSequence({{0, Instruction{op::Begin{}}},
                                       {9, Instruction{op::Jump{.target = target}}},
                                       {14, Instruction{op::End{}}},
                                       {15, Instruction{op::Begin{}}},
                                       {24, Instruction{op::End{}}},
                                       {25, Instruction{op::Eof{}}}});
    ValidateBytecodeModule(module);
  };

  constexpr InstructionIndex own_end{2};
  constexpr InstructionIndex neighbor_end{4};
  EXPECT_NO_THROW(validate(own_end));
  ExpectErrorContaining([&] { validate(neighbor_end); }, "jump target outside function body");
}

}  // namespace
}  // namespace lama::bytecode
