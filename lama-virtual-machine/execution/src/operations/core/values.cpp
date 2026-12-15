#include "code/operations/core/values.hpp"

#include <algorithm>
#include <span>

#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::code::core {
namespace {

using execution::IsInteger;
using execution::Value;

Value BuildArrayFromStack(std::span<Value> slots) {
  // Barray registers one extra root per element and exits on pool overflow.
  if (slots.size() > MAX_EXTRA_ROOTS_NUMBER) [[unlikely]]
    throw diagnostics::Error("array length {} exceeds the runtime root limit {}", slots.size(), MAX_EXTRA_ROOTS_NUMBER);

  // The downward-growing stack holds the last element first. Barray reads in increasing address order.
  std::ranges::reverse(slots);
  return reinterpret_cast<Value>(Barray(slots.data(), execution::BoxInteger(slots.size())));
}

Value LoadElement(Value object, Value index) noexcept {
  return reinterpret_cast<Value>(Belem(reinterpret_cast<void*>(object), index));
}

Value StoreElement(Value object, Value index, Value value) {
  // Bsta treats a non-integer index as an indirect assignment.
  if (!IsInteger(index)) throw diagnostics::Error("expected an integer index");

  auto* data = reinterpret_cast<void*>(object);
  const auto kind = LkindOf(data);
  if (kind == STRING_TAG && !IsInteger(value)) throw diagnostics::Error("expected an integer for a string element");
  return reinterpret_cast<Value>(Bsta(data, index, reinterpret_cast<void*>(value)));
}

}  // namespace

void Const::Execute(execution::Vm& vm, OpId) {
  const auto [value] = vm.Take(operands);
  vm.Operands().Push(execution::BoxInteger(value));
}

void BuildArray::Execute(execution::Vm& vm, OpId) {
  const auto [count] = vm.Take(operands);
  vm.Operands().ApplyRuntime(count, vm.Frames().Current().base, BuildArrayFromStack);
}

void Elem::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyBinary(vm.Frames().Current().base, LoadElement); }

void Sta::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyTernary(vm.Frames().Current().base, StoreElement); }

void Drop::Execute(execution::Vm& vm, OpId) { (void)vm.Operands().Pop(vm.Frames().Current().base); }

void Dup::Execute(execution::Vm& vm, OpId) { vm.Operands().Duplicate(vm.Frames().Current().base); }

void Swap::Execute(execution::Vm& vm, OpId) { vm.Operands().Swap(vm.Frames().Current().base); }

}  // namespace lama::code::core
