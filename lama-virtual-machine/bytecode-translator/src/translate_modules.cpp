#include "bytecode_translator/translate_modules.hpp"

#include <cstddef>

#include "bytecode_loader/bytecode_module.hpp"
#include "code/program_context.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator {

TranslatedModules TranslateModules(code::ProgramContext context, std::span<const NamedBytecodeModule> modules) {
  TranslatedModules result;
  detail::CallLinker linker(context.functions, modules, result.updates);
  const auto& operations = context.Operations();
  for (std::size_t module = 0; module < modules.size(); ++module) {
    const auto& input = modules[module];
    detail::ModuleTranslator(operations, linker, input.name, module, result).Translate(input.module.code);
    linker.VerifyTargets(module);
  }
  return result;
}

}  // namespace lama::bytecode_translator
