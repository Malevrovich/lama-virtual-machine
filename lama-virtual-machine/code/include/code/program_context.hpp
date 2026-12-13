#pragma once

#include <cstdint>

namespace lama::code {

class CodeStore;
class FunctionTable;
class LiteralPool;
class OperationRegistry;

/// @brief Borrows a program's code, functions and literals with its current allocated global count.
struct ProgramContext {
  CodeStore& code;
  FunctionTable& functions;
  LiteralPool& literals;
  std::uint32_t allocated_global_count;

  /// @brief Returns the operation registry used by this code store.
  const OperationRegistry& Operations() const noexcept;
};

}  // namespace lama::code
