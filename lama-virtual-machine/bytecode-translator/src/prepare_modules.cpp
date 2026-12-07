#include "bytecode_translator/prepare_modules.hpp"

#include "bytecode_loader/bytecode_module.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator {

std::vector<PreparedFunction> PrepareModules(execution::CodeStore& code, execution::FunctionTable& function_table,
                                             std::span<const NamedBytecodeModule> modules) {
  detail::CallLinker linker(function_table, modules);
  std::vector<PreparedFunction> functions;
  for (std::size_t module = 0; module < modules.size(); ++module) {
    const auto& input = modules[module];
    detail::ModuleTranslator(code, function_table, linker, input.name, module, functions).Translate(input.module.code);
    linker.VerifyTargets(module);
  }
  return functions;
}

}  // namespace lama::bytecode_translator
