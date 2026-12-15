#pragma once

#include <cstddef>
#include <cstdint>

#include "code/functions/arity.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks BEGIN and END boundaries in a function body.
class StructureVerifier {
 public:
  StructureVerifier(std::size_t byte_size, Arity arity) noexcept;

  void Visit(const InstructionView& instruction);
  void Finish() const;

 private:
  std::size_t byte_size_;
  Arity arity_;
  diagnostics::BodyOffset last_offset_{};
  bool ends_with_end_{};
};

}  // namespace detail
}  // namespace lama::code
