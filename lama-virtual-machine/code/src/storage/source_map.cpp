#include "code/storage/source_map.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <utility>

#include "code/operations/core/control_flow.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

void SourceMap::AddInstruction(BodyOffset start, OpId operation, std::optional<SourcePosition> source) {
  positions_.push_back({start, std::move(source)});
  if (positions_.size() == 1) starts_with_begin_ = start.value == 0 && operation == core::Begin::id;
}

void SourceMap::SetEntryLine(std::optional<std::uint32_t> line) {
  if (positions_.empty() || !starts_with_begin_ || !positions_.front().source) {
    throw diagnostics::Error("function entry has no source position");
  }
  positions_.front().source->line = line;
}

const InstructionPosition* SourceMap::Find(BodyOffset start) const noexcept {
  const auto it =
      std::ranges::lower_bound(positions_, start.value, {}, [](const auto& item) { return item.start.value; });
  return it != positions_.end() && it->start == start ? &*it : nullptr;
}

const InstructionPosition* SourceMap::Before(std::size_t cursor) const noexcept {
  const auto it = std::ranges::lower_bound(positions_, cursor, {}, [](const auto& item) { return item.start.value; });
  return it == positions_.begin() ? nullptr : &*std::prev(it);
}

std::optional<SourcePosition> SourceMap::Entry() const {
  if (positions_.empty() || !starts_with_begin_) return std::nullopt;
  return positions_.front().source;
}

}  // namespace lama::code
