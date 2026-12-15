#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "code/identifiers.hpp"
#include "code/storage/instruction_map.hpp"

namespace lama::code {

/// @brief Finalized internal bytes and source positions of one function.
class FunctionBody {
 public:
  /// @brief Entry relative to this body, independent of placement and verification.
  static constexpr BodyOffset kEntryOffset{0};

  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Instruction bytes with body-relative targets.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }
  const InstructionMap& Positions() const noexcept { return instruction_map_; }

 private:
  friend class FunctionBuilder;
  friend class FunctionCode;

  FunctionBody(FunctionId owner, std::vector<std::byte> bytes, InstructionMap instruction_map,
               std::vector<std::uint32_t> relocation_offsets) noexcept;

  InstructionMap Place(std::span<std::byte> destination, CodeIndex entry) && noexcept;

  FunctionId owner_;
  std::vector<std::byte> bytes_;
  InstructionMap instruction_map_;
  std::vector<std::uint32_t> relocation_offsets_;
};

}  // namespace lama::code
