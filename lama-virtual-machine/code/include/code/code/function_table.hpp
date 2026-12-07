#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "code/code/code_store.hpp"
#include "code/code/native_function.hpp"
#include "code/identifiers.hpp"

namespace lama::execution {

struct BytecodeFunction {
  std::optional<CodeIndex> entry_ip;
};

struct FunctionEntry {
  std::variant<BytecodeFunction, NativeFunction> target;
};

/// @brief Stable function IDs and bytecode or native targets of one VM.
/// Record storage is allocated once and never grows.
class FunctionTable {
 public:
  /// @brief Allocates capacity function records and verification marks without registering functions.
  /// @throws std::length_error If capacity exceeds the u32 function-count range.
  explicit FunctionTable(std::size_t capacity);

  /// @brief Registers an unpublished bytecode function.
  /// @throws std::length_error If the table is full.
  FunctionId Register();

  /// @brief Registers a native target; its signature counts Lama value arguments.
  /// @throws std::invalid_argument For a null adapter.
  /// @throws std::length_error If the table is full.
  FunctionId RegisterNative(NativeFunction function, std::string diagnostic_name = {});

  /// @brief Associates an owned display name with a registered function ID for diagnostics.
  void SetDiagnosticName(FunctionId function, std::string name);

  /// @brief Returns the qualified name, or an empty view for an unnamed function.
  std::string_view GetDiagnosticName(FunctionId function) const;

  /// @brief Publishes a bytecode target, reanalyzing it only if the function was already verified.
  /// @throws std::out_of_range For an unknown function or version entry.
  /// @throws std::invalid_argument For a different owner or changed arity of a verified function.
  /// A failed analysis leaves the new target installed and clears verification marks.
  /// Analysis errors must escape an active RunModule; repair and reverify before restarting execution.
  void Publish(FunctionId function, const CodeStore& code, CodeIndex entry);

  /// @brief Publishes a native target with the same verification rules as the bytecode overload.
  /// @throws std::invalid_argument For a null adapter or changed arity of a verified function.
  void Publish(FunctionId function, const CodeStore& code, NativeFunction target);

  /// @brief Verifies calls starting at any published function, skipping already verified targets.
  /// Failure clears all marks and must escape an active RunModule.
  /// @throws std::runtime_error With the caller and source position for an invalid CALL.
  void VerifyCalls(FunctionId start, const CodeStore& code);

  /// @brief Reports whether this function's current target has passed call verification.
  /// @throws std::out_of_range For an unknown function.
  bool IsVerified(FunctionId function) const;

  /// @throws std::out_of_range For an unknown function.
  /// References remain valid after further registrations and publications.
  const FunctionEntry& Get(FunctionId function) const;

  /// @brief Returns a registered function without checking its ID.
  const FunctionEntry& GetUnsafe(FunctionId function) const noexcept { return functions_[function.value]; }

  /// @throws std::out_of_range For an unknown function.
  /// @throws std::logic_error For a native target or a registered but unpublished function.
  CodeIndex GetEntry(FunctionId function) const;

  /// @brief Returns a published bytecode entry without checking its ID, target kind or publication.
  CodeIndex GetEntryUnsafe(FunctionId function) const noexcept;

  std::size_t Size() const noexcept { return size_; }
  std::size_t Capacity() const noexcept { return functions_.size(); }

 private:
  void PublishTarget(FunctionId function, const CodeStore& code, FunctionEntry target);
  FunctionId Add(FunctionEntry entry, std::string diagnostic_name = {});
  std::vector<FunctionEntry> functions_;
  std::vector<std::uint8_t> verified_;
  std::unordered_map<std::uint32_t, std::string> diagnostic_names_;
  std::size_t size_{};
};

inline CodeIndex FunctionTable::GetEntryUnsafe(FunctionId function) const noexcept {
  return *std::get_if<BytecodeFunction>(&GetUnsafe(function).target)->entry_ip;
}

}  // namespace lama::execution
