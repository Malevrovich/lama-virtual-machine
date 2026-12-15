#include <cassert>
#include <cstdlib>
#include <cstring>

#include "code/values/runtime_abi.hpp"

namespace {

using lama::execution::Value;

alignas(Value) char strings[2][16];
alignas(Value) char moved_strings[2][16];
std::size_t allocated;
extra_roots_pool extra_roots{};

}  // namespace

extern "C" {

std::size_t __gc_stack_top = 0;
std::size_t __gc_stack_bottom = 0;

void __init() {
  allocated = 0;
  __gc_stack_top = __gc_stack_bottom = 0;
}

void set_args(aint, char**) {}

void __shutdown() {
  if (extra_roots.current_free != 0) std::abort();
  __gc_stack_top = __gc_stack_bottom = 0;
}

void push_extra_root(void** root) {
  if (extra_roots.current_free == MAX_EXTRA_ROOTS_NUMBER) std::abort();
  extra_roots.roots[extra_roots.current_free++] = root;
}

void pop_extra_root(void** root) {
  if (extra_roots.current_free == 0 || extra_roots.roots[--extra_roots.current_free] != root) std::abort();
}

void* Bstring(aint* args) {
  const auto* literal = reinterpret_cast<const char*>(args[0]);
  const auto size = std::strlen(literal) + 1;
  if (allocated >= 2 || size > sizeof(strings[0])) std::abort();
  return std::memcpy(strings[allocated++], literal, size);
}

// Only string allocation is supported by this moving-GC fixture.
void* Bclosure(aint*, aint) { std::abort(); }
void* Barray(aint*, aint) { std::abort(); }
void* Bsexp(aint*, aint) { std::abort(); }
aint LkindOf(void*) { std::abort(); }
void* Belem(void*, aint) { std::abort(); }
void* Bsta(void*, aint, void*) { std::abort(); }
aint Bstring_tag_patt(void*) { std::abort(); }
aint Bstring_patt(void*, void*) { std::abort(); }
aint Btag(void*, aint, aint) { std::abort(); }
aint Barray_patt(void*, aint) { std::abort(); }
aint Barray_tag_patt(void*) { std::abort(); }
aint Bsexp_tag_patt(void*) { std::abort(); }
aint Bboxed_patt(void*) { std::abort(); }
aint Bunboxed_patt(void*) { std::abort(); }
aint Bclosure_tag_patt(void*) { std::abort(); }
void Bmatch_failure(void*, const char*, aint, aint) { std::abort(); }

/// @brief Moves the test's two strings and rewrites only the published roots.
void* gc_alloc(std::size_t size) {
  assert(size == 0);
  std::memcpy(moved_strings, strings, sizeof(strings));
  auto* roots = reinterpret_cast<Value*>(__gc_stack_top) + 1;
  auto* end = reinterpret_cast<Value*>(__gc_stack_bottom);
  for (std::size_t i = 0; i != allocated; ++i) {
    for (auto* root = roots; root != end; ++root) {
      if (*root == reinterpret_cast<Value>(strings[i])) *root = reinterpret_cast<Value>(moved_strings[i]);
    }
    for (int j = 0; j < extra_roots.current_free; ++j) {
      auto** root = extra_roots.roots[j];
      if (*root == strings[i]) *root = moved_strings[i];
    }
  }
  std::memset(strings, 0, sizeof(strings));
  return moved_strings + allocated;
}

}  // extern "C"
