#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "execution/identifiers.hpp"
#include "execution/operations/impl/operation_catalog.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution::core {

struct Catalog;

struct Begin : impl::CatalogEntry<Begin, Catalog> {
  static constexpr std::string_view mnemonic = "BEGIN";
  static constexpr std::array operands{OperandKind::kU32, OperandKind::kU32};
  static constexpr StackEffect stack{};
  static void Execute(Vm& vm, OpId operation);
};

struct Const : impl::CatalogEntry<Const, Catalog> {
  static constexpr std::string_view mnemonic = "CONST";
  static constexpr std::array operands{OperandKind::kI32};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

struct End : impl::CatalogEntry<End, Catalog> {
  static constexpr std::string_view mnemonic = "END";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

/// @brief The ordered core catalog; operation IDs follow this order and may change between builds.
struct Catalog : impl::OperationCatalog<Begin, Const, End> {};

inline constexpr std::size_t kOperationCount = Catalog::Size();
static_assert(kOperationCount <= kMaxOpId + 1);

}  // namespace lama::execution::core
