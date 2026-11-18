#include "bytecode/bytecode_parser.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "binary_io.hpp"

namespace lama {
namespace {

constexpr std::size_t kHeaderSize = 24;
constexpr std::size_t kImportSize = 4;
constexpr std::size_t kPublicSymbolSize = 9;
constexpr std::array kMagic{std::byte{'L'}, std::byte{'a'}, std::byte{'M'},
                            std::byte{'a'}};
constexpr std::int32_t kVersion = 1;
constexpr std::byte kEofOpcode{0xff};

using SymbolFlag = BytecodeFile::PublicSymbol::Flag;

std::uint64_t GetFileSizeAndRewind(std::FILE& input) {
  if (std::fseek(&input, 0, SEEK_END) != 0) {
    throw std::runtime_error("cannot seek in bytecode file");
  }
  const auto size = std::ftell(&input);
  if (size < 0 || std::fseek(&input, 0, SEEK_SET) != 0) {
    throw std::runtime_error("cannot seek in bytecode file");
  }
  return static_cast<std::uint64_t>(size);
}

std::vector<std::byte> ReadByteSection(bytecode::BinaryReader& reader,
                                       std::uint64_t size,
                                       std::string_view section) {
  std::vector<std::byte> bytes;
  if (size > bytes.max_size()) {
    throw std::runtime_error(std::format("{} is too large to read", section));
  }

  bytes.resize(static_cast<std::size_t>(size));
  reader.ReadBytes(bytes, section);
  return bytes;
}

void CheckNonNegative(std::int32_t value, std::string_view field) {
  if (value < 0) {
    throw std::runtime_error(
        std::format("negative {} in header: {}", field, value));
  }
}

BytecodeFile::Header ReadHeader(bytecode::BinaryReader& reader) {
  BytecodeFile::Header header;
  reader.ReadBytes(header.magic, "header magic");
  if (header.magic != kMagic) {
    throw std::runtime_error("invalid bytecode magic (expected LaMa)");
  }

  header.version = reader.ReadInt32LE("version");
  if (header.version != kVersion) {
    throw std::runtime_error(
        std::format("unsupported bytecode version: {}", header.version));
  }

  header.string_table_size = reader.ReadInt32LE("string_table_size");
  header.globals_count = reader.ReadInt32LE("globals_count");
  header.imports_count = reader.ReadInt32LE("imports_count");
  header.public_symbols_count = reader.ReadInt32LE("public_symbols_count");

  CheckNonNegative(header.string_table_size, "string_table_size");
  CheckNonNegative(header.globals_count, "globals_count");
  CheckNonNegative(header.imports_count, "imports_count");
  CheckNonNegative(header.public_symbols_count, "public_symbols_count");
  return header;
}

std::uint64_t GetCodeSectionSize(const BytecodeFile::Header& header,
                                 std::uint64_t remaining) {
  const auto consume_section = [&remaining](std::uint64_t size,
                                            std::string_view section) {
    if (size > remaining) {
      throw std::runtime_error(
          std::format("truncated {} (expected {} bytes, {} remain)", section,
                      size, remaining));
    }
    remaining -= size;
  };

  consume_section(static_cast<std::uint64_t>(header.string_table_size),
                  "string table");
  consume_section(
      static_cast<std::uint64_t>(header.imports_count) * kImportSize,
      "imports section");
  consume_section(static_cast<std::uint64_t>(header.public_symbols_count) *
                      kPublicSymbolSize,
                  "public symbols section");

  if (remaining == 0) {
    throw std::runtime_error("missing code section");
  }
  return remaining;
}

void CheckNameOffset(std::int32_t offset, std::int32_t string_table_size,
                     std::string_view entry, std::int32_t index) {
  if (offset < 0 || offset >= string_table_size) {
    throw std::runtime_error(
        std::format("{} {} has a name offset outside the string table: {}",
                    entry, index, offset));
  }
}

std::vector<BytecodeFile::Import> ReadImports(
    bytecode::BinaryReader& reader, const BytecodeFile::Header& header) {
  std::vector<BytecodeFile::Import> imports;
  imports.reserve(static_cast<std::size_t>(header.imports_count));

  for (std::int32_t i = 0; i < header.imports_count; ++i) {
    const auto name_offset = reader.ReadInt32LE("import name offset");
    CheckNameOffset(name_offset, header.string_table_size, "import", i);
    imports.push_back({.name_offset = name_offset});
  }
  return imports;
}

std::vector<BytecodeFile::PublicSymbol> ReadPublicSymbols(
    bytecode::BinaryReader& reader, const BytecodeFile::Header& header,
    std::uint64_t code_size) {
  std::vector<BytecodeFile::PublicSymbol> symbols;
  symbols.reserve(static_cast<std::size_t>(header.public_symbols_count));

  for (std::int32_t i = 0; i < header.public_symbols_count; ++i) {
    const auto name_offset = reader.ReadInt32LE("public symbol name offset");
    const auto code_offset = reader.ReadInt32LE("public symbol code offset");
    const auto raw_flag = reader.ReadUint8("public symbol flag");

    CheckNameOffset(name_offset, header.string_table_size, "public symbol", i);

    const auto flag = static_cast<SymbolFlag>(raw_flag);
    switch (flag) {
      case SymbolFlag::kFunction:
        if (code_offset < 0 ||
            static_cast<std::uint64_t>(code_offset) >= code_size - 1) {
          throw std::runtime_error(std::format(
              "public symbol {} has a function offset outside the code: {}", i,
              code_offset));
        }
        break;

      case SymbolFlag::kGlobal:
        if (code_offset < 0 || code_offset >= header.globals_count) {
          throw std::runtime_error(
              std::format("public symbol {} has an invalid global index: {}", i,
                          code_offset));
        }
        break;

      default:
        throw std::runtime_error(
            std::format("public symbol {} has invalid flag: {}", i, raw_flag));
    }

    symbols.push_back(
        {.name_offset = name_offset, .code_offset = code_offset, .flag = flag});
  }
  return symbols;
}

std::vector<std::byte> ReadCodeSection(bytecode::BinaryReader& reader,
                                       std::uint64_t code_size) {
  auto code = ReadByteSection(reader, code_size, "code section");
  if (code.back() != kEofOpcode) {
    throw std::runtime_error("code section must end with byte 0xFF");
  }
  return code;
}

}  // namespace

BytecodeFile LoadBytecodeFile(const std::filesystem::path& path) {
  const auto input = bytecode::OpenBinaryFile(path, bytecode::FileMode::kRead);
  const auto file_size = GetFileSizeAndRewind(*input);
  if (file_size < kHeaderSize) {
    throw std::runtime_error("truncated bytecode header");
  }

  bytecode::BinaryReader reader(*input);
  const auto header = ReadHeader(reader);
  const auto code_size = GetCodeSectionSize(header, file_size - kHeaderSize);

  return {
      .header = header,
      .string_table = ReadByteSection(
          reader, static_cast<std::uint64_t>(header.string_table_size),
          "string table"),
      .imports = ReadImports(reader, header),
      .public_symbols = ReadPublicSymbols(reader, header, code_size),
      .code = ReadCodeSection(reader, code_size),
  };
}

void SaveBytecodeFile(const std::filesystem::path& path,
                      const BytecodeFile& file) {
  const auto output =
      bytecode::OpenBinaryFile(path, bytecode::FileMode::kWrite);
  bytecode::BinaryWriter writer(*output);

  const auto& header = file.header;
  writer.WriteBytes(header.magic, "magic");
  writer.WriteInt32LE(header.version, "version");
  writer.WriteInt32LE(header.string_table_size, "string_table_size");
  writer.WriteInt32LE(header.globals_count, "globals_count");
  writer.WriteInt32LE(header.imports_count, "imports_count");
  writer.WriteInt32LE(header.public_symbols_count, "public_symbols_count");

  writer.WriteBytes(file.string_table, "string table");

  for (const auto& import : file.imports) {
    writer.WriteInt32LE(import.name_offset, "import name offset");
  }

  for (const auto& symbol : file.public_symbols) {
    writer.WriteInt32LE(symbol.name_offset, "public symbol name offset");
    writer.WriteInt32LE(symbol.code_offset, "public symbol code offset");
    writer.WriteUint8(static_cast<std::uint8_t>(symbol.flag),
                      "public symbol flag");
  }

  writer.WriteBytes(file.code, "code section");
  writer.Flush();
}

}  // namespace lama
