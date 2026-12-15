#include "code/operations/operation_registry.hpp"

#include <cstdint>
#include <string>
#include <utility>

#include "code/operations/core_operations.hpp"
#include "code/operations/operands.hpp"
#include "diagnostics/error.hpp"
#include "operations/operation_validation.hpp"

namespace lama::code {
namespace {

void ValidateStackCount(const OperationDesc& desc, const StackCount& count) {
  if (!detail::IsValidStackCount(desc.operands, count)) {
    throw diagnostics::Error("operation {}: stack count must reference an unsigned operand", desc.mnemonic);
  }
}

void ValidateRegistration(const OperationDesc& desc, OperationHandler handler) {
  if (desc.mnemonic.empty()) throw diagnostics::Error("operation mnemonic must not be empty");
  if (handler == nullptr) throw diagnostics::Error("operation {}: null handler", desc.mnemonic);

  // Every field must have a known width before the registry commits an ID.
  for (const auto kind : desc.operands) (void)detail::OperandSize(kind);

  ValidateStackCount(desc, desc.stack.required);
  ValidateStackCount(desc, desc.stack.popped);
  ValidateStackCount(desc, desc.stack.pushed);
}

}  // namespace

OperationRegistry::OperationRegistry() : handlers_(kMaxOpId + 1), descriptions_(kMaxOpId + 1) {
  core::Catalog::ForEach([this]<typename Operation>(Operation) {
    constexpr auto operands = Operation::operands.kinds;
    static_assert(!Operation::mnemonic.empty() && detail::IsValidStackCount(operands, Operation::stack.required) &&
                      detail::IsValidStackCount(operands, Operation::stack.popped) &&
                      detail::IsValidStackCount(operands, Operation::stack.pushed),
                  "invalid core operation");
    auto& next = Operation::id.Value() < kFirstExtendedOpId ? next_short_ : next_extended_;
    RegisterAt(next,
               {.mnemonic = std::string(Operation::mnemonic),
                .operands = {operands.begin(), operands.end()},
                .stack = Operation::stack},
               nullptr);
  });
}

OpId OperationRegistry::Register(OperationDesc desc, OperationHandler handler) {
  ValidateRegistration(desc, handler);
  auto& next = next_short_ < kFirstExtendedOpId ? next_short_ : next_extended_;
  return RegisterAt(next, std::move(desc), handler);
}

OpId OperationRegistry::RegisterExtended(OperationDesc desc, OperationHandler handler) {
  ValidateRegistration(desc, handler);
  return RegisterAt(next_extended_, std::move(desc), handler);
}

OpId OperationRegistry::RegisterAt(std::uint32_t& next, OperationDesc desc, OperationHandler handler) {
  if (next > kMaxOpId) {
    throw diagnostics::Error("operation registry exhausted the two-byte EXT opcode range");
  }

  const OpId id{next};
  descriptions_[next] = std::move(desc);
  handlers_[next] = handler;
  ++next;
  ++size_;
  return id;
}

OpId OperationRegistry::Cast(std::uint32_t opcode) const {
  if (opcode > kMaxOpId || descriptions_[opcode].mnemonic.empty()) {
    throw diagnostics::Error("unknown OpId {}", opcode);
  }
  return CastUnsafe(opcode);
}

std::size_t OperationRegistry::Size() const noexcept { return size_; }

}  // namespace lama::code
