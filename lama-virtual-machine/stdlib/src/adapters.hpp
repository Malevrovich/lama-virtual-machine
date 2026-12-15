#pragma once

#include <string_view>

#include "code/functions/native_function.hpp"

namespace lama::stdlib::adapters {

execution::Value Write(execution::NativeArguments arguments);
execution::Value Read(execution::NativeArguments arguments);
execution::Value Length(execution::NativeArguments arguments);

char* StringPointer(execution::Value value, std::string_view operation, std::string_view expected = "a string");

execution::Value Printf(execution::NativeArguments arguments);
execution::Value Sprintf(execution::NativeArguments arguments);
execution::Value Failure(execution::NativeArguments arguments);

}  // namespace lama::stdlib::adapters
