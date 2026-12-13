#include "stdlib/std_functions.hpp"

#include <algorithm>
#include <format>
#include <type_traits>

#include <runtime_common.h>

#include "code/functions/function_table.hpp"
#include "diagnostics/error.hpp"

extern "C" aint Lwrite(aint value);
extern "C" aint Lread();
extern "C" aint Llength(void* object);

namespace lama::stdlib {
namespace {

static_assert(std::is_same_v<execution::Value, aint>);

execution::Value Write(execution::NativeArguments arguments) { return Lwrite(arguments[0]); }

execution::Value Read(execution::NativeArguments) { return Lread(); }

execution::Value Length(execution::NativeArguments arguments) {
  const auto value = arguments[0];
  if (!value) throw diagnostics::Error("null object");
  return Llength(reinterpret_cast<void*>(value));
}

constexpr StdFunction kStdFunctions[] = {
    {"write", {.argument_count = 1, .adapter = Write}},
    {"read", {.argument_count = 0, .adapter = Read}},
    {"length", {.argument_count = 1, .adapter = Length}},
};

}  // namespace

std::span<const StdFunction> StdFunctions() noexcept { return kStdFunctions; }

code::FunctionId RegisterStdFunction(code::FunctionTable& functions, std::string_view name) {
  const auto entries = StdFunctions();
  const auto entry = std::ranges::find(entries, name, &StdFunction::name);
  if (entry == entries.end()) throw diagnostics::Error("unknown Std function '{}'", name);
  return functions.RegisterNative(entry->target, std::format("Std.{}", entry->name));
}

}  // namespace lama::stdlib
