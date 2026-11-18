#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lama {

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
    std::int32_t code_offset{};
    Flag flag{Flag::kFunction};
  };

  Header header;
  std::vector<std::byte> string_table;
  std::vector<Import> imports;
  std::vector<PublicSymbol> public_symbols;
  std::vector<std::byte> code;
};

}  // namespace lama
