#include "code/functions/function_table.hpp"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::code {

FunctionTable::FunctionTable(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw diagnostics::Error("function table capacity exceeds the u32 function-count range");
  }
  functions_.resize(capacity);
  update_indices_.resize(capacity);
}

FunctionId FunctionTable::Register(std::optional<FunctionSignature> signature) {
  return Add({signature, BytecodeFunction{}});
}

void FunctionTable::SetSignature(FunctionId function, FunctionSignature signature) {
  const auto& current = Get(function).signature;
  if (current && *current != signature) {
    throw diagnostics::Error("cannot change the signature of FunctionId {}", function.value);
  }
  functions_[function.value].signature = signature;
}

const FunctionSignature& FunctionTable::GetSignature(FunctionId function) const {
  const auto& signature = Get(function).signature;
  if (!signature) throw diagnostics::Error("signature of FunctionId {} is unknown", function.value);
  return *signature;
}

FunctionId FunctionTable::RegisterNative(NativeFunction function, std::string diagnostic_name) {
  if (function.adapter == nullptr) throw diagnostics::Error("native function requires an adapter");
  return Add({FunctionSignature{function.arity}, function.adapter}, std::move(diagnostic_name));
}

void FunctionTable::Publish(FunctionId function, FunctionEntry::Target target) noexcept {
  functions_[function.value].target = target;
}

void FunctionTable::SetDiagnosticName(FunctionId function, std::string name) {
  Get(function);
  diagnostic_names_.insert_or_assign(function.value, std::move(name));
}

std::string_view FunctionTable::GetDiagnosticName(FunctionId function) const {
  const auto found = diagnostic_names_.find(function.value);
  if (found == diagnostic_names_.end()) return {};
  return found->second;
}

diagnostics::FunctionInfo FunctionTable::Describe(FunctionId function,
                                                  const std::optional<diagnostics::SourcePosition>& entry) const {
  diagnostics::FunctionInfo info{function.value, std::string(GetDiagnosticName(function))};
  if (entry) {
    info.module = entry->module;
    info.entry = entry->instruction;
  }
  return info;
}

FunctionId FunctionTable::Add(FunctionEntry entry, std::string diagnostic_name) {
  if (size_ == Capacity()) throw diagnostics::Error("function table exhausted");
  const FunctionId id{static_cast<std::uint32_t>(size_)};
  if (!diagnostic_name.empty()) diagnostic_names_.emplace(id.value, std::move(diagnostic_name));
  functions_[size_++] = entry;
  return id;
}

const FunctionEntry& FunctionTable::Get(FunctionId function) const {
  if (function.value >= size_) {
    throw diagnostics::Error("unknown FunctionId {}", function.value);
  }
  return GetUnsafe(function);
}

CodeIndex FunctionTable::GetEntry(FunctionId function) const {
  const auto& record = Get(function);
  const auto* bytecode = std::get_if<BytecodeFunction>(&record.target);
  if (bytecode == nullptr) {
    throw diagnostics::Error("native FunctionId {} has no bytecode entry", function.value);
  }
  if (!bytecode->entry_ip) {
    throw diagnostics::Error("unpublished FunctionId {}", function.value);
  }
  return *bytecode->entry_ip;
}

}  // namespace lama::code
