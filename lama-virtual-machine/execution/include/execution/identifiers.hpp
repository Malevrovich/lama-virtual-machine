#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>

namespace lama::execution {

/// @brief Largest encodable operation ID: EXT carries at most two seven-bit groups.
inline constexpr std::uint32_t kMaxOpId = 255 + 0x3fff;

/// @brief Operation number in one @ref lama::execution::OperationRegistry, independent of file opcodes.
struct OpId {
  std::uint32_t value{};
  auto operator<=>(const OpId&) const = default;
};

/// @brief Stable function number, independent of the entry of its current code version.
struct FunctionId {
  std::uint32_t value{};
  auto operator<=>(const FunctionId&) const = default;
};

/// @brief Byte index from the start of the VM's shared executable code array.
struct CodeIndex {
  std::uint32_t value{};
  auto operator<=>(const CodeIndex&) const = default;
};

/// @brief Index in value words, not bytes, from the start of the VM's value array.
struct StackIndex {
  std::size_t value{};
  auto operator<=>(const StackIndex&) const = default;
};

}  // namespace lama::execution
