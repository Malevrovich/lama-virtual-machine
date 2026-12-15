#include "code/operations/core/closures.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>

#include "code/storage/capture_plan_pool.hpp"
#include "diagnostics/error.hpp"
#include "execution/vm/vm.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::execution {

void Vm::CallClosure(std::uint32_t argument_count) {
  const auto slots = operands_.Arguments(static_cast<std::size_t>(argument_count) + 1, frames_.Current().base);
  auto* closure = reinterpret_cast<void*>(slots.back());
  if (!closure || Bclosure_tag_patt(closure) != runtime::BoxInteger(1))
    throw diagnostics::Error("CALLC requires a closure");

  // Verified CLOSURE targets stay published and STA cannot overwrite field zero.
  const auto id = runtime::UnboxInteger(reinterpret_cast<runtime::Value>(Belem(closure, runtime::BoxInteger(0))));
  const auto& function = functions_.GetUnsafe(code::FunctionId{static_cast<std::uint32_t>(id)});
  const auto arity = function.signature->arity;
  if (!arity.Accepts(argument_count)) {
    throw diagnostics::Error("CALLC has the wrong argument count (expected {}, got {})", arity.Describe(),
                             argument_count);
  }
  Invoke(function.target, slots, argument_count);
}

}  // namespace lama::execution

namespace lama::code::core {
namespace {

using runtime::BoxInteger;
using runtime::Value;

// Read the live slot on each access. A runtime allocation can move the instance.
void* CurrentClosure(const execution::Vm& vm) noexcept {
  const auto slot = vm.Frames().Current().restore_sp.value - 1;
  return reinterpret_cast<void*>(vm.Values()[slot]);
}

Value ReadCapture(const execution::Vm& vm, std::uint32_t index) noexcept {
  return reinterpret_cast<Value>(Belem(CurrentClosure(vm), BoxInteger(index + 1)));
}

Value ReadSource(execution::Vm& vm, CaptureSource source) noexcept {
  switch (source.kind) {
    case CaptureSource::Kind::kGlobal:
      return vm.Globals().AtUnsafe(source.index);
    case CaptureSource::Kind::kNativeGlobal:
      return vm.NativeGlobal(NativeGlobalId{source.index}).Load();
    case CaptureSource::Kind::kFrame:
      return vm.Operands().FrameSlotUnsafe(vm.Frames().Current().base, source.index);
    case CaptureSource::Kind::kCapture:
      return ReadCapture(vm, source.index);
  }
  std::terminate();
}

}  // namespace

void BeginClosure::Execute(execution::Vm& vm, OpId) {
  const auto [arguments, locals, captures] = vm.Take(operands);
  vm.Frames().AllocateLocals(locals);
}

void Closure::Execute(execution::Vm& vm, OpId) {
  const auto [function, plan] = vm.Take(operands);
  const auto sources = vm.CapturePlans().GetUnsafe(plan);
  vm.Operands().ApplyRuntime(0, vm.Frames().Current().base, [&](std::span<Value>) {
    auto buffer = vm.ClosureBuffer();
    buffer[0] = BoxInteger(function.value);
    for (std::size_t i = 0; i < sources.size(); ++i) buffer[i + 1] = ReadSource(vm, sources[i]);
    return reinterpret_cast<Value>(Bclosure(buffer.data(), BoxInteger(sources.size())));
  });
}

void CallClosure::Execute(execution::Vm& vm, OpId) {
  const auto [arguments] = vm.Take(operands);
  vm.CallClosure(arguments);
}

void LoadCapture::Execute(execution::Vm& vm, OpId) {
  const auto [index] = vm.Take(operands);
  vm.Operands().Push(ReadCapture(vm, index));
}

void StoreCapture::Execute(execution::Vm& vm, OpId) {
  const auto [index] = vm.Take(operands);
  const auto value = vm.Operands().Top(vm.Frames().Current().base);
  Bsta(CurrentClosure(vm), BoxInteger(index + 1), reinterpret_cast<void*>(value));
}

}  // namespace lama::code::core
