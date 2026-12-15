#include "verifiers/literal_verifier.hpp"

#include <cstddef>

#include "binary_io/bytes.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/values.hpp"
#include "code/operations/operands.hpp"
#include "code/storage/literal_pool.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void LiteralVerifier::Visit(const InstructionView& instruction) const {
  std::size_t offset = 0;
  for (const auto kind : instruction.operand_kinds) {
    const auto operand = offset;
    offset += OperandSize(kind);
    if (kind != OperandKind::kLiteralId) continue;

    const auto id = binary_io::ReadNative<LiteralId>(instruction.operands.subspan(operand));
    const auto& literal = literals.Get(id);
    if (instruction.operation != core::StringSuffix::id) continue;

    const auto start = ReadU32(instruction.operands, offset);
    if (start > literal.size()) {
      throw diagnostics::Error("string offset {} is out of range for LiteralId {} (length {})", start, id.value,
                               literal.size());
    }
  }
}

}  // namespace lama::code::detail
