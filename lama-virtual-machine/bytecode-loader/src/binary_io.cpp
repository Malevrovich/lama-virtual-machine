#include "binary_io.hpp"

#include <array>
#include <bit>
#include <format>
#include <stdexcept>

namespace lama::bytecode_loader {

void BinaryFileCloser::operator()(std::FILE* file) const noexcept { std::fclose(file); }

BinaryFile OpenBinaryFile(const std::filesystem::path& path) {
  BinaryFile file(std::fopen(path.c_str(), "rb"));
  if (!file) {
    throw std::runtime_error("cannot open bytecode file for reading");
  }
  return file;
}

BinaryReader::BinaryReader(std::FILE& input) : input_(input) {}

void BinaryReader::ReadBytes(std::span<std::byte> bytes, std::string_view field) {
  if (!bytes.empty() && std::fread(bytes.data(), 1, bytes.size(), &input_) != bytes.size()) {
    throw std::runtime_error(std::format("cannot read {}", field));
  }
}

std::uint8_t BinaryReader::ReadUint8(std::string_view field) {
  std::byte byte;
  ReadBytes(std::span{&byte, 1}, field);
  return std::to_integer<std::uint8_t>(byte);
}

std::int32_t BinaryReader::ReadInt32LE(std::string_view field) {
  std::array<std::byte, 4> bytes;
  ReadBytes(bytes, field);

  std::uint32_t bits = 0;
  for (auto it = bytes.rbegin(); it != bytes.rend(); ++it) {
    bits = (bits << 8) | std::to_integer<std::uint32_t>(*it);
  }
  return std::bit_cast<std::int32_t>(bits);
}

}  // namespace lama::bytecode_loader
