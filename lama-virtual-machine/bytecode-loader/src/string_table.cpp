#include "bytecode_loader/string_table.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::bytecode_loader {

void StringTable::Append(std::string value) {
  std::size_t offset = 0;
  if (!entries_.empty()) {
    const auto& last = entries_.back();
    offset = last.byte_offset + last.value.size() + 1;
  }

  constexpr std::size_t kMaxTableSize = std::numeric_limits<std::int32_t>::max();
  // The remaining space must also fit the terminating NUL.
  if (value.size() >= kMaxTableSize - offset) {
    throw diagnostics::Error("string table exceeds the .bc format limit");
  }
  entries_.push_back({static_cast<std::uint32_t>(offset), std::move(value)});
}

std::optional<std::string_view> StringTable::Find(std::uint32_t byte_offset) const {
  const auto next = std::ranges::upper_bound(entries_, byte_offset, {}, &Entry::byte_offset);
  if (next == entries_.begin()) {
    return std::nullopt;
  }

  const auto& entry = *std::prev(next);
  const auto start = byte_offset - entry.byte_offset;
  if (start > entry.value.size()) {
    return std::nullopt;
  }

  return std::string_view(entry.value).substr(start);
}

const std::vector<StringTable::Entry>& StringTable::Entries() const { return entries_; }

}  // namespace lama::bytecode_loader
