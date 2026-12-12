#include "bytecode_file.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>
#include <vector>

#include "binary_io.hpp"
#include "bytecode_format/opcode.hpp"
#include "diagnostics/error.hpp"

namespace lama {
namespace {

constexpr auto kHeaderSize = BytecodeFile::kHeaderSize;
constexpr std::size_t kImportSize = 4;
constexpr std::size_t kPublicSymbolSize = 9;
constexpr std::array kMagic{std::byte{'L'}, std::byte{'a'}, std::byte{'M'}, std::byte{'a'}};
constexpr std::int32_t kVersion = 1;

using SymbolFlag = BytecodeFile::PublicSymbol::Flag;

std::uint64_t GetFileSizeAndRewind(std::FILE& input) {
  if (std::fseek(&input, 0, SEEK_END) != 0) {
    throw diagnostics::Error("cannot seek in bytecode file");
  }
  const auto size = std::ftell(&input);
  if (size < 0 || std::fseek(&input, 0, SEEK_SET) != 0) {
    throw diagnostics::Error("cannot seek in bytecode file");
  }
  return static_cast<std::uint64_t>(size);
}

std::vector<std::byte> ReadByteSection(bytecode_loader::BinaryReader& reader, std::uint64_t size,
                                       std::string_view section) {
  std::vector<std::byte> bytes;
  if (size > bytes.max_size()) {
    throw diagnostics::Error("{} is too large to read", section);
  }

  bytes.resize(static_cast<std::size_t>(size));
  reader.ReadBytes(bytes, section);
  return bytes;
}

BytecodeFile::Header ReadHeader(bytecode_loader::BinaryReader& reader) {
  BytecodeFile::Header header;
  reader.ReadBytes(header.magic, "header magic");
  if (header.magic != kMagic) throw diagnostics::Error("invalid bytecode magic (expected LaMa)");

  header.version = reader.ReadInt32LE("version");
  if (header.version != kVersion) throw diagnostics::Error("unsupported bytecode version: {}", header.version);

  const auto count = [&](std::string_view field) {
    const auto value = reader.ReadInt32LE(field);
    if (value < 0) throw diagnostics::Error("negative {} in header: {}", field, value);
    return value;
  };
  header.string_table_size = count("string_table_size");
  header.globals_count = count("globals_count");
  header.imports_count = count("imports_count");
  header.public_symbols_count = count("public_symbols_count");
  return header;
}

std::uint64_t GetCodeSectionSize(const BytecodeFile::Header& header, std::uint64_t remaining) {
  const diagnostics::FileOffset end{kHeaderSize + remaining};
  const auto consume_section = [&](std::uint64_t size, std::string_view section) {
    if (size > remaining) {
      throw diagnostics::Error("truncated {} (expected {} bytes, {} remain)", section, size, remaining).At(end);
    }
    remaining -= size;
  };

  consume_section(static_cast<std::uint64_t>(header.string_table_size), "string table");
  consume_section(static_cast<std::uint64_t>(header.imports_count) * kImportSize, "imports section");
  consume_section(static_cast<std::uint64_t>(header.public_symbols_count) * kPublicSymbolSize,
                  "public symbols section");

  if (remaining == 0) {
    throw diagnostics::Error("missing code section").At(end);
  }
  return remaining;
}

void CheckNameOffset(std::int32_t offset, std::int32_t string_table_size, std::string_view entry, std::int32_t index) {
  if (offset < 0 || offset >= string_table_size) {
    throw diagnostics::Error("{} {} has a name offset outside the string table: {}", entry, index, offset);
  }
}

std::vector<BytecodeFile::Import> ReadImports(bytecode_loader::BinaryReader& reader,
                                              const BytecodeFile::Header& header) {
  std::vector<BytecodeFile::Import> imports;
  imports.reserve(static_cast<std::size_t>(header.imports_count));

  for (std::int32_t i = 0; i < header.imports_count; ++i) {
    const auto start = reader.Position();
    const auto name_offset = reader.ReadInt32LE("import name offset");
    CheckNameOffset(name_offset, header.string_table_size, "import", i);
    imports.push_back({.name_offset = name_offset, .file_offset = start});
  }
  return imports;
}

std::vector<BytecodeFile::PublicSymbol> ReadPublicSymbols(bytecode_loader::BinaryReader& reader,
                                                          const BytecodeFile::Header& header, std::uint64_t code_size) {
  std::vector<BytecodeFile::PublicSymbol> symbols;
  symbols.reserve(static_cast<std::size_t>(header.public_symbols_count));

  for (std::int32_t i = 0; i < header.public_symbols_count; ++i) {
    const auto start = reader.Position();
    const auto name_offset = reader.ReadInt32LE("public symbol name offset");
    CheckNameOffset(name_offset, header.string_table_size, "public symbol", i);
    const diagnostics::FileOffset target{reader.Position()};
    const auto code_offset = reader.ReadInt32LE("public symbol code offset");
    const auto raw_flag = reader.ReadUint8("public symbol flag");

    const auto flag = static_cast<SymbolFlag>(raw_flag);
    switch (flag) {
      case SymbolFlag::kFunction:
        if (code_offset < 0 || static_cast<std::uint64_t>(code_offset) >= code_size - 1) {
          throw diagnostics::Error("public symbol {} has a function offset outside the code: {}", i, code_offset)
              .At(target);
        }
        break;

      case SymbolFlag::kGlobal:
        if (code_offset < 0 || code_offset >= header.globals_count) {
          throw diagnostics::Error("public symbol {} has an invalid global index: {}", i, code_offset).At(target);
        }
        break;

      default:
        throw diagnostics::Error("public symbol {} has invalid flag: {}", i, raw_flag);
    }

    symbols.push_back({.name_offset = name_offset, .code_offset = code_offset, .flag = flag, .file_offset = start});
  }
  return symbols;
}

std::vector<std::byte> ReadCodeSection(bytecode_loader::BinaryReader& reader, std::uint64_t code_size) {
  auto code = ReadByteSection(reader, code_size, "code section");
  if (code.back() != static_cast<std::byte>(distribution_bytecode::Opcode::kEof)) {
    throw diagnostics::Error("code section must end with byte 0xFF").At(diagnostics::FileOffset{reader.Position() - 1});
  }
  return code;
}

}  // namespace

BytecodeFile LoadBytecodeFile(const std::filesystem::path& path) {
  bytecode_loader::BinaryFile input;
  std::uint64_t file_size;
  try {
    input = bytecode_loader::OpenBinaryFile(path);
    file_size = GetFileSizeAndRewind(*input);
  } catch (diagnostics::Error& error) {
    error.AddFrame(diagnostics::Stage::kLoading, {.file = diagnostics::FileLocation{path}});
    throw;
  }

  bytecode_loader::BinaryReader reader(*input);
  try {
    if (file_size < kHeaderSize) throw diagnostics::Error("truncated bytecode header");
    const auto header = ReadHeader(reader);
    const auto code_size = GetCodeSectionSize(header, file_size - kHeaderSize);

    return {
        .header = header,
        .string_table = ReadByteSection(reader, static_cast<std::uint64_t>(header.string_table_size), "string table"),
        .imports = ReadImports(reader, header),
        .public_symbols = ReadPublicSymbols(reader, header, code_size),
        .code = ReadCodeSection(reader, code_size),
    };
  } catch (diagnostics::Error& error) {
    const auto stage = std::ferror(input.get()) || std::feof(input.get()) ? diagnostics::Stage::kLoading
                                                                          : diagnostics::Stage::kDecoding;
    error.AddFrame<diagnostics::FileOffset>(stage, [&](auto field) {
      const auto current = file_size < kHeaderSize ? file_size : reader.FieldStart();
      return diagnostics::Location{
          .file = diagnostics::FileLocation{path, field.value_or(diagnostics::FileOffset{current})}};
    });
    throw;
  }
}

}  // namespace lama
