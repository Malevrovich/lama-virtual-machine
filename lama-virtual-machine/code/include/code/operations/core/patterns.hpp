#pragma once

#include <cstdint>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operands.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

/// @brief Replaces one candidate with a Lama boolean.
template <typename Operation>
struct UnaryPattern : impl::CatalogEntry<Operation, Catalog> {
  static constexpr StackEffect stack{
      .required = {.fixed_count = 1}, .popped = {.fixed_count = 1}, .pushed = {.fixed_count = 1}};
};

/// @brief Tests both the constructor and the number of fields.
struct Tag : UnaryPattern<Tag> {
  static constexpr std::string_view mnemonic = "TAG";
  static constexpr Operands<SexpTag, std::uint32_t> operands{};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Tests for an array of exactly the specified length.
struct Array : UnaryPattern<Array> {
  static constexpr std::string_view mnemonic = "ARRAY";
  static constexpr Operands<std::uint32_t> operands{};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsStrCmp : BinaryOperation<IsStrCmp> {
  static constexpr std::string_view mnemonic = "PATT_STR_CMP";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsString : UnaryPattern<IsString> {
  static constexpr std::string_view mnemonic = "PATT_STRING";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsArray : UnaryPattern<IsArray> {
  static constexpr std::string_view mnemonic = "PATT_ARRAY";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsSexp : UnaryPattern<IsSexp> {
  static constexpr std::string_view mnemonic = "PATT_SEXP";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsBoxed : UnaryPattern<IsBoxed> {
  static constexpr std::string_view mnemonic = "PATT_BOXED";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsUnboxed : UnaryPattern<IsUnboxed> {
  static constexpr std::string_view mnemonic = "PATT_UNBOXED";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct IsClosure : UnaryPattern<IsClosure> {
  static constexpr std::string_view mnemonic = "PATT_CLOSURE";
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Pops the candidate before reporting a fatal match failure at the supplied line and column.
struct Fail : impl::CatalogEntry<Fail, Catalog> {
  static constexpr std::string_view mnemonic = "FAIL";
  static constexpr Operands<std::int32_t, std::int32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Reports the same failure as @ref lama::code::core::Fail while retaining the candidate.
struct FailKeep : impl::CatalogEntry<FailKeep, Catalog> {
  static constexpr std::string_view mnemonic = "FAIL_KEEP";
  static constexpr Operands<std::int32_t, std::int32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
