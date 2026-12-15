#pragma once

#include <cstdint>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operands.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

/// @brief Closure-only entry with argument, local and capture counts.
struct BeginClosure : impl::CatalogEntry<BeginClosure, Catalog> {
  static constexpr std::string_view mnemonic = "BEGIN_CLOSURE";
  static constexpr Operands<std::uint32_t, std::uint32_t, std::uint32_t> operands{};
  static constexpr StackEffect stack{};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Reads an ordered capture plan in the creator's frame and pushes a fresh closure.
struct Closure : impl::CatalogEntry<Closure, Catalog> {
  static constexpr std::string_view mnemonic = "CLOSURE";
  static constexpr Operands<FunctionId, CapturePlanId> operands{};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Replaces the closure and all its arguments with one result.
struct CallClosure : impl::CatalogEntry<CallClosure, Catalog> {
  static constexpr std::string_view mnemonic = "CALLC";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1, .count_operand_index = 0},
                                     .popped = {.fixed_count = 1, .count_operand_index = 0},
                                     .pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct LoadCapture : impl::CatalogEntry<LoadCapture, Catalog> {
  static constexpr std::string_view mnemonic = "LD_CAPTURE";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

struct StoreCapture : impl::CatalogEntry<StoreCapture, Catalog> {
  static constexpr std::string_view mnemonic = "ST_CAPTURE";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
