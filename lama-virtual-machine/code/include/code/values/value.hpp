#pragma once

#include <cstdint>

#include <runtime_common.h>

#include "diagnostics/error.hpp"

namespace lama::execution {

/// @brief One Lama value word, ABI-compatible with aint in the Linux x86_64 runtime.
using Value = std::int64_t;

/// @brief Tests the integer tag. Both Lama heap references and external pointers are untagged.
constexpr bool IsInteger(Value value) noexcept;

/// @brief Encodes the low 63 bits of the integer with Lama's low-bit tag.
constexpr Value BoxInteger(Value integer) noexcept;

/// @brief Decodes a word produced by @ref lama::execution::BoxInteger.
/// @throws lama::diagnostics::Error If the value is not a tagged integer.
constexpr Value UnboxInteger(Value value);

constexpr bool IsInteger(Value value) noexcept { return UNBOXED(value) != 0; }

constexpr Value BoxInteger(Value integer) noexcept { return BOX(integer); }

constexpr Value UnboxInteger(Value value) {
  if (!IsInteger(value)) throw diagnostics::Error("Lama value is not an integer");
  return UNBOX(value);
}

}  // namespace lama::execution
