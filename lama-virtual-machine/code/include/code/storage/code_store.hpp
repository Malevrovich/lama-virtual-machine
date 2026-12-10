#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "code/functions/function_body.hpp"
#include "code/identifiers.hpp"
#include "code/storage/source_map.hpp"

namespace lama::code {

class OperationRegistry;
class FunctionTable;
struct FunctionUpdate;

/// @brief Placed executable code for one function, with its entry, size and source mapping.
///
/// entry_ip is absolute within the shared code array; the source map retains body-relative offsets.
struct FunctionCode {
  FunctionId owner;
  CodeIndex entry_ip;
  std::uint32_t byte_size{};

 private:
  friend class CodeStore;

  FunctionCode(const FunctionBody& body, CodeIndex entry);

  SourceMap source_map_;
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
  /// @throws std::length_error If capacity cannot fit EOF or exceeds the u32 code-index range.
  CodeStore(const OperationRegistry& registry, std::size_t capacity);

  /// @brief Looks up placed function code by its exact entry, rejecting interior and unused positions.
  /// @throws std::out_of_range For an unknown entry.
  /// The returned reference may be invalidated when new code is placed.
  const FunctionCode& GetFunctionCode(CodeIndex entry) const;

  /// @brief Resolves a raw execution cursor to the nearest preceding instruction's source position.
  /// @throws std::out_of_range For an unknown entry or a cursor outside [entry, entry + byte_size].
  /// At entry, uses the first instruction. At a later instruction's start, uses the preceding one.
  /// The end cursor belongs to this version even if another version starts at that same index.
  std::optional<SourcePosition> GetSourcePositionBefore(CodeIndex entry, CodeIndex cursor) const;

  /// @brief Initialized code bytes, including EOF; existing byte views remain valid after append.
  std::span<const std::byte> Bytes() const noexcept { return {code_.data(), size_}; }
  std::size_t Size() const noexcept { return size_; }
  std::size_t Capacity() const noexcept { return code_.size(); }
  const OperationRegistry& Operations() const noexcept { return registry_; }

 private:
  friend void PublishFunctions(CodeStore& code, FunctionTable& functions, std::span<const FunctionUpdate> updates);

  /// @brief Places a verified body and returns its entry index.
  CodeIndex Append(const FunctionBody& body);

  const OperationRegistry& registry_;
  std::vector<std::byte> code_;
  std::size_t size_{};
  std::vector<FunctionCode> entries_;
};

}  // namespace lama::code
