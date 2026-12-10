#pragma once

#include <variant>

#include "code/functions/function_body.hpp"
#include "code/functions/native_function.hpp"
#include "code/identifiers.hpp"

namespace lama::code {

/// @brief A registered function ID paired with a bytecode body or native adapter.
struct FunctionUpdate {
  FunctionId function;
  std::variant<FunctionBody, NativeFunction> target;
};

}  // namespace lama::code
