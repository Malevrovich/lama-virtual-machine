#include <array>
#include <cstddef>
#include <optional>
#include <variant>
#include <vector>

#include "code/functions/function_update.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "diagnostics/error.hpp"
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
  const code::FunctionUpdate update{vm.Take<code::FunctionId>(), code::NativeFunction{code::Arity::Exact(0), Seven}};
  code::PublishFunctions(vm.GetContext(), {&update, 1});
}

Value SideEffect(NativeArguments) noexcept {
  ++side_effects;
  return BoxInteger(0);
}

TEST_F(ExecutionSmoke, ReplacesBytecodeWithNativeAndBack) {
  const auto leaf = Constant(42);
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto main = Body(root);
  main.Emit(code::core::Call{}, leaf, 0).Emit(code::core::End{});
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  const code::FunctionUpdate update{leaf, code::NativeFunction{code::Arity::Exact(0), Seven}};
  code::PublishFunctions(vm.GetContext(), {&update, 1});
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
  PublishConstant(leaf, 99);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(99));
}

TEST_F(ExecutionSmoke, FinishesTheActiveBodyAfterPublishingANativeReplacement) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto leaf = vm.Functions().Register(code::Arity::Exact(0));
  const auto difference = vm.Functions().RegisterNative({code::Arity::Exact(2), Difference});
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
  EXPECT_THROW(PublishConstant(root, 42), diagnostics::Error);
  vm.Functions().SetSignature(root, {code::Arity::Exact(0)});
  EXPECT_THROW(code::PublishFunctions(vm.GetContext(), {&update, 1}), diagnostics::Error);
  EXPECT_EQ(vm.Code().Size(), initial_size);
  EXPECT_THROW(vm.Functions().GetEntry(root), diagnostics::Error);

  PublishConstant(root, 42);
  const auto previous = vm.Functions().GetEntry(root);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  const auto code_size = vm.Code().Size();
  EXPECT_THROW(code::PublishFunctions(vm.GetContext(), {&update, 1}), diagnostics::Error);
  EXPECT_EQ(vm.Code().Size(), code_size);
  EXPECT_EQ(vm.Functions().GetEntry(root), previous);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  PublishConstant(root, 7);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
}

TEST_F(ExecutionSmoke, PreservesVariadicArityAcrossReplacements) {
  const auto count = [](NativeArguments arguments) { return BoxInteger(arguments.Size()); };
  const auto target = vm.Functions().RegisterNative({code::Arity::AtLeast(1), count});
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto main = Body(root);
  main.Emit(code::core::Const{}, 42)
      .Emit(code::core::Call{}, target, 1)
      .Emit(code::core::Const{}, 43)
      .Emit(code::core::Call{}, target, 2)
      .Emit(code::core::End{});
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(2));

  const code::FunctionUpdate fixed{target, code::NativeFunction{code::Arity::Exact(1), Seven}};
  EXPECT_THROW(code::PublishFunctions(vm.GetContext(), {&fixed, 1}), diagnostics::Error);
  auto body = Body(target, 1);
  body.Emit(code::core::Const{}, 7).Emit(code::core::End{});
  EXPECT_THROW(Publish(std::move(body)), diagnostics::Error);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(2));

  const code::FunctionUpdate replacement{target, code::NativeFunction{code::Arity::AtLeast(1), Seven}};
  code::PublishFunctions(vm.GetContext(), {&replacement, 1});
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
}

TEST_F(ExecutionSmoke, RejectsAnIncompleteBodyBeforePlacement) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  body.Emit(code::core::Const{}, 42);
  const auto size = vm.Code().Size();
  EXPECT_THROW(Publish(std::move(body)), diagnostics::Error);
  EXPECT_EQ(vm.Code().Size(), size);
}

TEST_F(ExecutionSmoke, RejectsExtContinuationAfterTwoGroups) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  const auto opcode_offset = body.Position();
  body.Emit(code::core::End{});
  const auto complete = std::move(body).Finalize();
  std::vector<std::byte> code(complete.Bytes().begin(), complete.Bytes().end());
  code.insert(code.begin() + opcode_offset.value, {std::byte{0xff}, std::byte{0x80}, std::byte{0x80}});

  try {
    code::VisitInstructions<true>(code, vm.Operations());
    FAIL() << "Expected EXT overflow";
  } catch (const diagnostics::Error& error) {
    EXPECT_STREQ(error.what(), "EXT opcode overflow");
    EXPECT_EQ(std::get<code::BodyOffset>(error.Pending()), opcode_offset);
    EXPECT_TRUE(error.Frames().empty());
  }
}

TEST_F(ExecutionSmoke, RejectsABatchWithAnUnknownCall) {
  side_effects = 0;
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto leaf = vm.Functions().Register(code::Arity::Exact(1));
  const auto effect = vm.Functions().RegisterNative({code::Arity::Exact(0), SideEffect});
  auto main = Body(root);
  main.Emit(code::core::Call{}, effect, 0).Emit(code::core::Call{}, leaf, 1).Emit(code::core::End{});
  auto callee = Body(leaf, 1);
  callee.Emit(code::core::Call{}, code::FunctionId{999}, 0).Emit(code::core::End{});
  const std::array updates{PrepareUpdate(std::move(main)), PrepareUpdate(std::move(callee))};
  const auto code_size = vm.Code().Size();
  try {
    code::PublishFunctions(vm.GetContext(), updates);
    FAIL() << "invalid batch was published";
  } catch (const diagnostics::Error& error) {
    EXPECT_STREQ(error.what(), "unknown FunctionId 999");
    ASSERT_FALSE(error.Frames().empty());
    EXPECT_EQ(error.Frames().front().stage, diagnostics::Stage::kVerification);
    EXPECT_EQ(error.Frames().front().location.executable, code::BodyOffset{9});
  }
  EXPECT_EQ(vm.Code().Size(), code_size);
  EXPECT_THROW(vm.Functions().GetEntry(root), diagnostics::Error);
  EXPECT_THROW(vm.Functions().GetEntry(leaf), diagnostics::Error);
  EXPECT_EQ(side_effects, 0);
}

TEST_F(ExecutionSmoke, RejectsACallWithMismatchedArity) {
  const auto native = vm.Functions().RegisterNative({code::Arity::Exact(1), Seven});
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto bytecode = Constant(1);
  const auto check = [&](code::FunctionId target, unsigned count, const char* reason) {
    auto body = Body(root);
    body.Emit(code::core::Call{}, target, count).Emit(code::core::End{});
    try {
      Publish(std::move(body));
      FAIL() << "invalid call was published";
    } catch (const diagnostics::Error& error) {
      EXPECT_STREQ(error.what(), reason);
      ASSERT_FALSE(error.Frames().empty());
      EXPECT_EQ(error.Frames().front().location.executable, code::BodyOffset{9});
    }
  };
  check(native, 0, "CALL to native FunctionId 0 has the wrong argument count (expected 1, got 0)");
  check(bytecode, 1, "CALL to bytecode FunctionId 2 has the wrong argument count (expected 0, got 1)");
}

}  // namespace
}  // namespace lama::execution::test
