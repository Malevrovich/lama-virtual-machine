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
  using Target = std::variant<BytecodeFunction, NativeFunction>;

  std::optional<std::uint32_t> argument_count;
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

  /// @brief Reserves an unpublished function ID, optionally supplying its argument count.
  FunctionId Register(std::optional<std::uint32_t> argument_count);

  /// @brief Supplies the argument count of a reserved ID. An existing count must match.
  void SetArgumentCount(FunctionId function, std::uint32_t argument_count);

  /// @brief Gets the declared argument count of a function.
  /// @throws lama::diagnostics::Error If the function or its argument count is unknown.
  std::uint32_t GetArgumentCount(FunctionId function) const;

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
  friend void PublishFunctions(ProgramContext context, std::span<const FunctionUpdate> updates);

  void Publish(FunctionId function, FunctionEntry::Target target) noexcept;
  FunctionId Add(FunctionEntry entry, std::string diagnostic_name = {});
  std::vector<FunctionEntry> functions_;
  std::unordered_map<std::uint32_t, std::string> diagnostic_names_;
  std::size_t size_{};
};

inline CodeIndex FunctionTable::GetEntryUnsafe(FunctionId function) const noexcept {
  return *std::get_if<BytecodeFunction>(&GetUnsafe(function).target)->entry_ip;
}

}  // namespace lama::code
