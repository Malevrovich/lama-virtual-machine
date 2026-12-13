#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace lama::bytecode_loader {

/// @brief Owns strings in file order and resolves byte offsets to NUL-terminated suffixes.
class StringTable {
 public:
  struct Entry {
    std::uint32_t byte_offset;
    std::string value;
  };

  struct Position {
    std::uint32_t index;   ///< Zero-based index in this module.
    std::uint32_t offset;  ///< Byte offset in the entry, up to and including the terminating NUL.
  };

  /// @brief Takes ownership of a string without embedded NULs. May invalidate previously returned pointers.
  void Append(std::string value);

  /// @brief Returns a string or suffix, including an empty suffix at a terminator, or nullptr for an invalid offset.
  const char* Find(std::uint32_t byte_offset) const noexcept;

  /// @brief Like @ref lama::bytecode_loader::StringTable::Find but throws @ref lama::diagnostics::Error on failure.
  const char* Get(std::uint32_t byte_offset) const;

  /// @brief Resolves a section offset to an entry index and a byte offset within that entry.
  Position Locate(std::uint32_t byte_offset) const;

  /// @brief Number of entries, including empty strings.
  std::size_t Size() const noexcept { return entries_.size(); }

  /// @brief Size of the encoded section, including one terminating NUL per string.
  std::size_t ByteSize() const noexcept;

  /// @brief Transfers the entries in file order and leaves the table empty.
  std::vector<Entry> TakeEntries() noexcept { return std::exchange(entries_, {}); }

 private:
  std::optional<Position> TryLocate(std::uint32_t byte_offset) const noexcept;
  const char* At(Position pos) const noexcept { return entries_[pos.index].value.c_str() + pos.offset; }

  std::vector<Entry> entries_;
};

}  // namespace lama::bytecode_loader
