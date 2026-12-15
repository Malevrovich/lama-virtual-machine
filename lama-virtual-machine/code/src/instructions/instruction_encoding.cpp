#include "code/instructions/instruction_encoding.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "binary_io/bytes.hpp"
#include "code/identifiers.hpp"
#include "code/operations/operation_registry.hpp"
#include "diagnostics/error.hpp"

namespace lama::code::detail {

std::size_t OpcodeSize(OpId operation) noexcept {
  if (operation.Value() < 255) return 1;
  return operation.Value() < 255 + 128 ? 2 : 3;
}

std::uint32_t ReadU32(std::span<const std::byte> code, std::size_t offset) {
  return binary_io::ReadNative<std::uint32_t>(code.subspan(offset));
}

void WriteOpcode(std::span<std::byte> code, std::size_t& cursor, OpId operation) {
  const auto write_byte = [&](std::uint32_t byte) {
    binary_io::WriteNative(code.subspan(cursor), static_cast<std::uint8_t>(byte));
    ++cursor;
  };
  const auto size = OpcodeSize(operation);
  if (size == 1) {
    write_byte(operation.Value());
    return;
  }
  write_byte(0xff);
  const auto extension = operation.Value() - 255;
  write_byte((extension & 0x7f) | (size == 3 ? 0x80 : 0));
  if (size == 3) write_byte(extension >> 7);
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
