#include "binary_io.hpp"

#include <array>
#include <bit>
#include <format>
#include <stdexcept>

namespace lama::bytecode {

void BinaryFileCloser::operator()(std::FILE* file) const noexcept {
  std::fclose(file);
}

BinaryFile OpenBinaryFile(const std::filesystem::path& path, FileMode mode) {
  const bool reading = mode == FileMode::kRead;
  BinaryFile file(std::fopen(path.c_str(), reading ? "rb" : "wb"));
  if (!file) {
    throw std::runtime_error(reading ? "cannot open bytecode file for reading"
                                     : "cannot open bytecode file for writing");
  }
  return file;
}

BinaryReader::BinaryReader(std::FILE& input) : input_(input) {}

void BinaryReader::ReadBytes(std::span<std::byte> bytes,
                             std::string_view field) {
  if (!bytes.empty() &&
      std::fread(bytes.data(), 1, bytes.size(), &input_) != bytes.size()) {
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

BinaryWriter::BinaryWriter(std::FILE& output) : output_(output) {}

void BinaryWriter::WriteBytes(std::span<const std::byte> bytes,
                              std::string_view field) {
  if (!bytes.empty() &&
      (std::fwrite(bytes.data(), 1, bytes.size(), &output_) != bytes.size() ||
       std::ferror(&output_))) {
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

}  // namespace lama::bytecode
