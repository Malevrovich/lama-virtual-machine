#include "execution/vm/activation_stack.hpp"

#include <stdexcept>

#include "diagnostics/program_error.hpp"

namespace lama::execution {

ActivationStack::ActivationStack(std::size_t capacity, OperandStack& operands)
    : operands_(operands), frames_(capacity) {}

[[noreturn]] void ActivationStack::ThrowExhausted() { throw diagnostics::ProgramError("activation stack exhausted"); }

void ActivationStack::EnterRoot(code::CodeIndex entry, code::CodeIndex return_ip) {
  if (!Empty()) throw std::logic_error("VM is already running");
  if (frames_.empty()) throw std::length_error("activation stack exhausted");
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
    throw diagnostics::ProgramError("END requires exactly one temporary result");
  }
  const auto result = operands_.Pop(frame.base);
  operands_.Restore(frame.restore_sp);
  --size_;
  operands_.Push(result);
  return frame.return_ip;
}

}  // namespace lama::execution
