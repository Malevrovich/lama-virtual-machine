#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lama::bytecode_loader {

/// @brief Owns strings in file order and maps byte offsets to string suffixes.
class StringTable {
 public:
  struct Entry {
    std::uint32_t byte_offset{};  ///< From the start of the file's string table.
    std::string value;            ///< Excludes the terminating NUL.
  };

  /**
   * @pre `value` contains no NUL bytes, including a trailing terminator. An empty string is valid.
   * @throws std::length_error If the table would exceed INT32_MAX bytes including terminators.
   */
  void Append(std::string value);

  /**
   * @brief Looks up a NUL-terminated suffix in the string table.
   * @param byte_offset Byte position relative to the start of the table.
   * @return A view of the suffix, empty at a terminator, or std::nullopt for
   *         an out-of-range offset. Calling @ref lama::bytecode_loader::StringTable::Append may invalidate the view.
   */
  [[nodiscard]] std::optional<std::string_view> Find(std::uint32_t byte_offset) const;

  [[nodiscard]] const std::vector<Entry>& Entries() const;

 private:
  std::vector<Entry> entries_;
};

}  // namespace lama::bytecode_loader
