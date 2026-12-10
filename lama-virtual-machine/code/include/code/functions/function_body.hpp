#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "code/identifiers.hpp"
#include "code/storage/source_map.hpp"

namespace lama::code {

/// @brief Finalized internal bytes and source positions of one function.
class FunctionBody {
 public:
  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Instruction bytes with body-relative targets.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }
  /// @brief Finds the original position of the instruction preceding a body-relative byte offset.
  std::optional<SourcePosition> GetSourcePositionBefore(std::uint32_t offset) const;

 private:
  friend class FunctionBuilder;
  friend class CodeStore;
  friend struct FunctionCode;

  FunctionBody(FunctionId owner, std::vector<std::byte> bytes, SourceMap source_map,
               std::vector<std::uint32_t> relocation_offsets) noexcept;

  void CopyTo(std::span<std::byte> destination, CodeIndex entry) const noexcept;

  FunctionId owner_;
  std::vector<std::byte> bytes_;
  SourceMap source_map_;
  std::vector<std::uint32_t> relocation_offsets_;
};

}  // namespace lama::code
