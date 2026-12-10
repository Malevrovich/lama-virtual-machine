#pragma once

#include "function_batch_verifier.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

struct FunctionVerifier::EofVerifier {
  const FunctionBody& body;

  void Visit(const InstructionView& instruction) const;
};

}  // namespace detail
}  // namespace lama::code
