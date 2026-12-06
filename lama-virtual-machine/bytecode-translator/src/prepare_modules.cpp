#include "bytecode_translator/prepare_modules.hpp"

#include "bytecode_loader/bytecode_module.hpp"
#include "execution/vm/vm.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator {

std::vector<PreparedFunction> PrepareModules(execution::Vm& vm, std::span<const NamedBytecodeModule> modules) {
  detail::CallLinker linker(vm.Functions(), modules);
  std::vector<PreparedFunction> functions;
  for (std::size_t module = 0; module < modules.size(); ++module) {
    const auto& input = modules[module];
    detail::ModuleTranslator(vm, linker, input.name, module, functions).Translate(input.module.code);
    linker.VerifyTargets(module);
  }
  return functions;
}

}  // namespace lama::bytecode_translator
