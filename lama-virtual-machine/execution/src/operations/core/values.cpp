#include "code/operations/core/values.hpp"

#include "execution/vm/vm.hpp"

namespace lama::execution::core {

void Const::Execute(Vm& vm, OpId) { vm.Operands().Push(BoxInteger(vm.TakeI32())); }

void Drop::Execute(Vm& vm, OpId) { (void)vm.Operands().Pop(vm.Frames().Current().base); }

void Dup::Execute(Vm& vm, OpId) { vm.Operands().Duplicate(vm.Frames().Current().base); }

void Swap::Execute(Vm& vm, OpId) { vm.Operands().Swap(vm.Frames().Current().base); }

}  // namespace lama::execution::core
