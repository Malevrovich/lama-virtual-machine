#include "bytecode_runner/run_bytecode.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "bytecode_translator/translate_modules.hpp"
#include "code/program_context.hpp"
#include "code/values/value.hpp"
#include "diagnostics/error.hpp"
#include "execution/values/global_variables.hpp"
#include "execution/vm/vm.hpp"
#include "load_modules.hpp"
#include "verification/function_publication.hpp"

namespace lama::bytecode_runner {
namespace {

using bytecode_translator::ModuleTranslationInput;
using bytecode_translator::TranslatedFunction;

constexpr execution::VmLimits kDefaultVmLimits{
    .code_capacity = 64 * 1024,
    .value_stack_capacity = 64 * 1024,
    .activation_stack_capacity = 4 * 1024,
    .function_capacity = 4 * 1024,
    .global_capacity = 256,
    .literal_capacity = 4 * 1024,
    .closure_buffer_capacity = 1024,
};

struct ModuleEntry {
  std::optional<code::FunctionId> id;
  std::size_t argument_count{};
};

struct ModuleFinished {};

std::vector<TranslatedFunction> PrepareModules(execution::Vm& vm, std::span<LoadedModule> loaded) {
  auto& globals = vm.Globals();
  std::vector<ModuleTranslationInput> modules;
  modules.reserve(loaded.size());
  for (auto& module : loaded) {
    try {
      auto& bytecode = module.bytecode.value();
      const auto base = globals.Allocate(bytecode.globals_count);
      modules.emplace_back(module.name, std::move(bytecode), base);
      module.bytecode.reset();
    } catch (diagnostics::Error& error) {
      error.AddFrame(diagnostics::Stage::kLoading, {.source = diagnostics::SourcePosition{module.name}});
      throw;
    }
  }
  const auto context = vm.GetContext();
  auto translated = bytecode_translator::TranslateModules(context, modules);
  code::PublishFunctions(context, translated.updates);
  return std::move(translated.functions);
}

std::vector<ModuleEntry> PrepareEntries(execution::Vm& vm, std::span<const LoadedModule> modules,
                                        std::span<const TranslatedFunction> functions, std::size_t argument_count) {
  std::vector<ModuleEntry> entries(modules.size());
  for (const auto& function : functions) {
    if (function.byte_offset == 0) entries[function.module_index].id = function.id;
  }
  for (std::size_t i = 0; i < modules.size(); ++i) {
    auto& entry = entries[i];
    if (!entry.id) {
      diagnostics::Error error("no function starts at code offset 0");
      error.AddFrame(diagnostics::Stage::kVerification, {.source = diagnostics::SourcePosition{modules[i].name}});
      throw error;
    }

    // Imported units can have a zero-argument initializer. lamac -b emits the main-entry ABI.
    const bool no_arguments =
        i + 1 < modules.size() && vm.Functions().GetSignature(*entry.id).arity == code::Arity::Exact(0);
    entry.argument_count = no_arguments ? 0 : argument_count;
    vm.CheckModuleEntry(*entry.id, entry.argument_count);
  }
  return entries;
}

void RunModuleOnce(execution::Vm& vm, code::FunctionId entry, std::span<const execution::Value> arguments) {
  try {
    vm.RunModule(entry, arguments, [](const execution::Value&) { throw ModuleFinished{}; });
  } catch (const ModuleFinished&) {
  }
}

}  // namespace

void RunBytecode(const std::filesystem::path& path, std::span<const execution::Value> arguments) {
  auto modules = LoadModules(path);
  try {
    execution::Vm vm(kDefaultVmLimits);
    const auto prepared = PrepareModules(vm, modules);
    const auto entries = PrepareEntries(vm, modules, prepared, arguments.size());
    for (const auto& entry : entries) {
      RunModuleOnce(vm, *entry.id, arguments.first(entry.argument_count));
    }
  } catch (diagnostics::Error& error) {
    for (const auto& module : modules) error.AttachModulePath(module.name, module.path);
    throw;
  }
}

}  // namespace lama::bytecode_runner
