#include "verifiers/structure_verifier.hpp"

#include <cstddef>
#include <cstdint>

#include "code/functions/function_body.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/closures.hpp"
#include "code/operations/core/control_flow.hpp"

namespace lama::code::detail {

StructureVerifier::StructureVerifier(std::size_t byte_size, FunctionSignature signature) noexcept
    : byte_size_(byte_size), signature_(signature) {}

void StructureVerifier::CheckSignature(std::uint32_t arguments, EntryKind entry) const {
  if (Arity::Exact(arguments) != signature_.arity) {
    throw diagnostics::Error("BEGIN declares fixed arity {}, registered arity is {}", arguments,
                             signature_.arity.Describe());
  }
  if (entry != signature_.entry) throw diagnostics::Error("function prologue changes entry kind or capture count");
}

void StructureVerifier::Visit(const InstructionView& instruction) {
  if (instruction.Site() == FunctionBody::kEntryOffset) {
    if (instruction.operation == core::Begin::id) {
      const auto [arguments, locals] = core::Begin::operands.Read(instruction.operands);
      CheckSignature(arguments, PlainEntry{});
    } else if (instruction.operation == core::BeginClosure::id) {
      const auto [arguments, locals, captures] = core::BeginClosure::operands.Read(instruction.operands);
      CheckSignature(arguments, ClosureEntry{captures});
    } else {
      throw diagnostics::Error("function must start with BEGIN or BEGIN_CLOSURE");
    }
  } else if (instruction.operation == core::Begin::id || instruction.operation == core::BeginClosure::id) {
    throw diagnostics::Error("function prologue is only valid at entry");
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
