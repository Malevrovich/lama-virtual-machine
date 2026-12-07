#include "code/code/source_map.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace lama::execution {

diagnostics::ModuleLocation ToDiagnosticLocation(const SourcePosition& source) {
  return {source.module, source.line, source.byte_offset};
}

void SourceMap::AddInstruction(std::uint32_t instruction_offset, std::optional<SourcePosition> source) {
  positions_.push_back({instruction_offset, std::move(source)});
}

void SourceMap::SetEntryLine(std::optional<std::uint32_t> line) {
  if (positions_.empty() || !positions_.front().source) {
    throw std::logic_error("function entry has no source position");
  }
  positions_.front().source->line = line;
}

std::optional<SourcePosition> SourceMap::GetSourcePositionBefore(std::uint32_t cursor_offset) const {
  const auto next = std::lower_bound(
      positions_.begin(), positions_.end(), cursor_offset,
      [](const Position& position, std::uint32_t offset) noexcept { return position.byte_offset < offset; });
  if (next != positions_.begin()) return std::prev(next)->source;
  if (next != positions_.end() && next->byte_offset == cursor_offset) return next->source;
  throw std::out_of_range("no instruction before body cursor " + std::to_string(cursor_offset));
}

}  // namespace lama::execution
