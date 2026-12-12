#pragma once

#include <span>
#include <string_view>

#include "code/functions/native_function.hpp"
#include "code/identifiers.hpp"

namespace lama::code {
class FunctionTable;
}  // namespace lama::code

namespace lama::stdlib {

/// @brief A public Std name and its VM adapter with fixed arity.
struct StdFunction {
  std::string_view name;
  code::NativeFunction target;
};

/// @brief Native functions provided by the Std import for this VM.
std::span<const StdFunction> StdFunctions() noexcept;

/// @brief Registers one native Std function by its public name and returns its ID.
/// @throws lama::diagnostics::Error If the name is absent from @ref lama::stdlib::StdFunctions.
code::FunctionId RegisterStdFunction(code::FunctionTable& functions, std::string_view name);

}  // namespace lama::stdlib
