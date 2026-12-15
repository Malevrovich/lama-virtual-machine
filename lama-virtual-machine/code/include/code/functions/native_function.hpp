#pragma once

#include "code/functions/arity.hpp"
#include "runtime/native_arguments.hpp"

namespace lama::code {

struct NativeFunction {
  Arity arity;
  runtime::NativeAdapter adapter;
};

}  // namespace lama::code
