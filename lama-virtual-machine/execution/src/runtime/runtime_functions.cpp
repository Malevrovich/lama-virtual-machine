#include "execution/runtime/runtime_functions.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

#include "execution/code/function_table.hpp"
#include "runtime/runtime_abi.hpp"

namespace lama::execution {
namespace {

Value Write(NativeArguments arguments) { return Lwrite(arguments[0]); }

constexpr StdFunction kStdFunctions[] = {
    {"write", {.argument_count = 1, .adapter = Write}},
};

}  // namespace

std::span<const StdFunction> StdFunctions() noexcept { return kStdFunctions; }

FunctionId RegisterStdFunction(FunctionTable& functions, std::string_view name) {
  const auto entries = StdFunctions();
  const auto entry = std::ranges::find(entries, name, &StdFunction::name);
  if (entry == entries.end()) throw std::invalid_argument("unknown Std function '" + std::string(name) + "'");
  return functions.RegisterNative(entry->target);
}

}  // namespace lama::execution
