#include "code/functions/function_body.hpp"

#include <algorithm>
#include <utility>

#include "binary_io/bytes.hpp"
#include "code/instructions/instruction_encoding.hpp"

namespace lama::code {

FunctionBody::FunctionBody(FunctionId owner, std::vector<std::byte> bytes, InstructionMap instruction_map,
                           std::vector<std::uint32_t> relocation_offsets) noexcept
    : owner_(owner),
      bytes_(std::move(bytes)),
      instruction_map_(std::move(instruction_map)),
      relocation_offsets_(std::move(relocation_offsets)) {}

InstructionMap FunctionBody::Place(std::span<std::byte> destination, CodeIndex entry) && noexcept {
  std::copy(bytes_.begin(), bytes_.end(), destination.begin());

  for (const auto offset : relocation_offsets_) {
    const CodeIndex target{entry.value + detail::ReadU32(bytes_, offset)};
    binary_io::WriteNative(destination.subspan(offset), target);
  }

  bytes_.clear();
  relocation_offsets_.clear();
  return std::exchange(instruction_map_, {});
}

}  // namespace lama::code
