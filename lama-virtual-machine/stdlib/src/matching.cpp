#include "adapters.hpp"
#include "diagnostics/error.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::stdlib::adapters {
namespace {

void CheckPosition(runtime::Value position) {
  const auto offset = UNBOX(position);
  if (offset < 0) throw diagnostics::Error("negative string position {}", offset);
}

}  // namespace

void* Substring(runtime::Value* values) {
  StringPointer(values[0], "substring");
  CheckPosition(values[1]);
  const auto length = UNBOX(values[2]);
  if (length < 0) throw diagnostics::Error("negative substring length {}", length);
  return Lsubstring(values);
}

runtime::Value MatchSubString(runtime::NativeArguments arguments) {
  auto* subject = StringPointer(arguments[0], "matchSubString");
  auto* pattern = StringPointer(arguments[1], "matchSubString");
  CheckPosition(arguments[2]);
  return LmatchSubString(subject, pattern, arguments[2]);
}

runtime::Value Regexp(runtime::NativeArguments arguments) noexcept {
  // As in lamavm, the external regex_t* stays valid until process exit.
  return reinterpret_cast<runtime::Value>(Lregexp(reinterpret_cast<char*>(arguments[0])));
}

runtime::Value RegexpMatch(runtime::NativeArguments arguments) noexcept {
  auto* pattern = reinterpret_cast<regex_t*>(arguments[0]);
  auto* subject = reinterpret_cast<char*>(arguments[1]);
  return LregexpMatch(pattern, subject, arguments[2]);
}

}  // namespace lama::stdlib::adapters
