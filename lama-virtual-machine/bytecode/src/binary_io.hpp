#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <span>
#include <string_view>

namespace lama::bytecode {

enum class FileMode { kRead, kWrite };

struct BinaryFileCloser {
  void operator()(std::FILE* file) const noexcept;
};

using BinaryFile = std::unique_ptr<std::FILE, BinaryFileCloser>;

BinaryFile OpenBinaryFile(const std::filesystem::path& path, FileMode mode);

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

}  // namespace lama::bytecode
