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

}  // namespace
}  // namespace lama::distribution_bytecode
