#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <tuple>
#include <type_traits>

#include "binary_io/bytes.hpp"
#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

/// @brief Formats of individual fields in the packed, native-order instruction stream.
/// A jump holds a body-relative u32 until placement replaces it with a @ref lama::code::CodeIndex.
enum class OperandKind {
  kI8,
  kI32,
  kU8,
  kU32,
  kFunctionId,
  kCodeIndex,
  kLiteralId,
  kCapturePlanId,
  kNativeGlobalId,
  kSexpTag,
  kCount
};

namespace detail {

template <typename Visitor>
constexpr auto VisitOperandType(OperandKind kind, Visitor visit) {
  switch (kind) {
    case OperandKind::kI8:
      return visit(std::int8_t{});
    case OperandKind::kI32:
      return visit(std::int32_t{});
    case OperandKind::kU8:
      return visit(std::uint8_t{});
    case OperandKind::kU32:
      return visit(std::uint32_t{});
    case OperandKind::kFunctionId:
      return visit(FunctionId{});
    case OperandKind::kCodeIndex:
      return visit(CodeIndex{});
    case OperandKind::kLiteralId:
      return visit(LiteralId{});
    case OperandKind::kCapturePlanId:
      return visit(CapturePlanId{});
    case OperandKind::kNativeGlobalId:
      return visit(NativeGlobalId{});
    case OperandKind::kSexpTag:
      return visit(SexpTag{});
    case OperandKind::kCount:
      break;
  }
  throw diagnostics::Error("unknown operand kind");
}

// Invert the same mapping at compile time.
template <typename T>
consteval OperandKind OperandKindOf() {
  for (int i = 0; i < static_cast<int>(OperandKind::kCount); ++i) {
    const auto kind = static_cast<OperandKind>(i);
    if (VisitOperandType(kind, [](auto field) { return std::same_as<T, decltype(field)>; })) return kind;
  }
  throw "unsupported operand type";
}

constexpr std::size_t OperandSize(OperandKind kind) {
  return VisitOperandType(kind, [](auto field) { return sizeof(field); });
}

template <typename Field>
using OperandInput = std::conditional_t<std::same_as<Field, CodeIndex>, diagnostics::DistributionOffset, Field>;

template <typename Field, typename Arg>
concept OperandFor = std::same_as<OperandInput<Field>, Arg> || (std::integral<Field> && std::integral<Arg>);

}  // namespace detail

/// @brief A registered field that can be copied directly to and from the instruction stream.
template <typename T>
concept NativeOperand = std::is_trivially_copyable_v<T> &&
                        requires { typename std::integral_constant<OperandKind, detail::OperandKindOf<T>()>; };

/// @brief Declares the executable fields once, in the order used by the registry and the handler.
/// Only individual fields are serialized. The tuple's C++ layout never enters the byte stream.
template <NativeOperand... Fields>
struct Operands {
  static constexpr std::array<OperandKind, sizeof...(Fields)> kinds{detail::OperandKindOf<Fields>()...};
  static constexpr std::size_t byte_size = (0 + ... + sizeof(Fields));

  /// @brief Exact translation results before the builder resolves local jump targets.
  using Inputs = std::tuple<detail::OperandInput<Fields>...>;

  /// @brief Hand-written instructions may also use integer literals of another width or sign.
  template <typename... Args>
  static consteval bool Accepts();

  /// @brief Reads an instruction's operand bytes, checking their size first.
  static std::tuple<Fields...> Read(std::span<const std::byte> bytes);

  /// @brief Reads all fields in order from at least byte_size verified bytes.
  static std::tuple<Fields...> ReadUnsafe(const std::byte* cursor) noexcept;
};

template <NativeOperand... Fields>
template <typename... Args>
consteval bool Operands<Fields...>::Accepts() {
  if constexpr (sizeof...(Fields) != sizeof...(Args))
    return false;
  else
    return (detail::OperandFor<Fields, Args> && ...);
}

template <NativeOperand... Fields>
inline std::tuple<Fields...> Operands<Fields...>::Read(std::span<const std::byte> bytes) {
  if (bytes.size() != byte_size) throw diagnostics::Error("unexpected operand size");
  return ReadUnsafe(bytes.data());
}

template <NativeOperand... Fields>
inline std::tuple<Fields...> Operands<Fields...>::ReadUnsafe(const std::byte* cursor) noexcept {
  const auto read = [&]<typename T>(T) {
    const auto value = binary_io::ReadNativeUnsafe<T>(cursor);
    cursor += sizeof(T);
    return value;
  };
  // Braced initialization sequences the cursor advances from left to right.
  return {read(Fields{})...};
}

}  // namespace lama::code
