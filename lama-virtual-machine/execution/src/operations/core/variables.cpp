#include "code/operations/core/variables.hpp"

#include "execution/vm/vm.hpp"

namespace lama::code::core {

void LoadGlobal::Execute(execution::Vm& vm, OpId) {
  const auto [slot] = vm.Take(operands);
  vm.Operands().Push(vm.Globals().AtUnsafe(slot));
}

void StoreGlobal::Execute(execution::Vm& vm, OpId) {
  const auto [slot] = vm.Take(operands);
  vm.Globals().AtUnsafe(slot) = vm.Operands().Top(vm.Frames().Current().base);
}

void LoadNativeGlobal::Execute(execution::Vm& vm, OpId) {
  const auto [id] = vm.Take(operands);
  vm.Operands().Push(vm.NativeGlobal(id).Load());
}

void StoreNativeGlobal::Execute(execution::Vm& vm, OpId) {
  const auto [id] = vm.Take(operands);
  vm.NativeGlobal(id).Store(vm.Operands().Top(vm.Frames().Current().base));
}

void LoadFrame::Execute(execution::Vm& vm, OpId) {
  const auto [offset] = vm.Take(operands);
  const auto base = vm.Frames().Current().base;
  auto& stack = vm.Operands();
  stack.Push(stack.FrameSlotUnsafe(base, offset));
}

void StoreFrame::Execute(execution::Vm& vm, OpId) {
  const auto [offset] = vm.Take(operands);
  const auto base = vm.Frames().Current().base;
  auto& stack = vm.Operands();
  stack.FrameSlotUnsafe(base, offset) = stack.Top(base);
}

}  // namespace lama::code::core
