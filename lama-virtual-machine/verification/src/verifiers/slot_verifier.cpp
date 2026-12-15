#include "verifiers/slot_verifier.hpp"

#include <cstdint>

#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/operations/core/variables.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void SlotVerifier::Visit(const InstructionView& instruction) {
  switch (instruction.operation.Value()) {
    case core::Begin::id.Value(): {
      const auto [arguments, locals] = core::Begin::operands.Read(instruction.operands);
      frame_slot_count = static_cast<std::uint64_t>(arguments) + locals;
      return;
    }
    case core::LoadFrame::id.Value():
    case core::StoreFrame::id.Value(): {
      const auto slot = ReadU32(instruction.operands, 0);
      if (slot >= frame_slot_count) {
        throw diagnostics::Error("frame slot {} is out of range (frame size: {})", slot, frame_slot_count);
      }
      return;
    }
    case core::LoadGlobal::id.Value():
    case core::StoreGlobal::id.Value(): {
      const auto slot = ReadU32(instruction.operands, 0);
      if (slot >= allocated_global_count) {
        throw diagnostics::Error("unallocated global slot {} ({} allocated)", slot, allocated_global_count);
      }
      return;
    }
  }
}

}  // namespace lama::code::detail
