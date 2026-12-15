#include <array>
#include <cstdint>
#include <limits>
#include <span>

#include "code/values/scoped_root.hpp"
#include "diagnostics/error.hpp"
#include "stdlib/std_functions.hpp"
#include "support.hpp"

namespace lama::execution::test {
namespace {

Value Add(NativeArguments arguments) { return BoxInteger(UnboxInteger(arguments[0]) + UnboxInteger(arguments[1])); }

Value Difference(NativeArguments arguments) {
  return BoxInteger(UnboxInteger(arguments[0]) - UnboxInteger(arguments[1]));
}

void PushImmediate(Vm& vm, code::OpId) { vm.Operands().Push(BoxInteger(vm.Take<std::int32_t>())); }

void ForwardArguments(Vm& vm, code::OpId) {
  const auto base = vm.Frames().Current().base.value;
  vm.Operands().Push(vm.Values()[base + 2]);  // One local, then arguments in reverse memory order.
  vm.Operands().Push(vm.Values()[base + 1]);
}

void CountEntry(Vm& vm, code::OpId) { vm.Globals().At(0) = BoxInteger(UnboxInteger(vm.Globals().At(0)) + 1); }

TEST_F(ExecutionSmoke, ExecutesConstantsAndNativeWrite) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto difference = vm.Functions().RegisterNative({code::Arity::Exact(2), Difference});
  const auto write = stdlib::RegisterStdFunction(vm.Functions(), "write");
  auto body = Body(root);
  body.Emit(code::core::Const{}, std::numeric_limits<std::int32_t>::min())
      .Emit(code::core::Const{}, std::numeric_limits<std::int32_t>::max())
      .Emit(code::core::Call{}, difference, 2)
      .Emit(code::core::Call{}, write, 1)
      .Emit(code::core::End{});
  Publish(std::move(body));

  testing::internal::CaptureStdout();
  const auto result = RunOnce(vm, root);
  const auto output = testing::internal::GetCapturedStdout();
  EXPECT_EQ(output, "-4294967295\n");
  EXPECT_EQ(result, BoxInteger(0));
}

TEST_F(ExecutionSmoke, PrintfConsumesUnusedArgumentsAndReturnsLamaZero) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto print = stdlib::RegisterStdFunction(vm.Functions(), "printf");
  auto body = Body(root);
  body.Emit(code::core::String{}, vm.Literals().Append("%ld"))
      .Emit(code::core::Const{}, -42)
      .Emit(code::core::Const{}, 7)
      .Emit(code::core::Call{}, print, 3)
      .Emit(code::core::End{});
  Publish(std::move(body));

  testing::internal::CaptureStdout();
  const auto result = RunOnce(vm, root);
  EXPECT_EQ(testing::internal::GetCapturedStdout(), "-42");
  EXPECT_EQ(result, BoxInteger(0));
}

TEST_F(ExecutionSmoke, ScopedRootKeepsTheOnlyReferenceAliveAcrossLamaGc) {
  const auto collect = [](NativeArguments arguments) {
    const auto original = arguments[0];
    void* object = reinterpret_cast<void*>(original);
    ScopedRoot root{object};
    arguments[0] = BoxInteger(0);
    gc_alloc(0);
    const auto moved = reinterpret_cast<Value>(object);
    if (moved == original) throw diagnostics::Error("GC left a stale pointer in the local root");
    return moved;
  };
  const auto target = vm.Functions().RegisterNative({code::Arity::Exact(1), collect});
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  body.Emit(code::core::String{}, vm.Literals().Append("alive"))
      .Emit(code::core::Call{}, target, 1)
      .Emit(code::core::End{});
  Publish(std::move(body));
  EXPECT_STREQ(reinterpret_cast<const char*>(RunOnce(vm, root)), "alive");
}

