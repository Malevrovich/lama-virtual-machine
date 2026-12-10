#include "verifiers/eof_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"

namespace lama::code::detail {

void FunctionVerifier::EofVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation == core::Eof::id) {
    FailAt(body, instruction.next_offset, "EOF is reserved for the host continuation");
  }
}

}  // namespace lama::code::detail
