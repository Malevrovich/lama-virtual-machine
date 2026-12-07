#include "call_linker.hpp"

#include <algorithm>
#include <format>
#include <variant>

#include "bytecode_loader/bytecode_module.hpp"
#include "diagnostics.hpp"
#include "code/code/function_table.hpp"
#include "stdlib/std_functions.hpp"

namespace lama::bytecode_translator::detail {
namespace {

bool ImportsStd(const NamedBytecodeModule& input) {
  const auto& imports = input.module.imports;
  return std::ranges::find(imports, "Std") != imports.end();
}

}  // namespace

CallLinker::CallLinker(execution::FunctionTable& functions, std::span<const NamedBytecodeModule> modules)
    : functions_(functions), modules_(modules), bindings_(modules.size()) {
  const auto exports = BuildExports();
  for (std::size_t module = 0; module < modules_.size(); ++module) {
    ImportFunctions(module, exports);
  }
}

CallLinker::Exports CallLinker::BuildExports() {
  Exports exports;
  for (std::size_t module = 0; module < modules_.size(); ++module) {
    exports.try_emplace(modules_[module].name, RegisterExports(module));
  }
  if (std::ranges::any_of(modules_, ImportsStd)) {
    exports.insert_or_assign("Std", RegisterStd());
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

CallLinker::Names CallLinker::RegisterStd() {
  Names names;
  for (const auto& entry : stdlib::StdFunctions()) {
    names.emplace(entry.name, functions_.RegisterNative(entry.target, std::format("Std.{}", entry.name)));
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
  if (inserted) target->second.id = functions_.Register();
  return target->second;
}

execution::FunctionId CallLinker::FunctionAt(std::size_t module, std::uint32_t offset) {
  return ReserveTarget(module, offset).id;
}

execution::FunctionId CallLinker::ResolveFunction(std::size_t module, const distribution_bytecode::FunctionRef& target,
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
    const auto& function = std::get<execution::BytecodeFunction>(functions_.Get(target.id).target);
    if (function.entry_ip) continue;

    if (const auto& site = target.first_reference) {
      const auto reason = std::format("local {} target 0x{:08x} is not a function entry", site->mnemonic, offset);
      FailInModule(name, site->line, site->offset, reason);
    }
    const auto reason = std::format("exported function '{}' is not at a function entry", *target.export_name);
    FailInModule(name, std::nullopt, offset, reason);
  }
}

}  // namespace lama::bytecode_translator::detail
