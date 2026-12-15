#pragma once

#include <cstddef>
#include <span>

#include "code/functions/arity.hpp"
#include "code/values/value.hpp"

namespace lama::execution {

namespace detail {
struct NativeScratch;
}

/// @brief Live argument slots in source order, backed by the downward-growing value stack.
/// Re-read a slot after a possible GC. Use @ref lama::execution::ScopedRoot for a local copy.
class NativeArguments {
 public:
  std::size_t Size() const noexcept { return slots_.size(); }
  Value& operator[](std::size_t index) const noexcept { return slots_[slots_.size() - 1 - index]; }

 private:
  friend class Vm;
  friend struct detail::NativeScratch;

  NativeArguments(std::span<Value> slots, std::byte* scratch) noexcept : slots_(slots), scratch_(scratch) {}

  std::span<Value> slots_;
  std::byte* scratch_;
};

}  // namespace lama::execution

namespace lama::code {

/// @brief Synchronous adapter returning one Lama value.
/// Arguments remain rooted until return. Adapters use Lama's runtime for heap objects.
/// Closures returned or stored by the adapter must originate in the calling VM.
/// Preserve each closure's function ID and capture count, including when copying it.
using NativeAdapter = execution::Value (*)(execution::NativeArguments);

struct NativeFunction {
  Arity arity;
  NativeAdapter adapter;
};

}  // namespace lama::code
