#include "code/operations/core/values.hpp"

#include <algorithm>
#include <cstdint>
#include <span>
#include <string_view>

#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"

namespace lama::code::core {
namespace {

using execution::IsInteger;
using execution::Value;

void CheckRootCount(std::uint32_t count, std::string_view what) {
  // Both constructors register one extra root per field and exit on pool overflow.
  if (count > MAX_EXTRA_ROOTS_NUMBER) [[unlikely]]
    throw diagnostics::Error("{} {} exceeds the runtime root limit {}", what, count, MAX_EXTRA_ROOTS_NUMBER);
}

template <auto Constructor>
Value BuildFromStack(std::span<Value> slots) noexcept {
  // The downward-growing stack holds the last argument first. Lama reads in increasing address order.
  std::ranges::reverse(slots);
  return reinterpret_cast<Value>(Constructor(slots.data(), execution::BoxInteger(slots.size())));
}

Value LoadElement(Value object, Value index) noexcept {
  return reinterpret_cast<Value>(Belem(reinterpret_cast<void*>(object), index));
}

Value StoreElement(Value object, Value index, Value value) {
  // Bsta treats a non-integer index as an indirect assignment.
  if (!IsInteger(index)) throw diagnostics::Error("expected an integer index");

  auto* data = reinterpret_cast<void*>(object);
  const auto kind = LkindOf(data);
  if (kind == CLOSURE_TAG && index == execution::BoxInteger(0))
    throw diagnostics::Error("cannot overwrite closure field 0");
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
  CheckRootCount(count, "array length");
  vm.Operands().ApplyRuntime(count, vm.Frames().Current().base, BuildFromStack<Barray>);
}

void BuildSexp::Execute(execution::Vm& vm, OpId) {
  const auto [tag, count] = vm.Take(operands);
  CheckRootCount(count, "S-expression field count");

  // The tag is the last argument to Bsexp, but only the fields use extra GC roots.
  vm.Operands().Push(tag.value);
  vm.Operands().ApplyRuntime(count + 1, vm.Frames().Current().base, BuildFromStack<Bsexp>);
}

void Elem::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyBinary(vm.Frames().Current().base, LoadElement); }

void Sta::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyTernary(vm.Frames().Current().base, StoreElement); }

void Drop::Execute(execution::Vm& vm, OpId) { (void)vm.Operands().Pop(vm.Frames().Current().base); }

void Dup::Execute(execution::Vm& vm, OpId) { vm.Operands().Duplicate(vm.Frames().Current().base); }

void Swap::Execute(execution::Vm& vm, OpId) { vm.Operands().Swap(vm.Frames().Current().base); }

}  // namespace lama::code::core
