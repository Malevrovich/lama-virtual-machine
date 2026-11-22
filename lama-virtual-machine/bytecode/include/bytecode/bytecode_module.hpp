#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <variant>
#include <vector>

#include "bytecode/instruction_sequence.hpp"
#include "bytecode/string_table.hpp"

namespace lama {

/**
 * @brief Decoded Lama bytecode module that owns its strings and instructions.
 *
 * Tables and instructions retain file order, including the final EOF instruction.
 * References by index or offset remain valid when the module is copied or moved.
 */
struct BytecodeModule {
  struct PublicSymbol {
    std::string name;
    std::variant<bytecode::InstructionIndex, bytecode::GlobalSlot> target;
  };

  std::int32_t version{};
  std::uint32_t globals_count{};
  bytecode::StringTable strings;
  std::vector<std::string> imports;
  std::vector<PublicSymbol> public_symbols;
  bytecode::InstructionSequence code;

  /// @brief Writes module metadata, the string table, imports, exports and code.
  void Dump(std::ostream& out) const;
};

/**
 * Checks function boundaries, jump and call destinations, slot indices, closure captures, string references and
 * exports.
 * @throws std::runtime_error If the decoded module violates a bytecode rule.
 */
void ValidateBytecodeModule(const BytecodeModule& module);

/**
 * @brief Loads a Lama .bc module and resolves local code targets to instruction indices, then calls @ref
 * lama::ValidateBytecodeModule.
 *
 * - The 24-byte header has `LaMa` magic, version 1, and nonnegative sizes and counts.
 * - The declared sections fit in the file. The code section is nonempty and ends with the EOF instruction (`0xFF`).
 * - String table entries are NUL-terminated. Import names, public symbol names and string operands
 *   reference byte offsets within that table.
 * - Public symbol flags are `0` (function) or `1` (global). Function offsets are in `[0, code_size - 1)`
 *   and point to function entries. Global indices are in `[0, globals_count)`.
 * - Instructions have recognized opcodes and complete operands. Local jump, call and closure targets
 *   must fall on instruction boundaries valid for the corresponding operation.
 * - Each function starts with BEGIN or BEGIN_CLOSURE and closes with END before the next function or EOF.
 *   Jumps stay inside their function, after its entry and up to and including its END.
 *
 * @throws std::runtime_error On I/O errors or malformed bytecode.
 */
BytecodeModule LoadBytecodeModule(const std::filesystem::path& path);

}  // namespace lama
