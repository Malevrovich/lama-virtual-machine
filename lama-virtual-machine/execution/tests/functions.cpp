#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "execution/code/function_traversal.hpp"
#include "execution/verification/function_verifier.hpp"
#include "support.hpp"

namespace lama::execution::test {
namespace {

int side_effects;

Value Difference(NativeArguments arguments) {
  return BoxInteger(UnboxInteger(arguments[0]) - UnboxInteger(arguments[1]));
}

Value Seven(NativeArguments) noexcept { return BoxInteger(7); }

void PublishNativeSeven(Vm& vm, OpId) {
  vm.Functions().Publish(FunctionId{vm.TakeU32()}, vm.Code(), NativeFunction{0, Seven});
}

Value SideEffect(NativeArguments) noexcept {
  ++side_effects;
  return BoxInteger(0);
}

TEST_F(ExecutionSmoke, ReplacesBytecodeWithNativeAndBack) {
  const auto leaf = Constant(42);
  const auto root = vm.Functions().Register();
  auto main = Body(root);
  main.Emit(core::Call{}, leaf, 0);
  main.Emit(core::End{});
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  vm.Functions().Publish(leaf, vm.Code(), NativeFunction{0, Seven});
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
  PublishConstant(leaf, 99);
  EXPECT_TRUE(vm.Functions().IsVerified(leaf));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(99));
}

TEST_F(ExecutionSmoke, FinishesTheActiveBodyAfterPublishingANativeReplacement) {
  const auto root = vm.Functions().Register();
  const auto leaf = vm.Functions().Register();
  const auto difference = vm.Functions().RegisterNative({2, Difference});
  const auto publish = vm.Operations().Register({.mnemonic = "PUBLISH_NATIVE", .operands = {OperandKind::kFunctionId}},
                                                PublishNativeSeven);
  auto main = Body(root);
  main.Emit(core::Call{}, leaf, 0);
  main.Emit(core::Call{}, leaf, 0);
  main.Emit(core::Call{}, difference, 2);
  main.Emit(core::End{});
  Publish(std::move(main));
  auto callee = Body(leaf);
  callee.Emit(publish, leaf);
  callee.Emit(core::Const{}, 42);
  callee.Emit(core::End{});
  Publish(std::move(callee));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(35));
}

TEST_F(ExecutionSmoke, LeavesAFailedReplacementInstalledAndRequiresReverification) {
  const auto root = Constant(42);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
  auto broken = Body(root);
  broken.Emit(core::Call{}, FunctionId{999}, 0);
  broken.Emit(core::End{});
  const auto entry = vm.Code().Append(std::move(broken).Finalize());
  EXPECT_THROW(vm.Functions().Publish(root, vm.Code(), entry), std::runtime_error);
  EXPECT_EQ(vm.Functions().GetEntry(root), entry);
  EXPECT_FALSE(vm.Functions().IsVerified(root));
  ExpectError(root, "unknown FunctionId 999");
  PublishConstant(root, 7);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(7));
}

TEST_F(ExecutionSmoke, RejectsAnIncompleteBodyBeforePlacement) {
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  body.Emit(core::Const{}, 42);
  const auto size = vm.Code().Size();
  EXPECT_THROW(vm.Code().Append(std::move(body).Finalize()), std::invalid_argument);
  EXPECT_EQ(vm.Code().Size(), size);
}

TEST_F(ExecutionSmoke, RejectsExtContinuationAfterTwoGroups) {
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  const auto opcode_offset = body.Bytes().size();
  body.Emit(core::End{});
  const auto complete = std::move(body).Finalize();
  std::vector<std::byte> code(complete.Bytes().begin(), complete.Bytes().end());
  code.insert(code.begin() + opcode_offset, {std::byte{0xff}, std::byte{0x80}, std::byte{0x80}});

  try {
    VerifyFunctionBodyStructure(code, vm.Operations(), root);
    FAIL() << "Expected EXT overflow";
  } catch (const std::invalid_argument& error) {
    EXPECT_NE(std::string_view(error.what()).find("EXT opcode overflow"), std::string_view::npos);
  }
}

TEST_F(ExecutionSmoke, RejectsAnUnknownReachableCallBeforeExecutingTheModule) {
  side_effects = 0;
  const auto root = vm.Functions().Register();
  const auto leaf = vm.Functions().Register();
  const auto effect = vm.Functions().RegisterNative({0, SideEffect});
  auto main = Body(root);
  main.Emit(core::Call{}, effect, 0);
  main.Emit(core::Call{}, leaf, 1);
  main.Emit(core::End{});
  Publish(std::move(main));
  auto callee = Body(leaf, 1);
  callee.Emit(core::Call{}, FunctionId{999}, 0);
  callee.Emit(core::End{});
  Publish(std::move(callee));
  ExpectError(root, "unknown FunctionId 999");
  EXPECT_EQ(side_effects, 0);
}

TEST_F(ExecutionSmoke, RejectsACallWithMismatchedArity) {
  const auto native = vm.Functions().RegisterNative({1, Seven});
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  body.Emit(core::Call{}, native, 0);
  body.Emit(core::End{});
  Publish(std::move(body));
  ExpectError(root, "arity mismatch");
}

TEST_F(ExecutionSmoke, TraversesACycleOnceUsingTheProvidedMarks) {
  const auto first = vm.Functions().Register();
  const auto second = vm.Functions().Register();
  for (const auto [owner, target] : {std::pair{first, second}, std::pair{second, first}}) {
    auto body = Body(owner);
    body.Emit(core::Call{}, target, 0);
    body.Emit(core::End{});
    Publish(std::move(body));
  }
  std::vector<std::uint8_t> visited(vm.Functions().Size());
  int visits = 0;
  const auto visit = [&](const FunctionCode&) noexcept { ++visits; };
  WalkReachableFunctions(vm.Code(), vm.Functions(), second, visited, visit);
  WalkReachableFunctions(vm.Code(), vm.Functions(), first, visited, visit);
  EXPECT_EQ(visits, 2);
}

}  // namespace
}  // namespace lama::execution::test
