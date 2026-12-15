#pragma once

#include <cstdint>
#include <string_view>

#include "code/identifiers.hpp"
#include "code/operations/core/catalog.hpp"
#include "code/operations/operands.hpp"
#include "code/operations/operation.hpp"

namespace lama::code::core {

/// @brief Pushes a global value by its program-wide slot.
struct LoadGlobal : impl::CatalogEntry<LoadGlobal, Catalog> {
  static constexpr std::string_view mnemonic = "LD_GLOBAL";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Stores the top temporary in a global slot and leaves it on the stack.
struct StoreGlobal : impl::CatalogEntry<StoreGlobal, Catalog> {
  static constexpr std::string_view mnemonic = "ST_GLOBAL";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Reads the current contents of a runtime cell, including updates by the GC.
struct LoadNativeGlobal : impl::CatalogEntry<LoadNativeGlobal, Catalog> {
  static constexpr std::string_view mnemonic = "LD_NATIVE_GLOBAL";
  static constexpr Operands<NativeGlobalId> operands{};
  static constexpr StackEffect stack = LoadGlobal::stack;
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Replaces a runtime cell's value and leaves the assigned value on the stack.
struct StoreNativeGlobal : impl::CatalogEntry<StoreNativeGlobal, Catalog> {
  static constexpr std::string_view mnemonic = "ST_NATIVE_GLOBAL";
  static constexpr Operands<NativeGlobalId> operands{};
  static constexpr StackEffect stack = StoreGlobal::stack;
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Pushes a local or argument value by its offset from the frame base.
struct LoadFrame : impl::CatalogEntry<LoadFrame, Catalog> {
  static constexpr std::string_view mnemonic = "LD_FRAME";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

/// @brief Stores the top temporary at a frame offset and leaves it on the stack.
struct StoreFrame : impl::CatalogEntry<StoreFrame, Catalog> {
  static constexpr std::string_view mnemonic = "ST_FRAME";
  static constexpr Operands<std::uint32_t> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}};
  static void Execute(execution::Vm& vm, OpId operation);
};

}  // namespace lama::code::core
