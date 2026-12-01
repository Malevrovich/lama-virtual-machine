#include "execution/code/function_table.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace lama::execution {

FunctionId FunctionTable::Register(std::string name) {
  if (functions_.size() > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("function table exhausted the u32 FunctionId range");
  }
  const FunctionId id{static_cast<std::uint32_t>(functions_.size())};
  functions_.push_back({std::move(name), std::nullopt});
  return id;
}

void FunctionTable::Publish(FunctionId function, const CodeStore& code, CodeIndex entry) {
  Get(function);
  if (code.GetFunctionCode(entry).owner != function) {
    throw std::invalid_argument("code version at CodeIndex " + std::to_string(entry.value) +
                                " is not owned by FunctionId " + std::to_string(function.value));
  }
  functions_[function.value].entry_ip = entry;
}

const FunctionEntry& FunctionTable::Get(FunctionId function) const {
  if (function.value >= functions_.size()) {
    throw std::out_of_range("unknown FunctionId " + std::to_string(function.value));
  }
  return functions_[function.value];
}

CodeIndex FunctionTable::GetEntry(FunctionId function) const {
  const auto& record = Get(function);
  if (!record.entry_ip) {
    throw std::logic_error("unpublished FunctionId " + std::to_string(function.value) + " (" + record.name + ")");
  }
  return *record.entry_ip;
}

}  // namespace lama::execution
