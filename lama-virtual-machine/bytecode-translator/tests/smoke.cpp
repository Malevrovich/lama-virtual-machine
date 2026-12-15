#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/translate_modules.hpp"
#include "code/functions/function_body.hpp"
#include "code_bytes.hpp"
#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/value.hpp"
#include "stdlib/std_functions.hpp"
#include "verification/function_publication.hpp"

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
  BytecodeModule main{.imports = {{"Std"}, {"Library"}}, .code = {main_code.View().begin(), main_code.View().end()}};
  main.strings.Append("answer");
  main.strings.Append("write");

  CodeBytes library_code;
  AddBegin(library_code);
  constexpr auto helper_offset = 19;  // BEGIN (9) + CALL (9) + END (1) before the private helper.
  AddCall(library_code, helper_offset, 0);
  library_code.Op(Opcode::kEnd);
  AddConstantFunction(library_code, 73);
  library_code.Op(Opcode::kEof);
  BytecodeModule library{.imports = {{"Std"}},
                         .public_symbols = {{"answer", CodeOffset{0}}},
                         .code = {library_code.View().begin(), library_code.View().end()}};
  std::array inputs{ModuleTranslationInput{"Main", std::move(main)},
                    ModuleTranslationInput{"Library", std::move(library)}};

  Vm vm{{.code_capacity = 128,
         .code_version_capacity = 3,
         .value_stack_capacity = 8,
         .activation_stack_capacity = 3,
         .function_capacity = 3 + stdlib::StdFunctions().size(),
         .literal_capacity = 2}};
  const auto code_size = vm.Code().Size();
  auto translated = TranslateModules(vm.GetContext(), inputs);
  const auto& entries = translated.entries;
  ASSERT_EQ(entries.size(), inputs.size());
  EXPECT_EQ(vm.Functions().Size(), 3 + stdlib::StdFunctions().size());
  EXPECT_EQ(vm.Code().Size(), code_size);
  EXPECT_THROW(vm.Functions().GetEntry(entries[0]), diagnostics::Error);
  code::PublishFunctions(vm.GetContext(), translated.updates);

  const auto private_function = std::ranges::find_if(translated.updates, [&](const auto& update) {
    return std::holds_alternative<code::FunctionBody>(update.target) && update.function != entries[0] &&
           update.function != entries[1];
  });
  ASSERT_NE(private_function, translated.updates.end());
  const auto helper = vm.Functions().GetEntry(private_function->function);
  const auto& body = vm.Code().GetFunctionCode(helper);
  // The execution cursor is after BEGIN (9) and CONST (5), the file offset after BEGIN (9) and LINE (5).
  const auto* position = body.GetExecutingInstruction(code::CodeIndex{helper.value + 14});
  ASSERT_NE(position, nullptr);
  EXPECT_EQ(position->start.value, 9u);
  EXPECT_EQ(position->source,
            (code::SourcePosition{"Library", diagnostics::DistributionOffset{helper_offset + 14}, 1}));

  struct Finished {};
  testing::internal::CaptureStdout();
  EXPECT_THROW(vm.RunModule(entries[0],
                            [](const runtime::Value& result) {
                              EXPECT_EQ(result, runtime::BoxInteger(0));
                              throw Finished{};
                            }),
               Finished);
  EXPECT_EQ(testing::internal::GetCapturedStdout(), "73\n");
}

TEST(BytecodeTranslatorSmoke, RejectsArgumentIndexThatWouldAddressALocalSlot) {
  CodeBytes bytes;
  AddBegin(bytes, 1, 1);
  AddLine(bytes, 7);
  const auto offset = bytes.View().size();
  bytes.Op(Opcode::kLdArg);
  bytes.Int32(1);
  bytes.Op(Opcode::kEnd);
  bytes.Op(Opcode::kEof);
  BytecodeModule module{.code = {bytes.View().begin(), bytes.View().end()}};
  std::array inputs{ModuleTranslationInput{"BadArgument", std::move(module)}};
  Vm vm{{.code_capacity = 32,
         .code_version_capacity = 1,
         .value_stack_capacity = 8,
         .activation_stack_capacity = 1,
         .function_capacity = 1}};

  try {
    TranslateModules(vm.GetContext(), inputs);
    FAIL() << "LD_ARG 1 must be rejected before it becomes an access to local slot 0";
  } catch (const diagnostics::Error& error) {
    EXPECT_STREQ(error.what(), "LD_ARG argument index 1 is out of range (count 1)");
    ASSERT_EQ(error.Frames().size(), 2);
    EXPECT_EQ(error.Frames()[0].stage, diagnostics::Stage::kTranslation);
    EXPECT_EQ(error.Frames()[1].stage, diagnostics::Stage::kDecoding);
    for (const auto& frame : error.Frames()) {
      EXPECT_EQ(frame.location.source,
                (code::SourcePosition{"BadArgument", diagnostics::DistributionOffset{offset}, 7}));
      EXPECT_FALSE(frame.location.executable);
    }
  }
}

}  // namespace
}  // namespace lama::bytecode_translator
