#pragma once

#include <span>

#include "runtime/native_global.hpp"

namespace lama::stdlib {

/// @brief Runtime globals visible after explicit module imports, even without an import of Std.
std::span<const runtime::NativeGlobal> StdGlobals() noexcept;

}  // namespace lama::stdlib
