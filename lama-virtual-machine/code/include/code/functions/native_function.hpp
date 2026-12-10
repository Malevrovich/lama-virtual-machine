#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "code/values/value.hpp"

namespace lama::execution {

/// @brief Live argument slots in source order, backed by the downward-growing value stack.
/// Re-read a slot after an allocation that may move Lama objects; copied pointers are not roots.
class NativeArguments {
 public:
  explicit NativeArguments(std::span<Value> slots) noexcept : slots_(slots) {}

  std::size_t Size() const noexcept { return slots_.size(); }
  Value& operator[](std::size_t index) const noexcept { return slots_[slots_.size() - 1 - index]; }

 private:
  std::span<Value> slots_;
};

}  // namespace lama::execution

namespace lama::code {

/// @brief Synchronous adapter returning one Lama value, with a fixed number of Lama arguments.
/// Arguments remain rooted until return; adapters use Lama's runtime for heap objects.
struct NativeFunction {
  std::uint32_t argument_count;
  execution::Value (*adapter)(execution::NativeArguments);
};

}  // namespace lama::code
