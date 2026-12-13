#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "code/functions/function_update.hpp"
#include "code/identifiers.hpp"
#include "code/program_context.hpp"

namespace lama {

struct BytecodeModule;

namespace bytecode_translator {

/// @brief Loaded bytecode, its import name and the base of its assigned global range.
struct ModuleTranslationInput {
  std::string_view name;
  const BytecodeModule& module;
  std::uint32_t globals_base{};
};

/// @brief Identifies a translated function by the input module index and its BEGIN offset.
struct TranslatedFunction {
  std::size_t module_index;
  std::uint32_t byte_offset;
  code::FunctionId id;
};

struct TranslatedModules {
  /// @brief Bytecode functions in file order within each module.
  std::vector<TranslatedFunction> functions;
  std::vector<code::FunctionUpdate> updates;
};

/// @brief Translates and links modules into a batch of function updates.
/// External calls see public functions from the caller's imports. Std provides native adapters from
/// @ref lama::stdlib::StdFunctions, each registered once for the supplied set of modules.
/// Each module with globals must have its own allocated range.
/// Translated STRING instructions borrow pointers into the input modules' string tables.
/// Keep those tables alive and unchanged while any translated code can execute.
/// On failure, reserved IDs are retained.
/// @throws lama::diagnostics::Error For invalid code or unresolved targets, with the module, file code offset and
/// source line when known.
TranslatedModules TranslateModules(code::ProgramContext context, std::span<const ModuleTranslationInput> modules);

}  // namespace bytecode_translator
}  // namespace lama