TEST_F(ExecutionSmoke, ReadsCapturedStringAfterGc) {
  const auto collect = [](NativeArguments) {
    gc_alloc(0);
    return BoxInteger(0);
  };
  const auto gc = vm.Functions().RegisterNative({code::Arity::Exact(0), collect});
  const auto read = vm.Functions().Register(code::FunctionSignature{code::Arity::Exact(0), code::ClosureEntry{1}});
  code::FunctionBuilder body(vm.Operations(), read);
  body.Emit(code::core::BeginClosure{}, 0, 0, 1)
      .Emit(code::core::Call{}, gc, 0)
      .Emit(code::core::Drop{})
      .Emit(code::core::LoadCapture{}, 0)
      .Emit(code::core::End{});
  Publish(std::move(body));

  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto plan = vm.CapturePlans().Append({{code::CaptureSource::Kind::kGlobal, 0}});
  auto main = Body(root);
  main.Emit(code::core::String{}, vm.Literals().Append("alive"))
      .Emit(code::core::StoreGlobal{}, 0)
      .Emit(code::core::Drop{})
      .Emit(code::core::Closure{}, read, plan)
      .Emit(code::core::StoreGlobal{}, 0)  // Only the closure now references the string.
      .Emit(code::core::CallClosure{}, 0)
      .Emit(code::core::End{});
  Publish(std::move(main));
  EXPECT_STREQ(reinterpret_cast<const char*>(RunOnce(vm, root)), "alive");
}

TEST_F(ExecutionSmoke, CallsBytecodeWithArgumentsLocalsAndAnOlderTemporary) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto leaf = vm.Functions().Register(code::Arity::Exact(2));
  const auto difference = vm.Functions().RegisterNative({code::Arity::Exact(2), Difference});
  const auto add = vm.Functions().RegisterNative({code::Arity::Exact(2), Add});
  const auto forward = vm.Operations().Register(
      {.mnemonic = "FORWARD_ARGUMENTS", .stack = {.pushed = {.fixed_count = 2}}}, ForwardArguments);
  auto main = Body(root);
  main.Emit(code::core::Const{}, 99)
      .Emit(code::core::Const{}, 50)
      .Emit(code::core::Const{}, 8)
      .Emit(code::core::Call{}, leaf, 2)
      .Emit(code::core::Call{}, add, 2)
      .Emit(code::core::End{});
  auto callee = Body(leaf, 2, 1);
  callee.Emit(forward).Emit(code::core::Call{}, difference, 2).Emit(code::core::End{});
  Publish(std::move(callee));
  Publish(std::move(main));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(141));
}

TEST_F(ExecutionSmoke, ExecutesADynamicallyRegisteredExtendedInstruction) {
  const auto operation = vm.Operations().RegisterExtended(
      {.mnemonic = "PUSH_IMMEDIATE", .operands = {code::OperandKind::kI32}, .stack = {.pushed = {.fixed_count = 1}}},
      PushImmediate);
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  body.Emit(operation, 123456).Emit(code::core::End{});
  Publish(std::move(body));
  EXPECT_GE(operation.Value(), 255);
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(123456));
}

TEST_F(ExecutionSmoke, RestartsAtEofAndPreservesGlobals) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  const auto count = vm.Operations().Register({.mnemonic = "COUNT_ENTRY"}, CountEntry);
  auto body = Body(root, 0, 1);
  body.Emit(count).Emit(code::core::Const{}, 42).Emit(code::core::End{});
  Publish(std::move(body));
  int callbacks = 0;
  try {
    vm.RunModule(root, {}, [&](const Value& result) {
      EXPECT_TRUE(vm.Frames().Empty());
      EXPECT_EQ(result, BoxInteger(42));
      if (++callbacks == 3) throw diagnostics::Error("host");
      EXPECT_THROW(RunOnce(vm, root), diagnostics::Error);
    });
  } catch (const diagnostics::Error& error) {
    EXPECT_STREQ(error.what(), "host");
    EXPECT_TRUE(error.Frames().empty());
  }
  EXPECT_EQ(callbacks, 3);
  EXPECT_EQ(vm.Globals().At(0), BoxInteger(3));
  EXPECT_EQ(RunOnce(vm, root), BoxInteger(42));
}

TEST_F(ExecutionSmoke, PassesHostArgumentsInOrderAcrossRestarts) {
  const auto root = vm.Functions().Register(code::Arity::Exact(2));
  const auto difference = vm.Functions().RegisterNative({code::Arity::Exact(2), Difference});
  const auto forward = vm.Operations().Register(
      {.mnemonic = "FORWARD_ARGUMENTS", .stack = {.pushed = {.fixed_count = 2}}}, ForwardArguments);
  auto body = Body(root, 2, 1);
  body.Emit(forward).Emit(code::core::Call{}, difference, 2).Emit(code::core::End{});
  Publish(std::move(body));

  const std::array arguments{BoxInteger(50), BoxInteger(8)};
  int callbacks = 0;
  try {
    vm.RunModule(root, arguments, [&](const Value& result) {
      EXPECT_TRUE(vm.Frames().Empty());
      EXPECT_EQ(result, BoxInteger(42));
      EXPECT_EQ(vm.Operands().Pointer().value + arguments.size() + 1, vm.Operands().Origin().value);
      if (++callbacks == 2) throw Finished{result};
    });
  } catch (const Finished&) {
  }
  EXPECT_EQ(callbacks, 2);
}

