#include "code/operations/core_operations.hpp"

#include "execution/vm/vm.hpp"

namespace lama::execution {

void detail::BindCoreHandlers(OperationRegistry& registry) noexcept {
  core::Catalog::ForEach(
      [&registry]<typename Operation>(Operation) { registry.BindCoreHandler(Operation::id, &Operation::Execute); });
}

namespace core {

void Begin::Execute(Vm& vm, OpId) {
  const auto argument_count = vm.TakeU32();
  (void)argument_count;
  const auto local_count = vm.TakeU32();
  vm.Frames().AllocateLocals(local_count);
}

void Const::Execute(Vm& vm, OpId) { vm.Push(BoxInteger(vm.TakeI32())); }

void End::Execute(Vm& vm, OpId) { vm.SetIp(vm.Frames().Return()); }

void Call::Execute(Vm& vm, OpId) {
  const FunctionId function{vm.TakeU32()};
  const auto argument_count = vm.TakeU32();
  vm.Call(function, argument_count);
}

void Eof::Execute(Vm& vm, OpId) { vm.FinishModule(); }

}  // namespace core
}  // namespace lama::execution
