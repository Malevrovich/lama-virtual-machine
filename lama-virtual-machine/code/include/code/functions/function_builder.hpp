#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

#include "binary_io/bytes.hpp"
#include "code/functions/function_body.hpp"
#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operands.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

class OperationRegistry;

namespace detail {

template <typename Operation, typename... Args>
concept Emittable =
    std::same_as<Operation, OpId> || (std::derived_from<Operation, impl::CatalogEntry<Operation, core::Catalog>> &&
                                      Operation::operands.template Accepts<Args...>());

}  // namespace detail

/// @brief Builds instruction bytes and their source mapping for one function.
///
/// The registry must outlive the builder. Further registrations are allowed.
class FunctionBuilder {
 public:
  FunctionBuilder(const OperationRegistry& registry, FunctionId owner) noexcept;

  /// @brief Immediately encodes an instruction, checking operand count, types and ranges.
  ///
  /// Catalog instructions check argument types at compile time. A dynamic @ref lama::code::OpId
  /// gets its operand layout from the registry.
  /// Integer arguments may differ in width or sign if the value fits. IDs and tags require their exact types.
  /// Pass @ref lama::diagnostics::DistributionOffset for local code targets.
  /// Such bodies require strictly increasing source offsets from one module, including empty positions.
  /// Failure leaves the body unchanged.
  template <typename Operation, typename... Args>
    requires detail::Emittable<Operation, Args...>
  FunctionBuilder& Emit(Operation operation, Args... operands);

  template <typename Operation, typename... Args>
    requires detail::Emittable<Operation, Args...>
  FunctionBuilder& EmitAt(std::optional<SourcePosition> source, Operation operation, Args... operands);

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
  using OperandBytes = std::array<std::byte, 8>;
  using PreparedOperand = std::variant<OperandBytes, DistributionOffset>;

  struct Relocation {
    BodyOffset instruction;
    BodyOffset operand;
    DistributionOffset target;
  };

  std::span<const OperandKind> CheckOperation(OpId operation, std::size_t operand_count) const;

  static void CheckTag(SexpTag tag);
  template <NativeOperand Field, typename Arg>
  static PreparedOperand PrepareOperand(Arg value);
  template <NativeOperand... Fields, typename... Args>
  static auto PrepareOperands(Operands<Fields...>, Args... values);
  static PreparedOperand PrepareDynamicOperand(OperandKind kind, auto value);

  void AppendInstruction(OpId operation, std::span<const OperandKind> kinds, std::span<const PreparedOperand> operands,
                         std::optional<SourcePosition> source);

  std::vector<std::uint32_t> ResolveTargets() const;

  const OperationRegistry& registry_;
  FunctionId owner_;

  std::vector<std::byte> bytes_;
  InstructionMap instruction_map_;
  std::vector<Relocation> relocations_;
};

template <typename Operation, typename... Args>
  requires detail::Emittable<Operation, Args...>
FunctionBuilder& FunctionBuilder::Emit(Operation operation, Args... operands) {
  return EmitAt(std::nullopt, operation, operands...);
}

template <typename Operation, typename... Args>
  requires detail::Emittable<Operation, Args...>
FunctionBuilder& FunctionBuilder::EmitAt(std::optional<SourcePosition> source, Operation operation, Args... operands) {
  if constexpr (std::same_as<Operation, OpId>) {
    const auto kinds = CheckOperation(operation, sizeof...(Args));
    [[maybe_unused]] std::size_t index = 0;
    const std::array<PreparedOperand, sizeof...(Args)> prepared{PrepareDynamicOperand(kinds[index++], operands)...};
    AppendInstruction(operation, kinds, prepared, std::move(source));
  } else {
    const auto prepared = PrepareOperands(Operation::operands, operands...);
    AppendInstruction(Operation::id, Operation::operands.kinds, prepared, std::move(source));
  }
  return *this;
}

template <NativeOperand... Fields, typename... Args>
auto FunctionBuilder::PrepareOperands(Operands<Fields...>, Args... values) {
  return std::array<PreparedOperand, sizeof...(Fields)>{PrepareOperand<Fields>(values)...};
}

template <NativeOperand Field, typename Arg>
FunctionBuilder::PreparedOperand FunctionBuilder::PrepareOperand(Arg value) {
  if constexpr (std::same_as<Field, CodeIndex>) {
    return value;
  } else {
    if constexpr (std::same_as<Field, SexpTag>) CheckTag(value);
    if constexpr (!std::same_as<Field, Arg>) {
      // Unary + promotes bool and character types to types accepted by std::in_range.
      if (!std::in_range<Field>(+value)) throw diagnostics::Error("numeric operand {} is out of range", +value);
    }
    static_assert(sizeof(Field) <= OperandBytes{}.size());
    OperandBytes bytes{};
    binary_io::WriteNative(bytes, static_cast<Field>(value));
    return bytes;
  }
}

inline FunctionBuilder::PreparedOperand FunctionBuilder::PrepareDynamicOperand(OperandKind kind, auto value) {
  return detail::VisitOperandType(kind, [&]<typename Field>(Field) -> PreparedOperand {
    if constexpr (detail::OperandFor<Field, decltype(value)>)
      return PrepareOperand<Field>(value);
    else
      throw diagnostics::Error("incompatible operand type");
  });
}

}  // namespace lama::code
