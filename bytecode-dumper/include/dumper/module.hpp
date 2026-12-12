#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "bytecode_loader/bytecode_module.hpp"
#include "dumper/instruction_sequence.hpp"

namespace lama::dumper {

/// @brief Dumper-owned module with local code references resolved to instruction indices.
struct Module {
  struct PublicSymbol {
    std::string name;
    std::variant<InstructionIndex, GlobalSlot> target;
    std::optional<diagnostics::FileOffset> record;
  };

  std::int32_t version{};
  std::uint32_t globals_count{};
  bytecode_loader::StringTable strings;
  std::vector<BytecodeModule::Import> imports;
  std::vector<PublicSymbol> public_symbols;
  InstructionSequence code;

  /// @brief Writes metadata, strings, imports, exports and the instruction listing.
  void Dump(std::ostream& out) const;
};

/// @brief Builds the indexed listing using @ref lama::distribution_bytecode::DecodeInstruction.
/// @throws lama::diagnostics::Error On malformed instructions, missing/followed EOF or a target
/// that does not point to an instruction boundary.
Module DecodeModule(const BytecodeModule& module);

/// @brief Checks the indexed model's function boundaries, slots, targets, captures, strings and exports.
/// @throws lama::diagnostics::Error If the module violates a checked bytecode rule.
void ValidateModule(const Module& module);

/// @brief Reads, decodes and validates a module for dumping.
Module LoadModule(const std::filesystem::path& path);

}  // namespace lama::dumper
