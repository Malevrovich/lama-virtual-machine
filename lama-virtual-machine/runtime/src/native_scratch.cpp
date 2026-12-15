#include "runtime/native_scratch.hpp"

#include <limits>
#include <memory>

#include "diagnostics/error.hpp"

namespace lama::runtime {

NativeScratch::NativeScratch(std::size_t capacity) {
  if (capacity > std::numeric_limits<std::size_t>::max() / kBytesPerArgument) {
    throw diagnostics::Error("native argument storage size overflows");
  }
  bytes_ = std::make_unique_for_overwrite<std::byte[]>(capacity * kBytesPerArgument);
}

}  // namespace lama::runtime
