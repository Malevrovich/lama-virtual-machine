#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "execution/code/function_body.hpp"
#include "execution/identifiers.hpp"

namespace lama::execution {

class OperationRegistry;

/// @brief Placed executable code for one function, with its entry, size and source mapping.
///
/// entry_ip is absolute within the shared code array; the source map retains body-relative offsets.
struct FunctionCode {
  FunctionId owner;
  CodeIndex entry_ip;
  std::uint32_t byte_size{};
  /// @brief Arity from the verified BEGIN, cached when this version is placed.
  std::uint32_t argument_count{};

 private:
  friend class CodeStore;

  FunctionCode(const FunctionBody& body, CodeIndex entry);

  SourceMap source_map_;
};

/// @brief Append-only shared executable bytes, allocated to final capacity at construction.
///
/// The byte allocation never moves or grows. Appending a version neither publishes it nor
/// changes old versions. A reserved EOF precedes all function versions; it is not itself a function.
/// Every placed version has passed @ref lama::execution::VerifyFunctionBodyStructure.
class CodeStore {
 public:
  static constexpr CodeIndex kEofEntry{0};

  /// @brief Allocates the final byte capacity and writes EOF at @ref lama::execution::CodeStore::kEofEntry.
  /// @throws std::length_error If capacity cannot fit EOF or exceeds the u32 code-index range.
  CodeStore(const OperationRegistry& registry, std::size_t capacity);

  /// @brief Verifies a finalized function, then places it and rebases its targets to absolute code indices.
  /// @throws std::invalid_argument For an empty or structurally invalid function body.
  /// @throws std::length_error If the whole version does not fit.
  /// Failure leaves the visible bytes and version metadata unchanged.
  CodeIndex Append(const FunctionBody& body);

  /// @brief Looks up placed function code by its exact entry, rejecting interior and unused positions.
  /// @throws std::out_of_range For an unknown entry.
  /// The returned reference may be invalidated by @ref lama::execution::CodeStore::Append.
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
  const OperationRegistry& registry_;
  std::vector<std::byte> code_;
  std::size_t size_{};
  std::vector<FunctionCode> entries_;
};

}  // namespace lama::execution
