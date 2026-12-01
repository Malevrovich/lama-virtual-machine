#include "execution/operations/operation_registry.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <gtest/gtest.h>

namespace lama::execution {
namespace {

template <typename Id, typename... Others>
constexpr bool kDistinctFrom =
    ((!std::is_same_v<Id, Others> && !std::is_convertible_v<Id, Others> && !std::is_convertible_v<Others, Id>) && ...);

static_assert(kDistinctFrom<OpId, FunctionId, CodeIndex, StackIndex, std::uint32_t>);
static_assert(kDistinctFrom<FunctionId, CodeIndex, StackIndex, std::uint32_t>);
static_assert(kDistinctFrom<CodeIndex, StackIndex, std::uint32_t>);
static_assert(kDistinctFrom<StackIndex, std::size_t>);

void ExecuteFirst(Vm&, OpId) {}
void ExecuteSecond(Vm&, OpId) {}

OperationDesc Constant() { return {.mnemonic = "CONST", .operands = {OperandKind::kI32}, .stack = {.pushed = {1}}}; }

OperationDesc Call() {
  return {.mnemonic = "CALL",
          .operands = {OperandKind::kFunctionId, OperandKind::kU32},
          .stack = {.required = {0, 1}, .popped = {0, 1}, .pushed = {1}}};
}

TEST(OperationRegistry, OwnsDescriptionsAndKeepsThemAssociatedWithTheirHandlersAfterGrowth) {
  OperationRegistry registry;
  OpId first;
  {
    auto desc = Call();
    first = registry.Register(desc, ExecuteFirst);
    desc.mnemonic = "changed";
    desc.operands.clear();
    desc.stack = {};
  }

  // Cross the short-opcode boundary and trigger several vector reallocations.
  for (std::uint32_t index = 1; index <= 1024; ++index) {
    auto desc = Constant();
    desc.mnemonic = "specialized_" + std::to_string(index);
    EXPECT_EQ(registry.Register(desc, ExecuteSecond), OpId{first.value + index});
  }

  const auto& original = registry.GetDescription(first);
  EXPECT_EQ(original.mnemonic, "CALL");
  EXPECT_EQ(original.operands, (Call().operands));
  EXPECT_EQ(original.stack, Call().stack);
  EXPECT_EQ(registry.GetHandler(first), ExecuteFirst);
  EXPECT_EQ(registry.GetHandlerUnsafe(first), ExecuteFirst);

  for (std::uint32_t index = 1; index <= 1024; ++index) {
    const auto& desc = registry.GetDescription(OpId{first.value + index});
    EXPECT_EQ(desc.mnemonic, "specialized_" + std::to_string(index));
    EXPECT_EQ(desc.operands, Constant().operands);
    EXPECT_EQ(desc.stack, Constant().stack);
    EXPECT_EQ(registry.GetHandler(OpId{first.value + index}), ExecuteSecond);
    EXPECT_EQ(registry.GetHandlerUnsafe(OpId{first.value + index}), ExecuteSecond);
  }
}

TEST(OperationRegistry, ChecksEveryStackCountOperandReference) {
  OperationRegistry registry;
  const auto initial_size = registry.Size();
  const auto first = registry.Register(Constant(), ExecuteFirst);
  for (auto member : {&StackEffect::required, &StackEffect::popped, &StackEffect::pushed}) {
    for (const auto kind : {OperandKind::kI8, OperandKind::kI32, OperandKind::kFunctionId, OperandKind::kCodeIndex}) {
      auto desc = Constant();
      desc.operands = {kind};
      (desc.stack.*member) = {0, 0};
      EXPECT_THROW(registry.Register(desc, ExecuteSecond), std::invalid_argument);
    }

    auto desc = Constant();
    (desc.stack.*member) = {0, std::numeric_limits<std::size_t>::max()};
    EXPECT_THROW(registry.Register(desc, ExecuteSecond), std::invalid_argument);
    desc.operands.clear();
    (desc.stack.*member) = {0, 0};
    EXPECT_THROW(registry.Register(desc, ExecuteSecond), std::invalid_argument);
  }
  EXPECT_EQ(registry.Size(), initial_size + 1);
  EXPECT_EQ(registry.GetHandler(first), ExecuteFirst);
  EXPECT_EQ(registry.GetDescription(first).mnemonic, "CONST");
  EXPECT_EQ(registry.Register(Call(), ExecuteSecond), OpId{first.value + 1});
}

TEST(OperationRegistry, AcceptsUnsignedStackCounts) {
  OperationRegistry registry;
  for (const auto kind : {OperandKind::kU8, OperandKind::kU32}) {
    OperationDesc desc{.mnemonic = "DYNAMIC_STACK",
                       .operands = {kind},
                       .stack = {.required = {1, 0}, .popped = {1, 0}, .pushed = {1, 0}}};
    const auto id = registry.Register(desc, ExecuteSecond);
    EXPECT_EQ(registry.GetDescription(id).stack, desc.stack);
  }
}

}  // namespace
}  // namespace lama::execution
