#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "code/identifiers.hpp"

namespace lama::code {

/// @brief Append-only string literals shared by all code versions in one VM.
/// The array is reserved once. IDs and references stay valid until the pool is destroyed.
class LiteralPool {
 public:
  explicit LiteralPool(std::uint32_t capacity);

  LiteralPool(const LiteralPool&) = delete;
  LiteralPool& operator=(const LiteralPool&) = delete;

  /// @brief Takes ownership of one literal, preserving insertion order and duplicates.
  /// @throws lama::diagnostics::Error If the pool is full or the value contains a NUL byte.
  LiteralId Append(std::string value);

  std::uint32_t Size() const noexcept { return static_cast<std::uint32_t>(literals_.size()); }
  std::uint32_t Capacity() const noexcept { return capacity_; }

  /// @brief Returns a literal or throws @ref lama::diagnostics::Error for an unknown ID.
  const std::string& Get(LiteralId id) const;
  /// @brief Requires an ID verified against this pool.
  const std::string& GetUnsafe(LiteralId id) const noexcept { return literals_[id.value]; }

 private:
  std::vector<std::string> literals_;
  std::uint32_t capacity_;
};

}  // namespace lama::code
