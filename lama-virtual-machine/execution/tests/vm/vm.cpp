#include "execution/vm/vm.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "execution/code/function_body.hpp"
#include "execution/operations/core_operations.hpp"

namespace lama::execution {
namespace {

static_assert(!std::is_copy_constructible_v<Vm> && !std::is_copy_assignable_v<Vm>);
static_assert(!std::is_move_constructible_v<Vm> && !std::is_move_assignable_v<Vm>);

void Ignore(Vm&, OpId) {}

class VmTest : public testing::Test {
 protected:
  FunctionBody NewBody(std::string name = "module") {
    return FunctionBody(vm.Operations(), vm.Functions().Register(std::move(name)));
  }

  FunctionId Publish(FunctionBody& body) {
    body.Finalize();
    vm.Functions().Publish(body.Owner(), vm.Code(), vm.Code().Append(body));
    return body.Owner();
  }

  void ExpectIdle() const {
    EXPECT_TRUE(vm.Activations().empty());
    EXPECT_EQ(vm.StackPointer(), vm.StackOrigin());
  }

  Vm vm{{.code_capacity = 4096, .value_stack_capacity = 16, .activation_stack_capacity = 2}, 3};
};

TEST_F(VmTest, ReturnsSignedConstantsAndUsesTheCurrentPublishedVersion) {
  auto body = NewBody();
  for (const std::int32_t value : {-128, -1, 0, 42, 127, -129, 128, std::numeric_limits<std::int32_t>::min(),
                                   std::numeric_limits<std::int32_t>::max()}) {
    FunctionBody version(vm.Operations(), body.Owner());
    version.Emit(core::kBegin, 0, 0);
    version.Emit(core::kConst, value);
    version.Emit(core::kEnd);
    Publish(version);
    EXPECT_EQ(vm.RunModule(body.Owner()), static_cast<Value>(value) * 2 + 1);
    ExpectIdle();
  }
}

void InspectLocals(Vm& vm, OpId) {
  ASSERT_EQ(vm.Activations().size(), 1);
  const auto& frame = vm.Activations().back();
  EXPECT_FALSE(frame.return_ip);
  EXPECT_EQ(frame.restore_sp, vm.StackOrigin());
  EXPECT_EQ(frame.base.value, vm.StackOrigin().value - 2);
  EXPECT_EQ(vm.StackPointer(), frame.base);
  EXPECT_EQ(vm.Values()[frame.base.value], BoxInteger(0));
  EXPECT_EQ(vm.Values()[frame.base.value + 1], BoxInteger(0));
}

TEST_F(VmTest, InitializesRootAndLocalsWithoutSupplyingDeclaredArguments) {
  const auto inspect = vm.Operations().Register({.mnemonic = "INSPECT"}, InspectLocals);
  auto body = NewBody();
  body.Emit(core::kBegin, 2, 2);
  body.Emit(inspect);
  body.Emit(core::kConst, 42);
  body.Emit(core::kEnd);
  EXPECT_EQ(vm.RunModule(Publish(body)), BoxInteger(42));
  ExpectIdle();
  EXPECT_EQ(vm.Values().size(), 1 + 16 + 3);
}

TEST_F(VmTest, ExecutesDynamicallyRegisteredOperationsWithExtendedOpcodes) {
  while (vm.Operations().Size() < 255) vm.Operations().Register({.mnemonic = "FILLER"}, Ignore);
  const auto description = vm.Operations().GetDescription(core::kConst);
  const auto handler = vm.Operations().GetHandler(core::kConst);
  for (const std::uint32_t expected : {255, 256}) {
    const auto extended = vm.Operations().Register(description, handler);
    ASSERT_EQ(extended.value, expected);
    auto body = NewBody();
    body.Emit(core::kBegin, 0, 0);
    body.Emit(extended, -42);
    body.Emit(core::kEnd);
    EXPECT_EQ(vm.RunModule(Publish(body)), BoxInteger(-42));
    ExpectIdle();
  }
}

TEST_F(VmTest, ChecksValueCapacityForLocalsAndTemporaries) {
  auto fits = NewBody();
  fits.Emit(core::kBegin, 0, 15);
  fits.Emit(core::kConst, 1);
  fits.Emit(core::kEnd);
  const auto valid = Publish(fits);
  EXPECT_EQ(vm.RunModule(valid), BoxInteger(1));

  for (const std::uint32_t locals : {16, 17}) {
    auto overflows = NewBody();
    overflows.Emit(core::kBegin, 0, locals);
    overflows.Emit(core::kConst, 1);
    overflows.Emit(core::kEnd);
    EXPECT_THROW(vm.RunModule(Publish(overflows)), std::runtime_error);
    ExpectIdle();
  }
  EXPECT_EQ(vm.RunModule(valid), BoxInteger(1));
}

void PopTemporary(Vm& vm, OpId) { vm.Pop(); }

TEST_F(VmTest, RejectsPoppingLocalsAndIncorrectEndDepth) {
  const auto pop = vm.Operations().Register({.mnemonic = "POP"}, PopTemporary);
  auto locals = NewBody();
  locals.Emit(core::kBegin, 0, 2);
  locals.Emit(pop);
  locals.Emit(core::kEnd);
  try {
    vm.RunModule(Publish(locals));
    FAIL() << "locals must not be popped as temporary operands";
  } catch (const std::runtime_error& error) {
    EXPECT_NE(std::string(error.what()).find("temporary value stack is empty"), std::string::npos);
  }
  ExpectIdle();

  for (const auto constants : {0, 2}) {
    auto body = NewBody();
    body.Emit(core::kBegin, 0, 1);
    for (int i = 0; i < constants; ++i) body.Emit(core::kConst, i);
    body.Emit(core::kEnd);
    EXPECT_THROW(vm.RunModule(Publish(body)), std::runtime_error);
    ExpectIdle();
  }
}

void ReadPastBody(Vm& vm, OpId) { vm.TakeI32(); }

TEST_F(VmTest, ChecksOperandsAndRejectsMissingEndBeforeTheNeighbourBody) {
  const auto overread = vm.Operations().Register({.mnemonic = "OVERREAD"}, ReadPastBody);
  auto operand = NewBody();
  operand.Emit(core::kBegin, 0, 0);
  operand.Emit(overread);
  operand.Emit(core::kEnd);
  const auto operand_function = Publish(operand);

  auto fallthrough = NewBody("fallthrough");
  fallthrough.Emit(core::kBegin, 0, 0);
  fallthrough.Emit(core::kConst, 1);
  const auto fallthrough_function = Publish(fallthrough);

  auto neighbour = NewBody("neighbour");
  neighbour.EmitAt(SourcePosition{.module = "neighbour.bc", .byte_offset = 100}, core::kBegin, 0, 0);
  neighbour.Emit(core::kConst, 2);
  neighbour.Emit(core::kEnd);
  Publish(neighbour);

  EXPECT_THROW(vm.RunModule(operand_function), std::runtime_error);
  ExpectIdle();
  try {
    vm.RunModule(fallthrough_function);
    FAIL() << "fallthrough must fail at the active body's end";
  } catch (const std::runtime_error& error) {
    const std::string message = error.what();
    EXPECT_NE(message.find("fallthrough"), std::string::npos);
    EXPECT_EQ(message.find("neighbour.bc"), std::string::npos);
    EXPECT_NE(message.find("must end with a separate END instruction"), std::string::npos);
  }
  ExpectIdle();
}

TEST_F(VmTest, RequiresEndAtAnInstructionBoundaryBeforeExecution) {
  while (vm.Operations().Size() <= 255 + core::kEnd.value) {
    vm.Operations().Register({.mnemonic = "FILLER"}, Ignore);
  }
  for (const auto tail : {0, 1, 2}) {
    auto body = NewBody();
    body.Emit(core::kBegin, 0, 0);
    if (tail == 0) {
      body.Emit(core::kConst, 42);
    } else if (tail == 1) {
      // On Linux x86_64 the last byte of the native i32 operand is its high byte.
      body.Emit(core::kConst, core::kEnd.value << 24);
    } else {
      // The final byte equals END, but belongs to an extended opcode.
      body.Emit(OpId{255 + core::kEnd.value});
    }
    body.Finalize();
    vm.Functions().Publish(body.Owner(), vm.Code(), vm.Code().Append(body));
    try {
      vm.RunModule(body.Owner());
      FAIL() << "an END instruction is required before execution";
    } catch (const std::runtime_error& error) {
      EXPECT_NE(std::string(error.what()).find("must end with a separate END instruction"), std::string::npos);
    }
    ExpectIdle();
  }
}

TEST_F(VmTest, ReportsOriginalInstructionAndFunctionOnExecutionFailure) {
  auto body = NewBody("broken");
  body.Emit(core::kBegin, 0, 0);
  body.EmitAt(SourcePosition{.module = "module.bc", .byte_offset = 37, .line = 9}, core::kEnd);
  const auto function = Publish(body);
  try {
    vm.RunModule(function);
    FAIL() << "END without a result must fail";
  } catch (const std::runtime_error& error) {
    const std::string message = error.what();
    EXPECT_NE(message.find("FunctionId " + std::to_string(function.value)), std::string::npos);
    EXPECT_NE(message.find("broken"), std::string::npos);
    EXPECT_NE(message.find("IP 10"), std::string::npos);
    EXPECT_NE(message.find("module.bc byte 37 line 9"), std::string::npos);
    EXPECT_NE(message.find("exactly one temporary result"), std::string::npos);
  }
  ExpectIdle();
}

TEST_F(VmTest, RecoversInstructionAfterConsumingOperandsAndExtendedOpcodes) {
  while (vm.Operations().Size() < 255) vm.Operations().Register({.mnemonic = "FILLER"}, Ignore);
  const auto extended = vm.Operations().Register(vm.Operations().GetDescription(core::kConst),
                                                 vm.Operations().GetHandler(core::kConst));
  for (const auto operation : {core::kConst, extended}) {
    auto body = NewBody();
    body.Emit(core::kBegin, 0, 16);
    body.EmitAt(SourcePosition{.module = "constant.bc", .byte_offset = 37, .line = 9}, operation, 42);
    const auto error_cursor = body.Bytes().size();
    body.EmitAt(SourcePosition{.module = "end.bc", .byte_offset = 100}, core::kEnd);
    const auto function = Publish(body);
    try {
      vm.RunModule(function);
      FAIL() << "the constant must overflow the stack after reading its operand";
    } catch (const std::runtime_error& error) {
      const std::string message = error.what();
      const auto cursor = vm.Functions().GetEntry(function).value + error_cursor;
      EXPECT_NE(message.find("IP " + std::to_string(cursor)), std::string::npos);
      EXPECT_NE(message.find("constant.bc byte 37 line 9"), std::string::npos);
      EXPECT_EQ(message.find("end.bc"), std::string::npos);
      EXPECT_NE(message.find("value stack exhausted"), std::string::npos);
    }
    ExpectIdle();
  }
}

TEST_F(VmTest, RejectsMissingAndRepeatedBegin) {
  auto missing = NewBody();
  missing.Emit(core::kConst, 1);
  missing.Emit(core::kEnd);
  EXPECT_THROW(vm.RunModule(Publish(missing)), std::runtime_error);
  ExpectIdle();

  auto repeated = NewBody();
  repeated.Emit(core::kBegin, 0, 0);
  repeated.Emit(core::kBegin, 0, 1);
  repeated.Emit(core::kConst, 1);
  repeated.Emit(core::kEnd);
  EXPECT_THROW(vm.RunModule(Publish(repeated)), std::runtime_error);
  ExpectIdle();
}

TEST_F(VmTest, RejectsUnknownAndUnpublishedEntriesBeforeExecution) {
  EXPECT_THROW(vm.RunModule(FunctionId{123}), std::out_of_range);
  auto body = NewBody();
  EXPECT_THROW(vm.RunModule(body.Owner()), std::logic_error);
  ExpectIdle();
}

TEST(VmCapacity, ChecksRootFrameAndPreservesReservedAndGlobalWords) {
  for (const std::size_t frames : {0, 1}) {
    Vm vm({.code_capacity = 64, .value_stack_capacity = 0, .activation_stack_capacity = frames}, 2);
    const auto function = vm.Functions().Register("module");
    FunctionBody body(vm.Operations(), function);
    body.Emit(core::kBegin, 0, 0);
    body.Emit(core::kConst, 42);
    body.Emit(core::kEnd);
    body.Finalize();
    vm.Functions().Publish(function, vm.Code(), vm.Code().Append(body));
    if (frames == 0) {
      EXPECT_THROW(vm.RunModule(function), std::length_error);
    } else {
      EXPECT_THROW(vm.RunModule(function), std::runtime_error);
    }
    EXPECT_TRUE(vm.Activations().empty());
    EXPECT_EQ(vm.StackPointer(), vm.StackOrigin());
    for (const auto word : vm.Values()) EXPECT_EQ(word, BoxInteger(0));
  }

  const auto max = std::numeric_limits<std::size_t>::max();
  EXPECT_THROW((Vm{{.code_capacity = 0, .value_stack_capacity = max, .activation_stack_capacity = 0}}),
               std::length_error);
  EXPECT_THROW((Vm{{.code_capacity = 0, .value_stack_capacity = max - 1, .activation_stack_capacity = 0}, 1}),
               std::length_error);
}

}  // namespace
}  // namespace lama::execution
