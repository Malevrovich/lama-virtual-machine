#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace lama::bytecode_loader {

/// @brief Owns strings in file order and resolves byte offsets to NUL-terminated suffixes.
class StringTable {
 public:
  /// @brief Takes ownership of a string without embedded NULs. May invalidate previously returned pointers.
  void Append(std::string value);

  /// @brief Returns a string or suffix, including an empty suffix at a terminator, or nullptr for an invalid offset.
  const char* Find(std::uint32_t byte_offset) const noexcept;

  /// @brief Like @ref lama::bytecode_loader::StringTable::Find but throws @ref lama::diagnostics::Error on failure.
  const char* Get(std::uint32_t byte_offset) const;

  /// @brief Size of the encoded section, including one terminating NUL per string.
  std::size_t ByteSize() const noexcept;

 private:
  struct Entry {
    std::uint32_t byte_offset;
    std::string value;
  };

  std::vector<Entry> entries_;
};

}  // namespace lama::bytecode_loader
