#include "dumper/instruction_sequence.hpp"

#include <algorithm>
#include <limits>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::dumper {

InstructionSequence::InstructionSequence(std::vector<Entry> entries) : entries_(std::move(entries)) {
  if (entries_.empty()) return;
  if (entries_.front().byte_offset != 0) {
    throw diagnostics::Error("first instruction must start at offset zero");
  }
  for (std::size_t i = 1; i < entries_.size(); ++i) {
    if (entries_[i - 1].instruction.Is<op::Eof>()) {
      throw diagnostics::Error("instructions after EOF");
    }
    if (entries_[i - 1].byte_offset >= entries_[i].byte_offset) {
      throw diagnostics::Error("instruction offsets must strictly increase");
    }
  }
  if (!entries_.back().instruction.Is<op::Eof>()) {
    throw diagnostics::Error("missing final EOF instruction");
  }
  if (entries_.back().byte_offset == std::numeric_limits<std::size_t>::max()) {
    throw diagnostics::Error("code size exceeds size_t");
  }
}

std::size_t InstructionSequence::ByteSize() const noexcept {
  return entries_.empty() ? 0 : entries_.back().byte_offset + 1;
}

InstructionSequence::const_iterator InstructionSequence::FindByOffset(std::size_t byte_offset) const {
  const auto it = std::ranges::lower_bound(entries_, byte_offset, {}, &Entry::byte_offset);
  if (it == end() || it->byte_offset != byte_offset) {
    return end();
  }
  return it;
}

const InstructionSequence::Entry& InstructionSequence::operator[](InstructionIndex index) const {
  return entries_[index.index];
}

InstructionSequence::const_iterator InstructionSequence::begin() const noexcept { return entries_.begin(); }

InstructionSequence::const_iterator InstructionSequence::end() const noexcept { return entries_.end(); }

}  // namespace lama::dumper
