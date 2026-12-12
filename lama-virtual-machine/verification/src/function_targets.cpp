#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/function_table.hpp"
#include "code/identifiers.hpp"
#include "code/storage/code_store.hpp"
#include "code/storage/source_map.hpp"
#include "diagnostics/program_error.hpp"
#include "function_batch_verifier.hpp"

namespace lama::code::detail {

std::optional<FunctionVerifier::Signature> FunctionVerifier::FindTarget(FunctionId target) const {
  const auto& entry = context_.functions.Get(target);
  if (!entry.argument_count) return std::nullopt;
  const auto argument_count = *entry.argument_count;
  if (const auto found = pending_.find(target.value); found != pending_.end()) {
    return Signature{argument_count, found->second, std::nullopt};
  }
  if (const auto* bytecode = std::get_if<BytecodeFunction>(&entry.target)) {
    if (!bytecode->entry_ip) return std::nullopt;
    return Signature{argument_count, nullptr, bytecode->entry_ip};
  }
  return Signature{argument_count, nullptr, std::nullopt};
}

std::optional<SourcePosition> FunctionVerifier::EntrySource(const Signature& signature) const {
  if (signature.pending_body) return signature.pending_body->GetSourcePositionBefore(0);
  if (signature.published_entry) {
    const auto entry = *signature.published_entry;
    return context_.code.GetSourcePositionBefore(entry, entry);
  }
  return std::nullopt;
}

std::string FunctionVerifier::DescribeTarget(FunctionId target, const Signature& signature) const {
  std::string description;
  if (const auto name = context_.functions.GetDiagnosticName(target); !name.empty()) {
    description = std::format("'{}'", name);
  }
  if (const auto source = EntrySource(signature)) {
    if (description.empty()) description = "function";
    description += std::format(" at bytecode offset 0x{:08x} in {}", source->byte_offset,
                               diagnostics::DescribeModule(source->module, source->line));
  }
  if (description.empty()) {
    description = signature.pending_body || signature.published_entry ? "a bytecode function" : "a native function";
  }
  return description;
}

void FunctionVerifier::FailAt(const FunctionBody& body, std::size_t offset, std::string_view message) {
  if (const auto source = body.GetSourcePositionBefore(static_cast<std::uint32_t>(offset))) {
    throw diagnostics::ProgramError(std::string(message), ToDiagnosticLocation(*source));
  }
  throw std::runtime_error(std::format("FunctionId {} at body offset {}: {}", body.Owner().value, offset, message));
}

}  // namespace lama::code::detail
