#include "verifiers/slot_bounds.hpp"

#include <cstdint>

#include "diagnostics/error.hpp"

namespace lama::code::detail {

SlotBounds::SlotBounds(std::uint32_t globals) noexcept : globals_(globals) {}

void SlotBounds::Begin(std::uint32_t arguments, std::uint32_t locals, std::uint32_t captures) noexcept {
  frame_slots_ = static_cast<std::uint64_t>(arguments) + locals;
  captures_ = captures;
}

void SlotBounds::CheckFrame(std::uint32_t index) const {
  if (index >= frame_slots_)
    throw diagnostics::Error("frame slot {} is out of range (frame size: {})", index, frame_slots_);
}

void SlotBounds::CheckGlobal(std::uint32_t index) const {
  if (index >= globals_) throw diagnostics::Error("unallocated global slot {} ({} allocated)", index, globals_);
}

void SlotBounds::CheckCapture(std::uint32_t index) const {
  if (index >= captures_)
    throw diagnostics::Error("capture slot {} is out of range (capture count: {})", index, captures_);
}

}  // namespace lama::code::detail
