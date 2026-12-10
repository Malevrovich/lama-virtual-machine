#include "bytecode_runner/run_bytecode.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "bytecode_translator/prepare_modules.hpp"
#include "diagnostics/program_error.hpp"
#include "code/values/value.hpp"
#include "execution/vm/vm.hpp"
#include "load_modules.hpp"

namespace lama::bytecode_runner {
namespace {

using bytecode_translator::NamedBytecodeModule;
using bytecode_translator::PreparedFunction;

constexpr execution::VmLimits kDefaultVmLimits{
    .code_capacity = 64 * 1024,
    .value_stack_capacity = 64 * 1024,
    .activation_stack_capacity = 4 * 1024,
    .function_capacity = 4 * 1024,
};

struct ModuleEntry {
  std::optional<execution::FunctionId> id;
  std::size_t argument_count{};
};

struct ModuleFinished {};

std::vector<ModuleEntry> PrepareEntries(execution::Vm& vm, std::span<const NamedBytecodeModule> modules,
                                        std::span<const PreparedFunction> functions, std::size_t argument_count) {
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
    entry.argument_count = no_arguments ? 0 : argument_count;
    vm.VerifyModuleEntry(*entry.id, entry.argument_count);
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
  execution::Vm vm(kDefaultVmLimits);
  std::vector<NamedBytecodeModule> modules;
  modules.reserve(loaded.size());
  for (const auto& module : loaded) modules.push_back({module.name, module.bytecode});

  const auto prepared = bytecode_translator::PrepareModules(vm.Code(), vm.Functions(), modules);
  const auto entries = PrepareEntries(vm, modules, prepared, arguments.size());
  for (const auto& entry : entries) {
    RunModuleOnce(vm, *entry.id, arguments.first(entry.argument_count));
  }
}

}  // namespace lama::bytecode_runner
