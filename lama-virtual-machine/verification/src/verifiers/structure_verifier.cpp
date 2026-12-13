#include "verifiers/structure_verifier.hpp"

#include <cstddef>
#include <cstdint>

#include "code/functions/function_body.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"

namespace lama::code::detail {

StructureVerifier::StructureVerifier(std::size_t byte_size, std::uint32_t argument_count) noexcept
    : byte_size_(byte_size), argument_count_(argument_count) {}

void StructureVerifier::Visit(const InstructionView& instruction) {
  if (instruction.Site() == FunctionBody::kEntryOffset) {
    if (instruction.operation != core::Begin::id) {
      throw diagnostics::Error("function must start with BEGIN");
    }
    const auto argument_count = ReadU32(instruction.operands, 0);
    if (argument_count != argument_count_) {
      throw diagnostics::Error("BEGIN has the wrong argument count (expected {}, got {})", argument_count_,
                               argument_count);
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
