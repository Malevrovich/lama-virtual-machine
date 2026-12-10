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

namespace lama::code {

class CodeStore;
struct FunctionUpdate;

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
  std::uint32_t GetArgumentCount(FunctionId function) const;

  /// @brief Registers a native target; its signature counts Lama value arguments.
  /// @throws std::invalid_argument For a null adapter.
  /// @throws std::length_error If the table is full.
  FunctionId RegisterNative(NativeFunction function, std::string diagnostic_name = {});

  /// @brief Associates an owned display name with a registered function ID for diagnostics.
  void SetDiagnosticName(FunctionId function, std::string name);

  /// @brief Returns the qualified name, or an empty view for an unnamed function.
  std::string_view GetDiagnosticName(FunctionId function) const;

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
  friend void PublishFunctions(CodeStore& code, FunctionTable& functions, std::span<const FunctionUpdate> updates);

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
