#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "bytecode_format/operands.hpp"
#include "bytecode_loader/string_table.hpp"
#include "diagnostics/error.hpp"

namespace lama {

/// @brief Owns the file sections of a Lama module, without an indexed instruction sequence.
///
/// Tables retain file order. Local function references are byte offsets from the start
/// of @ref lama::BytecodeModule::code; globals use module-local slots.
/// For imports and public symbols, record identifies the start of the entry in the original file, if known.
struct BytecodeModule {
  struct Import {
    std::string name;
    std::optional<diagnostics::FileOffset> record;
  };

  struct PublicSymbol {
    std::string name;
    std::variant<distribution_bytecode::CodeOffset, distribution_bytecode::GlobalSlot> target;
    std::optional<diagnostics::FileOffset> record;
  };

  std::int32_t version{};
  std::uint32_t globals_count{};
  bytecode_loader::StringTable strings;
  std::vector<Import> imports;
  std::vector<PublicSymbol> public_symbols;
  std::vector<std::byte> code;
};

/// @brief Reads the header, sections, strings, imports and exports, preserving encoded code bytes.
///
/// Checks magic, version, nonnegative header fields, section bounds, string termination,
/// symbol flags and the ranges of export offsets and slots. Code must be nonempty and
/// end in byte 0xFF. Instructions are read separately with @ref lama::distribution_bytecode::DecodeInstruction;
/// instruction boundaries, function semantics and symbol binding are not checked here.
///
/// @throws lama::diagnostics::Error On I/O errors or malformed file sections or names.
BytecodeModule LoadBytecodeModule(const std::filesystem::path& path);

}  // namespace lama
