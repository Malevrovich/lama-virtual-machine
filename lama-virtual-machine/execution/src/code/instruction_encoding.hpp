#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "binary_io/bytes.hpp"
#include "execution/identifiers.hpp"
#include "execution/operations/operation.hpp"

namespace lama::execution::detail {

inline std::size_t OpcodeSize(OpId operation) {
  if (operation.value < 255) return 1;
  auto extension = operation.value - 255;
  std::size_t size = 2;
  while (extension >= 128) {
    ++size;
    extension >>= 7;
  }
  return size;
}

inline std::size_t OperandSize(OperandKind kind) {
  return kind == OperandKind::kI8 || kind == OperandKind::kU8 ? 1 : 4;
}

// The caller has already checked capacity for the entire instruction or relocation.
inline void WriteUnsigned(std::span<std::byte> code, std::size_t& cursor, std::uint32_t value, std::size_t width) {
  binary_io::WriteLittleEndian(code.subspan(cursor), value, width);
  cursor += width;
}

inline std::uint32_t ReadU32(std::span<const std::byte> code, std::size_t offset) {
  return binary_io::ReadLittleEndian<std::uint32_t>(code.subspan(offset));
}

inline void WriteOpcode(std::span<std::byte> code, std::size_t& cursor, OpId operation) {
  if (operation.value < 255) {
    WriteUnsigned(code, cursor, operation.value, 1);
    return;
  }
  WriteUnsigned(code, cursor, 0xff, 1);
  auto extension = operation.value - 255;
  do {
    const auto byte = extension & 0x7f;
    extension >>= 7;
    WriteUnsigned(code, cursor, byte | (extension != 0 ? 0x80 : 0), 1);
  } while (extension != 0);
}

}  // namespace lama::execution::detail
