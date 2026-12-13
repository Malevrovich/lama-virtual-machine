#include "bytecode_loader/string_table.hpp"

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::bytecode_loader {

void StringTable::Append(std::string value) {
  constexpr std::size_t kMaxTableSize = std::numeric_limits<std::int32_t>::max();
  const auto offset = ByteSize();
  if (value.size() >= kMaxTableSize - offset) throw diagnostics::Error("string table exceeds the .bc format limit");
  if (value.find('\0') != std::string::npos) throw diagnostics::Error("string table entry contains NUL");

  entries_.emplace_back(static_cast<std::uint32_t>(offset), std::move(value));
}

const char* StringTable::Find(std::uint32_t byte_offset) const noexcept {
  const auto pos = TryLocate(byte_offset);
  return pos ? At(*pos) : nullptr;
}

const char* StringTable::Get(std::uint32_t byte_offset) const { return At(Locate(byte_offset)); }

StringTable::Position StringTable::Locate(std::uint32_t byte_offset) const {
  if (const auto pos = TryLocate(byte_offset)) return *pos;
  throw diagnostics::Error("invalid string offset {}", byte_offset);
}

std::optional<StringTable::Position> StringTable::TryLocate(std::uint32_t byte_offset) const noexcept {
  if (byte_offset >= ByteSize()) return std::nullopt;

  const auto next = std::ranges::upper_bound(entries_, byte_offset, {}, &Entry::byte_offset);
  const auto entry = std::prev(next);
  return Position{static_cast<std::uint32_t>(entry - entries_.begin()), byte_offset - entry->byte_offset};
}

std::size_t StringTable::ByteSize() const noexcept {
  if (entries_.empty()) return 0;
  const auto& last = entries_.back();
  return last.byte_offset + last.value.size() + 1;
}

}  // namespace lama::bytecode_loader
