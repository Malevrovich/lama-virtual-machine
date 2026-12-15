#include "adapters.hpp"

#include "diagnostics/error.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::stdlib::adapters {
namespace {

aint ObjectLength(void* object) {
  if (!object) throw diagnostics::Error("null object");
  return Llength(object);
}

void* RequireElement(runtime::Value value, std::string_view operation, runtime::Value index) {
  auto* object = reinterpret_cast<void*>(value);
  if (ObjectLength(object) <= runtime::BoxInteger(index)) {
    throw diagnostics::Error("{} element index {} out of bounds", operation, index);
  }
  return object;
}

}  // namespace

runtime::Value Write(runtime::NativeArguments arguments) { return Lwrite(arguments[0]); }

runtime::Value Read(runtime::NativeArguments) { return Lread(); }

runtime::Value Length(runtime::NativeArguments arguments) {
  return ObjectLength(reinterpret_cast<void*>(arguments[0]));
}

runtime::Value Hash(runtime::NativeArguments arguments) { return Lhash(reinterpret_cast<void*>(arguments[0])); }

runtime::Value KindOf(runtime::NativeArguments arguments) { return LkindOf(reinterpret_cast<void*>(arguments[0])); }

runtime::Value Random(runtime::NativeArguments arguments) { return Lrandom(arguments[0]); }

char* StringPointer(runtime::Value value, std::string_view operation, std::string_view expected) {
  // ASSERT_STRING checks the tag of a heap object, but skips integers.
  if (!value || runtime::IsInteger(value)) throw diagnostics::Error("{} requires {}", operation, expected);
  return reinterpret_cast<char*>(value);
}

void* Concat(runtime::Value* values) {
  StringPointer(values[0], "++");
  StringPointer(values[1], "++");
  return Li__Infix_4343(values);
}

runtime::Value Cons(runtime::NativeArguments arguments) {
  void* values[] = {reinterpret_cast<void*>(arguments[0]), reinterpret_cast<void*>(arguments[1])};
  return reinterpret_cast<runtime::Value>(Ls__Infix_58(values));
}

runtime::Value First(runtime::NativeArguments arguments) {
  return reinterpret_cast<runtime::Value>(Lfst(RequireElement(arguments[0], "fst", 0)));
}

runtime::Value Second(runtime::NativeArguments arguments) {
  return reinterpret_cast<runtime::Value>(Lsnd(RequireElement(arguments[0], "snd", 1)));
}

}  // namespace lama::stdlib::adapters
