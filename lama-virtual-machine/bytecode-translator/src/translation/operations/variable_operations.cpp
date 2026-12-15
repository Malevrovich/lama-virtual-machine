#include <concepts>
#include <cstdint>
#include <limits>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "bytecode_format/operands.hpp"
#include "code/storage/capture_plan_pool.hpp"
#include "diagnostics/error.hpp"
#include "translation/module_translator.hpp"

namespace lama::bytecode_translator::detail {
namespace {

void CheckSlotIndex(std::uint32_t index, std::uint32_t count, std::string_view kind, std::string_view mnemonic) {
  if (index >= count) {
    throw diagnostics::Error("{} {} index {} is out of range (count {})", mnemonic, kind, index, count);
  }
}

}  // namespace

std::uint32_t ModuleTranslator::ConvertOperand(const distribution_bytecode::GlobalRef& slot, Site site) const {
  const auto* local = std::get_if<distribution_bytecode::GlobalSlot>(&slot);
  if (!local) throw diagnostics::Error("{} of an external global is unsupported", site.mnemonic);

  CheckSlotIndex(local->index, globals_count_, "global", site.mnemonic);
  if (local->index > std::numeric_limits<std::uint32_t>::max() - globals_base_) {
    throw diagnostics::Error("{} global slot exceeds the u32 range", site.mnemonic);
  }
  return globals_base_ + local->index;
}

std::uint32_t ModuleTranslator::ConvertOperand(distribution_bytecode::LocalSlot slot, Site site) const {
  CheckSlotIndex(slot.index, local_count_, "local", site.mnemonic);
  return local_count_ - 1 - slot.index;
}

std::uint32_t ModuleTranslator::ConvertOperand(distribution_bytecode::ArgumentSlot slot, Site site) const {
  CheckSlotIndex(slot.index, argument_count_, "argument", site.mnemonic);
  return local_count_ + (argument_count_ - 1 - slot.index);
}

code::CapturePlanId ModuleTranslator::ConvertOperand(const distribution_bytecode::CaptureList& captures, Site site) {
  using Kind = code::CaptureSource::Kind;
  const auto source = [this, site]<typename Slot>(Slot slot) -> code::CaptureSource {
    if constexpr (std::convertible_to<Slot, distribution_bytecode::GlobalRef>) {
      return {Kind::kGlobal, ConvertOperand(distribution_bytecode::GlobalRef{slot}, site)};
    } else if constexpr (std::same_as<Slot, distribution_bytecode::CaptureSlot>) {
      return {Kind::kCapture, ConvertOperand(slot, site)};
    } else {
      return {Kind::kFrame, ConvertOperand(slot, site)};
    }
  };

  std::vector<code::CaptureSource> plan;
  plan.reserve(captures.size());
  for (const auto& capture : captures) plan.push_back(std::visit(source, capture));
  return context_.capture_plans.Append(std::move(plan));
}

}  // namespace lama::bytecode_translator::detail
