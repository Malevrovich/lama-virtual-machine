#include "adapters.hpp"

#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib::adapters {
namespace {

aint ObjectLength(void* object) {
  if (!object) throw diagnostics::Error("null object");
  return Llength(object);
}

void* RequireElement(execution::Value value, std::string_view operation, execution::Value index) {
  auto* object = reinterpret_cast<void*>(value);
  if (ObjectLength(object) <= execution::BoxInteger(index)) {
    throw diagnostics::Error("{} element index {} out of bounds", operation, index);
  }
  return object;
}

}  // namespace

execution::Value Write(execution::NativeArguments arguments) { return Lwrite(arguments[0]); }

execution::Value Read(execution::NativeArguments) { return Lread(); }

execution::Value Length(execution::NativeArguments arguments) {
  return ObjectLength(reinterpret_cast<void*>(arguments[0]));
}

execution::Value Hash(execution::NativeArguments arguments) { return Lhash(reinterpret_cast<void*>(arguments[0])); }

execution::Value KindOf(execution::NativeArguments arguments) { return LkindOf(reinterpret_cast<void*>(arguments[0])); }

execution::Value Random(execution::NativeArguments arguments) { return Lrandom(arguments[0]); }

char* StringPointer(execution::Value value, std::string_view operation, std::string_view expected) {
  // ASSERT_STRING checks the tag of a heap object, but skips integers.
  if (!value || execution::IsInteger(value)) throw diagnostics::Error("{} requires {}", operation, expected);
  return reinterpret_cast<char*>(value);
}

void* Concat(execution::Value* values) {
  StringPointer(values[0], "++");
  StringPointer(values[1], "++");
  return Li__Infix_4343(values);
}

execution::Value Cons(execution::NativeArguments arguments) {
  void* values[] = {reinterpret_cast<void*>(arguments[0]), reinterpret_cast<void*>(arguments[1])};
  return reinterpret_cast<execution::Value>(Ls__Infix_58(values));
}

execution::Value First(execution::NativeArguments arguments) {
  return reinterpret_cast<execution::Value>(Lfst(RequireElement(arguments[0], "fst", 0)));
}

execution::Value Second(execution::NativeArguments arguments) {
  return reinterpret_cast<execution::Value>(Lsnd(RequireElement(arguments[0], "snd", 1)));
}

}  // namespace lama::stdlib::adapters
