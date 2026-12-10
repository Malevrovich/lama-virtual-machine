#include "code/operations/core/values.hpp"

#include "execution/vm/vm.hpp"

namespace lama::code::core {

void Const::Execute(execution::Vm& vm, OpId) { vm.Operands().Push(execution::BoxInteger(vm.TakeI32())); }

void Drop::Execute(execution::Vm& vm, OpId) { (void)vm.Operands().Pop(vm.Frames().Current().base); }

void Dup::Execute(execution::Vm& vm, OpId) { vm.Operands().Duplicate(vm.Frames().Current().base); }

void Swap::Execute(execution::Vm& vm, OpId) { vm.Operands().Swap(vm.Frames().Current().base); }

}  // namespace lama::code::core
