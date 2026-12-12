#include "call_linker.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <variant>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/translate_modules.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "diagnostics/error.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::bytecode_translator::detail {
namespace {

bool ImportsStd(const ModuleTranslationInput& input) {
  const auto& imports = input.module.imports;
  return std::ranges::find(imports, "Std", &BytecodeModule::Import::name) != imports.end();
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
    try {
      exports.insert_or_assign("Std", RegisterStd(updates));
    } catch (diagnostics::Error& error) {
      error.AddFrame(diagnostics::Stage::kLinking, {.source = diagnostics::SourcePosition{"Std"}});
      throw;
    }
  }
  return exports;
}

CallLinker::Names CallLinker::RegisterExports(std::size_t module) {
  Names names;
  for (const auto& symbol : modules_[module].module.public_symbols) {
    const auto* offset = std::get_if<distribution_bytecode::CodeOffset>(&symbol.target);
    if (offset == nullptr) continue;

    try {
      auto& target = ReserveTarget(module, offset->byte_offset);
      if (!target.export_name) {
        target.export_name = symbol.name;
        target.export_record = symbol.record;
        functions_.SetDiagnosticName(target.id, std::format("{}.{}", modules_[module].name, symbol.name));
      }
      names.try_emplace(symbol.name, target.id);
    } catch (diagnostics::Error& error) {
      const diagnostics::DistributionSite site{{offset->byte_offset}, symbol.record};
      error.AddFrame(diagnostics::Stage::kLinking, site.ToLocation(modules_[module].name));
      throw;
    }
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
    const auto found = exports.find(imported.name);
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

code::FunctionId CallLinker::DefineFunction(std::size_t module, std::uint32_t offset,
                                            std::uint32_t argument_count) try {
  auto& target = ReserveTarget(module, offset);
  functions_.SetArgumentCount(target.id, argument_count);
  if (offset == 0 && !target.export_name) {
    functions_.SetDiagnosticName(target.id, std::format("{}.__entry_point", modules_[module].name));
  }
  return target.id;
} catch (diagnostics::Error& error) {
  const diagnostics::DistributionSite site{{offset}};
  error.AddFrame(diagnostics::Stage::kLinking, site.ToLocation(modules_[module].name));
  throw;
}

code::FunctionId CallLinker::ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                             ReferenceSite site) try {
  if (const auto* local = std::get_if<distribution_bytecode::CodeOffset>(&target)) {
    auto& binding = ReserveTarget(module, local->byte_offset);
    if (!binding.first_reference) binding.first_reference = site;
    return binding.id;
  }

  const auto name_offset = std::get<distribution_bytecode::ExternalSymbol>(target).name.byte_offset;
  const auto name = modules_[module].module.strings.Find(name_offset);
  if (!name) {
    throw diagnostics::Error("invalid external {} name offset 0x{:08x}", site.mnemonic, name_offset);
  }

  const auto& names = bindings_[module].visible_names;
  const auto found = names.find(*name);
  if (found == names.end()) throw diagnostics::Error("unknown external function '{}'", *name);
  return found->second;
} catch (diagnostics::Error& error) {
  error.AddFrame(diagnostics::Stage::kLinking, ReferenceLocation(module, site));
  throw;
}

diagnostics::FunctionInfo CallLinker::Describe(std::size_t module, code::FunctionId owner,
                                               diagnostics::DistributionOffset entry) const {
  return functions_.Describe(owner, diagnostics::SourcePosition{std::string(modules_[module].name), entry});
}

diagnostics::Location CallLinker::ReferenceLocation(std::size_t module, const ReferenceSite& site) const {
  return {.source = diagnostics::SourcePosition{std::string(modules_[module].name), site.offset, site.line},
          .function = Describe(module, site.owner, site.entry)};
}

void CallLinker::VerifyTargets(std::size_t module) const try {
  for (const auto& [offset, target] : bindings_[module].targets) {
    if (functions_.Get(target.id).argument_count) continue;

    if (const auto& site = target.first_reference) {
      auto at = ReferenceLocation(module, *site);
      // The completed module guarantees that emission succeeded.
      at.executable = site->emitted;
      throw diagnostics::Error("local {} target 0x{:08x} is not a function entry", site->mnemonic, offset)
          .At(std::move(at));
    }
    const diagnostics::DistributionSite site{{offset}, target.export_record};
    throw diagnostics::Error("exported function '{}' is not at a function entry", *target.export_name)
        .At(site.ToLocation(modules_[module].name));
  }
} catch (diagnostics::Error& error) {
  error.AddFrame(diagnostics::Stage::kLinking);
  throw;
}

}  // namespace lama::bytecode_translator::detail
