#include "bytecode_translator/prepare_modules.hpp"

#include <array>
#include <stdexcept>

#include <gtest/gtest.h>

#include "binary_io/bytes.hpp"
#include "bytecode_loader/bytecode_module.hpp"
#include "code_bytes.hpp"
#include "execution/vm/vm.hpp"

namespace lama::bytecode_translator {
namespace {

using distribution_bytecode::Opcode;
using distribution_bytecode::test::CodeBytes;
using namespace execution;

class BytecodeTranslator : public testing::Test {
 protected:
  Vm vm{{.code_capacity = 128, .value_stack_capacity = 8, .activation_stack_capacity = 1, .function_capacity = 4}};
};

void AddConstantFunction(CodeBytes& code, int args, int locals, int line, int value) {
  code.Op(Opcode::kBegin);
  code.Int32(args);
  code.Int32(locals);
  code.Op(Opcode::kLine);
  code.Int32(line);
  code.Op(Opcode::kConst);
  code.Int32(value);
  code.Op(Opcode::kEnd);
}

void ExpectResult(Vm& vm, FunctionId id, std::span<const Value> arguments, int value) {
  struct Finished {};
  EXPECT_THROW(vm.RunModule(id, arguments,
                            [&](const Value& result) {
                              EXPECT_EQ(result, BoxInteger(value));
                              throw Finished{};
                            }),
               Finished);
}

TEST_F(BytecodeTranslator, PublishesTwoFunctionsWithSourcePositions) {
  CodeBytes code;
  AddConstantFunction(code, 2, 3, 11, -1000);
  AddConstantFunction(code, 0, 1, 27, 300);
  code.Op(Opcode::kEof);
  const BytecodeModule module{.code = {code.View().begin(), code.View().end()}};
  const std::array inputs{NamedBytecodeModule{"TwoFunctions", module}};

  const auto functions = PrepareModules(vm, inputs);
  ASSERT_EQ(functions.size(), 2u);
  EXPECT_NE(functions[0].id, functions[1].id);
  EXPECT_EQ(functions[0].module_index, 0u);
  EXPECT_EQ(functions[1].module_index, 0u);
  EXPECT_EQ(functions[0].byte_offset, 0u);
  // The first function occupies 9 (BEGIN) + 5 (LINE) + 5 (CONST) + 1 (END) bytes.
  EXPECT_EQ(functions[1].byte_offset, 20u);

  const auto first = vm.Functions().GetEntry(functions[0].id);
  const auto second = vm.Functions().GetEntry(functions[1].id);
  EXPECT_EQ(vm.Code().GetFunctionCode(first).argument_count, 2u);
  EXPECT_EQ(vm.Code().GetFunctionCode(second).argument_count, 0u);
  // The executable stream contains BEGIN (9 bytes), CONST (5 bytes) and END (1 byte).
  EXPECT_EQ(vm.Code().GetFunctionCode(first).byte_size, 15u);
  EXPECT_EQ(vm.Code().GetFunctionCode(second).byte_size, 15u);
  EXPECT_EQ(binary_io::ReadNative<std::uint32_t>(vm.Code().Bytes().subspan(first.value + 5)), 3u);
  EXPECT_EQ(vm.Code().GetSourcePositionBefore(first, first), (SourcePosition{"TwoFunctions", 0, std::nullopt}));
  EXPECT_EQ(vm.Code().GetSourcePositionBefore(first, CodeIndex{first.value + 14}),
            (SourcePosition{"TwoFunctions", 14, 11}));
  EXPECT_EQ(vm.Code().GetSourcePositionBefore(second, CodeIndex{second.value + 14}),
            (SourcePosition{"TwoFunctions", 34, 27}));

  const std::array args{BoxInteger(0), BoxInteger(0)};
  ExpectResult(vm, functions[0].id, args, -1000);
  ExpectResult(vm, functions[1].id, {}, 300);
}

TEST_F(BytecodeTranslator, RequiresEofAtEndAndOutsideAFunction) {
  BytecodeModule module;
  const std::array inputs{NamedBytecodeModule{"BadEof", module}};
  const auto expect_error = [&](const char* message) {
    try {
      PrepareModules(vm, inputs);
      ADD_FAILURE() << "Expected " << message;
    } catch (const std::runtime_error& error) {
      EXPECT_STREQ(error.what(), message);
    }
  };

  module.code = {std::byte{0xff}, std::byte{0xff}};
  expect_error("module 'BadEof': code at 0x00000000: bytes after EOF");

  CodeBytes code;
  code.Op(Opcode::kBegin);
  code.Int32(0);
  code.Int32(0);
  module.code.assign(code.View().begin(), code.View().end());
  expect_error("module 'BadEof': code at 0x00000009: missing EOF instruction");

  module.code.push_back(std::byte{0xff});
  expect_error("module 'BadEof': code at 0x00000009: EOF inside a function");
}

}  // namespace
}  // namespace lama::bytecode_translator
