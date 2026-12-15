#pragma once

#include "verifiers/slot_bounds.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks load/store slots and all @ref lama::code::NativeGlobalId operands, including those of extensions.
struct SlotVerifier {
  SlotBounds slots;

  void Visit(const InstructionView& instruction);
};

}  // namespace detail
}  // namespace lama::code
