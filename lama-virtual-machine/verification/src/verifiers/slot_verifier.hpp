#pragma once

#include <cstdint>

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks whether variable instructions address slots in the frame or allocated globals.
struct SlotVerifier {
  std::uint32_t allocated_global_count;
  std::uint64_t frame_slot_count{};

  void Visit(const InstructionView& instruction);
};

}  // namespace detail
}  // namespace lama::code
