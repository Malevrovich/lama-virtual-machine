#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "execution/code/function_body.hpp"
#include "execution/identifiers.hpp"

namespace lama::execution {

/**
 * @brief Placed executable code for one function, with its entry, size and source mapping.
 *
 * Source positions are queried via @ref lama::execution::CodeStore::GetSourcePosition.
 * Owner and entry_ip provide a diagnostic location even without distribution bytecode.
 * entry_ip is absolute within the shared code array; the source map retains body-relative offsets.
 */
struct FunctionCode {
  FunctionId owner;
  CodeIndex entry_ip;
  std::uint32_t byte_size{};

 private:
  friend class CodeStore;

  FunctionCode(const FunctionBody& body, CodeIndex entry);

  SourceMap source_map_;
};

/**
 * @brief Append-only shared executable bytes, allocated to final capacity at construction.
 *
 * The byte allocation never moves or grows. Appending a version neither publishes it nor
 * changes old versions. A store belongs to one VM and uses that VM's operation IDs.
 */
class CodeStore {
 public:
  /// @throws std::length_error If capacity exceeds the u32 code-index range.
  explicit CodeStore(std::size_t capacity);

  /**
   * @brief Places a finalized body and rebases its targets to absolute code indices.
   * @throws std::invalid_argument For an empty body.
   * @throws std::logic_error If the body has not been finalized since its last emitted instruction.
   * @throws std::length_error If the whole version does not fit.
   * Failure leaves the visible bytes and version metadata unchanged.
   * Every referenced label must target an instruction within this body. Four-byte target
   * placeholders become absolute @ref lama::execution::CodeIndex values in the shared array.
   */
  CodeIndex Append(const FunctionBody& body);

  /**
   * @brief Looks up placed function code by its exact entry, rejecting interior and unused positions.
   * @throws std::out_of_range For an unknown entry.
   * The returned reference may be invalidated by @ref lama::execution::CodeStore::Append.
   */
  const FunctionCode& GetFunctionCode(CodeIndex entry) const;

  /**
   * @brief Resolves a raw execution cursor to the nearest preceding instruction's source position.
   * @throws std::out_of_range For an unknown entry or a cursor outside [entry, entry + byte_size].
   * At entry, uses the first instruction. At a later instruction's start, uses the preceding one.
   * The end cursor belongs to this version even if another version starts at that same index.
   */
  std::optional<SourcePosition> GetSourcePositionBefore(CodeIndex entry, CodeIndex cursor) const;

  /**
   * @brief Maps an absolute instruction start in any placed version to distribution bytecode.
   * @returns An owned @ref lama::execution::SourcePosition, or nullopt for a synthetic instruction.
   * @throws std::out_of_range If instruction_ip is not the start of a placed instruction.
   * Old versions retain their mappings after publication of a new version or destruction
   * of the original @ref lama::execution::FunctionBody.
   */
  std::optional<SourcePosition> GetSourcePosition(CodeIndex instruction_ip) const;

  /// @brief Only initialized code bytes; existing byte views remain valid after append.
  std::span<const std::byte> Bytes() const noexcept { return {code_.data(), size_}; }
  std::size_t Size() const noexcept { return size_; }
  std::size_t Capacity() const noexcept { return code_.size(); }

 private:
  void CheckAppend(const FunctionBody& body) const;

  std::vector<std::byte> code_;
  std::size_t size_{};
  std::vector<FunctionCode> entries_;
};

}  // namespace lama::execution
