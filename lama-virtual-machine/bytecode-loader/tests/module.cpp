#include "bytecode_file_test.hpp"

namespace lama::bytecode_loader::test {
namespace {

using ModuleSmoke = BytecodeFileTest;

TEST_F(ModuleSmoke, LoadsCodeAndSymbolTables) {
  EXPECT_EQ(module.code, file.code);
  EXPECT_EQ(module.globals_count, static_cast<std::uint32_t>(file.header.globals_count));
  EXPECT_EQ(module.public_symbols.size(), file.public_symbols.size());
  ASSERT_EQ(module.imports.size(), file.imports.size());
  ASSERT_FALSE(module.imports.empty());
  EXPECT_EQ(module.imports.front(), module.strings.Find(file.imports.front().name_offset).value());
}

}  // namespace
}  // namespace lama::bytecode_loader::test
