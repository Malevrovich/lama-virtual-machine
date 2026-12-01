#pragma once

#include <iosfwd>
#include <type_traits>
#include <utility>
#include <variant>

#include "dumper/operations.hpp"

namespace lama::dumper {

struct Module;

/// @brief Decoded bytecode operation and its operands (with resolved targets).
///
/// Local code targets are instruction indices into @ref lama::dumper::Module::code in the owning module.
/// String references are byte offsets into @ref lama::dumper::Module::strings in the same module.
class Instruction {
 public:
  using Operation = detail::InstructionOperations::Variant;

  explicit Instruction(Operation operation) noexcept(std::is_nothrow_move_constructible_v<Operation>);

  template <typename Op>
  [[nodiscard]] bool Is() const noexcept {
    static_assert(InstructionOperation<Op>, "Is<Op>() expects a bytecode operation type, such as op::Jump");
    return std::holds_alternative<Op>(operation_);
  }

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

  template <typename Visitor>
  decltype(auto) Visit(Visitor&& visitor) & {
    return std::visit(std::forward<Visitor>(visitor), operation_);
  }

  template <typename Visitor>
  decltype(auto) Visit(Visitor&& visitor) const& {
    return std::visit(std::forward<Visitor>(visitor), operation_);
  }

  template <typename Visitor>
  decltype(auto) Visit(Visitor&& visitor) const&& = delete;

  /// @brief Writes the mnemonic and operands of one instruction.
  /// The caller supplies the instruction offset and newline.
  void Print(std::ostream& out, const Module& module) const;

 private:
  Operation operation_;
};

}  // namespace lama::dumper
