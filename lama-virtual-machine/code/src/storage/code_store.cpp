#include "code/storage/code_store.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>

#include "code/instructions/instruction_encoding.hpp"
#include "code/operations/core/control_flow.hpp"
#include "code/program_context.hpp"
#include "diagnostics/error.hpp"

namespace lama::code {

FunctionCode::FunctionCode(FunctionBody&& body, CodeIndex entry, std::span<std::byte> destination) noexcept
    : owner_(body.Owner()),
      entry_ip_(entry),
      byte_size_(static_cast<std::uint32_t>(destination.size())),
      instruction_map_(std::move(body).Place(destination, entry)) {}

const InstructionPosition* FunctionCode::GetExecutingInstruction(CodeIndex cursor) const noexcept {
  if (cursor <= entry_ip_ || cursor.value - entry_ip_.value > byte_size_) return nullptr;
  return instruction_map_.Before(BodyOffset{cursor.value - entry_ip_.value});
}

CodeStore::CodeStore(const OperationRegistry& registry, std::size_t capacity, std::size_t version_capacity)
    : registry_(registry), version_capacity_(version_capacity) {
  if (capacity < detail::OpcodeSize(core::Eof::id)) {
    throw diagnostics::Error("code capacity cannot fit EOF");
  }
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw diagnostics::Error("code capacity exceeds the u32 code-index range");
  }
  code_.resize(capacity);
  entries_.reserve(version_capacity);
  detail::WriteOpcode(code_, size_, core::Eof::id);
}

CodeIndex CodeStore::Append(FunctionBody&& body) noexcept {
  const CodeIndex entry{static_cast<std::uint32_t>(size_)};
  const auto destination = std::span(code_).subspan(size_, body.Bytes().size());
  entries_.push_back(FunctionCode(std::move(body), entry, destination));
  size_ += destination.size();
  return entry;
}

const FunctionCode& CodeStore::GetFunctionCode(CodeIndex entry) const {
  if (const auto* body = FindFunctionCode(entry)) return *body;
  throw diagnostics::Error("unknown function code at CodeIndex {}", entry.value);
}

const FunctionCode* CodeStore::FindFunctionCode(CodeIndex entry) const noexcept {
  const auto found = std::ranges::lower_bound(entries_, entry, {}, &FunctionCode::Entry);
  return found != entries_.end() && found->Entry() == entry ? &*found : nullptr;
}

const OperationRegistry& ProgramContext::Operations() const noexcept { return code.Operations(); }

}  // namespace lama::code
