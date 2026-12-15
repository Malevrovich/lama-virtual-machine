#include "code/operations/core/arithmetic.hpp"

#include <cstdint>
#include <functional>

#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/value.hpp"

namespace lama::code::core {

namespace {

template <typename Operation>
void ApplyIntegers(execution::Vm& vm, const Operation& operation) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, [&](runtime::Value left, runtime::Value right) {
    const auto x = runtime::UnboxInteger(left);
    const auto y = runtime::UnboxInteger(right);
    return runtime::BoxInteger(static_cast<runtime::Value>(operation(x, y)));
  });
}

}  // namespace

void Add::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::plus<runtime::Value>{}); }

void Sub::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::minus<runtime::Value>{}); }

void Mul::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::multiplies<std::uint64_t>{}); }

void Div::Execute(execution::Vm& vm, OpId) {
  ApplyIntegers(vm, [](runtime::Value left, runtime::Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::Error("division by zero");
    return left / right;
  });
}

void Mod::Execute(execution::Vm& vm, OpId) {
  ApplyIntegers(vm, [](runtime::Value left, runtime::Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::Error("remainder by zero");
    return left % right;
  });
}

void Lt::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::less<runtime::Value>{}); }

void Le::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::less_equal<runtime::Value>{}); }

void Gt::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::greater<runtime::Value>{}); }

void Ge::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::greater_equal<runtime::Value>{}); }

void Eq::Execute(execution::Vm& vm, OpId) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, [](runtime::Value left, runtime::Value right) noexcept {
    return runtime::BoxInteger(left == right);
  });
}

void Ne::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::not_equal_to<runtime::Value>{}); }

void And::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::logical_and<runtime::Value>{}); }

void Or::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::logical_or<runtime::Value>{}); }

}  // namespace lama::code::core
