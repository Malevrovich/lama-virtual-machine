#pragma once

#include <array>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

struct Const : impl::CatalogEntry<Const, Catalog> {
  static constexpr std::string_view mnemonic = "CONST";
  static constexpr std::array operands{OperandKind::kI32};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Creates a fresh mutable string from a program-wide @ref lama::code::LiteralId.
struct String : impl::CatalogEntry<String, Catalog> {
  static constexpr std::string_view mnemonic = "STRING";
  static constexpr std::array operands{OperandKind::kLiteralId};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Creates a fresh string from a literal suffix. An offset at the terminator yields an empty string.
struct StringSuffix : impl::CatalogEntry<StringSuffix, Catalog> {
  static constexpr std::string_view mnemonic = "STRING_SUFFIX";
  static constexpr std::array operands{OperandKind::kLiteralId, OperandKind::kU32};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Builds a fresh array from the specified number of temporaries in their original push order.
struct BuildArray : impl::CatalogEntry<BuildArray, Catalog> {
  static constexpr std::string_view mnemonic = "BARRAY";
  static constexpr std::array operands{OperandKind::kU32};
  static constexpr StackEffect stack{
      .required = {.count_operand_index = 0}, .popped = {.count_operand_index = 0}, .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Elem : BinaryOperation<Elem> {
  static constexpr std::string_view mnemonic = "ELEM";
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Stores an element and returns the original assigned value, even for a byte store.
struct Sta : impl::CatalogEntry<Sta, Catalog> {
  static constexpr std::string_view mnemonic = "STA";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{
      .required = {.fixed_count = 3}, .popped = {.fixed_count = 3}, .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsString : impl::CatalogEntry<IsString, Catalog> {
  static constexpr std::string_view mnemonic = "PATT_STRING";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{
      .required = {.fixed_count = 1}, .popped = {.fixed_count = 1}, .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsStrCmp : BinaryOperation<IsStrCmp> {
  static constexpr std::string_view mnemonic = "PATT_STR_CMP";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Drop : impl::CatalogEntry<Drop, Catalog> {
  static constexpr std::string_view mnemonic = "DROP";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Dup : impl::CatalogEntry<Dup, Catalog> {
  static constexpr std::string_view mnemonic = "DUP";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Swap : impl::CatalogEntry<Swap, Catalog> {
  static constexpr std::string_view mnemonic = "SWAP";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{
      .required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 2}};
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
