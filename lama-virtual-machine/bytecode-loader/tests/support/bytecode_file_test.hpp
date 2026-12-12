#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "binary_io/bytes.hpp"
#include "bytecode_file.hpp"
#include "bytecode_file_writer.hpp"
#include "bytecode_format/opcode.hpp"
#include "bytecode_loader/bytecode_module.hpp"
#include "diagnostics/error.hpp"
#include "distribution_bytecode/instruction_decoder.hpp"

namespace lama::bytecode_loader::test {

using SymbolFlag = BytecodeFile::PublicSymbol::Flag;

class BytecodeFileTest : public testing::Test {
 protected:
  BytecodeFile file;
  BytecodeModule module;

  void SetUp() override;

  void TearDown() override;

  void SetUpWithSeed(const std::filesystem::path& relative_path);

  std::filesystem::path SaveFile(std::string_view name = "Malformed.bc") const;

  // Locate instructions in the seed before changing its layout.
  std::size_t Offset(distribution_bytecode::Opcode opcode) const;

  BytecodeFile::PublicSymbol& Export(SymbolFlag flag);

  std::size_t ClosureOffset(bool has_captures) const;

  void WriteInt32(std::size_t offset, std::int32_t value);

  void ExpectRejected(std::string_view reason, std::optional<std::size_t> truncate_to = {});

  BytecodeModule LoadSavedFile();

  virtual void ReadModule(const std::filesystem::path& path) const { LoadBytecodeModule(path); }

  void ExpectDecodeRejected(std::size_t offset, std::string_view reason);

 private:
  std::filesystem::path directory_;
};

inline void BytecodeFileTest::SetUp() { SetUpWithSeed("lama/cases/module-loading/ModuleLoading.bc"); }

inline void BytecodeFileTest::SetUpWithSeed(const std::filesystem::path& relative_path) {
  const char* root = std::getenv("LAMA_TEST_BYTECODE_DIR");
  ASSERT_NE(root, nullptr);
  const auto seed = std::filesystem::path(root) / relative_path;
  module = LoadBytecodeModule(seed);
  file = LoadBytecodeFile(seed);

  auto name = (std::filesystem::temp_directory_path() / "lama-malformed-XXXXXX").string();
  ASSERT_NE(mkdtemp(name.data()), nullptr);
  directory_ = name;
}

inline void BytecodeFileTest::TearDown() {
  if (!directory_.empty()) std::filesystem::remove_all(directory_);
}

inline std::filesystem::path BytecodeFileTest::SaveFile(std::string_view name) const {
  const auto path = directory_ / name;
  SaveBytecodeFile(path, file);
  return path;
}

inline std::size_t BytecodeFileTest::Offset(distribution_bytecode::Opcode opcode) const {
  for (std::size_t offset = 0; offset < module.code.size();) {
    const auto instruction = distribution_bytecode::DecodeInstruction(module.code, offset);
    if (module.code.at(offset) == static_cast<std::byte>(opcode)) return offset;
    offset = instruction.next_offset;
  }
  throw diagnostics::Error("expected opcode is missing from the seed module");
}

inline BytecodeFile::PublicSymbol& BytecodeFileTest::Export(SymbolFlag flag) {
  const auto it = std::ranges::find(file.public_symbols, flag, &BytecodeFile::PublicSymbol::flag);
  if (it == file.public_symbols.end()) throw diagnostics::Error("missing export in the seed module");
  return *it;
}

inline std::size_t BytecodeFileTest::ClosureOffset(bool has_captures) const {
  for (std::size_t offset = 0; offset < module.code.size();) {
    const auto instruction = distribution_bytecode::DecodeInstruction(module.code, offset);
    const auto* closure = std::get_if<distribution_bytecode::op::Closure>(&instruction.operation);
    if (closure && !closure->captures.empty() == has_captures) return offset;
    offset = instruction.next_offset;
  }
  throw diagnostics::Error("expected closure is missing from the seed module");
}

inline void BytecodeFileTest::WriteInt32(std::size_t offset, std::int32_t value) {
  if (offset > file.code.size() || sizeof(value) > file.code.size() - offset) {
    throw diagnostics::Error("int32 patch outside code section");
  }

  binary_io::WriteLittleEndian(std::span(file.code).subspan(offset), value);
}

inline void BytecodeFileTest::ExpectRejected(std::string_view reason, std::optional<std::size_t> truncate_to) {
  const auto path = SaveFile();
  if (truncate_to) std::filesystem::resize_file(path, *truncate_to);
  try {
    ReadModule(path);
    FAIL() << "Loaded malformed module; expected: " << reason;
  } catch (const diagnostics::Error& error) {
    EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
  }
}

inline BytecodeModule BytecodeFileTest::LoadSavedFile() { return LoadBytecodeModule(SaveFile()); }

inline void BytecodeFileTest::ExpectDecodeRejected(std::size_t offset, std::string_view reason) {
  const auto loaded = LoadBytecodeModule(SaveFile());
  try {
    distribution_bytecode::DecodeInstruction(loaded.code, offset);
    FAIL() << "Decoded malformed instruction; expected: " << reason;
  } catch (const diagnostics::Error& error) {
    EXPECT_NE(std::string_view(error.what()).find(reason), std::string_view::npos) << error.what();
  }
}

}  // namespace lama::bytecode_loader::test
