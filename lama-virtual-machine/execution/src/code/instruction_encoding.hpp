#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "binary_io/bytes.hpp"
#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution::detail {

inline std::size_t OpcodeSize(OpId operation) {
  if (operation.value < 255) return 1;
  if (operation.value > kMaxOpId) throw std::out_of_range("EXT opcode overflow");
  return operation.value < 255 + 128 ? 2 : 3;
}

inline std::size_t OperandSize(OperandKind kind) {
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
    WriteUnsigned(code, cursor, operation.value, 1);
    return;
  }
  WriteUnsigned(code, cursor, 0xff, 1);
  const auto extension = operation.value - 255;
  WriteUnsigned(code, cursor, (extension & 0x7f) | (size == 3 ? 0x80 : 0), 1);
  if (size == 3) WriteUnsigned(code, cursor, extension >> 7, 1);
}

// The VM supplies an unchecked reader: FunctionBody emits complete instructions, handlers consume
// exactly their operands, and RunModule verifies a final END before execution.
// Other callers can supply a checked reader. EXT is limited to two explicitly decoded groups.
template <typename TakeByte>
inline OpId DecodeOpcode(TakeByte take_byte) {
  const auto first = take_byte();
  [[likely]] if (first < 255)
    return OpId{first};

  const auto low = take_byte();
  if ((low & 0x80) == 0) return OpId{255 + low};

  const auto high = take_byte();
  if ((high & 0x80) != 0) [[unlikely]] {
    throw std::out_of_range("EXT opcode overflow");
  }
  return OpId{255 + ((low & 0x7f) | (high << 7))};
}

// Independent buffers need bounds and range checks before being trusted by the VM.
inline OpId ReadOpcode(std::span<const std::byte> code, std::size_t& cursor) {
  return DecodeOpcode([&]() {
    if (cursor >= code.size()) [[unlikely]] {
      throw std::out_of_range("opcode extends past the current function body");
    }
    return std::to_integer<std::uint32_t>(code[cursor++]);
  });
}

}  // namespace lama::execution::detail
