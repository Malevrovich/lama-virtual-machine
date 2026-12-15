#pragma once

#include "code/identifiers.hpp"
#include "function_batch_verifier.hpp"
#include "verifiers/slot_bounds.hpp"

namespace lama::code {

struct CaptureSource;
struct InstructionView;

namespace detail {

/// @brief Checks the capture count against the target and the sources against the creator.
struct FunctionVerifier::ClosureVerifier {
  const FunctionVerifier& verifier;
  SlotBounds slots;

  void Visit(const InstructionView& instruction);

 private:
  void CheckClosure(FunctionId id, CapturePlanId plan) const;
  void CheckSource(CaptureSource source) const;
};

}  // namespace detail
}  // namespace lama::code
