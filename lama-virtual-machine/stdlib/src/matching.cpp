#include "adapters.hpp"
#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib::adapters {
namespace {

void CheckPosition(execution::Value position) {
  const auto offset = UNBOX(position);
  if (offset < 0) throw diagnostics::Error("negative string position {}", offset);
}

}  // namespace

void* Substring(execution::Value* values) {
  StringPointer(values[0], "substring");
  CheckPosition(values[1]);
  const auto length = UNBOX(values[2]);
  if (length < 0) throw diagnostics::Error("negative substring length {}", length);
  return Lsubstring(values);
}

execution::Value MatchSubString(execution::NativeArguments arguments) {
  auto* subject = StringPointer(arguments[0], "matchSubString");
  auto* pattern = StringPointer(arguments[1], "matchSubString");
  CheckPosition(arguments[2]);
  return LmatchSubString(subject, pattern, arguments[2]);
}

execution::Value Regexp(execution::NativeArguments arguments) noexcept {
  // As in lamavm, the external regex_t* stays valid until process exit.
  return reinterpret_cast<execution::Value>(Lregexp(reinterpret_cast<char*>(arguments[0])));
}

execution::Value RegexpMatch(execution::NativeArguments arguments) noexcept {
  auto* pattern = reinterpret_cast<regex_t*>(arguments[0]);
  auto* subject = reinterpret_cast<char*>(arguments[1]);
  return LregexpMatch(pattern, subject, arguments[2]);
}

}  // namespace lama::stdlib::adapters
