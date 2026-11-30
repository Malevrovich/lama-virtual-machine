#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string_view>

namespace lama::bytecode_loader {

// The file handle must outlive the writer. Flush checks buffered write errors.
class BinaryWriter {
 public:
  explicit BinaryWriter(std::FILE& output);

  void WriteBytes(std::span<const std::byte> bytes, std::string_view field);
  void WriteUint8(std::uint8_t value, std::string_view field);
  void WriteInt32LE(std::int32_t value, std::string_view field);
  void Flush();

 private:
  std::FILE& output_;
};

}  // namespace lama::bytecode_loader
