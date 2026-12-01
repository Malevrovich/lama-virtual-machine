#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "execution/identifiers.hpp"

namespace lama::execution::impl {

/// @brief Ordered operation types with compile-time IDs.
template <typename... Operations>
struct OperationCatalog {
  static constexpr std::size_t Size() noexcept;

  template <typename Operation>
  static consteval OpId Id();
};

template <typename Operation, typename Catalog>
struct CatalogEntry {
  static constexpr OpId id = Catalog::template Id<Operation>();
};

template <typename... Operations>
constexpr std::size_t OperationCatalog<Operations...>::Size() noexcept {
  return sizeof...(Operations);
}

template <typename... Operations>
template <typename Operation>
consteval OpId OperationCatalog<Operations...>::Id() {
  static_assert((std::size_t{0} + ... + std::is_same_v<Operation, Operations>) == 1,
                "an operation must occur exactly once in the catalog");
  constexpr std::array matches{std::is_same_v<Operation, Operations>...};
  for (std::uint32_t index = 0; index < matches.size(); ++index) {
    if (matches[index]) return OpId{index};
  }
  throw "operation is missing from the catalog";
}

}  // namespace lama::execution::impl
