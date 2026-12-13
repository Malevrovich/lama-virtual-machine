#include "code/functions/function_body.hpp"

#include <algorithm>
#include <utility>

#include "code/instructions/instruction_encoding.hpp"

namespace lama::code {

FunctionBody::FunctionBody(FunctionId owner, std::vector<std::byte> bytes, InstructionMap instruction_map,
                           std::vector<std::uint32_t> relocation_offsets) noexcept
    : owner_(owner),
      bytes_(std::move(bytes)),
      instruction_map_(std::move(instruction_map)),
      relocation_offsets_(std::move(relocation_offsets)) {}

void FunctionBody::CopyTo(std::span<std::byte> destination, CodeIndex entry) const noexcept {
  std::copy(bytes_.begin(), bytes_.end(), destination.begin());

  for (const auto offset : relocation_offsets_) {
    auto cursor = static_cast<std::size_t>(offset);
    const auto target = entry.value + detail::ReadU32(bytes_, offset);
    detail::WriteUnsigned(destination, cursor, target, 4);
  }
}

}  // namespace lama::code
