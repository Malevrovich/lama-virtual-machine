#include "code/operations/core/arithmetic.hpp"

#include <bit>
#include <cstdint>
#include <functional>

#include "diagnostics/program_error.hpp"
#include "execution/vm/vm.hpp"

namespace lama::execution::core {

namespace {

/// @brief Boxes the low 63 bits to reproduce Lama arithmetic on overflow without signed overflow.
constexpr Value BoxWrappingInteger(std::uint64_t integer) noexcept {
  return std::bit_cast<Value>((integer << 1) | std::uint64_t{1});
}

template <typename Operation>
void ApplyIntegers(Vm& vm, const Operation& operation) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, [&](Value left, Value right) {
    const auto x = UnboxInteger(left);
    const auto y = UnboxInteger(right);
    return BoxWrappingInteger(static_cast<std::uint64_t>(operation(x, y)));
  });
}

}  // namespace

void Add::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::plus<Value>{}); }

void Sub::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::minus<Value>{}); }

void Mul::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::multiplies<std::uint64_t>{}); }

void Div::Execute(Vm& vm, OpId) {
  ApplyIntegers(vm, [](Value left, Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::ProgramError("division by zero");
    return left / right;
  });
}

void Mod::Execute(Vm& vm, OpId) {
  ApplyIntegers(vm, [](Value left, Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::ProgramError("remainder by zero");
    return left % right;
  });
}

void Lt::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::less<Value>{}); }

void Le::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::less_equal<Value>{}); }

void Gt::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::greater<Value>{}); }

void Ge::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::greater_equal<Value>{}); }

void Eq::Execute(Vm& vm, OpId) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base,
                            [](Value left, Value right) noexcept { return BoxInteger(left == right); });
}

void Ne::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::not_equal_to<Value>{}); }

void And::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::logical_and<Value>{}); }

void Or::Execute(Vm& vm, OpId) { ApplyIntegers(vm, std::logical_or<Value>{}); }

}  // namespace lama::execution::core
