#pragma once

#include <cstdint>
#include <span>

#include "runtime/native_global.hpp"

namespace lama::code {

class CapturePlanPool;
class CodeStore;
class FunctionTable;
class LiteralPool;
class OperationRegistry;

/// @brief Borrows a program's code and tables with the current storage limits.
struct ProgramContext {
  CodeStore& code;
  FunctionTable& functions;
  LiteralPool& literals;
  CapturePlanPool& capture_plans;
  std::uint32_t allocated_global_count;
  std::uint32_t closure_buffer_capacity;
  std::span<const runtime::NativeGlobal> native_globals;

  /// @brief Returns the operation registry used by this code store.
  const OperationRegistry& Operations() const noexcept;
};

}  // namespace lama::code
