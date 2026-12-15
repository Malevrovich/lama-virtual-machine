#include <concepts>
#include <cstdint>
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

void ModuleTranslator::Translate(const file::LoadGlobal& operation, std::uint32_t offset) {
  TranslateGlobal<core::LoadGlobal, core::LoadNativeGlobal>(operation.source, {offset, operation.mnemonic});
}

void ModuleTranslator::Translate(const file::StoreGlobal& operation, std::uint32_t offset) {
  TranslateGlobal<core::StoreGlobal, core::StoreNativeGlobal>(operation.destination, {offset, operation.mnemonic});
}

template <typename Regular, typename Native>
void ModuleTranslator::TranslateGlobal(const distribution_bytecode::GlobalRef& ref, Site site) {
  auto& body = RequireBody(site.mnemonic);
  const auto target = ConvertOperand(ref, site);
  if (const auto* slot = std::get_if<std::uint32_t>(&target)) {
    body.EmitAt(SourceAt(site.offset), Regular{}, *slot);
  } else {
    body.EmitAt(SourceAt(site.offset), Native{}, std::get<code::NativeGlobalId>(target));
  }
}

GlobalTarget ModuleTranslator::ConvertOperand(const distribution_bytecode::GlobalRef& slot, Site site) const {
  return linker_.ResolveGlobal(module_index_, slot, ReferenceAt(site));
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
      const auto target = ConvertOperand(distribution_bytecode::GlobalRef{slot}, site);
      if (const auto* index = std::get_if<std::uint32_t>(&target)) return {Kind::kGlobal, *index};
      return {Kind::kNativeGlobal, std::get<code::NativeGlobalId>(target).value};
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
