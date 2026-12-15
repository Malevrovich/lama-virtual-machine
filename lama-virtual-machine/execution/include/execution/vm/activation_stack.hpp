#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "code/identifiers.hpp"
#include "execution/values/operand_stack.hpp"

namespace lama::execution {

/// @brief One active bytecode version and the boundaries needed to resume its caller.
/// Temporaries occupy [sp, base). Frame slots lie in [base, restore_sp) for ordinary calls.
/// For CALLC the closure occupies restore_sp - 1, just above the arguments.
/// The root retains its arguments in [restore_sp, origin) across the return to EOF.
struct Activation {
  code::CodeIndex body_entry_ip;
  code::CodeIndex return_ip;
  StackIndex base;
  StackIndex restore_sp;
};

/// @brief Fixed activation storage and frame lifecycle over an associated operand stack.
/// The operand stack must outlive this object.
class ActivationStack {
 public:
  ActivationStack(std::size_t capacity, OperandStack& operands);

  ActivationStack(const ActivationStack&) = delete;
  ActivationStack& operator=(const ActivationStack&) = delete;

  /// @brief Enters the host's root with its arguments already on the operand stack.
  void EnterRoot(code::CodeIndex entry, code::CodeIndex return_ip);
  /// @brief Initializes local slots and fixes the current frame's temporary-stack base.
  void AllocateLocals(std::uint32_t count);
  /// @brief Returns exactly one temporary value, restoring the caller's operands and continuation.
  /// Every frame leaves its result on the operand stack, including the root.
  code::CodeIndex Return();
  void Reset() noexcept;

  bool Empty() const noexcept { return size_ == 0; }
  /// @brief Returns the current activation; requires a nonempty stack.
  const Activation& Current() const noexcept { return frames_[size_ - 1]; }
  std::span<const Activation> Frames() const noexcept { return {frames_.data(), size_}; }

 private:
  friend class Vm;

  /// @brief Saves the caller's continuation for a checked range of temporary operands.
  /// The range includes the closure after the arguments for an indirect call.
  void Enter(code::CodeIndex entry, std::size_t consumed, code::CodeIndex return_ip);
  void CheckCapacity() const;
  [[noreturn]] static void ThrowExhausted();

  OperandStack& operands_;
  std::vector<Activation> frames_;
  std::size_t size_{};
};

inline void ActivationStack::CheckCapacity() const {
  if (frames_.begin() + size_ == frames_.end()) [[unlikely]]
    ThrowExhausted();
}

inline void ActivationStack::Enter(code::CodeIndex entry, std::size_t consumed, code::CodeIndex return_ip) {
  CheckCapacity();
  const auto sp = operands_.Pointer();
  frames_[size_++] = {
      .body_entry_ip = entry, .return_ip = return_ip, .base = sp, .restore_sp = StackIndex{sp.value + consumed}};
}

inline void ActivationStack::Reset() noexcept {
  size_ = 0;
  operands_.Reset();
}

}  // namespace lama::execution
