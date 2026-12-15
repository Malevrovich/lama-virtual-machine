#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "code/identifiers.hpp"
#include "runtime/runtime_context.hpp"
#include "runtime/value.hpp"

namespace lama::execution {

/// @brief One fixed allocation shared by operands and globals, with a single live GC range.
/// The runtime must outlive the storage, which must outlive its operand/global views.
class ValueStorage {
 public:
  ValueStorage(std::size_t operand_capacity, std::uint32_t global_capacity, runtime::RuntimeContext& runtime);

  ValueStorage(const ValueStorage&) = delete;
  ValueStorage& operator=(const ValueStorage&) = delete;

  /// @brief Live operands and globals, preceded by the reserved word required by the GC.
  std::span<runtime::Value> LiveRoots() noexcept;

  /// @brief Publishes the current live range before entering code that may run the synchronous GC.
  /// Requires successful initialization of this storage's runtime. Mutations do not publish automatically.
  void PublishRoots() noexcept { runtime_.PublishRoots(LiveRoots()); }

  std::span<const runtime::Value> Values() const noexcept { return words_; }
  StackIndex Origin() const noexcept { return origin_; }
  StackIndex OperandBegin() const noexcept { return operand_begin_; }
  StackIndex GlobalsEnd() const noexcept { return globals_end_; }

 private:
  friend class OperandStack;
  friend class GlobalVariables;

  void SetOperandBegin(StackIndex position) noexcept { operand_begin_ = position; }

  void SetGlobalsEnd(StackIndex position) noexcept { globals_end_ = position; }

  runtime::RuntimeContext& runtime_;
  std::vector<runtime::Value> words_;
  StackIndex origin_;
  StackIndex operand_begin_;
  StackIndex globals_end_;
};

inline std::span<runtime::Value> ValueStorage::LiveRoots() noexcept {
  return std::span(words_).subspan(operand_begin_.value, globals_end_.value - operand_begin_.value);
}

}  // namespace lama::execution
