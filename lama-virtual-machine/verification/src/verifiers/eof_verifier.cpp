#include "verifiers/eof_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/program_error.hpp"

namespace lama::code::detail {

void EofVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation == core::Eof::id) {
    throw diagnostics::ProgramError("EOF is reserved for the host continuation",
                                    diagnostics::CodeLocation{instruction.next_offset});
  }
}

}  // namespace lama::code::detail
