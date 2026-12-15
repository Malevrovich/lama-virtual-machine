#include "verifiers/call_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void FunctionVerifier::CallVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation != core::Call::id) return;

  const auto [id, count] = core::Call::operands.Read(instruction.operands);
  const auto target = verifier.RequireTarget(id);
  if (!target.signature.AllowsDirectCall()) {
    throw diagnostics::Error("CALL to {} requires a closure", verifier.DescribeTarget(id, target));
  }
  if (!target.signature.arity.Accepts(count)) {
    throw diagnostics::Error("CALL to {} has the wrong argument count (expected {}, got {})",
                             verifier.DescribeTarget(id, target), target.signature.arity.Describe(), count);
  }
}

}  // namespace lama::code::detail
