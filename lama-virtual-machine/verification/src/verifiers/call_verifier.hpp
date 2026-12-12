#pragma once

#include "function_batch_verifier.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

struct FunctionVerifier::CallVerifier {
  const FunctionVerifier& verifier;

  void Visit(const InstructionView& instruction) const;
};

}  // namespace detail
}  // namespace lama::code
