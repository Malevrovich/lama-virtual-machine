#include "verifiers/jump_verifier.hpp"

#include <cstddef>

#include "code/functions/function_body.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/storage/instruction_map.hpp"
#include "diagnostics/error.hpp"
#include "verifiers/visit_operands.hpp"

namespace lama::code::detail {

void JumpVerifier::Visit(const InstructionView& instruction) const {
  VisitOperands<CodeIndex>(instruction, [&](CodeIndex index, std::size_t) {
    const BodyOffset target{index.value};
    if (target == FunctionBody::kEntryOffset || !positions.Find(target)) {
      throw diagnostics::Error("invalid jump target at body offset 0x{:08x}", target.value);
    }
  });
}

}  // namespace lama::code::detail
