#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "code/functions/function_signature.hpp"
#include "code/functions/native_function.hpp"
#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

struct FunctionUpdate;
struct ProgramContext;

struct BytecodeFunction {
  std::optional<CodeIndex> entry_ip;
};

struct FunctionEntry {
  using Target = std::variant<BytecodeFunction, runtime::NativeAdapter>;

  std::optional<FunctionSignature> signature;
  Target target;
};

/// @brief Stable function IDs and bytecode or native targets of one VM.
/// Record storage is allocated once and never grows.
///
/// To publish or replace a target, pass its registered ID and finalized body or native adapter
/// as a @ref lama::code::FunctionUpdate to @ref lama::code::PublishFunctions.
class FunctionTable {
 public:
  /// @brief Allocates space for function records.
  explicit FunctionTable(std::size_t capacity);

  /// @brief Reserves an ID. A forward reference can leave the signature unknown until definition.
  FunctionId Register(std::optional<FunctionSignature> signature);
  /// @brief Registers a plain entry with the specified argument count rule.
  FunctionId Register(Arity arity) { return Register(FunctionSignature{arity}); }

  /// @brief Defines the signature of a reserved ID. An existing signature must match.
  void SetSignature(FunctionId function, FunctionSignature signature);

  /// @brief Returns the declared signature or throws @ref lama::diagnostics::Error if unknown.
  const FunctionSignature& GetSignature(FunctionId function) const;

  /// @brief Registers a native target; its signature counts Lama value arguments.
  /// @throws lama::diagnostics::Error For a null adapter or a full table.
  FunctionId RegisterNative(NativeFunction function, std::string diagnostic_name = {});

  /// @brief Associates an owned display name with a registered function ID for diagnostics.
  void SetDiagnosticName(FunctionId function, std::string name);

  /// @brief Copies the stable name and the specified version's original entry for a diagnostic.
  diagnostics::FunctionInfo Describe(FunctionId function,
                                     const std::optional<diagnostics::SourcePosition>& entry = {}) const;

  /// @brief Returns the qualified name, or an empty view for an unnamed function.
  std::string_view GetDiagnosticName(FunctionId function) const;

  /// @brief Returns a registered function.
  /// @throws lama::diagnostics::Error For an unknown function.
  /// References remain valid after further registrations and publications.
  const FunctionEntry& Get(FunctionId function) const;

  /// @brief Returns a registered function without checking its ID.
  const FunctionEntry& GetUnsafe(FunctionId function) const noexcept { return functions_[function.value]; }

  /// @brief Returns the entry of a published bytecode function.
  /// @throws lama::diagnostics::Error For an unknown, native or unpublished function.
  CodeIndex GetEntry(FunctionId function) const;

  /// @brief Returns a published bytecode entry without checking its ID, target kind or publication.
  CodeIndex GetEntryUnsafe(FunctionId function) const noexcept;

  std::size_t Size() const noexcept { return size_; }
  std::size_t Capacity() const noexcept { return functions_.size(); }

 private:
  friend void VerifyFunctionUpdates(ProgramContext context, std::span<const FunctionUpdate> updates);
  friend void PublishFunctions(ProgramContext context, std::span<FunctionUpdate> updates);

  void Publish(FunctionId function, FunctionEntry::Target target) noexcept;
  FunctionId Add(FunctionEntry entry, std::string diagnostic_name = {});
  std::vector<FunctionEntry> functions_;
  std::vector<std::uint32_t> update_indices_;
  std::unordered_map<std::uint32_t, std::string> diagnostic_names_;
  std::size_t size_{};
};

inline CodeIndex FunctionTable::GetEntryUnsafe(FunctionId function) const noexcept {
  return *std::get_if<BytecodeFunction>(&GetUnsafe(function).target)->entry_ip;
}

}  // namespace lama::code
