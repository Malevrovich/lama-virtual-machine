#pragma once

#include <cstddef>
#include <cstdint>

#include "code/identifiers.hpp"

namespace lama::code::detail {

/// @brief Slot ranges for one function. Each visitor reads the prologue into its own copy.
class SlotBounds {
 public:
  SlotBounds(std::uint32_t globals, std::size_t native_globals) noexcept;

  void Begin(std::uint32_t arguments, std::uint32_t locals, std::uint32_t captures = 0) noexcept;
  void CheckFrame(std::uint32_t index) const;
  void CheckGlobal(std::uint32_t index) const;
  void CheckNativeGlobal(NativeGlobalId id) const;
  void CheckCapture(std::uint32_t index) const;

 private:
  std::uint64_t frame_slots_{};
  std::uint32_t captures_{};
  std::uint32_t globals_;
  std::size_t native_globals_;
};

}  // namespace lama::code::detail
