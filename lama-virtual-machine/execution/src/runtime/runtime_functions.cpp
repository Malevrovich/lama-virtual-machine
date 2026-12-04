#include "execution/runtime/runtime_functions.hpp"

#include "execution/code/function_table.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::execution {
namespace {

Value Write(NativeArguments arguments) { return Lwrite(arguments[0]); }

}  // namespace

FunctionId RegisterWrite(FunctionTable& functions) {
  return functions.RegisterNative({.argument_count = 1, .adapter = Write});
}

}  // namespace lama::execution
