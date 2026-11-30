#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "bytecode_loader/string_table.hpp"
#include "distribution_bytecode/instructions/operands.hpp"

namespace lama {

/**
 * @brief Owns the file sections of a Lama module, without an indexed instruction sequence.
 *
 * Tables retain file order. Local function references are byte offsets from the start
 * of @ref lama::BytecodeModule::code; globals use module-local slots.
 */
struct BytecodeModule {
  struct PublicSymbol {
    std::string name;
    std::variant<distribution_bytecode::CodeOffset, distribution_bytecode::GlobalSlot> target;
  };

  std::int32_t version{};
  std::uint32_t globals_count{};
  bytecode_loader::StringTable strings;
  std::vector<std::string> imports;
  std::vector<PublicSymbol> public_symbols;
  std::vector<std::byte> code;
};

/**
 * @brief Reads the header, sections, strings, imports and exports, preserving encoded code bytes.
 *
 * Checks magic, version, nonnegative header fields, section bounds, string termination,
 * symbol flags and the ranges of export offsets and slots. Code must be nonempty and
 * end in byte 0xFF. Instructions are read separately with @ref lama::distribution_bytecode::DecodeInstruction;
 * instruction boundaries, function semantics and symbol binding are not checked here.
 *
 * @throws std::runtime_error On I/O errors or malformed file sections or names.
 */
BytecodeModule LoadBytecodeModule(const std::filesystem::path& path);

}  // namespace lama
