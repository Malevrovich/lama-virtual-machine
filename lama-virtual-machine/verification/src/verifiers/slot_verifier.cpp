#include "verifiers/slot_verifier.hpp"

#include <cstddef>

#include "code/instructions/instruction_encoding.hpp"
#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/closures.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/operations/core/variables.hpp"
#include "verifiers/visit_operands.hpp"

namespace lama::code::detail {

void SlotVerifier::Visit(const InstructionView& instruction) {
  VisitOperands<NativeGlobalId>(instruction, [&](NativeGlobalId id, std::size_t) { slots.CheckNativeGlobal(id); });

  switch (instruction.operation.Value()) {
    case core::Begin::id.Value(): {
      const auto [arguments, locals] = core::Begin::operands.Read(instruction.operands);
      return slots.Begin(arguments, locals);
    }
    case core::BeginClosure::id.Value(): {
      const auto [arguments, locals, captures] = core::BeginClosure::operands.Read(instruction.operands);
      return slots.Begin(arguments, locals, captures);
    }
    case core::LoadFrame::id.Value():
    case core::StoreFrame::id.Value():
      return slots.CheckFrame(ReadU32(instruction.operands, 0));
    case core::LoadGlobal::id.Value():
    case core::StoreGlobal::id.Value():
      return slots.CheckGlobal(ReadU32(instruction.operands, 0));
    case core::LoadCapture::id.Value():
    case core::StoreCapture::id.Value():
      return slots.CheckCapture(ReadU32(instruction.operands, 0));
  }
}

}  // namespace lama::code::detail
