#include "run_bytecode.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <format>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/prepare_modules.hpp"
#include "diagnostics/program_error.hpp"
#include "execution/vm/vm.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::cli {
namespace {

using bytecode_translator::NamedBytecodeModule;
using bytecode_translator::PreparedFunction;

struct LoadedModule {
  std::string name;
  BytecodeModule bytecode;
};

BytecodeModule LoadModule(const std::filesystem::path& path, diagnostics::Location location) {
  try {
    return LoadBytecodeModule(path);
  } catch (const diagnostics::ProgramError& error) {
    throw diagnostics::ProgramError(error.Reason(), std::move(location));
  }
}

std::deque<LoadedModule> LoadModules(const std::filesystem::path& main_path) {
  const auto directory = main_path.parent_path();
  std::deque<LoadedModule> modules;
  modules.push_back({main_path.stem().string(), LoadModule(main_path, main_path)});
  std::unordered_set<std::string_view> loaded_names{modules.front().name};

  // Appending a module keeps references to existing modules and their names valid.
  for (std::size_t module_index = 0; module_index < modules.size(); ++module_index) {
    const auto& importer = modules[module_index];
    for (const auto& name : importer.bytecode.imports) {
      if (name == "Std" || loaded_names.contains(name)) continue;

      const std::filesystem::path import_name(name);
      if (name.empty() || name == "." || name == ".." || import_name != import_name.filename()) {
        throw diagnostics::ProgramError(std::format("invalid import name '{}'", name),
                                        diagnostics::ModuleLocation{.module = importer.name});
      }
      const auto path = directory / (name + ".bc");
      modules.push_back({name, LoadModule(path, diagnostics::ImportLocation{importer.name, name, path})});
      loaded_names.insert(modules.back().name);
    }
  }
  return modules;
}

execution::VmLimits BytecodeLimits(std::span<const NamedBytecodeModule> modules) {
  execution::VmLimits limits{.code_capacity = 2,
                             .value_stack_capacity = 64 * 1024,
                             .activation_stack_capacity = 4 * 1024,
                             .function_capacity = stdlib::StdFunctions().size()};
  for (const auto& input : modules) {
    // The supported executable instructions fit in the original code size. New function IDs
    // come from exports and from BEGIN or CALL, each of which occupies nine file bytes.
    limits.code_capacity += input.module.code.size();
    limits.function_capacity += input.module.public_symbols.size() + input.module.code.size() / 9;
  }
  return limits;
}

}  // namespace

[[noreturn]] void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments,
                              void (*on_finished)(const execution::Value&)) {
  const auto loaded = LoadModules(path);
  std::vector<NamedBytecodeModule> modules;
  modules.reserve(loaded.size());
  for (const auto& module : loaded) modules.push_back({module.name, module.bytecode});

  execution::Vm vm(BytecodeLimits(modules));
  const auto prepared = bytecode_translator::PrepareModules(vm.Code(), vm.Functions(), modules);
  const auto entry = std::ranges::find_if(prepared, [](const PreparedFunction& function) {
    return function.module_index == 0 && function.byte_offset == 0;
  });
  if (entry == prepared.end()) {
    throw diagnostics::ProgramError("no function starts at code offset 0",
                                    diagnostics::ModuleLocation{.module = std::string(modules.front().name)});
  }
  vm.RunModule(entry->id, arguments, on_finished);
}

}  // namespace lama::cli
