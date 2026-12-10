#include "verifiers/structure_verifier.hpp"

#include <cstddef>
#include <cstdint>
#include <format>

#include "code/identifiers.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"

namespace lama::code::detail {

StructureVerifier::StructureVerifier(FunctionId owner, std::size_t byte_size, std::uint32_t argument_count) noexcept
    : owner_(owner), byte_size_(byte_size), argument_count_(argument_count) {}

void StructureVerifier::Visit(const InstructionView& instruction) {
  if (instruction.offset == 0) {
    if (instruction.operation != core::Begin::id) {
      FailFunctionBodyAt(owner_, 0, "function must start with BEGIN");
    }
    const auto argument_count = ReadU32(instruction.operands, 0);
    if (argument_count != argument_count_) {
      FailFunctionBodyAt(
          owner_, 0,
          std::format("BEGIN has the wrong argument count (expected {}, got {})", argument_count_, argument_count));
    }
  } else if (instruction.operation == core::Begin::id) {
    FailFunctionBodyAt(owner_, instruction.offset, "BEGIN is only valid at entry");
  }
  last_offset_ = instruction.offset;
  ends_with_end_ = instruction.operation == core::End::id;
  if (ends_with_end_ && instruction.next_offset != byte_size_) {
    FailFunctionBodyAt(owner_, last_offset_, "END must be the final instruction");
  }
}

void StructureVerifier::Finish() const {
  if (byte_size_ == 0) FailFunctionBodyAt(owner_, 0, "empty function body");
  if (!ends_with_end_) FailFunctionBodyAt(owner_, last_offset_, "function must end with END");
}

}  // namespace lama::code::detail
