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
