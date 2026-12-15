#pragma once

#include <cstddef>
#include <cstdint>

#include "code/functions/function_signature.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

struct InstructionView;

namespace detail {

/// @brief Checks the prologue against the registered signature and enforces function boundaries.
class StructureVerifier {
 public:
  StructureVerifier(std::size_t byte_size, FunctionSignature signature) noexcept;

  void Visit(const InstructionView& instruction);
  void Finish() const;

 private:
  void CheckSignature(std::uint32_t arguments, EntryKind entry) const;

  std::size_t byte_size_;
  FunctionSignature signature_;
  diagnostics::BodyOffset last_offset_{};
  bool ends_with_end_{};
};

}  // namespace detail
}  // namespace lama::code
