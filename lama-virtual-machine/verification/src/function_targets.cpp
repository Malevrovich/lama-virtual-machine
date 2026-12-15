#include <format>
#include <optional>
#include <string>
#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/functions/function_update.hpp"
#include "code/identifiers.hpp"
#include "code/storage/code_store.hpp"
#include "code/storage/instruction_map.hpp"
#include "function_batch_verifier.hpp"

namespace lama::code::detail {

FunctionVerifier::Target FunctionVerifier::RequireTarget(FunctionId target) const {
  const auto& entry = context_.functions.Get(target);
  if (!entry.signature) throw diagnostics::Error("unpublished FunctionId {}", target.value);
  if (const auto* update = FindPending(target)) {
    return {*entry.signature, std::get_if<FunctionBody>(&update->target), std::nullopt};
  }
  if (const auto* bytecode = std::get_if<BytecodeFunction>(&entry.target)) {
    if (!bytecode->entry_ip) throw diagnostics::Error("unpublished FunctionId {}", target.value);
    return {*entry.signature, nullptr, bytecode->entry_ip};
  }
  return {*entry.signature, nullptr, std::nullopt};
}

std::optional<SourcePosition> FunctionVerifier::EntrySource(const Target& resolved) const {
  if (resolved.pending_body) return resolved.pending_body->Positions().SourceAt(FunctionBody::kEntryOffset);
  if (resolved.published_entry) {
    const auto entry = *resolved.published_entry;
    return context_.code.GetFunctionCode(entry).Positions().SourceAt(FunctionBody::kEntryOffset);
  }
  return std::nullopt;
}

std::string FunctionVerifier::DescribeTarget(FunctionId target, const Target& resolved) const {
  std::string description;
  if (const auto name = context_.functions.GetDiagnosticName(target); !name.empty()) {
    description = std::format("'{}'", name);
  }
  if (const auto source = EntrySource(resolved); source && source->instruction) {
    if (description.empty()) description = "function";
    description += std::format(" at bytecode offset 0x{:08x} in module '{}{}'", source->instruction->value,
                               source->module, source->line ? std::format(":{}", *source->line) : "");
  }
  if (description.empty()) {
    description = std::format("{} FunctionId {}",
                              resolved.pending_body || resolved.published_entry ? "bytecode" : "native", target.value);
  }
  return description;
}

}  // namespace lama::code::detail
