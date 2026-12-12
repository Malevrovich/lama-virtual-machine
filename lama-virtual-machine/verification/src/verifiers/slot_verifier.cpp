#include "verifiers/slot_verifier.hpp"

#include <cstdint>
#include <format>

#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/operations/core/variables.hpp"
#include "diagnostics/program_error.hpp"

namespace lama::code::detail {

void SlotVerifier::Visit(const InstructionView& instruction) {
  switch (instruction.operation.Value()) {
    case core::Begin::id.Value():
      frame_slot_count = static_cast<std::uint64_t>(ReadU32(instruction.operands, 0)) +
                         ReadU32(instruction.operands, sizeof(std::uint32_t));
      return;
    case core::LoadFrame::id.Value():
    case core::StoreFrame::id.Value(): {
      const auto slot = ReadU32(instruction.operands, 0);
      if (slot >= frame_slot_count) {
        throw diagnostics::ProgramError(std::format("frame slot offset {} is out of range", slot),
                                        diagnostics::CodeLocation{instruction.next_offset});
      }
      return;
    }
    case core::LoadGlobal::id.Value():
    case core::StoreGlobal::id.Value(): {
      const auto slot = ReadU32(instruction.operands, 0);
      if (slot >= allocated_global_count) {
        throw diagnostics::ProgramError(
            std::format("unallocated global slot {} ({} allocated)", slot, allocated_global_count),
            diagnostics::CodeLocation{instruction.next_offset});
      }
      return;
    }
  }
}

}  // namespace lama::code::detail
