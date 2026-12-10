#include "code/operations/core/control_flow.hpp"

#include "execution/vm/vm.hpp"

namespace lama::code::core {

void Begin::Execute(execution::Vm& vm, OpId) {
  const auto argument_count = vm.TakeU32();
  (void)argument_count;
  const auto local_count = vm.TakeU32();
  vm.Frames().AllocateLocals(local_count);
}

void End::Execute(execution::Vm& vm, OpId) { vm.SetIp(vm.Frames().Return()); }

void Call::Execute(execution::Vm& vm, OpId) {
  const FunctionId function{vm.TakeU32()};
  const auto argument_count = vm.TakeU32();
  vm.Call(function, argument_count);
}

void Eof::Execute(execution::Vm& vm, OpId) { vm.FinishModule(); }

}  // namespace lama::code::core
