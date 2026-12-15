#pragma once

#include <cstddef>
#include <memory>
#include <span>

#include "runtime/native_arguments.hpp"

namespace lama::runtime {

/// @brief Untraced workspace for the ABI type, argument address and unboxed integer of each argument.
class NativeScratch {
 public:
  static constexpr std::size_t kBytesPerArgument = 3 * sizeof(Value);

  explicit NativeScratch(std::size_t capacity);

  /// @brief Borrows live slots in stack order. Their count must fit the preallocated capacity.
  NativeArguments Arguments(std::span<Value> slots) noexcept { return {slots, bytes_.get()}; }

  /// @brief Returns temporary storage valid for the current synchronous native call.
  static std::byte* Get(NativeArguments arguments) noexcept { return arguments.scratch_; }

 private:
  std::unique_ptr<std::byte[]> bytes_;
};

}  // namespace lama::runtime
