#include <cstdint>
#include <limits>
#include <string_view>
#include <variant>

#include "bytecode_format/operands.hpp"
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

std::uint32_t ModuleTranslator::ConvertOperand(const distribution_bytecode::GlobalRef& slot, std::uint32_t,
                                               std::string_view mnemonic) const {
  const auto* local = std::get_if<distribution_bytecode::GlobalSlot>(&slot);
  if (!local) throw diagnostics::Error("{} of an external global is unsupported", mnemonic);

  CheckSlotIndex(local->index, globals_count_, "global", mnemonic);
  if (local->index > std::numeric_limits<std::uint32_t>::max() - globals_base_) {
    throw diagnostics::Error("{} global slot exceeds the u32 range", mnemonic);
  }
  return globals_base_ + local->index;
}

std::uint32_t ModuleTranslator::ConvertOperand(distribution_bytecode::LocalSlot slot, std::uint32_t,
                                               std::string_view mnemonic) const {
  CheckSlotIndex(slot.index, local_count_, "local", mnemonic);
  return local_count_ - 1 - slot.index;
}

std::uint32_t ModuleTranslator::ConvertOperand(distribution_bytecode::ArgumentSlot slot, std::uint32_t,
                                               std::string_view mnemonic) const {
  CheckSlotIndex(slot.index, argument_count_, "argument", mnemonic);
  return local_count_ + (argument_count_ - 1 - slot.index);
}

}  // namespace lama::bytecode_translator::detail
