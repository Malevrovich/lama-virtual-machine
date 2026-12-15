#include "bytecode_runner/run_bytecode.hpp"

#include <cstddef>
#include <filesystem>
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
#include "stdlib/std_globals.hpp"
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

std::vector<std::optional<code::FunctionId>> PrepareEntries(execution::Vm& vm, std::span<const LoadedModule> modules,
                                                            std::span<const TranslatedFunction> functions) {
  std::vector<std::optional<code::FunctionId>> entries(modules.size());
  for (const auto& function : functions) {
    if (function.byte_offset == 0) entries[function.module_index] = function.id;
  }
  for (std::size_t i = 0; i < modules.size(); ++i) {
    const auto entry = entries[i];
    if (!entry) {
      diagnostics::Error error("no function starts at code offset 0");
      error.AddFrame(diagnostics::Stage::kVerification, {.source = diagnostics::SourcePosition{modules[i].name}});
      throw error;
    }

    const bool is_main = i + 1 == modules.size();
    vm.CheckModuleEntry(*entry, is_main);
  }
  return entries;
}

void RunModuleOnce(execution::Vm& vm, code::FunctionId entry) {
  try {
    vm.RunModule(entry, [](const execution::Value&) { throw ModuleFinished{}; });
  } catch (const ModuleFinished&) {
  }
}

}  // namespace

void RunBytecode(std::span<char*> arguments, std::span<const std::filesystem::path> include_paths) {
  if (arguments.empty()) throw diagnostics::Error("missing bytecode path");
  auto modules = LoadModules(arguments.front(), include_paths);
  try {
    execution::Vm vm(kDefaultVmLimits, arguments, stdlib::StdGlobals());
    const auto prepared = PrepareModules(vm, modules);

    const auto entries = PrepareEntries(vm, modules, prepared);
    for (const auto entry : entries) RunModuleOnce(vm, *entry);
  } catch (diagnostics::Error& error) {
    for (const auto& module : modules) error.AttachModulePath(module.name, module.path);
    throw;
  }
}

}  // namespace lama::bytecode_runner
