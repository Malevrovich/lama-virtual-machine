#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "binary_io/bytes.hpp"
#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"
#include "execution/operations/operation_registry.hpp"

namespace lama::execution::detail {

inline constexpr std::size_t OpcodeSize(OpId operation) noexcept {
  if (operation.Value() < 255) return 1;
  return operation.Value() < 255 + 128 ? 2 : 3;
}

inline std::size_t OperandSize(OperandKind kind) noexcept {
  return kind == OperandKind::kI8 || kind == OperandKind::kU8 ? 1 : 4;
}

// The caller has checked capacity and range. Internal fields have width 1 or 4 and use native byte order.
inline void WriteUnsigned(std::span<std::byte> code, std::size_t& cursor, std::uint32_t value, std::size_t width) {
  if (width == 1) {
    binary_io::WriteNative(code.subspan(cursor), static_cast<std::uint8_t>(value));
  } else {
    binary_io::WriteNative(code.subspan(cursor), value);
  }
  cursor += width;
}

inline std::uint32_t ReadU32(std::span<const std::byte> code, std::size_t offset) {
  return binary_io::ReadNative<std::uint32_t>(code.subspan(offset));
}

inline void WriteOpcode(std::span<std::byte> code, std::size_t& cursor, OpId operation) {
  const auto size = OpcodeSize(operation);
  if (size == 1) {
    WriteUnsigned(code, cursor, operation.Value(), 1);
    return;
  }
  WriteUnsigned(code, cursor, 0xff, 1);
  const auto extension = operation.Value() - 255;
  WriteUnsigned(code, cursor, (extension & 0x7f) | (size == 3 ? 0x80 : 0), 1);
  if (size == 3) WriteUnsigned(code, cursor, extension >> 7, 1);
}

/// @brief Decodes the numeric opcode without checking registration; the supplied reader controls byte bounds.
/// With CheckExtension, a continuation after the second EXT group throws std::out_of_range.
template <bool CheckExtension, typename TakeByte>
inline std::uint32_t DecodeOpcodeValue(TakeByte take_byte) noexcept(!CheckExtension && noexcept(take_byte())) {
  const auto first = take_byte();
  [[likely]] if (first < 255)
    return first;

  const auto low = take_byte();
  if ((low & 0x80) == 0) return 255 + low;

  const auto high = take_byte();
  if constexpr (CheckExtension) {
    if ((high & 0x80) != 0) [[unlikely]] {
      throw std::out_of_range("EXT opcode overflow");
    }
  }
  return 255 + ((low & 0x7f) | (high << 7));
}

/// @brief Decodes an operation ID only from code verified against the execution registry.
/// The cursor must point to an instruction boundary.
template <std::unsigned_integral Offset>
inline OpId DecodeOpcode(std::span<const std::byte> code, Offset& cursor) noexcept {
  return OperationRegistry::CastUnsafe(
      DecodeOpcodeValue<false>([&]() noexcept { return std::to_integer<std::uint32_t>(code[cursor++]); }));
}

/// @brief Reads a registered operation ID from unverified bytes.
/// @throws std::out_of_range For a truncated opcode, overflowing EXT encoding or an unregistered operation.
inline OpId ReadOpcode(std::span<const std::byte> code, std::size_t& cursor, const OperationRegistry& registry) {
  return registry.Cast(DecodeOpcodeValue<true>([&]() {
    if (cursor >= code.size()) [[unlikely]] {
      throw std::out_of_range("opcode extends past the current function body");
    }
    return std::to_integer<std::uint32_t>(code[cursor++]);
  }));
}

}  // namespace lama::execution::detail
