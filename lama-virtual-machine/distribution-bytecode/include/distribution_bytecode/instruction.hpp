#pragma once

#include <concepts>
#include <cstddef>
#include <string_view>
#include <type_traits>
#include <variant>

#include "distribution_bytecode/instructions/arithmetic.hpp"
#include "distribution_bytecode/instructions/control_flow.hpp"
#include "distribution_bytecode/instructions/patterns.hpp"
#include "distribution_bytecode/instructions/values.hpp"
#include "distribution_bytecode/instructions/variables.hpp"

namespace lama::distribution_bytecode {

/**
 * @brief Supported file instructions, each identified by its static opcode.
 *
 * Non-static fields are operands in file order. Counts stored as uint32_t use nonnegative
 * int32 encodings. Reference types and capture lists have their own wire encodings.
 * Add a type here to include it in the decoder's opcode table.
 */
using Operation =
    std::variant<op::Add, op::Sub, op::Mul, op::Div, op::Mod, op::Lt, op::Le, op::Gt, op::Ge, op::Eq, op::Ne, op::And,
                 op::Or, op::Sta, op::Drop, op::Dup, op::Swap, op::Elem, op::Const, op::StringLiteral, op::Sexp,
                 op::Barray, op::LoadGlobal, op::LoadLocal, op::LoadArgument, op::LoadCapture, op::StoreGlobal,
                 op::StoreLocal, op::StoreArgument, op::StoreCapture, op::Jump, op::JumpZero, op::JumpNonzero,
                 op::Begin, op::BeginClosure, op::Closure, op::Call, op::CallClosure, op::Line, op::End, op::Eof,
                 op::pattern::IsStrCmp, op::pattern::IsString, op::pattern::IsArray, op::pattern::IsSexp,
                 op::pattern::IsBoxed, op::pattern::IsUnboxed, op::pattern::IsClosure, op::pattern::Tag,
                 op::pattern::Array, op::pattern::Fail, op::pattern::FailKeep>;

namespace detail {

template <typename T, typename... Ops>
constexpr bool ContainsOperation(std::variant<Ops...>*) noexcept {
  return (std::same_as<T, Ops> || ...);
}

}  // namespace detail

/**
 * @brief An aggregate file instruction registered in @ref lama::distribution_bytecode::Operation.
 *
 * The type must declare constant-expression opcode and mnemonic metadata with types
 * @ref lama::distribution_bytecode::Opcode and std::string_view. Membership matches
 * the exact type, without removing const or reference qualifiers.
 */
template <typename T>
concept InstructionOperation =
    detail::ContainsOperation<T>(static_cast<Operation*>(nullptr)) && std::is_aggregate_v<T> && requires {
      { T::opcode } -> std::same_as<const Opcode&>;
      typename std::integral_constant<Opcode, T::opcode>;
      { T::mnemonic } -> std::same_as<const std::string_view&>;
      typename std::integral_constant<std::size_t, T::mnemonic.size()>;
    };

/**
 * @brief One decoded file instruction with byte offsets relative to the code section.
 *
 * Local targets remain @ref lama::distribution_bytecode::CodeOffset values. Decoding does not
 * check instruction boundaries or function semantics and does not resolve symbols.
 */
struct DecodedInstruction {
  std::size_t byte_offset{};
  std::size_t next_offset{};  ///< First byte after this instruction, including all captures.
  Operation operation;
};

}  // namespace lama::distribution_bytecode
