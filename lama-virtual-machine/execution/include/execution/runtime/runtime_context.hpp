#pragma once

#include <cstddef>
#include <span>

#include "code/values/value.hpp"

extern "C" {
extern std::size_t __gc_stack_top;
extern std::size_t __gc_stack_bottom;
}

namespace lama::execution {

/// @brief Lazily owns Lama's process-global heap until destruction.
/// Only one context may be initialized at a time; it remains owned between module runs.
class RuntimeContext {
 public:
  /// @brief Borrows the program's argv until the first initialization.
  explicit RuntimeContext(std::span<char*> arguments = {}) noexcept : arguments_(arguments) {}
  ~RuntimeContext();

  RuntimeContext(const RuntimeContext&) = delete;
  RuntimeContext& operator=(const RuntimeContext&) = delete;

  /// @brief Publishes the live range and initializes the heap and program arguments on the first call.
  /// The range has the same layout as for @ref lama::execution::RuntimeContext::PublishRoots.
  /// @throws lama::diagnostics::Error If another context owns the runtime.
  void Initialize(std::span<Value> roots);

  /// @brief Publishes live values; roots.data() must have one reserved word immediately before it.
  /// Requires this context to own the initialized runtime.
  void PublishRoots(std::span<Value> roots) noexcept;

 private:
  std::span<char*> arguments_;
};

inline void RuntimeContext::PublishRoots(std::span<Value> roots) noexcept {
  __gc_stack_top = reinterpret_cast<std::size_t>(roots.data() - 1);
  __gc_stack_bottom = reinterpret_cast<std::size_t>(roots.data() + roots.size());
}

}  // namespace lama::execution
