#include "code/operations/core/values.hpp"
#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::code::core {
namespace {

using execution::IsInteger;
using execution::Value;

Value StringTag(Value value) noexcept { return Bstring_tag_patt(reinterpret_cast<void*>(value)); }

Value LoadElement(Value object, Value index) noexcept {
  return reinterpret_cast<Value>(Belem(reinterpret_cast<void*>(object), index));
}

Value StoreElement(Value object, Value index, Value value) {
  // Bsta treats a non-integer index as an indirect assignment.
  if (!IsInteger(index)) throw diagnostics::Error("expected an integer index");
  if (!IsInteger(value)) throw diagnostics::Error("expected an integer for a string element");
  return reinterpret_cast<Value>(Bsta(reinterpret_cast<void*>(object), index, reinterpret_cast<void*>(value)));
}

Value MatchesString(Value value, Value pattern) {
  // ASSERT_STRING checks heap tags but lets tagged integers through.
  if (!pattern || execution::IsInteger(pattern)) throw diagnostics::Error("expected a string pattern");
  return Bstring_patt(reinterpret_cast<void*>(value), reinterpret_cast<void*>(pattern));
}

void PushString(execution::Vm& vm, const char* literal) {
  vm.Operands().ApplyRuntime(0, vm.Frames().Current().base, [literal](execution::NativeArguments) {
    // Bstring takes the address of a slot holding a NUL-terminated literal, including a table suffix.
    auto address = reinterpret_cast<aint>(literal);
    return reinterpret_cast<Value>(Bstring(&address));
  });
}

}  // namespace

void String::Execute(execution::Vm& vm, OpId) {
  const LiteralId id{vm.TakeU32()};
  PushString(vm, vm.Literals().GetUnsafe(id).c_str());
}

void StringSuffix::Execute(execution::Vm& vm, OpId) {
  const LiteralId id{vm.TakeU32()};
  const auto offset = vm.TakeU32();
  PushString(vm, vm.Literals().GetUnsafe(id).c_str() + offset);
}

void Elem::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyBinary(vm.Frames().Current().base, LoadElement); }

void Sta::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyTernary(vm.Frames().Current().base, StoreElement); }

void IsString::Execute(execution::Vm& vm, OpId) { vm.Operands().ApplyUnary(vm.Frames().Current().base, StringTag); }

void IsStrCmp::Execute(execution::Vm& vm, OpId) {
  vm.Operands().ApplyBinary(vm.Frames().Current().base, MatchesString);
}

}  // namespace lama::code::core
