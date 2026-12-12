#pragma once

#include <cstddef>
#include <cstdint>

#include "diagnostics/error.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks BEGIN and END boundaries in a function body.
class StructureVerifier {
 public:
  StructureVerifier(std::size_t byte_size, std::uint32_t argument_count) noexcept;

  void Visit(const InstructionView& instruction);
  void Finish() const;

 private:
  std::size_t byte_size_;
  std::uint32_t argument_count_;
  diagnostics::BodyOffset last_offset_{};
  bool ends_with_end_{};
};

}  // namespace detail
}  // namespace lama::code
