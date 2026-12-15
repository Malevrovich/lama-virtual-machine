#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>

namespace lama::code {

class OperationRegistry;

namespace impl {
template <typename Operation, typename Catalog>
struct CatalogEntry;
}

/// @brief First operation ID encoded through EXT rather than a single byte.
inline constexpr std::uint32_t kFirstExtendedOpId = 255;

/// @brief Largest encodable operation ID: EXT carries at most two seven-bit groups.
inline constexpr std::uint32_t kMaxOpId = 255 + 0x3fff;

/// @brief Operation number in one @ref lama::code::OperationRegistry, independent of file opcodes.
/// Obtained from the registry or conversion of a catalog instruction; direct construction from an integer is private.
class OpId {
 public:
  constexpr std::uint32_t Value() const noexcept { return value_; }
  auto operator<=>(const OpId&) const = default;

 private:
  friend class OperationRegistry;
  template <typename Operation, typename Catalog>
  friend struct impl::CatalogEntry;
  explicit constexpr OpId(std::uint32_t value) noexcept : value_(value) {}

  std::uint32_t value_;
};

/// @brief Stable function number, independent of the entry of its current code version.
struct FunctionId {
  std::uint32_t value{};
  auto operator<=>(const FunctionId&) const = default;
};

/// @brief Stable index in one program's @ref lama::code::LiteralPool.
struct LiteralId {
  std::uint32_t value{};
  auto operator<=>(const LiteralId&) const = default;
};

/// @brief Index of an immutable list of sources in @ref lama::code::CapturePlanPool.
struct CapturePlanId {
  std::uint32_t value{};
  auto operator<=>(const CapturePlanId&) const = default;
};

/// @brief Index in the program's immutable table of runtime global cells.
struct NativeGlobalId {
  std::uint32_t value{};
  auto operator<=>(const NativeGlobalId&) const = default;
};

/// @brief Constructor name encoded by LtagHash, including the Lama integer tag bit.
struct SexpTag {
  std::int64_t value{};
  auto operator<=>(const SexpTag&) const = default;
};

/// @brief Byte index from the start of the VM's shared executable code array.
struct CodeIndex {
  std::uint32_t value{};
  auto operator<=>(const CodeIndex&) const = default;
};

}  // namespace lama::code

namespace lama::execution {

/// @brief Index in value words, not bytes, from the start of the VM's value array.
struct StackIndex {
  std::size_t value{};
  auto operator<=>(const StackIndex&) const = default;
};

}  // namespace lama::execution
