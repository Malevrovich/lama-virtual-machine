#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string_view>

#include <gtest/gtest.h>

#include "code_bytes.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"

namespace lama::distribution_bytecode {
namespace {

using test::CodeBytes;

constexpr std::uint8_t kUnknownOpcode = 0xfe;

DecodedInstruction Decode(const CodeBytes& code, std::size_t offset = 0) {
  return DecodeInstruction(code.View(), offset);
}

void ExpectErrorContaining(auto run, std::string_view reason) {
  try {
    run();
    FAIL() << "Expected error containing: " << reason;
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
  }
}

TEST(FileInstructionDecoder, ReadsOneInstructionAtTheSuppliedOffset) {
  CodeBytes code;
  code.Byte(kUnknownOpcode);
  code.Op(Opcode::kConst);
  code.Int32(42);
  code.Byte(kUnknownOpcode);

  const auto decoded = Decode(code, 1);
  EXPECT_EQ(decoded.byte_offset, 1u);
  EXPECT_EQ(decoded.next_offset, 6u);
  EXPECT_EQ(std::get<op::Const>(decoded.operation).value, 42);
}

TEST(FileInstructionDecoder, RetainsLocalByteOffsetsWithoutResolvingThem) {
  CodeBytes jump;
  jump.Op(Opcode::kJmp);
  jump.Int32(123);  // Target byte offset.
  EXPECT_EQ(std::get<op::Jump>(Decode(jump).operation).target.byte_offset, 123u);

  CodeBytes call;
  call.Op(Opcode::kCall);
  call.Int32(23);  // Target byte offset.
  call.Int32(2);   // Argument count.
  const auto instruction = std::get<op::Call>(Decode(call).operation);
  EXPECT_EQ(std::get<CodeOffset>(instruction.target).byte_offset, 23u);
  EXPECT_EQ(instruction.argument_count, 2u);
}

TEST(FileInstructionDecoder, ReadsClosureCapturesAndItsFullByteLength) {
  CodeBytes code;
  code.Op(Opcode::kClosure);
  code.Int32(25);  // Target byte offset.
  code.Int32(2);   // Capture count.
  code.CaptureKind(VariableKind::kLocal);
  code.Int32(3);  // Local slot.
  code.CaptureKind(VariableKind::kGlobal);
  code.Int32(-1);  // External global name at string-table offset 0.

  const auto decoded = Decode(code);
  const auto& closure = std::get<op::Closure>(decoded.operation);
  EXPECT_EQ(decoded.next_offset, 19u);  // Opcode, target, count, two (kind, index) captures.
  EXPECT_EQ(std::get<CodeOffset>(closure.target).byte_offset, 25u);
  ASSERT_EQ(closure.captures.size(), 2u);
  EXPECT_EQ(std::get<LocalSlot>(closure.captures[0]).index, 3u);
  EXPECT_EQ(std::get<ExternalSymbol>(closure.captures[1]).name.byte_offset, 0u);
}

TEST(FileInstructionDecoder, HandlesTheMinimumSignedExternalReferenceWithoutOverflow) {
  CodeBytes code;
  code.Op(Opcode::kCall);
  code.Int32(std::numeric_limits<std::int32_t>::min());  // External function reference.
  code.Int32(0);                                         // Argument count.

  const auto call = std::get<op::Call>(Decode(code).operation);
  EXPECT_EQ(std::get<ExternalSymbol>(call.target).name.byte_offset,
            static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()));
}

TEST(FileInstructionDecoder, RejectsEveryTruncatedPrefixOfFixedAndVariableLengthInstructions) {
  CodeBytes call;
  call.Op(Opcode::kCall);
  call.Int32(23);  // Target byte offset.
  call.Int32(2);   // Argument count.

  CodeBytes closure;
  closure.Op(Opcode::kClosure);
  closure.Int32(25);  // Target byte offset.
  closure.Int32(1);   // Capture count.
  closure.CaptureKind(VariableKind::kLocal);
  closure.Int32(3);  // Local slot.

  for (const auto code : {call.View(), closure.View()}) {
    for (std::size_t size = 1; size < code.size(); ++size) {
      SCOPED_TRACE(size);
      EXPECT_THROW(DecodeInstruction(code.first(size), 0), std::runtime_error);
    }
  }
}

TEST(FileInstructionDecoder, ChecksTheStartAndReportsItsOffset) {
  CodeBytes code;
  code.Op(Opcode::kEof);
  code.Op(Opcode::kConst);
  code.Byte(0);  // Only one of the constant's required four bytes.

  ExpectErrorContaining([&] { Decode(code, 1); }, "code at 0x00000001: truncated operand");
  ExpectErrorContaining([&] { Decode(code, code.View().size()); }, "instruction offset outside code section");
  ExpectErrorContaining([&] { Decode(code, std::numeric_limits<std::size_t>::max()); },
                        "instruction offset outside code section");
  EXPECT_THROW(Decode(CodeBytes{}), std::runtime_error);
}

TEST(FileInstructionDecoder, RejectsUnknownOpcodesNegativeCountsAndUnknownCaptureKinds) {
  CodeBytes unknown;
  unknown.Byte(kUnknownOpcode);
  ExpectErrorContaining([&] { Decode(unknown); }, "unknown opcode 0xfe");

  CodeBytes negative;
  negative.Op(Opcode::kCallC);
  negative.Int32(-1);  // Invalid argument count.
  ExpectErrorContaining([&] { Decode(negative); }, "negative argument count");

  CodeBytes closure;
  closure.Op(Opcode::kClosure);
  closure.Int32(0);  // Target byte offset.
  closure.Int32(1);  // Capture count.
  closure.Byte(4);   // Invalid capture kind; the file format defines 0 through 3.
  closure.Int32(0);  // Slot index.
  ExpectErrorContaining([&] { Decode(closure); }, "unknown capture kind 4");
}

TEST(FileInstructionDecoder, EofConsumesOnlyOneByte) {
  CodeBytes code;
  code.Op(Opcode::kEof);
  code.Byte(kUnknownOpcode);

  const auto decoded = Decode(code);
  EXPECT_TRUE(std::holds_alternative<op::Eof>(decoded.operation));
  EXPECT_EQ(decoded.next_offset, 1u);
}

}  // namespace
}  // namespace lama::distribution_bytecode
