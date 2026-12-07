#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "diagnostics/program_error.hpp"

namespace lama::execution {

/// @brief Original distribution-bytecode position, retained when code moves between functions.
struct SourcePosition {
  std::string module;
  std::uint32_t byte_offset{};
  std::optional<std::uint32_t> line;
  bool operator==(const SourcePosition&) const = default;
};

/// @brief Uses the original bytecode position as the location of a diagnostic.
diagnostics::ModuleLocation ToDiagnosticLocation(const SourcePosition& source);

/// @brief Instruction boundaries and source positions relative to the beginning of a body.
class SourceMap {
 public:
  /// @brief Records an instruction, including synthetic instructions without an original position.
  /// @pre instruction_offset is greater than every previously recorded instruction offset.
  void AddInstruction(std::uint32_t instruction_offset, std::optional<SourcePosition> source);

  /// @brief Sets the line of the entry instruction, keeping its module and byte offset.
  /// @throws std::logic_error If the entry instruction has no source position.
  void SetEntryLine(std::optional<std::uint32_t> line);

  /// @brief Maps a raw next-byte cursor to the nearest preceding instruction's source position.
  /// At the first instruction's start, returns that instruction's source position.
  /// @throws std::out_of_range If the cursor precedes the first instruction or the map is empty.
  /// The caller checks the body's upper bound.
  std::optional<SourcePosition> GetSourcePositionBefore(std::uint32_t cursor_offset) const;

 private:
  struct Position {
    std::uint32_t byte_offset;
    std::optional<SourcePosition> source;
  };

  std::vector<Position> positions_;
};

}  // namespace lama::execution
