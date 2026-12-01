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

/// @brief Stable function IDs and the currently published bytecode entries of one VM.
class FunctionTable {
 public:
  /// @brief Registers an unpublished function; the optional name is used for diagnostics.
  /// @throws std::length_error If the next function number cannot fit in u32.
  FunctionId Register(std::string name = {});

  /// @brief Publishes only a complete version owned by this function, replacing its current entry.
  /// @throws std::out_of_range For an unknown function or version entry.
  /// @throws std::invalid_argument For a version owned by another function.
  /// Failure leaves the published entry unchanged. Old versions remain in the code store.
  void Publish(FunctionId function, const CodeStore& code, CodeIndex entry);

  /// @throws std::out_of_range For an unknown function.
  /// The reference may be invalidated by @ref lama::execution::FunctionTable::Register.
  const FunctionEntry& Get(FunctionId function) const;

  /// @brief Returns a registered function without checking its ID.
  const FunctionEntry& GetUnsafe(FunctionId function) const noexcept { return functions_[function.value]; }

  /// @throws std::out_of_range For an unknown function.
  /// @throws std::logic_error For a registered but unpublished function, with its ID and name.
  CodeIndex GetEntry(FunctionId function) const;

  /// @brief Returns a published function's entry without checking its ID or publication.
  CodeIndex GetEntryUnsafe(FunctionId function) const noexcept { return *GetUnsafe(function).entry_ip; }

 private:
  std::vector<FunctionEntry> functions_;
};

}  // namespace lama::execution
