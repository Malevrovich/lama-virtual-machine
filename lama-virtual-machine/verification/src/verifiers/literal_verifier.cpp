#include "verifiers/literal_verifier.hpp"

#include <cstddef>

#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/values.hpp"
#include "code/storage/literal_pool.hpp"
#include "diagnostics/error.hpp"
#include "verifiers/visit_operands.hpp"

namespace lama::code::detail {

void LiteralVerifier::Visit(const InstructionView& instruction) const {
  VisitOperands<LiteralId>(instruction, [&](LiteralId id, std::size_t offset) {
    const auto& literal = literals.Get(id);
    if (instruction.operation != core::StringSuffix::id) return;

    const auto start = ReadU32(instruction.operands, offset);
    if (start > literal.size()) {
      throw diagnostics::Error("string offset {} is out of range for LiteralId {} (length {})", start, id.value,
                               literal.size());
    }
  });
}

}  // namespace lama::code::detail
