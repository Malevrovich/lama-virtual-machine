#include "execution/operations/core_operations.hpp"

#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

static_assert(core::Begin::id == OpId{0});
static_assert(core::Const::id.value < core::kOperationCount);
static_assert(core::End::id.value < core::kOperationCount);

void ExecuteDynamic(Vm&, OpId) {}

TEST(CoreOperations, InstallsFixedIdsAndAppendsDynamicOperationsInEachRegistry) {
  OperationRegistry first;
  OperationRegistry second;
  EXPECT_EQ(first.Size(), core::kOperationCount);
  EXPECT_EQ(second.Size(), core::kOperationCount);

  struct Expected {
    OpId id;
    std::string_view mnemonic;
    std::vector<OperandKind> operands;
    StackEffect stack;
  };
  const StackEffect pushes_one{.pushed = {.fixed_count = 1}};
  const Expected expected[] = {
      {core::Begin::id, "BEGIN", {OperandKind::kU32, OperandKind::kU32}, {}},
      {core::Const::id, "CONST", {OperandKind::kI32}, pushes_one},
      {core::End::id, "END", {}, {.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}}},
  };
  for (const auto& operation : expected) {
    for (const auto* registry : {&first, &second}) {
      const auto& description = registry->GetDescription(operation.id);
      EXPECT_EQ(description.mnemonic, operation.mnemonic);
      EXPECT_EQ(description.operands, operation.operands);
      EXPECT_EQ(description.stack, operation.stack);
    }
    EXPECT_EQ(first.GetHandler(operation.id), second.GetHandler(operation.id));
  }

  const auto dynamic = first.Register({.mnemonic = "DYNAMIC"}, ExecuteDynamic);
  EXPECT_EQ(dynamic.value, core::kOperationCount);
  EXPECT_EQ(first.GetHandler(dynamic), ExecuteDynamic);
  EXPECT_EQ(second.Size(), core::kOperationCount);
  EXPECT_EQ(second.Register({.mnemonic = "OTHER"}, ExecuteDynamic), dynamic);
  EXPECT_EQ(first.GetDescription(core::Const::id).mnemonic, "CONST");
}

}  // namespace
}  // namespace lama::execution
