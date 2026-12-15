#pragma once

#include <string_view>

#include "runtime/native_arguments.hpp"

namespace lama::stdlib::adapters {

runtime::Value Write(runtime::NativeArguments arguments);
runtime::Value Read(runtime::NativeArguments arguments);
runtime::Value Length(runtime::NativeArguments arguments);

runtime::Value Hash(runtime::NativeArguments arguments);
runtime::Value KindOf(runtime::NativeArguments arguments);

runtime::Value Random(runtime::NativeArguments arguments);

char* StringPointer(runtime::Value value, std::string_view operation, std::string_view expected = "a string");
void* Concat(runtime::Value* values);
runtime::Value Cons(runtime::NativeArguments arguments);

runtime::Value First(runtime::NativeArguments arguments);
runtime::Value Second(runtime::NativeArguments arguments);

void* Substring(runtime::Value* values);
runtime::Value MatchSubString(runtime::NativeArguments arguments);
runtime::Value Regexp(runtime::NativeArguments arguments) noexcept;
runtime::Value RegexpMatch(runtime::NativeArguments arguments) noexcept;

runtime::Value Printf(runtime::NativeArguments arguments);
runtime::Value Sprintf(runtime::NativeArguments arguments);
runtime::Value Failure(runtime::NativeArguments arguments);

}  // namespace lama::stdlib::adapters
