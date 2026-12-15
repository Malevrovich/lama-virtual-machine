#pragma once

#include <cstddef>

#include "binary_io/bytes.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/operands.hpp"

namespace lama::code::detail {

/// @brief Visits each field of the requested type with the byte offset just past that field.
template <NativeOperand Field, typename Visitor>
void VisitOperands(const InstructionView& instruction, Visitor visit) {
  std::size_t offset = 0;
  for (const auto kind : instruction.operand_kinds) {
    const auto start = offset;
    offset += OperandSize(kind);
    if (kind == OperandKindOf<Field>()) {
      visit(binary_io::ReadNative<Field>(instruction.operands.subspan(start)), offset);
    }
  }
}

}  // namespace lama::code::detail
