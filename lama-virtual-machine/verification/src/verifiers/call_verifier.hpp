#pragma once

#include <cstddef>

#include "function_batch_verifier.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

struct FunctionVerifier::CallVerifier {
  const FunctionVerifier& verifier;
  const FunctionBody& caller;

  void Visit(const InstructionView& instruction) const;

 private:
  Signature RequireTarget(FunctionId target, std::size_t offset) const;
};

}  // namespace detail
}  // namespace lama::code
