#include "bytecode_file_writer.hpp"

#include <cstdio>

#include "binary_io.hpp"
#include "binary_writer.hpp"
#include "diagnostics/error.hpp"

namespace lama {

void SaveBytecodeFile(const std::filesystem::path& path, const BytecodeFile& file) {
  const bytecode_loader::BinaryFile output(std::fopen(path.c_str(), "wb"));
  if (!output) throw diagnostics::Error("cannot open bytecode file for writing");
  bytecode_loader::BinaryWriter writer(*output);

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
    writer.WriteUint8(static_cast<std::uint8_t>(symbol.flag), "public symbol flag");
  }

  writer.WriteBytes(file.code, "code section");
  writer.Flush();
}

}  // namespace lama
