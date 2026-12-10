#pragma once

#include <array>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

template <typename Operation>
struct BinaryOperation : impl::CatalogEntry<Operation, Catalog> {
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{
      .required = {.fixed_count = 2}, .popped = {.fixed_count = 2}, .pushed = {.fixed_count = 1}};
};

struct Add : BinaryOperation<Add> {
  static constexpr std::string_view mnemonic = "ADD";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Sub : BinaryOperation<Sub> {
  static constexpr std::string_view mnemonic = "SUB";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Mul : BinaryOperation<Mul> {
  static constexpr std::string_view mnemonic = "MUL";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Div : BinaryOperation<Div> {
  static constexpr std::string_view mnemonic = "DIV";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Mod : BinaryOperation<Mod> {
  static constexpr std::string_view mnemonic = "MOD";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Lt : BinaryOperation<Lt> {
  static constexpr std::string_view mnemonic = "LT";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Le : BinaryOperation<Le> {
  static constexpr std::string_view mnemonic = "LE";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Gt : BinaryOperation<Gt> {
  static constexpr std::string_view mnemonic = "GT";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Ge : BinaryOperation<Ge> {
  static constexpr std::string_view mnemonic = "GE";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Eq : BinaryOperation<Eq> {
  static constexpr std::string_view mnemonic = "EQ";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Ne : BinaryOperation<Ne> {
  static constexpr std::string_view mnemonic = "NE";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct And : BinaryOperation<And> {
  static constexpr std::string_view mnemonic = "AND";
  static void Execute(execution::Vm& vm, OpId operation);
};

struct Or : BinaryOperation<Or> {
  static constexpr std::string_view mnemonic = "OR";
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
