#include "binary_writer.hpp"

#include <array>
#include <bit>
#include <format>
#include <stdexcept>

namespace lama::bytecode_loader {

BinaryWriter::BinaryWriter(std::FILE& output) : output_(output) {}

void BinaryWriter::WriteBytes(std::span<const std::byte> bytes, std::string_view field) {
  if (!bytes.empty() &&
      (std::fwrite(bytes.data(), 1, bytes.size(), &output_) != bytes.size() || std::ferror(&output_))) {
    throw std::runtime_error(std::format("cannot write {}", field));
  }
}

void BinaryWriter::WriteUint8(std::uint8_t value, std::string_view field) {
  const std::byte byte{value};
  WriteBytes(std::span{&byte, 1}, field);
}

void BinaryWriter::WriteInt32LE(std::int32_t value, std::string_view field) {
  std::array<std::byte, 4> bytes;
  auto bits = std::bit_cast<std::uint32_t>(value);
  for (std::byte& byte : bytes) {
    byte = static_cast<std::byte>(bits & 0xffu);
    bits >>= 8;
  }
  WriteBytes(bytes, field);
}

void BinaryWriter::Flush() {
  if (std::fflush(&output_) != 0) {
    throw std::runtime_error("cannot flush binary output");
  }
}

}  // namespace lama::bytecode_loader
