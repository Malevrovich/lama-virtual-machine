#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <span>
#include <string_view>

namespace lama::bytecode_loader {

struct BinaryFileCloser {
  void operator()(std::FILE* file) const noexcept;
};

using BinaryFile = std::unique_ptr<std::FILE, BinaryFileCloser>;

BinaryFile OpenBinaryFile(const std::filesystem::path& path);

// The file handle must outlive the reader.
class BinaryReader {
 public:
  explicit BinaryReader(std::FILE& input);

  void ReadBytes(std::span<std::byte> bytes, std::string_view field);
  std::uint8_t ReadUint8(std::string_view field);
  std::int32_t ReadInt32LE(std::string_view field);

 private:
  std::FILE& input_;
};

}  // namespace lama::bytecode_loader
