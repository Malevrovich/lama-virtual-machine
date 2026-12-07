#include "bytecode_loader/bytecode_module.hpp"

#include <algorithm>
#include <span>
#include <utility>

#include "bytecode_file.hpp"
#include "diagnostics/program_error.hpp"

namespace lama {
namespace {
using namespace bytecode_loader;

StringTable DecodeStringTable(std::span<const std::byte> bytes) {
  StringTable table;
  while (!bytes.empty()) {
    const auto end = std::ranges::find(bytes, std::byte{0});
    if (end == bytes.end()) {
      throw diagnostics::ProgramError("unterminated entry in string table");
    }
    const auto size = static_cast<std::size_t>(end - bytes.begin());
    table.Append(std::string(reinterpret_cast<const char*>(bytes.data()), size));
    bytes = bytes.subspan(size + 1);
  }
  return table;
}

std::string ReadName(const StringTable& strings, std::int32_t offset) {
  return std::string(strings.Find(static_cast<std::uint32_t>(offset)).value());
}

void ReadSymbols(BytecodeModule& module, const BytecodeFile& file) {
  for (const auto& import : file.imports) {
    module.imports.push_back(ReadName(module.strings, import.name_offset));
  }
  for (const auto& symbol : file.public_symbols) {
    BytecodeModule::PublicSymbol entry{ReadName(module.strings, symbol.name_offset), {}};
    if (symbol.flag == BytecodeFile::PublicSymbol::Flag::kGlobal) {
      entry.target = distribution_bytecode::GlobalSlot{static_cast<std::uint32_t>(symbol.code_offset)};
    } else {
      entry.target = distribution_bytecode::CodeOffset{static_cast<std::uint32_t>(symbol.code_offset)};
    }
    module.public_symbols.push_back(std::move(entry));
  }
}
}  // namespace

BytecodeModule LoadBytecodeModule(const std::filesystem::path& path) {
  auto file = LoadBytecodeFile(path);
  BytecodeModule module;
  module.version = file.header.version;
  module.globals_count = static_cast<std::uint32_t>(file.header.globals_count);
  module.strings = DecodeStringTable(file.string_table);
  module.code = std::move(file.code);
  ReadSymbols(module, file);
  return module;
}

}  // namespace lama
