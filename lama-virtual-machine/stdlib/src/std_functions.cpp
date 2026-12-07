#include "stdlib/std_functions.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string>
#include <type_traits>

#include <runtime_common.h>

#include "code/code/function_table.hpp"

extern "C" aint Lwrite(aint value);
extern "C" aint Lread();

namespace lama::stdlib {
namespace {

static_assert(std::is_same_v<execution::Value, aint>);

execution::Value Write(execution::NativeArguments arguments) { return Lwrite(arguments[0]); }

execution::Value Read(execution::NativeArguments) { return Lread(); }

constexpr StdFunction kStdFunctions[] = {
    {"write", {.argument_count = 1, .adapter = Write}},
    {"read", {.argument_count = 0, .adapter = Read}},
};

}  // namespace

std::span<const StdFunction> StdFunctions() noexcept { return kStdFunctions; }

execution::FunctionId RegisterStdFunction(execution::FunctionTable& functions, std::string_view name) {
  const auto entries = StdFunctions();
  const auto entry = std::ranges::find(entries, name, &StdFunction::name);
  if (entry == entries.end()) throw std::invalid_argument("unknown Std function '" + std::string(name) + "'");
  return functions.RegisterNative(entry->target, std::format("Std.{}", entry->name));
}

}  // namespace lama::stdlib
