#pragma once

#include <cstddef>
#include <vector>

#include "bytecode/instruction.hpp"

namespace lama::bytecode {

/**
 * @brief Immutable sequence of instructions in bytecode order.
 *
 * Accessors provide read-only access to the entries. Instruction indices
 * refer to this sequence. After inserting, removing or reordering instructions,
 * construct a new sequence with updated byte offsets and target indices.
 */
class InstructionSequence {
 public:
  struct Entry {
    std::size_t byte_offset{};  ///< From the start of the code section.
    Instruction instruction;
  };

  using const_iterator = std::vector<Entry>::const_iterator;

  InstructionSequence() = default;

  /**
   * @brief Takes ownership of the finalized instruction layout.
   * @param entries Empty, or instructions at strictly increasing offsets starting at zero, with a single final EOF.
   * @throws std::invalid_argument If the layout violates these conditions or its byte size cannot fit in std::size_t.
   */
  explicit InstructionSequence(std::vector<Entry> entries);

  /// @return Size of the code section in bytes, including EOF, or zero for an empty sequence.
  [[nodiscard]] std::size_t ByteSize() const noexcept;

  /**
   * @brief Finds an instruction by its offset from the start of the code section.
   * @return An iterator to the instruction starting at that offset, or @ref lama::bytecode::InstructionSequence::end().
   */
  [[nodiscard]] const_iterator FindByOffset(std::size_t byte_offset) const;

  /// @pre The index belongs to this sequence and is in range.
  [[nodiscard]] const Entry& operator[](InstructionIndex index) const;

  [[nodiscard]] const_iterator begin() const noexcept;
  [[nodiscard]] const_iterator end() const noexcept;

 private:
  std::vector<Entry> entries_;
};

}  // namespace lama::bytecode
