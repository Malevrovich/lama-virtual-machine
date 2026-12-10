#include "bytecode_translator/translate_modules.hpp"

#include <cstddef>

#include "bytecode_loader/bytecode_module.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator {

TranslatedModules TranslateModules(const code::OperationRegistry& operations, code::FunctionTable& function_table,
                                   std::span<const NamedBytecodeModule> modules) {
  TranslatedModules result;
  detail::CallLinker linker(function_table, modules, result.updates);
  for (std::size_t module = 0; module < modules.size(); ++module) {
    const auto& input = modules[module];
    detail::ModuleTranslator(operations, linker, input.name, module, result).Translate(input.module.code);
    linker.VerifyTargets(module);
  }
  return result;
}

}  // namespace lama::bytecode_translator
