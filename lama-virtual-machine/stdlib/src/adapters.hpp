#pragma once

#include <string_view>

#include "code/functions/native_function.hpp"

namespace lama::stdlib::adapters {

execution::Value Write(execution::NativeArguments arguments);
execution::Value Read(execution::NativeArguments arguments);
execution::Value Length(execution::NativeArguments arguments);

execution::Value Hash(execution::NativeArguments arguments);
execution::Value KindOf(execution::NativeArguments arguments);

execution::Value Random(execution::NativeArguments arguments);

char* StringPointer(execution::Value value, std::string_view operation, std::string_view expected = "a string");
void* Concat(execution::Value* values);
execution::Value Cons(execution::NativeArguments arguments);

execution::Value First(execution::NativeArguments arguments);
execution::Value Second(execution::NativeArguments arguments);

void* Substring(execution::Value* values);
execution::Value MatchSubString(execution::NativeArguments arguments);
execution::Value Regexp(execution::NativeArguments arguments) noexcept;
execution::Value RegexpMatch(execution::NativeArguments arguments) noexcept;

execution::Value Printf(execution::NativeArguments arguments);
execution::Value Sprintf(execution::NativeArguments arguments);
execution::Value Failure(execution::NativeArguments arguments);

}  // namespace lama::stdlib::adapters
