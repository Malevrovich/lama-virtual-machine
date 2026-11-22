#pragma once

#include <concepts>
#include <iosfwd>
#include <variant>

#include "bytecode/instructions/control_flow.hpp"
#include "bytecode/instructions/patterns.hpp"
#include "bytecode/instructions/values.hpp"

namespace lama {
struct BytecodeModule;
}  // namespace lama

namespace lama::bytecode {
namespace detail {

template <typename... Ops>
struct OperationList {
  using Variant = std::variant<Ops...>;

  template <typename T>
  static constexpr bool contains = (std::same_as<T, Ops> || ...);
};

using InstructionOperations =
    OperationList<op::Binary, op::pattern::Pattern, op::Sta, op::End, op::Drop, op::Dup, op::Swap, op::Elem, op::Eof,
                  op::Const, op::StringLiteral, op::Sexp, op::pattern::Tag, op::Load, op::Store, op::Jump, op::Begin,
                  op::BeginClosure, op::Closure, op::CallClosure, op::Call, op::pattern::Array, op::Barray,
                  op::pattern::Fail, op::Line>;

}  // namespace detail

/// Matches an exact operation type stored by @ref lama::bytecode::Instruction.
template <typename T>
concept InstructionOperation = detail::InstructionOperations::contains<T>;

/**
 * @brief Decoded bytecode operation and its operands (with resolved targets).
 *
 * Local code targets are instruction indices into @ref lama::BytecodeModule::code in the owning module.
 * String references are byte offsets into @ref lama::BytecodeModule::strings in the same module.
 */
class Instruction {
 public:
  using Operation = detail::InstructionOperations::Variant;

  explicit Instruction(Operation operation);

  template <typename Op>
  [[nodiscard]] bool Is() const noexcept {
    static_assert(InstructionOperation<Op>, "Is<Op>() expects a bytecode operation type, such as op::Jump");
    return std::holds_alternative<Op>(operation_);
  }

  /// @throws std::bad_variant_access If the instruction holds a different operation.
  template <typename Op>
  [[nodiscard]] decltype(auto) As() & {
    static_assert(InstructionOperation<Op>, "As<Op>() expects a bytecode operation type, such as op::Jump");
    return std::get<Op>(operation_);
  }

  template <typename Op>
  [[nodiscard]] decltype(auto) As() const& {
    static_assert(InstructionOperation<Op>, "As<Op>() expects a bytecode operation type, such as op::Jump");
    return std::get<Op>(operation_);
  }

  template <typename Op>
  decltype(auto) As() const&& = delete;

  /// @return A pointer to the stored operation, or nullptr if its type differs.
  template <typename Op>
  [[nodiscard]] auto TryAs() & noexcept {
    static_assert(InstructionOperation<Op>, "TryAs<Op>() expects a bytecode operation type, such as op::Jump");
    return std::get_if<Op>(&operation_);
  }

  template <typename Op>
  [[nodiscard]] auto TryAs() const& noexcept {
    static_assert(InstructionOperation<Op>, "TryAs<Op>() expects a bytecode operation type, such as op::Jump");
    return std::get_if<Op>(&operation_);
  }

  template <typename Op>
  auto TryAs() const&& = delete;

  /**
   * @brief Writes the mnemonic and operands of one instruction.
   * @param out Destination stream. The caller supplies the offset and newline.
   * @param module Owning module used to resolve strings and code targets.
   */
  void Print(std::ostream& out, const BytecodeModule& module) const;

 private:
  Operation operation_;
};

}  // namespace lama::bytecode
