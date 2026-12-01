#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "execution/code/source_map.hpp"
#include "execution/identifiers.hpp"

namespace lama::execution {

/// @brief Finalized internal bytes and source positions of one function.
class FunctionBody {
 public:
  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Instruction bytes with body-relative targets.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }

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

}  // namespace lama::execution
