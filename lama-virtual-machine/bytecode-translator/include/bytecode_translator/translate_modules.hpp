#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "bytecode_loader/bytecode_module.hpp"
#include "code/functions/function_update.hpp"
#include "code/identifiers.hpp"
#include "code/program_context.hpp"

namespace lama::bytecode_translator {

/// @brief Owns a module and its import name for translation.
struct ModuleTranslationInput {
  std::string name;
  BytecodeModule module;
  std::uint32_t globals_base{};
};

struct TranslatedModules {
  /// @brief One function at code offset zero per input module, in input order.
  std::vector<code::FunctionId> entries;
  /// @brief All bytecode and native targets to publish together before running any entry.
  std::vector<code::FunctionUpdate> updates;
};

/// @brief Translates and links modules into a batch of function updates.
/// Functions and globals resolve independently from direct imports in file order. The first match wins.
/// Runtime globals are visible after the direct imports, even without an explicit Std import.
/// Native adapters from @ref lama::stdlib::StdFunctions are registered once when Std is imported.
/// Each module with globals must have its own allocated range.
/// On success, moves all string table entries into the program's literal pool in input order.
/// Translation and linking failures leave the string tables and literal pool intact.
/// Reserved function IDs and capture plans already appended to @ref lama::code::CapturePlanPool are retained.
/// @throws lama::diagnostics::Error For invalid inputs, unresolved targets or insufficient literal capacity,
/// with the module, file code offset and source line when known.
TranslatedModules TranslateModules(code::ProgramContext context, std::span<ModuleTranslationInput> modules);

}  // namespace lama::bytecode_translator
