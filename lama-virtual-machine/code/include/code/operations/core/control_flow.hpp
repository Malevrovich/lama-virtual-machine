#pragma once

#include <cstdint>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operands.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

struct Begin : impl::CatalogEntry<Begin, Catalog> {
  static constexpr std::string_view mnemonic = "BEGIN";
  static constexpr Operands<std::uint32_t, std::uint32_t> operands{};
  static constexpr StackEffect stack{};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct End : impl::CatalogEntry<End, Catalog> {
  static constexpr std::string_view mnemonic = "END";
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Call : impl::CatalogEntry<Call, Catalog> {
  static constexpr std::string_view mnemonic = "CALL";
  static constexpr Operands<FunctionId, std::uint32_t> operands{};
  static constexpr StackEffect stack{
      .required = {.count_operand_index = 1}, .popped = {.count_operand_index = 1}, .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Jump : impl::CatalogEntry<Jump, Catalog> {
  static constexpr std::string_view mnemonic = "JMP";
  static constexpr Operands<CodeIndex> operands{};
  static constexpr StackEffect stack{};
  static void Execute(execution::Vm& vm, OpId operation) noexcept;
};

struct JumpZero : impl::CatalogEntry<JumpZero, Catalog> {
  static constexpr std::string_view mnemonic = "CJMP_Z";
  static constexpr Operands<CodeIndex> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct JumpNonzero : impl::CatalogEntry<JumpNonzero, Catalog> {
  static constexpr std::string_view mnemonic = "CJMP_NZ";
  static constexpr Operands<CodeIndex> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Host continuation after the root returns; a returning callback restarts the module.
struct Eof : impl::CatalogEntry<Eof, Catalog> {
  static constexpr std::string_view mnemonic = "EOF";
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
