#pragma once

#include <cstddef>
#include <limits>
#include <memory>

#include "code/functions/native_function.hpp"
#include "diagnostics/error.hpp"

namespace lama::execution::detail {

/// @brief Untraced workspace for the ABI type, argument address and unboxed integer of each argument.
struct NativeScratch {
  static constexpr std::size_t kBytesPerArgument = 3 * sizeof(Value);

  static std::unique_ptr<std::byte[]> Allocate(std::size_t capacity);
  static std::byte* Get(NativeArguments arguments) noexcept { return arguments.scratch_; }
};

inline std::unique_ptr<std::byte[]> NativeScratch::Allocate(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::size_t>::max() / kBytesPerArgument) {
    throw diagnostics::Error("native argument storage size overflows");
  }
  return std::make_unique_for_overwrite<std::byte[]>(capacity * kBytesPerArgument);
}

}  // namespace lama::execution::detail
