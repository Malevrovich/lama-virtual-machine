#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "distribution_bytecode/opcode.hpp"

namespace lama::distribution_bytecode::test {

// Builds file bytes without decoding or validating them, so tests can also encode malformed inputs.
class CodeBytes {
 public:
  void Op(Opcode opcode) { Byte(static_cast<std::uint8_t>(opcode)); }

  void CaptureKind(VariableKind kind) { Byte(static_cast<std::uint8_t>(kind)); }

  void Byte(std::uint8_t value) { bytes_.push_back(static_cast<std::byte>(value)); }

  void Int32(std::int32_t value) {
    auto bits = static_cast<std::uint32_t>(value);
    for (unsigned i = 0; i < 4; ++i) {
      Byte(static_cast<std::uint8_t>(bits & 0xffu));
      bits >>= 8;
    }
  }

  [[nodiscard]] std::span<const std::byte> View() const { return bytes_; }

 private:
  std::vector<std::byte> bytes_;
};

}  // namespace lama::distribution_bytecode::test
