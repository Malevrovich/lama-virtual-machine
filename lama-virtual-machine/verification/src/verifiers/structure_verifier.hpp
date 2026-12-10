#pragma once

#include <cstddef>
#include <cstdint>

#include "code/identifiers.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks BEGIN and END boundaries in a function body.
class StructureVerifier {
 public:
  StructureVerifier(FunctionId owner, std::size_t byte_size, std::uint32_t argument_count) noexcept;

  void Visit(const InstructionView& instruction);
  void Finish() const;

 private:
  FunctionId owner_;
  std::size_t byte_size_;
  std::uint32_t argument_count_;
  std::size_t last_offset_{};
  bool ends_with_end_{};
};

}  // namespace detail
}  // namespace lama::code
