#include "execution/values/operand_stack.hpp"

#include <algorithm>
#include <stdexcept>

namespace lama::execution {

[[noreturn]] void OperandStack::ThrowExhausted() { throw std::length_error("value stack exhausted"); }

[[noreturn]] void OperandStack::ThrowEmpty() { throw std::out_of_range("temporary value stack is empty"); }

[[noreturn]] void OperandStack::ThrowMissingArguments() {
  throw std::out_of_range("not enough temporary arguments for CALL");
}

void OperandStack::AllocateLocals(std::uint32_t count) {
  const auto sp = Pointer().value;
  if (count > sp - 1) throw std::length_error("value stack exhausted by local slots");
  const auto base = sp - count;
  std::fill(storage_.words_.begin() + base, storage_.words_.begin() + sp, BoxInteger(0));
  storage_.SetOperandBegin(StackIndex{base});
}

void OperandStack::CallNative(std::uint32_t count, StackIndex base, Value (&adapter)(NativeArguments)) {
  const auto sp = Pointer().value;
  RequireArguments(count, base);
  if (count == 0 && sp == 1) throw std::length_error("value stack exhausted by native result");

  const auto arguments = NativeArguments(std::span(storage_.words_).subspan(sp, count));
  storage_.PublishRoots();
  const auto result = adapter(arguments);
  const auto result_slot = sp + count - 1;
  storage_.words_[result_slot] = result;
  storage_.SetOperandBegin(StackIndex{result_slot});
}

}  // namespace lama::execution
