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

void FunctionBuilder::EmitEmptyAt(SourcePosition source) {
  instruction_map_.AddEmpty(Position(), std::move(source));
}

Label FunctionBuilder::NewLabel() {
  if (labels_.size() > std::numeric_limits<std::uint32_t>::max()) {
    throw diagnostics::Error("function body exhausted the u32 label range");
  }

  const Label label{static_cast<std::uint32_t>(labels_.size())};
  labels_.push_back(std::nullopt);

  return label;
}

void FunctionBuilder::Bind(Label label) {
  if (label.value >= labels_.size()) throw diagnostics::Error("unknown label {}", label.value);
  if (labels_[label.value]) throw diagnostics::Error("label {} is already bound", label.value);

  labels_[label.value] = static_cast<std::uint32_t>(bytes_.size());
}

FunctionBody FunctionBuilder::Finalize() && {
  ValidateLabels();

  std::vector<std::uint32_t> relocation_offsets;
  relocation_offsets.reserve(relocations_.size());
  for (const auto& relocation : relocations_) {
    auto cursor = static_cast<std::size_t>(relocation.operand_offset);
    detail::WriteUnsigned(bytes_, cursor, *labels_[relocation.target.value], 4);
    relocation_offsets.push_back(relocation.operand_offset);
  }

  labels_.clear();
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

FunctionBuilder::EncodedOperand FunctionBuilder::EncodeOperand(OperandKind kind, Label label) const {
  if (kind != OperandKind::kCodeIndex) throw diagnostics::Error("expected a label operand");
  if (label.value >= labels_.size()) throw diagnostics::Error("unknown label {}", label.value);

  return {.target = label};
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
        relocations_.push_back({static_cast<std::uint32_t>(cursor), *operands[index].target});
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

void FunctionBuilder::ValidateLabels() const {
  for (const auto& relocation : relocations_) {
    const auto offset = labels_[relocation.target.value];

    if (!offset) throw diagnostics::Error("unbound label {}", relocation.target.value);

    if (*offset >= bytes_.size()) {
      throw diagnostics::Error("label {} does not target an instruction", relocation.target.value);
    }
  }
}

}  // namespace lama::code
