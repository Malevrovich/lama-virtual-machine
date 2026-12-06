#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "execution/identifiers.hpp"

namespace lama {

struct BytecodeModule;

namespace execution {
class Vm;
}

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
/// @ref lama::execution::StdFunctions, each registered once for the supplied set of modules.
/// On failure, earlier publications and registered function IDs remain in the VM.
/// @throws std::runtime_error For invalid code or unresolved targets, with the module, file code offset and source line
/// when known.
std::vector<PreparedFunction> PrepareModules(execution::Vm& vm, std::span<const NamedBytecodeModule> modules);

}  // namespace bytecode_translator
}  // namespace lama
