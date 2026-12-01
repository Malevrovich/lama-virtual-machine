#include "execution/operations/core_operations.hpp"

#include "execution/vm/vm.hpp"

namespace lama::execution::core {

void Begin::Execute(Vm& vm, OpId) {
  const auto argument_count = vm.TakeU32();
  (void)argument_count;  // The host's module entry supplies no arguments.
  const auto local_count = vm.TakeU32();
  vm.Begin(local_count);
}

void Const::Execute(Vm& vm, OpId) { vm.Push(BoxInteger(vm.TakeI32())); }

void End::Execute(Vm& vm, OpId) { vm.Return(); }

}  // namespace lama::execution::core
