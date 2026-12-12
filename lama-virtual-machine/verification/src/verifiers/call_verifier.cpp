#include "verifiers/call_verifier.hpp"

#include <cstdint>

#include "code/identifiers.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void FunctionVerifier::CallVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation != core::Call::id) return;

  const FunctionId target{ReadU32(instruction.operands, 0)};
  const auto argument_count = ReadU32(instruction.operands, sizeof(std::uint32_t));
  const auto signature = verifier.FindTarget(target);
  if (!signature) throw diagnostics::Error("unpublished FunctionId {}", target.value);
  if (argument_count != signature->argument_count) {
    throw diagnostics::Error("CALL to {} has the wrong argument count (expected {}, got {})",
                             verifier.DescribeTarget(target, *signature), signature->argument_count, argument_count);
  }
}

}  // namespace lama::code::detail
