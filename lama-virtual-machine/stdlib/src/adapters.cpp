#include "adapters.hpp"

#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib::adapters {

execution::Value Write(execution::NativeArguments arguments) { return Lwrite(arguments[0]); }

execution::Value Read(execution::NativeArguments) { return Lread(); }

execution::Value Length(execution::NativeArguments arguments) {
  const auto value = arguments[0];
  if (!value) throw diagnostics::Error("null object");
  return Llength(reinterpret_cast<void*>(value));
}

char* StringPointer(execution::Value value, std::string_view operation, std::string_view expected) {
  // ASSERT_STRING checks the tag of a heap object, but skips integers.
  if (!value || execution::IsInteger(value)) throw diagnostics::Error("{} requires {}", operation, expected);
  return reinterpret_cast<char*>(value);
}

}  // namespace lama::stdlib::adapters
