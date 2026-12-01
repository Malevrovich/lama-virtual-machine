#pragma once

#include <span>

#include "execution/operations/operation.hpp"

namespace lama::execution::detail {

constexpr bool IsValidStackCount(std::span<const OperandKind> operands, const StackCount& count) noexcept {
  if (!count.count_operand_index) return true;
  const auto index = *count.count_operand_index;
  return index < operands.size() && (operands[index] == OperandKind::kU8 || operands[index] == OperandKind::kU32);
}

}  // namespace lama::execution::detail
