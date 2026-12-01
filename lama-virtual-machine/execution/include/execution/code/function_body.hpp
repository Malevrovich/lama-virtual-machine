#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "execution/code/source_map.hpp"
#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution {

class OperationRegistry;

/// @brief Label local to one @ref lama::execution::FunctionBody; do not mix labels from different bodies.
struct Label {
  std::uint32_t value{};
  auto operator<=>(const Label&) const = default;
};

/**
 * @brief Builds internal instruction bytes, local labels and source mappings for one function.
 *
 * The registry must outlive the body and be the registry used by its executor.
 * Further registrations are allowed. Analysis and decoding are deferred until a pass needs them.
 */
class FunctionBody {
 public:
  FunctionBody(const OperationRegistry& registry, FunctionId owner);

  /**
   * @brief Immediately encodes an instruction, checking operand count, types and ranges.
   *
   * Pass integers, @ref lama::execution::FunctionId or a local @ref lama::execution::Label.
   * Label fields are resolved by @ref lama::execution::FunctionBody::Finalize before placement.
   * Failure leaves the body unchanged.
   */
  template <typename... Args>
  void Emit(OpId operation, Args... operands);

  /// @brief Like @ref lama::execution::FunctionBody::Emit, with an explicit original position.
  template <typename... Args>
  void EmitAt(std::optional<SourcePosition> source, OpId operation, Args... operands);

  /// @brief Creates a local label; bind it before placement if an instruction references it.
  Label NewLabel();
  /**
   * @brief Binds a label before the next emitted instruction.
   * A referenced label must ultimately precede an instruction, not remain at the body's end.
   */
  void Bind(Label label);

  /**
   * @brief Resolves label fields to body-relative instruction offsets before placement.
   * All referenced labels must precede an instruction. Failure leaves bytes unchanged.
   * May be repeated; emitting another instruction requires another finalization.
   */
  void Finalize();

  FunctionId Owner() const noexcept { return owner_; }
  /// @brief Instruction bytes, with body-relative targets after @ref lama::execution::FunctionBody::Finalize.
  /// Views may be invalidated by @ref lama::execution::FunctionBody::Emit.
  std::span<const std::byte> Bytes() const noexcept { return bytes_; }

  /**
   * @brief Maps an exact body-relative instruction start to distribution bytecode.
   * @returns An owned @ref lama::execution::SourcePosition, or nullopt for a synthetic instruction.
   */
  std::optional<SourcePosition> GetSourcePosition(std::uint32_t instruction_offset) const;

 private:
  friend class CodeStore;
  friend struct FunctionCode;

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
  // Requires a finalized body, a destination of Bytes().size() and room for absolute u32 targets.
  void CopyTo(std::span<std::byte> destination, CodeIndex entry) const noexcept;

  const OperationRegistry& registry_;
  FunctionId owner_;

  std::vector<std::byte> bytes_;
  SourceMap source_map_;
  std::vector<std::optional<std::uint32_t>> labels_;
  std::vector<Relocation> relocations_;
  bool finalized_{};
};

template <typename... Args>
void FunctionBody::Emit(OpId operation, Args... operands) {
  EmitAt(std::nullopt, operation, operands...);
}

template <typename... Args>
void FunctionBody::EmitAt(std::optional<SourcePosition> source, OpId operation, Args... operands) {
  const auto& desc = CheckOperation(operation, sizeof...(Args));
  [[maybe_unused]] std::size_t index = 0;
  const std::array<EncodedOperand, sizeof...(Args)> encoded{EncodeOperand(desc.operands[index++], operands)...};
  AppendInstruction(operation, desc, encoded, std::move(source));
}

template <std::integral T>
FunctionBody::EncodedOperand FunctionBody::EncodeOperand(OperandKind kind, T value) const {
  if constexpr (std::signed_integral<T>) {
    return EncodeSigned(kind, value);
  } else {
    return EncodeUnsigned(kind, value);
  }
}

}  // namespace lama::execution
