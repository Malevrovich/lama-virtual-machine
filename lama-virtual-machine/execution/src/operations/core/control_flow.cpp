#include "code/operations/core/control_flow.hpp"

#include "execution/vm/vm.hpp"

namespace lama::code::core {

void Begin::Execute(execution::Vm& vm, OpId) {
  const auto [argument_count, local_count] = vm.Take(operands);
  vm.Frames().AllocateLocals(local_count);
}

void End::Execute(execution::Vm& vm, OpId) { vm.SetIp(vm.Frames().Return()); }

void Call::Execute(execution::Vm& vm, OpId) {
  const auto [function, argument_count] = vm.Take(operands);
  vm.Call(function, argument_count);
}

void Jump::Execute(execution::Vm& vm, OpId) noexcept {
  const auto [target] = vm.Take(operands);
  vm.SetIp(target);
}

void JumpZero::Execute(execution::Vm& vm, OpId) {
  const auto [target] = vm.Take(operands);
  const auto condition = execution::UnboxInteger(vm.Operands().Pop(vm.Frames().Current().base));
  if (condition == 0) vm.SetIp(target);
}

void JumpNonzero::Execute(execution::Vm& vm, OpId) {
  const auto [target] = vm.Take(operands);
  const auto condition = execution::UnboxInteger(vm.Operands().Pop(vm.Frames().Current().base));
  if (condition != 0) vm.SetIp(target);
}

void Eof::Execute(execution::Vm& vm, OpId) { vm.FinishModule(); }

}  // namespace lama::code::core
