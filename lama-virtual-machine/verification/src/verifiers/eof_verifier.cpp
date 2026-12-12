#include "verifiers/eof_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void EofVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation == core::Eof::id) {
    throw diagnostics::Error("EOF is reserved for the host continuation");
  }
}

}  // namespace lama::code::detail
