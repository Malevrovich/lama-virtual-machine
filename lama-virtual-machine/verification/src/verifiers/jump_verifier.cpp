#include "verifiers/jump_verifier.hpp"

#include <cstddef>

#include "code/functions/function_body.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/operation.hpp"
#include "code/storage/instruction_map.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void JumpVerifier::Visit(const InstructionView& instruction) const {
  std::size_t offset = 0;
  for (const auto kind : instruction.operand_kinds) {
    if (kind == OperandKind::kCodeIndex) {
      const BodyOffset target{ReadU32(instruction.operands, offset)};
      if (target == FunctionBody::kEntryOffset || !positions.Find(target)) {
        throw diagnostics::Error("invalid jump target at body offset 0x{:08x}", target.value);
      }
    }
    offset += OperandSize(kind);
  }
}

}  // namespace lama::code::detail
