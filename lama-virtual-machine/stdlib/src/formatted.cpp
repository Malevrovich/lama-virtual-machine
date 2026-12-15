#include <new>
#include <string_view>
#include <type_traits>

#include <ffi.h>

#include "adapters.hpp"
#include "code/functions/native_scratch.hpp"
#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib::adapters {

namespace {

template <typename Result>
execution::Value Format(execution::NativeArguments arguments, std::string_view name, Result (*function)(char*, ...)) {
  const auto count = static_cast<unsigned>(arguments.Size());
  static_assert(sizeof(ffi_type*) == sizeof(aint) && sizeof(void*) == sizeof(aint));
  static_assert(execution::detail::NativeScratch::kBytesPerArgument == 3 * sizeof(aint));
  const auto stride = count * sizeof(aint);
  auto* scratch = execution::detail::NativeScratch::Get(arguments);
  auto** types = ::new (scratch) ffi_type*[count];
  auto** pointers = ::new (scratch + stride) void*[count];
  auto* integers = ::new (scratch + 2 * stride) aint[count];

  // Match lamavm's call_variadic ABI on x86-64. The runtime interprets the format.
  for (unsigned i = 0; i < count; ++i) {
    auto& value = arguments[i];
    types[i] = &ffi_type_pointer;
    if (execution::IsInteger(value)) {
      integers[i] = execution::UnboxInteger(value);
      pointers[i] = &integers[i];
    } else {
      // The VM stack slot is already a root and the GC updates it in place.
      pointers[i] = &value;
    }
  }

  constexpr bool returns_string = std::is_same_v<Result, void*>;
  auto* result_type = returns_string ? &ffi_type_pointer : &ffi_type_void;
  ffi_cif cif;
  if (ffi_prep_cif_var(&cif, FFI_DEFAULT_ABI, 1, count, result_type, types) != FFI_OK) {
    throw diagnostics::Error("cannot prepare the {} call", name);
  }
  void* result = nullptr;
  ffi_call(&cif, FFI_FN(function), returns_string ? &result : nullptr, pointers);
  return returns_string ? reinterpret_cast<execution::Value>(result) : execution::BoxInteger(0);
}

}  // namespace

execution::Value Printf(execution::NativeArguments arguments) {
  StringPointer(arguments[0], "printf", "a format string");
  return Format(arguments, "printf", Bprintf);
}

execution::Value Sprintf(execution::NativeArguments arguments) {
  StringPointer(arguments[0], "sprintf", "a format string");
  return Format(arguments, "sprintf", Bsprintf);
}

execution::Value Failure(execution::NativeArguments arguments) {
  // failure passes the format directly to vfprintf without ASSERT_STRING.
  auto* format = reinterpret_cast<char*>(arguments[0]);
  if (!format || Bstring_tag_patt(format) != execution::BoxInteger(1)) {
    throw diagnostics::Error("failure requires a format string");
  }
  return Format(arguments, "failure", failure);
}

}  // namespace lama::stdlib::adapters
