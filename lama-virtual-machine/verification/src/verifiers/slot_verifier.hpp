#pragma once

#include "verifiers/slot_bounds.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks slot operands of loads and stores in the current function.
struct SlotVerifier {
  SlotBounds slots;

  void Visit(const InstructionView& instruction);
};

}  // namespace detail
}  // namespace lama::code
