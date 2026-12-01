#include "execution/code/source_map.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace lama::execution {

void SourceMap::AddInstruction(std::uint32_t instruction_offset, std::optional<SourcePosition> source) {
  positions_.push_back({instruction_offset, std::move(source)});
}

bool SourceMap::IsInstructionStart(std::uint32_t instruction_offset) const noexcept {
  const auto found =
      std::lower_bound(positions_.begin(), positions_.end(), instruction_offset,
                       [](const Position& position, std::uint32_t value) { return position.byte_offset < value; });
  return found != positions_.end() && found->byte_offset == instruction_offset;
}

std::optional<SourcePosition> SourceMap::GetSourcePositionBefore(std::uint32_t cursor_offset) const {
  const auto next =
      std::lower_bound(positions_.begin(), positions_.end(), cursor_offset,
                       [](const Position& position, std::uint32_t offset) { return position.byte_offset < offset; });
  if (next != positions_.begin()) return std::prev(next)->source;
  if (next != positions_.end() && next->byte_offset == cursor_offset) return next->source;
  throw std::out_of_range("no instruction before body cursor " + std::to_string(cursor_offset));
}

}  // namespace lama::execution
