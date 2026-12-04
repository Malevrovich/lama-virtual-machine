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

struct Call : impl::CatalogEntry<Call, Catalog> {
  static constexpr std::string_view mnemonic = "CALL";
  static constexpr std::array operands{OperandKind::kFunctionId, OperandKind::kU32};
  static constexpr StackEffect stack{
      .required = {.count_operand_index = 1}, .popped = {.count_operand_index = 1}, .pushed = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

/// @brief Host continuation after the root returns; a returning callback restarts the module.
struct Eof : impl::CatalogEntry<Eof, Catalog> {
  static constexpr std::string_view mnemonic = "EOF";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

/// @brief Ordered built-in instructions: IDs before Extended use one-byte opcodes (0–254).
/// After Extended, IDs start at 255 and use the EXT prefix, taking two or three bytes per opcode.
/// The delimiter itself is not an instruction and receives no ID.
// clang-format off
struct Catalog : impl::OperationCatalog<
    Begin, Const, End, Call,

    impl::Extended,

    Eof
> {};
// clang-format on

inline constexpr std::size_t kOperationCount = Catalog::Size();

}  // namespace lama::execution::core
