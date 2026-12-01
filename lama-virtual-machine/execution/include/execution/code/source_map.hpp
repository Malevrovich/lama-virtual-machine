#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace lama::execution {

/// @brief Original distribution-bytecode position, retained when code moves between functions.
struct SourcePosition {
  std::string module;
  std::uint32_t byte_offset{};
  std::optional<std::uint32_t> line;
  bool operator==(const SourcePosition&) const = default;
};

/// @brief Instruction boundaries and source positions relative to the beginning of a body.
class SourceMap {
 public:
  /// @brief Records an instruction, including synthetic instructions without an original position.
  /// @pre instruction_offset is greater than every previously recorded instruction offset.
  void AddInstruction(std::uint32_t instruction_offset, std::optional<SourcePosition> source);

  bool IsInstructionStart(std::uint32_t instruction_offset) const noexcept;

  /**
   * @brief Maps an exact instruction start to its original distribution-bytecode position.
   * @returns An owned @ref lama::execution::SourcePosition, or nullopt for a synthetic instruction.
   * @throws std::out_of_range If instruction_offset is not a recorded instruction start.
   */
  std::optional<SourcePosition> GetSourcePosition(std::uint32_t instruction_offset) const;

 private:
  struct Position {
    std::uint32_t byte_offset;
    std::optional<SourcePosition> source;
  };

  const Position* FindPosition(std::uint32_t instruction_offset) const noexcept;

  std::vector<Position> positions_;
};

}  // namespace lama::execution
