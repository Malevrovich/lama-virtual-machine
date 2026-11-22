#include "bytecode/bytecode_module.hpp"

#include <algorithm>
#include <format>
#include <span>
#include <stdexcept>
#include <utility>

#include "bytecode_file.hpp"
#include "instruction_decoder.hpp"

namespace lama {
namespace {
using namespace bytecode;

StringTable DecodeStringTable(std::span<const std::byte> bytes) {
  StringTable table;
  while (!bytes.empty()) {
    const auto end = std::ranges::find(bytes, std::byte{0});
    if (end == bytes.end()) {
      throw std::runtime_error("unterminated entry in string table");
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
      entry.target = GlobalSlot{static_cast<std::uint32_t>(symbol.code_offset)};
    } else {
      const auto it = module.code.FindByOffset(symbol.code_offset);
      if (it == module.code.end()) {
        throw std::runtime_error(std::format("public function {} at {} does not point to an instruction boundary",
                                             entry.name, symbol.code_offset));
      }
      entry.target = InstructionIndex{static_cast<std::size_t>(it - module.code.begin())};
    }
    module.public_symbols.push_back(std::move(entry));
  }
}
}  // namespace

BytecodeModule DecodeBytecodeModule(const BytecodeFile& file) {
  BytecodeModule module;
  module.version = file.header.version;
  module.globals_count = static_cast<std::uint32_t>(file.header.globals_count);
  module.strings = DecodeStringTable(file.string_table);
  module.code = bytecode::DecodeInstructions(file.code);
  ReadSymbols(module, file);
  return module;
}

BytecodeModule LoadBytecodeModule(const std::filesystem::path& path) {
  auto module = DecodeBytecodeModule(LoadBytecodeFile(path));
  ValidateBytecodeModule(module);
  return module;
}

}  // namespace lama
