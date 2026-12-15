#pragma once

#include <string_view>

#include "code/values/value.hpp"

namespace lama::code {

/// @brief A named runtime cell. The runtime keeps the cell alive and roots its contents across GC.
struct NativeGlobal {
  std::string_view name;
  void*& cell;

  execution::Value Load() const noexcept { return reinterpret_cast<execution::Value>(cell); }
  void Store(execution::Value value) const noexcept { cell = reinterpret_cast<void*>(value); }
};

}  // namespace lama::code
