#pragma once

extern "C" {
#include <gc.h>
}

namespace lama::execution {

/// @brief Registers a local Lama object pointer so a moving GC updates the variable itself.
/// The runtime must be initialized and the variable must outlive the guard.
/// Destroy nested guards in reverse order.
class [[nodiscard]] ScopedRoot {
 public:
  explicit ScopedRoot(void*& object) noexcept : object_(object) { push_extra_root(&object_); }
  ~ScopedRoot() noexcept { pop_extra_root(&object_); }

  ScopedRoot(const ScopedRoot&) = delete;
  ScopedRoot& operator=(const ScopedRoot&) = delete;

 private:
  void*& object_;
};

}  // namespace lama::execution
