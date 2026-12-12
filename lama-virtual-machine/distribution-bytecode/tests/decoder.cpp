#include <concepts>
#include <stdexcept>
#include <variant>

#include <gtest/gtest.h>

#include "code_bytes.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"

namespace lama::distribution_bytecode {
namespace {

TEST(FileDecoderSmoke, ReadsConstantAtTheSuppliedOffset) {
  test::CodeBytes code;
  code.Byte(0xfe);
  code.Op(Opcode::kConst);
  code.Int32(-1000);
  const auto decoded = DecodeInstruction(code.View(), 1);
  EXPECT_EQ(decoded.byte_offset, 1u);
  EXPECT_EQ(decoded.next_offset, 6u);
  EXPECT_EQ(std::get<op::Const>(decoded.operation).value, -1000);

  int calls = 0;
  const auto consume = [&calls]<typename Op>(const Op& operation) {
    ++calls;
    if constexpr (std::same_as<Op, op::Const>) {
      EXPECT_EQ(operation.value, -1000);
    } else {
      ADD_FAILURE() << "Expected op::Const";
    }
  };
  EXPECT_EQ(DecodeInstruction(code.View(), 1, consume), 6u);
  EXPECT_EQ(calls, 1);

  try {
    DecodeInstruction(code.View().first(5), 1, consume);
    ADD_FAILURE() << "Expected a truncated operand error";
  } catch (const diagnostics::Error& error) {
    EXPECT_EQ(std::get<diagnostics::DistributionSite>(error.Pending()).offset, diagnostics::DistributionOffset{1});
    EXPECT_STREQ(error.what(), "truncated operand");
  }
  EXPECT_EQ(calls, 1);
  try {
    DecodeInstruction(code.View(), 1, [](auto&&) { throw diagnostics::Error("consumer"); });
    FAIL();
  } catch (const diagnostics::Error& error) {
    EXPECT_TRUE(error.Frames().empty());
    EXPECT_TRUE(std::holds_alternative<std::monostate>(error.Pending()));
  }
}

TEST(FileDecoderSmoke, ReadsClosureWithCapturesAndExternalReferences) {
  test::CodeBytes code;
  code.Op(Opcode::kClosure);
  code.Int32(-8);
  code.Int32(2);
  code.CaptureKind(VariableKind::kLocal);
  code.Int32(3);
  code.CaptureKind(VariableKind::kGlobal);
  code.Int32(-1);
  const auto decoded = DecodeInstruction(code.View(), 0);
  const auto& closure = std::get<op::Closure>(decoded.operation);
  EXPECT_EQ(decoded.next_offset, 19u);
  EXPECT_EQ(std::get<ExternalSymbol>(closure.target).name.byte_offset, 7u);
  ASSERT_EQ(closure.captures.size(), 2u);
  EXPECT_EQ(std::get<LocalSlot>(closure.captures[0]).index, 3u);
  EXPECT_EQ(std::get<ExternalSymbol>(closure.captures[1]).name.byte_offset, 0u);
}

TEST(FileDecoderSmoke, RejectsNegativeLineNumber) {
  test::CodeBytes code;
  code.Byte(0xfe);
  code.Op(Opcode::kLine);
  code.Int32(-1);

  try {
    DecodeInstruction(code.View(), 1);
    ADD_FAILURE() << "Expected a negative line number error";
  } catch (const diagnostics::Error& error) {
    EXPECT_EQ(std::get<diagnostics::DistributionSite>(error.Pending()).offset, diagnostics::DistributionOffset{1});
    EXPECT_STREQ(error.what(), "negative number: -1");
  }
}

}  // namespace
}  // namespace lama::distribution_bytecode
