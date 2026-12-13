#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "code/functions/function_body.hpp"
#include "code/identifiers.hpp"
#include "code/storage/instruction_map.hpp"

namespace lama::code {

class OperationRegistry;
struct FunctionUpdate;
struct ProgramContext;

/// @brief Placed executable code for one function, with its entry, size and source mapping.
///
/// The entry is absolute within the shared code array. Instruction map offsets are relative to the body.
class FunctionCode {
 public:
  FunctionId Owner() const noexcept { return owner_; }
  CodeIndex Entry() const noexcept { return entry_ip_; }
  std::uint32_t Size() const noexcept { return byte_size_; }
  const InstructionMap& Positions() const noexcept { return instruction_map_; }

  /// @brief Resolves the handler's next unread byte in (Entry(), Entry() + Size()]. Returns null outside it.
  const InstructionPosition* GetExecutingInstruction(CodeIndex cursor) const noexcept;

 private:
  friend class CodeStore;

  FunctionCode(const FunctionBody& body, CodeIndex entry);

  FunctionId owner_;
  CodeIndex entry_ip_;
  std::uint32_t byte_size_;
  InstructionMap instruction_map_;
};

/// @brief Append-only shared executable bytes, allocated to final capacity at construction.
///
/// The byte allocation never moves or grows. Appending a version neither publishes it nor
/// changes old versions. A reserved EOF precedes all function versions; it is not itself a function.
/// Only verified function bodies are placed.
class CodeStore {
 public:
  static constexpr CodeIndex kEofEntry{0};

  /// @brief Allocates the final byte capacity and writes EOF at @ref lama::code::CodeStore::kEofEntry.
  /// @throws lama::diagnostics::Error If capacity cannot fit EOF or exceeds the u32 code-index range.
  CodeStore(const OperationRegistry& registry, std::size_t capacity);

  /// @brief Looks up placed function code by its exact entry, rejecting interior and unused positions.
  /// @throws lama::diagnostics::Error For an unknown entry.
  /// The returned reference may be invalidated when new code is placed.
  const FunctionCode& GetFunctionCode(CodeIndex entry) const;

  /// @brief Finds the active version even after its function has been republished.
  const FunctionCode* FindFunctionCode(CodeIndex entry) const noexcept;

  /// @brief Initialized code bytes, including EOF; existing byte views remain valid after append.
  std::span<const std::byte> Bytes() const noexcept { return {code_.data(), size_}; }
  std::size_t Size() const noexcept { return size_; }
  std::size_t Capacity() const noexcept { return code_.size(); }
  const OperationRegistry& Operations() const noexcept { return registry_; }

 private:
  friend void PublishFunctions(ProgramContext context, std::span<const FunctionUpdate> updates);

  /// @brief Places a verified body and returns its entry index.
  CodeIndex Append(const FunctionBody& body);

  const OperationRegistry& registry_;
  std::vector<std::byte> code_;
  std::size_t size_{};
  std::vector<FunctionCode> entries_;
};

}  // namespace lama::code
