#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "code/functions/function_update.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "support.hpp"
#include "verification/function_publication.hpp"

namespace lama::execution::test {
namespace {

int side_effects;

Value Difference(NativeArguments arguments) {
  return BoxInteger(UnboxInteger(arguments[0]) - UnboxInteger(arguments[1]));
}

Value Seven(NativeArguments) noexcept { return BoxInteger(7); }

void PublishNativeSeven(Vm& vm, code::OpId) {
  const code::FunctionUpdate update{code::FunctionId{vm.TakeU32()}, code::NativeFunction{0, Seven}};
  code::PublishFunctions(vm.Code(), vm.Functions(), {&update, 1});
}

Value SideEffect(NativeArguments) noexcept {
  ++side_effects;
  return BoxInteger(0);
}

TEST_F(ExecutionSmoke, ReplacesBytecodeWithNativeAndBack) {
  const auto leaf = Constant(42);
  const auto root = vm.Functions().Register(0);
  auto main = Body(root);
  main.Emit(code::core::Call{}, leaf, 0).Emit(code::core::End{});
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  const code::FunctionUpdate update{leaf, code::NativeFunction{0, Seven}};
  code::PublishFunctions(vm.Code(), vm.Functions(), {&update, 1});
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
  PublishConstant(leaf, 99);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(99));
}

TEST_F(ExecutionSmoke, FinishesTheActiveBodyAfterPublishingANativeReplacement) {
  const auto root = vm.Functions().Register(0);
  const auto leaf = vm.Functions().Register(0);
  const auto difference = vm.Functions().RegisterNative({2, Difference});
  const auto publish = vm.Operations().Register(
      {.mnemonic = "PUBLISH_NATIVE", .operands = {code::OperandKind::kFunctionId}}, PublishNativeSeven);
  auto main = Body(root);
  main.Emit(code::core::Call{}, leaf, 0)
      .Emit(code::core::Call{}, leaf, 0)
      .Emit(code::core::Call{}, difference, 2)
      .Emit(code::core::End{});
  auto callee = Body(leaf);
  callee.Emit(publish, leaf).Emit(code::core::Const{}, 42).Emit(code::core::End{});
  Publish(std::move(callee));
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(35));
}

TEST_F(ExecutionSmoke, KeepsThePreviousTargetOnFailedReplacement) {
  const auto root = vm.Functions().Register(std::nullopt);
  auto broken = Body(root, 1);
  broken.Emit(code::core::Const{}, 99).Emit(code::core::End{});
  const auto update = PrepareUpdate(std::move(broken));
  const auto initial_size = vm.Code().Size();
  EXPECT_THROW(PublishConstant(root, 42), std::logic_error);
  vm.Functions().SetArgumentCount(root, 0);
  EXPECT_THROW(code::PublishFunctions(vm.Code(), vm.Functions(), {&update, 1}), std::invalid_argument);
  EXPECT_EQ(vm.Code().Size(), initial_size);
  EXPECT_THROW(vm.Functions().GetEntry(root), std::logic_error);

  PublishConstant(root, 42);
  const auto previous = vm.Functions().GetEntry(root);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  const auto code_size = vm.Code().Size();
  EXPECT_THROW(code::PublishFunctions(vm.Code(), vm.Functions(), {&update, 1}), std::invalid_argument);
  EXPECT_EQ(vm.Code().Size(), code_size);
  EXPECT_EQ(vm.Functions().GetEntry(root), previous);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  PublishConstant(root, 7);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
}

TEST_F(ExecutionSmoke, RejectsAnIncompleteBodyBeforePlacement) {
  const auto root = vm.Functions().Register(0);
  auto body = Body(root);
  body.Emit(code::core::Const{}, 42);
  const auto size = vm.Code().Size();
  EXPECT_THROW(Publish(std::move(body)), std::invalid_argument);
  EXPECT_EQ(vm.Code().Size(), size);
}

TEST_F(ExecutionSmoke, RejectsExtContinuationAfterTwoGroups) {
  const auto root = vm.Functions().Register(0);
  auto body = Body(root);
  const auto opcode_offset = body.Bytes().size();
  body.Emit(code::core::End{});
  const auto complete = std::move(body).Finalize();
  std::vector<std::byte> code(complete.Bytes().begin(), complete.Bytes().end());
  code.insert(code.begin() + opcode_offset, {std::byte{0xff}, std::byte{0x80}, std::byte{0x80}});

  try {
    code::VisitInstructions<true>(code, vm.Operations(), root);
    FAIL() << "Expected EXT overflow";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string_view(error.what()).find("EXT opcode overflow"), std::string_view::npos);
  }
}

TEST_F(ExecutionSmoke, RejectsABatchWithAnUnknownCall) {
  side_effects = 0;
  const auto root = vm.Functions().Register(0);
  const auto leaf = vm.Functions().Register(1);
  const auto effect = vm.Functions().RegisterNative({0, SideEffect});
  auto main = Body(root);
  main.Emit(code::core::Call{}, effect, 0).Emit(code::core::Call{}, leaf, 1).Emit(code::core::End{});
  auto callee = Body(leaf, 1);
  callee.Emit(code::core::Call{}, code::FunctionId{999}, 0).Emit(code::core::End{});
  const std::array updates{PrepareUpdate(std::move(main)), PrepareUpdate(std::move(callee))};
  const auto code_size = vm.Code().Size();
  try {
    code::PublishFunctions(vm.Code(), vm.Functions(), updates);
    FAIL() << "invalid batch was published";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string_view(error.what()).find("unknown FunctionId 999"), std::string_view::npos);
  }
  EXPECT_EQ(vm.Code().Size(), code_size);
  EXPECT_THROW(vm.Functions().GetEntry(root), std::logic_error);
  EXPECT_THROW(vm.Functions().GetEntry(leaf), std::logic_error);
  EXPECT_EQ(side_effects, 0);
}

TEST_F(ExecutionSmoke, RejectsACallWithMismatchedArity) {
  const auto native = vm.Functions().RegisterNative({1, Seven});
  const auto root = vm.Functions().Register(0);
  auto body = Body(root);
  body.Emit(code::core::Call{}, native, 0).Emit(code::core::End{});
  try {
    Publish(std::move(body));
    FAIL() << "invalid call was published";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string_view(error.what())
                  .find("CALL to a native function has the wrong argument count (expected 1, got 0)"),
              std::string_view::npos);
  }
}

}  // namespace
}  // namespace lama::execution::test
