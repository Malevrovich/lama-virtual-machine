#include <array>
#include <cstdint>
#include <stdexcept>

#include <gtest/gtest.h>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/prepare_modules.hpp"
#include "code_bytes.hpp"
#include "execution/vm/vm.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::bytecode_translator {
namespace {

using distribution_bytecode::CodeOffset;
using distribution_bytecode::Opcode;
using distribution_bytecode::test::CodeBytes;
using namespace execution;

void AddBegin(CodeBytes& code, std::int32_t args = 0, std::int32_t locals = 0) {
  code.Op(Opcode::kBegin);
  code.Int32(args);
  code.Int32(locals);
}

void AddCall(CodeBytes& code, std::int32_t target, std::int32_t args) {
  code.Op(Opcode::kCall);
  code.Int32(target);
  code.Int32(args);
}

void AddLine(CodeBytes& code, std::int32_t line) {
  code.Op(Opcode::kLine);
  code.Int32(line);
}

void AddConstantFunction(CodeBytes& code, std::int32_t value) {
  AddBegin(code);
  AddLine(code, 1);
  code.Op(Opcode::kConst);
  code.Int32(value);
  code.Op(Opcode::kEnd);
}

TEST(BytecodeTranslatorSmoke, RunsLinkedModule) {
  CodeBytes main_code;
  AddBegin(main_code, 2, 1);
  AddCall(main_code, -1, 0);  // External answer at string offset 0.
  AddCall(main_code, -8, 1);  // External write at string offset 7.
  main_code.Op(Opcode::kEnd);
  main_code.Op(Opcode::kEof);
  BytecodeModule main{.imports = {"Std", "Library"}, .code = {main_code.View().begin(), main_code.View().end()}};
  main.strings.Append("answer");
  main.strings.Append("write");

  CodeBytes library_code;
  AddBegin(library_code);
  constexpr auto helper_offset = 19;  // BEGIN (9) + CALL (9) + END (1) before the private helper.
  AddCall(library_code, helper_offset, 0);
  library_code.Op(Opcode::kEnd);
  AddConstantFunction(library_code, 73);
  library_code.Op(Opcode::kEof);
  const BytecodeModule library{.imports = {"Std"},
                               .public_symbols = {{"answer", CodeOffset{0}}},
                               .code = {library_code.View().begin(), library_code.View().end()}};
  const std::array inputs{NamedBytecodeModule{"Main", main}, NamedBytecodeModule{"Library", library}};

  Vm vm{{.code_capacity = 128,
         .value_stack_capacity = 8,
         .activation_stack_capacity = 3,
         .function_capacity = 3 + stdlib::StdFunctions().size()}};
  const auto functions = PrepareModules(vm.Code(), vm.Functions(), inputs);
  ASSERT_EQ(functions.size(), 3u);
  EXPECT_EQ(vm.Functions().Size(), functions.size() + stdlib::StdFunctions().size());

  const auto helper = vm.Functions().GetEntry(functions.back().id);
  // The execution cursor is after BEGIN (9) and CONST (5), the file offset after BEGIN (9) and LINE (5).
  EXPECT_EQ(vm.Code().GetSourcePositionBefore(helper, CodeIndex{helper.value + 14}),
            (SourcePosition{"Library", helper_offset + 14, 1}));

  struct Finished {};
  const std::array arguments{BoxInteger(0), BoxInteger(0)};
  testing::internal::CaptureStdout();
  EXPECT_THROW(vm.RunModule(functions.front().id, arguments,
                            [](const Value& result) {
                              EXPECT_EQ(result, BoxInteger(0));
                              throw Finished{};
                            }),
               Finished);
  EXPECT_EQ(testing::internal::GetCapturedStdout(), "73\n");
}

TEST(BytecodeTranslatorSmoke, ReportsInvalidForwardCallAtItsSource) {
  CodeBytes code;
  AddBegin(code);
  AddLine(code, 17);
  AddCall(code, 25, 0);  // The next BEGIN starts at 24, followed by its first operand.
  code.Op(Opcode::kEnd);
  AddConstantFunction(code, 73);
  code.Op(Opcode::kEof);
  const BytecodeModule module{.code = {code.View().begin(), code.View().end()}};
  const std::array inputs{NamedBytecodeModule{"LocalCalls", module}};
  const OperationRegistry operations;
  CodeStore store(operations, 128);
  FunctionTable functions(3);

  try {
    PrepareModules(store, functions, inputs);
    FAIL() << "Expected an invalid forward CALL error";
  } catch (const std::runtime_error& error) {
    EXPECT_STREQ(
        error.what(),
        "module 'LocalCalls', line 17: code at 0x0000000e: local CALL target 0x00000019 is not a function entry");
  }
}

}  // namespace
}  // namespace lama::bytecode_translator
