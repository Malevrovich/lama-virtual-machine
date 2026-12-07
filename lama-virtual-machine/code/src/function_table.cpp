#include "code/code/function_table.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "code/verification/function_verifier.hpp"

namespace lama::execution {
namespace {

std::uint32_t ArgumentCount(const FunctionEntry& function, const CodeStore& code) {
  if (const auto* native = std::get_if<NativeFunction>(&function.target)) return native->argument_count;
  return code.GetFunctionCode(*std::get<BytecodeFunction>(function.target).entry_ip).argument_count;
}

}  // namespace

FunctionTable::FunctionTable(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("function table capacity exceeds the u32 function-count range");
  }
  functions_.resize(capacity);
  verified_.resize(capacity);
}

FunctionId FunctionTable::Register() { return Add({BytecodeFunction{}}); }

FunctionId FunctionTable::RegisterNative(NativeFunction function, std::string diagnostic_name) {
  if (function.adapter == nullptr) throw std::invalid_argument("native function requires an adapter");
  return Add({function}, std::move(diagnostic_name));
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

void FunctionTable::Publish(FunctionId function, const CodeStore& code, CodeIndex entry) {
  PublishTarget(function, code, {BytecodeFunction{entry}});
}

void FunctionTable::Publish(FunctionId function, const CodeStore& code, NativeFunction target) {
  PublishTarget(function, code, {target});
}

void FunctionTable::PublishTarget(FunctionId function, const CodeStore& code, FunctionEntry target) {
  const auto& previous = Get(function);
  if (const auto* bytecode = std::get_if<BytecodeFunction>(&target.target)) {
    const auto& version = code.GetFunctionCode(*bytecode->entry_ip);
    if (version.owner != function) {
      throw std::invalid_argument("code version at CodeIndex " + std::to_string(bytecode->entry_ip->value) +
                                  " is not owned by FunctionId " + std::to_string(function.value));
    }
  } else if (std::get<NativeFunction>(target.target).adapter == nullptr) {
    throw std::invalid_argument("native function requires an adapter");
  }

  const bool was_verified = verified_[function.value] != 0;
  if (was_verified && ArgumentCount(previous, code) != ArgumentCount(target, code)) {
    throw std::invalid_argument("cannot change arity of verified FunctionId " + std::to_string(function.value));
  }

  functions_[function.value] = target;
  verified_[function.value] = 0;
  if (was_verified) {
    VerifyCalls(function, code);
  }
}

void FunctionTable::VerifyCalls(FunctionId start, const CodeStore& code) {
  VerifyFunctionCalls(code, *this, start, verified_);
}

bool FunctionTable::IsVerified(FunctionId function) const {
  Get(function);
  return verified_[function.value] != 0;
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

}  // namespace lama::execution
