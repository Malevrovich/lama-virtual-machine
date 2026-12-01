#include "execution/operations/core_operations.hpp"

#include <array>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "execution/operations/operation_registry.hpp"
#include "execution/vm/vm.hpp"
#include "operations/operation_validation.hpp"

namespace lama::execution {

void core::Begin::Execute(Vm& vm, OpId) {
  const auto argument_count = vm.TakeU32();
  (void)argument_count;  // The host's module entry supplies no arguments.
  const auto local_count = vm.TakeU32();
  vm.Begin(local_count);
}

void core::Const::Execute(Vm& vm, OpId) { vm.Push(BoxInteger(vm.TakeI32())); }

void core::End::Execute(Vm& vm, OpId) { vm.Return(); }

namespace {

struct CoreOperation {
  std::string_view mnemonic;
  std::span<const OperandKind> operands;
  StackEffect stack;
  OperationHandler handler;
};

template <typename... Operations>
constexpr auto MakeCatalog(std::tuple<Operations...>*) {
  return std::array{
      CoreOperation{Operations::mnemonic, Operations::operands, Operations::stack, Operations::Execute}...};
}

constexpr auto kCoreOperations = MakeCatalog(static_cast<core::Catalog*>(nullptr));

static_assert(kCoreOperations.size() == core::kOperationCount);
static_assert(
    [] {
      for (const auto& operation : kCoreOperations) {
        if (operation.mnemonic.empty() || operation.handler == nullptr ||
            !detail::IsValidStackCount(operation.operands, operation.stack.required) ||
            !detail::IsValidStackCount(operation.operands, operation.stack.popped) ||
            !detail::IsValidStackCount(operation.operands, operation.stack.pushed)) {
          return false;
        }
      }
      return true;
    }(),
    "invalid core operation catalog");

}  // namespace

void RegisterCoreOperations(OperationRegistry& registry) {
  if (registry.Size() != 0) throw std::logic_error("core operations require an empty registry");
  for (const auto& operation : kCoreOperations) {
    registry.Register({.mnemonic = std::string(operation.mnemonic),
                       .operands = {operation.operands.begin(), operation.operands.end()},
                       .stack = operation.stack},
                      operation.handler);
  }
}

}  // namespace lama::execution
