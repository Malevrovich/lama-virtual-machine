#include "verifiers/call_verifier.hpp"

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>

#include "code/identifiers.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "diagnostics/program_error.hpp"

namespace lama::code::detail {

void FunctionVerifier::CallVerifier::Visit(const InstructionView& instruction) const {
  if (instruction.operation != core::Call::id) return;

  const FunctionId target{ReadU32(instruction.operands, 0)};
  const auto argument_count = ReadU32(instruction.operands, sizeof(std::uint32_t));
  const auto signature = RequireTarget(target, instruction.next_offset);
  if (argument_count != signature.argument_count) {
    throw diagnostics::ProgramError(
        std::format("CALL to {} has the wrong argument count (expected {}, got {})",
                    verifier.DescribeTarget(target, signature), signature.argument_count, argument_count),
        diagnostics::CodeLocation{instruction.next_offset});
  }
}

FunctionVerifier::Signature FunctionVerifier::CallVerifier::RequireTarget(FunctionId target, std::size_t offset) const {
  try {
    if (const auto signature = verifier.FindTarget(target)) return *signature;
  } catch (const std::logic_error& error) {
    throw diagnostics::ProgramError(error.what(), diagnostics::CodeLocation{offset});
  }
  throw diagnostics::ProgramError(std::format("unpublished FunctionId {}", target.value),
                                  diagnostics::CodeLocation{offset});
}

}  // namespace lama::code::detail
