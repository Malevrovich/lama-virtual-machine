#include "verifiers/call_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void FunctionVerifier::CallVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation != core::Call::id) return;

  const auto [target, argument_count] = core::Call::operands.Read(instruction.operands);
  const auto signature = verifier.FindTarget(target);
  if (!signature) throw diagnostics::Error("unpublished FunctionId {}", target.value);
  if (!signature->arity.Accepts(argument_count)) {
    throw diagnostics::Error("CALL to {} has the wrong argument count (expected {}, got {})",
                             verifier.DescribeTarget(target, *signature), signature->arity.Describe(), argument_count);
  }
}

}  // namespace lama::code::detail
