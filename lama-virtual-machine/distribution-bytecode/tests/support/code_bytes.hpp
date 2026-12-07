#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <vector>

#include "binary_io/bytes.hpp"
#include "bytecode_format/opcode.hpp"
#include "bytecode_format/operands.hpp"

namespace lama::distribution_bytecode::test {

class CodeBytes {
 public:
  void Op(Opcode opcode, std::initializer_list<std::int32_t> operands = {});

  void CaptureKind(VariableKind kind) { Byte(static_cast<std::uint8_t>(kind)); }

  void Byte(std::uint8_t value) { bytes_.push_back(static_cast<std::byte>(value)); }

  void Int32(std::int32_t value);

  [[nodiscard]] std::span<const std::byte> View() const noexcept { return bytes_; }

 private:
  std::vector<std::byte> bytes_;
};

inline void CodeBytes::Op(Opcode opcode, std::initializer_list<std::int32_t> operands) {
  Byte(static_cast<std::uint8_t>(opcode));
  for (const auto operand : operands) Int32(operand);
}

inline void CodeBytes::Int32(std::int32_t value) {
  const auto offset = bytes_.size();
  bytes_.resize(offset + sizeof(value));
  binary_io::WriteLittleEndian(std::span(bytes_).subspan(offset), value);
}

}  // namespace lama::distribution_bytecode::test
