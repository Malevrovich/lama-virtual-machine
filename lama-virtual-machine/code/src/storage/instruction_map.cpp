#include "code/storage/instruction_map.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <utility>

#include "diagnostics/error.hpp"

namespace lama::code {

void InstructionMap::AddInstruction(BodyOffset start, std::optional<SourcePosition> source) {
  Append(start, std::move(source));
  complete_size_ = positions_.size();
}

void InstructionMap::AddEmpty(BodyOffset start, SourcePosition source) { Append(start, std::move(source)); }

void InstructionMap::Append(BodyOffset start, std::optional<SourcePosition> source) {
  positions_.push_back({start, std::move(source)});
  const auto& current = positions_.back().source;
  sequential_ = sequential_ && current && current->instruction;
  if (sequential_ && positions_.size() > 1) {
    const auto& previous = *positions_[positions_.size() - 2].source;
    sequential_ = previous.module == current->module && previous.instruction->value < current->instruction->value;
  }
}

std::optional<BodyOffset> InstructionMap::Resolve(DistributionOffset target) const noexcept {
  if (!sequential_) return std::nullopt;
  const auto positions = Complete();
  const auto it = std::ranges::lower_bound(positions, target.value, {},
                                           [](const auto& item) { return item.source->instruction->value; });
  if (it == positions.end() || it->source->instruction != target) return std::nullopt;
  return it->start;
}

std::optional<SourcePosition> InstructionMap::SourceAt(BodyOffset start) const {
  const auto* position = Find(start);
  return position ? position->source : std::nullopt;
}

void InstructionMap::SetLine(BodyOffset start, std::optional<std::uint32_t> line) {
  const auto index = FindIndex(start);
  if (!index || !positions_[*index].source) throw diagnostics::Error("instruction has no source position");
  positions_[*index].source->line = line;
}

const InstructionPosition* InstructionMap::Find(BodyOffset start) const noexcept {
  const auto index = FindIndex(start);
  return index ? &positions_[*index] : nullptr;
}

std::optional<std::size_t> InstructionMap::FindIndex(BodyOffset start) const noexcept {
  const auto positions = Complete();
  const auto it =
      std::ranges::upper_bound(positions, start.value, {}, [](const auto& item) { return item.start.value; });
  if (it == positions.begin() || std::prev(it)->start != start) return std::nullopt;
  return static_cast<std::size_t>(std::prev(it) - positions.begin());
}

const InstructionPosition* InstructionMap::Before(BodyOffset cursor) const noexcept {
  const auto positions = Complete();
  const auto it =
      std::ranges::lower_bound(positions, cursor.value, {}, [](const auto& item) { return item.start.value; });
  return it == positions.begin() ? nullptr : &*std::prev(it);
}

}  // namespace lama::code
