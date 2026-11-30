#include "execution/operations/operation_registry.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace lama::execution {
namespace {

void ValidateStackCount(const OperationDesc& desc, const StackCount& count) {
  if (!count.count_operand_index) return;

  const auto index = *count.count_operand_index;
  if (index >= desc.operands.size() ||
      (desc.operands[index] != OperandKind::kU8 && desc.operands[index] != OperandKind::kU32)) {
    throw std::invalid_argument("operation " + desc.mnemonic + ": stack count must reference an unsigned operand");
  }
}

void ValidateDescription(const OperationDesc& desc, OperationHandler handler) {
  if (desc.mnemonic.empty()) throw std::invalid_argument("operation mnemonic must not be empty");
  if (handler == nullptr) throw std::invalid_argument("operation " + desc.mnemonic + ": null handler");

  ValidateStackCount(desc, desc.stack.required);
  ValidateStackCount(desc, desc.stack.popped);
  ValidateStackCount(desc, desc.stack.pushed);
}

}  // namespace

OpId OperationRegistry::Register(OperationDesc desc, OperationHandler handler) {
  ValidateDescription(desc, handler);
  if (handlers_.size() > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("operation registry exhausted the u32 OpId range");
  }

  const OpId id{static_cast<std::uint32_t>(handlers_.size())};
  descriptions_.push_back(std::move(desc));
  try {
    handlers_.push_back(handler);
  } catch (...) {
    descriptions_.pop_back();
    throw;
  }
  return id;
}

OperationHandler OperationRegistry::GetHandler(OpId id) const {
  if (id.value >= handlers_.size()) {
    throw std::out_of_range("unknown OpId " + std::to_string(id.value));
  }
  return GetHandlerUnsafe(id);
}

const OperationDesc& OperationRegistry::GetDescription(OpId id) const {
  if (id.value >= descriptions_.size()) {
    throw std::out_of_range("unknown OpId " + std::to_string(id.value));
  }
  return descriptions_[id.value];
}

std::size_t OperationRegistry::Size() const noexcept { return handlers_.size(); }

}  // namespace lama::execution
