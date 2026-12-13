#include "code/functions/function_builder.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/operation_registry.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {
namespace {

template <std::integral T>
bool Fits(std::int64_t value) noexcept {
  return value >= std::numeric_limits<T>::min() && value <= std::numeric_limits<T>::max();
}

bool Matches(OperandKind kind, std::int64_t value) noexcept {
  switch (kind) {
    case OperandKind::kI8:
      return Fits<std::int8_t>(value);
    case OperandKind::kI32:
      return Fits<std::int32_t>(value);
    case OperandKind::kU8:
      return Fits<std::uint8_t>(value);
    case OperandKind::kU32:
      return Fits<std::uint32_t>(value);
    default:
      return false;
  }
}

}  // namespace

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
  const auto targets = ResolveTargets();
  std::vector<std::uint32_t> relocation_offsets;
  relocation_offsets.reserve(relocations_.size());
  for (std::size_t i = 0; i < relocations_.size(); ++i) {
    auto cursor = relocations_[i].operand.value;
    relocation_offsets.push_back(static_cast<std::uint32_t>(cursor));
    detail::WriteUnsigned(bytes_, cursor, targets[i], sizeof(std::uint32_t));
  }

  relocations_.clear();
  return FunctionBody(owner_, std::exchange(bytes_, {}), std::exchange(instruction_map_, {}),
                      std::move(relocation_offsets));
}

const OperationDesc& FunctionBuilder::CheckOperation(OpId operation, std::size_t operand_count) const {
  const auto& desc = registry_.GetDescription(operation);

  if (desc.operands.size() != operand_count) {
    throw diagnostics::Error("operation {}: incompatible operand count", desc.mnemonic);
  }

  return desc;
}

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeSigned(OperandKind kind, std::int64_t value) {
  if (!Matches(kind, value)) throw diagnostics::Error("numeric operand has incompatible type or value");
  return {.value = static_cast<std::uint32_t>(value)};
}

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeUnsigned(OperandKind kind, std::uint64_t value) {
  if (value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
    throw diagnostics::Error("numeric operand exceeds the supported range");
  }

  return EncodeSigned(kind, static_cast<std::int64_t>(value));
}

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeOperand(OperandKind kind, FunctionId function) {
  if (kind != OperandKind::kFunctionId) throw diagnostics::Error("expected a FunctionId operand");
  return {.value = function.value};
}

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeOperand(OperandKind kind, DistributionOffset target) {
  if (kind != OperandKind::kCodeIndex) throw diagnostics::Error("expected a code target operand");
  return {.target = target};
}

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeOperand(OperandKind kind, const char* literal) {
  if (kind != OperandKind::kStringLiteral || !literal) throw diagnostics::Error("invalid string literal operand");
  return {.value = reinterpret_cast<std::uintptr_t>(literal)};
}

void FunctionBuilder::AppendInstruction(OpId operation, const OperationDesc& desc,
                                        std::span<const EncodedOperand> operands,
                                        std::optional<SourcePosition> source) {
  std::uint64_t size = detail::OpcodeSize(operation);
  for (const auto kind : desc.operands) size += detail::OperandSize(kind);

  if (size > std::numeric_limits<std::uint32_t>::max() - bytes_.size()) {
    throw diagnostics::Error("function body exceeds the u32 code-index range");
  }

  const auto relocation_count = relocations_.size();
  const auto instruction_offset = bytes_.size();
  auto cursor = instruction_offset + detail::OpcodeSize(operation);

  try {
    for (std::size_t index = 0; index < operands.size(); ++index) {
      if (operands[index].target) {
        relocations_.push_back({{instruction_offset}, {cursor}, *operands[index].target});
      }

      cursor += detail::OperandSize(desc.operands[index]);
    }

    bytes_.resize(bytes_.size() + size);

    instruction_map_.AddInstruction(BodyOffset{instruction_offset}, std::move(source));
  } catch (...) {
    bytes_.resize(instruction_offset);
    relocations_.resize(relocation_count);

    throw;
  }

  cursor = instruction_offset;
  detail::WriteOpcode(bytes_, cursor, operation);

  for (std::size_t index = 0; index < operands.size(); ++index) {
    detail::WriteUnsigned(bytes_, cursor, operands[index].value, detail::OperandSize(desc.operands[index]));
  }
}

}  // namespace lama::code
