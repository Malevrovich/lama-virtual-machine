#include "execution/operations/core_operations.hpp"

#include <stdexcept>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "execution/operations/operation_registry.hpp"

namespace lama::execution {
namespace {

static_assert(core::kBegin == OpId{0});
static_assert(core::kConst.value < core::kOperationCount);
static_assert(core::kEnd.value < core::kOperationCount);

void ExecuteDynamic(Vm&, OpId) {}

TEST(CoreOperations, InstallsFixedIdsAndAppendsDynamicOperationsInEachRegistry) {
  OperationRegistry first;
  OperationRegistry second;
  RegisterCoreOperations(first);
  RegisterCoreOperations(second);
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
      {core::kBegin, "BEGIN", {OperandKind::kU32, OperandKind::kU32}, {}},
      {core::kConst, "CONST", {OperandKind::kI32}, pushes_one},
      {core::kEnd, "END", {}, {.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}}},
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
  EXPECT_EQ(first.GetDescription(core::kConst).mnemonic, "CONST");
}

TEST(CoreOperations, RejectsNonemptyRegistryBeforeChangingItsEntries) {
  OperationRegistry registry;
  const auto existing = registry.Register({.mnemonic = "EXISTING"}, ExecuteDynamic);
  EXPECT_THROW(RegisterCoreOperations(registry), std::logic_error);
  EXPECT_EQ(registry.Size(), 1);
  EXPECT_EQ(registry.GetHandler(existing), ExecuteDynamic);
  EXPECT_EQ(registry.GetDescription(existing).mnemonic, "EXISTING");
}

}  // namespace
}  // namespace lama::execution
