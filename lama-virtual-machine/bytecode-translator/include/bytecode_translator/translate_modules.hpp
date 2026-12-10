#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "code/functions/function_update.hpp"
#include "code/identifiers.hpp"

namespace lama {

struct BytecodeModule;

namespace code {
class FunctionTable;
class OperationRegistry;
}  // namespace code

namespace bytecode_translator {

/// @brief A loaded module with the name used by imports and source positions.
struct NamedBytecodeModule {
  std::string_view name;
  const BytecodeModule& module;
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
/// On failure, reserved IDs are retained.
/// @throws std::runtime_error For invalid code or unresolved targets, with the module, file code offset and source line
/// when known.
TranslatedModules TranslateModules(const code::OperationRegistry& operations, code::FunctionTable& function_table,
                                   std::span<const NamedBytecodeModule> modules);

}  // namespace bytecode_translator
}  // namespace lama
