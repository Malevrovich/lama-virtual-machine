#pragma once

#include <cstdint>
#include <limits>

#include "diagnostics/error.hpp"

namespace lama::execution {

/// @brief One Lama value word, ABI-compatible with aint in the Linux x86_64 runtime.
using Value = std::int64_t;

/// @brief Whether the word contains a tagged integer rather than a heap reference.
constexpr bool IsInteger(Value value) noexcept;

/// @brief Encodes a signed 63-bit integer with Lama's low-bit tag.
/// @throws lama::diagnostics::Error If the integer does not fit in the tagged representation.
constexpr Value BoxInteger(Value integer);

/// @brief Decodes a word produced by @ref lama::execution::BoxInteger.
/// @throws lama::diagnostics::Error If the value is not a tagged integer.
constexpr Value UnboxInteger(Value value);

constexpr bool IsInteger(Value value) noexcept { return (value & 1) != 0; }

constexpr Value BoxInteger(Value integer) {
  if (integer < std::numeric_limits<Value>::min() / 2 || integer > std::numeric_limits<Value>::max() / 2) {
    throw diagnostics::Error("integer does not fit in a Lama value");
  }
  return integer * 2 + 1;
}

constexpr Value UnboxInteger(Value value) {
  if (!IsInteger(value)) throw diagnostics::Error("Lama value is not an integer");
  return value >> 1;
}

}  // namespace lama::execution
