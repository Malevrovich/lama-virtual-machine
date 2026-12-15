#include "verifiers/structure_verifier.hpp"

#include <cstddef>
#include <cstdint>

#include "code/functions/function_body.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"

namespace lama::code::detail {

StructureVerifier::StructureVerifier(std::size_t byte_size, Arity arity) noexcept
    : byte_size_(byte_size), arity_(arity) {}

void StructureVerifier::Visit(const InstructionView& instruction) {
  if (instruction.Site() == FunctionBody::kEntryOffset) {
    if (instruction.operation != core::Begin::id) {
      throw diagnostics::Error("function must start with BEGIN");
    }
    const auto [argument_count, local_count] = core::Begin::operands.Read(instruction.operands);
    if (Arity::Exact(argument_count) != arity_) {
      throw diagnostics::Error("BEGIN declares fixed arity {}, registered arity is {}", argument_count,
                               arity_.Describe());
    }
  } else if (instruction.operation == core::Begin::id) {
    throw diagnostics::Error("BEGIN is only valid at entry");
  }
  last_offset_ = instruction.Site();
  ends_with_end_ = instruction.operation == core::End::id;
  if (ends_with_end_ && instruction.next_offset != byte_size_) {
    throw diagnostics::Error("END must be the final instruction");
  }
}

void StructureVerifier::Finish() const {
  if (byte_size_ == 0) throw diagnostics::Error("empty function body");
  if (!ends_with_end_) throw diagnostics::Error("function must end with END").At(last_offset_);
}

}  // namespace lama::code::detail
