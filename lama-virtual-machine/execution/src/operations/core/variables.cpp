#include "code/operations/core/variables.hpp"

#include "execution/vm/vm.hpp"

namespace lama::code::core {

void LoadGlobal::Execute(execution::Vm& vm, OpId) {
  const auto slot = vm.TakeU32();
  vm.Operands().Push(vm.Globals().AtUnsafe(slot));
}

void StoreGlobal::Execute(execution::Vm& vm, OpId) {
  const auto slot = vm.TakeU32();
  vm.Globals().AtUnsafe(slot) = vm.Operands().Top(vm.Frames().Current().base);
}

void LoadFrame::Execute(execution::Vm& vm, OpId) {
  const auto offset = vm.TakeU32();
  const auto base = vm.Frames().Current().base;
  auto& operands = vm.Operands();
  operands.Push(operands.FrameSlotUnsafe(base, offset));
}

void StoreFrame::Execute(execution::Vm& vm, OpId) {
  const auto offset = vm.TakeU32();
  const auto base = vm.Frames().Current().base;
  auto& operands = vm.Operands();
  operands.FrameSlotUnsafe(base, offset) = operands.Top(base);
}

}  // namespace lama::code::core
