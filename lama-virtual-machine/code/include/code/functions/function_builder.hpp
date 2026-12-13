#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "code/functions/function_body.hpp"
#include "code/identifiers.hpp"
#include "code/operations/operation.hpp"

namespace lama::code {

class OperationRegistry;

/// @brief Label local to one @ref lama::code::FunctionBuilder.
struct Label {
  std::uint32_t value{};
  auto operator<=>(const Label&) const = default;
};

/// @brief Builds internal instruction bytes, local labels and source mappings for one function.
///
/// The registry must outlive the builder. Further registrations are allowed.
class FunctionBuilder {
 public:
  FunctionBuilder(const OperationRegistry& registry, FunctionId owner) noexcept;

  /// @brief Immediately encodes an instruction, checking operand count, types and ranges.
  ///
  /// Catalog tags such as @ref lama::code::core::Begin convert to @ref lama::code::OpId.
  /// Label fields are resolved by @ref lama::code::FunctionBuilder::Finalize.
  /// Failure leaves the body unchanged.
  template <typename... Args>
  FunctionBuilder& Emit(OpId operation, Args... operands);

  template <typename... Args>
  FunctionBuilder& EmitAt(std::optional<SourcePosition> source, OpId operation, Args... operands);

  /// @brief Associates a source instruction that emits no bytes with the next emitted instruction.
  void EmitEmptyAt(SourcePosition source);

  /// @brief Offset where the next instruction will be written.
  BodyOffset Position() const noexcept { return {bytes_.size()}; }

  /// @brief Sets the line of the entry instruction after its source position has been emitted.
  void SetEntryLine(std::optional<std::uint32_t> line) { instruction_map_.SetLine(FunctionBody::kEntryOffset, line); }

  Label NewLabel();
  /// @brief Binds a label before the next emitted instruction.
  void Bind(Label label);

  /// @brief Resolves labels and moves the assembled bytes and source positions into a function body.
  /// All referenced labels must precede an instruction. Failure leaves bytes unchanged.
  FunctionBody Finalize() &&;

  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Current instruction bytes with unresolved target placeholders.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }

 private:
  struct EncodedOperand {
    std::uint32_t value{};
    std::optional<Label> target;
  };

  struct Relocation {
    std::uint32_t operand_offset;
    Label target;
  };

  const OperationDesc& CheckOperation(OpId operation, std::size_t operand_count) const;

  static EncodedOperand EncodeSigned(OperandKind kind, std::int64_t value);
  static EncodedOperand EncodeUnsigned(OperandKind kind, std::uint64_t value);
  template <std::integral T>
  EncodedOperand EncodeOperand(OperandKind kind, T value) const;
  static EncodedOperand EncodeOperand(OperandKind kind, FunctionId function);
  EncodedOperand EncodeOperand(OperandKind kind, Label label) const;

  void AppendInstruction(OpId operation, const OperationDesc& desc, std::span<const EncodedOperand> operands,
                         std::optional<SourcePosition> source);

  void ValidateLabels() const;

  const OperationRegistry& registry_;
  FunctionId owner_;

  std::vector<std::byte> bytes_;
  InstructionMap instruction_map_;
  std::vector<std::optional<std::uint32_t>> labels_;
  std::vector<Relocation> relocations_;
};

template <typename... Args>
FunctionBuilder& FunctionBuilder::Emit(OpId operation, Args... operands) {
  return EmitAt(std::nullopt, operation, operands...);
}

template <typename... Args>
FunctionBuilder& FunctionBuilder::EmitAt(std::optional<SourcePosition> source, OpId operation, Args... operands) {
  const auto& desc = CheckOperation(operation, sizeof...(Args));
  [[maybe_unused]] std::size_t index = 0;
  const std::array<EncodedOperand, sizeof...(Args)> encoded{EncodeOperand(desc.operands[index++], operands)...};
  AppendInstruction(operation, desc, encoded, std::move(source));
  return *this;
}

template <std::integral T>
FunctionBuilder::EncodedOperand FunctionBuilder::EncodeOperand(OperandKind kind, T value) const {
  if constexpr (std::signed_integral<T>) {
    return EncodeSigned(kind, value);
  } else {
    return EncodeUnsigned(kind, value);
  }
}

}  // namespace lama::code
