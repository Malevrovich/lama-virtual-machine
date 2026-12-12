#include "call_linker.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string_view>
#include <variant>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/translate_modules.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "diagnostics.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::bytecode_translator::detail {
namespace {

bool ImportsStd(const ModuleTranslationInput& input) {
  const auto& imports = input.module.imports;
  return std::ranges::find(imports, "Std") != imports.end();
}

}  // namespace

CallLinker::CallLinker(code::FunctionTable& functions, std::span<const ModuleTranslationInput> modules,
                       std::vector<code::FunctionUpdate>& updates)
    : functions_(functions), modules_(modules), bindings_(modules.size()) {
  const auto exports = BuildExports(updates);
  for (std::size_t module = 0; module < modules_.size(); ++module) {
    ImportFunctions(module, exports);
  }
}

CallLinker::Exports CallLinker::BuildExports(std::vector<code::FunctionUpdate>& updates) {
  Exports exports;
  for (std::size_t module = 0; module < modules_.size(); ++module) {
    exports.try_emplace(modules_[module].name, RegisterExports(module));
  }
  if (std::ranges::any_of(modules_, ImportsStd)) {
    exports.insert_or_assign("Std", RegisterStd(updates));
  }
  return exports;
}

CallLinker::Names CallLinker::RegisterExports(std::size_t module) {
  Names names;
  for (const auto& symbol : modules_[module].module.public_symbols) {
    const auto* offset = std::get_if<distribution_bytecode::CodeOffset>(&symbol.target);
    if (offset == nullptr) continue;

    auto& target = ReserveTarget(module, offset->byte_offset);
    if (!target.export_name) {
      target.export_name = symbol.name;
      functions_.SetDiagnosticName(target.id, std::format("{}.{}", modules_[module].name, symbol.name));
    }
    names.try_emplace(symbol.name, target.id);
  }
  return names;
}

CallLinker::Names CallLinker::RegisterStd(std::vector<code::FunctionUpdate>& updates) {
  Names names;
  for (const auto& entry : stdlib::StdFunctions()) {
    const auto id = functions_.Register(entry.target.argument_count);
    functions_.SetDiagnosticName(id, std::format("Std.{}", entry.name));
    updates.push_back({id, entry.target});
    names.emplace(entry.name, id);
  }
  return names;
}

void CallLinker::ImportFunctions(std::size_t module, const Exports& exports) {
  auto& visible = bindings_[module].visible_names;
  for (const auto& imported : modules_[module].module.imports) {
    const auto found = exports.find(imported);
    if (found != exports.end()) {
      visible.insert(found->second.begin(), found->second.end());
    }
  }
}

CallLinker::Target& CallLinker::ReserveTarget(std::size_t module, std::uint32_t offset) {
  auto& targets = bindings_[module].targets;
  const auto [target, inserted] = targets.try_emplace(offset);
  if (inserted) target->second.id = functions_.Register(std::nullopt);
  return target->second;
}

code::FunctionId CallLinker::DefineFunction(std::size_t module, std::uint32_t offset, std::uint32_t argument_count) {
  auto& target = ReserveTarget(module, offset);
  functions_.SetArgumentCount(target.id, argument_count);
  if (offset == 0 && !target.export_name) {
    functions_.SetDiagnosticName(target.id, std::format("{}.__entry_point", modules_[module].name));
  }
  return target.id;
}

code::FunctionId CallLinker::ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                             ReferenceSite site) {
  if (const auto* local = std::get_if<distribution_bytecode::CodeOffset>(&target)) {
    auto& binding = ReserveTarget(module, local->byte_offset);
    if (!binding.first_reference) binding.first_reference = site;
    return binding.id;
  }

  const auto name_offset = std::get<distribution_bytecode::ExternalSymbol>(target).name.byte_offset;
  const auto name = modules_[module].module.strings.Find(name_offset);
  if (!name) {
    FailAtCodeOffset(site.offset, std::format("invalid external {} name offset 0x{:08x}", site.mnemonic, name_offset));
  }

  const auto& names = bindings_[module].visible_names;
  const auto found = names.find(*name);
  if (found == names.end()) FailAtCodeOffset(site.offset, std::format("unknown external function '{}'", *name));
  return found->second;
}

void CallLinker::VerifyTargets(std::size_t module) const {
  const auto name = modules_[module].name;
  for (const auto& [offset, target] : bindings_[module].targets) {
    if (functions_.Get(target.id).argument_count) continue;

    if (const auto& site = target.first_reference) {
      const auto reason = std::format("local {} target 0x{:08x} is not a function entry", site->mnemonic, offset);
      FailInModule(name, site->line, site->offset, reason);
    }
    const auto reason = std::format("exported function '{}' is not at a function entry", *target.export_name);
    FailInModule(name, std::nullopt, offset, reason);
  }
}

}  // namespace lama::bytecode_translator::detail