TEST_F(ExecutionSmoke, RejectsHostArityMismatchBeforeExecution) {
  const auto root = vm.Functions().Register(code::Arity::Exact(1));
  const auto count = vm.Operations().Register({.mnemonic = "COUNT_ENTRY"}, CountEntry);
  auto body = Body(root, 1);
  body.Emit(count).Emit(code::core::Const{}, 42).Emit(code::core::End{});
  Publish(std::move(body));

  const std::array arguments{BoxInteger(10), BoxInteger(20)};
  try {
    RunOnce(vm, root);
    FAIL();
  } catch (const diagnostics::Error& error) {
    ASSERT_EQ(error.Frames().size(), 2);
    EXPECT_EQ(error.Frames()[0].stage, diagnostics::Stage::kVerification);
    EXPECT_EQ(error.Frames()[0].location.executable, code::FunctionBody::kEntryOffset);
    EXPECT_EQ(error.Frames()[1].stage, diagnostics::Stage::kExecution);
    ASSERT_TRUE(error.Frames()[1].location.function);
    EXPECT_EQ(error.Frames()[1].location.function->id, root.value);
  }
  EXPECT_THROW(RunOnce(vm, root, arguments), diagnostics::Error);
  EXPECT_EQ(vm.Globals().At(0), BoxInteger(0));
  EXPECT_EQ(RunOnce(vm, root, std::span(arguments).first<1>()), BoxInteger(42));
  EXPECT_EQ(vm.Globals().At(0), BoxInteger(1));
}

TEST_F(ExecutionSmoke, RejectsHostArgumentsThatExceedStackCapacity) {
  const auto root = vm.Functions().Register(code::Arity::Exact(kValueStackCapacity + 1));
  auto body = Body(root, kValueStackCapacity + 1);
  body.Emit(code::core::Const{}, 42).Emit(code::core::End{});
  Publish(std::move(body));

  std::array<Value, kValueStackCapacity + 1> arguments;
  arguments.fill(BoxInteger(0));
  EXPECT_THROW(RunOnce(vm, root, arguments), diagnostics::Error);
  EXPECT_EQ(RunOnce(vm, Constant(42)), BoxInteger(42));
}

TEST_F(ExecutionSmoke, ReportsTheOriginalSourceAndCleansUpAfterARuntimeError) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  body.EmitAt(code::SourcePosition{"broken", diagnostics::DistributionOffset{37}, 9}, code::core::End{});
  Publish(std::move(body));
  try {
    RunOnce(vm, root);
    FAIL();
  } catch (const diagnostics::Error& error) {
    EXPECT_STREQ(error.what(), "END requires exactly one temporary result");
    ASSERT_EQ(error.Frames().size(), 1);
    const auto& frame = error.Frames().front();
    EXPECT_EQ(frame.stage, diagnostics::Stage::kExecution);
    EXPECT_EQ(frame.location.source, (code::SourcePosition{"broken", diagnostics::DistributionOffset{37}, 9}));
    EXPECT_EQ(frame.location.executable, code::BodyOffset{9});
  }
  EXPECT_EQ(RunOnce(vm, Constant(42)), BoxInteger(42));
}

TEST_F(ExecutionSmoke, RejectsValueStackExhaustion) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  for (std::size_t i = 0; i != kValueStackCapacity + 1; ++i) body.Emit(code::core::Const{}, i);
  body.Emit(code::core::End{});
  Publish(std::move(body));
  ExpectError(root, "value stack exhausted");
}

TEST_F(ExecutionSmoke, RejectsActivationStackExhaustion) {
  const auto root = vm.Functions().Register(code::Arity::Exact(0));
  auto body = Body(root);
  body.Emit(code::core::Call{}, root, 0).Emit(code::core::End{});
  Publish(std::move(body));
  ExpectError(root, "activation stack exhausted");
}

}  // namespace
}  // namespace lama::execution::test
