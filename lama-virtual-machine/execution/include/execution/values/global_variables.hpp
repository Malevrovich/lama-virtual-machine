#pragma once

#include <cstddef>
#include <cstdint>

#include "execution/values/value_storage.hpp"

namespace lama::execution {

/// @brief Append-only global slots in @ref lama::execution::ValueStorage, independent of operand frames.
class GlobalVariables {
 public:
  explicit GlobalVariables(ValueStorage& storage) noexcept : storage_(storage) {}

  /// @brief Allocates slots initialized to @ref lama::runtime::BoxInteger (0), returning the first origin-relative
  /// slot.
  /// @throws lama::diagnostics::Error If the fixed global capacity is exhausted.
  std::uint32_t Allocate(std::uint32_t count);

  /// @brief Accesses an allocated slot; references remain valid as more globals are allocated.
  /// @throws lama::diagnostics::Error If the slot has not been allocated.
  runtime::Value& At(std::uint32_t slot) { return storage_.words_[Index(slot)]; }
  const runtime::Value& At(std::uint32_t slot) const { return storage_.words_[Index(slot)]; }

  /// @brief Accesses a slot verified to be allocated in this program.
  runtime::Value& AtUnsafe(std::uint32_t slot) noexcept;

  std::uint32_t Size() const noexcept;

  std::uint32_t Capacity() const noexcept;

 private:
  std::size_t Index(std::uint32_t slot) const;

  [[noreturn]] static void ThrowUnallocated();

  ValueStorage& storage_;
};

inline runtime::Value& GlobalVariables::AtUnsafe(std::uint32_t slot) noexcept {
  return storage_.words_[storage_.Origin().value + slot];
}

inline std::uint32_t GlobalVariables::Size() const noexcept {
  return static_cast<std::uint32_t>(storage_.GlobalsEnd().value - storage_.Origin().value);
}

inline std::uint32_t GlobalVariables::Capacity() const noexcept {
  return static_cast<std::uint32_t>(storage_.Values().size() - storage_.Origin().value);
}

inline std::size_t GlobalVariables::Index(std::uint32_t slot) const {
  if (slot >= Size()) [[unlikely]]
    ThrowUnallocated();
  return storage_.Origin().value + slot;
}

}  // namespace lama::execution
