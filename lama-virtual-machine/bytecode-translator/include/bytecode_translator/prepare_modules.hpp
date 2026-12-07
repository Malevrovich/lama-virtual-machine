#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "code/identifiers.hpp"

namespace lama {

struct BytecodeModule;

namespace execution {
class CodeStore;
class FunctionTable;
}  // namespace execution

namespace bytecode_translator {

/// @brief A loaded module with the name used by imports and source positions.
struct NamedBytecodeModule {
  std::string_view name;
  const BytecodeModule& module;
};

/// @brief Identifies a published function by the input module index and its BEGIN offset.
struct PreparedFunction {
  std::size_t module_index;
  std::uint32_t byte_offset;
  execution::FunctionId id;
};

/// @brief Links direct calls and publishes straight-line bodies, returning their IDs in file order within each module.
/// External calls see public functions from the caller's imports. Std provides native adapters from
/// @ref lama::stdlib::StdFunctions, each registered once for the supplied set of modules.
/// The code store and function table must belong to the same program. On failure, earlier publications
/// and registered function IDs remain.
/// @throws std::runtime_error For invalid code or unresolved targets, with the module, file code offset and source line
/// when known.
std::vector<PreparedFunction> PrepareModules(execution::CodeStore& code, execution::FunctionTable& function_table,
                                             std::span<const NamedBytecodeModule> modules);

}  // namespace bytecode_translator
}  // namespace lama
