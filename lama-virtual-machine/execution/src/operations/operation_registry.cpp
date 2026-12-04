#include "execution/operations/operation_registry.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "execution/operations/core_operations.hpp"
#include "operations/operation_validation.hpp"

namespace lama::execution {
namespace {

void ValidateStackCount(const OperationDesc& desc, const StackCount& count) {
  if (!detail::IsValidStackCount(desc.operands, count)) {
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

template <typename Operation>
void RegisterOperation(OperationRegistry& registry) {
  constexpr OperationHandler handler = Operation::Execute;
  static_assert(!Operation::mnemonic.empty() && handler != nullptr &&
                    detail::IsValidStackCount(Operation::operands, Operation::stack.required) &&
                    detail::IsValidStackCount(Operation::operands, Operation::stack.popped) &&
                    detail::IsValidStackCount(Operation::operands, Operation::stack.pushed),
                "invalid core operation");
  OperationDesc desc{.mnemonic = std::string(Operation::mnemonic),
                     .operands = {Operation::operands.begin(), Operation::operands.end()},
                     .stack = Operation::stack};
  if constexpr (Operation::id.Value() < kFirstExtendedOpId) {
    registry.Register(std::move(desc), handler);
  } else {
    registry.RegisterExtended(std::move(desc), handler);
  }
}

template <typename... Operations>
void RegisterCatalog(OperationRegistry& registry, impl::OperationCatalog<Operations...>) {
  (
      [&] {
        if constexpr (!std::is_same_v<Operations, impl::Extended>) RegisterOperation<Operations>(registry);
      }(),
      ...);
}

}  // namespace

OperationRegistry::OperationRegistry() : handlers_(kMaxOpId + 1), descriptions_(kMaxOpId + 1) {
  RegisterCatalog(*this, core::Catalog{});
}

OpId OperationRegistry::Register(OperationDesc desc, OperationHandler handler) {
  auto& next = next_short_ < kFirstExtendedOpId ? next_short_ : next_extended_;
  return RegisterAt(next, std::move(desc), handler);
}

OpId OperationRegistry::RegisterExtended(OperationDesc desc, OperationHandler handler) {
  return RegisterAt(next_extended_, std::move(desc), handler);
}

OpId OperationRegistry::RegisterAt(std::uint32_t& next, OperationDesc desc, OperationHandler handler) {
  ValidateDescription(desc, handler);
  if (next > kMaxOpId) {
    throw std::length_error("operation registry exhausted the two-byte EXT opcode range");
  }

  const OpId id{next};
  descriptions_[next] = std::move(desc);
  handlers_[next] = handler;
  ++next;
  ++size_;
  return id;
}

OpId OperationRegistry::Cast(std::uint32_t opcode) const {
  if (opcode > kMaxOpId || handlers_[opcode] == nullptr) {
    throw std::out_of_range("unknown OpId " + std::to_string(opcode));
  }
  return CastUnsafe(opcode);
}

std::size_t OperationRegistry::Size() const noexcept { return size_; }

}  // namespace lama::execution
