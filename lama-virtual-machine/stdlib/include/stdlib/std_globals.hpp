#pragma once

#include <span>

#include "code/values/native_global.hpp"

namespace lama::stdlib {

/// @brief Runtime globals visible after explicit module imports, even without an import of Std.
std::span<const code::NativeGlobal> StdGlobals() noexcept;

}  // namespace lama::stdlib
