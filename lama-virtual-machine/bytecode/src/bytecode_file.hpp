#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace lama {

struct BytecodeModule;

/** @brief Sections of a Lama .bc file with string offsets and encoded instructions. */
struct BytecodeFile {
  struct Header {
    std::array<std::byte, 4> magic{};
    std::int32_t version{};
    std::int32_t string_table_size{};
    std::int32_t globals_count{};
    std::int32_t imports_count{};
    std::int32_t public_symbols_count{};
  };

  struct Import {
    std::int32_t name_offset{};
  };

  struct PublicSymbol {
    enum class Flag : std::uint8_t {
      kFunction = 0,
      kGlobal = 1,
    };

    std::int32_t name_offset{};
    std::int32_t code_offset{};  ///< Code byte offset for a function or slot index for a global.
    Flag flag{Flag::kFunction};
  };

  Header header;
  std::vector<std::byte> string_table;
  std::vector<Import> imports;
  std::vector<PublicSymbol> public_symbols;
  std::vector<std::byte> code;
};

BytecodeFile LoadBytecodeFile(const std::filesystem::path& path);

void SaveBytecodeFile(const std::filesystem::path& path, const BytecodeFile& file);

/// Decodes operands and resolves offsets to instruction indices. Semantic checks belong to @ref
/// lama::ValidateBytecodeModule.
/// @pre The file satisfies the structural checks performed by @ref lama::LoadBytecodeFile().
BytecodeModule DecodeBytecodeModule(const BytecodeFile& file);

}  // namespace lama
