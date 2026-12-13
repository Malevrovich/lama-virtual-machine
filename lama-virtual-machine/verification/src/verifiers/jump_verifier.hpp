#pragma once

namespace lama::code {

class InstructionMap;
struct InstructionView;

namespace detail {

/// @brief Checks local targets in the finalized body before relocation.
struct JumpVerifier {
  const InstructionMap& positions;

  void Visit(const InstructionView& instruction) const;
};

}  // namespace detail
}  // namespace lama::code
