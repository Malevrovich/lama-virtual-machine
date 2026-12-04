#include <cstdint>
#include <limits>

#include "execution/runtime/runtime_functions.hpp"
#include "support.hpp"

namespace lama::execution::test {
namespace {

Value Add(NativeArguments arguments) { return BoxInteger(UnboxInteger(arguments[0]) + UnboxInteger(arguments[1])); }

Value Difference(NativeArguments arguments) {
  return BoxInteger(UnboxInteger(arguments[0]) - UnboxInteger(arguments[1]));
}

void PushImmediate(Vm& vm, OpId) { vm.Push(BoxInteger(vm.TakeI32())); }

void ForwardArguments(Vm& vm, OpId) {
  const auto base = vm.Frames().Current().base.value;
  vm.Push(vm.Values()[base + 2]);  // One local, then arguments in reverse memory order.
  vm.Push(vm.Values()[base + 1]);
}

void CountEntry(Vm& vm, OpId) { vm.Globals().At(0) = BoxInteger(UnboxInteger(vm.Globals().At(0)) + 1); }

TEST_F(ExecutionSmoke, ExecutesConstantsAndNativeWrite) {
  const auto root = vm.Functions().Register();
  const auto difference = vm.Functions().RegisterNative({2, Difference});
  const auto write = RegisterWrite(vm.Functions());
  auto body = Body(root, 2);
  body.Emit(core::Const{}, std::numeric_limits<std::int32_t>::min());
  body.Emit(core::Const{}, std::numeric_limits<std::int32_t>::max());
  body.Emit(core::Call{}, difference, 2);
  body.Emit(core::Call{}, write, 1);
  body.Emit(core::End{});
  Publish(std::move(body));

  testing::internal::CaptureStdout();
  const auto result = RunOnce(vm, root);
  const auto output = testing::internal::GetCapturedStdout();
  EXPECT_EQ(output, "-4294967295\n");
  EXPECT_EQ(result, BoxInteger(0));
}

TEST_F(ExecutionSmoke, CallsBytecodeWithArgumentsLocalsAndAnOlderTemporary) {
  const auto root = vm.Functions().Register();
  const auto leaf = vm.Functions().Register();
  const auto difference = vm.Functions().RegisterNative({2, Difference});
  const auto add = vm.Functions().RegisterNative({2, Add});
  const auto forward = vm.Operations().Register(
      {.mnemonic = "FORWARD_ARGUMENTS", .stack = {.pushed = {.fixed_count = 2}}}, ForwardArguments);
  auto main = Body(root);
  main.Emit(core::Const{}, 99);
  main.Emit(core::Const{}, 50);
  main.Emit(core::Const{}, 8);
  main.Emit(core::Call{}, leaf, 2);
  main.Emit(core::Call{}, add, 2);
  main.Emit(core::End{});
  Publish(std::move(main));
  auto callee = Body(leaf, 2, 1);
  callee.Emit(forward);
  callee.Emit(core::Call{}, difference, 2);
  callee.Emit(core::End{});
  Publish(std::move(callee));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(141));
}

TEST_F(ExecutionSmoke, ExecutesADynamicallyRegisteredExtendedInstruction) {
  const auto operation = vm.Operations().RegisterExtended(
      {.mnemonic = "PUSH_IMMEDIATE", .operands = {OperandKind::kI32}, .stack = {.pushed = {.fixed_count = 1}}},
      PushImmediate);
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  body.Emit(operation, 123456);
  body.Emit(core::End{});
  Publish(std::move(body));
  EXPECT_GE(operation.Value(), 255);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(123456));
}

TEST_F(ExecutionSmoke, RestartsAtEofAndPreservesGlobals) {
  const auto root = vm.Functions().Register();
  const auto count = vm.Operations().Register({.mnemonic = "COUNT_ENTRY"}, CountEntry);
  auto body = Body(root, 0, 1);
  body.Emit(count);
  body.Emit(core::Const{}, 42);
  body.Emit(core::End{});
  Publish(std::move(body));
  int callbacks = 0;
  try {
    vm.RunModule(root, [&](const Value& result) {
      EXPECT_TRUE(vm.Frames().Empty());
      EXPECT_EQ(result, BoxInteger(42));
      if (++callbacks == 3) throw Finished{result};
    });
  } catch (const Finished&) {
  }
  EXPECT_EQ(callbacks, 3);
  EXPECT_EQ(vm.Globals().At(0), BoxInteger(3));
}

TEST_F(ExecutionSmoke, ReportsTheOriginalSourceAndCleansUpAfterARuntimeError) {
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  body.EmitAt(SourcePosition{"broken.bc", 37, 9}, core::End{});
  Publish(std::move(body));
  ExpectError(root, "broken.bc byte 37 line 9");
  EXPECT_EQ(RunOnce(vm, Constant(42)), BoxInteger(42));
}

TEST_F(ExecutionSmoke, RejectsValueStackExhaustion) {
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  for (std::size_t i = 0; i != kValueStackCapacity + 1; ++i) body.Emit(core::Const{}, i);
  body.Emit(core::End{});
  Publish(std::move(body));
  ExpectError(root, "value stack exhausted");
}

TEST_F(ExecutionSmoke, RejectsActivationStackExhaustion) {
  const auto root = vm.Functions().Register();
  auto body = Body(root);
  body.Emit(core::Call{}, root, 0);
  body.Emit(core::End{});
  Publish(std::move(body));
  ExpectError(root, "activation stack exhausted");
}

}  // namespace
}  // namespace lama::execution::test
