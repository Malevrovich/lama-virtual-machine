#include "verifiers/closure_verifier.hpp"

#include "code/instructions/instruction_traversal.hpp"
#include "code/operations/core/closures.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/storage/capture_plan_pool.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

void FunctionVerifier::ClosureVerifier::Visit(const InstructionView& instruction) {
  switch (instruction.operation.Value()) {
    case core::Begin::id.Value(): {
      const auto [arguments, locals] = core::Begin::operands.Read(instruction.operands);
      return slots.Begin(arguments, locals);
    }
    case core::BeginClosure::id.Value(): {
      const auto [arguments, locals, captures] = core::BeginClosure::operands.Read(instruction.operands);
      return slots.Begin(arguments, locals, captures);
    }
    case core::Closure::id.Value(): {
      const auto [id, plan] = core::Closure::operands.Read(instruction.operands);
      return CheckClosure(id, plan);
    }
  }
}

void FunctionVerifier::ClosureVerifier::CheckClosure(FunctionId id, CapturePlanId plan) const {
  const auto target = verifier.RequireTarget(id);
  const auto sources = verifier.context_.capture_plans.Get(plan);
  const auto expected = target.signature.CaptureCount();
  if (sources.size() != expected) {
    throw diagnostics::Error("CLOSURE for {} has the wrong capture count (expected {}, got {})",
                             verifier.DescribeTarget(id, target), expected, sources.size());
  }

  const auto capacity = verifier.context_.closure_buffer_capacity;
  if (sources.size() >= capacity) {
    throw diagnostics::Error("CLOSURE needs {} captures plus a function ID (buffer capacity {} words)", sources.size(),
                             capacity);
  }

  for (const auto& source : sources) CheckSource(source);
}

void FunctionVerifier::ClosureVerifier::CheckSource(CaptureSource source) const {
  switch (source.kind) {
    case CaptureSource::Kind::kFrame:
      return slots.CheckFrame(source.index);
    case CaptureSource::Kind::kGlobal:
      return slots.CheckGlobal(source.index);
    case CaptureSource::Kind::kNativeGlobal:
      return slots.CheckNativeGlobal(NativeGlobalId{source.index});
    case CaptureSource::Kind::kCapture:
      return slots.CheckCapture(source.index);
  }
  throw diagnostics::Error("unknown capture source kind");
}

}  // namespace lama::code::detail
