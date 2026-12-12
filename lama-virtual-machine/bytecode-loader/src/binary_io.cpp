#include "binary_io.hpp"

#include <array>

#include "binary_io/bytes.hpp"
#include "diagnostics/error.hpp"

namespace lama::bytecode_loader {

void BinaryFileCloser::operator()(std::FILE* file) const noexcept { std::fclose(file); }

BinaryFile OpenBinaryFile(const std::filesystem::path& path) {
  BinaryFile file(std::fopen(path.c_str(), "rb"));
  if (!file) {
    throw diagnostics::Error("cannot open bytecode file for reading");
  }
  return file;
}

BinaryReader::BinaryReader(std::FILE& input) : input_(input) {}

void BinaryReader::ReadBytes(std::span<std::byte> bytes, std::string_view field) {
  field_start_ = position_;
  if (!bytes.empty() && std::fread(bytes.data(), 1, bytes.size(), &input_) != bytes.size()) {
    throw diagnostics::Error("cannot read {}", field);
  }
  position_ += bytes.size();
}

std::uint8_t BinaryReader::ReadUint8(std::string_view field) {
  std::byte byte;
  ReadBytes(std::span{&byte, 1}, field);
  return binary_io::ReadNative<std::uint8_t>(std::span{&byte, 1});
}

std::int32_t BinaryReader::ReadInt32LE(std::string_view field) {
  std::array<std::byte, 4> bytes;
  ReadBytes(bytes, field);

  return binary_io::ReadLittleEndian<std::int32_t>(bytes);
}

}  // namespace lama::bytecode_loader
