#pragma once

#include <concepts>
#include <cstdint>
#include <string_view>
#include <variant>

#include "distribution_bytecode/instruction.hpp"
#include "dumper/operands.hpp"

namespace lama::dumper::op {

// Operations without code targets keep their file types; the others resolve offsets to indices.
using namespace distribution_bytecode::op;

template <distribution_bytecode::InstructionOperation FileInstruction>
struct JumpInstruction {
  static constexpr auto opcode = FileInstruction::opcode;
  static constexpr std::string_view mnemonic = FileInstruction::mnemonic;
  static constexpr auto condition = FileInstruction::condition;

  InstructionIndex target;
};

using Jump = JumpInstruction<distribution_bytecode::op::Jump>;
using JumpZero = JumpInstruction<distribution_bytecode::op::JumpZero>;
using JumpNonzero = JumpInstruction<distribution_bytecode::op::JumpNonzero>;

struct Call {
  static constexpr std::string_view mnemonic = distribution_bytecode::op::Call::mnemonic;

  FunctionRef target;
  std::uint32_t argument_count{};
};

struct Closure {
  static constexpr std::string_view mnemonic = distribution_bytecode::op::Closure::mnemonic;

  FunctionRef target;
  CaptureList captures;
};

}  // namespace lama::dumper::op

namespace lama::dumper {

namespace detail {

template <typename... Ops>
struct OperationList {
  using Variant = std::variant<Ops...>;

  template <typename T>
  static constexpr bool contains = (std::same_as<T, Ops> || ...);
};

template <typename Op>
struct ResolvedOperation {
  using Type = Op;
};

template <>
struct ResolvedOperation<distribution_bytecode::op::Jump> {
  using Type = op::Jump;
};
template <>
struct ResolvedOperation<distribution_bytecode::op::JumpZero> {
  using Type = op::JumpZero;
};
template <>
struct ResolvedOperation<distribution_bytecode::op::JumpNonzero> {
  using Type = op::JumpNonzero;
};
template <>
struct ResolvedOperation<distribution_bytecode::op::Call> {
  using Type = op::Call;
};
template <>
struct ResolvedOperation<distribution_bytecode::op::Closure> {
  using Type = op::Closure;
};

template <typename... Ops>
auto ResolvedOperations(std::variant<Ops...>*) -> OperationList<typename ResolvedOperation<Ops>::Type...>;

using InstructionOperations = decltype(ResolvedOperations(static_cast<distribution_bytecode::Operation*>(nullptr)));

}  // namespace detail

/// Matches an exact operation type stored by @ref lama::dumper::Instruction.
template <typename T>
concept InstructionOperation = detail::InstructionOperations::contains<T>;

}  // namespace lama::dumper
