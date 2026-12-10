#include "code/functions/function_table.hpp"

#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace lama::code {

FunctionTable::FunctionTable(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("function table capacity exceeds the u32 function-count range");
  }
  functions_.resize(capacity);
}

FunctionId FunctionTable::Register(std::optional<std::uint32_t> argument_count) {
  return Add({argument_count, BytecodeFunction{}});
}

void FunctionTable::SetArgumentCount(FunctionId function, std::uint32_t argument_count) {
  const auto current = Get(function).argument_count;
  if (current && *current != argument_count) {
    throw std::invalid_argument("cannot change argument count of FunctionId " + std::to_string(function.value));
  }
  functions_[function.value].argument_count = argument_count;
}

std::uint32_t FunctionTable::GetArgumentCount(FunctionId function) const {
  const auto argument_count = Get(function).argument_count;
  if (!argument_count) {
    throw std::logic_error("argument count of FunctionId " + std::to_string(function.value) + " is unknown");
  }
  return *argument_count;
}

FunctionId FunctionTable::RegisterNative(NativeFunction function, std::string diagnostic_name) {
  if (function.adapter == nullptr) throw std::invalid_argument("native function requires an adapter");
  return Add({function.argument_count, function}, std::move(diagnostic_name));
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

FunctionId FunctionTable::Add(FunctionEntry entry, std::string diagnostic_name) {
  if (size_ == Capacity()) throw std::length_error("function table exhausted");
  const FunctionId id{static_cast<std::uint32_t>(size_)};
  if (!diagnostic_name.empty()) diagnostic_names_.emplace(id.value, std::move(diagnostic_name));
  functions_[size_++] = entry;
  return id;
}

const FunctionEntry& FunctionTable::Get(FunctionId function) const {
  if (function.value >= size_) {
    throw std::out_of_range("unknown FunctionId " + std::to_string(function.value));
  }
  return GetUnsafe(function);
}

CodeIndex FunctionTable::GetEntry(FunctionId function) const {
  const auto& record = Get(function);
  const auto* bytecode = std::get_if<BytecodeFunction>(&record.target);
  if (bytecode == nullptr) {
    throw std::logic_error("native FunctionId " + std::to_string(function.value) + " has no bytecode entry");
  }
  if (!bytecode->entry_ip) {
    throw std::logic_error("unpublished FunctionId " + std::to_string(function.value));
  }
  return *bytecode->entry_ip;
}

}  // namespace lama::code
