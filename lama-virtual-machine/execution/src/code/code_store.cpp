#include "execution/code/code_store.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include "binary_io/bytes.hpp"
#include "code/instruction_encoding.hpp"
#include "execution/operations/core_operations.hpp"
#include "execution/verification/function_verifier.hpp"

namespace lama::execution {

FunctionCode::FunctionCode(const FunctionBody& body, CodeIndex entry)
    : owner(body.Owner()),
      entry_ip(entry),
      byte_size(static_cast<std::uint32_t>(body.Bytes().size())),
      argument_count(
          binary_io::ReadNativeUnsafe<std::uint32_t>(body.Bytes().data() + detail::OpcodeSize(core::Begin::id))),
      source_map_(body.source_map_) {}

CodeStore::CodeStore(const OperationRegistry& registry, std::size_t capacity) : registry_(registry) {
  if (capacity < detail::OpcodeSize(core::Eof::id)) {
    throw std::length_error("code capacity cannot fit EOF");
  }
  if (capacity > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("code capacity exceeds the u32 code-index range");
  }
  code_.resize(capacity);
  detail::WriteOpcode(code_, size_, core::Eof::id);
}

CodeIndex CodeStore::Append(const FunctionBody& body) {
  if (body.Bytes().size() > Capacity() - size_) {
    throw std::length_error("code store exhausted for FunctionId " + std::to_string(body.Owner().value));
  }

  VerifyFunctionBodyStructure(body.Bytes(), registry_, body.Owner());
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
      [](const FunctionCode& function_code, CodeIndex value) noexcept { return function_code.entry_ip < value; });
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

}  // namespace lama::execution
