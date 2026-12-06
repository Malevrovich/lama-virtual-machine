#pragma once

#include <cstdint>
#include <span>
#include <stdexcept>

#include "execution/code/native_function.hpp"
#include "execution/identifiers.hpp"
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

  /// @brief Pops only within the current frame's temporary range [Pointer(), base).
  Value Pop(StackIndex base);

  /// @brief Adds local slots initialized to @ref lama::execution::BoxInteger (0).
  void AllocateLocals(std::uint32_t count);
  /// @brief Drops values up to a saved stack position, preserving globals.
  void Restore(StackIndex position);

  void Reset() noexcept { storage_.SetOperandBegin(Origin()); }

  /// @brief Requires count temporary operands above the current frame's base.
  void RequireArguments(std::uint32_t count, StackIndex base) const;

  /// @brief Invokes an adapter on live argument slots and replaces them with its result.
  /// Checks argument availability and result space before invoking the adapter.
  /// Requires an initialized runtime; publishes all live values before the adapter may run GC.
  /// The adapter may modify argument slots and invoke GC, but must not mutate this stack through other references.
  /// If it grows the allocated global range, roots must be republished before another possible GC.
  /// If the adapter throws, the stack boundary is unchanged; writes to argument slots are retained.
  void CallNative(std::uint32_t count, StackIndex base, Value (&adapter)(NativeArguments));

  StackIndex Pointer() const noexcept { return storage_.OperandBegin(); }
  StackIndex Origin() const noexcept { return storage_.Origin(); }

 private:
  [[noreturn]] static void ThrowExhausted();
  [[noreturn]] static void ThrowEmpty();
  [[noreturn]] static void ThrowMissingArguments();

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
  const auto sp = Pointer();
  if (sp >= base) [[unlikely]]
    ThrowEmpty();
  const auto value = storage_.words_[sp.value];
  storage_.SetOperandBegin(StackIndex{sp.value + 1});
  return value;
}

inline void OperandStack::Restore(StackIndex position) {
  if (position < Pointer() || position > Origin()) [[unlikely]] {
    throw std::out_of_range("invalid stack restore position");
  }
  storage_.SetOperandBegin(position);
}

inline void OperandStack::RequireArguments(std::uint32_t count, StackIndex base) const {
  if (count > base.value - Pointer().value) [[unlikely]] {
    ThrowMissingArguments();
  }
}

}  // namespace lama::execution
