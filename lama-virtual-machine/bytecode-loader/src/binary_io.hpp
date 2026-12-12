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

class BinaryReader {
 public:
  explicit BinaryReader(std::FILE& input);

  std::uint64_t Position() const noexcept { return position_; }
  std::uint64_t FieldStart() const noexcept { return field_start_; }

  void ReadBytes(std::span<std::byte> bytes, std::string_view field);
  std::uint8_t ReadUint8(std::string_view field);
  std::int32_t ReadInt32LE(std::string_view field);

 private:
  std::FILE& input_;
  std::uint64_t position_{};
  std::uint64_t field_start_{};
};

}  // namespace lama::bytecode_loader
