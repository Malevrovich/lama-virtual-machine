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

/// @brief A loaded module and its name for source positions and diagnostics.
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

/// @brief Translates straight-line bodies into the VM and returns their IDs in file order within each module.
/// Supports BEGIN, CONST and END, with LINE and EOF consumed as file metadata.
/// The function table and code store are updated as bodies are prepared. On failure, earlier
/// publications and any function ID already reserved for the failing body remain in the VM.
/// @throws std::runtime_error For malformed or unsupported instructions, with the module and file code offset.
std::vector<PreparedFunction> PrepareModules(execution::Vm& vm, std::span<const NamedBytecodeModule> modules);

}  // namespace bytecode_translator
}  // namespace lama
