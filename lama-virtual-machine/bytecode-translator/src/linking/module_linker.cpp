#include "module_linker.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include "bytecode_loader/bytecode_module.hpp"
#include "bytecode_translator/translate_modules.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/program_context.hpp"
#include "diagnostics/error.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::bytecode_translator::detail {
namespace {

bool ImportsStd(const ModuleTranslationInput& input) {
  const auto& imports = input.module.imports;
  return std::ranges::find(imports, "Std", &BytecodeModule::Import::name) != imports.end();
}

std::uint32_t AbsoluteSlot(const ModuleTranslationInput& input, distribution_bytecode::GlobalSlot slot,
                           std::string_view source) {
  if (slot.index >= input.module.globals_count) {
    throw diagnostics::Error("{} global index {} is out of range (count {})", source, slot.index,
                             input.module.globals_count);
  }
  if (slot.index > std::numeric_limits<std::uint32_t>::max() - input.globals_base) {
    throw diagnostics::Error("{} global slot exceeds the u32 range", source);
  }
  return input.globals_base + slot.index;
}

}  // namespace

ModuleLinker::ModuleLinker(const code::ProgramContext& context, std::span<const ModuleTranslationInput> modules,
                           std::vector<code::FunctionUpdate>& updates)
    : functions_(context.functions), modules_(modules), bindings_(modules.size()) {
  const auto exports = BuildExports(updates);
  for (std::size_t module = 0; module < modules_.size(); ++module) {
    auto& visible = bindings_[module].visible;
    for (const auto& imported : modules_[module].module.imports) {
      const auto found = exports.find(imported.name);
      if (found != exports.end()) visible.Import(found->second);
    }
    for (std::size_t i = 0; i < context.native_globals.size(); ++i) {
      visible.AddGlobal(context.native_globals[i].name, code::NativeGlobalId{static_cast<std::uint32_t>(i)});
    }
  }
}

ModuleLinker::Exports ModuleLinker::BuildExports(std::vector<code::FunctionUpdate>& updates) {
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

SymbolTable ModuleLinker::RegisterExports(std::size_t module) {
  SymbolTable names;
  const auto& input = modules_[module];
  for (const auto& symbol : input.module.public_symbols) {
    const auto* offset = std::get_if<distribution_bytecode::CodeOffset>(&symbol.target);
    try {
      if (!offset) {
        const auto slot = std::get<distribution_bytecode::GlobalSlot>(symbol.target);
        names.AddGlobal(symbol.name, AbsoluteSlot(input, slot, "exported"));
        continue;
      }

      auto& target = ReserveTarget(module, offset->byte_offset);
      if (!target.export_name) {
        target.export_name = symbol.name;
        target.export_record = symbol.record;
        functions_.SetDiagnosticName(target.id, std::format("{}.{}", modules_[module].name, symbol.name));
      }
      names.AddFunction(symbol.name, target.id);
    } catch (diagnostics::Error& error) {
      diagnostics::Location location{.source = diagnostics::SourcePosition{input.name}};
      if (offset) location.source->instruction = diagnostics::DistributionOffset{offset->byte_offset};
      if (symbol.record) location.file = diagnostics::FileLocation{{}, symbol.record};
      error.AddFrame(diagnostics::Stage::kLinking, std::move(location));
      throw;
    }
  }
  return names;
}

SymbolTable ModuleLinker::RegisterStd(std::vector<code::FunctionUpdate>& updates) {
  SymbolTable names;
  for (const auto& entry : stdlib::StdFunctions()) {
    const auto id = functions_.Register(entry.target.arity);
    functions_.SetDiagnosticName(id, std::format("Std.{}", entry.name));
    updates.push_back({id, entry.target});
    names.AddFunction(entry.name, id);
  }
  return names;
}

ModuleLinker::Target& ModuleLinker::ReserveTarget(std::size_t module, std::uint32_t offset) {
  auto& targets = bindings_[module].targets;
  const auto [target, inserted] = targets.try_emplace(offset);
  if (inserted) target->second.id = functions_.Register(std::nullopt);
  return target->second;
}

code::FunctionId ModuleLinker::DefineFunction(std::size_t module, std::uint32_t offset,
                                              code::FunctionSignature signature) try {
  auto& target = ReserveTarget(module, offset);
  functions_.SetSignature(target.id, signature);
  if (offset == 0 && !target.export_name) {
    functions_.SetDiagnosticName(target.id, std::format("{}.__entry_point", modules_[module].name));
  }
  return target.id;
} catch (diagnostics::Error& error) {
  const diagnostics::DistributionSite site{{offset}};
  error.AddFrame(diagnostics::Stage::kLinking, site.ToLocation(modules_[module].name));
  throw;
}

code::FunctionId ModuleLinker::ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
                                               ReferenceSite site) try {
  if (const auto* local = std::get_if<distribution_bytecode::CodeOffset>(&target)) {
    auto& binding = ReserveTarget(module, local->byte_offset);
    if (!binding.first_reference) binding.first_reference = site;
    return binding.id;
  }

  const auto name = ExternalName(module, std::get<distribution_bytecode::ExternalSymbol>(target), site);
  return bindings_[module].visible.ResolveFunction(name);
} catch (diagnostics::Error& error) {
  error.AddFrame(diagnostics::Stage::kLinking, ReferenceLocation(module, site));
  throw;
}

GlobalTarget ModuleLinker::ResolveGlobal(std::size_t module, const distribution_bytecode::GlobalRef& target,
                                         ReferenceSite site) const try {
  if (const auto* local = std::get_if<distribution_bytecode::GlobalSlot>(&target)) {
    return AbsoluteSlot(modules_[module], *local, site.mnemonic);
  }

  const auto name = ExternalName(module, std::get<distribution_bytecode::ExternalSymbol>(target), site);
  return bindings_[module].visible.ResolveGlobal(name);
} catch (diagnostics::Error& error) {
  error.AddFrame(diagnostics::Stage::kLinking, ReferenceLocation(module, site));
  throw;
}

std::string_view ModuleLinker::ExternalName(std::size_t module, distribution_bytecode::ExternalSymbol symbol,
                                            ReferenceSite site) const {
  const auto offset = symbol.name.byte_offset;
  const auto* name = modules_[module].module.strings.Find(offset);
  if (!name) throw diagnostics::Error("invalid external {} name offset 0x{:08x}", site.mnemonic, offset);
  return name;
}

diagnostics::FunctionInfo ModuleLinker::Describe(std::size_t module, code::FunctionId owner,
                                                 diagnostics::DistributionOffset entry) const {
  return functions_.Describe(owner, diagnostics::SourcePosition{modules_[module].name, entry});
}

diagnostics::Location ModuleLinker::ReferenceLocation(std::size_t module, const ReferenceSite& site) const {
  return {.source = diagnostics::SourcePosition{modules_[module].name, site.offset, site.line},
          .function = Describe(module, site.owner, site.entry)};
}

code::FunctionId ModuleLinker::FinishModule(std::size_t module) const {
  VerifyTargets(module);
  const auto& targets = bindings_[module].targets;
  const auto entry = targets.find(0);
  if (entry == targets.end()) {
    diagnostics::Error error("no function starts at code offset 0");
    error.AddFrame(diagnostics::Stage::kVerification, {.source = diagnostics::SourcePosition{modules_[module].name}});
    throw error;
  }
  return entry->second.id;
}

void ModuleLinker::VerifyTargets(std::size_t module) const try {
  for (const auto& [offset, target] : bindings_[module].targets) {
    if (functions_.Get(target.id).signature) continue;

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
