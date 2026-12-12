#pragma once

#include <cstddef>

#include "diagnostics/error.hpp"
#include "dumper/instruction_sequence.hpp"

namespace lama::dumper {

/// @brief Recover LINE and the owning entry from the decoded prefix only on failure.
inline diagnostics::Location InstructionSite(const auto& entries, std::size_t offset) {
  diagnostics::Location at{.source = diagnostics::SourcePosition{"", diagnostics::DistributionOffset{offset}}};
  for (const InstructionSequence::Entry& entry : entries) {
    if (entry.byte_offset > offset) break;
    if (entry.instruction.Is<op::Begin>() || entry.instruction.Is<op::BeginClosure>()) {
      at.function = diagnostics::FunctionInfo{.entry = diagnostics::DistributionOffset{entry.byte_offset}};
    }
    if (entry.byte_offset == offset) break;
    if (const auto* line = entry.instruction.TryAs<op::Line>()) at.source->line = line->number;
    if (entry.instruction.Is<op::End>()) {
      at.function.reset();
      at.source->line.reset();
    }
  }
  return at;
}

}  // namespace lama::dumper
