#include <span>

#include "code/operations/core/values.hpp"
#include "code/values/runtime_abi.hpp"
#include "execution/vm/vm.hpp"

namespace lama::code::core {
namespace {

using execution::Value;

void PushString(execution::Vm& vm, const char* literal) {
  vm.Operands().ApplyRuntime(0, vm.Frames().Current().base, [literal](std::span<Value>) {
    // Bstring takes the address of a slot holding a NUL-terminated literal, including a table suffix.
    auto address = reinterpret_cast<aint>(literal);
    return reinterpret_cast<Value>(Bstring(&address));
  });
}

}  // namespace

void String::Execute(execution::Vm& vm, OpId) {
  const auto [id] = vm.Take(operands);
  PushString(vm, vm.Literals().GetUnsafe(id).c_str());
}

void StringSuffix::Execute(execution::Vm& vm, OpId) {
  const auto [id, offset] = vm.Take(operands);
  PushString(vm, vm.Literals().GetUnsafe(id).c_str() + offset);
}

}  // namespace lama::code::core
