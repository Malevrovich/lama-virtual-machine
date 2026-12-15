#include "bytecode_runner/run_bytecode.hpp"

#include <cstddef>
#include <filesystem>
#include <span>
#include <utility>
#include <vector>

#include "bytecode_translator/translate_modules.hpp"
#include "code/identifiers.hpp"
#include "diagnostics/error.hpp"
#include "execution/values/global_variables.hpp"
#include "execution/vm/vm.hpp"
#include "load_modules.hpp"
#include "runtime/value.hpp"
#include "stdlib/std_globals.hpp"
#include "verification/function_publication.hpp"

namespace lama::bytecode_runner {
namespace {

using bytecode_translator::ModuleTranslationInput;

constexpr execution::VmLimits kDefaultVmLimits{
    .code_capacity = 64 * 1024,
    .code_version_capacity = 4 * 1024,
    .value_stack_capacity = 128 * 1024,
    .activation_stack_capacity = 32 * 1024,
    .function_capacity = 4 * 1024,
    .global_capacity = 256,
    .literal_capacity = 4 * 1024,
    .closure_buffer_capacity = 1024,
};

struct ModuleFinished {};

std::vector<code::FunctionId> PrepareModules(execution::Vm& vm, std::vector<ModuleTranslationInput> modules) {
  for (auto& input : modules) {
    try {
      input.globals_base = vm.Globals().Allocate(input.module.globals_count);
    } catch (diagnostics::Error& error) {
      error.AddFrame(diagnostics::Stage::kLoading, {.source = diagnostics::SourcePosition{input.name}});
      throw;
    }
  }

  const auto context = vm.GetContext();
  auto translated = bytecode_translator::TranslateModules(context, modules);
  code::PublishFunctions(context, translated.updates);

  // Check every entry before an initializer can produce side effects.
  const auto& entries = translated.entries;
  for (std::size_t i = 0; i < entries.size(); ++i) {
    vm.CheckModuleEntry(entries[i], i + 1 == entries.size());
  }
  return std::move(translated.entries);
}

void RunModuleOnce(execution::Vm& vm, code::FunctionId entry) {
  try {
    vm.RunModule(entry, [](const runtime::Value&) { throw ModuleFinished{}; });
  } catch (const ModuleFinished&) {
  }
}

}  // namespace

void RunBytecode(std::span<char*> arguments, std::span<const std::filesystem::path> include_paths) {
  if (arguments.empty()) throw diagnostics::Error("missing bytecode path");
  auto modules = LoadModules(arguments.front(), include_paths);
  try {
    execution::Vm vm(kDefaultVmLimits, arguments, stdlib::StdGlobals());
    const auto entries = PrepareModules(vm, std::move(modules.inputs));
    for (const auto entry : entries) RunModuleOnce(vm, entry);
  } catch (diagnostics::Error& error) {
    for (const auto& path : modules.paths) error.AttachModulePath(path.stem().string(), path);
    throw;
  }
}

}  // namespace lama::bytecode_runner
