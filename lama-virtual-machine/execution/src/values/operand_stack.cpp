#include "execution/values/operand_stack.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

#include "diagnostics/program_error.hpp"

namespace lama::execution {

[[noreturn]] void OperandStack::ThrowExhausted() { throw diagnostics::ProgramError("value stack exhausted"); }

[[noreturn]] void OperandStack::ThrowEmpty() { throw diagnostics::ProgramError("temporary value stack is empty"); }

[[noreturn]] void OperandStack::ThrowMissingPair() {
  throw diagnostics::ProgramError("temporary value stack needs two operands");
}

[[noreturn]] void OperandStack::ThrowMissingArguments() {
  throw diagnostics::ProgramError("not enough temporary arguments for CALL");
}

void OperandStack::PushArguments(std::span<const Value> arguments) {
  if (arguments.empty()) return;
  const auto sp = Pointer().value;
  if (arguments.size() > sp - 1) throw std::length_error("value stack exhausted");

  const auto base = sp - arguments.size();
  auto* const slots = storage_.words_.data() + base;
  std::memmove(slots, arguments.data(), arguments.size_bytes());
  std::reverse(slots, slots + arguments.size());
  storage_.SetOperandBegin(StackIndex{base});
}

void OperandStack::AllocateLocals(std::uint32_t count) {
  const auto sp = Pointer().value;
  if (count > sp - 1) throw diagnostics::ProgramError("value stack exhausted by local slots");
  const auto base = sp - count;
  std::fill(storage_.words_.begin() + base, storage_.words_.begin() + sp, BoxInteger(0));
  storage_.SetOperandBegin(StackIndex{base});
}

void OperandStack::CallNative(std::uint32_t count, StackIndex base, Value (&adapter)(NativeArguments)) {
  const auto sp = Pointer().value;
  RequireArguments(count, base);
  if (count == 0 && sp == 1) throw diagnostics::ProgramError("value stack exhausted by native result");

  const auto arguments = NativeArguments(std::span(storage_.words_).subspan(sp, count));
  storage_.PublishRoots();
  const auto result = adapter(arguments);
  const auto result_slot = sp + count - 1;
  storage_.words_[result_slot] = result;
  storage_.SetOperandBegin(StackIndex{result_slot});
}

}  // namespace lama::execution
