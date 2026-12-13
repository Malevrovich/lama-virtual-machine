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

/// @brief Builds instruction bytes and their source mapping for one function.
///
/// The registry must outlive the builder. Further registrations are allowed.
class FunctionBuilder {
 public:
  FunctionBuilder(const OperationRegistry& registry, FunctionId owner) noexcept;

  /// @brief Immediately encodes an instruction, checking operand count, types and ranges.
  ///
  /// Catalog tags such as @ref lama::code::core::Begin convert to @ref lama::code::OpId.
  /// Pass @ref lama::diagnostics::DistributionOffset for local code targets.
  /// Such bodies require strictly increasing source offsets from one module, including empty positions.
  /// String literals are borrowed. Keep their NUL-terminated bytes alive and unmoved for as long
  /// as any version of the emitted code may execute.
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

  /// @brief Resolves local targets and moves the assembled bytes and positions into a function body.
  /// Success leaves the builder empty for another body of the same function.
  /// A failed lookup identifies the referring instruction and leaves all bytes unchanged.
  FunctionBody Finalize() &&;

  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Positions of emitted instructions, including after a failed finalization.
  const InstructionMap& Positions() const noexcept { return instruction_map_; }
  /// @brief Current instruction bytes with unresolved target placeholders.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }

 private:
  struct EncodedOperand {
    std::uintptr_t value{};
    std::optional<DistributionOffset> target;
  };

  struct Relocation {
    BodyOffset instruction;
    BodyOffset operand;
    DistributionOffset target;
  };

  const OperationDesc& CheckOperation(OpId operation, std::size_t operand_count) const;

  static EncodedOperand EncodeSigned(OperandKind kind, std::int64_t value);
  static EncodedOperand EncodeUnsigned(OperandKind kind, std::uint64_t value);
  template <std::integral T>
  EncodedOperand EncodeOperand(OperandKind kind, T value) const;
  static EncodedOperand EncodeOperand(OperandKind kind, FunctionId function);
  static EncodedOperand EncodeOperand(OperandKind kind, DistributionOffset target);
  static EncodedOperand EncodeOperand(OperandKind kind, const char* literal);

  void AppendInstruction(OpId operation, const OperationDesc& desc, std::span<const EncodedOperand> operands,
                         std::optional<SourcePosition> source);

  std::vector<std::uint32_t> ResolveTargets() const;

  const OperationRegistry& registry_;
  FunctionId owner_;

  std::vector<std::byte> bytes_;
  InstructionMap instruction_map_;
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
