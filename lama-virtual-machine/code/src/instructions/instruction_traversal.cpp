#include "code/instructions/instruction_traversal.hpp"

#include <format>
#include <stdexcept>

#include "code/instructions/instruction_encoding.hpp"

namespace lama::code::detail {

OpId ReadInstructionOpcode(std::span<const std::byte> body, const OperationRegistry& operations, FunctionId owner,
                           std::size_t& next_offset) {
  const auto offset = next_offset;
  try {
    return ReadOpcode(body, next_offset, operations);
  } catch (const std::out_of_range& error) {
    FailFunctionBodyAt(owner, offset, error.what());
  }
}

void FailFunctionBodyAt(FunctionId owner, std::size_t offset, std::string_view reason) {
  throw std::invalid_argument(std::format("FunctionId {} at body offset {}: {}", owner.value, offset, reason));
}

}  // namespace lama::code::detail
