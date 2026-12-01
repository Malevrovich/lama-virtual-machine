#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace lama::execution {

/// @brief One Lama value word, ABI-compatible with aint in the Linux x86_64 runtime.
using Value = std::int64_t;

/// @brief Whether the word contains a tagged integer rather than a heap reference.
constexpr bool IsInteger(Value value) noexcept { return (value & 1) != 0; }

/// @brief Encodes a signed 63-bit integer with Lama's low-bit tag.
/// @throws std::out_of_range If the integer does not fit in the tagged representation.
constexpr Value BoxInteger(Value integer) {
  if (integer < std::numeric_limits<Value>::min() / 2 || integer > std::numeric_limits<Value>::max() / 2) {
    throw std::out_of_range("integer does not fit in a Lama value");
  }
  return integer * 2 + 1;
}

/// @brief Decodes a word produced by @ref lama::execution::BoxInteger.
/// @throws std::invalid_argument If the value is not a tagged integer.
constexpr Value UnboxInteger(Value value) {
  if (!IsInteger(value)) throw std::invalid_argument("Lama value is not an integer");
  return value >> 1;
}

}  // namespace lama::execution
