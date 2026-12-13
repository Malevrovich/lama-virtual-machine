#include "bytecode_translator/translate_modules.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

#include "code/program_context.hpp"
#include "code/storage/literal_pool.hpp"
#include "diagnostics/error.hpp"
#include "linking/call_linker.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator {
namespace {

std::uint32_t CheckLiteralRange(const ModuleTranslationInput& input, std::uint32_t available) {
  const auto count = input.module.strings.Size();
  if (count > available) {
    diagnostics::Error error("literal pool exhausted (need {} slots, {} available)", count, available);
    error.AddFrame(diagnostics::Stage::kTranslation, {.source = diagnostics::SourcePosition{std::string(input.name)}});
    throw error;
  }
  return static_cast<std::uint32_t>(count);
}

}  // namespace

TranslatedModules TranslateModules(code::ProgramContext context, std::span<ModuleTranslationInput> modules) {
  TranslatedModules result;
  detail::CallLinker linker(context.functions, modules, result.updates);
  const auto& operations = context.Operations();
  auto literal_base = context.literals.Size();
  for (std::size_t module = 0; module < modules.size(); ++module) {
    const auto& input = modules[module];
    const auto count = CheckLiteralRange(input, context.literals.Capacity() - literal_base);
    detail::ModuleTranslator(operations, linker, input, module, literal_base, result).Translate(input.module.code);
    linker.VerifyTargets(module);
    literal_base += count;
  }

  for (auto& input : modules) {
    for (auto& entry : input.module.strings.TakeEntries()) {
      context.literals.Append(std::move(entry.value));
    }
  }
  return result;
}

}  // namespace lama::bytecode_translator
