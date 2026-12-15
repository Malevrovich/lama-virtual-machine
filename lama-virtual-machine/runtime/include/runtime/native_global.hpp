#pragma once

#include <string_view>

#include "runtime/value.hpp"

namespace lama::runtime {

/// @brief A named runtime cell. The runtime keeps the cell alive and roots its contents across GC.
struct NativeGlobal {
  std::string_view name;
  void*& cell;

  Value Load() const noexcept { return reinterpret_cast<Value>(cell); }
  void Store(Value value) const noexcept { cell = reinterpret_cast<void*>(value); }
};

}  // namespace lama::runtime
