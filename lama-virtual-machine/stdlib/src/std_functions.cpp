#include "stdlib/std_functions.hpp"

#include <algorithm>
#include <format>

#include "adapters.hpp"
#include "code/functions/function_table.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib {
namespace {

constexpr StdFunction kStdFunctions[] = {
    {"write", {.arity = code::Arity::Exact(1), .adapter = adapters::Write}},
    {"read", {.arity = code::Arity::Exact(0), .adapter = adapters::Read}},
    {"length", {.arity = code::Arity::Exact(1), .adapter = adapters::Length}},
    {"printf", {.arity = code::Arity::AtLeast(1), .adapter = adapters::Printf}},
    {"sprintf", {.arity = code::Arity::AtLeast(1), .adapter = adapters::Sprintf}},
    {"failure", {.arity = code::Arity::AtLeast(1), .adapter = adapters::Failure}},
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
