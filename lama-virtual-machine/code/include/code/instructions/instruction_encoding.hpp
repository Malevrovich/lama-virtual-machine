#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

#include "code/identifiers.hpp"
#include "code/operations/operation.hpp"
#include "code/operations/operation_registry.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

std::size_t OpcodeSize(OpId operation) noexcept;
std::size_t OperandSize(OperandKind kind) noexcept;

/// @brief Writes a one-byte, four-byte or pointer-sized operand in native byte order.
/// The caller checks capacity and range.
void WriteUnsigned(std::span<std::byte> code, std::size_t& cursor, std::uintptr_t value, std::size_t width);

std::uint32_t ReadU32(std::span<const std::byte> code, std::size_t offset);
void WriteOpcode(std::span<std::byte> code, std::size_t& cursor, OpId operation);

/// @brief Decodes the numeric opcode before registry lookup.
/// The supplied reader controls byte bounds.
/// With CheckExtension, a continuation after the second EXT group throws lama::diagnostics::Error.
template <bool CheckExtension, typename TakeByte>
inline std::uint32_t DecodeOpcodeValue(TakeByte take_byte) noexcept(!CheckExtension && noexcept(take_byte()));

/// @brief Decodes an operation ID only from code verified against the execution registry.
/// The cursor must point to an instruction boundary.
template <std::unsigned_integral Offset>
inline OpId DecodeOpcode(std::span<const std::byte> code, Offset& cursor) noexcept;

/// @brief Reads a registered operation ID from unverified bytes.
/// @throws lama::diagnostics::Error For a truncated opcode, overflowing EXT encoding or an unregistered operation.
OpId ReadOpcode(std::span<const std::byte> code, std::size_t& cursor, const OperationRegistry& registry);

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
      throw diagnostics::Error("EXT opcode overflow");
    }
  }
  return 255 + ((low & 0x7f) | (high << 7));
}

template <std::unsigned_integral Offset>
inline OpId DecodeOpcode(std::span<const std::byte> code, Offset& cursor) noexcept {
  return OperationRegistry::CastUnsafe(
      DecodeOpcodeValue<false>([&]() noexcept { return std::to_integer<std::uint32_t>(code[cursor++]); }));
}

}  // namespace lama::code::detail
