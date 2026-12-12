#include "execution/values/value_storage.hpp"

#include <limits>

#include "diagnostics/error.hpp"
#include "execution/runtime/runtime_context.hpp"

namespace lama::execution {
namespace {

std::size_t ValueWordCount(std::size_t operand_capacity, std::uint32_t global_capacity) {
  const auto max = std::numeric_limits<std::size_t>::max();
  if (operand_capacity == max || global_capacity > max - 1 - operand_capacity) {
    throw diagnostics::Error("value storage size overflows");
  }
  return 1 + operand_capacity + global_capacity;
}

}  // namespace

ValueStorage::ValueStorage(std::size_t operand_capacity, std::uint32_t global_capacity, RuntimeContext& runtime)
    : runtime_(runtime),
      words_(ValueWordCount(operand_capacity, global_capacity), BoxInteger(0)),
      origin_{operand_capacity + 1},
      operand_begin_(origin_),
      globals_end_(origin_) {}

void ValueStorage::InitializeRuntime() {
  runtime_.Initialize();
  PublishRoots();
}

}  // namespace lama::execution
