#include "execution/values/operand_stack.hpp"

#include <algorithm>

#include "diagnostics/error.hpp"

namespace lama::execution {

[[noreturn]] void OperandStack::ThrowExhausted() { throw diagnostics::Error("value stack exhausted"); }

[[noreturn]] void OperandStack::ThrowEmpty() { throw diagnostics::Error("temporary value stack is empty"); }

[[noreturn]] void OperandStack::ThrowMissingPair() {
  throw diagnostics::Error("temporary value stack needs two operands");
}

[[noreturn]] void OperandStack::ThrowMissingArguments(std::size_t count, std::size_t available) {
  throw diagnostics::Error("not enough temporary values (required {}, available {})", count, available);
}

void OperandStack::AllocateLocals(std::uint32_t count) {
  const auto sp = Pointer().value;
  if (count > sp - 1) throw diagnostics::Error("value stack exhausted by local slots");
  const auto base = sp - count;
  std::fill(storage_.words_.begin() + base, storage_.words_.begin() + sp, runtime::BoxInteger(0));
  storage_.SetOperandBegin(StackIndex{base});
}

}  // namespace lama::execution
