#include "execution/values/global_variables.hpp"

#include <algorithm>
#include <stdexcept>

namespace lama::execution {

[[noreturn]] void GlobalVariables::ThrowUnallocated() { throw std::out_of_range("global slot is not allocated"); }

std::uint32_t GlobalVariables::Allocate(std::uint32_t count) {
  const auto first = Size();
  if (count > Capacity() - first) throw std::length_error("global storage exhausted");
  const auto begin = storage_.words_.begin() + storage_.Origin().value + first;
  std::fill(begin, begin + count, BoxInteger(0));
  storage_.SetGlobalsEnd(StackIndex{storage_.Origin().value + first + count});
  return first;
}

}  // namespace lama::execution
