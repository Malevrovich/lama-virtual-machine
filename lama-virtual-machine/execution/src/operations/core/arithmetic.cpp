#include "code/operations/core/arithmetic.hpp"

#include <bit>
#include <cstdint>
#include <functional>

#include "diagnostics/program_error.hpp"
#include "execution/vm/vm.hpp"

namespace lama::code::core {

namespace {

/// @brief Boxes the low 63 bits to reproduce Lama arithmetic on overflow without signed overflow.
constexpr execution::Value BoxWrappingInteger(std::uint64_t integer) noexcept {
  return std::bit_cast<execution::Value>((integer << 1) | std::uint64_t{1});
}

template <typename Operation>
void ApplyIntegers(execution::Vm& vm, const Operation& operation) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, [&](execution::Value left, execution::Value right) {
    const auto x = execution::UnboxInteger(left);
    const auto y = execution::UnboxInteger(right);
    return BoxWrappingInteger(static_cast<std::uint64_t>(operation(x, y)));
  });
}

}  // namespace

void Add::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::plus<execution::Value>{}); }

void Sub::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::minus<execution::Value>{}); }

void Mul::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::multiplies<std::uint64_t>{}); }

void Div::Execute(execution::Vm& vm, OpId) {
  ApplyIntegers(vm, [](execution::Value left, execution::Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::ProgramError("division by zero");
    return left / right;
  });
}

void Mod::Execute(execution::Vm& vm, OpId) {
  ApplyIntegers(vm, [](execution::Value left, execution::Value right) {
    if (right == 0) [[unlikely]]
      throw diagnostics::ProgramError("remainder by zero");
    return left % right;
  });
}

void Lt::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::less<execution::Value>{}); }

void Le::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::less_equal<execution::Value>{}); }

void Gt::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::greater<execution::Value>{}); }

void Ge::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::greater_equal<execution::Value>{}); }

void Eq::Execute(execution::Vm& vm, OpId) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, [](execution::Value left, execution::Value right) noexcept {
    return execution::BoxInteger(left == right);
  });
}

void Ne::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::not_equal_to<execution::Value>{}); }

void And::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::logical_and<execution::Value>{}); }

void Or::Execute(execution::Vm& vm, OpId) { ApplyIntegers(vm, std::logical_or<execution::Value>{}); }

}  // namespace lama::code::core
