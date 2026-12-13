#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "diagnostics/error.hpp"

namespace lama::code {

using diagnostics::BodyOffset;
using diagnostics::DistributionOffset;
using diagnostics::SourcePosition;

struct InstructionPosition {
  BodyOffset start;
  std::optional<SourcePosition> source;
};

/// @brief Instruction boundaries and source positions relative to the beginning of a body.
class InstructionMap {
 public:
  /// @brief Records an instruction, including synthetic instructions without an original position.
  /// @pre start advances after each emitted instruction. Empty positions share the next start.
  void AddInstruction(BodyOffset start, std::optional<SourcePosition> source);

  /// @brief Records an input instruction that emits no bytes at the current write position.
  void AddEmpty(BodyOffset start, SourcePosition source);

  /// @brief Resolves an exact input boundary, including empty positions, in a sequential translation.
  /// Returns nullopt for incomplete, mixed-module or unordered source mappings.
  std::optional<BodyOffset> Resolve(DistributionOffset target) const noexcept;

  /// @brief Returns the source at an exact instruction start, if known.
  std::optional<SourcePosition> SourceAt(BodyOffset start) const;

  /// @brief Updates the source line without changing the module or bytecode offset.
  /// @throws lama::diagnostics::Error If the instruction or its source is missing.
  void SetLine(BodyOffset start, std::optional<std::uint32_t> line);

  /// @brief Finds an exact instruction start. A synthetic instruction has an empty source.
  const InstructionPosition* Find(BodyOffset start) const noexcept;
  /// @brief Last instruction starting strictly before a checked next-byte cursor.
  const InstructionPosition* Before(BodyOffset cursor) const noexcept;

 private:
  std::optional<std::size_t> FindIndex(BodyOffset start) const noexcept;
  void Append(BodyOffset start, std::optional<SourcePosition> source);
  std::span<const InstructionPosition> Complete() const noexcept { return {positions_.data(), complete_size_}; }

  std::vector<InstructionPosition> positions_;
  std::size_t complete_size_{};
  bool sequential_{true};
};

}  // namespace lama::code
