#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "code/identifiers.hpp"

namespace lama::code {

/// @brief One location read when a closure is built. Frame offsets include locals and arguments.
struct CaptureSource {
  enum class Kind { kGlobal, kNativeGlobal, kFrame, kCapture };

  Kind kind;
  std::uint32_t index;
};

/// @brief Ordered capture sources shared by all versions of code in a VM.
/// Appending plans during preparation preserves earlier IDs. Execution reads the current values.
class CapturePlanPool {
 public:
  CapturePlanPool() = default;
  CapturePlanPool(const CapturePlanPool&) = delete;
  CapturePlanPool& operator=(const CapturePlanPool&) = delete;

  CapturePlanId Append(std::vector<CaptureSource> sources);
  /// @brief Throws @ref lama::diagnostics::Error for an unknown plan.
  std::span<const CaptureSource> Get(CapturePlanId id) const;
  /// @brief Requires a plan verified for the current function and VM.
  std::span<const CaptureSource> GetUnsafe(CapturePlanId id) const noexcept { return plans_[id.value]; }

 private:
  std::vector<std::vector<CaptureSource>> plans_;
};

}  // namespace lama::code
