#pragma once

namespace lama::code {

class CodeStore;
class FunctionTable;
class OperationRegistry;

/// @brief Borrows a program's code and function table.
struct ProgramContext {
  CodeStore& code;
  FunctionTable& functions;

  /// @brief Returns the operation registry used by this code store.
  const OperationRegistry& Operations() const noexcept;
};

}  // namespace lama::code
