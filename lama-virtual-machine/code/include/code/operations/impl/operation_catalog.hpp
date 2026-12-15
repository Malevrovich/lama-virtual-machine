#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "code/identifiers.hpp"
#include "code/operations/operands.hpp"

namespace lama::code::impl {

/// @brief Catalog delimiter: subsequent operations use IDs starting at @ref lama::code::kFirstExtendedOpId.
struct Extended {};

/// @brief Ordered operation types with compile-time IDs and an optional @ref lama::code::impl::Extended delimiter.
template <typename... Operations>
struct OperationCatalog {
  static_assert((std::size_t{0} + ... + std::is_same_v<Operations, Extended>) <= 1,
                "the extended-operation delimiter must occur at most once");

  /// @brief Number of instructions, excluding the delimiter.
  static constexpr std::size_t Size() noexcept;
  /// @brief Number of instructions before the delimiter, or all instructions if it is absent.
  static constexpr std::size_t ShortSize() noexcept;

  template <typename Operation>
  static consteval std::uint32_t Index();

  /// @brief Visits each instruction tag in order, skipping the delimiter.
  template <typename Visitor>
  static constexpr void ForEach(Visitor&& visitor);
};

/// @brief Stateless instruction tag with an implicit conversion to its catalog operation ID.
template <typename Operation, typename Catalog>
struct CatalogEntry {
  static constexpr OpId id{Catalog::template Index<Operation>()};
  static constexpr Operands<> operands{};

  /// @brief Converts an instruction tag to its registered operation ID without storing per-instance state.
  constexpr operator OpId() const noexcept { return id; }
};

template <typename... Operations>
constexpr std::size_t OperationCatalog<Operations...>::Size() noexcept {
  return (std::size_t{0} + ... + !std::is_same_v<Operations, Extended>);
}

template <typename... Operations>
constexpr std::size_t OperationCatalog<Operations...>::ShortSize() noexcept {
  constexpr std::array<bool, sizeof...(Operations)> delimiters{std::is_same_v<Operations, Extended>...};
  for (std::size_t index = 0; index < delimiters.size(); ++index) {
    if (delimiters[index]) return index;
  }
  return sizeof...(Operations);
}

template <typename... Operations>
template <typename Visitor>
constexpr void OperationCatalog<Operations...>::ForEach(Visitor&& visitor) {
  const auto visit = [&]<typename Operation>() {
    if constexpr (!std::is_same_v<Operation, Extended>) visitor(Operation{});
  };
  (visit.template operator()<Operations>(), ...);
}

template <typename... Operations>
template <typename Operation>
consteval std::uint32_t OperationCatalog<Operations...>::Index() {
  static_assert(!std::is_same_v<Operation, Extended>, "the delimiter is not an instruction");
  static_assert((std::size_t{0} + ... + std::is_same_v<Operation, Operations>) == 1,
                "an operation must occur exactly once in the catalog");
  static_assert(ShortSize() <= kFirstExtendedOpId, "short operations exceed the single-byte opcode range");
  static_assert(Size() - ShortSize() <= kMaxOpId + 1 - kFirstExtendedOpId,
                "extended operations exceed the EXT opcode range");
  constexpr std::array<bool, sizeof...(Operations)> matches{std::is_same_v<Operation, Operations>...};
  constexpr std::array<bool, sizeof...(Operations)> delimiters{std::is_same_v<Operations, Extended>...};
  std::uint32_t id = 0;
  for (std::size_t index = 0; index < matches.size(); ++index) {
    if (delimiters[index]) {
      id = kFirstExtendedOpId;
    } else {
      if (matches[index]) return id;
      ++id;
    }
  }
  throw "operation is missing from the catalog";
}

}  // namespace lama::code::impl
