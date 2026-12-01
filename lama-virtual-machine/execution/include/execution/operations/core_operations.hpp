#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>

#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution {

class OperationRegistry;

namespace core {

struct Begin {
  static constexpr std::string_view mnemonic = "BEGIN";
  static constexpr std::array operands{OperandKind::kU32, OperandKind::kU32};
  static constexpr StackEffect stack{};
  static void Execute(Vm& vm, OpId operation);
};

struct Const {
  static constexpr std::string_view mnemonic = "CONST";
  static constexpr std::array operands{OperandKind::kI32};
  static constexpr StackEffect stack{.pushed = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

struct End {
  static constexpr std::string_view mnemonic = "END";
  static constexpr std::array<OperandKind, 0> operands{};
  static constexpr StackEffect stack{.required = {.fixed_count = 1}, .popped = {.fixed_count = 1}};
  static void Execute(Vm& vm, OpId operation);
};

/// @brief The ordered core catalog; each type owns its metadata and handler declaration.
using Catalog = std::tuple<Begin, Const, End>;

namespace detail {

template <typename Operation, typename... Operations>
consteval OpId FindId(std::tuple<Operations...>*) {
  static_assert((std::size_t{0} + ... + std::is_same_v<Operation, Operations>) == 1,
                "a core operation must occur exactly once in the catalog");
  constexpr std::array matches{std::is_same_v<Operation, Operations>...};
  for (std::uint32_t index = 0; index < matches.size(); ++index) {
    if (matches[index]) return OpId{index};
  }
  throw "core operation is missing from the catalog";
}

}  // namespace detail

/**
 * @brief Compile-time ID from @ref lama::execution::core::Catalog, identical in every initialized VM.
 *
 * These IDs form the dense prefix [0, kOperationCount). They become usable in an
 * empty registry after @ref lama::execution::RegisterCoreOperations, which is called
 * by @ref lama::execution::Vm at construction. IDs are internal to this build;
 * reordering the catalog does not preserve them across builds or define the file format.
 */
template <typename Operation>
inline constexpr OpId kId = detail::FindId<Operation>(static_cast<Catalog*>(nullptr));

inline constexpr OpId kBegin = kId<Begin>;
inline constexpr OpId kConst = kId<Const>;
inline constexpr OpId kEnd = kId<End>;

inline constexpr std::size_t kOperationCount = std::tuple_size_v<Catalog>;
static_assert(kOperationCount <= kMaxOpId + 1);

}  // namespace core

/**
 * @brief Installs the core catalog through the ordinary dynamic registry API in ID order.
 *
 * Subsequent @ref lama::execution::OperationRegistry::Register calls assign IDs starting at
 * @ref lama::execution::core::kOperationCount. Each registry owns its descriptions.
 * @throws std::logic_error If the registry is not empty; existing entries remain unchanged.
 */
void RegisterCoreOperations(OperationRegistry& registry);

}  // namespace lama::execution
