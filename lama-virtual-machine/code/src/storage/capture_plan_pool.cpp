#include "code/storage/capture_plan_pool.hpp"

#include <utility>

#include "diagnostics/error.hpp"

namespace lama::code {

CapturePlanId CapturePlanPool::Append(std::vector<CaptureSource> sources) {
  if (!std::in_range<std::uint32_t>(plans_.size())) throw diagnostics::Error("capture plan pool exhausted");
  const CapturePlanId id{static_cast<std::uint32_t>(plans_.size())};
  plans_.push_back(std::move(sources));
  return id;
}

std::span<const CaptureSource> CapturePlanPool::Get(CapturePlanId id) const {
  if (id.value >= plans_.size()) throw diagnostics::Error("unknown CapturePlanId {}", id.value);
  return GetUnsafe(id);
}

}  // namespace lama::code
