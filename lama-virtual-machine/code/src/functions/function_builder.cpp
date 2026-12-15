#include "code/functions/function_builder.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

#include "binary_io/bytes.hpp"
#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/operation_registry.hpp"
#include "code/values/value.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

FunctionBuilder::FunctionBuilder(const OperationRegistry& registry, FunctionId owner) noexcept
    : registry_(registry), owner_(owner) {}

void FunctionBuilder::EmitEmptyAt(SourcePosition source) { instruction_map_.AddEmpty(Position(), std::move(source)); }

std::vector<std::uint32_t> FunctionBuilder::ResolveTargets() const {
  std::vector<std::uint32_t> targets;
  targets.reserve(relocations_.size());
  for (const auto& relocation : relocations_) {
    const auto target = instruction_map_.Resolve(relocation.target);
    if (!target || *target == FunctionBody::kEntryOffset) {
      throw diagnostics::Error("invalid jump target 0x{:08x}", relocation.target.value).At(relocation.instruction);
    }
    targets.push_back(static_cast<std::uint32_t>(target->value));
  }
  return targets;
}

FunctionBody FunctionBuilder::Finalize() && {
  // Placement replaces each relative offset in place with an absolute CodeIndex.
  static_assert(sizeof(CodeIndex) == sizeof(std::uint32_t));
  const auto targets = ResolveTargets();
  std::vector<std::uint32_t> relocation_offsets;
  relocation_offsets.reserve(relocations_.size());
  for (std::size_t i = 0; i < relocations_.size(); ++i) {
    const auto offset = relocations_[i].operand.value;
    relocation_offsets.push_back(static_cast<std::uint32_t>(offset));
    binary_io::WriteNative(std::span(bytes_).subspan(offset), targets[i]);
  }

  relocations_.clear();
  return FunctionBody(owner_, std::exchange(bytes_, {}), std::exchange(instruction_map_, {}),
                      std::move(relocation_offsets));
}

std::span<const OperandKind> FunctionBuilder::CheckOperation(OpId operation, std::size_t operand_count) const {
  const auto& desc = registry_.GetDescription(operation);

  if (desc.operands.size() != operand_count) {
    throw diagnostics::Error("operation {}: incompatible operand count", desc.mnemonic);
  }

  return desc.operands;
}

void FunctionBuilder::CheckTag(SexpTag tag) {
  // A hand-built tag must be a GC-safe integer that fits de_hash's ten six-bit digits.
  constexpr auto limit = std::uint64_t{1} << (10 * 6 + 1);
  const auto word = static_cast<std::uint64_t>(tag.value);
  if (!execution::IsInteger(tag.value) || word >= limit) throw diagnostics::Error("invalid S-expression tag word");
}

void FunctionBuilder::AppendInstruction(OpId operation, std::span<const OperandKind> kinds,
                                        std::span<const PreparedOperand> operands,
                                        std::optional<SourcePosition> source) {
  std::uint64_t size = detail::OpcodeSize(operation);
  for (const auto kind : kinds) size += detail::OperandSize(kind);

  if (size > std::numeric_limits<std::uint32_t>::max() - bytes_.size()) {
    throw diagnostics::Error("function body exceeds the u32 code-index range");
  }

  const auto relocation_count = relocations_.size();
  const auto instruction_offset = bytes_.size();
  try {
    bytes_.resize(instruction_offset + size);
    auto cursor = instruction_offset;
    detail::WriteOpcode(bytes_, cursor, operation);

    for (std::size_t index = 0; index < operands.size(); ++index) {
      const auto width = detail::OperandSize(kinds[index]);
      if (const auto* target = std::get_if<DistributionOffset>(&operands[index])) {
        // resize left a zero placeholder. The source offset stays full-width until Finalize.
        relocations_.push_back({{instruction_offset}, {cursor}, *target});
      } else {
        const auto& data = std::get<OperandBytes>(operands[index]);
        const auto data_view = std::span(data).first(width);
        std::ranges::copy(data_view, bytes_.begin() + cursor);
      }
      cursor += width;
    }

    instruction_map_.AddInstruction(BodyOffset{instruction_offset}, std::move(source));
  } catch (...) {
    bytes_.resize(instruction_offset);
    relocations_.resize(relocation_count);

    throw;
  }
}

}  // namespace lama::code
