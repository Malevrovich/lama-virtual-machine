#include "run_bytecode.hpp"

#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <unordered_map>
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

struct PendingModule {
  LoadedModule module;
  std::size_t next_import{};
};

struct ModuleEntry {
  std::optional<execution::FunctionId> id;
  std::span<const execution::Value> arguments;
};

enum class LoadState { kPending, kLoaded };

struct ModuleFinished {};

BytecodeModule LoadModule(const std::filesystem::path& path, diagnostics::Location location) {
  try {
    return LoadBytecodeModule(path);
  } catch (const diagnostics::ProgramError& error) {
    throw diagnostics::ProgramError(error.Reason(), std::move(location));
  }
}

std::vector<LoadedModule> LoadModules(const std::filesystem::path& main_path) {
  const auto directory = main_path.parent_path();
  const auto main_name = main_path.stem().string();
  std::vector<LoadedModule> modules;
  std::vector<PendingModule> pending;
  pending.push_back({{main_name, LoadModule(main_path, main_path)}});
  std::unordered_map<std::string, LoadState> states{{main_name, LoadState::kPending}};

  // Finish each module after visiting its imports in file order.
  while (!pending.empty()) {
    auto& [importer, next_import] = pending.back();
    if (next_import == importer.bytecode.imports.size()) {
      states.at(importer.name) = LoadState::kLoaded;
      modules.push_back(std::move(importer));
      pending.pop_back();
      continue;
    }

    const auto& name = importer.bytecode.imports[next_import++];
    if (name == "Std") continue;
    const auto [state, inserted] = states.try_emplace(name, LoadState::kPending);
    if (!inserted) {
      if (state->second == LoadState::kPending) {
        throw diagnostics::ProgramError(std::format("circular import '{}'", name),
                                        diagnostics::ModuleLocation{.module = importer.name});
      }
      continue;
    }

    const std::filesystem::path import_name(name);
    if (name.empty() || name == "." || name == ".." || import_name != import_name.filename()) {
      throw diagnostics::ProgramError(std::format("invalid import name '{}'", name),
                                      diagnostics::ModuleLocation{.module = importer.name});
    }
    const auto path = directory / (name + ".bc");
    pending.push_back({{name, LoadModule(path, diagnostics::ImportLocation{importer.name, name, path})}});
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

std::vector<ModuleEntry> PrepareEntries(execution::Vm& vm, std::span<const NamedBytecodeModule> modules,
                                        std::span<const PreparedFunction> functions,
                                        std::span<const execution::Value> arguments) {
  std::vector<ModuleEntry> entries(modules.size());
  for (const auto& function : functions) {
    if (function.byte_offset == 0) entries[function.module_index].id = function.id;
  }
  for (std::size_t i = 0; i < modules.size(); ++i) {
    auto& entry = entries[i];
    if (!entry.id) {
      throw diagnostics::ProgramError("no function starts at code offset 0",
                                      diagnostics::ModuleLocation{.module = std::string(modules[i].name)});
    }

    const auto& code = vm.Code().GetFunctionCode(vm.Functions().GetEntry(*entry.id));
    // Imported units can have a zero-argument initializer. lamac -b emits the main-entry ABI.
    const bool no_arguments = i + 1 < modules.size() && code.argument_count == 0;
    entry.arguments = no_arguments ? std::span<const execution::Value>{} : arguments;
    vm.VerifyModuleEntry(*entry.id, entry.arguments.size());
  }
  return entries;
}

void RunModuleOnce(execution::Vm& vm, execution::FunctionId entry, std::span<const execution::Value> arguments) {
  try {
    vm.RunModule(entry, arguments, [](const execution::Value&) { throw ModuleFinished{}; });
  } catch (const ModuleFinished&) {
  }
}

}  // namespace

void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments) {
  const auto loaded = LoadModules(path);
  std::vector<NamedBytecodeModule> modules;
  modules.reserve(loaded.size());
  for (const auto& module : loaded) modules.push_back({module.name, module.bytecode});

  execution::Vm vm(BytecodeLimits(modules));
  const auto prepared = bytecode_translator::PrepareModules(vm.Code(), vm.Functions(), modules);
  const auto entries = PrepareEntries(vm, modules, prepared, arguments);
  for (const auto& entry : entries) {
    RunModuleOnce(vm, *entry.id, entry.arguments);
  }
}

}  // namespace lama::cli
