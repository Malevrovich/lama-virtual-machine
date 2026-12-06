#include "distribution_bytecode/instruction_decoder.hpp"

#include <utility>

namespace lama::distribution_bytecode {

DecodedInstruction DecodeInstruction(std::span<const std::byte> code, std::size_t byte_offset) {
  Operation operation;
  const auto next_offset = DecodeInstruction(
      code, byte_offset, [&operation]<typename Op>(Op&& decoded) { operation.emplace<Op>(std::move(decoded)); });
  return {byte_offset, next_offset, std::move(operation)};
}

}  // namespace lama::distribution_bytecode
