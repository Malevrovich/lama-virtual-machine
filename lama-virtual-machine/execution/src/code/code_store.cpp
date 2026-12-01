#include "execution/code/code_store.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

namespace lama::execution {

FunctionCode::FunctionCode(const FunctionBody& body, CodeIndex entry)
    : owner(body.Owner()),
      entry_ip(entry),
      byte_size(static_cast<std::uint32_t>(body.Bytes().size())),
      source_map_(body.source_map_) {}

CodeStore::CodeStore(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("code capacity exceeds the u32 code-index range");
  }
  code_.resize(capacity);
}

void CodeStore::CheckAppend(const FunctionBody& body) const {
  if (body.Bytes().empty()) throw std::invalid_argument("cannot append an empty function body");
  if (body.Bytes().size() > Capacity() - size_) {
    throw std::length_error("code store exhausted for FunctionId " + std::to_string(body.Owner().value));
  }
  if (!body.finalized_) throw std::logic_error("finalize the function body before placement");
}

CodeIndex CodeStore::Append(const FunctionBody& body) {
  CheckAppend(body);
  const CodeIndex entry{static_cast<std::uint32_t>(size_)};

  // All allocations and checks finish before the non-throwing copy and relocation.
  entries_.push_back(FunctionCode(body, entry));
  body.CopyTo(std::span(code_).subspan(size_, body.Bytes().size()), entry);
  size_ += body.Bytes().size();
  return entry;
}

const FunctionCode& CodeStore::GetFunctionCode(CodeIndex entry) const {
  const auto found = std::lower_bound(
      entries_.begin(), entries_.end(), entry,
      [](const FunctionCode& function_code, CodeIndex value) { return function_code.entry_ip < value; });
  if (found == entries_.end() || found->entry_ip != entry) {
    throw std::out_of_range("unknown function code at CodeIndex " + std::to_string(entry.value));
  }
  return *found;
}

std::optional<SourcePosition> CodeStore::GetSourcePositionBefore(CodeIndex entry, CodeIndex cursor) const {
  const auto& body = GetFunctionCode(entry);
  if (cursor < entry || cursor.value - entry.value > body.byte_size) {
    throw std::out_of_range("cursor is outside the function body");
  }
  return body.source_map_.GetSourcePositionBefore(cursor.value - entry.value);
}

std::optional<SourcePosition> CodeStore::GetSourcePosition(CodeIndex instruction_ip) const {
  const auto next_entry = std::upper_bound(
      entries_.begin(), entries_.end(), instruction_ip,
      [](CodeIndex value, const FunctionCode& function_code) { return value < function_code.entry_ip; });
  if (next_entry != entries_.begin()) {
    const auto& function_code = *std::prev(next_entry);
    return function_code.source_map_.GetSourcePosition(instruction_ip.value - function_code.entry_ip.value);
  }
  throw std::out_of_range("no instruction at CodeIndex " + std::to_string(instruction_ip.value));
}

}  // namespace lama::execution
