#include <cassert>
#include <cstring>

#include "runtime/runtime_abi.hpp"

namespace {

using lama::execution::Value;

alignas(Value) char strings[2][16];
alignas(Value) char moved_strings[2][16];
std::size_t allocated;

}  // namespace

extern "C" {

std::size_t __gc_stack_top = 0;
std::size_t __gc_stack_bottom = 0;

void __init() {
  allocated = 0;
  __gc_stack_top = __gc_stack_bottom = 0;
}

void __shutdown() { __gc_stack_top = __gc_stack_bottom = 0; }

void* LmakeString(aint length) {
  assert(length == lama::execution::BoxInteger(8));
  assert(allocated < 2);
  return strings[allocated++];
}

/// @brief Moves the test's two strings and rewrites only the published roots.
void* gc_alloc(std::size_t size) {
  assert(size == 0);
  std::memcpy(moved_strings, strings, sizeof(strings));
  auto* roots = reinterpret_cast<Value*>(__gc_stack_top) + 1;
  auto* end = reinterpret_cast<Value*>(__gc_stack_bottom);
  for (auto* root = roots; root != end; ++root) {
    for (std::size_t i = 0; i != allocated; ++i) {
      if (*root == reinterpret_cast<Value>(strings[i])) *root = reinterpret_cast<Value>(moved_strings[i]);
    }
  }
  std::memset(strings, 0, sizeof(strings));
  return moved_strings + allocated;
}

}  // extern "C"
