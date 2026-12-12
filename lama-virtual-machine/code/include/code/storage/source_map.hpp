#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

using diagnostics::BodyOffset;
using diagnostics::SourcePosition;

struct InstructionPosition {
  BodyOffset start;
  std::optional<SourcePosition> source;
};

/// @brief Instruction boundaries and source positions relative to the beginning of a body.
class SourceMap {
 public:
  /// @brief Records an instruction, including synthetic instructions without an original position.
  /// @pre start is greater than every previously recorded instruction offset.
  void AddInstruction(BodyOffset start, OpId operation, std::optional<SourcePosition> source);

  /// @brief Sets the line of the entry instruction, keeping its module and byte offset.
  /// @throws lama::diagnostics::Error If the entry instruction has no source position.
  void SetEntryLine(std::optional<std::uint32_t> line);

  /// @brief Finds an exact instruction start. A synthetic instruction has an empty source.
  const InstructionPosition* Find(BodyOffset start) const noexcept;
  /// @brief Last instruction starting strictly before a checked next-byte cursor.
  const InstructionPosition* Before(std::size_t cursor) const noexcept;

  /// @brief Original BEGIN position if recorded, independent of the failing instruction.
  std::optional<SourcePosition> Entry() const;

 private:
  std::vector<InstructionPosition> positions_;
  bool starts_with_begin_{};
};

}  // namespace lama::code
