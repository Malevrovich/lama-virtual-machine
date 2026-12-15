#include "code/operations/core/patterns.hpp"

#include <cstdint>

#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"

namespace lama::code::core {
namespace {

using execution::BoxInteger;
using execution::Value;

template <auto Predicate>
void ApplyPattern(execution::Vm& vm, auto... args) {
  vm.Operands().ApplyUnary(vm.Frames().Current().base,
                           [=](Value value) noexcept { return Predicate(reinterpret_cast<void*>(value), args...); });
}

Value MatchesString(Value value, Value pattern) {
  // ASSERT_STRING checks heap tags but lets tagged integers through.
  if (!pattern || execution::IsInteger(pattern)) throw diagnostics::Error("expected a string pattern");
  return Bstring_patt(reinterpret_cast<void*>(value), reinterpret_cast<void*>(pattern));
}

void MatchFailure(execution::Vm& vm, std::int32_t line, std::int32_t column, bool keep) {
  const auto base = vm.Frames().Current().base;
  const auto value = keep ? vm.Operands().Top(base) : vm.Operands().Pop(base);
  const auto* source = vm.CurrentSource();
  const auto* module = source ? source->module.c_str() : "<unknown>";
  Bmatch_failure(reinterpret_cast<void*>(value), module, BoxInteger(line), BoxInteger(column));
}

}  // namespace

void Tag::Execute(execution::Vm& vm, OpId) {
  const auto [tag, count] = vm.Take(operands);
  ApplyPattern<Btag>(vm, tag.value, BoxInteger(count));
}

void Array::Execute(execution::Vm& vm, OpId) {
  const auto [length] = vm.Take(operands);
  ApplyPattern<Barray_patt>(vm, BoxInteger(length));
}

void IsStrCmp::Execute(execution::Vm& vm, OpId) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, MatchesString);
}

void IsString::Execute(execution::Vm& vm, OpId) { ApplyPattern<Bstring_tag_patt>(vm); }

void IsArray::Execute(execution::Vm& vm, OpId) { ApplyPattern<Barray_tag_patt>(vm); }

void IsSexp::Execute(execution::Vm& vm, OpId) { ApplyPattern<Bsexp_tag_patt>(vm); }

void IsBoxed::Execute(execution::Vm& vm, OpId) { ApplyPattern<Bboxed_patt>(vm); }

void IsUnboxed::Execute(execution::Vm& vm, OpId) { ApplyPattern<Bunboxed_patt>(vm); }

void IsClosure::Execute(execution::Vm& vm, OpId) { ApplyPattern<Bclosure_tag_patt>(vm); }

void Fail::Execute(execution::Vm& vm, OpId) {
  const auto [line, column] = vm.Take(operands);
  MatchFailure(vm, line, column, false);
}

void FailKeep::Execute(execution::Vm& vm, OpId) {
  const auto [line, column] = vm.Take(operands);
  MatchFailure(vm, line, column, true);
}

}  // namespace lama::code::core
