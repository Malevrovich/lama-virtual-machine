#include "stdlib/std_functions.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <limits>

#include "adapters.hpp"
#include "code/functions/function_table.hpp"
#include "code/values/runtime_abi.hpp"
#include "diagnostics/error.hpp"

namespace lama::stdlib {
namespace {

// These runtime functions take an array in source order and register their own roots.
template <std::size_t Count, void* (*Function)(aint*)>
constexpr code::NativeFunction ArrayCall() {
  return {code::Arity::Exact(Count), [](execution::NativeArguments arguments) {
            std::array<aint, Count> values;
            for (std::size_t i = 0; i < Count; ++i) values[i] = arguments[i];
            return reinterpret_cast<execution::Value>(Function(values.data()));
          }};
}

template <aint (*Function)(void*, void*)>
constexpr code::NativeFunction BinaryCall() {
  return {code::Arity::Exact(2), [](execution::NativeArguments arguments) {
            return Function(reinterpret_cast<void*>(arguments[0]), reinterpret_cast<void*>(arguments[1]));
          }};
}

template <void* (*Constructor)(aint)>
constexpr code::NativeFunction Allocate() {
  return {code::Arity::Exact(1), [](execution::NativeArguments arguments) {
            const auto length = UNBOX(arguments[0]);
            constexpr auto max_length = (std::numeric_limits<aint>::max() - DATA_HEADER_SZ) / MEMBER_SIZE;
            if (length < 0 || static_cast<auint>(length) > max_length) {
              throw diagnostics::Error("invalid allocation length {}", length);
            }
            return reinterpret_cast<execution::Value>(Constructor(arguments[0]));
          }};
}

constexpr StdFunction kStdFunctions[] = {
    {"write", {.arity = code::Arity::Exact(1), .adapter = adapters::Write}},
    {"read", {.arity = code::Arity::Exact(0), .adapter = adapters::Read}},
    {"length", {.arity = code::Arity::Exact(1), .adapter = adapters::Length}},
    {"string", ArrayCall<1, Lstring>()},
    {"stringcat", ArrayCall<1, Lstringcat>()},
    {"compare", BinaryCall<Lcompare>()},
    {"flatCompare", BinaryCall<LflatCompare>()},
    {"compareTags", BinaryCall<LcompareTags>()},
    {"hash", {.arity = code::Arity::Exact(1), .adapter = adapters::Hash}},
    {"kindOf", {.arity = code::Arity::Exact(1), .adapter = adapters::KindOf}},
    {"makeArray", Allocate<LmakeArray>()},
    {"makeString", Allocate<LmakeString>()},
    {"random", {.arity = code::Arity::Exact(1), .adapter = adapters::Random}},
    {"clone", ArrayCall<1, Lclone>()},
    {"s__Infix_43", BinaryCall<Ls__Infix_43>()},
    {"s__Infix_58", {.arity = code::Arity::Exact(2), .adapter = adapters::Cons}},
    {"i__Infix_4343", ArrayCall<2, adapters::Concat>()},
    {"fst", {.arity = code::Arity::Exact(1), .adapter = adapters::First}},
    {"snd", {.arity = code::Arity::Exact(1), .adapter = adapters::Second}},
    {"substring", ArrayCall<3, adapters::Substring>()},
    {"matchSubString", {.arity = code::Arity::Exact(3), .adapter = adapters::MatchSubString}},
    {"regexp", {.arity = code::Arity::Exact(1), .adapter = adapters::Regexp}},
    {"regexpMatch", {.arity = code::Arity::Exact(3), .adapter = adapters::RegexpMatch}},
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
