#include "binary_writer.hpp"

#include <array>

#include "binary_io/bytes.hpp"
#include "diagnostics/error.hpp"

namespace lama::bytecode_loader {

BinaryWriter::BinaryWriter(std::FILE& output) : output_(output) {}

void BinaryWriter::WriteBytes(std::span<const std::byte> bytes, std::string_view field) {
  if (!bytes.empty() &&
      (std::fwrite(bytes.data(), 1, bytes.size(), &output_) != bytes.size() || std::ferror(&output_))) {
    throw diagnostics::Error("cannot write {}", field);
  }
}

void BinaryWriter::WriteUint8(std::uint8_t value, std::string_view field) {
  std::byte byte;
  binary_io::WriteNative(std::span{&byte, 1}, value);
  WriteBytes(std::span{&byte, 1}, field);
}

void BinaryWriter::WriteInt32LE(std::int32_t value, std::string_view field) {
  std::array<std::byte, 4> bytes;
  binary_io::WriteLittleEndian(bytes, value);
  WriteBytes(bytes, field);
}

void BinaryWriter::Flush() {
  if (std::fflush(&output_) != 0) {
    throw diagnostics::Error("cannot flush binary output");
  }
}

}  // namespace lama::bytecode_loader
