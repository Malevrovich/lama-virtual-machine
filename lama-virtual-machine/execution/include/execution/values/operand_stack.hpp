#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

#include "code/identifiers.hpp"
#include "code/values/value.hpp"
#include "diagnostics/error.hpp"
#include "execution/values/value_storage.hpp"

namespace lama::execution {

/// @brief Downward-growing operands and frame slots in @ref lama::execution::ValueStorage.
/// Mutations update the storage's canonical operand boundary without publishing GC roots.
class OperandStack {
 public:
  explicit OperandStack(ValueStorage& storage) noexcept : storage_(storage) {}

  OperandStack(const OperandStack&) = delete;
  OperandStack& operator=(const OperandStack&) = delete;

  void Push(Value value);

  /// @brief Pushes host arguments in source order using the ordinary call layout.
  void PushArguments(std::span<const Value> arguments);

  /// @brief Reads the top temporary within the current frame.
  Value Top(StackIndex base) const { return storage_.words_[TopIndex(base)]; }

  /// @brief Pops only within the current frame's temporary range [Pointer(), base).
  Value Pop(StackIndex base);

  /// @brief Accesses a verified local or argument offset from the current frame base.
  Value& FrameSlotUnsafe(StackIndex base, std::uint32_t offset) noexcept;

  /// @brief Copies the current frame's top temporary onto the stack.
  void Duplicate(StackIndex base);

  /// @brief Exchanges the current frame's top two temporaries.
  void Swap(StackIndex base);

  /// @brief Replaces the top temporary with an operation that cannot trigger GC.
  template <typename Operation>
  void ApplyUnary(StackIndex base, const Operation& operation);

  /// @brief Replaces two temporaries with the operation's result, passing the top as the right operand.
  /// The operation must leave the stack untouched and must not trigger GC.
  template <typename Operation>
  void ApplyBinary(StackIndex base, const Operation& operation);

  /// @brief Replaces three temporaries in source order with an operation that cannot trigger GC.
  template <typename Operation>
  void ApplyTernary(StackIndex base, const Operation& operation);

  /// @brief Adds local slots initialized to @ref lama::execution::BoxInteger (0).
  void AllocateLocals(std::uint32_t count);
  /// @brief Drops values up to a saved stack position, preserving globals.
  void Restore(StackIndex position);

  void Reset() noexcept { storage_.SetOperandBegin(Origin()); }

  /// @brief Invokes an adapter on live argument slots and replaces them with its result.
  /// The adapter receives a mutable span in memory order, starting at the top of the stack.
  /// Checks argument availability and result space before invoking the adapter.
  /// Requires an initialized runtime; publishes all live values before the adapter may run GC.
  /// The adapter may modify argument slots and invoke GC, but must not mutate this stack through other references.
  /// If it grows the allocated global range, roots must be republished before another possible GC.
  /// If the adapter throws, the stack boundary is unchanged; writes to argument slots are retained.
  template <typename Operation>
  void ApplyRuntime(std::uint32_t count, StackIndex base, const Operation& adapter);

  StackIndex Pointer() const noexcept { return storage_.OperandBegin(); }
  StackIndex Origin() const noexcept { return storage_.Origin(); }

 private:
  friend class Vm;

  std::span<Value> Arguments(std::size_t count, StackIndex base);
  template <typename Operation>
  void ApplyRuntimeToSlots(std::span<Value> slots, const Operation& adapter);

  [[noreturn]] static void ThrowExhausted();
  [[noreturn]] static void ThrowEmpty();
  [[noreturn]] static void ThrowMissingPair();
  [[noreturn]] static void ThrowMissingArguments(std::size_t count, std::size_t available);

  std::size_t TopIndex(StackIndex base) const;
  std::size_t RequirePair(StackIndex base) const;

  ValueStorage& storage_;
};

inline void OperandStack::Push(Value value) {
  const auto sp = Pointer().value;
  if (sp == 1) [[unlikely]]
    ThrowExhausted();
  storage_.words_[sp - 1] = value;
  storage_.SetOperandBegin(StackIndex{sp - 1});
}

inline Value OperandStack::Pop(StackIndex base) {
  const auto sp = TopIndex(base);
  const auto value = storage_.words_[sp];
  storage_.SetOperandBegin(StackIndex{sp + 1});
  return value;
}

inline Value& OperandStack::FrameSlotUnsafe(StackIndex base, std::uint32_t offset) noexcept {
  return storage_.words_[base.value + offset];
}

inline void OperandStack::Duplicate(StackIndex base) { Push(Top(base)); }

inline void OperandStack::Swap(StackIndex base) {
  const auto sp = RequirePair(base);
  std::swap(storage_.words_[sp], storage_.words_[sp + 1]);
}

template <typename Operation>
void OperandStack::ApplyUnary(StackIndex base, const Operation& operation) {
  auto& value = storage_.words_[TopIndex(base)];
  value = operation(value);
}

template <typename Operation>
void OperandStack::ApplyBinary(StackIndex base, const Operation& operation) {
  const auto sp = RequirePair(base);
  storage_.words_[sp + 1] = operation(storage_.words_[sp + 1], storage_.words_[sp]);
  storage_.SetOperandBegin(StackIndex{sp + 1});
}

template <typename Operation>
void OperandStack::ApplyTernary(StackIndex base, const Operation& operation) {
  const auto sp = Pointer().value;
  if (base.value - sp < 3) [[unlikely]]
    throw diagnostics::Error("temporary value stack needs three operands");
  auto& words = storage_.words_;
  words[sp + 2] = operation(words[sp + 2], words[sp + 1], words[sp]);
  storage_.SetOperandBegin(StackIndex{sp + 2});
}

inline std::size_t OperandStack::TopIndex(StackIndex base) const {
  const auto sp = Pointer();
  if (sp >= base) [[unlikely]]
    ThrowEmpty();
  return sp.value;
}

inline std::size_t OperandStack::RequirePair(StackIndex base) const {
  const auto sp = Pointer().value;
  if (base.value - sp < 2) [[unlikely]]
    ThrowMissingPair();
  return sp;
}

inline void OperandStack::Restore(StackIndex position) {
  if (position < Pointer() || position > Origin()) [[unlikely]] {
    throw diagnostics::Error("invalid stack restore position");
  }
  storage_.SetOperandBegin(position);
}

inline std::span<Value> OperandStack::Arguments(std::size_t count, StackIndex base) {
  const auto sp = Pointer().value;
  const auto available = base.value - sp;
  if (count > available) [[unlikely]]
    ThrowMissingArguments(count, available);
  return std::span(storage_.words_).subspan(sp, count);
}

template <typename Operation>
void OperandStack::ApplyRuntime(std::uint32_t count, StackIndex base, const Operation& adapter) {
  ApplyRuntimeToSlots(Arguments(count, base), adapter);
}

template <typename Operation>
void OperandStack::ApplyRuntimeToSlots(std::span<Value> slots, const Operation& adapter) {
  const auto sp = Pointer().value;
  if (slots.empty() && sp == 1) [[unlikely]]
    ThrowExhausted();

  storage_.PublishRoots();
  const auto result = adapter(slots);
  const auto result_slot = sp + slots.size() - 1;
  storage_.words_[result_slot] = result;
  storage_.SetOperandBegin(StackIndex{result_slot});
}

}  // namespace lama::execution
