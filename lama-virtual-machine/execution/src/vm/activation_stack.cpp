#include "execution/vm/activation_stack.hpp"

#include "diagnostics/error.hpp"

namespace lama::execution {

ActivationStack::ActivationStack(std::size_t capacity, OperandStack& operands)
    : operands_(operands), frames_(capacity) {}

[[noreturn]] void ActivationStack::ThrowExhausted() { throw diagnostics::Error("activation stack exhausted"); }

void ActivationStack::EnterRoot(code::CodeIndex entry, code::CodeIndex return_ip) {
  if (!Empty()) throw diagnostics::Error("VM is already running");
  if (frames_.empty()) ThrowExhausted();
  const auto sp = operands_.Pointer();
  frames_[size_++] = {.body_entry_ip = entry, .return_ip = return_ip, .base = sp, .restore_sp = sp};
}

void ActivationStack::AllocateLocals(std::uint32_t count) {
  operands_.AllocateLocals(count);
  frames_[size_ - 1].base = operands_.Pointer();
}

code::CodeIndex ActivationStack::Return() {
  const auto frame = Current();
  if (frame.base.value - operands_.Pointer().value != 1) {
    throw diagnostics::Error("END requires exactly one temporary result");
  }
  const auto result = operands_.Pop(frame.base);
  operands_.Restore(frame.restore_sp);
  --size_;
  operands_.Push(result);
  return frame.return_ip;
}

}  // namespace lama::execution
