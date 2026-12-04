#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "execution/identifiers.hpp"
#include "execution/runtime/runtime_context.hpp"
#include "execution/values/value.hpp"

namespace lama::execution {

/// @brief One fixed allocation shared by operands and globals, with a single live GC range.
/// The runtime must outlive the storage, which must outlive its operand/global views.
class ValueStorage {
 public:
  ValueStorage(std::size_t operand_capacity, std::uint32_t global_capacity, RuntimeContext& runtime);

  ValueStorage(const ValueStorage&) = delete;
  ValueStorage& operator=(const ValueStorage&) = delete;

  /// @brief Initializes the associated runtime and publishes the current live range.
  void InitializeRuntime();

  /// @brief Publishes the current live range before entering code that may run the synchronous GC.
  /// Requires successful initialization of this storage's runtime. Mutations do not publish automatically.
  void PublishRoots() noexcept;

  std::span<const Value> Values() const noexcept { return words_; }
  StackIndex Origin() const noexcept { return origin_; }
  StackIndex OperandBegin() const noexcept { return operand_begin_; }
  StackIndex GlobalsEnd() const noexcept { return globals_end_; }

 private:
  friend class OperandStack;
  friend class GlobalVariables;

  void SetOperandBegin(StackIndex position) noexcept { operand_begin_ = position; }

  void SetGlobalsEnd(StackIndex position) noexcept { globals_end_ = position; }

  RuntimeContext& runtime_;
  std::vector<Value> words_;
  StackIndex origin_;
  StackIndex operand_begin_;
  StackIndex globals_end_;
};

inline void ValueStorage::PublishRoots() noexcept {
  runtime_.PublishRoots(std::span(words_).subspan(operand_begin_.value, globals_end_.value - operand_begin_.value));
}

}  // namespace lama::execution
