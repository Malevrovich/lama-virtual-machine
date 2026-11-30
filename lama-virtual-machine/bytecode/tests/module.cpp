#include "bytecode_file_test.hpp"

namespace lama::bytecode::test {
namespace {

using FileModule = BytecodeFileTest;

TEST_F(FileModule, PreservesCodeBytesAndExportByteOffsets) {
  EXPECT_EQ(module.code, file.code);
  EXPECT_EQ(module.globals_count, static_cast<std::uint32_t>(file.header.globals_count));
  ASSERT_EQ(module.public_symbols.size(), file.public_symbols.size());
  for (std::size_t i = 0; i < file.public_symbols.size(); ++i) {
    SCOPED_TRACE(i);
    const auto& raw = file.public_symbols[i];
    const auto& symbol = module.public_symbols[i];
    EXPECT_EQ(symbol.name, module.strings.Find(raw.name_offset).value());
    if (raw.flag == SymbolFlag::kFunction) {
      EXPECT_EQ(std::get<CodeOffset>(symbol.target).byte_offset, static_cast<std::uint32_t>(raw.code_offset));
    } else {
      EXPECT_EQ(std::get<GlobalSlot>(symbol.target).index, static_cast<std::uint32_t>(raw.code_offset));
    }
  }
  ASSERT_EQ(module.imports.size(), file.imports.size());
  for (std::size_t i = 0; i < file.imports.size(); ++i) {
    EXPECT_EQ(module.imports[i], module.strings.Find(file.imports[i].name_offset).value());
  }
}

TEST_F(FileModule, LoadingDoesNotBuildOrValidateAnInstructionSequence) {
  // The reader preserves even an unknown opcode and an export into an operand.
  const auto offset = Offset(Opcode::kConst);
  file.code[offset] = std::byte{0xfe};
  Export(SymbolFlag::kFunction).code_offset = static_cast<std::int32_t>(offset + 1);
  const auto loaded = LoadSavedFile();
  EXPECT_EQ(loaded.code, file.code);
  for (const auto& symbol : loaded.public_symbols) {
    if (const auto* target = std::get_if<CodeOffset>(&symbol.target)) EXPECT_EQ(target->byte_offset, offset + 1);
  }
}

TEST(StringTable, LooksUpSuffixesTerminatorsAndInvalidOffsets) {
  StringTable table;
  table.Append("hello lama");
  EXPECT_EQ(table.Find(6), "lama");
  EXPECT_EQ(table.Find(10), "");
  EXPECT_FALSE(table.Find(11));
  EXPECT_FALSE(table.Find(std::numeric_limits<std::uint32_t>::max()));
}

}  // namespace
}  // namespace lama::bytecode::test
