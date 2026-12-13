#include "code/instructions/instruction_encoding.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "binary_io/bytes.hpp"
#include "code/identifiers.hpp"
#include "code/operations/operation.hpp"
#include "code/operations/operation_registry.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

std::size_t OpcodeSize(OpId operation) noexcept {
  if (operation.Value() < 255) return 1;
  return operation.Value() < 255 + 128 ? 2 : 3;
}

std::size_t OperandSize(OperandKind kind) noexcept {
  if (kind == OperandKind::kStringLiteral) return sizeof(std::uintptr_t);
  return kind == OperandKind::kI8 || kind == OperandKind::kU8 ? 1 : 4;
}

void WriteUnsigned(std::span<std::byte> code, std::size_t& cursor, std::uintptr_t value, std::size_t width) {
  if (width == 1) {
    binary_io::WriteNative(code.subspan(cursor), static_cast<std::uint8_t>(value));
  } else if (width == 4) {
    binary_io::WriteNative(code.subspan(cursor), static_cast<std::uint32_t>(value));
  } else {
    binary_io::WriteNative(code.subspan(cursor), value);
  }
  cursor += width;
}

std::uint32_t ReadU32(std::span<const std::byte> code, std::size_t offset) {
  return binary_io::ReadNative<std::uint32_t>(code.subspan(offset));
}

void WriteOpcode(std::span<std::byte> code, std::size_t& cursor, OpId operation) {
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

OpId ReadOpcode(std::span<const std::byte> code, std::size_t& cursor, const OperationRegistry& registry) {
  return registry.Cast(DecodeOpcodeValue<true>([&]() {
    if (cursor >= code.size()) [[unlikely]] {
      throw diagnostics::Error("opcode extends past the current function body");
    }
    return std::to_integer<std::uint32_t>(code[cursor++]);
  }));
}

}  // namespace lama::code::detail
