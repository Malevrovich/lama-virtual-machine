#pragma once

#include <optional>
#include <string>
#include <vector>

#include "execution/code/code_store.hpp"
#include "execution/identifiers.hpp"

namespace lama::execution {

struct FunctionEntry {
  std::string name;
  std::optional<CodeIndex> entry_ip;
};

/**
 * @brief Stable function IDs and the currently published bytecode entries of one VM.
 *
 * The caller uses the same @ref lama::execution::CodeStore for publication and execution.
 * Native adapters/signatures are added with native calls, on substage 2.4.
 */
class FunctionTable {
 public:
  /// @brief Registers an unpublished function; names need not be unique.
  /// @throws std::length_error If the next function number cannot fit in u32.
  FunctionId Register(std::string name);

  /**
   * @brief Publishes only a complete version owned by this function, replacing its current entry.
   * @throws std::out_of_range For an unknown function or version entry.
   * @throws std::invalid_argument For a version owned by another function.
   * Failure leaves the published entry unchanged. Old versions remain in the code store.
   */
  void Publish(FunctionId function, const CodeStore& code, CodeIndex entry);

  /// @throws std::out_of_range For an unknown function.
  /// The reference may be invalidated by @ref lama::execution::FunctionTable::Register.
  const FunctionEntry& Get(FunctionId function) const;

  /// @throws std::out_of_range For an unknown function.
  /// @throws std::logic_error For a registered but unpublished function, with its ID and name.
  CodeIndex GetEntry(FunctionId function) const;

 private:
  std::vector<FunctionEntry> functions_;
};

}  // namespace lama::execution
